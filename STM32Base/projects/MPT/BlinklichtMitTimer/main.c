// main.c - Exercise 4: Blinking light with timer
// Author: Julian Rieger
//

#include "stm32f0xx_conf.h"
#include "board_button.h"
#include "board_led.h"
#include "sysdelay.h"

// One blink mode: timer values for frequency and duty cycle
typedef struct
{
    uint16_t psc;   // prescaler:   f_cnt   = 48 MHz / (PSC + 1)
    uint16_t arr;   // auto-reload: f_blink = f_cnt / (ARR + 1)
    uint16_t ccr;   // compare:     on-time = CCR / f_cnt
} BlinkMode;

// Timer values (timer clock 48 MHz) - calculation see doku.md
static const BlinkMode MODE_USER0  = { 3999, 5999, 1000 };
static const BlinkMode MODE_USER1  = { 3999, 2999,  750 };
static const BlinkMode MODE_WAKEUP = {  999, 5332, 3200 };

// TEST: 10 -> timer 10x slower (effective 4.8 MHz), 1 -> normal (submission)
#define PSC_SCALE 10

// SysTick interrupt: 1 ms tick for SysDelay_Delay()
void SysTick_Handler(void)
{
    SysDelay_IncTicks();
}

// TIM3 interrupt: switches LED4 (low active, handled by LED_On/LED_Off)
//   update (CNT == ARR -> 0) -> new period, LED on
//   compare (CNT == CCR1)    -> LED off
void TIM3_IRQHandler(void)
{
    if (TIM3->SR & TIM_SR_UIF)
    {
        TIM3->SR = ~TIM_SR_UIF;             // clear update flag
        LED_On(LED4);
    }
    if (TIM3->SR & TIM_SR_CC1IF)
    {
        TIM3->SR = ~TIM_SR_CC1IF;           // clear compare flag
        LED_Off(LED4);
    }
}

// Configures TIM3 with update and compare interrupt for LED4.
// The timer stays stopped until a mode is selected via Blink_SetMode().
void TIM3_InitForCompareOutput(void)
{
    LED_Initialize();                       // LEDs as GPIO outputs, all off

    // Enable clock for TIM3 (connected to APB1)
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    TIM3->CR1 = 0;                          // timer off, upcounter, edge-aligned
    TIM3->CR1 |= TIM_CR1_ARPE;              // ARR buffered (preload)

    // Channel 1: output compare, frozen (no pin, only sets CC1IF)
    TIM3->CCMR1 &= ~(TIM_CCMR1_OC1M | TIM_CCMR1_CC1S);
    TIM3->CCMR1 |= TIM_CCMR1_OC1PE;         // CCR1 buffered (preload)

    TIM3->DIER |= TIM_DIER_UIE | TIM_DIER_CC1IE;    // update + compare interrupt
    NVIC_EnableIRQ(TIM3_IRQn);
}

// Sets a new blink mode and (re)starts the timer.
// mode: pointer to the PSC/ARR/CCR values
void Blink_SetMode(const BlinkMode *mode)
{
    TIM3->PSC  = (mode->psc + 1) * PSC_SCALE - 1;
    TIM3->ARR  = mode->arr;
    TIM3->CCR1 = mode->ccr;

    // update event: load preload registers now, reset CNT -> new period
    TIM3->SR  = 0;                          // discard old pending flags
    TIM3->EGR = TIM_EGR_UG;

    TIM3->CR1 |= TIM_CR1_CEN;               // start timer
}

int main(void)
{
    uint32_t button;
    uint32_t lastButton = 0;
    uint32_t pressed;

    Button_Initialize();
    SysTick_Config(SystemCoreClock / 1000);     // 1 ms per tick

    TIM3_InitForCompareOutput();

    while (1)
    {
        button = Button_GetState();

        // edge detection: react only to newly pressed buttons
        pressed    = button & ~lastButton;
        lastButton = button;

        if (pressed & BUTTON_USER0_MASK)
        {
            Blink_SetMode(&MODE_USER0);
        }
        else if (pressed & BUTTON_USER1_MASK)
        {
            Blink_SetMode(&MODE_USER1);
        }
        else if (pressed & BUTTON_WAKEUP_MASK)
        {
            Blink_SetMode(&MODE_WAKEUP);
        }

        SysDelay_Delay(10);     // simple debouncing (10 ms)
    }
}
