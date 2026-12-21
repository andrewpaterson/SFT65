/* 
 * File:   gpio.h
 * Author: AndreSchoeman
 *
 * Created on 31 May 2023, 8:53 AM
 */

#ifndef GPIO_H
#define	GPIO_H

#ifdef	__cplusplus
extern "C" {
#endif


// PA2 STATUS LED
// PA3 PS2 DATA
// PA4 PS2 CLK

#define GPIO_PS2_DATA	0x08
#define GPIO_PS2_CLK	0x10

// PD1 65816 READ STROBE
#define GPIO_65816_READ		0x02

// PD4 65816 DATA BUS BIT 4
// PD5 65816 DATA BUS BIT 5
// PD6 65816 DATA BUS BIT 6
// PD7 65816 DATA BUS BIT 7

#define GPIO_65816_DATA4	0x10
#define GPIO_65816_DATA5	0x20
#define GPIO_65816_DATA6	0x40
#define GPIO_65816_DATA7	0x80


// PC0  65816 DATA BUS BIT 0
// PC1  65816 DATA BUS BIT 1
// PC2  65816 DATA BUS BIT 2
// PC3  65816 DATA BUS BIT 3

#define GPIO_65816_DATA0	0x01
#define GPIO_65816_DATA1	0x02
#define GPIO_65816_DATA2	0x04
#define GPIO_65816_DATA3	0x08


#define GPIO_STATUS_LED						0x04		// PA2
#define GPIO_GPIO_STATUS_LED_ON()			PORTA_OUTCLR = GPIO_STATUS_LED
#define GPIO_GPIO_STATUS_LED_OFF()			PORTA_OUTSET = GPIO_STATUS_LED





extern void GPIO_Init(void);

extern void GPIO_PortA_Interrupt_Init(void);
  

#ifdef	__cplusplus
}
#endif

#endif	/* GPIO_H */

