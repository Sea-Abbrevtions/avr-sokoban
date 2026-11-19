/*
 * game.c
 *
 * Authors: Jarrod Bennett, Cody Burnett, Bradley Stone, Yufeng Gao
 * Modified by: Bryan Lau Jun Qian
 *
 * Game logic and state handler.
 */ 

#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <avr/interrupt.h>
#include <avr/pgmspace.h>
#define F_CPU 8000000UL
#include <util/delay.h>
#include "ledmatrix.h"
#include "terminalio.h"
#include "timer0.h"


// ========================== NOTE ABOUT MODULARITY ==========================

// The functions and global variables defined with the static keyword can
// only be accessed by this source file. If you wish to access them in
// another C file, you can remove the static keyword, and define them with
// the extern keyword in the other C file (or a header file included by the
// other C file). While not assessed, it is suggested that you develop the
// project with modularity in mind. Exposing internal variables and functions
// to other .C files reduces modularity.


// ============================ GLOBAL VARIABLES =============================

// The game board, which is dynamically constructed by initialise_game() and
// updated throughout the game. The 0th element of this array represents the
// bottom row, and the 7th element of this array represents the top row.
static uint8_t board[MATRIX_NUM_ROWS][MATRIX_NUM_COLUMNS];

// The location of the player.
static uint8_t player_row;
static uint8_t player_col;

// A flag for keeping track of whether the player is currently visible.
static bool player_visible;
static bool target_visible;
static bool target_box_visible;


// ========================== GAME LOGIC FUNCTIONS ===========================

// This function paints a square based on the object(s) currently on it.

static void paint_square(uint8_t row, uint8_t col)
{
	switch (board[row][col] & OBJECT_MASK)
	{
		case ROOM:
			ledmatrix_update_pixel(row, col, COLOUR_BLACK);
			break;
		case WALL:
			ledmatrix_update_pixel(row, col, COLOUR_WALL);
			break;
		case BOX:
			ledmatrix_update_pixel(row, col, COLOUR_BOX);
			break;
		case TARGET:
			ledmatrix_update_pixel(row, col, COLOUR_TARGET);
			break;
		case BOX | TARGET:
			ledmatrix_update_pixel(row, col, COLOUR_DONE);
			break;
		default:
			break;
	}
}

static void paint_terminal_backgound(uint8_t row, uint8_t col)
{
	uint8_t flip = MATRIX_NUM_ROWS - 1 - row;
	switch (board[row][col] & OBJECT_MASK)
	{
		case ROOM:
			move_terminal_cursor(10 + flip, 10 + col);
			set_display_attribute(BG_BLACK);
			printf(" ");
			break;
		case WALL:
			move_terminal_cursor(10 + flip,10 +  col);
			set_display_attribute(BG_YELLOW);
			printf(" ");
			break;
		case BOX:
			move_terminal_cursor(10 + flip, 10 + col);
			set_display_attribute(BG_MAGENTA);
			printf(" ");
			break;
		case TARGET:
			move_terminal_cursor(10 + flip, 10 + col);
			set_display_attribute(BG_RED);
			printf(" ");
			break;
		case BOX | TARGET:
			move_terminal_cursor(10 + flip, 10 + col);
			set_display_attribute(BG_GREEN);
			printf(" ");
			break;
		default:
			break;
	}
}
static void paint_terminal(uint8_t row, uint8_t col)
{
	paint_terminal_backgound(row,col);
	uint8_t flip = MATRIX_NUM_ROWS - 1 - row;
	if ((row == player_row) && (col == player_col))
	{
		move_terminal_cursor(10 + flip, 10 + col);
		set_display_attribute(BG_CYAN);
		printf(" ");
		return;
	}
	
}

// This function initialises the global variables used to store the game
// state, and renders the initial game display.
void initialise_game(void)
{
	move_terminal_cursor(1, 25);
	printf_P(PSTR("AVR Sokoban - Level 1"));
	// Short definitions of game objects used temporarily for constructing
	// an easier-to-visualise game layout.
	#define _	(ROOM)
	#define W	(WALL)
	#define T	(TARGET)
	#define B	(BOX)

	// The starting layout of level 1. In this array, the top row is the
	// 0th row, and the bottom row is the 7th row. This makes it visually
	// identical to how the pixels are oriented on the LED matrix, however
	// the LED matrix treats row 0 as the bottom row and row 7 as the top
	// row.
	static const uint8_t lv1_layout[MATRIX_NUM_ROWS][MATRIX_NUM_COLUMNS] =
	{
		{ _, W, _, W, W, W, _, W, W, W, _, _, W, W, W, W },
		{ _, W, T, W, _, _, W, T, _, B, _, _, _, _, T, W },
		{ _, _, _, _, _, _, _, _, _, _, _, _, _, _, _, _ },
		{ W, _, B, _, _, _, _, W, _, _, B, _, _, B, _, W },
		{ W, _, _, _, W, _, B, _, _, _, _, _, _, _, _, _ },
		{ _, _, _, _, _, _, T, _, _, _, _, _, _, _, _, _ },
		{ _, _, _, W, W, W, W, W, W, T, _, _, _, _, _, W },
		{ W, W, _, _, _, _, _, _, W, W, _, _, W, W, W, W }
	};

	// Undefine the short game object names defined above, so that you
	// cannot use use them in your own code. Use of single-letter names/
	// constants is never a good idea.
	#undef _
	#undef W
	#undef T
	#undef B

	// Set the initial player location (for level 1).
	player_row = 5;
	player_col = 2;

	// Make the player icon initially invisible.
	player_visible = false;
	undo_capacity = 0;


	// Copy the starting layout (level 1 map) to the board array, and flip
	// all the rows.
	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row++)
	{
		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col++)
		{
/*			paint_terminal(row, col);*/
			board[MATRIX_NUM_ROWS - 1 - row][col] =
				lv1_layout[row][col];
		}
	}

	// Draw the game board (map).
	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row++)
	{
		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col++)
		{
			paint_square(row, col);
			paint_terminal(row, col);
			
		}
	}
}

void initialise_game_2(void)
{
	move_terminal_cursor(1, 25);
	printf_P(PSTR("AVR Sokoban - Level 2"));
	// Short definitions of game objects used temporarily for constructing
	// an easier-to-visualise game layout.
	#define _	(ROOM)
	#define W	(WALL)
	#define T	(TARGET)
	#define B	(BOX)

	// The starting layout of level 1. In this array, the top row is the
	// 0th row, and the bottom row is the 7th row. This makes it visually
	// identical to how the pixels are oriented on the LED matrix, however
	// the LED matrix treats row 0 as the bottom row and row 7 as the top2
	// row.
	static const uint8_t lv2_layout[MATRIX_NUM_ROWS][MATRIX_NUM_COLUMNS] =
	{
		{ _, _, W, W, W, W, _, _, W, W, _, _, _, _, _, W },
		{ _, _, W, _, _, W, _, W, W, _, _, _, _, B, _, _ },
		{ _, _, W, _, B, W, W, W, _, _, T, W, _, T, W, W },
		{ _, _, W, _, _, _, _, T, _, _, B, W, W, W, _, _ },
		{ W, W, W, W, _, W, _, _, _, _, _, W, _, W, W, _ },
		{ W, T, B, _, _, _, _, B, _, _, _, W, W, _, W, W },
		{ W, _, _, _, T, _, _, _, _, _, _, B, T, _, _, _ },
		{ W, W, W, W, W, W, W, W, W, W, W, W, W, W, W, W }
	};

	// Undefine the short game object names defined above, so that you
	// cannot use use them in your own code. Use of single-letter names/
	// constants is never a good idea.
	#undef _
	#undef W
	#undef T
	#undef B

	// Set the initial player location (for level 2).
	player_row = 6;
	player_col = 15;

	// Make the player icon initially invisible.
	player_visible = false;


	// Copy the starting layout (level 1 map) to the board array, and flip
	// all the rows.
	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row++)
	{
		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col++)
		{
			board[MATRIX_NUM_ROWS - 1 - row][col] =
			lv2_layout[row][col];
		}
	}

	// Draw the game board (map).
	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row++)
	{
		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col++)
		{
			paint_square(row, col);
			paint_terminal(row, col);
			
		}
	}
}


// This function flashes the player icon. If the icon is currently visible, it
// is set to not visible and removed from the display. If the player icon is
// currently not visible, it is set to visible and rendered on the display.
// The static global variable "player_visible" indicates whether the player
// icon is currently visible.
void flash_player(void)
{
	player_visible = !player_visible;
	if (player_visible)
	{
		// The player is visible, paint it with COLOUR_PLAYER.
		ledmatrix_update_pixel(player_row, player_col, COLOUR_PLAYER);
	}
	else
	{
		// The player is not visible, paint the underlying square.
		paint_square(player_row, player_col);
	}
}

void flash_target(void)
{
	target_visible = !target_visible;
	target_box_visible = !target_box_visible;
	
	for (int row = 0; row < MATRIX_NUM_ROWS; row ++)
	{
		for(int col = 0; col < MATRIX_NUM_COLUMNS; col ++)
		{
			if ((board[row][col] == TARGET) && ((row != player_row) || (col != player_col)))
			{
				if (target_visible)
				{
					ledmatrix_update_pixel(row, col, COLOUR_TARGET);
				}
				else
				{
					ledmatrix_update_pixel(row, col, COLOUR_BLACK);
				}
			}
// 			else if (board[row][col] == (TARGET | BOX))
// 			{
// 				flash_target_box = 1;
// 				if (flash_target_box);
// 				{
// 					if (target_box_visible)
// 					{
// 						ledmatrix_update_pixel(row, col, COLOUR_DONE);
// 						
// 					}
// 					else
// 					{
// 						ledmatrix_update_pixel(row, col, COLOUR_BLACK);
// 					}
// 				}
// 			}
		}
	}
}

// uint32_t last_flash_time;
// 
// void flash_target_box(uint8_t row, uint8_t col)
// {
// 	target_box_visible = !target_box_visible;
// 	last_flash_time = 0;
// 	uint32_t flash_time = get_current_time();
// 	if (flash_time >= last_flash_time + 200) {
		// Toggle visibility
// 		target_box_visible = !target_box_visible;
// 
// 		// Flash between the two colors
// 		if (target_box_visible) {
// 			ledmatrix_update_pixel(row, col, COLOUR_TARGET); // Visible color
// 			} else {
// 			ledmatrix_update_pixel(row, col, COLOUR_BLACK);  // Hidden color
// 		}
// 
// 		// Update the last flash time
// 		last_flash_time = flash_time;
// 	if (flash_time >= last_flash_time + 200)
// 	{
// 		ledmatrix_update_pixel(row, col, COLOUR_BLACK);
// 		last_flash_time = flash_time;
// 	}
// 	if (flash_time >= last_flash_time + 200)
// 	{
// 		ledmatrix_update_pixel(row, col, COLOUR_TARGET);
// 		last_flash_time = flash_time;
// 	}
// 	if (flash_time >= last_flash_time + 200)
// 	{
// 		ledmatrix_update_pixel(row, col, COLOUR_DONE);
// 		last_flash_time = flash_time;
// 	}
// }

void make_player_invisible(void)
{
	player_visible = false;
	paint_square(player_row, player_col);
}
void make_target_box_visible(void)
{
	for (int row = 0; row < MATRIX_NUM_ROWS; row ++)
	{
		for(int col = 0; col < MATRIX_NUM_COLUMNS; col ++)
		{
			if (board[row][col] == (TARGET | BOX))
			{
				ledmatrix_update_pixel(row, col, COLOUR_DONE);
			}
		}
	}
}

void display_player_terminal(uint8_t row, uint8_t col)
{
	move_terminal_cursor(10 + MATRIX_NUM_ROWS - 1 - row, 10 + col);
	set_display_attribute(BG_CYAN);
	printf(" ");
}

void player_position(uint8_t delta_row, uint8_t delta_col)
{
	int8_t new_row = player_row + (uint8_t)delta_row;
	int8_t new_col = player_col + (uint8_t)delta_col;
	
	if (new_row > MATRIX_NUM_ROWS - 1)
	{
		new_row = 0;
	}
	
	if (new_row < 0)
	{
		new_row = (MATRIX_NUM_ROWS - 1);
	}
	
	if (new_col > MATRIX_NUM_COLUMNS - 1)
	{
		new_col = 0;
	}
	
	if (new_col < 0)
	{
		new_col = (MATRIX_NUM_COLUMNS - 1);
	}
	
	player_col = new_col;
	player_row = new_row;
	
}
bool is_wall(int8_t player_row, int8_t player_col)
{
	if (board[player_row][player_col] == WALL)
	{
		return true;
	}
	return false;
}
bool is_box(int8_t player_row, int8_t player_col)
{
	if (board[player_row][player_col] == BOX || board[player_row][player_col] == (BOX | TARGET))
	{
		return true;
	}
	return false;
}
void play_box_sound(void)
{
	play_sound(1000, 50);
	play_sound(2000, 40);
	play_sound(4000, 30);
	play_sound(3000, 40);
	play_sound(1000, 10);
}
void invaid_moves_sound(void)
{
	play_sound(1000, 10);
	play_sound(3000, 50);
}
void push_box_sound(void)
{
	play_sound(20, 10);
	play_sound(30, 20);
}

struct moves{
	int8_t previous_delta_row;
	int8_t previous_delta_col;
	uint8_t is_box_pushed;
	uint8_t previous_box_row;
	uint8_t previous_box_col;
	uint8_t is_diagonal_move_made;
};

int made_diagonal_move = 0;
struct moves previous_moves[7];	//7 for 6 + 1(as buffer memory)
uint8_t redo_capacity = 0;
struct moves buffered_redo_moves[7];

void store_moves(int8_t previous_delta_row, int8_t previous_delta_col, uint8_t is_box_pushed, uint8_t previous_box_row, uint8_t previous_box_col)
{
	//move_terminal_cursor(2, 0);
	//printf("Before: %d", undo_capacity);
	previous_moves[undo_capacity].previous_delta_row = previous_delta_row;
	previous_moves[undo_capacity].previous_delta_col = previous_delta_col;
	previous_moves[undo_capacity].is_box_pushed = is_box_pushed;
	
	if (is_box_pushed)
	{
// 		move_terminal_cursor(4, 0);
// 		printf("Index %d box pushed %d.", undo_capacity, is_box_pushed);
		previous_moves[undo_capacity].previous_box_row = previous_box_row;
		previous_moves[undo_capacity].previous_box_col = previous_box_col;
		//printf("box (row %d, col %d)", previous_box_row, previous_box_col);
		
	}
	
	if (diagonal_move_made)
	{
		previous_moves[undo_capacity].is_diagonal_move_made = 1;
	}
	else
	{
		previous_moves[undo_capacity].is_diagonal_move_made = 0;
	}
	
	
	
	undo_capacity ++;
	
	
	
/*	undo_capacity = (undo_capacity + 1) % 6;*/
	if (undo_capacity > 6)
	{
		for (int k = 0; k < 6; k++)
		{
			previous_moves[k] = previous_moves[k + 1];
			
		}
	
// 		printf("test previous delta row: %d \n ", previous_moves[5].previous_delta_row);
// 		printf("test previous delta col: %d", previous_moves[5].previous_delta_col);
		
		undo_capacity = 6;
		//printf("After2: %d", undo_capacity);
	}
	
	
}

void undo_move(void)
{
// 	undo_capacity = (undo_capacity + 5) % 6;
// 	move_terminal_cursor(0, 0);
// 	printf("Undo buffer index: %d    ", undo_capacity);
	if (undo_capacity >= 0)
	{
		
		undo_capacity -- ;
		
		buffered_redo_moves[redo_capacity] = previous_moves[undo_capacity];
		redo_capacity ++;
		
		if (redo_capacity > 6)
		{
			for (int i = 0; i < 6; i++)
			{
				buffered_redo_moves[i] = buffered_redo_moves[i + 1];
			}
			redo_capacity = 6;
		}
		
		uint8_t delta_row = -previous_moves[undo_capacity].previous_delta_row;
		uint8_t delta_col = -previous_moves[undo_capacity].previous_delta_col;
		uint8_t is_box_pushed = previous_moves[undo_capacity].is_box_pushed;
		uint8_t is_diagonal_move_made = previous_moves[undo_capacity].is_diagonal_move_made;
// 		move_terminal_cursor(1, 0);
// 		printf("Box moved: %d", is_box_pushed);
		if (is_box_pushed)
		{
 			//printf("box moved");
// 			printf("test is_vbox_psuhed: %d", is_box_pushed);
			uint8_t box_row = previous_moves[undo_capacity].previous_box_row;
			uint8_t box_col = previous_moves[undo_capacity].previous_box_col;
			uint8_t room_row = box_row - delta_row;
			uint8_t room_col = box_col - delta_col;
			board[box_row][box_col] = BOX;
			board[room_row][room_col] = ROOM;
			paint_square(box_row, box_col);
			paint_square(room_row, room_col);
			paint_terminal(box_row, box_col);
			paint_terminal(room_row, room_col);
			
		}
		player_position(delta_row, delta_col);
		paint_square((player_row - delta_row), (player_col - delta_col));
		paint_square(player_row, player_col);
		paint_terminal((player_row - delta_row), (player_col - delta_col));
		paint_terminal(player_row, player_col);
		if (move_count > 0)
		{
			move_count --;
		}
		if (is_diagonal_move_made && (move_count > 0))
		{
			move_count --;
		}
	}	
}

void redo_move(void)
{
	if (redo_capacity > 0)
	{
		redo_capacity -- ;
		undo_capacity ++; 
		
		previous_moves[undo_capacity] = buffered_redo_moves[redo_capacity];
		
		int8_t delta_row = buffered_redo_moves[redo_capacity].previous_delta_row;
		int8_t delta_col = buffered_redo_moves[redo_capacity].previous_delta_col;
		uint8_t is_box_pushed = buffered_redo_moves[redo_capacity].is_box_pushed;
		uint8_t is_diagonal_move_made = buffered_redo_moves[redo_capacity].is_diagonal_move_made;
		
		
		if (is_box_pushed)
		{
			uint8_t room_row = buffered_redo_moves[redo_capacity].previous_box_row;
			uint8_t room_col = buffered_redo_moves[redo_capacity].previous_box_col;
			
			uint8_t box_row = room_row + delta_row;
			uint8_t box_col = room_col + delta_col;
			
			board[box_row][box_col] = BOX;
			board[room_row][room_col] = ROOM;
			paint_square(box_row, box_col);
			paint_square(room_row, room_col);
			paint_terminal(box_row, box_col);
			paint_terminal(room_row, room_col);
			
		}
		player_position(delta_row, delta_col);
		paint_square((player_row - delta_row), (player_col - delta_col));
		paint_square(player_row, player_col);
		paint_terminal((player_row - delta_row), (player_col - delta_col));
		paint_terminal(player_row, player_col);
		if (move_count >= 0)
		{
			move_count ++;
		}
		if (is_diagonal_move_made && (move_count >= 0))
		{
			move_count ++;
		}
	}
}


void light_led(void)
{
	if (undo_capacity == 0)
	{
		PORTA = (PORTA & 0b00000011);
	}
	if (undo_capacity == 1)
	{
		PORTA = (PORTA & 0b00000011) | 0b00000100;
	}
	if (undo_capacity == 2)
	{
		PORTA = (PORTA & 0b00000011) | 0b00001100;
	}
	if (undo_capacity == 3)
	{
		PORTA = (PORTA & 0b00000011) |  0b00011100;
	}
	if (undo_capacity == 4)
	{
		PORTA = (PORTA & 0b00000011) |  0b00111100;
	}
	if (undo_capacity == 5)
	{
		PORTA = (PORTA & 0b00000011) |  0b01111100;
	}
	if (undo_capacity == 6)
	{
		PORTA = (PORTA & 0b00000011) | 0b11111100;
	}
}

int move_count = 0;
uint8_t repaint_terminal = 1;
int8_t is_box_pushed = 0;
// This function handles player movements.
void move_player(int8_t delta_row, int8_t delta_col)
	{
	//                    Implementation Suggestions
	//                    ==========================
	//
	//    Below are some suggestions for how to implement the first few
	//    features. These are only suggestions, you are absolutely not
	//   required to follow them if you know what you're doing, they're
	//     just here to help you get started. The suggestions for the
	//       earlier features are more detailed than the later ones.
	//
	// +-----------------------------------------------------------------+
	// |            Move Player with Push Buttons/Terminal               |
	// +-----------------------------------------------------------------+
	// | 1. Remove the display of the player icon from the current       |
	// |    location.                                                    |
	// |      - You may find the function flash_player() useful.         |
	// | 2. Calculate the new location of the player.                    |
	// |      - You may find creating a function for this useful.        |
	// | 3. Update the player location (player_row and player_col).      |
	// | 4. Draw the player icon at the new player location.             |
	// |      - Once again, you may find the function flash_player()     |
	// |        useful.                                                  |
	// | 5. Reset the icon flash cycle in the caller function (i.e.,     |
	// |    play_game()).                                                |
	// +-----------------------------------------------------------------+
	//
	// +-----------------------------------------------------------------+
	// |                      Game Logic - Walls                         |
	// +-----------------------------------------------------------------+
	// | 1. Modify this function to return a flag/boolean for indicating |
	// |    move validity - you do not want to reset icon flash cycle on |
	// |    invalid moves.                                               |
	// | 2. Modify this function to check if there is a wall at the      |
	// |    target location.                                             |
	// | 3. If the target location contains a wall, print one of your 3  |
	// |    'hit wall' messages and return a value indicating an invalid |
	// |    move.                                                        |
	// | 4. Otherwise make the move, clear the message area of the       |
	// |    terminal and return a value indicating a valid move.         |
	// +-----------------------------------------------------------------+
	//
	// +-----------------------------------------------------------------+
	// |                      Game Logic - Boxes                         |
	// +-----------------------------------------------------------------+
	// | 1. Modify this function to check if there is a box at the       |
	// |    target location.                                             | 
	// | 2. If the target location contains a box, see if it can be      |
	// |    pushed. If not, print a message and return a value           |
	// |    indicating an invalid move.                                  |
	// | 3. Otherwise push the box and move the player, then clear the   |
	// |    message area of the terminal and return a valid indicating a |
	// |    valid move.                                                  |
	// +-----------------------------------------------------------------+
	
	int8_t valid_move = 1;
/*	uint8_t animation;*/
	
/*	uint32_t last_target_box_flash_time =  get_current_time();*/

	player_visible = true;
	flash_player();
	paint_terminal_backgound(player_row, player_col);
	player_position(delta_row, delta_col);
	flash_player();
	display_player_terminal(player_row, player_col);
	move_terminal_cursor(4, 8);
	set_display_attribute(BG_BLACK);

	
	if (is_wall(player_row, player_col))
	{
		const char* hit_wall_msg[] = {PSTR("I've hit a wall!                 "), PSTR("Ouch, there's a wall right there!"), PSTR("I'm blocked by a wall!           ")};
		int rand_index = rand()%3;
		move_terminal_cursor(4, 8);
		set_display_attribute(BG_BLACK);
		printf_P(hit_wall_msg[rand_index]);
		player_visible = true;
		flash_player();
		player_position(-delta_row, -delta_col);
		flash_player();
		valid_move = 0;
		invaid_moves_sound();
	}
	
	else
	{
		move_terminal_cursor(4, 8);
 		clear_to_end_of_line();
	}
	
	int8_t target_row  = player_row + delta_row;
	int8_t target_col = player_col + delta_col;
	
	bool box_move = false;
	
	if (is_box(player_row, player_col))
	{
		box_move = true;
		if (target_row > (MATRIX_NUM_ROWS - 1))
		{
			target_row = 0;
		}
		if (target_col > (MATRIX_NUM_COLUMNS - 1))
		{
			target_col = 0;
		}
		if (target_row < 0)
		{
			target_row = MATRIX_NUM_ROWS - 1;
		}
					
		if (target_col < 0)
		{
			target_col = MATRIX_NUM_COLUMNS - 1;
		}
		
		if (is_wall(target_row, target_col))
		{
			move_terminal_cursor(4, 8);
			printf_P(PSTR("Cannot push box onto wall!"));
			player_visible = true;
			flash_player();
 			player_position(-delta_row, -delta_col);
			flash_player();
			valid_move = 0;
			invaid_moves_sound();
		}
		
		if (is_box(target_row, target_col))
		{
			move_terminal_cursor(4, 8);
			set_display_attribute(BG_BLACK);
			printf_P(PSTR("Cannot stack boxes!"));
			player_visible = true;
			flash_player();
 			player_position(-delta_row, -delta_col);
			flash_player();
			invaid_moves_sound();
		}
		
		else if (valid_move)
		{
			if (board[target_row][target_col] == TARGET)
			{
				
				is_animation_play = 1;
				move_terminal_cursor(0, 0);
				is_box_pushed = 1;	// handles box pushed onto a target.
				redo_capacity = 0;
				board[target_row][target_col] = BOX | TARGET;
				store_moves(delta_row, delta_col, is_box_pushed, player_row, player_col);
// 				if (is_animation_play)
// 				{
// 					uint32_t target_box_flash_time = get_current_time();
// 					if (target_box_flash_time > last_target_box_flash_time + 200)
// 					{
// 						if (animation == 0)
// 						{
// 							ledmatrix_update_pixel(target_row, target_col, COLOUR_WALL);
// 							animation++;
// 							
// 						}
// 						else if (animation == 1)
// 						{
// 							ledmatrix_update_pixel(target_row, target_col, COLOUR_TARGET);
// 							animation ++;
// 						}
// 						else if (animation == 2)
// 						{
// 							ledmatrix_update_pixel(target_row, target_col, COLOUR_PLAYER);
// 							is_animation_play = 0;
// 							
// 						}
// 					}
// 					last_target_box_flash_time = target_box_flash_time;
// 				}
// 				if ((target_box_flash_time > last_target_box_flash_time + 1) && is_animation_play)
// 				{
// 					printf("loop entered");
// 					ledmatrix_update_pixel(target_row, target_col, COLOUR_WALL);
// 					last_target_box_flash_time = target_box_flash_time;
// 				}
// 				if ((target_box_flash_time > last_target_box_flash_time + 1) && is_animation_play)
// 				{
// 					ledmatrix_update_pixel(target_row, target_col, COLOUR_TARGET);
// 					last_target_box_flash_time = target_box_flash_time;
// 				}
// 				if ((target_box_flash_time > last_target_box_flash_time + 200) && is_animation_play)
// 				{
// 					ledmatrix_update_pixel(target_row, target_col, COLOUR_PLAYER);
// 					last_target_box_flash_time = target_box_flash_time;
// 					is_animation_play = 0;
// 				}
				paint_square(target_row, target_col);
				board[player_row][player_col] = ROOM;
				set_display_attribute(BG_BLACK);
				move_terminal_cursor(4, 8);
				printf_P(PSTR("Box moved onto target"));
				paint_terminal(target_row, target_col);
/*				flash_target_box(target_row, target_col);*/
				play_box_sound();
				
			}
			else 
			{
				if (board[player_row][player_col] == (BOX | TARGET))
				{
					is_box_pushed = 1;	//handles box pushed off of target
					redo_capacity = 0;
					board[target_row][target_col] = BOX;
					board[player_row][player_col] = TARGET;
					store_moves(delta_row, delta_col, is_box_pushed, player_row - delta_row, player_col - delta_col);
					paint_square(target_row, target_col);
					paint_terminal(target_row, target_col);
					push_box_sound();
				}
				else
				{
						//handles box being pushed around the room.
					redo_capacity = 0;
					board[target_row][target_col] = BOX;
					board[player_row][player_col] = ROOM;
					uint8_t previous_box_row = player_row;
					uint8_t previous_box_col =  player_col;
					store_moves(delta_row, delta_col, 1, previous_box_row, previous_box_col);
					//printf("is box pushed val %d", previous_moves[0].is_box_pushed);
 					//printf("test: %d", previous_moves[0].previous_box_col);
 					//printf("test2 %d", previous_moves[0].previous_box_row);
					paint_square(target_row, target_col);
					paint_terminal(target_row, target_col);
					push_box_sound();
				}
			}
			
		}

	}

	if (valid_move)
	{
		if (!box_move) {
		is_box_pushed = 0;
		redo_capacity = 0;
		store_moves(delta_row, delta_col, is_box_pushed, player_row, player_col);
		}
		move_count ++;
	}
}

void move_diagonal(int8_t delta_row, int8_t delta_col)
{
	uint8_t valid_move = 1;
	int8_t target_row = player_row + delta_row;
	int8_t target_col = player_col + delta_col;
	if (target_row > (MATRIX_NUM_ROWS - 1))
	{
		target_row = 0;
	}
	if (target_col > (MATRIX_NUM_COLUMNS - 1))
	{
		target_col = 0;
	}
	if (target_row < 0)
	{
		target_row = MATRIX_NUM_ROWS - 1;
	}
	
	if (target_col < 0)
	{
		target_col = MATRIX_NUM_COLUMNS - 1;
	}
	
	if (is_box(target_row, player_col) && is_box(player_row, target_col))
	{
		move_terminal_cursor(4, 8);
		clear_to_end_of_line();
		set_display_attribute(BG_BLACK);
		printf_P(PSTR("Boxes cannot be pushed diagonally"));
		invaid_moves_sound();
		valid_move = 0;
	}
	else if (is_box(target_row, target_col))
	{
		move_terminal_cursor(4, 8);
		clear_to_end_of_line();
		set_display_attribute(BG_BLACK);
		printf_P(PSTR("Boxes cannot be pushed diagonally"));
		invaid_moves_sound();
		valid_move = 0;
	}
	else if (is_wall(target_row, target_col))
	{
		move_terminal_cursor(4, 8);
		clear_to_end_of_line();
		set_display_attribute(BG_BLACK);
		printf_P(PSTR("Invalid move :("));
		invaid_moves_sound();
		valid_move = 0;
	}
	else if (is_wall(target_row, player_col) && is_wall(player_row, target_col))
	{
		move_terminal_cursor(4, 8);
		clear_to_end_of_line();
		set_display_attribute(BG_BLACK);
		printf_P(PSTR("Invalid move :("));
		invaid_moves_sound();
		valid_move = 0;
	}
	else if (is_wall(target_row, player_col) && is_box(player_row, target_col))
	{
		move_terminal_cursor(4, 8);
		clear_to_end_of_line();
		set_display_attribute(BG_BLACK);
		printf_P(PSTR("Boxes cannot be pushed diagonally"));
		invaid_moves_sound();
		valid_move = 0;
	}
	else if (is_box(target_row, player_col) && is_wall(player_row, target_col))
	{
		move_terminal_cursor(4, 8);
		clear_to_end_of_line();
		set_display_attribute(BG_BLACK);
		printf_P(PSTR("Boxes cannot be pushed diagonally"));
		invaid_moves_sound();
		valid_move = 0;
	}
	if (valid_move)
	{
		
		move_player(delta_row, delta_col);
/*		store_moves(delta_row, delta_col, is_box_pushed, player_row, player_col, 1);*/
		move_count ++;
		
	}
}

// This function checks if the game is over (i.e., the level is solved), and
// returns true iff (if and only if) the game is over.
bool is_game_over(void)
{
	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row ++)
	{
		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col ++)
		{
			if (board[row][col]&TARGET)
			{
				if (!(board[row][col]&BOX))
				{
					return false;
				}
			}
		}
	}
	return true;
}

void EEPROM_write(unsigned int uiAddress, unsigned char ucData)
{
	/* Wait for completion of previous write */
	while(EECR & (1<<EEPE))
	;
	/* Set up address and Data Registers */
	EEAR = uiAddress;
	EEDR = ucData;
	/* Write logical one to EEMPE */
	EECR |= (1<<EEMPE);
	/* Start eeprom write by setting EEPE */
	EECR |= (1<<EEPE);
}

// void save_game(void)
// {
// 	game_saved = 1;
// 	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row ++)
// 	{
// 		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col ++)
// 		{
// 			EEPROM_write(&board[row][col], board[row][col]);
// 			
// 		}
// 	}
// 	EEPROM_write(&player_row, player_row);
// 	EEPROM_write(&player_col, player_col);
// 	EEPROM_write(&move_count, move_count);
// 	EEPROM_write(&timer_count, timer_count);
// 	EEPROM_write(0x3E, game_saved);
// 	EEPROM_write(&start_game_2, start_game_2);
// }

void save_game(void)
{
	int board_address = 0x00;
	game_saved = 1;
	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row ++)
	{
		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col ++)
		{
			
			EEPROM_write(board_address++, board[row][col]);
			
		}
	}
	EEPROM_write(0x81, player_row);
	EEPROM_write(0x82, player_col);
	EEPROM_write(0x83, move_count);
	EEPROM_write(0x84, timer_count);
	EEPROM_write(0x85, game_saved);
	EEPROM_write(0x86, start_game_2);
}
unsigned char EEPROM_read(unsigned int uiAddress)
{
	/* Wait for completion of previous write */
	while(EECR & (1<<EEPE))
	;
	/* Set up address register */
	EEAR = uiAddress;
	/* Start eeprom read by writing EERE */
	EECR |= (1<<EERE);
	/* Return data from Data Register */
	return EEDR;
}

// void restore_game(void)
// {
// 	clear_terminal();
// 	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row ++)
// 	{
// 		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col ++)
// 		{
// 			board[row][col] = EEPROM_read(&board[row][col]);
// 			paint_square(row, col);
// 			paint_terminal_backgound(row, col);
// 		}
// 	}
// 	player_row = EEPROM_read(&player_row);
// 	player_col = EEPROM_read(&player_col);
// 	move_count = EEPROM_read(&move_count);
// 	paint_terminal(player_row, player_col);
// 	start_game_2 = EEPROM_read(&start_game_2);
// 	timer_count = EEPROM_read(&timer_count);
// 	if (!start_game_2)
// 	{
// 		move_terminal_cursor(1, 25);
// 		set_display_attribute(BG_BLACK);
// 		printf_P(PSTR("AVR Sokoban - Level 1"));
// 	}
// 	else
// 	{
// 		move_terminal_cursor(1, 25);
// 		set_display_attribute(BG_BLACK);
// 		printf_P(PSTR("AVR Sokoban - Level 2"));
// 	}
// 	//delete_save();
// 	play_game();
// 	
// }
// 
// void delete_save(void)
// {
// 	
// 	game_saved = 0;
// 	EEPROM_write(&player_row, 0);
// 	EEPROM_write(&player_col, 0);
// 	EEPROM_write(0x3E, game_saved);
// 	EEPROM_write(&move_count, 0);
// 	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row ++)
// 	{
// 		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col ++)
// 		{
// 			EEPROM_write(&board[row][col], 0);
// 				
// 		}
// 	}
// }

void restore_game(void)
{
	int board_address = 0x00;
	
	clear_terminal();
	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row ++)
	{
		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col ++)
		{
			board[row][col] = EEPROM_read(board_address++);
			paint_square(row, col);
			paint_terminal_backgound(row, col);
		}
	}
	player_row = EEPROM_read(0x81);
	player_col = EEPROM_read(0x82);
	move_count = EEPROM_read(0x83);
	paint_terminal(player_row, player_col);
	start_game_2 = EEPROM_read(0x86);
	timer_count = EEPROM_read(0x84);
	if (!start_game_2)
	{
		move_terminal_cursor(1, 25);
		set_display_attribute(BG_BLACK);
		printf_P(PSTR("AVR Sokoban - Level 1"));
	}
	else
	{
		move_terminal_cursor(1, 25);
		set_display_attribute(BG_BLACK);
		printf_P(PSTR("AVR Sokoban - Level 2"));
	}
	//delete_save();
	play_game();
	
}

void delete_save(void)
{
	int board_address = 0x00;
	game_saved = 0;
	EEPROM_write(0x81, 0);
	EEPROM_write(0x82, 0);
	EEPROM_write(0x85, game_saved);
	EEPROM_write(0x83, 0);
	for (uint8_t row = 0; row < MATRIX_NUM_ROWS; row ++)
	{
		for (uint8_t col = 0; col < MATRIX_NUM_COLUMNS; col ++)
		{
			EEPROM_write(board_address++, 0);
			
		}
	}
}