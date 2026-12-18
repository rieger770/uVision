// State Calibration
//
// 1. Touch screen calibration: a target is shown in each corner of the display,
// one after the other. The raw TSC position of each touch is stored.
// 2. ADC calibration (Adc_Calibrate).
// When both calibrations are done, the state machine enters State_Oscilloscope.
#include "StateMachine.h"
#include "Adc.h"
#include "Lcd.h"
#include "Tsc.h"

#include <stdbool.h>
#include <stdint.h>


// Configuration

#define TARGET_SIZE     24      // edge length of a calibration target in px
#define TARGET_CENTER   (TARGET_SIZE / 2)
#define TOUCH_SAMPLES   32      // averaged TSC samples per touch

typedef enum {
  CORNER_TOP_LEFT,
  CORNER_TOP_RIGHT,
  CORNER_BOTTOM_LEFT,
  CORNER_BOTTOM_RIGHT,
  CORNER_COUNT
} Corner_t;

typedef enum {
  STEP_WAIT_FOR_TOUCH,     // target is shown, waiting for a touch
  STEP_WAIT_FOR_RELEASE,   // touch stored, waiting until the finger is lifted
  STEP_FINISH              // all corners done: calculate + calibrate ADC
} CalibrationStep_t;

typedef struct {
  uint16_t Left;   // upper left corner of the target on the display
  uint16_t Top;
} Target_t;

// Position of the target for each corner.
static Target_t const targets[CORNER_COUNT] = {
  [CORNER_TOP_LEFT]     = { 0,                        0                         },
  [CORNER_TOP_RIGHT]    = { LCD_WIDTH  - TARGET_SIZE, 0                         },
  [CORNER_BOTTOM_LEFT]  = { 0,                        LCD_HEIGHT - TARGET_SIZE  },
  [CORNER_BOTTOM_RIGHT] = { LCD_WIDTH  - TARGET_SIZE, LCD_HEIGHT - TARGET_SIZE  },
};

static RGB565_t const TARGET_ACTIVE = { .R = 31, .G = 32, .B = 0  };   // orange
static RGB565_t const TARGET_DONE   = { .R = 0,  .G = 50, .B = 10 };   // green


// Data

static uint16_t          rawX[CORNER_COUNT];
static uint16_t          rawY[CORNER_COUNT];
static Corner_t          corner;
static CalibrationStep_t step;
static bool              touchDone;


// Helpers

static void Target_Draw(Corner_t c, RGB565_t color)
{
  Lcd_FillRectangle(targets[c].Left, targets[c].Top, TARGET_SIZE, TARGET_SIZE, color);
}

// Calculates scale and offset for one axis:  lcd = scale * (tsc - offset)
// lowTsc / highTsc: averaged raw values at the two target centers lowLcd / highLcd.
static void Axis_Calculate(float lowTsc, float highTsc, float lowLcd, float highLcd,
                           float * scale, float * offset)
{
  float tscDistance = highTsc - lowTsc;

  *scale  = (tscDistance != 0.0f) ? (highLcd - lowLcd) / tscDistance : 1.0f;
  *offset = lowTsc - lowLcd / *scale;
}

// Uses the four stored corners to calibrate the touch screen.
static void Touch_ApplyCalibration(void)
{
  Tsc_Calibration_t calibration;

  // Left / right: average of the two corners on that side (same for top / bottom).
  float left   = ((float)rawX[CORNER_TOP_LEFT]    + (float)rawX[CORNER_BOTTOM_LEFT])  / 2.0f;
  float right  = ((float)rawX[CORNER_TOP_RIGHT]   + (float)rawX[CORNER_BOTTOM_RIGHT]) / 2.0f;
  float top    = ((float)rawY[CORNER_TOP_LEFT]    + (float)rawY[CORNER_TOP_RIGHT])    / 2.0f;
  float bottom = ((float)rawY[CORNER_BOTTOM_LEFT] + (float)rawY[CORNER_BOTTOM_RIGHT]) / 2.0f;

  // The user touches the center of each target.
  Axis_Calculate(left, right,
                 (float)TARGET_CENTER, (float)(LCD_WIDTH - TARGET_CENTER),
                 &calibration.x_scale, &calibration.x_offset);
  Axis_Calculate(top, bottom,
                 (float)TARGET_CENTER, (float)(LCD_HEIGHT - TARGET_CENTER),
                 &calibration.y_scale, &calibration.y_offset);

  Tsc_SetCalibration(&calibration);
}


// State functions

static void Enter(void)
{
  corner    = CORNER_TOP_LEFT;
  step      = STEP_WAIT_FOR_TOUCH;
  touchDone = false;

  Lcd_FillRectangle(0, 0, LCD_WIDTH, LCD_HEIGHT, RGB565_BLACK);
  Target_Draw(corner, TARGET_ACTIVE);
}

static State_t const * Process(void)
{
  bool     touched = false;
  uint16_t x = 0;
  uint16_t y = 0;

  switch(step)
  {
    case STEP_WAIT_FOR_TOUCH:
      Tsc_Read(&touched, &x, &y, TOUCH_SAMPLES);
      if(touched)
      {
        rawX[corner] = x;
        rawY[corner] = y;
        Target_Draw(corner, TARGET_DONE);
        step = STEP_WAIT_FOR_RELEASE;
      }
      break;

    case STEP_WAIT_FOR_RELEASE:
      Tsc_Read(&touched, &x, &y, 1);
      if(!touched)
      {
        corner++;
        if(corner < CORNER_COUNT)
        {
          Target_Draw(corner, TARGET_ACTIVE);
          step = STEP_WAIT_FOR_TOUCH;
        }
        else
        {
          step = STEP_FINISH;
        }
      }
      break;

    case STEP_FINISH:
      if(!touchDone)
      {
        Touch_ApplyCalibration();
        touchDone = true;
      }
      // Calibrate and enable the ADC; repeated in the next call on error.
      if(Adc_Calibrate() == ADC_ERROR_NONE)
      {
        return &State_Oscilloscope;
      }
      break;
  }

  return &State_Calibration;
}

static void Exit(void)
{
  Lcd_FillRectangle(0, 0, LCD_WIDTH, LCD_HEIGHT, RGB565_BLACK);
}

State_t const State_Calibration = { Enter, Process, Exit };
