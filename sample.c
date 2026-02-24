/****************************************Copyright (c)****************************************************
**                                      
**                                 http://www.powermcu.com
**
**--------------File Info---------------------------------------------------------------------------------
** File name:               main.c
** Descriptions:            The GLCD application function
**
**--------------------------------------------------------------------------------------------------------
** Created by:              AVRman
** Created date:            2010-11-7
** Version:                 v1.0
** Descriptions:            The original version
**
**--------------------------------------------------------------------------------------------------------
** Modified by:             Paolo Bernardi
** Modified date:           03/01/2020
** Version:                 v2.0
** Descriptions:            basic program for LCD and Touch Panel teaching
**
*********************************************************************************************************/

/* Includes ------------------------------------------------------------------*/
#include "LPC17xx.h"
#include "GLCD.h" 
#include "timer.h"
#include "button.h"
#include "../RIT/RIT.h"
#include "../joystick/joystick.h"
#include "../adc/adc.h"
#include "../music/music.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#ifdef SIMULATOR
	extern uint8_t ScaleFlag; // <- ScaleFlag needs to visible in order for the emulator to find the symbol (can be placed also inside system_LPC17xx.h but since it is RO, it needs more work)
#endif

#define FIELD_WIDTH 10
#define FIELD_HEIGHT 20
#define BLOCK_SIZE 10
#define FIELD_OFFSET_X 5
#define FIELD_OFFSET_Y 10

#define COLOUR_BACKGROUND Black
#define COLOUR_BORDER White
#define COLOUR_TEXT White
#define COLOUR_BLOCK White

#define DROP_THRESHOLD 1000

#define POWERUP_NONE 0
#define POWERUP_CLEAR_HALF 1
#define POWERUP_SLOWDOWN 2

#define COLOUR_POWERUP_CLEAR_HALF Blue2
#define COLOUR_POWERUP_SLOWDOWN Cyan

typedef struct {
	uint8_t x;
	uint8_t y;
	uint8_t type;
	uint8_t active;
} Powerup;

volatile uint8_t timer_flag = 0;

const uint8_t tetrominocad_shape[7][4][4][4] = {
	// I
  {
		{{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
    {{0,0,1,0},{0,0,1,0},{0,0,1,0},{0,0,1,0}},
    {{0,0,0,0},{0,0,0,0},{1,1,1,1},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{0,1,0,0},{0,1,0,0}}
	},
  // O
  {
		{{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}}
  },
  // T
  {
		{{0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{0,1,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}}
	},
  // J
  {
		{{1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
		{{0,1,1,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}},
		{{0,0,0,0},{1,1,1,0},{0,0,1,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{1,1,0,0},{0,0,0,0}}
	},
	// L
  {
		{{0,0,1,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,1,0},{1,0,0,0},{0,0,0,0}},
    {{1,1,0,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}}
	},
  // S
  {
		{{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,0,0}},
    {{0,0,0,0},{0,1,1,0},{1,1,0,0},{0,0,0,0}},
    {{1,0,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}}
	},
	// Z
  {
		{{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,0,1,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,0,0},{0,1,1,0},{0,0,0,0}},
    {{0,1,0,0},{1,1,0,0},{1,0,0,0},{0,0,0,0}}
	}
};

const uint16_t tetromino_colours[7] = {
	Cyan, Yellow, Magenta, Blue, White, Green, Red
};

typedef struct {
	uint8_t field[FIELD_HEIGHT][FIELD_WIDTH];
	uint8_t current_type;
	uint8_t current_rotation;
	int8_t current_x;
	int8_t current_y;
	uint32_t score;
	uint32_t high_score;
	uint32_t lines_cleared;
	uint8_t game_state;
	uint8_t soft_drop_active;
	uint32_t drop_counter;
	uint32_t drop_threshold;
	uint32_t base_drop_threshold;
	uint8_t slowdown_powerup_active;
	uint32_t slowdown_timer;
	uint8_t lines_since_last_powerup;
	uint8_t lines_since_last_malus;
	Powerup powerup;
} GameState;

GameState game;

volatile uint8_t joy_left_pressed = 0;
volatile uint8_t joy_right_pressed = 0;
volatile uint8_t joy_up_pressed = 0;
volatile uint8_t joy_down_pressed = 0;
volatile uint8_t joy_down_released = 0;

void init_game(void);
void reset_game(void);
void draw_field(void);
void draw_block(uint8_t x, uint8_t y, uint16_t color);
void draw_current_tetromino(uint16_t color);
void erase_current_tetromino(void);
uint8_t check_collision(int8_t x, int8_t y, uint8_t rotation);
void place_tetromino(void);
void generate_new_tetromino(void);
void move_left(void);
void move_right(void);
void rotate_tetromino(void);
void soft_drop_enable(void);
void soft_drop_disable(void);
void hard_drop(void);
void check_and_clear_lines(void);
void update_score_display(void);
void game_over(void);
void game_tick(void);
void process_inputs(void);
void spawn_powerup(void);
void activate_powerup(uint8_t type);
void activate_powerup_clear_hald(void);
void activate_powerup_slowdown(void);
void add_malus_line(void);

void init_game(void) {
	game.high_score = 0;
	reset_game();
}

void reset_game(void) {
	int i, j;
	for(i = 0; i < FIELD_HEIGHT; i++) {
		for(j = 0; j < FIELD_WIDTH; j++) {
			game.field[i][j] = 0;
		}
	}
	game.score = 0;
	game.lines_cleared = 0;
	game.game_state = 0;
	game.soft_drop_active = 0;
	game.drop_counter = 0;
	game.drop_threshold = DROP_THRESHOLD;
	game.current_type = 0;
	game.current_x = 0;
	game.current_y = 0;
	game.current_rotation = 0;
	game.drop_threshold = 1000;
	game.base_drop_threshold = 1000;
	game.slowdown_powerup_active = 0;
	game.slowdown_timer = 0;
	game.lines_since_last_powerup = 0;
	game.lines_since_last_malus = 0;
	game.powerup.active = 0;
	game.powerup.type = POWERUP_NONE;
	
	LCD_Clear(COLOUR_BACKGROUND);
	draw_field();
	update_score_display();
	
	GUI_Text(150, 100, (uint8_t *)"Press KEY1", COLOUR_TEXT, COLOUR_BACKGROUND);
  GUI_Text(150, 115, (uint8_t *)"to Start", COLOUR_TEXT, COLOUR_BACKGROUND);
}

void draw_field(void) {
uint16_t x1 = FIELD_OFFSET_X - 2;
uint16_t y1 = FIELD_OFFSET_Y - 2;
uint16_t x2 = FIELD_OFFSET_X + FIELD_WIDTH * BLOCK_SIZE + 2;
uint16_t y2 = FIELD_OFFSET_Y + FIELD_HEIGHT * BLOCK_SIZE + 2;

LCD_DrawLine(x1, y1, x2, y1, COLOUR_BORDER);
LCD_DrawLine(x2, y1, x2, y2, COLOUR_BORDER);
LCD_DrawLine(x2, y2, x1, y2, COLOUR_BORDER);
LCD_DrawLine(x1, y2, x1, y1, COLOUR_BORDER);

	for (int i = 0; i < FIELD_HEIGHT; i++) {
		for (int j = 0; j < FIELD_WIDTH; j++) {
			uint16_t color = COLOUR_BACKGROUND;
			if (game.field[i][j] >= 1 && game.field[i][j] <= 7) {
				color = tetromino_colours[game.field[i][j] - 1];
			}
			else if (game.field[i][j] >= 10 && game.field[i][j] <= 12) {
				if (game.field[i][j] - 10 == POWERUP_CLEAR_HALF) color = COLOUR_POWERUP_CLEAR_HALF;
				else if (game.field[i][j] - 10 == POWERUP_SLOWDOWN) color = COLOUR_POWERUP_SLOWDOWN;
			}
			draw_block(j, i, color);
		}
	}
}

void draw_block(uint8_t x, uint8_t y, uint16_t colour) {
	uint16_t px = FIELD_OFFSET_X + x * BLOCK_SIZE;
	uint16_t py = FIELD_OFFSET_Y + y * BLOCK_SIZE;
	
	LCD_FillRect(px, py, px + BLOCK_SIZE - 1, py + BLOCK_SIZE - 1, colour);
	//LCD_DrawRect(px, py, px + BLOCK_SIZE - 1, py + BLOCK_SIZE - 1, COLOUR_BORDER);
}

void draw_current_tetromino (uint16_t colour) {
	int i, j;
	for (i = 0; i < 4; i++) {
		for (j = 0; j < 4; j++) {
			if (tetrominocad_shape[game.current_type][game.current_rotation][i][j]) {
				int x = game.current_x + j;
				int y = game.current_y + i;
				if (y >= 0 && y < FIELD_HEIGHT && x >= 0 && x < FIELD_WIDTH) {
					draw_block(x, y, colour);
				}
			}
		}
	}
}

void erase_current_tetromino(void) {
	int i, j;
	for (i = 0; i < 4; i++) {
		for (j = 0; j < 4; j++) {
			if (tetrominocad_shape[game.current_type][game.current_rotation][i][j]) {
				int x = game.current_x + j;
				int y = game.current_y + i;
				if (y >= 0 && y < FIELD_HEIGHT && x >= 0 && x < FIELD_WIDTH) {
					draw_block(x, y, COLOUR_BACKGROUND);
				}
			}
		}
	}
}

uint8_t check_collision (int8_t x, int8_t y, uint8_t rotation) {
	int i, j;
	for (i = 0; i < 4; i++) {
		for (j = 0; j < 4; j++) {
			if (tetrominocad_shape[game.current_type][rotation][i][j]) {
				int check_x = x + j;
				int check_y = y + i;
				if (check_x < 0 || check_x >= FIELD_WIDTH || check_y >= FIELD_HEIGHT) {
					return 1;
				}
				if (check_y >= 0 && game.field[check_y][check_x] != 0) {
					return 1;
				}
			}
		}
	}
	return 0;
}

void place_tetromino(void) {
	int i, j;
	uint8_t game_over_flag = 0;
	for (i = 0; i < 4; i++) {
		for (j = 0; j < 4; j++) {
			if (tetrominocad_shape[game.current_type][game.current_rotation][i][j]) {
				int x = game.current_x + j;
				int y = game.current_y + i;
				if (y < 0) {
					game_over_flag = 1;
				}
				else if (y < FIELD_HEIGHT && x >= 0 && x < FIELD_WIDTH) {
					game.field[y][x] = game.current_type + 1;
				}
			}
		}
	}
	if (game_over_flag) {
		game_over();
		return;
	}
	
	game.score += 10;
	check_and_clear_lines();
	generate_new_tetromino();
}

void generate_new_tetromino(void) {
	game.current_type = rand() % 7;
	game.current_rotation = 0;
	game.current_x = FIELD_WIDTH / 2 - 2;
	game.current_y = 0;
	
	if (check_collision(game.current_x, game.current_y, game.current_rotation)) {
		game_over();
		return;
	}
	draw_current_tetromino(tetromino_colours[game.current_type]);
}
	
void move_left(void) {
	if (game.game_state != 1) return;
	if (!check_collision(game.current_x - 1, game.current_y, game.current_rotation)) {
		erase_current_tetromino();
		game.current_x--;
		draw_current_tetromino(tetromino_colours[game.current_type]);
	}
}

void move_right(void) {
	if (game.game_state != 1) return;
	if (!check_collision(game.current_x + 1, game.current_y, game.current_rotation)) {
		erase_current_tetromino();
		game.current_x++;
		draw_current_tetromino(tetromino_colours[game.current_type]);
	}
}

void rotate_tetromino(void) {
	if (game.game_state != 1) return;
	uint8_t new_rotation = (game.current_rotation + 1) % 4;
	if (!check_collision(game.current_x, game.current_y, new_rotation)) {
		erase_current_tetromino();
		game.current_rotation = new_rotation;
		draw_current_tetromino(tetromino_colours[game.current_type]);
	}
}

void update_game_speed(uint16_t adc_value) {
	if (game.game_state != 1) return;
	if (adc_value < 800) {
		game.base_drop_threshold = 1000;
	}
	else if (adc_value < 1500) {
		game.base_drop_threshold = 500;
	}
	else if (adc_value < 2500) {
		game.base_drop_threshold = 333;
	}
	else if (adc_value < 3300) {
		game.base_drop_threshold = 250;
	}
	else {
		game.base_drop_threshold = 200;
	}
	
	if (game.slowdown_powerup_active) {
		game.drop_threshold = 1000;
	}
	else if (game.soft_drop_active) {
		game.drop_threshold = game.base_drop_threshold / 2;
	}
	else {
		game.drop_threshold = game.base_drop_threshold;
	}
}

void soft_drop_enable(void) {
	if (game.game_state != 1) return;
	if (!game.soft_drop_active) {
		game.soft_drop_active = 1;
		if (!game.slowdown_powerup_active) {
			game.drop_threshold = game.base_drop_threshold / 2;
		}
	}
}

void soft_drop_disable(void) {
	if (game.game_state != 1) return;
	if (!game.soft_drop_active) {
		game.soft_drop_active = 1;
		if (!game.slowdown_powerup_active) {
			game.drop_threshold = game.base_drop_threshold;
		}
		else {
			game.drop_threshold = 1000;
		}
	}
}

void hard_drop(void) {
	if (game.game_state != 1) return;
	erase_current_tetromino();
	while (!check_collision(game.current_x, game.current_y + 1, game.current_rotation)) {
		game.current_y++;
	}
	draw_current_tetromino(tetromino_colours[game.current_type]);
	place_tetromino();
}

void add_malus_line(void) {
	for (int j = 0; j < FIELD_WIDTH; j++) {
		if (game.field[0][j] != 0) {
			game_over();
			return;
		}
	}
	for (int i = 0; i < FIELD_HEIGHT - 1; i++) {
		for (int k = 0; k < FIELD_WIDTH; k++) {
			game.field[i][k] = game.field[i + 1][k];
		}
	}
	int positions[FIELD_WIDTH];
	for (int l = 0; l < FIELD_WIDTH; l++) {
		positions[l] = l;
	}
	for (int m = FIELD_WIDTH - 1; m > 0; m--) {
		int n = rand() % (m + 1);
		int temp = positions[m];
		positions[m] = positions[n];
		positions[n] = temp;
	}
	for (int o = 0; o < FIELD_WIDTH; o++) {
		game.field[FIELD_HEIGHT - 1][o] = 0;
	}
	for (int p = 0; p < 7; p++) {
		int pos = positions[p];
		game.field[FIELD_HEIGHT - 1][pos] = (rand() % 7) + 1;
	}
	draw_field();
	if (check_collision(game.current_x, game.current_y, game.current_rotation)) {
		game_over();
		return;
	}
	draw_current_tetromino(tetromino_colours[game.current_type]);
}

void check_and_clear_lines(void) {
	int i = FIELD_HEIGHT - 1;
	int j, k;
	uint8_t cleared_count = 0;
	while (i >= 0) {
		uint8_t full = 1;
		for (j = 0; j < FIELD_WIDTH; j++) {
			if (game.field[i][j] == 0) {
				full = 0;
				break;
			}
		}
		if (!full) {
			i--;
			continue;
		}
		cleared_count++;
		for (k = i; k > 0; k--) {
			for (j = 0; j < FIELD_WIDTH; j++) {
				game.field[k][j] = game.field[k - 1][j];
			}
		}
		for (j = 0; j < FIELD_WIDTH; j++) {
			game.field[0][j] = 0;
		}
	}
	if (cleared_count) {
		game.lines_cleared += cleared_count;
		game.score += (cleared_count == 4) ? 600 : (cleared_count * 100);
		update_score_display();
		draw_field();
	}
}

void update_score_display(void) {
  char buffer[20];
    
  LCD_FillRect(150, 10, 230, 100, COLOUR_BACKGROUND);
    
  GUI_Text(150, 10, (uint8_t *)"High Score:", COLOUR_TEXT, COLOUR_BACKGROUND);
  sprintf(buffer, "%lu", game.high_score);
  GUI_Text(150, 25, (uint8_t *)buffer, COLOUR_TEXT, COLOUR_BACKGROUND);
    
  GUI_Text(150, 45, (uint8_t *)"Score:", COLOUR_TEXT, COLOUR_BACKGROUND);
  sprintf(buffer, "%lu", game.score);
  GUI_Text(150, 60, (uint8_t *)buffer, COLOUR_TEXT, COLOUR_BACKGROUND);
    
  GUI_Text(150, 80, (uint8_t *)"Lines:", COLOUR_TEXT, COLOUR_BACKGROUND);
  sprintf(buffer, "%lu", game.lines_cleared);
	GUI_Text(150, 95, (uint8_t *)buffer, COLOUR_TEXT, COLOUR_BACKGROUND);
}

void game_over(void) {
	game.game_state = 2;
	if (game.score > game.high_score) {
		game.high_score = game.score;
	}
	GUI_Text(150, 130, (uint8_t *)"GAME OVER", COLOUR_TEXT, COLOUR_BACKGROUND);
	GUI_Text(150, 145, (uint8_t *)"Press KEY1", COLOUR_TEXT, COLOUR_BACKGROUND);
	GUI_Text(150, 160, (uint8_t *)"to Restart", COLOUR_TEXT, COLOUR_BACKGROUND);
}

void game_tick(void) {
	if (game.slowdown_powerup_active) {
		if (game.slowdown_timer > 0) {
			game.slowdown_timer--;
		}
		else {
			game.slowdown_powerup_active = 0;
			if (game.soft_drop_active) {
				game.drop_threshold = game.base_drop_threshold / 2;
			}
			else {
				game.drop_threshold = game.base_drop_threshold;
			}
		}
	}
	if (game.game_state != 1) return;
	game.drop_counter++;
	if (game.drop_counter >= game.drop_threshold) {
		game.drop_counter = 0;
		if (!check_collision(game.current_x, game.current_y + 1, game.current_rotation)) {
			erase_current_tetromino();
			game.current_y++;
			draw_current_tetromino(tetromino_colours[game.current_type]);
		}
		else {
			place_tetromino();
		}
	}
}

void process_inputs(void) {
	if (joy_left_pressed) {
		joy_left_pressed = 0;
		move_left();
	}
	if (joy_right_pressed) {
		joy_right_pressed = 0;
		move_right();
	}
	if (joy_up_pressed) {
		joy_up_pressed = 0;
		rotate_tetromino();
	}
	if (joy_down_pressed) {
		joy_down_pressed = 0;
		soft_drop_enable();
	}
	if (joy_down_released) {
		joy_down_released = 0;
		soft_drop_disable();
	}
}

void spawn_powerup(void) {
	int occupied_blocks[FIELD_HEIGHT * FIELD_WIDTH][2];
	int count = 0;
	for (int i = 0; i < FIELD_HEIGHT; i++) {
		for (int j = 0; j < FIELD_WIDTH; j++) {
			if (game.field[i][j] != 0 && game.field[i][j] < 10) {
				occupied_blocks[count][0] = j;
				occupied_blocks[count][1] = i;
				count++;
			}
		}
	}
	if (count == 0) return;
	int random_index = rand() % count;
	int x = occupied_blocks[random_index][0];
	int y = occupied_blocks[random_index][1];
	uint8_t powerup_type = (rand() % 2) + 1;
	game.field[y][x] = 10 + powerup_type;
	game.powerup.x = x;
	game.powerup.y = y;
	game.powerup.type = powerup_type;
	game.powerup.active = 1;
	draw_field();
}

void activate_powerup_clear_half(void) {
	int lines_to_clear = FIELD_HEIGHT / 2;
	int actual_cleared = 0;	
	for (int i = FIELD_HEIGHT - 1; i >= FIELD_HEIGHT - lines_to_clear && i >= 0; i--) {
		uint8_t has_blocks = 0;
		for (int j = 0; j < FIELD_WIDTH; j++) {
			if (game.field[i][j] != 0) {
				has_blocks = 1;
				break;
			}
		}
		if (has_blocks) actual_cleared++;
	}
	int full_groups = actual_cleared / 4;
	int remainder = actual_cleared % 4;
	game.score += full_groups * 600;
	if (remainder > 0) {
		game.score += remainder * 100;
	}
	game.lines_cleared += actual_cleared;
	draw_field();
	update_score_display();
}

void activate_powerup_slowdown(void) {
	game.slowdown_powerup_active = 1;
	game.slowdown_timer = 15000;
	game.drop_threshold = 1000;
}

void activate_powerup(uint8_t type) {
	switch(type) {
		case POWERUP_CLEAR_HALF:
			activate_powerup_clear_half();
			break;
		case POWERUP_SLOWDOWN:
			activate_powerup_slowdown();
			break;
	}
	game.powerup.active = 0;
}
	
int main(void)
{
  SystemInit();  						/* System Initialization (i.e., PLL)  */
  LCD_Initialization();	
	ADC_init();
	/* DAC initialization */
	LPC_PINCON->PINSEL1 |= (1<<21);
	LPC_PINCON->PINSEL1 &= ~(1<<20);			/* pin 0.26 is AOUT */
	LPC_GPIO0->FIODIR |= (1<<26);					/* needed only for software debugging */
	LPC_SC->PCONP |= (1 << 22);
	LPC_SC->PCONP |= (1 << 23);
	init_game();
	init_timer(0, 0x6108); 	/* 1ms * 25MHz = 25000 ~= 0x6108 */
	enable_timer(0);
	init_RIT(0x004C4B40);  		/* 50ms for joystick polling */
	enable_RIT();
	BUTTON_init();
	joystick_init();
	
	while(1) {
		process_inputs();
	}
	
	LPC_SC->PCON |= 0x1;			/* power-down	mode										*/
	LPC_SC->PCON &= ~(0x2);						
	SCB->SCR |= 0x2;					/* set SLEEPONEXIT */
	
	__ASM("wfi");

}

/*********************************************************************************************************
      END FILE
*********************************************************************************************************/