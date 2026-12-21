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


volatile unsigned char key_buffer[64];
volatile unsigned char key_buffer_head = 0;
volatile unsigned char key_buffer_tail = 0;

volatile unsigned char bits_received = 0;
volatile unsigned char ladder = 0x01;
volatile unsigned char received_byte = 0;
volatile unsigned char timer_started = false;


ISR (INT1_vect)          //External interrupt 1 ISR
{
	PORTD |= 0x02;
	if(key_buffer_head != key_buffer_tail)	// do we have keys from the keyboard to load?
	{
		PORTB = key_buffer[key_buffer_tail++];		// send the key data to PORTB
		if(key_buffer_tail >= 64) key_buffer_tail = 0;
	}
	else
		PORTB = 0x00;				// clear the key data on PORTB
	PORTD &= 0xFD;
}

ISR (INT0_vect)          
{
	unsigned char temp;
	
	PORTD |= 0x01;
	if(bits_received >=1 && bits_received <9)
	{
		
		if(PIND & _BV(PD5)) received_byte |= ladder;
		ladder = ladder << 1;
	}
	
	bits_received++;
	if(bits_received == 1)
	{
		TCCR0B = _BV(CS02);		//	set prescaler div 128 and start the timer
		timer_started = true;
	}
	if(bits_received >= 11)
	{
		bits_received = 0;
		temp = Convert_Keyboard_Code(received_byte);
		if(temp)
		{
			key_buffer[key_buffer_head++] = temp;
			if(key_buffer_head >= 64) key_buffer_head = 0;	
		}
		received_byte = 0;
		ladder = 0x01;
		TCCR0B = 0;			// stop timer
		TCNT0 = 0;
		timer_started = false;
	}
	PORTD &= 0xFE;	

}

int main(void)
{
	setupPorts();
	MCUCR |= 0x0A;		// falling edge interrupt on INT0 and INT1
	GIMSK |= 0xC0;		// enable INT0 and INT1
	
	sei();
	
    while (1) 
    {
		if(timer_started == true)
		{
			if(TCNT0 > 80)	// more than 1ms
			{
				bits_received = 0;
				received_byte = 0;
				ladder = 0x01;
				TCCR0B = 0;			// stop timer
				TCNT0 = 0;
				timer_started = false;
				key_buffer[key_buffer_head++] = 0x01;				// a 1 indicates we enter this code
				if(key_buffer_head >= 64) key_buffer_head = 0;
			}
		}
    }
}
void setupPorts(void)
{

	//PORT B:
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

	DDRB  = 0b11111111;
	PORTB = 0b00000000;

	//PORT D:
	//
	//PIN       I/O         P/UP        Description
	//===========================================================
	//Px0:      OUTPUT      N/A         test output
	//Px1:      OUTPUT      N/A         test output
	//Px2:      INPUT       N/A         PS2 CLK
	//Px3:      INPUT       N/A         read from CPU
	//Px4:      INPUT       N/A
	//Px5:      INPUT       N/A         PS2 Data
	//Px6:      INPUT       N/A         
	//Px7:      INPUT       N/A         

	DDRD  = 0b00000011;
	PORTD = 0b00000000;		// PS2 CLK/DATA have external pull-ups so disable the internal ones

	return;
}

unsigned char Convert_Keyboard_Code(unsigned char key)
{
	static unsigned char ctrl_key = 0;
	static unsigned char shift_key = 0;
	static unsigned char esc_key = 0;
	static unsigned char alt_key = 0;
	
	static unsigned char drop_next_key = 0;
//	static unsigned char special_key = 0;
	unsigned char return_key = 0;
	
	if(drop_next_key)
	{
		drop_next_key = 0;
		
		switch(key)
		{
			case 0x12 :		// LEFT SHIFT
			case 0x59 : 	shift_key = 0; break;	// RIGHT SHIFT
			case 0x14 : 	ctrl_key = 0;  break;	// LEFT CTRL
			case 0x11 : 	alt_key = 0;   break;	// LEFT ALT
			case 0x76 :   	esc_key = 0;   break;	// ESC 
		}
		return(0);
	}
	
	switch(key)
	{
		case 0x12 :								// LEFT SHIFT
		case 0x59 : shift_key = 1;  return(0);	// RIGHT SHIFT
		case 0x14 : ctrl_key  = 1;  return(0);	// LEFT CTRL
		case 0x11 : alt_key   = 1;  return(0);	// LEFT ALT
		case 0x76 : esc_key   = 1;  return(0);	// ESC
		
		case 0xF0 : 
		case 0xE0 : drop_next_key = 1; return(0);
		default : break;
	}
	
	if(shift_key == 1)
	{
		//shift_key = 0;
		
		switch(key)
		{
			case 0x1C : return_key = 'a'; break;
			case 0x32 : return_key = 'b'; break;
			case 0x21 : return_key = 'c'; break;
			case 0x23 : return_key = 'd'; break;
			case 0x24 : return_key = 'e'; break;
			case 0x2B : return_key = 'f'; break;
			case 0x34 : return_key = 'g'; break;
			case 0x33 : return_key = 'h'; break;
			case 0x43 : return_key = 'i'; break;
			case 0x3B : return_key = 'j'; break;
			case 0x42 : return_key = 'k'; break;
			case 0x4B : return_key = 'l'; break;
			case 0x3A : return_key = 'm'; break;
			case 0x31 : return_key = 'n'; break;
			case 0x44 : return_key = 'o'; break;
			case 0x4D : return_key = 'p'; break;
			case 0x15 : return_key = 'q'; break;
			case 0x2D : return_key = 'r'; break;
			case 0x1B : return_key = 's'; break;
			case 0x2C : return_key = 't'; break;
			case 0x3C : return_key = 'u'; break;
			case 0x2A : return_key = 'v'; break;
			case 0x1D : return_key = 'w'; break;
			case 0x22 : return_key = 'x'; break;
			case 0x35 : return_key = 'y'; break;
			case 0x1A : return_key = 'z'; break;
			
			case 0x0E : return_key = '~'; break;
			case 0x4E : return_key = '_'; break;
			case 0x55 : return_key = '+'; break;
			case 0x5D : return_key = '|'; break;
			
			case 0x54 : return_key = '{'; break;
			case 0x5B : return_key = '}'; break;
			case 0x4C : return_key = ':'; break;

			case 0x45 : return_key = ')'; break;
			case 0x16 : return_key = '!'; break;
			case 0x1E : return_key = '@'; break;
			case 0x26 : return_key = '#'; break;
			case 0x25 : return_key = '$'; break;
			case 0x2E : return_key = '%'; break;
			case 0x36 : return_key = '^'; break;
			case 0x3D : return_key = '&'; break;
			case 0x3E : return_key = '*'; break;
			case 0x46 : return_key = '('; break;
			
			case 0x52 : return_key = '"'; break;
			case 0x41 : return_key = '<'; break;
			case 0x49 : return_key = '>'; break;
			case 0x4A : return_key = '?'; break;
			
			default : return_key = 0; break;
		}
		return(return_key);
	}
	if(ctrl_key == 1)
	{
		//ctrl_key = 0;
		switch(key)
		{
			case 0x1C : return_key = 128; break;	// CTRL-A
			case 0x32 : return_key = 129; break;
			case 0x21 : return_key = 130; break;
			case 0x23 : return_key = 131; break;
			case 0x24 : return_key = 132; break;
			case 0x2B : return_key = 133; break;
			case 0x34 : return_key = 134; break;
			case 0x33 : return_key = 135; break;
			case 0x43 : return_key = 136; break;
			case 0x3B : return_key = 137; break;
			case 0x42 : return_key = 138; break;
			case 0x4B : return_key = 139; break;
			case 0x3A : return_key = 140; break;
			case 0x31 : return_key = 141; break;
			case 0x44 : return_key = 142; break;
			case 0x4D : return_key = 143; break;
			case 0x15 : return_key = 144; break;
			case 0x2D : return_key = 145; break;
			case 0x1B : return_key = 146; break;
			case 0x2C : return_key = 147; break;
			case 0x3C : return_key = 148; break;
			case 0x2A : return_key = 149; break;
			case 0x1D : return_key = 150; break;
			case 0x22 : return_key = 151; break;
			case 0x35 : return_key = 152; break;
			case 0x1A : return_key = 153; break;	// CTRL-Z
		
			default : return_key = 0; break;
		}
		return(return_key);
	}
	if(alt_key == 1)
	{
		//alt_key = 0;
		switch(key)
		{
			case 0x1C : return_key = 160; break;	// ALT-A
			case 0x32 : return_key = 161; break;
			case 0x21 : return_key = 162; break;
			case 0x23 : return_key = 163; break;
			case 0x24 : return_key = 164; break;
			case 0x2B : return_key = 165; break;
			case 0x34 : return_key = 166; break;
			case 0x33 : return_key = 167; break;
			case 0x43 : return_key = 168; break;
			case 0x3B : return_key = 169; break;
			case 0x42 : return_key = 170; break;
			case 0x4B : return_key = 171; break;
			case 0x3A : return_key = 172; break;
			case 0x31 : return_key = 173; break;
			case 0x44 : return_key = 174; break;
			case 0x4D : return_key = 175; break;
			case 0x15 : return_key = 176; break;
			case 0x2D : return_key = 177; break;
			case 0x1B : return_key = 178; break;
			case 0x2C : return_key = 179; break;
			case 0x3C : return_key = 180; break;
			case 0x2A : return_key = 181; break;
			case 0x1D : return_key = 182; break;
			case 0x22 : return_key = 183; break;
			case 0x35 : return_key = 184; break;
			case 0x1A : return_key = 185; break;	// ALT-Z
			
			default : return_key = 0; break;
		}
		return(return_key);
	}
	if(esc_key == 1)
	{
		//esc_key = 0;
		switch(key)
		{
			case 0x1C : return_key = 192; break;	// ESC-A
			case 0x32 : return_key = 193; break;
			case 0x21 : return_key = 194; break;
			case 0x23 : return_key = 195; break;
			case 0x24 : return_key = 196; break;
			case 0x2B : return_key = 197; break;
			case 0x34 : return_key = 198; break;
			case 0x33 : return_key = 199; break;
			case 0x43 : return_key = 200; break;
			case 0x3B : return_key = 201; break;
			case 0x42 : return_key = 202; break;
			case 0x4B : return_key = 203; break;
			case 0x3A : return_key = 204; break;
			case 0x31 : return_key = 205; break;
			case 0x44 : return_key = 206; break;
			case 0x4D : return_key = 207; break;
			case 0x15 : return_key = 208; break;
			case 0x2D : return_key = 209; break;
			case 0x1B : return_key = 210; break;
			case 0x2C : return_key = 211; break;
			case 0x3C : return_key = 212; break;
			case 0x2A : return_key = 213; break;
			case 0x1D : return_key = 214; break;
			case 0x22 : return_key = 215; break;
			case 0x35 : return_key = 216; break;
			case 0x1A : return_key = 217; break;	// ESC-Z
			
			default : return_key = 0; break;
		}
		return(return_key);
	}
	
	switch(key)
	{
		case 0x1C : return_key = 'A'; break;		
		case 0x32 : return_key = 'B'; break;
		case 0x21 : return_key = 'C'; break;
		case 0x23 : return_key = 'D'; break;
		case 0x24 : return_key = 'E'; break;
		case 0x2B : return_key = 'F'; break;
		case 0x34 : return_key = 'G'; break;
		case 0x33 : return_key = 'H'; break;
		case 0x43 : return_key = 'I'; break;
		case 0x3B : return_key = 'J'; break;
		case 0x42 : return_key = 'K'; break;
		case 0x4B : return_key = 'L'; break;
		case 0x3A : return_key = 'M'; break;
		case 0x31 : return_key = 'N'; break;
		case 0x44 : return_key = 'O'; break;
		case 0x4D : return_key = 'P'; break;
		case 0x15 : return_key = 'Q'; break;
		case 0x2D : return_key = 'R'; break;
		case 0x1B : return_key = 'S'; break;
		case 0x2C : return_key = 'T'; break;
		case 0x3C : return_key = 'U'; break;
		case 0x2A : return_key = 'V'; break;
		case 0x1D : return_key = 'W'; break;
		case 0x22 : return_key = 'X'; break;
		case 0x35 : return_key = 'Y'; break;
		case 0x1A : return_key = 'Z'; break;	
		
		case 0x0E : return_key = '`'; break;	
		case 0x4E : return_key = '-'; break;	
		case 0x55 : return_key = '='; break;	
		case 0x5D : return_key = '\\'; break;	
		case 0x66 : return_key = 0x08; break;	// BACK SPACE
		case 0x29 : return_key = ' '; break;	
		case 0x0D : return_key = 0x09; break;	// TAB
		case 0x58 : return_key = 0x01; break;	// CAPS
		
		
		case 0x14 : return_key = 0x02; break;	// LEFT CTRL
		case 0x11 : return_key = 0x03; break;	// LEFT ALT
		case 0x5A : return_key = 0x0D; break;	// ENTER
		case 0x76 : return_key = 0x1B; break;   // ESCAPE
		case 0x75 : return_key = 0x04; break;	// UP ARROW
		case 0x6B : return_key = 0x05; break;	// LEFT ARROW
		case 0x72 : return_key = 0x06; break;	// DOWN ARROW
		case 0x74 : return_key = 0x07; break;	// RIGHT ARROW
		case 0x54 : return_key = '['; break; 
		case 0x5B : return_key = ']'; break;	
		case 0x4C : return_key = ';'; break;	

		case 0x45 : return_key = '0'; break;	
		case 0x16 : return_key = '1'; break;
		case 0x1E : return_key = '2'; break;
		case 0x26 : return_key = '3'; break;
		case 0x25 : return_key = '4'; break;
		case 0x2E : return_key = '5'; break;
		case 0x36 : return_key = '6'; break;
		case 0x3D : return_key = '7'; break;
		case 0x3E : return_key = '8'; break;
		case 0x46 : return_key = '9'; break;	


		
		case 0x52 : return_key = '\''; break;	
		case 0x41 : return_key = ','; break;	
		case 0x49 : return_key = '.'; break;	
		case 0x4A : return_key = '/'; break;	
		
		case 0x05 : return_key = 224; break;	// F1
		case 0x06 : return_key = 225; break;	// F2
		case 0x04 : return_key = 226; break;	// F3
		case 0x0C : return_key = 227; break;	// F4
		case 0x03 : return_key = 228; break;	// F5
		case 0x0B : return_key = 229; break;	// F6
		case 0x83 : return_key = 230; break;	// F7
		case 0x0A : return_key = 231; break;	// F8
		case 0x01 : return_key = 232; break;	// F9
		case 0x09 : return_key = 233; break;	// F10
		case 0x78 : return_key = 234; break;	// F11
		case 0x07 : return_key = 235; break;	// F12
		
		
		default : return_key = 0; break;

	}
	return(return_key);
}


	
	
	

