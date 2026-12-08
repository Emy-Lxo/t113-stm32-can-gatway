#include "stm32f10x.h"                  // Device header

void MYCAN_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_CAN1, ENABLE);
	
	GPIO_InitTypeDef GPIO_Struct;
	GPIO_Struct.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_Struct.GPIO_Pin = GPIO_Pin_12;
	GPIO_Struct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_Struct);
	
	GPIO_Struct.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_Struct.GPIO_Pin = GPIO_Pin_11;
	GPIO_Struct.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_Struct);
	
	CAN_InitTypeDef CAN_Struct;	
	CAN_Struct.CAN_Mode = CAN_Mode_Normal;
	CAN_Struct.CAN_Prescaler = 4;		//波特率 = 36M/ Prescaler/ (1 +  BS1 +  BS2) = 1M
	CAN_Struct.CAN_BS1 = CAN_BS1_5tq;
	CAN_Struct.CAN_BS2 = CAN_BS2_3tq;
	CAN_Struct.CAN_SJW = CAN_SJW_1tq;
	CAN_Struct.CAN_ABOM = DISABLE;
	CAN_Struct.CAN_AWUM = DISABLE;
	CAN_Struct.CAN_NART = DISABLE;
	CAN_Struct.CAN_RFLM = DISABLE;
	CAN_Struct.CAN_TTCM = DISABLE;
	CAN_Struct.CAN_TXFP = DISABLE;
	CAN_Init(CAN1, &CAN_Struct);
	
	CAN_FilterInitTypeDef CAN_FilterStruct;
	CAN_FilterStruct.CAN_FilterNumber = 0;
	CAN_FilterStruct.CAN_FilterMode = CAN_FilterMode_IdMask;
	CAN_FilterStruct.CAN_FilterScale = CAN_FilterScale_32bit;
	CAN_FilterStruct.CAN_FilterIdHigh = 0x123 << 5;      /* 标准帧 ID 在 bit15~bit5 */
	CAN_FilterStruct.CAN_FilterIdLow = 0x0000;
	CAN_FilterStruct.CAN_FilterMaskIdHigh = 0x7FF << 5;  /* 11 位全比较 */
	CAN_FilterStruct.CAN_FilterMaskIdLow = 0x0000;
	CAN_FilterStruct.CAN_FilterFIFOAssignment = CAN_Filter_FIFO0;
	CAN_FilterStruct.CAN_FilterActivation = ENABLE;
	CAN_FilterInit(&CAN_FilterStruct);
}

void MYCAN_Transmit(CanTxMsg *CAN_Servo)
{
	uint8_t Transmit_Status = CAN_Transmit(CAN1, CAN_Servo);
	uint32_t Time = 0;
	while (CAN_TransmitStatus(CAN1, Transmit_Status) != CAN_TxStatus_Ok)
	{
		Time ++;
		if (Time > 100000)
		{
			break;
		}
	}
}

uint8_t MYCAN_ReceiveFlag(void)
{
	if (CAN_MessagePending(CAN1, CAN_FIFO0) > 0)
	{
		return 1;
	}
	return 0;
}

void MYCAN_ReceiveData(CanRxMsg *CAN_Servo)
{
	CAN_Receive(CAN1, CAN_FIFO0, CAN_Servo);
}
