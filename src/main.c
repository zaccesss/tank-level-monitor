/*
 * Tank level monitor for an ATmega164P at 20 MHz.
 *
 * Reads the level of a 500 litre tank, runs the pump between two levels, flashes
 * an alarm when the tank is nearly empty and reports to a PC over a serial link.
 *
 * SPDX-License-Identifier: MIT
 */

#define F_CPU 20E6
#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdio.h>
#include <string.h>

/*---------------- what the tank needs ----------------*/
#define Tank_Size_L 500UL
#define Pump_On_Below_Pct 20
#define Pump_Off_Above_Pct 80
#define Alarm_Below_Pct 10
#define Pump_Test_Seconds 5
#define Status_Ticks 4					// a status line every 4 control ticks, which is 2 s
#define Baud_Rate 9600UL				// UL because 16 x 9600 overflows a 16 bit integer
#define Baud_Register_Value ((F_CPU / (16 * Baud_Rate)) - 1)	// 129.2, stored as 129: 9615 baud and 0.16% fast
#define Command_Test 'T'
#define Command_Status '?'
#define Printable_First ' '				// only characters from space to tilde are echoed
#define Printable_Last '~'

/*---------------- times and ranges ----------------*/
#define Timer0_Compare 124				// 125 counts of 3.2 us make a 400 us beat
#define Base_Counts_Per_Quarter 625		// 625 beats make 250 ms
#define ADC_Max 1023UL					// a full 10 bit reading is a full tank
#define PWM_Top 255
#define Percent_Full 100
#define Pump_Off_Pct 0
#define Pct_Per_Digit 10
#define Max_Digit 9
#define Quarters_Per_Tick 2				// the level is read every 500 ms
#define UART_Buffer_Size 40				// the longest line is 29 characters and its terminating zero
#define Quarters_Per_Second 4
#define Pump_Test_Ticks (Pump_Test_Seconds * Quarters_Per_Second + 1)	// a press can land just before a tick, one extra keeps the test at 5 s or more
#define Debounce_Counts 50				// 50 beats lock a button out for 20 ms

/*---------------- pins ----------------*/
#define Red_LED PB3						// the alarm
#define Yellow_LED PD5					// the pump, on OC1A so Timer1 can drive it
#define SW1 PD2							// pump test, low when pressed
#define SW2 PD3							// alarm off, low when pressed
#define LED_Segment_OP 0b01111111		// PC0 to PC6 are segments A to G
#define Level_Channel (1<<MUX1)			// the level sensor is on ADC2
#define ADC_Digital_Inputs_Off 0xFF

// each name is also its bit number on port C
enum{Segment_A, Segment_B, Segment_C, Segment_D, Segment_E, Segment_F, Segment_G};

// PORTC = Digits[n] shows the digit n
const uint8_t Digits[Max_Digit + 1] = {
	/*0*/ 1<<Segment_A | 1<<Segment_B | 1<<Segment_C | 1<<Segment_D | 1<<Segment_E | 1<<Segment_F,
	/*1*/ 1<<Segment_B | 1<<Segment_C,
	/*2*/ 1<<Segment_A | 1<<Segment_B | 1<<Segment_D | 1<<Segment_E | 1<<Segment_G,
	/*3*/ 1<<Segment_A | 1<<Segment_B | 1<<Segment_C | 1<<Segment_D | 1<<Segment_G,
	/*4*/ 1<<Segment_B | 1<<Segment_C | 1<<Segment_F | 1<<Segment_G,
	/*5*/ 1<<Segment_A | 1<<Segment_C | 1<<Segment_D | 1<<Segment_F | 1<<Segment_G,
	/*6*/ 1<<Segment_A | 1<<Segment_C | 1<<Segment_D | 1<<Segment_E | 1<<Segment_F | 1<<Segment_G,
	/*7*/ 1<<Segment_A | 1<<Segment_B | 1<<Segment_C,
	/*8*/ 1<<Segment_A | 1<<Segment_B | 1<<Segment_C | 1<<Segment_D | 1<<Segment_E | 1<<Segment_F | 1<<Segment_G,
	/*9*/ 1<<Segment_A | 1<<Segment_B | 1<<Segment_C | 1<<Segment_D | 1<<Segment_F | 1<<Segment_G,
};

/*---------------- shared with the interrupts ----------------*/
// volatile because an interrupt can change them at any moment
// each is one byte, which this chip reads or writes in one instruction
volatile uint8_t Quarter_Flag = 0;		// raised every 250 ms
volatile uint8_t Test_Request = 0;
volatile uint8_t Silence_Request = 0;
volatile char Rx_Command = 0;			// the last character from the PC, 0 once handled
volatile uint8_t SW1_Lockout = 0;		// beats left before the button counts again
volatile uint8_t SW2_Lockout = 0;

/*---------------- used by the main loop only ----------------*/
uint16_t Level_ADC;
uint8_t Level_Pct;
uint16_t Level_L;
uint8_t Pump_On = 0;					// what the level asks for, kept while it is between 20% and 80%
uint8_t Test_Running = 0;
uint8_t Test_Count = 0;					// 250 ms ticks left in a pump test
uint8_t Alarm_Active = 0;
uint8_t Alarm_Silenced = 0;				// stays set until the level is safe again
char UART_Buffer[UART_Buffer_Size];

/*-------------------------------------------------------------------------------*/
// one reading takes about 83 us, short enough to wait for
uint16_t ADC_Conversion(void)
{
	ADCSRA |= 1<<ADSC;
	while(ADCSRA & 1<<ADSC);			// the chip clears this bit when the reading is ready
	return(ADC);
}

void Transmit_Character(char C)
{
	while((UCSR0A & 1<<UDRE0) == 0);	// wait for room in the transmit register
	UDR0 = C;
}

void Transmit_String(char String[])
{
	uint8_t String_Length = strlen(String);
	for (uint8_t Index = 0; Index < String_Length; Index++)
	{
		Transmit_Character(String[Index]);
	}
}

void Set_Pump_Output(uint8_t Duty_Pct)
{
	if (Duty_Pct == Pump_Off_Pct)
	{
		TCCR1A &= ~(1<<COM1A1);			// take the pin off the timer because 0 still lets a one-count spike through
		PORTD &= ~(1<<Yellow_LED);		// and hold it low
	}
	else
	{
		OCR1A = (uint16_t)Duty_Pct * PWM_Top / Percent_Full;
		TCCR1A |= 1<<COM1A1;			// hand the pin back to the timer
	}
}

void Read_Level(void)
{
	Level_ADC = ADC_Conversion();
	// 1023 x 500 overflows 16 bits: the sums are done in 32
	// adding half the divisor first rounds to the nearest whole number
	Level_L = ((uint32_t)Level_ADC * Tank_Size_L + ADC_Max / 2) / ADC_Max;
	Level_Pct = ((uint32_t)Level_ADC * Percent_Full + ADC_Max / 2) / ADC_Max;
}

void Update_Display(void)
{
	uint8_t Digit = Level_Pct / Pct_Per_Digit;
	if (Digit > Max_Digit)
	{
		Digit = Max_Digit;				// a full tank would be 10 and there is only one digit
	}
	PORTC = Digits[Digit];
}

// answers every character so an unknown command never looks like a broken cable
void Send_Command_Echo(char Received)
{
	sprintf(UART_Buffer, "Command=%c\r\n", Received);
	Transmit_String(UART_Buffer);
}

void Send_Status(void)
{
	uint8_t Pump_Running = Pump_On || Test_Running;	// a pump test counts as running too
	sprintf(UART_Buffer, "TANK L=%uL (%u%%) PUMP=%s\r\n", Level_L, Level_Pct, Pump_Running ? "ON" : "OFF");
	Transmit_String(UART_Buffer);
}

void Start_Pump_Test(void)
{
	if (Test_Running)
	{
		return;							// a button bounces when it is let go too, which must not stretch the test
	}
	Test_Count = Pump_Test_Ticks;
	Test_Running = 1;
	Set_Pump_Output(Percent_Full);		// full speed now rather than at the next tick
}

// every 500 ms: read the level, then decide the pump, the alarm and the digit
void Control_Tick(void)
{
	Read_Level();

	if (Level_Pct < Pump_On_Below_Pct)
	{
		Pump_On = 1;
	}
	else if (Level_Pct > Pump_Off_Above_Pct)
	{
		Pump_On = 0;
	}									// between the two the pump keeps its last state

	if (!Test_Running)					// a pump test wins over the level
	{
		if (Pump_On)
		{
			Set_Pump_Output(Percent_Full - Level_Pct);	// the emptier the tank, the faster the pump
		}
		else
		{
			Set_Pump_Output(Pump_Off_Pct);
		}
	}

	if (Level_Pct >= Alarm_Below_Pct)
	{
		Alarm_Silenced = 0;				// safe again: the alarm is armed for next time
	}
	Alarm_Active = (Level_Pct < Alarm_Below_Pct) && !Alarm_Silenced;
	if (!Alarm_Active)
	{
		PORTB &= ~(1<<Red_LED);
	}

	Update_Display();
}

int main(void)
{
	uint8_t Quarter_Count = 0;
	uint8_t Status_Count = 0;

	// pins
	DDRB |= 1<<Red_LED;
	DDRC = LED_Segment_OP;
	DDRD |= 1<<Yellow_LED;
	DDRD &= ~(1<<SW1 | 1<<SW2);			// the board has its own pull-ups on both buttons

	// buttons: interrupt on the falling edge, which is the press
	EICRA = 1<<ISC01 | 1<<ISC11;
	EIMSK = 1<<INT0 | 1<<INT1;

	// Timer0: the 400 us beat behind every time in the program
	TCCR0A = 1<<WGM01;					// clear on compare match, with its own output pins left off
	OCR0A = Timer0_Compare;
	TIMSK0 = 1<<OCIE0A;
	TCCR0B = 1<<CS01 | 1<<CS00;			// 20 MHz / 64

	// Timer1: the pump signal at 78.125 kHz and nothing else
	TCCR1A = 1<<WGM10;					// 8 bit fast PWM, the pin joins in Set_Pump_Output()
	TCCR1B = 1<<WGM12 | 1<<CS10;

	// level sensor
	ADMUX = 1<<REFS0 | Level_Channel;	// measured against the supply
	DIDR0 = ADC_Digital_Inputs_Off;		// port A has no digital inputs: switched off to save power
	ADCSRA = 1<<ADEN | 1<<ADPS2 | 1<<ADPS1 | 1<<ADPS0;	// 20 MHz / 128 = 156 kHz, inside the 50 to 200 kHz it needs for 10 bits

	// serial link: 9600 baud, 8 data bits, no parity, 1 stop bit
	UBRR0 = Baud_Register_Value;
	UCSR0B = 1<<RXEN0 | 1<<TXEN0 | 1<<RXCIE0;

	sei();

	Control_Tick();						// everything is right from the start rather than after the first tick
	Send_Status();

	while (1)
	{
		if (Test_Request)
		{
			Test_Request = 0;
			Start_Pump_Test();
		}

		if (Silence_Request)
		{
			Silence_Request = 0;
			if (Alarm_Active)
			{
				Alarm_Silenced = 1;
				Alarm_Active = 0;
				PORTB &= ~(1<<Red_LED);	// off now rather than at the next tick
			}
		}

		if (Rx_Command != 0)
		{
			char Command = Rx_Command;	// copied and cleared first: the next character needs somewhere to go
			Rx_Command = 0;
			if (Command >= Printable_First && Command <= Printable_Last)
			{
				Send_Command_Echo(Command);
			}							// the end of a line from the terminal is not echoed
			if (Command == Command_Test)
			{
				Start_Pump_Test();
			}
			else if (Command == Command_Status)
			{
				Send_Status();
			}
		}

		if (Quarter_Flag)
		{
			Quarter_Flag = 0;			// cleared first so a flag raised during the work below is not lost
			if (Test_Running)
			{
				Test_Count--;
				if (Test_Count == 0)
				{
					Test_Running = 0;
					Control_Tick();		// back to whatever the level asks for, at once
				}
			}
			if (Alarm_Active)
			{
				PORTB ^= 1<<Red_LED;	// a change every 250 ms is a 2 Hz flash
			}
			Quarter_Count++;
			if (Quarter_Count >= Quarters_Per_Tick)
			{
				Quarter_Count = 0;
				Control_Tick();
				Status_Count++;
				if (Status_Count >= Status_Ticks)
				{
					Status_Count = 0;
					Send_Status();
				}
			}
		}
	}
}

/*-------------------------------------------------------------------------------*/
// the interrupts only count and raise flags, the main loop does the work

// every 400 us
ISR(TIMER0_COMPA_vect)
{
	static uint16_t Base_Count = 0;
	Base_Count++;
	if (Base_Count >= Base_Counts_Per_Quarter)
	{
		Base_Count = 0;
		Quarter_Flag = 1;
	}
	// counted here because 20 ms is shorter than the main loop's 250 ms tick
	if (SW1_Lockout > 0)
	{
		SW1_Lockout--;
	}
	if (SW2_Lockout > 0)
	{
		SW2_Lockout--;
	}
}

// pump test button
ISR(INT0_vect)
{
	if (SW1_Lockout == 0)				// the first edge counts and the bounce after it does not
	{
		Test_Request = 1;
		SW1_Lockout = Debounce_Counts;
	}
}

// alarm off button
ISR(INT1_vect)
{
	if (SW2_Lockout == 0)
	{
		Silence_Request = 1;
		SW2_Lockout = Debounce_Counts;
	}
}

// a character from the PC
ISR(USART0_RX_vect)
{
	Rx_Command = UDR0;					// reading it frees the receiver for the next one
}
