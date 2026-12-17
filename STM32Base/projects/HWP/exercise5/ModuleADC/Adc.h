#ifndef ADC_H
#define ADC_H


#include <stdint.h>


#define ADC_ERROR_INVALID_ARGUMENT     1 // Invalid channel or null pointer.
#define ADC_ERROR_GPIO                 2 // The GPIO could not be configured.
#define ADC_ERROR_DISABLE_TIMEOUT      3 // The ADC could not be disabled in time.
#define ADC_ERROR_CALIBRATION_TIMEOUT  4 // The calibration did not complete in time.
#define ADC_ERROR_ENABLE_TIMEOUT       5 // The ADC did not become ready (ADRDY) in time.
#define ADC_ERROR_NOT_ENABLED          6 // Adc_Read was called before Adc_Calibrate.
#define ADC_ERROR_CONVERSION_TIMEOUT   7 // The conversion did not complete (EOC) in time.


/*******************************************************************************
  Defines the channels which can be converted.
*******************************************************************************/
typedef enum Adc_Channel_e {
  ADC_CHANNEL_POTENTIOMETER, // RV1 at PC4, ADC_IN14
  ADC_CHANNEL_TEMPERATURE,   // Internal temperature sensor, ADC_IN16
  ADC_CHANNEL_VREFINT,       // Internal voltage reference, ADC_IN17
  ADC_CHANNEL_COUNT          // Number of channels, not a valid channel.
} Adc_Channel_t;


/*******************************************************************************
  Initializes the ADC module and the required GPIO.
  Enables the required clocks and configures the ADC for single conversions
  with 12-bit resolution, right alignment and software trigger. The ADC is not
  enabled.
  returns: Zero on success, an error code otherwise.
*******************************************************************************/
int Adc_Initialize(void);

/*******************************************************************************
  Calibrates and enables the ADC.
  May be called again at any time to repeat the calibration.
  returns: Zero on success, an error code otherwise.
*******************************************************************************/
int Adc_Calibrate(void);

/*******************************************************************************
  Performs a single conversion of the specified channel.
  channel: the channel to convert.
  value: the conversion result (0 to 4095).
  returns: Zero on success, an error code otherwise.
  The value is not changed if an error code is returned.
*******************************************************************************/
int Adc_Read(Adc_Channel_t channel, uint16_t * value);


#endif // ADC_H
