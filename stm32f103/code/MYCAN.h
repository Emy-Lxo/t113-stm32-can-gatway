#ifndef __MYCAN_H
#define __MYCAN_H

void MYCAN_Init(void);
void MYCAN_Transmit(CanTxMsg *CAN_Servo);
uint8_t MYCAN_ReceiveFlag(void);
void MYCAN_ReceiveData(CanRxMsg *CAN_Servo);

#endif
