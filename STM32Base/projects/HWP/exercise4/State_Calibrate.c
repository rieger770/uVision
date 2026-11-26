#ifndef STATE_CALIBRATE_H
#define STATE_CALIBRATE_H

#include "StateMachine.h"
#include "Tsc.h"
#include "Lcd.h"


State_t const STATE_CALIBRATE = {STATE_CALIBRATE_Enter, STATE_CALIBRATE_Process, STATE_CALIBRATE_Exit};

void STATE_CALIBRATE_Enter(void) {
	SetToBlack(); // paints screen black for calibration
}

State_t const* STATE_CALIBRATE_Process(void)
{
	Tsc_Calibrate();
	return &STATE_PAINT;
}

void STATE_CALIBRATE_Exit(void)
{
	return;
}

#endif //STATE_CALIBRATE_H