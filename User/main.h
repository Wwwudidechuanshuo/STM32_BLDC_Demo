#ifndef MAIN_H
#define MAIN_H
#include "stm32f10x.h"                  // Device header


//****************************/BLDC
void six_step_commutation(void);
void BLDC_starting(void);
void wait_zero_point(void);
void wait_30_degrees(void);
void key_control(void);

extern uint8_t Phase;	
extern uint8_t BLDC_state;
extern uint16_t ADC_compare;
extern uint16_t PWM_pulse;
extern uint32_t count_360_d;
extern uint32_t count_30_d;
extern uint32_t count_start_time;
extern uint32_t count_60_d;
extern uint16_t count_phase;
extern uint16_t REG_30_d;
extern uint8_t key_last;
extern uint16_t key_count;


//****************************/Delay
void Delay_us(uint32_t us);
void Delay_ms(uint32_t ms);
void Delay_s(uint32_t s);

//****************************/USART
void Serial_Init(void);
void USART_Start_Send(uint8_t Count);

extern uint16_t RxTime_Out;
extern uint8_t RxData[64],TxData[128];		
extern uint8_t RxCount,TxCount;
extern uint8_t TxCount_Total;
//****************************/ADC
extern uint16_t AD_Value[4],AD_Value_Buffer[4];

void User_ADC_Init(void);

//****************************/TIM1
void TIM1_PWM_Init(void);

       


#endif
