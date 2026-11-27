#include "StateMachine.h"

void StateMachine_Run(State_t const * state)
{
	
	state->Enter();
	
	while(1)
	{
		State_t const* newState = state->Process();
		
		if(newState != state)
		{
			state->Exit();
			newState->Enter();
			state = newState;
		}
	}
}