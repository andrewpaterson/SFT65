/* 
 * File:   usart.h
 * Author: AndreSchoeman
 *
 * Created on 30 May 2023, 2:16 PM
 */

#ifndef USART_H
#define	USART_H

#ifdef	__cplusplus
extern "C" {
#endif

    
#define NO_CRLF         0
#define WITH_CRLF       1     
    
extern void USART0_Init(void);
extern void USART0_Send_Byte(uint8_t byte);
extern void USART0_Print(char *s,uint8_t crlf);
extern void USART0_Print_CRLF(void);
extern void USART0_Dump_Buffer(uint8_t *buffer, uint8_t size);

#ifdef	__cplusplus
}
#endif

#endif	/* USART_H */

