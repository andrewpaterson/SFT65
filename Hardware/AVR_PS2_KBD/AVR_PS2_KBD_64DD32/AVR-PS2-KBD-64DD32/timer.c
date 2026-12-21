/*
 * File:   timer.c
 * Author: AndreSchoeman
 *
 * Created on 30 May 2023, 1:04 PM
 */


#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdbool.h>
#include "gpio.h"
#include "timer.h"


volatile bool ten_ms_flag = false;
volatile bool hundred_ms_flag = false;
volatile bool one_second_flag = false;


void Timer_TCB0_Init(void)
{
    TCB0.CNT = 0xFFFF - 4000;       // 1ms  0.001 / (1/4000000) = 4000
    TCB0.INTCTRL = TCB_OVF_bm;      // interrupt on overflow
    TCB0.CTRLA = TCB_ENABLE_bm;     // enable
}
// 
ISR(TCB0_INT_vect)
{
    static uint8_t cnt10=0;
    static uint8_t cnt100=0;
    static uint16_t cnt1000=0;

    
    TCB0.INTFLAGS = TCB_OVF_bm;
    TCB0.CNT = 0xFFFF - 4000;
    
     // every 1ms
    

    cnt10++;
    if(cnt10 >= 10)  // every 10ms
    {
        cnt10 = 0;
        ten_ms_flag = true;
    }
    cnt100++;
    if(cnt100 >= 100)	// every 100ms
    {
        cnt100 = 0;
        hundred_ms_flag = true;
		
    }
    cnt1000++;
    if(cnt1000 >= 1000)	// every 1 second
    {
        cnt1000 = 0;
        one_second_flag = true;
    }
    
}