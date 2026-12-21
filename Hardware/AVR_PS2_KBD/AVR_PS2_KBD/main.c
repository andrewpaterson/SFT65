/*
 * AVR_PS2_KBD.c
 *
 * Created: 11/09/2021 2:51:11 PM
 * Author : Andre
 */ 

#include <avr/io.h>
#include <avr/interrupt.h>


#define true  1
#define false 0


void setupPorts(void);

unsigned char Convert_Keyboard_Code(unsigned char key);

void Key_Push(unsigned char key);
unsigned char Key_Pop(void);
unsigned char Key_Peek(void);

volatile unsigned char key_buffer[64];
volatile unsigned char key_buffer_head = 0;
volatile unsigned char key_buffer_tail = 0;

volatile  unsigned char key_ready_for_CPU = 0;


unsigned char key_stack[16];
unsigned char key_stack_index = 0;


volatile unsigned char bits_received = 0;
volatile unsigned char ladder = 0x01;
volatile unsigned char received_byte = 0;
volatile unsigned char timer_started = false;


ISR (EXT_INT0_vect, ISR_NOBLOCK)          //External interrupt_zero ISR
{
	
	if(bits_received >=1 && bits_received <9)
	{
		if(PINB & _BV(PB0)) received_byte |= ladder;
		ladder = ladder << 1;
	}
	
	bits_received++;
	if(bits_received == 1)
	{
		TCNT0 = 0;
		TCCR0B = _BV(CS01)|_BV(CS00);	//	set prescaler div 64 and start timer
		timer_started = true;
	}
	if(bits_received >= 11) 
	{
		bits_received = 0;
		key_buffer[key_buffer_head++] = received_byte;
		if(key_buffer_head >= 64) key_buffer_head = 0;
		received_byte = 0;
		ladder = 0x01;
		TCCR0B = 0;			// stop timer
		TCNT0 = 0;
		timer_started = false;
	}
}
ISR (PCINT1_vect, ISR_NOBLOCK)          // Pin change PCINT1 ISR...for PB1
{
//	PCMSK1 = 0x00;		// disable pin change interrupt on PB1
	if(key_buffer_head != key_buffer_tail)	// do we have keys from the keyboard to load?
	{
		PORTA = key_buffer[key_buffer_tail++];		// send the key data to PORTA
		if(key_buffer_tail >= 64) key_buffer_tail = 0;
	}
	else
		PORTA = 0x00;				// clear the key data on PORTA
	
//	GIFR |= 0x20;		// clear any pending pin change interrupts
//	PCMSK1 |= 0x02;		// enable pin change interrupt on PB1	
		
}

int main(void)
{
    
	setupPorts();
	
	
	MCUCR |= 0x02;		// falling edge interrupt on INT0
	GIMSK |= 0x60;		// enable INT0 and PCIE1
	
	PCMSK1 |= 0x02;		// enable pin change interrupt on PB1
	
	sei();
	
	
	
    while (1) 
    {
		/*
		if((GIFR & 0x20) == 0x20)
		{
			if(key_buffer_head != key_buffer_tail)	// do we have keys from the keyboard to load?
			{
	
				PORTA = key_buffer[key_buffer_tail++];		// send the key data to PORTA
				if(key_buffer_tail >= 64) key_buffer_tail = 0;
			}
			else
				PORTA = 0x00;				// clear the key data on PORTA			
				GIFR |= 0x20; 
		}
		*/
		if(timer_started == true)
		{
			if(TCNT0 > 125)	// more than 1ms
			{
				bits_received = 0;
				received_byte = 0;
				ladder = 0x01;
				TCCR0B = 0;			// stop timer
				TCNT0 = 0;
				timer_started = false;
			}
		}
    }
}
void setupPorts(void)
{

	//PORT A:
	//
	//PIN       I/O         P/UP        Description
	//===========================================================
	//Px0:      OUTPUT      N/A         KBD Data0
	//Px1:      OUTPUT      N/A         
	//Px2:      OUTPUT      N/A         
	//Px3:      OUTPUT      N/A         
	//Px4:      OUTPUT      N/A         
	//Px5:      OUTPUT      N/A         
	//Px6:      OUTPUT      N/A         
	//Px7:      OUTPUT      N/A         KBD Data7

	DDRA  = 0b11111111;
	PORTA = 0b00000000;

	//PORT B:
	//
	//PIN       I/O         P/UP        Description
	//===========================================================
	//Px0:      INPUT       N/A         PS2 Data
	//Px1:      INPUT       N/A         read from CPU
	//Px2:      INPUT       N/A         PS2 CLK
	//Px3:      INPUT       N/A         RESET (can't use as I/O otherwise ISP not usable)
	//Px4:      INPUT       N/A
	//Px5:      INPUT       N/A         
	//Px6:      INPUT       N/A         
	//Px7:      INPUT       N/A         

	DDRB  = 0b00000000;
	PORTB = 0b00000000;		// PS2 CLK/DATA have external pull-ups so disable the internal ones

	return;
}
unsigned char Convert_Keyboard_Code(unsigned char key)
{
	static unsigned char ctrl_shft_alt_key = 0;
	static unsigned char drop_this_key = 0;
	static unsigned char last_special_key = 0;
	unsigned char return_key = 0;
	
	if(drop_this_key)
	{
		
		drop_this_key = 0;
		if(key == last_special_key)
		{
			ctrl_shft_alt_key = 0;
			last_special_key = 0;
		}
		return(0);
	}
	
	
	
	switch(key)
	{
		case 0x12 : ctrl_shft_alt_key = 0x40; last_special_key = key; return(0);	// LEFT SHIFT
		case 0x59 : ctrl_shft_alt_key = 0x40; last_special_key = key; return(0);	// RIGHT SHIFT 

		case 0x14 : ctrl_shft_alt_key = 0x80; last_special_key = key; return(0);	// LEFT CTRL
		case 0x11 : ctrl_shft_alt_key = 0xC0; last_special_key = key; return(0);	// LEFT ALT
		
		case 0xF0 : drop_this_key = 1; return(0);
		case 0xE0 : drop_this_key = 1; return(0);
		default : break;
	}
	
	
	
	switch(key)
	{
		case 0x1C : return_key = 1; break;		// 'A'
		case 0x32 : return_key = 2; break;
		case 0x21 : return_key = 3; break;
		case 0x23 : return_key = 4; break;
		case 0x24 : return_key = 5; break;
		case 0x2B : return_key = 6; break;
		case 0x34 : return_key = 7; break;
		case 0x33 : return_key = 8; break;
		case 0x43 : return_key = 9; break;
		case 0x3B : return_key = 10; break;
		case 0x42 : return_key = 11; break;
		case 0x4B : return_key = 12; break;
		case 0x3A : return_key = 13; break;
		case 0x31 : return_key = 14; break;
		case 0x44 : return_key = 15; break;
		case 0x4D : return_key = 16; break;
		case 0x15 : return_key = 17; break;
		case 0x2D : return_key = 18; break;
		case 0x1B : return_key = 19; break;
		case 0x2C : return_key = 20; break;
		case 0x3C : return_key = 21; break;
		case 0x2A : return_key = 22; break;
		case 0x1D : return_key = 23; break;
		case 0x22 : return_key = 24; break;
		case 0x35 : return_key = 25; break;
		case 0x1A : return_key = 26; break;	// 'Z'
		
		case 0x0E : return_key = 27; break;	// '`'
		case 0x4E : return_key = 28; break;	// '-'
		case 0x55 : return_key = 29; break;	// '='
		case 0x5D : return_key = 30; break;	// '\'
		case 0x66 : return_key = 31; break;	// BACK SPACE
		case 0x29 : return_key = 32; break;	// SPACE
		case 0x0D : return_key = 33; break;	// TAB
		case 0x58 : return_key = 34; break;	// CAPS
		
		//case 0x : return_key = 36; break;	// 
		
		case 0x14 : return_key = 37; break;	// LEFT CTRL
		case 0x11 : return_key = 38; break;	// LEFT ALT
		case 0x5A : return_key = 39; break;	// ENTER
		case 0x76 : return_key = 40; break; // ESCAPE
		case 0x75 : return_key = 41; break;	// UP ARROW
		case 0x6B : return_key = 42; break;	// LEFT ARROW
		case 0x72 : return_key = 43; break; // DOWN ARROW
		case 0x74 : return_key = 44; break; // RIGHT ARROW
		case 0x54 : return_key = 45; break; // '['	
		case 0x5B : return_key = 46; break;	// ']'
		case 0x4C : return_key = 47; break;	// ';'

		case 0x45 : return_key = 48; break;	// '0'
		case 0x16 : return_key = 49; break;
		case 0x1E : return_key = 50; break;
		case 0x26 : return_key = 51; break;
		case 0x25 : return_key = 52; break;
		case 0x2E : return_key = 53; break;
		case 0x36 : return_key = 54; break;
		case 0x3D : return_key = 55; break;
		case 0x3E : return_key = 56; break;
		case 0x46 : return_key = 57; break;	// '9'


		//case 0x : return_key = 58; break;	// 
		case 0x52 : return_key = 59; break;	// '''
		case 0x41 : return_key = 60; break;	// ','
		case 0x49 : return_key = 61; break;	// '.'
		case 0x4A : return_key = 62; break;	// '/'
		//case 0x : return_key = 63; break;	// 
		
		default : return_key = 0; break;

	}
	if(ctrl_shft_alt_key) return_key |= ctrl_shft_alt_key;
	return(return_key);
}
void Key_Push(unsigned char key)
{
	key_stack[key_stack_index++] = key;
	if(key_stack_index >=8) key_stack_index = 7;	// range check
}
unsigned char Key_Pop(void)
{
	unsigned char key;
	
	key = key_stack[key_stack_index];
	key_stack[key_stack_index] = 0;
	if(key_stack_index > 0) key_stack_index--;	// range check
	return(key);
}
unsigned char Key_Peek(void)
{
	return(key_stack[key_stack_index]);
}


	
	
	

