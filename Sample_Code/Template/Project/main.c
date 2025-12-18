/*_____ I N C L U D E S ____________________________________________________*/
#include "numicro_8051.h"

#include "misc_config.h"



/*_____ D E C L A R A T I O N S ____________________________________________*/
// volatile uint8_t u8TH0_Tmp = 0;
// volatile uint8_t u8TL0_Tmp = 0;

#define TIMER_DIV12_1ms_FOSC_240000  			(65536-2000)
#define TH0_INIT        						(HIBYTE(TIMER_DIV12_1ms_FOSC_240000)) 
#define TL0_INIT        						(LOBYTE(TIMER_DIV12_1ms_FOSC_240000))


//UART 0
bit BIT_TMP;
bit BIT_UART;
bit uart0_receive_flag=0;
unsigned char uart0_receive_data;


struct flag_32bit flag_PROJ_CTL;
#define FLAG_PROJ_TIMER_PERIOD_1000MS                 	(flag_PROJ_CTL.bit0)
#define FLAG_PROJ_TIMER_PERIOD_SPECIFIC       			(flag_PROJ_CTL.bit1)
#define FLAG_PROJ_REVERSE2                 				(flag_PROJ_CTL.bit2)
#define FLAG_PROJ_REVERSE3                              (flag_PROJ_CTL.bit3)
#define FLAG_PROJ_REVERSE4                              (flag_PROJ_CTL.bit4)
#define FLAG_PROJ_REVERSE5                              (flag_PROJ_CTL.bit5)
#define FLAG_PROJ_REVERSE6                              (flag_PROJ_CTL.bit6)
#define FLAG_PROJ_REVERSE7                              (flag_PROJ_CTL.bit7)

#define UDIV_ROUND_NEAREST(a,b) 						( ((unsigned long)(a) + ((unsigned long)(b)/2u)) / (unsigned long)(b) )

/*
	100 Hz
	24MHz / 128 = 187,500 Hz; 
	187,500 / 100 Hz = 1,875 ticks → PERIOD=1875-1


	60 Hz
	24MHz / 128 = 187,500 Hz; 
	187,500 / 60 Hz = 3125 ticks → PERIOD=3125-1

	50 Hz
	24MHz / 128 = 187,500 Hz; 
	187,500 / 50 Hz = 3750 ticks → PERIOD=3750-1
*/

#define PWM_BASE_FREQ_HZ        						(100u)
// #define PWM_BASE_FREQ_HZ        						(120u)
#define PWM_DIV_FOR_FREQ      							(128u)
#define PWM_PERIOD_TICKS        						((SYS_CLOCK / PWM_DIV_FOR_FREQ) / PWM_BASE_FREQ_HZ)


/*_____ D E F I N I T I O N S ______________________________________________*/

volatile uint32_t counter_tick = 0;

/*_____ M A C R O S ________________________________________________________*/
#define SYS_CLOCK 								(24000000ul)


/*_____ F U N C T I O N S __________________________________________________*/


uint32_t get_tick(void)
{
	return (counter_tick);
}

void set_tick(uint32_t t)
{
	counter_tick = t;
}

void tick_counter(void)
{
	counter_tick++;
    if (get_tick() >= 60000)
    {
        set_tick(0);
    }
}

#if defined (REDUCE_CODE_SIZE)
void send_UARTString(uint8_t* Data)
{
	#if 1
	uint16_t i = 0;

	while (Data[i] != '\0')
	{
		#if 1
		SBUF = Data[i++];
		#else
		UART_Send_Data(UART0,Data[i++]);		
		#endif
	}

	#endif

	#if 0
	uint16_t i = 0;
	
	for(i = 0;i< (strlen(Data)) ;i++ )
	{
		UART_Send_Data(UART0,Data[i]);
	}
	#endif

	#if 0
    while(*Data)  
    {  
        UART_Send_Data(UART0, (unsigned char) *Data++);  
    } 
	#endif
}

void send_UARTASCII(uint16_t Temp)
{
    uint8_t print_buf[16];
    uint16_t i = 15, j;

    *(print_buf + i) = '\0';
    j = (uint16_t)Temp >> 31;
    if(j)
        (uint16_t) Temp = ~(uint16_t)Temp + 1;
    do
    {
        i--;
        *(print_buf + i) = '0' + (uint16_t)Temp % 10;
        (uint16_t)Temp = (uint16_t)Temp / 10;
    }
    while((uint16_t)Temp != 0);
    if(j)
    {
        i--;
        *(print_buf + i) = '-';
    }
    send_UARTString(print_buf + i);
}
void send_UARTHex(uint16_t u16Temp)
{
    uint8_t print_buf[16];
    uint32_t i = 15;
    uint32_t temp;

    *(print_buf + i) = '\0';
    do
    {
        i--;
        temp = u16Temp % 16;
        if(temp < 10)
            *(print_buf + i) = '0' + temp;
        else
            *(print_buf + i) = 'a' + (temp - 10) ;
        u16Temp = u16Temp / 16;
    }
    while(u16Temp != 0);
    send_UARTString(print_buf + i);
}

#endif

void delay(uint16_t dly)
{
/*
	delay(100) : 14.84 us
	delay(200) : 29.37 us
	delay(300) : 43.97 us
	delay(400) : 58.5 us	
	delay(500) : 73.13 us	
	
	delay(1500) : 0.218 ms (218 us)
	delay(2000) : 0.291 ms (291 us)	
*/

	while( dly--);
}

/*
	ch : channel index
	frequency : target frequency (unit:Hz) , ex:100 , 1000
	duty : percent
	resolution : 100 ~ 10000
	
	ex1 : 
	target duty = 95% => duty = 95,resolution = 100
	target duty = 87.5% => duty = 875,resolution = 1000
	target duty = 97.75% => duty = 9775,resolution = 10000
*/
void pwm_channel_Init(unsigned char ch,unsigned int duty,unsigned int resolution)
{
	unsigned int period = PWM_PERIOD_TICKS;
	unsigned int res = 0;

	/*
		set target channel and pin define
	*/
	switch(ch)
	{
		case 5:
			P15_PUSHPULL_MODE;	//Add this to enhance MOS output capability
			ENABLE_PWM0_CH5_P15_OUTPUT;	
			break;
	}
		
	/*
		24M/2^7 = 24000000/128 = 187500
		187500/freq = unsigned int	
		FIX freq to 100Hz
	*/
    clr_CKCON_PWMCKS;
    PWM0_IMDEPENDENT_MODE;
	PWM0_CLOCK_DIV_128;
    PWMPH = HIBYTE(PWM_PERIOD_TICKS -1u);
    PWMPL = LOBYTE(PWM_PERIOD_TICKS -1u);

	/*
		set duty
	*/
	// res = (unsigned long) duty*(MAKEWORD(PWMPH,PWMPL)+1)/resolution;
	res = (unsigned int)UDIV_ROUND_NEAREST((unsigned long)duty * period, (unsigned long)resolution);

    ENABLE_SFR_PAGE1;
	switch(ch)
	{
		case 5:
			PWM5H = HIBYTE(res);
			PWM5L = LOBYTE(res);
			break;		
	}
    ENABLE_SFR_PAGE0;

    set_PWMCON0_LOAD;
    set_PWMCON0_PWMRUN;	
}

void pwm_sec_update(unsigned char sec)
{
    static unsigned long pwm_duty = 100UL;
    static unsigned int cnt = 0U;
    /* 
        DOWN = 0
        UP = 1
    */   
    static unsigned char pwm_dir = 0;

    cnt++;

    if (cnt == (sec - 1U))   /* xx sec */
    {
        cnt = 0U;

        if (pwm_dir == 0)    // DOWN
        {
            if (pwm_duty >= 5UL)
            {
                pwm_duty -= 5UL;
            }
            else
            {
                pwm_duty = 0UL;
            }

            if (pwm_duty == 0UL)
            {
                pwm_dir = 1;   // UP
            }
        }
        else /* UP */
        {
            if (pwm_duty <= 95UL)
            {
                pwm_duty += 5UL;
            }
            else
            {
                pwm_duty = 100UL;
            }

            if (pwm_duty == 100UL)
            {
                pwm_dir = 0; // DOWN
            }
        }
        
	    pwm_channel_Init(5,pwm_duty,100U);
    }
}

void loop(void)
{
	static unsigned int LOG = 0;
	
    if (FLAG_PROJ_TIMER_PERIOD_1000MS)
	{
		FLAG_PROJ_TIMER_PERIOD_1000MS = 0;	
		printf("LOG : %4d\r\n",LOG++);
		P05 ^= 1;		
        pwm_sec_update(2);
        
	}


}

void GPIO_Init(void)
{
	P05_PUSHPULL_MODE;	
}

void Timer0_IRQHandler(void)
{

	tick_counter();

	if ((get_tick() % 1000) == 0)
	{
		FLAG_PROJ_TIMER_PERIOD_1000MS = 1;

	}

	if ((get_tick() % 50) == 0)
	{

	}		
}

void Timer0_ISR(void) interrupt 1        // Vector @  0x0B
{
    _push_(SFRS);	
	
    clr_TCON_TF0;
	TH0 = TH0_INIT;
	TL0 = TL0_INIT;	
	
	Timer0_IRQHandler();

    _pop_(SFRS);	
}

void TIMER0_Init(void)
{
	/*
		formula : 16bit 
		(0xFFFF+1 - target)  / (24MHz/psc) = time base 
	*/	
	
	ENABLE_TIMER0_MODE1;	// mode 0 : 13 bit , mode 1 : 16 bit
    TIMER0_FSYS_DIV12;

	TH0 = TH0_INIT;
	TL0 = TL0_INIT;
	clr_TCON_TF0;

    set_TCON_TR0;                                  //Timer0 run
    ENABLE_TIMER0_INTERRUPT;                       //enable Timer0 interrupt
    ENABLE_GLOBAL_INTERRUPT;                       //enable interrupts
  
}

void Serial_ISR (void) interrupt 4 
{
    _push_(SFRS);

    if (RI)
    {   
      uart0_receive_flag = 1;
      uart0_receive_data = SBUF;
      clr_SCON_RI;                                         // Clear RI (Receive Interrupt).
    }
    if  (TI)
    {
      if(!BIT_UART)
      {
          TI = 0;
      }
    }

    _pop_(SFRS);	
}

void UART0_Init(void)
{
	#if 1
	const unsigned long u32Baudrate = 115200;
	P06_QUASI_MODE;    //Setting UART pin as Quasi mode for transmit
	
	SCON = 0x50;          //UART0 Mode1,REN=1,TI=1
	set_PCON_SMOD;        //UART0 Double Rate Enable
	T3CON &= 0xF8;        //T3PS2=0,T3PS1=0,T3PS0=0(Prescale=1)
	set_T3CON_BRCK;        //UART0 baud rate clock source = Timer3

	RH3    = HIBYTE(65536 - (SYS_CLOCK/16/u32Baudrate));  
	RL3    = LOBYTE(65536 - (SYS_CLOCK/16/u32Baudrate));  
	
	set_T3CON_TR3;         //Trigger Timer3
	set_IE_ES;

	ENABLE_GLOBAL_INTERRUPT;

	set_SCON_TI;
	BIT_UART=1;
	#else	
    UART_Open(SYS_CLOCK,UART0_Timer3,115200);
    ENABLE_UART0_PRINTF; 
	#endif
}


void MODIFY_HIRC_24(void)
{
	unsigned char u8HIRCSEL = HIRC_24;
    unsigned char data hircmap0,hircmap1;
//    unsigned int trimvalue16bit;
    /* Check if power on reset, modify HIRC */
    set_CHPCON_IAPEN;
    SFRS = 0 ;
	#if 1
    IAPAL = 0x38;
	#else
    switch (u8HIRCSEL)
    {
      case HIRC_24:
        IAPAL = 0x38;
      break;
      case HIRC_16:
        IAPAL = 0x30;
      break;
      case HIRC_166:
        IAPAL = 0x30;
      break;
    }
	#endif
	
    IAPAH = 0x00;
    IAPCN = READ_UID;
    set_IAPTRG_IAPGO;
    hircmap0 = IAPFD;
    IAPAL++;
    set_IAPTRG_IAPGO;
    hircmap1 = IAPFD;
    // clr_CHPCON_IAPEN;

	#if 0
    switch (u8HIRCSEL)
    {
		case HIRC_166:
		trimvalue16bit = ((hircmap0 << 1) + (hircmap1 & 0x01));
		trimvalue16bit = trimvalue16bit - 15;
		hircmap1 = trimvalue16bit & 0x01;
		hircmap0 = trimvalue16bit >> 1;

		break;
		default: break;
    }
	#endif
	
    TA = 0xAA;
    TA = 0x55;
    RCTRIM0 = hircmap0;
    TA = 0xAA;
    TA = 0x55;
    RCTRIM1 = hircmap1;
    clr_CHPCON_IAPEN;
    // PCON &= CLR_BIT4;
}


void SYS_Init(void)
{
    MODIFY_HIRC_24();

    ALL_GPIO_QUASI_MODE;
    ENABLE_GLOBAL_INTERRUPT;                // global enable bit	
}

void main (void) 
{
    SYS_Init();

    UART0_Init();
	GPIO_Init();
	TIMER0_Init();
    
	pwm_channel_Init(5,50,100);

		
    while(1)
    {
		loop();
			
    }
}



