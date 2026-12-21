/*
 * AVR-PS2-KBD-64DD32.c
 *
 * Created: 28/05/2024 2:40:29 PM
 * Author : Andre
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdbool.h>
#include "usart.h"
#include "gpio.h"
#include "timer.h"




int main(void)
{
	bool toggle;
	
	toggle = false;
	
	GPIO_Init();
    USART0_Init();
	Timer_TCB0_Init();
	
	GPIO_PortA_Interrupt_Init();
	
	sei();      // Enable Global Interrupts
	
    while (1) 
    {
		if(one_second_flag == true)
		{
			one_second_flag = false;
			/*
			if(toggle == false)
			{
				GPIO_GPIO_STATUS_LED_OFF();
			}
			else
			{
				GPIO_GPIO_STATUS_LED_ON();
			}
			toggle = !toggle;
			*/
		}
		
    }
}



