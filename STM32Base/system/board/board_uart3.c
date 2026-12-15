#include "board_uart3.h"
#include "stm32f0xx_usart.h"
#include "stm32f0xx_gpio.h"


void UART3_Initialize(void)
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
    // 2 stop bits (STOP = 10)
    USART3->CR2 = USART_CR2_STOP_1;

    // PD8 = FTDI_TXD = USART3_TX, PD9 = FTDI_RXD = USART3_RX (AF0)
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
    // check TXE - wait till TXE == 1 (transmit data register empty)
    // worst case: 95us delay (=115k Baud x 11 bit)
    // about 5000 uC cycles
    while((USART3->ISR & USART_ISR_TXE) == 0)
    {
        // wait
    }

    // write char into TDR -> hardware starts transmission
    USART3->TDR = dataToSend;
}

void UART3_PutStr(const char* str)
{
    uint32_t i = 0;

    // send char by char till the terminating 0 is reached
    while(str[i] != '\0')
    {
        UART3_PutChar((uint8_t)str[i]);
        i++;
    }
}

int32_t UART3_GetChar(void)
{
    // overrun error (char lost) - clear flag, otherwise no new data is received
    if(USART3->ISR & USART_ISR_ORE)
    {
        USART3->ICR = USART_ICR_ORECF;
    }

    // check RXNE - receive data register not empty (no waiting, polling)
    if(USART3->ISR & USART_ISR_RXNE)
    {
        // we receive a char - reading RDR clears RXNE
        return (int32_t)(USART3->RDR & 0xFF);
    }

    return UART_NO_RX_DATA; // -1
}
