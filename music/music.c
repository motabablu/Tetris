#include "LPC17xx.h"
#include "music.h"
#include "timer.h"

NOTE tetris_theme[] = {
	{a3, time_semiminima}, {b3, time_semicroma}, {c4, time_semiminima},
	{d4, time_semiminima}, {e4, time_semicroma}, {pause, time_semicroma},
	{a3, time_semicroma}, {b3, time_semiminima}, {c4, time_semicroma},
	{d4, time_semicroma}, {e4, time_semiminima}, {pause, time_semiminima}
};

int tetris_theme_length = 11;
volatile int current_note = 0;
volatile BOOL music_playing = FALSE;

void start_note(void) {
	if (current_note >= tetris_theme_length) {
		current_note = 0;
	}
	NOTE note = tetris_theme[current_note];
	if (note.freq != pause) {
		init_timer(2, note.freq);
		enable_timer(2);
	}
	else {
		disable_timer(2);
	}
	init_timer(3, note.duration);
	enable_timer(3);
}

void play_background_music(void) {
	music_playing = TRUE;
	current_note = 0;
	start_note();
}