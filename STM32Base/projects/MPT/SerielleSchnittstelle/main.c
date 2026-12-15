#include "stm32f0xx_conf.h"
#include "board_button.h"
#include "board_led.h"
#include "board_uart3.h"
#include "sysdelay.h"

// macros
#define DEBOUNCE_MS 20 // read buttons every 20ms (debounce)


void SysTick_Handler(void)
{
	SysDelay_IncTicks();
}

// check buttons and send the matching command once per press
static void Button_SendCommand(void)
{
	static uint32_t buttonsOld = 0; // button state of last check
	static uint32_t lastTick = 0;   // tick of last check
	uint32_t buttonsNew;
	uint32_t pressed;

	// only check every DEBOUNCE_MS -> bouncing is ignored
	if((SysDelay_GetTicks() - lastTick) < DEBOUNCE_MS)
	{
		return;
	}
	lastTick = SysDelay_GetTicks();

	buttonsNew = Button_GetState();
	// rising edge: button is pressed now, but was not pressed before
	pressed = buttonsNew & ~buttonsOld;
	buttonsOld = buttonsNew;

	if(pressed & BUTTON_USER0_MASK)
	{
		UART3_PutChar('0');
	}
	if(pressed & BUTTON_USER1_MASK)
	{
		UART3_PutChar('1');
	}
	if(pressed & BUTTON_WAKEUP_MASK)
	{
		UART3_PutChar('W');
	}
}

// toggle the LED that belongs to the received command
static void LED_HandleCommand(int32_t command)
{
	switch(command)
	{
		case '0':
			LED_Toggle(LED4);
			break;
		case '1':
			LED_Toggle(LED5);
			break;
		case 'W':
			LED_Toggle(LED3);
			break;
		default:
			// unknown command - ignore
			break;
	}
}

int main(void)
{
	int32_t rxChar; // received char or UART_NO_RX_DATA

	SysTick_Config(SystemCoreClock / 1000);   // 1 ms pro Tick
	Button_Initialize();
	LED_Initialize();
	UART3_Initialize();

	// send text once at start (string ends with terminating 0)
	UART3_PutStr("MPT3 Hello World\r\n");

	while(1)
	{
		// send: buttons -> command
		Button_SendCommand();

		// receive: command -> LED
		rxChar = UART3_GetChar();
		if(rxChar != UART_NO_RX_DATA)
		{
			LED_HandleCommand(rxChar);
		}
	}
}
