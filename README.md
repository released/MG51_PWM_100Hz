# MG51_PWM_100Hz
MG51_PWM_100Hz

update @ 2025/12/18

1. init P1.5 as PWM (PWM0_CH5)

2. modify different frequency with below define 

```c
#define PWM_BASE_FREQ_HZ        						(100u)
// #define PWM_BASE_FREQ_HZ        						(120u)
```

3. duty will update (5%) per 2 sec , duty sweep from 100 > 95 > .. > 0 > 5 > ... > 95 > 100 > 95 > ...

```c
void pwm_sec_update(unsigned char sec)
```


4. below is duty capture 

100Hz
![image](https://github.com/released/MG51_PWM_100Hz/blob/main/100Hz_1.jpg)

![image](https://github.com/released/MG51_PWM_100Hz/blob/main/100Hz_2.jpg)


120Hz
![image](https://github.com/released/MG51_PWM_100Hz/blob/main/120Hz_1.jpg)

![image](https://github.com/released/MG51_PWM_100Hz/blob/main/120Hz_2.jpg)


