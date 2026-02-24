#include "button.h"
#include "LPC17xx.h"
#include <stdint.h>
#include "../led/led.h"

#define MAX_VALUES 20

signed char ARRAY[MAX_VALUES];
	
extern void insertionSort(signed char *ARRAY, int SIZE);

volatile int count = 0;
	
void EINT0_IRQHandler (void) 
{
	LED_Off(0);
	
	if (count < MAX_VALUES) {
		int value = LPC_TIM1->TC;
		ARRAY[count] = value;
		count++;
		
		if (count % 2 == 0) {
			LED_On(5);
			LED_Off(4);
		}
		else {
			LED_Off(5);
			LED_On(4);
		}
	}
	
	LPC_SC->EXTINT = (1 << 0);
}

void EINT1_IRQHandler (void) 
{
	LED_Off(5);
	LED_Off(4);
	insertionSort(ARRAY, count);
	LED_On(0);
	
  LPC_SC->EXTINT = (1 << 1);  // Clear interrupt flag for EINT1
}

void EINT2_IRQHandler (void) 
{
  LPC_SC->EXTINT = (1 << 2);  // Clear interrupt flag for EINT2
}