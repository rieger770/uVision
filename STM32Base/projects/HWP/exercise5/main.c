#include "Adc.h"
#include "EventQueue.h"
#include "Lcd.h"
#include "Tsc.h"
#include <stm32f072xb.h>
#include <stdio.h>
#include "StateMachine.h"

void Systemconfig_Clock(void);

int main() {
    Systemconfig_Clock();

    Lcd_Initialize();
    Tsc_Initialize();
    Adc_Initialize();   // the ADC is calibrated and enabled in State_Calibration
    EventQueue_Initialize();

    StateMachine_Run(&State_Calibration);
}

void Systemconfig_Clock(void) {
    // Enable the internal 48 MHz Oscillator
    RCC->CR2 |= RCC_CR2_HSI48ON;
    while ((RCC->CR2 & RCC_CR2_HSI48RDY) == 0) {}

    // Configure flash before setting new clock frequency
    FLASH->ACR |= FLASH_ACR_LATENCY | FLASH_ACR_PRFTBE;

    RCC->CFGR = (RCC->CFGR &
                 ~(RCC_CFGR_SW | RCC_CFGR_HPRE | RCC_CFGR_PPRE))
                 | RCC_CFGR_SW_HSI48;

    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI48) {}

    SystemCoreClock = 48000000U;
}