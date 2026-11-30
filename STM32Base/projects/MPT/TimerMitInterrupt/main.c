#include "stm32f0xx_conf.h"
#include "board_button.h"
#include "board_led.h"
#include "sysdelay.h"

// macros
#define PSC_CYCLES ((48000000 / 1000) - 1) // 1ms
#define ARR_COUNT (100 - 1) // trigger every 100ms


void SysTick_Handler(void)
{
    SysDelay_IncTicks();
}

void EXTI0_1_IRQHandler(void)
{
	if(EXTI->PR & GPIO_Pin_0)
	{
		// we got an interrupt on USER0 pin (PD0)
		// clear the pending flag by writing 0x0001 to the register
		EXTI->PR = GPIO_Pin_0;
		
		//   toggle LED
		LED_Toggle(LED4);
		TIM3->CR1 |= TIM_CR1_CEN;
	}
	else if(EXTI->PR & GPIO_Pin_1)
	{
		// we got an interrupt on USER1 pin (PD1)
		EXTI->PR = GPIO_Pin_1;
		
		//   toggle LED
		LED_Toggle(LED5);
		TIM3->CR1 &= ~TIM_CR1_CEN; // stop timer
		LED_Off(LED3); // turn flashing led off
	}
}

void EXTI_Initialize(void)
{
	// activate clock for syscfg register to configure external interrupt
	RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
	
	// configure EXTI register in SYSCFG to enable PD0 and PD1 as source for interrupt
	SYSCFG->EXTICR[0] &= ~(SYSCFG_EXTICR1_EXTI0 | SYSCFG_EXTICR1_EXTI1);
	SYSCFG->EXTICR[0] |= (SYSCFG_EXTICR1_EXTI0_PD | SYSCFG_EXTICR1_EXTI1_PD);
	
	// configure mask bit to enable IRQ from line 0 and 1
	EXTI->IMR = GPIO_Pin_0 | GPIO_Pin_1;
	
	// configure trigger (Rising edge)
	EXTI->RTSR |= GPIO_Pin_0 | GPIO_Pin_1;
	
	//   clear pending register
	EXTI->PR = GPIO_Pin_0 | GPIO_Pin_1;
	
	// configure NVIC and enable the EXTI0_1 IRQ
	NVIC_EnableIRQ(EXTI0_1_IRQn);
	
}

void TIM3_Initialize(void)
{
	RCC->APB1ENR |= RCC_APB1ENR_TIM3EN; // clock for tim3

	TIM3->PSC = PSC_CYCLES; // set prescaler to 1ms
	TIM3->ARR = ARR_COUNT; // set ARR to 100 (99+1)
	TIM3->EGR = TIM_EGR_UG; // force update to set arr and psc
	TIM3->SR &= ~TIM_SR_UIF; // reset update flag
	TIM3->DIER |= TIM_DIER_UIE; // allow interrupt for NVIC

	NVIC_EnableIRQ(TIM3_IRQn);

}

void TIM3_IRQHandler(void)
{
	if (TIM3->SR & TIM_SR_UIF)      // check for update flage
	{
		TIM3->SR &= ~TIM_SR_UIF;    // delete flag
		LED_Toggle(LED3);
	}
}

int main(void)	
{
	SysTick_Config(SystemCoreClock / 1000);   // 1 ms pro Tick
	Button_Initialize();
	LED_Initialize();
	TIM3_Initialize();
	EXTI_Initialize();

	while(1)
	{
		
	}
}





