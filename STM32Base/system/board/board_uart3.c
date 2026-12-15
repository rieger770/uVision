#include "board_uart3.h"
#include "stm32f0xx_usart.h"
#include "stm32f0xx_gpio.h"


void UART3_Intialize(void)
{
    GPIO_InitTypeDef initStruct;

    // enable clock
    RCC->AHBENR |= RCC_AHBENR_GPIODEN;
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;

    // no parity, 8 data bits
    USART3->CR1 = 0;
    // Tx/Rx baud = fclk / USARTDIV (S. 695)
    // Usartdiv = (48.000.000 / 115.200) = 416,67 = 417
    USART3->BRR = 417;
    // 2 stop bits
    USART3->CR2 = USART_CR2_SWAP | USART_CR2_STOP_1;

    GPIO_PinAFConfig(GPIOD, GPIO_PinSource8, GPIO_AF_0);
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource9, GPIO_AF_0);

    // GPIO setup
    GPIO_StructInit(&initStruct);
    initStruct.GPIO_Pin  = GPIO_Pin_8 | GPIO_Pin_9;
    initStruct.GPIO_Mode = GPIO_Mode_AF;
    initStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOD, &initStruct);

    USART3->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

void UART3_PutChar(uint8_t dataToSend)
{
	// check TXE - wait till TXE == 1
	// worst case: 95us delay (=115k Baud x 11 bit)
	// about 5000 uC cycles
	while(TXE == 0)
	{
       
    }

	USART3->TDR = dataToSend;
}

void UART3_PutStr(char* str)
{
    while(...)
    {
        UART3_PutChar(str[...]);
    }
}

int32_t UART3_PutStr(char* str)
{
    //check RXNE
    if(RXNE == 1)
    {
        // we receive a char
        return USART3->RDR;
    }

    return UART_NO_RX_DATA; // e.g. -1
}