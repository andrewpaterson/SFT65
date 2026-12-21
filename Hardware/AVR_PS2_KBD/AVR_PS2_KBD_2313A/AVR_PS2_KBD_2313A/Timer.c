#include <avr/io.h>
#include <avr/interrupt.h>
    
#include "timer.h"



volatile unsigned char one_second_flag = FALSE;
volatile unsigned char one_milisecond_flag = FALSE;
volatile unsigned char one_hundred_milisecond_flag = FALSE;







void Start_Timer0(void)
{
	TCCR0A = 0;
	TCNT0 = 0;
    TCCR0B = _BV(CS01)|_BV(CS00);	//	set prescaler div 64
//	TCNT0 = 131; // 1ms (8000000 div 64 = 125000) div 125 = 1000 ... 256-125 = 131
//  	TIMSK0 |= _BV(TOIE0);
	return;
}
void Stop_Timer0(void)
{
	TCCR0B = 0;
	TCNT0 = 0;
	return;
}






