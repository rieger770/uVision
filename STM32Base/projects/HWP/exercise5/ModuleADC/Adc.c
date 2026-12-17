// Include module header files.
#include "Adc.h"
#include "Gpio.h"

// Include toolchain header files.
#include <stm32f072xb.h>

// Include C standard library header files.
#include <stdbool.h>
#include <stddef.h>

// timeout limit set to 100.000 cycles, in case of error: finite loop
#define ADC_TIMEOUT_LIMIT 100000

// ADC input channel (= CHSELR bit) for each Adc_Channel_t.
static uint8_t const Adc_ChannelNumbers[ADC_CHANNEL_COUNT] = {
  [ADC_CHANNEL_POTENTIOMETER] = 14, // PC4, ADC_IN14
  [ADC_CHANNEL_TEMPERATURE]   = 16, // temperature sensor, ADC_IN16
  [ADC_CHANNEL_VREFINT]       = 17, // internal reference, ADC_IN17
};


/*******************************************************************************
  Private functions
*******************************************************************************/

// Stops an ongoing conversion and disables the ADC.
// [RM] 13.4.3 ADC on-off control
static int Adc_Disable(void)
{
  // Nothing to do if the ADC is not enabled.
  if(!(ADC1->CR & ADC_CR_ADEN))
  {
    return ADC_ERROR_NONE;
  }

  uint32_t timeout = ADC_TIMEOUT_LIMIT;

  // Stop an ongoing conversion first.
  if(ADC1->CR & ADC_CR_ADSTART)
  {
    ADC1->CR |= ADC_CR_ADSTP;
    while(ADC1->CR & ADC_CR_ADSTP)
    {
      if(--timeout == 0)
      {
        return ADC_ERROR_STOP_TIMEOUT;
      }
    }
  }

  // Disable the ADC and wait until the hardware has cleared ADEN.
  ADC1->CR |= ADC_CR_ADDIS;
  timeout = ADC_TIMEOUT_LIMIT;
  while(ADC1->CR & ADC_CR_ADEN)
  {
    if(--timeout == 0)
    {
      return ADC_ERROR_DISABLE_TIMEOUT;
    }
  }

  return ADC_ERROR_NONE;
}

// Enables the ADC and waits until it is ready (ADRDY).
// [RM] 13.4.3 ADC on-off control
static int Adc_Enable(void)
{
  // Clear ADRDY by writing 1 to it.
  ADC1->ISR = ADC_ISR_ADRDY;

  // Directly after the calibration ADEN may be ignored for a few ADC clock
  // cycles, so ADEN is written again until ADRDY is set.
  uint32_t timeout = ADC_TIMEOUT_LIMIT;
  while(!(ADC1->ISR & ADC_ISR_ADRDY))
  {
    if(!(ADC1->CR & ADC_CR_ADEN))
    {
      ADC1->CR |= ADC_CR_ADEN;
    }
    if(--timeout == 0)
    {
      return ADC_ERROR_ENABLE_TIMEOUT;
    }
  }

  return ADC_ERROR_NONE;
}


/*******************************************************************************
  Public functions
*******************************************************************************/

int Adc_Initialize(void)
{
  // PC4 (potentiometer RV1) as analog input.
  if(Gpio_Initialize(GPIO_ID_POTENTIOMETER, GPIO_MODE_INPUT_ANALOG, false))
  {
    return ADC_ERROR_GPIO;
  }

  // Enable the peripheral clock and reset the ADC registers.
  RCC->APB2ENR  |=  RCC_APB2ENR_ADCEN;
  RCC->APB2RSTR |=  RCC_APB2RSTR_ADCRST;
  RCC->APB2RSTR &= ~RCC_APB2RSTR_ADCRST;

  // No interrupts, the module uses polling.
  ADC1->IER = 0;

  // Clear all flags by writing 1 to them.
  ADC1->ISR = ADC_ISR_AWD
            | ADC_ISR_OVR
            | ADC_ISR_EOSEQ
            | ADC_ISR_EOC
            | ADC_ISR_EOSMP
            | ADC_ISR_ADRDY;

  // ADC_CFGR1 = 0:
  //   RES   = 00: 12-bit resolution
  //   ALIGN = 0:  right alignment
  //   EXTEN = 00: software trigger
  //   CONT  = 0:  single conversion mode
  //   DMA, wait, auto-off, discontinuous mode, watchdog: off
  ADC1->CFGR1 = 0;

  // ADC_CFGR2: CKMODE = 10 -> ADC clock = PCLK / 4 = 48 MHz / 4 = 12 MHz
  // (maximum ADC clock is 14 MHz).
  ADC1->CFGR2 = ADC_CFGR2_CKMODE_1;

  // ADC_SMPR: SMP = 111 -> sampling time 239.5 ADC clock cycles. This is long
  // enough for the temperature sensor and VREFINT as well.
  ADC1->SMPR = ADC_SMPR_SMP_2 | ADC_SMPR_SMP_1 | ADC_SMPR_SMP_0;

  // No channel selected yet.
  ADC1->CHSELR = 0;

  // ADC_CCR: enable temperature sensor and internal reference voltage.
  ADC->CCR = ADC_CCR_TSEN | ADC_CCR_VREFEN;

  // The ADC is not enabled here, this is done by Adc_Calibrate.
  return ADC_ERROR_NONE;
}

int Adc_Calibrate(void)
{
  // The calibration may only be started while ADEN = 0 and DMAEN = 0.
  // [RM] 13.4.1 Calibration (ADCAL), page 230
  int error = Adc_Disable();
  if(error)
  {
    return error;
  }

  ADC1->CFGR1 &= ~ADC_CFGR1_DMAEN;

  // Start the calibration and wait until the hardware clears ADCAL.
  ADC1->CR |= ADC_CR_ADCAL;
  uint32_t timeout = ADC_TIMEOUT_LIMIT;
  while(ADC1->CR & ADC_CR_ADCAL)
  {
    if(--timeout == 0)
    {
      return ADC_ERROR_CALIBRATION_TIMEOUT;
    }
  }

  // Enable the ADC so Adc_Read can be used.
  return Adc_Enable();
}

int Adc_Read(Adc_Channel_t channel, uint16_t * value)
{
  if((unsigned)channel >= ADC_CHANNEL_COUNT)
  {
    return ADC_ERROR_INVALID_CHANNEL;
  }

  if(value == NULL)
  {
    return ADC_ERROR_NULL_POINTER;
  }

  if(!(ADC1->CR & ADC_CR_ADEN) || !(ADC1->ISR & ADC_ISR_ADRDY))
  {
    return ADC_ERROR_NOT_ENABLED;
  }

  // Select exactly one channel. CHSELR may only be written while ADSTART = 0,
  // which is always the case here (single conversion mode).
  ADC1->CHSELR = 1UL << Adc_ChannelNumbers[channel];

  // Clear old flags, start the conversion and wait for end of conversion.
  ADC1->ISR = ADC_ISR_EOC | ADC_ISR_EOSEQ | ADC_ISR_OVR;
  ADC1->CR |= ADC_CR_ADSTART;

  uint32_t timeout = ADC_TIMEOUT_LIMIT;
  while(!(ADC1->ISR & ADC_ISR_EOC))
  {
    if(--timeout == 0)
    {
      // Stop the conversion so the next call can start a new one.
      ADC1->CR |= ADC_CR_ADSTP;
      return ADC_ERROR_CONVERSION_TIMEOUT;
    }
  }

  // Reading DR also clears EOC. 12-bit right aligned: 0 to 4095.
  *value = (uint16_t)(ADC1->DR & 0x0FFFU);
  return ADC_ERROR_NONE;
}
