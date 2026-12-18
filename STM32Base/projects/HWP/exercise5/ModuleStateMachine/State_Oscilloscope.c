// State Oscilloscope
//
// Upper area: 4 softkeys (Start, Clear, Minimum, Maximum).
// Lower area: chart with 240 x 240 pixels for 48 samples of the potentiometer.
// The timer callback only puts an event into the queue; the conversion and all
// display output are done in Process().
#include "StateMachine.h"
#include "Adc.h"
#include "Display.h"
#include "EventQueue.h"
#include "Lcd.h"
#include "Timer.h"

#include <stdbool.h>
#include <stdint.h>


// Configuration

// Measurement
#define MEASUREMENT_SAMPLES     48      // samples per measurement
#define MEASUREMENT_INTERVAL    100     // ms between two samples
#define MEASUREMENT_TIMER       TIMER_ID_TIM7
#define ADC_FULL_SCALE          4095U   // 12 bit -> VDDA

// Chart (lower 240 x 240 pixels of the display)
#define CHART_X                 0
#define CHART_WIDTH             LCD_WIDTH
#define CHART_HEIGHT            240
#define CHART_Y                 (LCD_HEIGHT - CHART_HEIGHT)
#define CHART_STEP              (CHART_WIDTH / MEASUREMENT_SAMPLES)   // 5 px
#define MARKER_HALF             3       // marker = 7 x 7 px

// Softkeys: 2 x 2 grid in the upper area
#define KEY_WIDTH               108
#define KEY_HEIGHT              30
#define KEY_COLUMN_1            8
#define KEY_COLUMN_2            124
#define KEY_ROW_1               6
#define KEY_ROW_2               44

// Event type used by the timer callback
#define EVENT_TYPE_SAMPLE_DUE   10

enum {
  KEY_START,
  KEY_CLEAR,
  KEY_MINIMUM,
  KEY_MAXIMUM,
  KEY_COUNT
};

typedef enum {
  SCOPE_IDLE,        // chart is empty
  SCOPE_MEASURING,   // samples are being collected
  SCOPE_DONE,        // all 48 samples have been collected
  SCOPE_MODE_COUNT
} ScopeMode_t;


// Data

typedef struct {
  uint16_t Value[MEASUREMENT_SAMPLES];
  uint8_t  Count;
} Measurement_t;

static Measurement_t measurement;
static ScopeMode_t   mode = SCOPE_IDLE;

// Enabled softkeys per mode (table from the exercise).
static bool const keyEnabled[SCOPE_MODE_COUNT][KEY_COUNT] = {
  //                 Start  Clear  Minimum Maximum
  [SCOPE_IDLE]      = { true,  false, false,  false },
  [SCOPE_MEASURING] = { false, false, false,  false },
  [SCOPE_DONE]      = { true,  true,  true,   true  },
};


// Chart

// Converts an ADC value to a display row: 0 -> bottom row, 4095 -> top row.
static int Chart_Row(uint16_t value)
{
  uint32_t height = (uint32_t)value * (CHART_HEIGHT - 1U) / ADC_FULL_SCALE;
  return (CHART_Y + CHART_HEIGHT - 1) - (int)height;
}

// Fills a rectangle, clipped to the chart area (never draws over the softkeys).
static void Chart_Fill(int left, int top, int right, int bottom, RGB565_t color)
{
  if(left   < CHART_X)                    { left   = CHART_X; }
  if(top    < CHART_Y)                    { top    = CHART_Y; }
  if(right  > CHART_X + CHART_WIDTH - 1)  { right  = CHART_X + CHART_WIDTH - 1; }
  if(bottom > CHART_Y + CHART_HEIGHT - 1) { bottom = CHART_Y + CHART_HEIGHT - 1; }

  if((right >= left) && (bottom >= top))
  {
    Lcd_FillRectangle((uint_fast16_t)left, (uint_fast16_t)top,
                      (uint_fast16_t)(right - left + 1),
                      (uint_fast16_t)(bottom - top + 1), color);
  }
}

static void Chart_Clear(void)
{
  Chart_Fill(CHART_X, CHART_Y, CHART_X + CHART_WIDTH - 1,
             CHART_Y + CHART_HEIGHT - 1, RGB565_BLACK);
}

// Adds the sample with the given index: a vertical segment from the previous
// sample and a horizontal segment of CHART_STEP pixels.
static void Chart_AddSample(uint8_t index)
{
  int column = CHART_X + index * CHART_STEP;
  int row    = Chart_Row(measurement.Value[index]);

  if(index > 0)
  {
    int previous = Chart_Row(measurement.Value[index - 1]);
    int upper    = (row < previous) ? row : previous;
    int lower    = (row < previous) ? previous : row;
    Chart_Fill(column, upper, column, lower, RGB565_GREEN);
  }
  Chart_Fill(column, row, column + CHART_STEP, row, RGB565_GREEN);
}

// Draws a 7 x 7 px frame around the sample with the given index.
static void Chart_Mark(uint8_t index, RGB565_t color)
{
  int cx = CHART_X + index * CHART_STEP;
  int cy = Chart_Row(measurement.Value[index]);
  int l = cx - MARKER_HALF, r = cx + MARKER_HALF;
  int t = cy - MARKER_HALF, b = cy + MARKER_HALF;

  Chart_Fill(l, t, r, t, color);   // top
  Chart_Fill(l, b, r, b, color);   // bottom
  Chart_Fill(l, t, l, b, color);   // left
  Chart_Fill(r, t, r, b, color);   // right
}


// Measurement

// Index of the smallest sample; the first one if several share the value.
static uint8_t Measurement_IndexOfMinimum(void)
{
  uint8_t result = 0;
  for(uint8_t i = 1; i < measurement.Count; i++)
  {
    if(measurement.Value[i] < measurement.Value[result]) { result = i; }
  }
  return result;
}

// Index of the largest sample; the first one if several share the value.
static uint8_t Measurement_IndexOfMaximum(void)
{
  uint8_t result = 0;
  for(uint8_t i = 1; i < measurement.Count; i++)
  {
    if(measurement.Value[i] > measurement.Value[result]) { result = i; }
  }
  return result;
}

// Timer callback (interrupt context): only signals that a sample is due.
static void Measurement_OnTimer(int id)
{
  (void)id;
  Event_t event = { .EventType = EVENT_TYPE_SAMPLE_DUE };
  EventQueue_Put(&event);
}


// Mode handling

static void Scope_SetMode(ScopeMode_t newMode)
{
  mode = newMode;

  for(int key = 0; key < KEY_COUNT; key++)
  {
    if(keyEnabled[mode][key]) { Display_EnableSoftkey(key); }
    else                      { Display_DisableSoftkey(key); }
  }
}

static void Scope_StopMeasurement(ScopeMode_t nextMode)
{
  Timer_Disable(MEASUREMENT_TIMER);
  Scope_SetMode(nextMode);
}

// Called from Process() for every EVENT_TYPE_SAMPLE_DUE.
static void Scope_TakeSample(void)
{
  uint16_t value;

  if(Adc_Read(ADC_CHANNEL_POTENTIOMETER, &value) != ADC_ERROR_NONE)
  {
    measurement.Count = 0;
    Chart_Clear();
    Scope_StopMeasurement(SCOPE_IDLE);   // measurement failed
    return;
  }

  uint8_t index = measurement.Count++;
  measurement.Value[index] = value;
  Chart_AddSample(index);

  if(measurement.Count == MEASUREMENT_SAMPLES)
  {
    Scope_StopMeasurement(SCOPE_DONE);
  }
}


// Softkey callbacks

static void Key_OnPressed(int id)
{
  switch(id)
  {
    case KEY_START:
      measurement.Count = 0;
      Chart_Clear();
      EventQueue_Clear();
      Scope_SetMode(SCOPE_MEASURING);
      Timer_Enable(MEASUREMENT_TIMER, Measurement_OnTimer,
                   MEASUREMENT_INTERVAL, TIME_UNIT_MS, true);
      break;

    case KEY_CLEAR:
      measurement.Count = 0;
      Chart_Clear();
      Scope_SetMode(SCOPE_IDLE);
      break;

    case KEY_MINIMUM:
      Chart_Mark(Measurement_IndexOfMinimum(), RGB565_BLUE);
      break;

    case KEY_MAXIMUM:
      Chart_Mark(Measurement_IndexOfMaximum(), RGB565_RED);
      break;

    default:
      break;
  }
}


// State functions

static void Enter(void)
{
  measurement.Count = 0;
  Timer_Initialize(MEASUREMENT_TIMER);
  Lcd_FillRectangle(0, 0, LCD_WIDTH, LCD_HEIGHT, RGB565_BLACK);

  Display_SetSoftkey(KEY_START,   KEY_COLUMN_1, KEY_ROW_1, KEY_WIDTH, KEY_HEIGHT, "Start",   Key_OnPressed);
  Display_SetSoftkey(KEY_CLEAR,   KEY_COLUMN_2, KEY_ROW_1, KEY_WIDTH, KEY_HEIGHT, "Clear",   Key_OnPressed);
  Display_SetSoftkey(KEY_MINIMUM, KEY_COLUMN_1, KEY_ROW_2, KEY_WIDTH, KEY_HEIGHT, "Minimum", Key_OnPressed);
  Display_SetSoftkey(KEY_MAXIMUM, KEY_COLUMN_2, KEY_ROW_2, KEY_WIDTH, KEY_HEIGHT, "Maximum", Key_OnPressed);

  Scope_SetMode(SCOPE_IDLE);
}

static State_t const * Process(void)
{
  Display_CheckSoftkeys();

  Event_t event;
  while(EventQueue_Get(&event) == 0)
  {
    switch(event.EventType)
    {
      case EVENT_TYPE_SAMPLE_DUE:
        if(mode == SCOPE_MEASURING)
        {
          Scope_TakeSample();
        }
        break;

      default:
        break;
    }
  }

  return &State_Oscilloscope;
}

static void Exit(void)
{
  Timer_Disable(MEASUREMENT_TIMER);
  Lcd_FillRectangle(0, 0, LCD_WIDTH, LCD_HEIGHT, RGB565_BLACK);
}

State_t const State_Oscilloscope = { Enter, Process, Exit };
