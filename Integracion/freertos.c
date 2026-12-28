// Fragmentos copiados de freertos.c (configSTM32_Nucleo-H753ZI).
// Este archivo no se compila: copia cada bloque en el freertos.c de tu proyecto.
// Snippets to paste into your own freertos.c. This file is not meant to be compiled.


// =====> USER CODE BEGIN Includes
#include <string.h>
#include <stdio.h>
#include "queue.h"
#include "usart.h"
#include "stm32h7xx_hal_uart.h"
#include "MsgUart/TestUart/TestUart.h"
#include "MsgUart/RxUart/RxUart.h"
#include "MsgUart/TxUart/TxUart.h"
#include "MsgUart/TxTeleGramUart/txTeleGramUart.h"


// =====> USER CODE BEGIN Variables
#define QUEUE_UART_TX_SIZE 15U
I_TestUart Uart1;

#define STACK_SIZE_TELEGRAM_UART 256 * 6
static const osThreadAttr_t ThreadAttr_TelegramUart = {
  .name       = "Task_TelegramUart",
  .stack_size = STACK_SIZE_TELEGRAM_UART,
  .priority   = (osPriority_t) osPriorityBelowNormal,
};

osThreadId_t ThreadId_Uart_Rx;
osThreadId_t ThreadId_TelegramUart;


// =====> USER CODE BEGIN RTOS_QUEUES
	Queue_Uart_Tx = osMessageQueueNew(QUEUE_UART_TX_SIZE, sizeof(S_UartMsg *), NULL);
	Queue_Uart_Rx = osMessageQueueNew(QUEUE_UART_RX_SIZE, sizeof(S_UartMsg *), NULL);


// =====> USER CODE BEGIN RTOS_THREADS
  Uart1 = TestUart_Init(false);
		ThreadId_Uart_Tx = osThreadNew(ThreadFunc_Uart_TX, NULL, &ThreadAttr_Uart_Tx);
		ThreadId_Uart_Rx = osThreadNew(ThreadFunc_Uart_Rx, NULL, &ThreadAttr_Uart_Rx);
    ThreadId_TelegramUart = osThreadNew(ThreadFunc_TelegramUart, NULL, &ThreadAttr_TelegramUart);
