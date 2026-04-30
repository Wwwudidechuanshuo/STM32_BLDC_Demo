#include "main.h"
#include <stdio.h>
#include <stdarg.h>


uint8_t RxData[64],TxData[128];		
uint8_t RxCount=0,TxCount=0;
uint16_t RxTime_Out;
uint8_t TxCount_Total;
/*
只要把想要发送的内容写入TxData[]，调用USART_Start_Send函数，形参是发送的字节数，就能自动发送了，注意数组溢出
接收的功能不可用，需要添加RxTime_Out的自增计时功能，之前有定时中断的时候还有的，现在没了，也用不上了，我就不写了。
*/

void USART3_IRQHandler(void)
{
	static uint8_t i=0;
	
	if (USART_GetITStatus(USART3, USART_IT_RXNE) == SET)		//判断是否是USART1的接收事件触发的中断
	{
		if(RxTime_Out>20)
		{
			RxTime_Out=0;
			RxCount=1;
			
			for(i=0;i<64;i++)
			{
				RxData[i]=0;
			}
			RxData[0] = USART_ReceiveData(USART3);
		}
		else
		{
			RxTime_Out=0;
			RxCount=(RxCount+1)%64;
			RxData[RxCount-1] = USART_ReceiveData(USART3);
		}
	}
	if (USART_GetITStatus(USART3, USART_IT_TC) == SET)		
	{
		TxCount++;
		if(TxCount<TxCount_Total)
		{
			USART_SendData(USART3, TxData[TxCount]);	
		}
		else
		{
			USART_ClearITPendingBit(USART3,USART_IT_TC);
		}
	}
}

void USART_Start_Send(uint8_t Count)
{
	USART_SendData(USART3, TxData[0]);		//将字节数据写入数据寄存器，写入后USART自动生成时序波形
	TxCount_Total = Count;
	TxCount=0;//清除上电自动进入接收中断赋值
}


/**
  * 函    数：串口初始化
  * 参    数：无
  * 返 回 值：无
  */
void Serial_Init(void)
{
	/*开启时钟*/
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);	//开启USART3的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	//开启GPIOB的时钟
	
	/*GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);					//将PB10引脚初始化为复用推挽输出
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);					//将PB11引脚初始化为上拉输入
	
	/*USART初始化*/
	USART_InitTypeDef USART_InitStructure;					//定义结构体变量
	USART_DeInit(USART3);
	USART_InitStructure.USART_BaudRate = 9600;				//波特率
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;	//硬件流控制，不需要
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;	//模式，发送模式和接收模式均选择
	USART_InitStructure.USART_Parity = USART_Parity_No;		//奇偶校验，不需要
	USART_InitStructure.USART_StopBits = USART_StopBits_1;	//停止位，选择1位
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;		//字长，选择8位
	USART_Init(USART3, &USART_InitStructure);				//将结构体变量交给USART_Init，配置USART3
	
	/*中断输出配置*/
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);			//开启串口接收数据的中断
	USART_ITConfig(USART3, USART_IT_TC, ENABLE);
	
	/*NVIC中断分组*/
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);			//配置NVIC为分组2
	
	/*NVIC配置*/
	NVIC_InitTypeDef NVIC_InitStructure;					//定义结构体变量
	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;		//选择配置NVIC的USART3线
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//指定NVIC线路使能
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;		//指定NVIC线路的抢占优先级为1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//指定NVIC线路的响应优先级为1
	NVIC_Init(&NVIC_InitStructure);							//将结构体变量交给NVIC_Init，配置NVIC外设
	
	/*USART使能*/
	USART_Cmd(USART3, ENABLE);								//使能USART3，串口开始运行
}



