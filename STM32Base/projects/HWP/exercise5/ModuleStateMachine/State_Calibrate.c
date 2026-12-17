#include "StateMachine.h"
#include "Adc.h"
#include "Lcd.h"
#include "Tsc.h"
#include <stdbool.h>
#include <stdint.h>

#define CAL_OBJ_SIZE    20U
#define CAL_SAMPLES     16U

typedef struct {
    uint16_t x;
    uint16_t y;
} CalPoint_t;

static const RGB565_t COLOR_BLACK = { .R = 0,  .G = 0,  .B = 0  };
static const RGB565_t COLOR_BLUE  = { .R = 0,  .G = 0,  .B = 31 };
static const RGB565_t COLOR_WHITE = { .R = 31, .G = 63, .B = 31 };

static const uint16_t cornerPos[4][2] = {
    { 0,                          0                           },
    { LCD_WIDTH - CAL_OBJ_SIZE,   0                           },
    { 0,                          LCD_HEIGHT - CAL_OBJ_SIZE   },
    { LCD_WIDTH - CAL_OBJ_SIZE,   LCD_HEIGHT - CAL_OBJ_SIZE   }
};

static CalPoint_t rawCorners[4];
static Tsc_Calibration_t calData;
static uint8_t currentCorner = 0;
static bool waitForRelease = false;
static bool touchCalibrated = false;
static bool adcCalibrated = false;

static void DrawCorner(uint8_t index, RGB565_t color) {
    Lcd_FillRectangle(cornerPos[index][0], cornerPos[index][1],
                      CAL_OBJ_SIZE, CAL_OBJ_SIZE, color);
}

// Calculates scale and offset so that Tsc_ToLcd returns display coordinates:
//   lcd = scale * (tsc - offset)
// The user touches the center of each square, which is CAL_OBJ_SIZE / 2
// pixels away from the display edge.
static void CalculateCalibration(void) {
    float left   = ((float)rawCorners[0].x + (float)rawCorners[2].x) / 2.0f;
    float right  = ((float)rawCorners[1].x + (float)rawCorners[3].x) / 2.0f;
    float top    = ((float)rawCorners[0].y + (float)rawCorners[1].y) / 2.0f;
    float bottom = ((float)rawCorners[2].y + (float)rawCorners[3].y) / 2.0f;

    // Distance between the square centers: in pixels / in raw TSC units.
    calData.x_scale = 1.0f;
    calData.y_scale = 1.0f;
    if (right != left) {
        calData.x_scale = (float)(LCD_WIDTH - CAL_OBJ_SIZE) / (right - left);
    }
    if (bottom != top) {
        calData.y_scale = (float)(LCD_HEIGHT - CAL_OBJ_SIZE) / (bottom - top);
    }

    // Raw TSC value which corresponds to pixel 0.
    calData.x_offset = left - ((float)CAL_OBJ_SIZE / 2.0f) / calData.x_scale;
    calData.y_offset = top  - ((float)CAL_OBJ_SIZE / 2.0f) / calData.y_scale;

    Tsc_SetCalibration(&calData);
}

static void Enter(void) {
    currentCorner = 0;
    waitForRelease = false;
    touchCalibrated = false;

    // Calibrate and enable the ADC. If this fails, it is repeated in Process.
    adcCalibrated = (Adc_Calibrate() == 0);

    Lcd_FillRectangle(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BLACK);
    DrawCorner(currentCorner, COLOR_BLUE);
}

static State_t const * Process(void) {
    bool touched = false;
    uint16_t x = 0;
    uint16_t y = 0;

    Tsc_Read(&touched, &x, &y, CAL_SAMPLES);

    // Wait for release
    if (waitForRelease) {
        if (!touched) {
            waitForRelease = false;

            if (currentCorner < 4) {
                // Mark next corner
                DrawCorner(currentCorner, COLOR_BLUE);
            }
        }
        return &State_Calibration;
    }

    // All four corners are done: finish touch and ADC calibration.
    if (currentCorner >= 4) {
        if (!touchCalibrated) {
            CalculateCalibration();
            touchCalibrated = true;
        }
        if (!adcCalibrated) {
            adcCalibrated = (Adc_Calibrate() == 0);
        }
        if (adcCalibrated) {
            return &State_Oscilloscope;  // Both calibrations done
        }
        return &State_Calibration;
    }

    // Store touch and mark corner
    if (touched) {
        rawCorners[currentCorner].x = x;
        rawCorners[currentCorner].y = y;

        DrawCorner(currentCorner, COLOR_WHITE);
        currentCorner++;
        waitForRelease = true;
    }

    return &State_Calibration;
}

static void Exit(void) {
    Lcd_FillRectangle(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BLACK);
}

State_t const State_Calibration = { Enter, Process, Exit };