# MsgUart manual

[Español](MANUAL.md) | **English**

1. [How it works](#1-how-it-works)
2. [Set up the project in CubeMX](#2-set-up-the-project-in-cubemx)
3. [Copy the folder](#3-copy-the-folder)
4. [Paste the blocks](#4-paste-the-blocks)
5. [Build and try it](#5-build-and-try-it)
6. [Use another UART](#6-use-another-uart)
7. [Send messages](#7-send-messages)
8. [Receive commands](#8-receive-commands)
9. [Telemetry](#9-telemetry)
10. [The TEST_TX self-test](#10-the-test_tx-self-test)
11. [Settings](#11-settings)
12. [Check the status with the debugger](#12-check-the-status-with-the-debugger)
13. [If something doesn't work](#13-if-something-doesnt-work)

> Function names, code comments and some built-in messages are in Spanish.

## 1. How it works

![How messages travel](img/arquitectura.en.png)

**When sending**, your task leaves the message in a queue and carries on. The transmit task takes it out and hands it to the
DMA, which sends it byte by byte without using the processor. Two tasks never write to the UART at the same time.

**When receiving**, the DMA stores whatever arrives. When the line goes quiet, the UART notifies the receive task, which
compares the text with your commands.

A single UART is used per project.

## 2. Set up the project in CubeMX

**UART** (*Connectivity*). On the NUCLEO-H753ZI it is **USART3** (PD8 and PD9), wired to the ST-LINK, so you need no adapter.

| Tab | Setting | Value |
|---|---|---|
| Mode | Mode | Asynchronous |
| Parameter Settings | Baud Rate | Any. The examples use 1500000 |
| Parameter Settings | Format | 8 bits, no parity, 1 stop bit |
| DMA Settings | Add > `USART3_TX` | Mode Normal, Data Width Byte |
| DMA Settings | `USART3_TX` stream | DMA1 Stream 0 |
| NVIC Settings | USART3 global interrupt | Enabled |

> **Don't add `USART3_RX` in CubeMX.** The receive DMA is written by hand in [step 4](#4-paste-the-blocks), and it doesn't compile
> twice. It uses **DMA1 Stream 1**, so keep that one free.

**FreeRTOS** (*Middleware*):

| Setting | Value | Why |
|---|---|---|
| Interface | CMSIS_V2 | It doesn't compile with CMSIS_V1. |
| `TOTAL_HEAP_SIZE` | 32768 or more | This code takes about 8 KB, plus up to 4 KB when the queue is full. |
| `USE_NEWLIB_REENTRANT` | Enabled | Lets several tasks use `snprintf`. |

**Interrupts** (*System Core > NVIC*). The UART and its DMA streams need priority **5 or a higher number**, because they notify
FreeRTOS. That is CubeMX's default.

**Timebase** (*System Core > SYS*). Under *Timebase Source* pick a timer, for example TIM6. FreeRTOS uses SysTick.

**`defaultTask` task.** Leave it as CubeMX creates it.

Generate the code.

## 3. Copy the folder

Copy **the contents of `Core`** into your project's `Core`. You will get this:

```
YourProject/
└── Core/
    ├── Inc/
    │   └── MsgUART/      <- .h
    └── Src/
        └── MsgUart/      <- .c
```

![Files](img/carpetas.en.png)

In STM32CubeIDE, press **F5** on the project so it sees the files. No include paths to add: `Core/Inc` is already in the list.

**Remove two lines from `RxUart.c`.** They belong to a flash memory module that isn't in this repository, and it doesn't compile
without it:

```c
#include "SPI_Flash_Memory/SPI_Flash_Memory.h"
#include "SPI_Flash_Memory/SPI_Flash_Sections/SPI_flash_section_log_monitor/SPI_Flash_Logs_Monitor.h"
```

**On Linux** upper and lower case must match, which Windows doesn't care about: the `Inc/MsgUART` folder has to be named `MsgUart`,
and the `txUart_cfg.h` file, `TxUart_Cfg.h`.

## 4. Paste the blocks

Paste each block **between** the `USER CODE BEGIN` and `USER CODE END` shown, so CubeMX doesn't delete it. They are in the
[`Integracion`](../Integracion) folder, ready to copy. Don't add that folder to your project.

### `usart.c`

In `USER CODE BEGIN 0`:

```c
DMA_HandleTypeDef hdma_usart3_rx;
```

In `USART3_MspInit 1`, the receiving DMA:

```c
    hdma_usart3_rx.Instance = DMA1_Stream1;
	hdma_usart3_rx.Init.Request = DMA_REQUEST_USART3_RX;
	hdma_usart3_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
	hdma_usart3_rx.Init.PeriphInc = DMA_PINC_DISABLE;
	hdma_usart3_rx.Init.MemInc = DMA_MINC_ENABLE;
	hdma_usart3_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	hdma_usart3_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
	hdma_usart3_rx.Init.Mode = DMA_NORMAL;
	hdma_usart3_rx.Init.Priority = DMA_PRIORITY_LOW;
	hdma_usart3_rx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	if (HAL_DMA_Init(&hdma_usart3_rx) != HAL_OK)
	{
	  Error_Handler();
	}

	__HAL_LINKDMA(uartHandle, hdmarx, hdma_usart3_rx);
```

### `stm32h7xx_it.c`

In `EV`:

```c
extern DMA_HandleTypeDef hdma_usart3_rx;
```

In `USER CODE BEGIN 1`:

```c
void DMA1_Stream1_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream1_IRQn 0 */

  /* USER CODE END DMA1_Stream1_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart3_rx);
  /* USER CODE BEGIN DMA1_Stream1_IRQn 1 */

  /* USER CODE END DMA1_Stream1_IRQn 1 */
}
```

### `main.c`

In `Includes`:

```c
#include "MsgUart/TestUart/TestUart.h"
#include "MsgUart/RxUart/RxUart.h"
#include "MsgUart/TxUart/TxUart.h"
#include <string.h>
```

In `PV`:

```c
extern UART_HandleTypeDef huart3;
extern osThreadId_t ThreadId_Uart_Rx;
```

In `USER CODE BEGIN 4`, the two callbacks. The first reports that a transmission has finished; the second collects what was received:

```c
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
```

### `freertos.c`

In `Includes`:

```c
#include <string.h>
#include <stdio.h>
#include "queue.h"
#include "usart.h"
#include "stm32h7xx_hal_uart.h"
#include "MsgUart/TestUart/TestUart.h"
#include "MsgUart/RxUart/RxUart.h"
#include "MsgUart/TxUart/TxUart.h"
#include "MsgUart/TxTeleGramUart/txTeleGramUart.h"
```

In `Variables`:

```c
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
```

In `RTOS_QUEUES`, inside `MX_FREERTOS_Init`:

```c
	Queue_Uart_Tx = osMessageQueueNew(QUEUE_UART_TX_SIZE, sizeof(S_UartMsg *), NULL);
	Queue_Uart_Rx = osMessageQueueNew(QUEUE_UART_RX_SIZE, sizeof(S_UartMsg *), NULL);
```

In `RTOS_THREADS`:

```c
  Uart1 = TestUart_Init(false);
		ThreadId_Uart_Tx = osThreadNew(ThreadFunc_Uart_TX, NULL, &ThreadAttr_Uart_Tx);
		ThreadId_Uart_Rx = osThreadNew(ThreadFunc_Uart_Rx, NULL, &ThreadAttr_Uart_Rx);
    ThreadId_TelegramUart = osThreadNew(ThreadFunc_TelegramUart, NULL, &ThreadAttr_TelegramUart);
```

If you don't want telemetry, leave out the `ThreadId_TelegramUart = osThreadNew(...)` line.

**Keep the `defaultTask` task that CubeMX creates, with that name.** `RxUart.c` uses its handle, `defaultTaskHandle`, to suspend it
while a command is being handled.

## 5. Build and try it

1. Put a message in `StartDefaultTask`, as in the [example in step 7](#7-send-messages), build and flash the board.
2. Open [MonitorUART](https://github.com/edujimser/MonitorUart/releases/latest), choose the ST-LINK port and the CubeMX baud rate,
   and connect.
3. If nothing arrives, go to [step 13](#13-if-something-doesnt-work).

## 6. Use another UART

The code is written for **USART3** (`huart3`). To use another one, change it in all these places:

| File | What to change |
|---|---|
| `TxUart_Cfg.c` | The `extern` and `.huart` |
| `txTeleGramUart_Cfg.c` | The `extern` and `.huart` |
| `RxUart.c` and `TestUart.c` | `huart3` |
| `main.c` block | `USART3` and `huart3` |
| `usart.c` block | `hdma_usart3_rx` and `DMA_REQUEST_USART3_RX` |
| `stm32h7xx_it.c` block | `hdma_usart3_rx` |

## 7. Send messages

```c
MSG_Send(MSG_GENERAL, "Hello\r\n", Uart1);
```

| Parameter | What it is |
|---|---|
| `MSG_GENERAL` | The type. It decides the prefix: here, `[GEN]`. |
| `"Hello\r\n"` | The text. End it with `\r\n` so it gets its own line. |
| `Uart1` | Always `Uart1`. It mutes normal messages during `TEST_TX`. |

To send numbers, build the text first:

```c
void StartDefaultTask(void *argument)
{
  char text[64];
  int  loop = 0;

  for(;;)
  {
    snprintf(text, sizeof(text), "Loop %d, free heap: %u\r\n", loop++, (unsigned)xPortGetFreeHeapSize());
    MSG_Send(MSG_GENERAL, text, Uart1);
    osDelay(1000);
  }
}
```

**Limits**

- The text can be up to **241 characters** long. If it is longer, an `[ERR]` message is sent instead.
- Only text, `\r` and `\n` are accepted. Other control characters also produce an `[ERR]`.
- If the queue is full, the message is dropped and your task carries on.
- **Don't call it from an interrupt**, because it allocates memory. Notify a task and send from there.
- The calling task needs stack for a 256-byte text plus `snprintf`. 2048 bytes is enough.

**Adding a prefix.** First in the list in `txUart_cfg.h`, before `TYPE_MSG_UART_COUNT`:

```c
typedef enum {
    MSG_GENERAL,
    MSG_TEST,
    MSG_FLASH_1,
    MSG_WEB,
    MSG_ERROR,
    MSG_MOTOR,              // new
    TYPE_MSG_UART_COUNT
} E_TYPE_MSG_UART;
```

Then in the table in `TxUart_Cfg.c`. The maximum is 5 characters, brackets included:

```c
    [MSG_MOTOR]   = "[MOT]",
```

## 8. Receive commands

Commands are checked in `ThreadFunc_Uart_Rx`, inside `RxUart.c`. To add one, put an `else if` after the `TEST_TX` one, with the text
and its number of characters:

```c
        	if (strncmp((char *)processingBuffer, "TEST_TX", 7) == 0) {
        		Test_TX(Uart1, true);
        	}
        	else if (strncmp((char *)processingBuffer, "LED_ON", 6) == 0) {
        		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
        		MSG_Send(MSG_GENERAL,"LED on\r\n", Uart1);
        	}
```

Now sending `LED_ON` turns on the green LED on the NUCLEO-H753ZI and the board answers:

![MonitorUART with the example command](img/monitor.png)

*The Spanish version of this example in MonitorUART, with the code running on a simulated board.*

**Keep in mind**

- Only **the beginning** of the text is compared. If you have `LED` and `LED_ON`, put `LED_ON` first.
- A command can be up to **127 characters** long, line ending included. If you send more, reception may stop.
- Commands are handled one at a time. If another arrives meanwhile, it may be lost.
- While a command is being handled, `defaultTask` is suspended.
- Unknown text gets the reply `COMANDO DESCONOCIDO EN RX` (unknown command).
- If the line has an error (noise, wrong baud rate, a loose wire), reception may stop until you reset the board. Sending keeps working.

## 9. Telemetry

Sends the value of your variables so you can plot them with the
[telemetry viewer](https://github.com/edujimser/visor_telemetria). It is enabled by the
`ThreadId_TelegramUart` line you pasted into `freertos.c`.

Out of the box it sends five example variables, `data1` to `data5`. To send your own:

1. Add its name to the list in `txTeleGramUart_Cfg.h`, before `TELEM_ID_COUNT`:
   ```c
   TELEM_ID_TEMP,
   ```
2. Add its row to the table in `txTeleGramUart_Cfg.c`:
   ```c
   extern volatile float temperature;
   ```
   ```c
   [TELEM_ID_TEMP] = { .id = TELEM_ID_TEMP, .ptr = &temperature, .tipo = T_F32, .periodo_ms = 500, .nombre = "temp" },
   ```
3. Add the same variable to [`config_telemetria_crc16.json`](../Core/Src/MsgUart/ProgramUartApp/TelegramApp/config_telemetria_crc16.json), with the same `id` and `tipo`
   (type), and open that file in the viewer.

Types: `T_BOOL`, `T_CHAR`, `T_U8`, `T_I8`, `T_U16`, `T_I16`, `T_U32`, `T_I32` and `T_F32`.

![Telemetry viewer](img/visor.png)

This is each frame:

![Telemetry frame](img/trama.en.png)

The CRC is CRC-16/CCITT-FALSE, computed from `N` to the end with its own two bytes set to 0.

**Which program to open.** Only one program at a time can use a COM port. With telemetry on, use the **viewer**: it separates the
frames from the text messages and shows the text in its *Consola* tab. Without telemetry, use **MonitorUART**.

This part is the same one published in [telemetria_stm32](https://github.com/edujimser/telemetria_stm32). Its manual, in Spanish,
covers all the details.

## 10. The TEST_TX self-test

Send `TEST_TX` from the PC. For about 45 seconds the code puts itself to the test:

| Test | What it does |
|---|---|
| 1 | Sends a long text, 199 characters. |
| 2 | Sends an empty text and a `NULL` pointer. |
| 3 | Sends control characters. |
| 4 | Fires 200 messages in 200 ms. |
| 5 | Sends non-stop for 20 seconds. |
| 6 | Starts and aborts the DMA 20 times. |

It went well if `TEST SUITE COMPLETED SUCCESSFULLY` appears at the end and the board still responds.

- While it runs, `MSG_Send` sends nothing, so messages don't mix.
- Tests 1 and 3 announce an error message that currently **does not appear**: the test function, `MSG_Send_Test`, doesn't check
  the length or the characters. `MSG_Send` does.
- MonitorUART looks for test messages with `[TST]`, while this code sends `[TES]`. To see them in their tab, change the filter in
  *Terminales > Gestionar terminales* (manage terminals).

## 11. Settings

| File | Constant | Default | What it is |
|---|---|---|---|
| `txUart_cfg.h` | `LONG_MAX_UART_TX` | 256 | Maximum message size. With telemetry, 260 at most. |
| `txUart_cfg.h` | `UART_STACK_SIZE_UART_TX` | 2048 | Transmit task stack, in bytes. |
| `txUart_cfg.h` | `UART_TX_MARGEN_MS` | 50 | Extra time allowed for a transmission to finish. |
| `freertos.c` | `QUEUE_UART_TX_SIZE` | 15 | Messages that fit in the queue. Use the same number in `UART_QUEUE_UART_TX_SIZE`, in `txUart_cfg.h`. |
| `RxUart.h` | `LONG_TYPE_TEXT_RX` | 128 | Receive buffer. Use a multiple of 32. |
| `RxUart.h` | `STACK_SIZE_UART_RX` | 3072 | Receive task stack. Your commands run in this task. |
| `freertos.c` | `STACK_SIZE_TELEGRAM_UART` | 1536 | Telemetry stack. Use the same value in `TELEM_STACK_SIZE`, in `txTeleGramUart_Cfg.h`. |
| `txTeleGramUart_Cfg.h` | `TELEM_PERIODO_BASE_MS` | 250 | How often the table is checked. No variable is sent faster than this. |

Task priorities are set in `ThreadAttr_Uart_Tx` (`TxUart_Cfg.c`), `ThreadAttr_Uart_Rx` (`RxUart.c`) and
`ThreadAttr_TelegramUart` (`freertos.c`).

## 12. Check the status with the debugger

Add `StatusUartMsg` to *Live Expressions*:

| Field | What it tells you |
|---|---|
| `TX.Msg_TX_Ok` | Messages sent correctly. |
| `TX.Msg_TX_Timeout` | Transmissions that didn't finish in time. |
| `TX.Msg_TX_Error` | Transmissions with an error. |
| `TX.Msg_TX_Recovery` | Times the UART has been restarted. |
| `Queue.Msg_Queue_Use_Max` | The fullest the queue has been. |
| `Thread.Thread_Stack_Uart_TX_Free` | Stack bytes the transmit task has never used. |

For telemetry, look at `TelemCfg`.

## 13. If something doesn't work

| What happens | What to check |
|---|---|
| Nothing reaches the PC | The baud rate on the PC and in CubeMX, and that you pasted the `RTOS_QUEUES` and `RTOS_THREADS` blocks. |
| Strange symbols arrive | The baud rate. Or telemetry is on and you are using MonitorUART instead of the viewer. |
| A blank line appears after each message | Normal in MonitorUART: the code also sends the `'\0'` at the end of the text. |
| `Msg_TX_Timeout` goes up with every message | `HAL_UART_TxCpltCallback` is missing in `main.c`, or the USART3 interrupt in CubeMX. |
| It sends but doesn't receive | The `usart.c` blocks and `HAL_UARTEx_RxEventCallback` in `main.c`. |
| It used to receive and has stopped | A line error or a text longer than 127 characters. Reset the board. |
| `Msg_TX_Timeout` goes up and nothing comes out | The DMA can't reach the memory. DMA1 can't read DTCM (`0x20000000`): variables and the FreeRTOS heap must be in `RAM_D1`, `RAM_D2` or `RAM_D3`. |
| No task starts | Not enough memory: raise `TOTAL_HEAP_SIZE`. |
| The UART fails right from the start | In `main.c`, `MX_DMA_Init()` must come before `MX_USART3_UART_Init()`. |

**If it doesn't compile**

| Message | Fix |
|---|---|
| `SPI_Flash_Memory/...: No such file or directory` | Delete the two lines in `RxUart.c` ([step 3](#3-copy-the-folder)). |
| `MsgUart/...: No such file or directory` | `Core/Inc/MsgUART` hasn't been copied. On Linux, check upper and lower case ([step 3](#3-copy-the-folder)). |
| `undefined reference to 'defaultTaskHandle'` | The CubeMX task has another name: call it `defaultTask`. |
| `undefined reference to 'Uart1'` or `'ThreadId_Uart_Rx'` | The `Variables` block of `freertos.c` is missing. |
| `multiple definition of 'hdma_usart3_rx'` | You added `USART3_RX` in CubeMX: remove it there. |
| `multiple definition of 'HAL_UART_TxCpltCallback'` | Your project already had it: merge the two into one. |
