#include "main.h"
#include "pdu_board.h"

void SysTick_Handler(void) { HAL_IncTick(); }
void USART2_IRQHandler(void) { HAL_UART_IRQHandler(&huart2); }
void HardFault_Handler(void) { Error_Handler(); }
void NMI_Handler(void) {}
