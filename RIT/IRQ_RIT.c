/*********************************************************************************************************
**--------------File Info---------------------------------------------------------------------------------
** File name:           IRQ_RIT.c
** Last modified Date:  2014-09-25
** Last Version:        V1.00
** Descriptions:        functions to manage T0 and T1 interrupts
** Correlated files:    RIT.h
**--------------------------------------------------------------------------------------------------------
*********************************************************************************************************/
#include "LPC17xx.h"
#include "RIT.h"
#include <stdio.h>

extern volatile uint8_t joy_left_pressed;
extern volatile uint8_t joy_right_pressed;
extern volatile uint8_t joy_up_pressed;
extern volatile uint8_t joy_down_pressed;
extern volatile uint8_t joy_down_released;
extern void process_inputs(void);

void RIT_IRQHandler (void)
{					
	static uint8_t joy_down_prev = 1;
  static uint8_t joy_left_prev = 1;
  static uint8_t joy_right_prev = 1;
  static uint8_t joy_up_prev = 1;
    
  uint32_t joy_state = LPC_GPIO1->FIOPIN;
    
  uint8_t joy_down_curr = (joy_state >> 26) & 0x01;
  if(joy_down_prev == 1 && joy_down_curr == 0) {
    joy_down_pressed = 1;
  } else if(joy_down_prev == 0 && joy_down_curr == 1) {
    joy_down_released = 1;
  }
  joy_down_prev = joy_down_curr;
    
  uint8_t joy_left_curr = (joy_state >> 27) & 0x01;
  if(joy_left_prev == 1 && joy_left_curr == 0) {
		joy_left_pressed = 1;
  }
  joy_left_prev = joy_left_curr;
    
  uint8_t joy_right_curr = (joy_state >> 28) & 0x01;
  if(joy_right_prev == 1 && joy_right_curr == 0) {
    joy_right_pressed = 1;
  }
  joy_right_prev = joy_right_curr;
    
  uint8_t joy_up_curr = (joy_state >> 29) & 0x01;
  if(joy_up_prev == 1 && joy_up_curr == 0) {
		joy_up_pressed = 1;
  }
  joy_up_prev = joy_up_curr;
    
  process_inputs();
    
  LPC_RIT->RICTRL |= 0x1;
  return;
}
	
/******************************************************************************
**                            End Of File
******************************************************************************/
