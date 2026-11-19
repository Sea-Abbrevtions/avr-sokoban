/*
 * project.c
 *
 * Authors: Peter Sutton, Luke Kamols, Jarrod Bennett, Cody Burnett,
 *          Bradley Stone, Yufeng Gao
 * Modified by: Bryan Lau Jun Qian
 *
 * Main project event loop and entry point.
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <ctype.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>

#define F_CPU 8000000UL
#include <util/delay.h>

#include "game.h"
#include "startscrn.h"
#include "ledmatrix.h"
#include "buttons.h"
#include "serialio.h"
#include "terminalio.h"
#include "timer0.h"
#include "timer1.h"
#include "timer2.h"

// Function prototypes - these are defined below (after main()) in the order
// given here.
void initialise_hardware(void);
void start_screen(void);
void new_game(void);
void play_game(void);
void handle_game_over(void);
void new_game_2(void);
void play_sound(uint16_t freq, float dutycycle);
void game_over_sound(void);
void initialise_adc(void);
// void initialise_adc(void);

//extern bool start_game_2 = false;
bool start_game_2 = false;
uint16_t joystick_x;
uint16_t joystick_y;

/////////////////////////////// main //////////////////////////////////
int main(void)
{
	game_saved = EEPROM_read(0x3E);
	// Setup hardware and callbacks. This will turn on interrupts.
	initialise_hardware();

	// Show the start screen. Returns when the player starts the game.
	start_screen();

	// Loop forever and continuously play the game.
	while (1)
	{
		if (!start_game_2)
		{
			new_game();
			play_game();
			handle_game_over();
		}
		else if (start_game_2)
		{
			new_game_2();
			play_game();
			handle_game_over();
		}

	}
}



void initialise_hardware(void)
{
	init_ledmatrix();
	init_buttons();
	init_serial_stdio(19200, false);
	init_timer0();
	init_timer1();
	init_timer2();
	initialise_adc();
	DDRA = 0b11111100;
	// Turn on global interrupts.
	sei();
}

void start_screen(void)
{
	// Hide terminal cursor and set display mode to default.
	hide_cursor();
	normal_display_mode();

	// Clear terminal screen and output the title ASCII art.
	clear_terminal();
	display_terminal_title(3, 5);
	move_terminal_cursor(11, 5);
	// Change this to your name and student number. Remember to remove the
	// chevrons - "<" and ">"!
	printf_P(PSTR("CSSE2010/7201 Project by Bryan Jun Qian Lau - 48533014"));
	if(game_saved)
	{
		move_terminal_cursor(15, 5);
		printf_P(PSTR("Progress save exists - Press 'r'/'R' to restore or 'd'/'D' to delete"));
	}
	// Setup the start screen on the LED matrix.
	setup_start_screen();

	// Clear button presses registered as the result of powering on the
	// I/O board. This is just to work around a minor limitation of the
	// hardware, and is only done here to ensure that the start screen is
	// not skipped when you power cycle the I/O board.
	clear_button_presses();

	// Wait until a button is pushed, or 's'/'S' is entered.
	while (1)
	{
		// Check for button presses. If any button is pressed, exit
		// the start screen by breaking out of this infinite loop.
		if (button_pushed() != NO_BUTTON_PUSHED)
		{
			break;
		}


		// No button was pressed, check if we have terminal inputs.
		if (serial_input_available())
		{
			// Terminal input is available, get the character.
			int serial_input = fgetc(stdin);

			// If the input is 's'/'S', exit the start screen by
			// breaking out of this loop.
			if (serial_input == 's' || serial_input == 'S')
			{
				break;
			}
			if (serial_input == '2')
			{
				start_game_2 = true;
				break;
			}
			if (game_saved)
			{
				if (toupper(serial_input) == 'R')
				{
					
					restore_game();

				}
				
				else if (toupper(serial_input) == 'D')
				{
					move_terminal_cursor(15, 5);
					clear_to_end_of_line();
					set_display_attribute(BG_BLACK);
					printf_P(PSTR("Current progress save to be removed."));
					move_count = 0;
					delete_save();
					start_screen();
					
				}

			}
		}

		// No button presses and no 's'/'S' typed into the terminal,
		// we will loop back and do the checks again. We also update
		// the start screen animation on the LED matrix here.
		update_start_screen();
	}
}

void new_game(void)
{
	// Clear the serial terminal.
	hide_cursor();
	clear_terminal();

	// Initialise the game and display.
	initialise_game();

	// Clear all button presses and serial inputs, so that potentially
	// buffered inputs aren't going to make it to the new game.
	clear_button_presses();
	clear_serial_input_buffer();
}

void new_game_2(void)
{
	hide_cursor();
	clear_terminal();
	initialise_game_2();
	clear_button_presses();
	clear_serial_input_buffer();
}

uint8_t seven_seg[10] = {63,6,91,79,102,109,125,7,127,111};
bool game_paused = false;
bool is_game_muted = false;

void display_digit (uint8_t number , uint8_t digit)
{
	PORTD = (PORTD  & 0b00010011) | (digit << PORTD7);
	PORTC = seven_seg[number];	
}

/*uint16_t timer_count;*/

volatile uint8_t x_or_y = 0;	/* 0 = x, 1 = y */
volatile uint16_t value;
void initialise_adc(void)
{
	ADMUX = (1<<REFS0);
	ADCSRA = (1<<ADEN)|(1<<ADPS2)|(1<<ADPS1) | (1<<ADIE) | (1 << ADIF);
	ADCSRA |= (1<<ADSC);
}



void play_game(void)
{
	uint32_t time_played = get_current_time();
	uint32_t timer_pause = 0;
	if(!game_saved)
	{
		timer_count = 0;
		set_display_attribute(BG_BLACK);
		move_terminal_cursor(5, 8);
		printf_P(PSTR("Time passed: %6ds"), timer_count);
	}
	uint32_t last_flash_time = get_current_time();
	uint32_t last_target_flash_time = get_current_time();
	uint32_t last_move_time = get_current_time();

	uint8_t digit = 0; // 0 right, 1 left
	uint8_t value;
	DDRC = 0xFF;
	DDRD |= 0x80;
	
	srand(get_current_time());
	delete_save();

	// We play the game until it's over.
	while (!is_game_over())
	{
		light_led();
		
		
		// We need to check if any buttons have been pushed, this will
		// be NO_BUTTON_PUSHED if no button has been pushed. If button
		// 0 has been pushed, we get BUTTON0_PUSHED, and likewise, if
		// button 1 has been pushed, we get BUTTON1_PUSHED, and so on.
		ButtonState btn = button_pushed();
		int serial_input = -1;;
		
		if (digit == 0)
		{
			value = move_count % 10;
		} 
		else
		{
			value = (move_count / 10) % 10;
		}
		display_digit(value, digit);
		digit = 1 - digit;
		
		if (serial_input_available())
		{
			// Terminal input is available, get the character.
			serial_input = fgetc(stdin);
		}

		if (btn == BUTTON0_PUSHED ||  serial_input == 'd' || serial_input == 'D')
		{
			// Move the player, see move_player(...) in game.c.
			// Also remember to reset the flash cycle here.
			diagonal_move_made = 0;
			move_player(0, 1);
		}
		
		if (btn == BUTTON1_PUSHED || serial_input == 's' || serial_input == 'S')
		{
			// move down
			diagonal_move_made = 0;
			move_player(-1, 0);
			
		}
		
		if (btn == BUTTON2_PUSHED ||  serial_input == 'w' || serial_input == 'W')
		{
			diagonal_move_made = 0;
			// move up
			
			move_player(1, 0);
			
		}
		
		if (btn == BUTTON3_PUSHED ||  serial_input == 'a' || serial_input == 'A')
		{
			diagonal_move_made = 0;
			// move left
			
			move_player(0, -1);
			
		}
		uint32_t move_time = get_current_time();
		if (move_time > last_move_time + 250)
		{
			if ((joystick_x >= 340 && joystick_x <= 682) && (joystick_y >= 0 && joystick_y <= 380))
			{
				diagonal_move_made = 0;
				
				move_player(1, 0);
				
				last_move_time = move_time;
			}
			if ((joystick_x >= 340 && joystick_x <= 682) && (joystick_y >= 682 && joystick_y <= 1023))
			{
				diagonal_move_made = 0;
				
				move_player(-1, 0);
				
				last_move_time = move_time;
			}
			if ((joystick_x >= 0 && joystick_x <= 340) && (joystick_y >= 340 && joystick_y <= 682))
			{
				diagonal_move_made = 0;
				
				move_player(0, -1);
				
				last_move_time = move_time;
			}
			if ((joystick_x >= 682 && joystick_x <= 1023) && (joystick_y >= 340 && joystick_y <= 682))
			{
				diagonal_move_made = 0;
				
				move_player(0, 1);
				
				last_move_time = move_time;
			}
			if ((joystick_x >= 682 && joystick_x <= 1023) && (joystick_y >= 0 && joystick_y <= 340))
			{
				diagonal_move_made = 1;
				
				move_diagonal(1, 1);	//northeast
				
				last_move_time = move_time;
			}
			if ((joystick_x >= 0 && joystick_x <= 340) && (joystick_y >= 0 && joystick_y <= 340))
			{
				diagonal_move_made = 1;
				
				move_diagonal(1, -1);	//northwest
				
				last_move_time = move_time;
			}
			if ((joystick_x >= 0 && joystick_x <= 340) && (joystick_y >= 682 && joystick_y <= 1023))
			{
				diagonal_move_made = 1;
				
				move_diagonal(-1, -1);	//southwest
				
				last_move_time = move_time;
			}
			if ((joystick_x >= 682 && joystick_x <= 1023) && (joystick_y >= 682 && joystick_y <= 1023))
			{
				diagonal_move_made = 1;
				
				move_diagonal(-1, 1);	//southeast
				
				last_move_time = move_time;
			}




		}
		
		if (toupper(serial_input) == 'Q')
		
		{
			is_game_muted = !is_game_muted;
		}
		

		if (toupper(serial_input) == 'P')
		{
			uint32_t pause_time = get_current_time();
			timer_pause = pause_time - time_played;
			uint32_t delta_flash;
			uint32_t delta_flash_target;
			delta_flash = pause_time - last_flash_time;
			delta_flash_target = pause_time - last_target_flash_time;
			move_terminal_cursor(7, 8);
			set_display_attribute(BG_BLACK);
			printf_P(PSTR("GAME PAUSED - PRESS 'p'/'P' AGAIN TO RESUME, OR 'x'/'X' TO EXIT."));
			while (true)
			{	
				if (digit == 0)
				{
					value = move_count % 10;
				}
				else
				{
					value = (move_count / 10) % 10;
				}
				display_digit(value, digit);
				digit = 1 - digit;
							
				int paused = -1;
				if (serial_input_available())
				{
					// Terminal input is available, get the character.
					paused = fgetc(stdin);
				}
				if (toupper(paused) == 'P')
				{
					last_flash_time = get_current_time() - delta_flash;
					last_target_flash_time = get_current_time() - delta_flash_target;
					move_terminal_cursor(7, 8);
					clear_to_end_of_line();
					clear_button_presses();
					break;
				}
				if (toupper(paused) == 'X')
				{
					move_terminal_cursor(7, 8);
					clear_to_end_of_line();
					printf_P(PSTR("Would you like to save game progress? [Y/N]"));
					
					int save_choice = -1;
					while (!serial_input_available())
					{
						if (digit == 0)
						{
							value = move_count % 10;
						}
						else
						{
							value = (move_count / 10) % 10;
						}
						display_digit(value, digit);
						digit = 1 - digit;
					}
					save_choice = fgetc(stdin);
					if (toupper(save_choice) == 'N')
					{
						start_screen();
						timer_count = 0;
						move_count = 0;
						new_game();
						play_game();
						break;
					}
					if (toupper(save_choice) == 'Y')
					{
						save_game();
						start_screen();
						new_game();
						play_game();
						break;
					}
				}
				
			}
			pause_time = get_current_time();
			time_played = pause_time - timer_pause;
			
		}
		
		if (toupper(serial_input) == 'Z')
		{

			undo_move();
			
		}
		if (toupper(serial_input) == 'Y')
		{
			redo_move();
		}
		
		uint32_t current_time = get_current_time();
		if (current_time >= last_flash_time + 200)
		{
			// 200ms (0.2 seconds) has passed since the last time
			// we flashed the player icon, flash it now.
			flash_player();

			// Update the most recent icon flash time.
			last_flash_time = current_time;
		}
		uint32_t target_flash_time = get_current_time();
		if (target_flash_time >= last_target_flash_time + 500)
		{
			flash_target();
			last_target_flash_time = target_flash_time;
/*			flash_target_box = 0;*/

		}		
		
		//uint32_t time_passed = (current_time - time_played - timer_pause);
		if (current_time >= time_played + 1000)
		{
			time_played = current_time;
			timer_count += 1;
 			move_terminal_cursor(5, 8);
			set_display_attribute(BG_BLACK);
 			printf_P(PSTR("Time passed: %6ds"), timer_count);
 			clear_to_end_of_line();
		}	
		
		stop_sound();

	}
	// We get here if the game is over.

	make_player_invisible();
 	handle_game_over();
/*	game_over_sound();*/
	 
 	
// 	while (is_game_over())
// 	{
// 		if (digit == 0)
// 		{
// 			value = move_count % 10;
// 		}
// 		else
// 		{
// 			value = (move_count / 10) % 10;
// 		}
// 		
// 		if (move_count > 99)
// 		{
// 			move_count = 0;
// 		}
// 		display_digit(value, digit);
// 		digit = 1 - digit;
//	}
	
}

int max(int a, int b)
{
	if (a > b)
	{
		return a;
	}
	else
	{
		return b;
	}
}
void handle_game_over(void)
{
	uint32_t score = max(200 - move_count, 0) * 20 + max(1200 - timer_count, 0);
	set_display_attribute(BG_BLACK);
	clear_to_end_of_line();
	move_terminal_cursor(10, 10);
	clear_to_end_of_line();
	printf_P(PSTR("GAME OVER"));
	move_terminal_cursor(11, 10);
	clear_to_end_of_line();
	printf_P(PSTR("Number of steps taken: %d"), move_count);
	move_terminal_cursor(12, 10);
	clear_to_end_of_line();
	printf_P(PSTR("Time taken: %d s"), timer_count);
	move_terminal_cursor(13, 10);
	clear_to_end_of_line();
	printf_P(PSTR("Your score: %d"), score);
	move_terminal_cursor(14, 10);
	clear_to_end_of_line();
	printf_P(PSTR("Press 'r'/'R' to restart, or 'e'/'E' to exit"));
	move_terminal_cursor(15, 10);
	printf_P(PSTR("Press 'n'/'N' to advance to next level"));
	clear_to_end_of_line();
	move_terminal_cursor(16, 10);
	clear_to_end_of_line();	
	move_terminal_cursor(17, 10);
	clear_to_end_of_line();
	make_target_box_visible();
	// Do nothing until a valid input is made.
	while (1)
	{
// 		uint8_t digit = 0; // 0 right, 1 left
// 		uint8_t value;
// 			printf(" digit test : %d", digit);
// 			digit = 1 - digit;
// 			if (digit == 0)
// 			{
// 				value = move_count % 10;
// 			}
// 			else
// 			{
// 				value = (move_count / 10) % 10;
// 			}
// 				
// 			if (move_count > 99)
// 			{
// 				move_count = 0;
// 			}
// 			display_digit(value, digit);
			
			
		int serial_input = -1;
		if (serial_input_available())
		{
			serial_input = fgetc(stdin);
		}

		// Check serial input.
		if (toupper(serial_input) == 'R')
		{
			if (!start_game_2)
				{
					new_game();
					timer_count = 0;
					undo_capacity = 0;
					move_count = 0;
					play_game();
					break;
				}
			else if (start_game_2)
			{
				new_game_2();
				timer_count = 0;
				move_count = 0;
				undo_capacity = 0;
				play_game();
				break;
			}
		}
		// Now check for other possible inputs.
		if (toupper(serial_input) == 'E')
		{
			start_screen();
			timer_count = 0;
			move_count = 0;
			undo_capacity = 0;
			new_game();
			play_game();
			break;
		}
		if (toupper(serial_input) == 'N')
		{
			move_count = 0;
			undo_capacity = 0;
			start_game_2 = true;
			new_game_2();
			play_game();
		}
		
	}
}

uint16_t freq_to_clock_period(uint16_t freq) {
	return (1000000UL / freq);	// UL makes the constant an unsigned long (32 bits)
	// and ensures we do 32 bit arithmetic, not 16
}

// Return the width of a pulse (in clock cycles) given a duty cycle (%) and
// the period of the clock (measured in clock cycles)
uint16_t duty_cycle_to_pulse_width(float dutycycle, uint16_t clockperiod) {
	return (dutycycle * clockperiod) / 100;
}
uint32_t start_sound_time;

void play_sound(uint16_t freq, float dutycycle)
{
	start_sound_time = get_current_time();
	if (!is_game_muted)
	{
		uint16_t clockperiod = freq_to_clock_period(freq);
		uint16_t pulsewidth = duty_cycle_to_pulse_width(dutycycle, clockperiod);
		
		OCR1A = clockperiod - 1;
		
		if(pulsewidth == 0) {
			OCR1B = 0;
			} else {
			OCR1B = pulsewidth - 1;
		}
 	}
}
void stop_sound(void)
{
	
	uint32_t stop_time = get_current_time();
	if (stop_time >= start_sound_time  + 500)
	{
		play_sound(0, 0);
	}
	
}
void game_over_sound(void)
{
	play_sound(300, 30);
	play_sound(200, 40);
	play_sound(400, 50);
	play_sound(600, 50);
}



ISR(ADC_vect)
{
	
	value = ADC; // read the value
	if(x_or_y == 0) {
		joystick_x = value;
/*		printf("X: %4d ", value);*/
	} else {
		joystick_y = value;
	}
	
	if(x_or_y == 0)
	{
		ADMUX &= ~1;
	}
	else
	{
		ADMUX |= 1;
	}
	// Start the ADC conversion
	ADCSRA |= (1<<ADSC);
	// Next time through the loop, do the other direction
	x_or_y ^= 1;
}