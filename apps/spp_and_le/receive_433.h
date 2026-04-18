#ifndef _RECEIVE_433_H
#define _RECEIVE_433_H

#include "gpio.h"

#define LOGE 1

//#define DATA_433    	    (JL_PORTB->IN & BIT(5))

#define PIN_433_INIT()     do{\
							JL_PORTB->PU |= BIT(4),/*开启上拉*/\
							JL_PORTB->PD &= ~BIT(4),/*关闭下拉*/\
							JL_PORTB->DIE |= BIT(4),/*输入允许*/\
							JL_PORTB->DIR |= BIT(4);/*设为输入*/\
					    	}while(0)
void timer0_handle(void);
extern u8 Addr_FLAG;
extern unsigned char Rf_Address[4];
extern void HI_EraseAddress(void);

#endif
