#include "stm32f0xx_conf.h"
#include "board_led.h"
#include "board_uart3.h"

// text to send - not const, so it is stored in the internal SRAM
static char txText[] = "MPT3 Uebung 7: Hello World via DMA\r\n";


// count the chars of a string (without the terminating 0)
static uint32_t String_GetLength(const char* str)
{
	uint32_t length = 0;

	while(str[length] != '\0')
	{
		length++;
	}

	return length;
}

// DMA1 channel 7 = USART3_TX (default mapping, no remap needed)
static void DMA_Initialize(void)
{
	// enable clock for DMA1
	RCC->AHBENR |= RCC_AHBENR_DMA1EN;

	// destination: transmit data register of USART3
	DMA1_Channel7->CPAR = (uint32_t)&USART3->TDR;

	// DIR = 1:            read from memory, write to peripheral
	// MINC = 1:           next char after every transfer
	// PINC = 0:           destination is always TDR
	// MSIZE / PSIZE = 00: 8 bit
	// CIRC = 0:           normal mode, text is sent once
	// TCIE = 1:           interrupt when all chars are transferred
	DMA1_Channel7->CCR = DMA_CCR_DIR | DMA_CCR_MINC | DMA_CCR_TCIE;

	// USART3 requests the next char from the DMA when TXE is set
	USART3->CR3 |= USART_CR3_DMAT;

	// allow DMA interrupt in NVIC (channel 4 to 7 share one IRQ)
	NVIC_EnableIRQ(DMA1_Channel4_5_6_7_IRQn);
}

// start the transfer of length bytes from the RAM to USART3
static void DMA_StartTransfer(const char* data, uint32_t length)
{
	// CMAR and CNDTR can only be written if the channel is disabled
	DMA1_Channel7->CCR &= ~DMA_CCR_EN;

	DMA1_Channel7->CMAR = (uint32_t)data; // source: text in SRAM
	DMA1_Channel7->CNDTR = length;        // number of bytes

	DMA1->IFCR = DMA_IFCR_CGIF7;    // clear old flags of channel 7
	USART3->ICR = USART_ICR_TCCF;   // clear transmission complete flag

	DMA1_Channel7->CCR |= DMA_CCR_EN; // start
}

void DMA1_Channel4_5_6_7_IRQHandler(void)
{
	if(DMA1->ISR & DMA_ISR_TCIF7)      // channel 7: transfer complete
	{
		DMA1->IFCR = DMA_IFCR_CTCIF7;  // clear flag by writing 1
		LED_On(LED4);                  // all data transferred
	}
}

int main(void)
{
	uint32_t textLength;

	LED_Initialize();
	UART3_Initialize();
	DMA_Initialize();

	// length is needed for the DMA configuration (CNDTR)
	textLength = String_GetLength(txText);
	DMA_StartTransfer(txText, textLength);

	while(1)
	{
		// nothing to do - DMA sends the text without the CPU
	}
}
