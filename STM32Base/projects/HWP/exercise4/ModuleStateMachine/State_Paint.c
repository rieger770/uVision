#ifndef STATE_PAINT_H
#define STATE_PAINT_H

#include "StateMachine.h"
#include "Tsc.h"
#include "Lcd.h"

#define PAINT_SIZE 4u


State_t const STATE_PAINT = {STATE_PAINT_Enter, STATE_PAINT_Process, STATE_PAINT_Exit};

void STATE_PAINT_Enter(void) 
{
    SetToBlack();
}

State_t const* STATE_PAINT_Process(void)
{
    RGB565_t red565 = { .R = 31, .G = 0, .B = 0 };
    bool touched = false;
    uint16_t tscX, tscY;
    int16_t lcdX, lcdY;

    Tsc_Read(&touched, &tscX, &tscY, 16);

    if (touched)
    {
        Tsc_ToLcd(tscX, tscY, &lcdX, &lcdY);

        // only draw for valid coordinates
        if (lcdX >= 0 && lcdX < LCD_WIDTH && lcdY >= 0 && lcdY < LCD_HEIGHT)
        {
            Lcd_FillRectangle((uint16_t)lcdX, (uint16_t)lcdY, PAINT_SIZE, PAINT_SIZE, red565);
        }
    }

    return &STATE_PAINT;      // loop
}


void STATE_PAINT_Exit(void)
{
	return;
}

#endif //STATE_PAINT_H