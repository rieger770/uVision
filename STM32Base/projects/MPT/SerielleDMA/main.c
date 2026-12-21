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
	RCC->AHBENR |= RCC_AHBENR_DMA1EN;             // enable clock for DMA1

	DMA1_Channel7->CPAR = (uint32_t)&USART3->TDR; // destination: transmit register of USART3
	DMA1_Channel7->CCR = DMA_CCR_DIR              // direction: memory -> peripheral
	                   | DMA_CCR_MINC             // increment memory address after each char
	                   | DMA_CCR_TCIE;            // interrupt when transfer is complete

	USART3->CR3 |= USART_CR3_DMAT;                // USART3 requests data from DMA

	NVIC_EnableIRQ(DMA1_Channel4_5_6_7_IRQn);     // allow DMA interrupt in NVIC
}

static void DMA_StartTransfer(const char* data, uint32_t length)
{
	DMA1_Channel7->CCR &= ~DMA_CCR_EN;    // channel off, otherwise settings are locked

	DMA1_Channel7->CMAR = (uint32_t)data; // source: text in SRAM
	DMA1_Channel7->CNDTR = length;        // number of bytes to transfer

	DMA1->IFCR = DMA_IFCR_CGIF7;          // clear old DMA flags of channel 7
	USART3->ICR = USART_ICR_TCCF;         // clear transmission complete flag of USART3

	DMA1_Channel7->CCR |= DMA_CCR_EN;     // channel on, transfer starts
}

void DMA1_Channel4_5_6_7_IRQHandler(void)
{
	if(DMA1->ISR & DMA_ISR_TCIF7)         // channel 7: transfer complete?
	{
		DMA1->IFCR = DMA_IFCR_CTCIF7;     // clear flag by writing 1
		LED_On(LED4);                     // show that all data is transferred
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
