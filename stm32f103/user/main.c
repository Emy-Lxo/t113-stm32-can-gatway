#include "stm32f10x.h"                  // Device header
#include "Delay.h" 
#include "MYCAN.h"

CanRxMsg RXCAN_Servo;

int main(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_13;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;  
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
	
    MYCAN_Init();


	while (1)
	{
		if (MYCAN_ReceiveFlag())
		{
			MYCAN_ReceiveData(&RXCAN_Servo);

			if (RXCAN_Servo.RTR == CAN_RTR_DATA)
			{
				if (RXCAN_Servo.IDE == CAN_Id_Standard && RXCAN_Servo.StdId == 0x123)
				{	
					GPIO_ResetBits(GPIOC, GPIO_Pin_13);  
					Delay_ms(500);                       
					GPIO_SetBits(GPIOC, GPIO_Pin_13);    
					Delay_ms(500);		
				}
			}
		}
	}
}
