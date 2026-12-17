#include "Tsc.h"
#include "Gpio.h"
#include "Lcd.h"

#define TSC_SAMPLES_NULL -1
#define TSC_TOUCH_STOPPED -2
#define TSC_READ_SAMPLES 64
#define CAL_SQUARE 30

static void Tsc_WriteByte(uint8_t data);
static uint8_t Tsc_ReadByte(void);
static inline void Tsc_Delay(void);

void Tsc_Initialize(void)
{
	// We get Busy, PenIRQ and DOUT
	Gpio_Initialize(GPIO_ID_TOUCH_BUSY, GPIO_MODE_INPUT, false);
	Gpio_Initialize(GPIO_ID_TOUCH_PENIRQ, GPIO_MODE_INPUT, false);
	Gpio_Initialize(GPIO_ID_TOUCH_DOUT, GPIO_MODE_INPUT, false);

	
	// We define DIN, nCS and CLK
	Gpio_Initialize(GPIO_ID_TOUCH_DIN, GPIO_MODE_OUTPUT, false);
	Gpio_Initialize(GPIO_ID_TOUCH_CS, GPIO_MODE_OUTPUT, true);
	Gpio_Initialize(GPIO_ID_TOUCH_DCLK, GPIO_MODE_OUTPUT, false);

}

static void Tsc_WriteByte(uint8_t data)
{
	// Durchlaufen aller Bits und setzen der Leitung
	for (int8_t bit = 7; bit >= 0; bit--)
	{
		// Setzen der DCLK-Line
		Gpio_Set(GPIO_ID_TOUCH_DCLK, false);
		
		if(data & (uint8_t)(0x1 << bit))
		{
			Gpio_Set(GPIO_ID_TOUCH_DIN, true);
		}
		else
		{
			Gpio_Set(GPIO_ID_TOUCH_DIN, false);
		}
		
		Tsc_Delay();
		
		// Setzen der DCLK-Line
		Gpio_Set(GPIO_ID_TOUCH_DCLK, true);
		Tsc_Delay();
	}
	
	Gpio_Set(GPIO_ID_TOUCH_DCLK, false);
	Gpio_Set(GPIO_ID_TOUCH_DIN, false);

}


static uint8_t Tsc_ReadByte(void)
{
	uint8_t data = 0x0;
	
	Gpio_Set(GPIO_ID_TOUCH_DCLK, false);
	
	for(uint8_t bit = 0; bit <= 7; bit++)
	{
		Gpio_Set(GPIO_ID_TOUCH_DCLK, true);
		Tsc_Delay();
		
		// Test for while busy
		bool bitValue = false;
		Gpio_Get(GPIO_ID_TOUCH_DOUT, &bitValue);
		
		data = ((data << 1) | (uint8_t) (bitValue));
		
		Gpio_Set(GPIO_ID_TOUCH_DCLK, false);
		Tsc_Delay();
	}
	return data;

}

static int Tsc_ReadRaw(bool *touched, uint16_t *x, uint16_t *y)
{
	bool penirqHigh = true;
	Gpio_Get(GPIO_ID_TOUCH_PENIRQ, &penirqHigh);
	
	*touched = !penirqHigh;
	
	if(!*touched)
	{
		*x = 0xFFFF;
		*y = 0xFFFF;
		
		return TSC_TOUCH_STOPPED;
	}
	
	// We set CS to low to enable writing and reading 
	Gpio_Set(GPIO_ID_TOUCH_CS, false);
	Tsc_Delay();
	
	// X-Pos as 12 Bit Value
	Tsc_WriteByte(0xD0);
	
	uint8_t highByte = Tsc_ReadByte();
	uint8_t lowByte = Tsc_ReadByte();
	
	// Todo x* = high | low correctly shifted and masked
	highByte = (0b01111111) & highByte;
	lowByte = lowByte >> 3;
	*x = (highByte << 5) | lowByte;
	
	
	// Y-Pos as 12 Bit Value
	Tsc_WriteByte(0x90);
	
	highByte = Tsc_ReadByte();
	lowByte = Tsc_ReadByte();
	
	// Todo y* = high | low correctly shifted and masked
	highByte = (0b01111111) & highByte; // set MSB to 0
	lowByte = lowByte >> 3;
	*y = (highByte << 5) | lowByte;
	
	
	Gpio_Set(GPIO_ID_TOUCH_CS, true);
	
	Tsc_Delay();
	
	Gpio_Get(GPIO_ID_TOUCH_PENIRQ, &penirqHigh);
	*touched = !penirqHigh;
	
	if(!*touched)
	{
		return TSC_TOUCH_STOPPED;
	}
	
	
	return 0;
}

int Tsc_Read(bool *touched, uint16_t * x, uint16_t * y, uint8_t samples)
{
	// Buffer f�r x und y
	uint32_t Buffer_X = 0;
	uint32_t Buffer_Y = 0;
	
	if(samples == 0) 
	{
		*touched = false;
		*x = 0xFFFF;
		*y = 0xFFFF;
		return TSC_SAMPLES_NULL;
	}
	
	// call Tsc_ReadRaw() samples times
	for(uint8_t sample = 0; sample < samples; sample++)
	{
		Tsc_ReadRaw(touched, x, y);
		
		// handle a interrupted touch
		if(!*touched)
		{
			*x = 0xFFFF;
			*y = 0xFFFF;
			return TSC_TOUCH_STOPPED;
		}
		Buffer_X += *x;
		Buffer_Y += *y;
		
	}
	
			
	// calculate statistic mean
	*x = Buffer_X / samples;
	*y = Buffer_Y / samples;

	return 0;
	
}

// helper func
static void WaitForRelease(void)
{
    bool touched = true;
    uint16_t dx, dy;
    do 
	{ 
		Tsc_Read(&touched, &dx, &dy, 1); 
	} while (touched);
}

static float Tsc_OffsetX, Tsc_OffsetY;
static float Tsc_ScaleX,  Tsc_ScaleY;

static void Tsc_CalibratePoint(uint16_t lcdX, uint16_t lcdY, uint16_t *tscX, uint16_t *tscY)
{
    RGB565_t blue565  = { .R = 0, .G = 0,  .B = 31 };
    RGB565_t green565 = { .R = 0, .G = 63, .B = 0  };
    bool touched = false;

    Lcd_FillRectangle(lcdX, lcdY, CAL_SQUARE, CAL_SQUARE, blue565);

    do
    {
        Tsc_Read(&touched, tscX, tscY, TSC_READ_SAMPLES);
    } while (!touched);

    Lcd_FillRectangle(lcdX, lcdY, CAL_SQUARE, CAL_SQUARE, green565);
    WaitForRelease();
}

void Tsc_Calibrate()
{
    uint16_t x[4], y[4];

    SetToBlack();

    Tsc_CalibratePoint(0,                      0,                       &x[0], &y[0]);
    Tsc_CalibratePoint(LCD_WIDTH - CAL_SQUARE, 0,                       &x[1], &y[1]);
    Tsc_CalibratePoint(0,                      LCD_HEIGHT - CAL_SQUARE, &x[2], &y[2]);
    Tsc_CalibratePoint(LCD_WIDTH - CAL_SQUARE, LCD_HEIGHT - CAL_SQUARE, &x[3], &y[3]);

	float left = (x[0] + x[2]) / 2.0f;
	float right = (x[1] + x[3]) / 2.0f;
	float top = (y[0] + y[1]) / 2.0f;
	float bottom = (y[3] + y[2]) / 2.0f;

	// pixel distance divided by tsc value for same distance = scale
	Tsc_ScaleX = (float)(LCD_WIDTH  - CAL_SQUARE) / (right  - left);
    Tsc_ScaleY = (float)(LCD_HEIGHT - CAL_SQUARE) / (bottom - top);

    Tsc_OffsetX = left - (CAL_SQUARE / 2.0f) / Tsc_ScaleX;
    Tsc_OffsetY = top  - (CAL_SQUARE / 2.0f) / Tsc_ScaleY;
}

void Tsc_SetCalibration(Tsc_Calibration_t const * calibration)
{
    if(calibration == 0)
    {
        return;
    }

    Tsc_OffsetX = calibration->x_offset;
    Tsc_OffsetY = calibration->y_offset;
    Tsc_ScaleX  = calibration->x_scale;
    Tsc_ScaleY  = calibration->y_scale;
}

void Tsc_ToLcd(uint16_t tscX, uint16_t tscY, int16_t *lcdX, int16_t *lcdY)
{
    *lcdX = (int16_t)(Tsc_ScaleX * ((float)tscX - Tsc_OffsetX));
    *lcdY = (int16_t)(Tsc_ScaleY * ((float)tscY - Tsc_OffsetY));
}

static inline void Tsc_Delay(void)
{
	__asm volatile ("nop"); // 20ns per nop
	__asm volatile ("nop");
	__asm volatile ("nop");
	__asm volatile ("nop");
	__asm volatile ("nop");

	__asm volatile ("nop");
	__asm volatile ("nop");
	__asm volatile ("nop");
	__asm volatile ("nop");
	__asm volatile ("nop");

}