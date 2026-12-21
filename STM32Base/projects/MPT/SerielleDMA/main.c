#include "stm32f0xx_conf.h"
#include "board_led.h"
#include "board_uart3.h"

static char txText[] = "MPT3 Uebung 7: Hello World via DMA\r\n"; // not const -> SRAM


static uint32_t String_GetLength(const char* str)
{
	uint32_t length = 0;

	while(str[length] != '\0')
	{
		length++;
	}

	return length;
}

// DMA1 channel 7 = USART3_TX
static void DMA_Initialize(void)
{
	RCC->AHBENR |= RCC_AHBENR_DMA1EN;

	DMA1_Channel7->CPAR = (uint32_t)&USART3->TDR; // destination

	// memory -> peripheral, increment memory address, 8 bit, normal mode
	DMA1_Channel7->CCR = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_TCIE;

	USART3->CR3 |= USART_CR3_DMAT; // UART requests data from DMA

	NVIC_EnableIRQ(DMA1_Channel4_5_6_7_IRQn);
}

static void DMA_StartTransfer(const char* data, uint32_t length)
{
	DMA1_Channel7->CCR &= ~DMA_CCR_EN;    // must be off to change the settings

	DMA1_Channel7->CMAR = (uint32_t)data; // source
	DMA1_Channel7->CNDTR = length;

	DMA1->IFCR = DMA_IFCR_CGIF7;          // clear old flags
	USART3->ICR = USART_ICR_TCCF;

	DMA1_Channel7->CCR |= DMA_CCR_EN;
}

void DMA1_Channel4_5_6_7_IRQHandler(void)
{
	// transfer complete
	if(DMA1->ISR & DMA_ISR_TCIF7)
	{
		DMA1->IFCR = DMA_IFCR_CTCIF7;
		LED_On(LED4);
	}
}

int main(void)
{
	LED_Initialize();
	UART3_Initialize();
	DMA_Initialize();

	DMA_StartTransfer(txText, String_GetLength(txText));

	while(1)
	{

	}
}
