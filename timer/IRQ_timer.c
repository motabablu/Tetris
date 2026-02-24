/*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           IRQ_timer.c
** Last modified Date:  2014-09-25
** Last Version:        V1.00
** Descriptions:        functions to manage T0 and T1 interrupts
** Correlated files:    timer.h
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
#include <string.h>
#include "LPC17xx.h"
#include "timer.h"
#include "GLCD.h" 
#include <stdio.h>
#include "../music/music.h"

extern void game_tick(void);
extern void music_tick(void);

extern volatile int current_note;

uint16_t SinTable[45] =                                       
{
    410, 467, 523, 576, 627, 673, 714, 749, 778,
    799, 813, 819, 817, 807, 789, 764, 732, 694, 
    650, 602, 550, 495, 438, 381, 324, 270, 217,
    169, 125, 87 , 55 , 30 , 12 , 2  , 0  , 6  ,   
    20 , 41 , 70 , 105, 146, 193, 243, 297, 353
};

/******************************************************************************
** Function name:		Timer0_IRQHandler
**
** Descriptions:		Timer/Counter 0 interrupt handler
**
** parameters:			None
** Returned value:		None
**
******************************************************************************/

void TIMER0_IRQHandler (void)
{
	game_tick();
  LPC_TIM0->IR = 1;			/* clear interrupt flag */
  return;
}


/******************************************************************************
** Function name:		Timer1_IRQHandler
**
** Descriptions:		Timer/Counter 1 interrupt handler
**
** parameters:			None
** Returned value:		None
**
******************************************************************************/
void TIMER1_IRQHandler (void)
{
	game_tick();
  LPC_TIM1->IR = 1;			/* clear interrupt flag */
  return;
}

void TIMER2_IRQHandler(void) {
	static int toggle = 0;
	static int sine_ticks;
	static int current_value;
	current_value = SinTable[sine_ticks];
	toggle = !toggle;
	if (toggle) {
		LPC_DAC->DACR = current_value << 6;
		sine_ticks++;
		if (sine_ticks >= 44) sine_ticks = 0;
	}
	else {
	}
	LPC_TIM2->IR = 1;
}

void TIMER3_IRQHandler(void) {
  current_note++;
  start_note();
  LPC_TIM3->IR = 1;
}

/******************************************************************************
**                            End Of File
******************************************************************************/
