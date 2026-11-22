// main.c - Exercise 4: Blinking light with timer
// Author: Julian Rieger
//
// Depending on the pressed button, the LED on PC8 blinks with a different
// frequency and duty cycle:
//   USER0  : 2 Hz, 1:5  (1 part on, 5 parts off)
//   USER1  : 4 Hz, 1:3  (frequency freely chosen)
//   WAKEUP : 9 Hz, 3:2  (3 parts on, 2 parts off)
//
// TIM3 is used in PWM mode 1 on channel 3. TIM3_CH3 is connected to PC8 as
// alternate function (AF0), so the pin is switched entirely by the timer
// hardware - the CPU does nothing (no interrupt needed):
//   CNT <  CCR3 -> output active
//   CNT >= CCR3 -> output inactive
//   CNT == ARR  -> CNT = 0, new period starts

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

// Calculation (timer clock = PCLK = HCLK = 48 MHz, APB prescaler = 1):
//
// USER0: 2 Hz, 1:5 -> on-share 1/6
//   PSC = 3999  -> f_cnt = 48 MHz / 4000 = 12 kHz
//   ARR = 5999  -> 12 kHz / 6000 = 2 Hz          (period 500 ms)
//   CCR = 1000  -> 1000 / 6000 = 1/6             (83.3 ms on / 416.7 ms off)
//
// USER1: 4 Hz, 1:3 -> on-share 1/4
//   PSC = 3999  -> f_cnt = 12 kHz
//   ARR = 2999  -> 12 kHz / 3000 = 4 Hz          (period 250 ms)
//   CCR = 750   -> 750 / 3000 = 1/4              (62.5 ms on / 187.5 ms off)
//
// WAKEUP: 9 Hz, 3:2 -> on-share 3/5
//   PSC = 999   -> f_cnt = 48 MHz / 1000 = 48 kHz
//   ARR = 5332  -> 48 kHz / 5333 = 9.0002 Hz     (period 111.1 ms)
//   CCR = 3200  -> 3200 / 5333 = 0.6000          (66.7 ms on / 44.4 ms off)
//   (48 MHz contains the factor 3 only once, so 9 Hz cannot be reached
//    exactly - deviation < 0.01 %)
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

    // Force an update event: loads PSC/ARR/CCR3 from the preload registers
    // immediately and resets CNT to 0 -> new period starts right away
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

        // Edge detection: only buttons that were just pressed.
        // Otherwise a held button would trigger UG constantly, resetting
        // the timer to 0 all the time -> the LED would not blink.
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
