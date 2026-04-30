#include "main.h"

uint8_t Phase;	//当前相位值，六步换相的最终依据，值为0,1,2,3,4,5
uint8_t BLDC_state;//电机当前状态，0正在起转，1等待过零点，2等待30°延时，3起转初始化，4停转
uint16_t ADC_compare;//三相电压比较结果
uint16_t PWM_pulse;//PWM占空比
uint32_t count_360_d;//对电机转过一个电周期计时
uint32_t count_30_d;//对电机转过30°计时
uint32_t count_start_time;//对电机起转时长计时
uint32_t count_60_d;//对电机转过60°计时
uint16_t count_phase;//电机起转阶段转过的相位个数
uint16_t REG_30_d;//缓存的电机30°时长
uint8_t key_last;//沿检测缓存
uint16_t key_count;//按键消抖计时
/*
六步换相执行函数，该程序控制的三半桥整流电路为：上管PNP，下管NPN。
所以上管低电平导通，下管高电平导通。
函数功能为：根据相位值将三相输出分别配置为高电平、低电平和悬空。
由于使用了互补PWM，所以这里无法直接将输出配置为悬空，此时只需要
把需要悬空的一相的CH和CHN都设置为极性反转，并将比较值设置为0，
就可以实现CH输出高电平、CHN输出低电平。也就是上下管都关闭的悬空状态
寄存器操作和相关功能可以查阅stm32参考手册
*/
void six_step_commutation(void)
{
	switch (Phase)
	{
		case 0:
			TIM1->CCR3 = 0;
			TIM1->CCER = 0xf77;
			TIM1->CCR2 = 0;
			TIM1->CCR1 = PWM_pulse;
		break;
		case 1:
			TIM1->CCR2 = 0;			
			TIM1->CCER = 0x7f7;
			TIM1->CCR3 = 0;
			TIM1->CCR1 = PWM_pulse;
		break;
		case 2:
			TIM1->CCR1 = 0;
			TIM1->CCER = 0x77f;
			TIM1->CCR3 = 0;
			TIM1->CCR2 = PWM_pulse;
		break;
		case 3:
			TIM1->CCR3 = 0;
			TIM1->CCER = 0xf77;
			TIM1->CCR1 = 0;
			TIM1->CCR2 = PWM_pulse;
		break;
		case 4:
			TIM1->CCR2 = 0;
			TIM1->CCER = 0x7f7;
			TIM1->CCR1 = 0;
			TIM1->CCR3 = PWM_pulse;
		break;
		case 5:
			TIM1->CCR1 = 0;
			TIM1->CCER = 0x77f;
			TIM1->CCR2 = 0;
			TIM1->CCR3 = PWM_pulse;
		break;
	}
}

/*
等待过零点函数
该函数的功能是得到 [悬空相电压]*2-[高电平相电压]-[低电平相电压] 的值。
为什么这么算请查找无感无刷过零点检测的相关教程，下面解释的是怎么实现的上述公式
AD_Value[0]、AD_Value[1]、AD_Value[2]分别储存了与电机接线的三相输出的电压值，
其编号与CH1/CHN1、CH2/CHN2、CH3/CHN3编号相对应，下面是不同相位值的公式取值对照表
Phase					0	1	2	3	4	5	
2-Phase%3			2	1	0	2	1	0
2-(Phase+1)%3	1	0	2	1	0	2
2-(Phase+2)%3	0 2	1	0	2	1
Phase%2				0	1	0	1	0	1
*/
void wait_zero_point(void)
{
	ADC_compare = AD_Value[2-Phase%3] * 2 - AD_Value[2-(Phase+1)%3] - AD_Value[2-(Phase+2)%3];
	if((Phase%2 && ADC_compare < 0x8000) || (!(Phase%2) && ADC_compare > 0x8000 ))//判断是正数还是负数，无符号整型的负数是补码
		BLDC_state = 2;//跳转到等待30°延时
}
/*
等待30°延时函数
*/
void wait_30_degrees(void)
{
	count_30_d++;
	if(count_30_d>=REG_30_d)
		{
			BLDC_state=1;//跳转到等待过零点
			count_30_d = 0;
			Phase++;//相位切换
			Phase %= 6;
			if(Phase==0)//每经过一个电周期，刷新30°的值
			{
				REG_30_d = count_360_d/12;
				count_360_d = 0;
			}			
		}
}
/*
电机起转函数
*/
void BLDC_starting(void)
{
	count_start_time++;
	count_60_d++;
	if(count_start_time<10000)//延时，将相位置为0后，电机需要时间转到0相位
		count_60_d=0;
	else if(count_60_d >= 800000/(count_start_time-9000))//每隔一段时间切换相位,这个公式作用是让时间间隔越来越短
	{                                                  	 //可以通过优化数值让相位切换更快或者更慢从而匹配电机的惯性，
		count_60_d=0;                                      //获得更好起转效果
		count_phase++;
		Phase++;
		Phase %= 6;
		if(count_start_time>20000)//在起转加速一定时间后退出起转状态，跳转到等待30°延时，这个数值可优化
		{
			count_phase=0;
			count_30_d=400000/(count_start_time-9000);//注意这里的数值要和上面的同步修改并且减半
			count_360_d = count_30_d*(Phase+1)*2;
			BLDC_state = 2;//跳转到等待30°延时
		}
	}
}
/*
按键控制函数
*/
void key_control(void)
{
	if( key_last != GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_7) )//跳沿检测
	{
		key_count++;
		if(key_count>1000)//消抖
		{
			key_count=0;
			key_last = GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_7);
			if(key_last==1)
			{
				if(BLDC_state!=4)
				{
					BLDC_state=4;//停止电机
					PWM_pulse = 0;
				}
				else if(BLDC_state==4)
				{
					BLDC_state=3;//启动电机
				}
			}
		}
	}
}



