#include "main.h"
/*
stm32f103c8t6
utf8
无感无刷电机驱动程序
本程序带按键启停和电位器调速功能。仅供学习测试，
功能单一且稳定性较差，不具备实际应用的水平
程序结构有周期阻塞，因为ADC采样需要保证不被PWM的跳沿干扰，所以对ADC
采样时机要求非常迅速，具体实现方式是：不在程序中使用中断
（中断跳转至少会消耗2uS的时间），设定TIM1 ARR为1000-1同时作为PWM时钟和
主程序的时间参考。在主循环不断查询TIM1 CNT的值，直到CNT计到指定的值时，
才开始相关任务。所以，所有代码需要在1000个时钟周期内完成，
否则ADC采样值将不可靠。在主循环中出现了两次“TIM1->CNT”阻塞，两次阻塞
的间隔是500个时钟周期，请将主程序写在这两个间隔当中，并留意
两段程序长度都不要超过500行汇编代码
变量和函数注释基本都在BLDC.c文件
*/
int main(void)
{
	TIM1_PWM_Init();
	User_ADC_Init();
	Serial_Init();
	
	BLDC_state=3;
	
  while (1)
  {
		while(TIM1->CNT < 490){ }//阻塞
		if(PWM_pulse >= 500)//占空比大于500时，在CNT 0-500 的时间里PWM为有效电平，可以ADC采样
		{
			AD_Value[0] = AD_Value_Buffer[0];
			AD_Value[1] = AD_Value_Buffer[1];
			AD_Value[2] = AD_Value_Buffer[2];
			AD_Value[3] = AD_Value_Buffer[3];
		}
		
		key_control();//按键控制程序
		if(BLDC_state!=0 && BLDC_state!=4 && count_360_d>10000)//判定电机是否异常停转，是则进入电机起转初始化
			BLDC_state=3;
		
		while(TIM1->CNT < 990){ }//阻塞
		if(PWM_pulse < 500)//占空比小于500时，在CNT 500-1000 的时间里PWM为无效电平，可以ADC采样
		{
			AD_Value[0] = AD_Value_Buffer[0];
			AD_Value[1] = AD_Value_Buffer[1];
			AD_Value[2] = AD_Value_Buffer[2];
			AD_Value[3] = AD_Value_Buffer[3];
		}

		if(BLDC_state==3)//电机起转初始化
		{
			Phase=0;
			count_phase=0;
			count_start_time=0;
			count_60_d=0;
			PWM_pulse = 1000;
			BLDC_state=0;
		}
		
		if(BLDC_state==0)
			BLDC_starting();//电机起转定时换相程序
		
		count_360_d++;
		if(BLDC_state==1)
			wait_zero_point();//等待过零点
		
		if(BLDC_state==2)
		{
			wait_30_degrees();//等待30°延时
			PWM_pulse = AD_Value[3]/4;//电位器控制占空比
			if(PWM_pulse<100)//设置最低占空比
				PWM_pulse = 100;
		}
			
		six_step_commutation();//六步换相
  }
}

