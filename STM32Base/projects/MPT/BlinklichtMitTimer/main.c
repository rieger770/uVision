// main.c - Exercise 4: Blinking light with timer
// Author: Julian Rieger
//

#include "stm32f0xx_conf.h"
#include "board_button.h"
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

// SysTick interrupt: 1 ms tick for SysDelay_Delay()
void SysTick_Handler(void)
{
    SysDelay_IncTicks();
}

// Configures TIM3 channel 3 as PWM output on PC8.
// The timer stays stopped until a mode is selected via Blink_SetMode().
void TIM3_InitForCompareOutput(void)
{
    GPIO_InitTypeDef initStruct;

    // PC8 as alternate function (AF0 = TIM3_CH3)
    RCC->AHBENR |= RCC_AHBENR_GPIOCEN;
    GPIO_StructInit(&initStruct);
    initStruct.GPIO_Pin  = GPIO_Pin_8;
    initStruct.GPIO_Mode = GPIO_Mode_AF;
    GPIO_Init(GPIOC, &initStruct);
    GPIO_PinAFConfig(GPIOC, GPIO_PinSource8, GPIO_AF_0);

    // Enable clock for TIM3 (connected to APB1)
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    TIM3->CR1 = 0;                          // timer off, upcounter, edge-aligned
    TIM3->CR1 |= TIM_CR1_ARPE;              // ARR buffered (preload)

    // Channel 3: PWM mode 1 (OC3M = 110) -> output active while CNT < CCR3
    TIM3->CCMR2 &= ~(TIM_CCMR2_OC3M | TIM_CCMR2_CC3S);
    TIM3->CCMR2 |= TIM_CCMR2_OC3M_2 | TIM_CCMR2_OC3M_1;
    TIM3->CCMR2 |= TIM_CCMR2_OC3PE;         // CCR3 buffered (preload)

    TIM3->CCER |= TIM_CCER_CC3E;            // connect channel 3 output to the pin
}

// Sets a new blink mode and (re)starts the timer.
// mode: pointer to the PSC/ARR/CCR values
void Blink_SetMode(const BlinkMode *mode)
{
    TIM3->PSC  = mode->psc;
    TIM3->ARR  = mode->arr;
    TIM3->CCR3 = mode->ccr;

    // update event: load preload registers now, reset CNT -> new period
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
