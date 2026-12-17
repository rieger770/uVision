#ifndef TSC_H
#define TSC_H

#include <stdint.h>
#include <stdbool.h>


void Tsc_Initialize(void);



/******************************************************************************
Retrieves the specified number of samples from the TSC and returns the average
value for each coordinate.
touched: A boolean value indicating whether a touch is currently detected or not.
x: The X coordinate.
y: The Y coordinate.
returns: Zero on success, an error code otherwise.
If no touch is detected, x and y are set to 0xFFFF.
If the touch is released while the samples are taken, touched is set to false
and the function returns immediately.
******************************************************************************/
int Tsc_Read(bool *touched, uint16_t * x, uint16_t * y, uint8_t samples);

void Tsc_Calibrate();

/******************************************************************************
Calibration data used by Tsc_ToLcd:
  lcd = scale * (tsc - offset)
******************************************************************************/
typedef struct Tsc_Calibration_s {
  float x_offset;
  float y_offset;
  float x_scale;
  float y_scale;
} Tsc_Calibration_t;

/******************************************************************************
Sets the calibration data used by Tsc_ToLcd (alternative to Tsc_Calibrate if
the calibration is performed by the application).
calibration: the calibration data. Ignored if it is a null pointer.
******************************************************************************/
void Tsc_SetCalibration(Tsc_Calibration_t const * calibration);

void Tsc_ToLcd(uint16_t tscX, uint16_t tscY, int16_t *lcdX, int16_t *lcdY);

#endif // TSC_H