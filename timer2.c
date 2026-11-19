/*
 * timer2.c
 *
 * Author: Peter Sutton
 */

#include "timer2.h"
#include <avr/io.h>
#include <avr/interrupt.h>
uint8_t digit;
static volatile uint32_t clock_ticks_ms;

void init_timer2(void)
{
	// Setup timer 2.
	TCNT2 = 0;
	digit = 0;
	clock_ticks_ms = 0L;
	OCR2A = 999;
	TCCR2A = (1 << COM2A0);
	TCCR2A = (1 << WGM22);
	TIMSK2 |=(1 << OCIE1A);
	TIFR2 = (1 << OCF2A);
	DDRC = 0xFF;
}

ISR(TIMER2_COMPA_vect)
{
	clock_ticks_ms++;
	display_digit(digit);
	digit = 1 - digit;
}