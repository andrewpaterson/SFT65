#include <avr/io.h>
#include <stdio.h>
#include "usart.h"

void USART0_Init(void)
{
    PORTA.DIRSET = PIN0_bm;
    USART0.CTRLB = USART_TXEN_bm;       // TX enable
    USART0.BAUD = 139;					// 139 = 64*CLOCK_PER / 16*115200
}
void USART0_Send_Byte(uint8_t byte)
{
    USART0.TXDATAL = byte;
    while(!(USART0.STATUS & USART_DREIF_bm));
}
void USART0_Print(char *s, uint8_t crlf)
{
	while (*s)
        USART0_Send_Byte(*s++);
    
    if(crlf)
    {
        USART0_Send_Byte(0x0a);
        USART0_Send_Byte(0x0d);
    }
}
void USART0_Print_CRLF(void)
{
	USART0_Send_Byte(0x0a);
	USART0_Send_Byte(0x0d);
}

void USART0_Dump_Buffer(uint8_t *buffer, uint8_t size)
{
	char WrkSpc[40];
	uint8_t i;
	
	for(i=0;i<size;i++)
	{
		sprintf(WrkSpc,"%02X",buffer[i]);
		USART0_Print(WrkSpc,NO_CRLF);
	}
}