#ifndef STATEMACHINE_H
#define STATEMACHINE_H

#include <stdbool.h>
#include "Gpio.h"

typedef void (*StateTransitionFunction_t)(void);
typedef struct State_s const * (*StateFunction_t)(void);

typedef struct State_s {
StateTransitionFunction_t Enter;
StateFunction_t Process;
StateTransitionFunction_t Exit;
} State_t;
void StateMachine_Run(State_t const * state);

extern State_t const STATE_CALIBRATE;
extern State_t const STATE_PAINT;

void STATE_CALIBRATE_Enter(void);
State_t const* STATE_CALIBRATE_Process(void);
void STATE_CALIBRATE_Exit(void);

void STATE_PAINT_Enter(void);
State_t const* STATE_PAINT_Process(void);
void STATE_PAINT_Exit(void);

#endif //STATEMACHINE_H