// Fragmentos copiados de main.c (configSTM32_Nucleo-H753ZI).
// Este archivo no se compila: copia cada bloque en el main.c de tu proyecto.
// Snippets to paste into your own main.c. This file is not meant to be compiled.


// =====> USER CODE BEGIN Includes
#include "MsgUart/TestUart/TestUart.h"
#include "MsgUart/RxUart/RxUart.h"
#include "MsgUart/TxUart/TxUart.h"
#include <string.h>


// =====> USER CODE BEGIN PV
extern UART_HandleTypeDef huart3;
extern osThreadId_t ThreadId_Uart_Rx;


// =====> USER CODE BEGIN 4
/* CALLBACK */
void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart) {
    if (huart->Instance == USART3) {
         osThreadFlagsSet(ThreadId_Uart_Tx, 0x0001U);
    }
}



void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size) {
    if (huart->Instance == USART3) {

        if (Size > 0 && Size < LONG_TYPE_TEXT_RX) {
            SCB_InvalidateDCache_by_Addr((uint32_t*)rxDmaBuffer, LONG_TYPE_TEXT_RX);

            memcpy(processingBuffer, rxDmaBuffer, Size);
            processingBuffer[Size] = '\0';
            receivedDataSize = Size;
        }

        uint32_t errorFlags = HAL_UART_GetError(huart);
        if (errorFlags != HAL_UART_ERROR_NONE) {
            __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_FEF | UART_CLEAR_PEF);
        }

        if (huart->RxState != HAL_UART_STATE_READY) {
            huart->RxState = HAL_UART_STATE_READY;
        }

        HAL_UARTEx_ReceiveToIdle_DMA(&huart3, rxDmaBuffer, LONG_TYPE_TEXT_RX);

        if (huart3.hdmarx != NULL) {
            __HAL_DMA_DISABLE_IT(huart3.hdmarx, DMA_IT_HT);
        }

        if (Size > 0 && Size <= LONG_TYPE_TEXT_RX) {
            BaseType_t xHigherPriorityTaskWoken = pdFALSE;
            vTaskNotifyGiveFromISR(ThreadId_Uart_Rx, &xHigherPriorityTaskWoken);
            portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
        }
    }
}
