# Manual de MsgUart

**Español** | [English](MANUAL.en.md)

1. [Cómo funciona](#1-cómo-funciona)
2. [Preparar el proyecto en CubeMX](#2-preparar-el-proyecto-en-cubemx)
3. [Copiar la carpeta](#3-copiar-la-carpeta)
4. [Pegar los bloques](#4-pegar-los-bloques)
5. [Compilar y probar](#5-compilar-y-probar)
6. [Usar otra UART](#6-usar-otra-uart)
7. [Enviar mensajes](#7-enviar-mensajes)
8. [Recibir comandos](#8-recibir-comandos)
9. [Telemetría](#9-telemetría)
10. [La prueba TEST_TX](#10-la-prueba-test_tx)
11. [Ajustes](#11-ajustes)
12. [Ver el estado con el depurador](#12-ver-el-estado-con-el-depurador)
13. [Si algo no funciona](#13-si-algo-no-funciona)

## 1. Cómo funciona

![Cómo viajan los mensajes](img/arquitectura.png)

**Al enviar**, tu tarea deja el mensaje en una cola y sigue con lo suyo. La tarea de envío lo saca y se lo entrega al DMA,
que lo manda byte a byte sin ocupar al procesador. Así dos tareas nunca escriben a la vez en la UART.

**Al recibir**, el DMA guarda lo que llega. Cuando la línea se queda en silencio, la UART avisa y la tarea de recepción
compara el texto con tus comandos.

Se usa una sola UART por proyecto.

## 2. Preparar el proyecto en CubeMX

**UART** (*Connectivity*). En la NUCLEO-H753ZI es **USART3** (PD8 y PD9), que va conectada al ST-LINK: no necesitas adaptador.

| Pestaña | Ajuste | Valor |
|---|---|---|
| Mode | Mode | Asynchronous |
| Parameter Settings | Baud Rate | El que quieras. Los ejemplos usan 1500000 |
| Parameter Settings | Formato | 8 bits, sin paridad, 1 bit de stop |
| DMA Settings | Add > `USART3_TX` | Mode Normal, Data Width Byte |
| DMA Settings | Stream de `USART3_TX` | DMA1 Stream 0 |
| NVIC Settings | USART3 global interrupt | Activada |

> **No añadas `USART3_RX` en CubeMX.** El DMA de recepción se pone a mano en el [paso 4](#4-pegar-los-bloques), y repetido no
> compila. Usa **DMA1 Stream 1**, así que déjalo libre.

**FreeRTOS** (*Middleware*):

| Ajuste | Valor | Por qué |
|---|---|---|
| Interface | CMSIS_V2 | Con CMSIS_V1 no compila. |
| `TOTAL_HEAP_SIZE` | 32768 o más | Este código gasta unos 8 KB, y hasta 4 KB más con la cola llena. |
| `USE_NEWLIB_REENTRANT` | Enabled | Permite usar `snprintf` desde varias tareas. |

**Interrupciones** (*System Core > NVIC*). La UART y sus DMA deben tener prioridad **5 o un número mayor**, porque desde
ellas se avisa a FreeRTOS. Es lo que CubeMX pone por defecto.

**Base de tiempos** (*System Core > SYS*). En *Timebase Source* elige un temporizador, por ejemplo TIM6. SysTick lo usa FreeRTOS.

**Tarea `defaultTask`.** Déjala como la crea CubeMX.

Genera el código.

## 3. Copiar la carpeta

Copia **el contenido de `Core`** dentro del `Core` de tu proyecto. Quedará así:

```
TuProyecto/
└── Core/
    ├── Inc/
    │   └── MsgUART/      <- .h
    └── Src/
        └── MsgUart/      <- .c
```

![Archivos](img/carpetas.png)

En STM32CubeIDE, pulsa **F5** sobre el proyecto para que vea los archivos. No hay que añadir rutas: `Core/Inc` ya está en la lista.

**Quita dos líneas de `RxUart.c`.** Son de un módulo de memoria flash que no va en este repositorio, y sin él no compila:

```c
#include "SPI_Flash_Memory/SPI_Flash_Memory.h"
#include "SPI_Flash_Memory/SPI_Flash_Sections/SPI_flash_section_log_monitor/SPI_Flash_Logs_Monitor.h"
```

**En Linux** hay que igualar mayúsculas y minúsculas, que en Windows no importan: la carpeta `Inc/MsgUART` tiene que llamarse
`MsgUart`, y el archivo `txUart_cfg.h`, `TxUart_Cfg.h`.

## 4. Pegar los bloques

Cada bloque se pega **entre** el `USER CODE BEGIN` y el `USER CODE END` que se indica, para que CubeMX no lo borre. Están en la
carpeta [`Integracion`](../Integracion), listos para copiar. No metas esa carpeta en tu proyecto.

### `usart.c`

En `USER CODE BEGIN 0`:

```c
DMA_HandleTypeDef hdma_usart3_rx;
```

En `USART3_MspInit 1`, el DMA que recibe:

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

En `EV`:

```c
extern DMA_HandleTypeDef hdma_usart3_rx;
```

En `USER CODE BEGIN 1`:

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

En `Includes`:

```c
#include "MsgUart/TestUart/TestUart.h"
#include "MsgUart/RxUart/RxUart.h"
#include "MsgUart/TxUart/TxUart.h"
#include <string.h>
```

En `PV`:

```c
extern UART_HandleTypeDef huart3;
extern osThreadId_t ThreadId_Uart_Rx;
```

En `USER CODE BEGIN 4`, las dos callbacks. La primera avisa de que un envío ha terminado; la segunda recoge lo recibido:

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

En `Includes`:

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

En `Variables`:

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

En `RTOS_QUEUES`, dentro de `MX_FREERTOS_Init`:

```c
	Queue_Uart_Tx = osMessageQueueNew(QUEUE_UART_TX_SIZE, sizeof(S_UartMsg *), NULL);
	Queue_Uart_Rx = osMessageQueueNew(QUEUE_UART_RX_SIZE, sizeof(S_UartMsg *), NULL);
```

En `RTOS_THREADS`:

```c
  Uart1 = TestUart_Init(false);
		ThreadId_Uart_Tx = osThreadNew(ThreadFunc_Uart_TX, NULL, &ThreadAttr_Uart_Tx);
		ThreadId_Uart_Rx = osThreadNew(ThreadFunc_Uart_Rx, NULL, &ThreadAttr_Uart_Rx);
    ThreadId_TelegramUart = osThreadNew(ThreadFunc_TelegramUart, NULL, &ThreadAttr_TelegramUart);
```

Si no quieres telemetría, no pegues la línea de `ThreadId_TelegramUart = osThreadNew(...)`.

**Deja la tarea `defaultTask` que crea CubeMX, con ese nombre.** `RxUart.c` usa su identificador, `defaultTaskHandle`, para pararla
mientras atiende un comando.

## 5. Compilar y probar

1. Pon un mensaje en `StartDefaultTask`, como en el [ejemplo del paso 7](#7-enviar-mensajes), compila y graba la placa.
2. Abre [MonitorUART](https://github.com/edujimser/MonitorUart/releases/latest), elige el puerto del ST-LINK y los baudios de CubeMX,
   y conecta.
3. Si no llega nada, ve al [paso 13](#13-si-algo-no-funciona).

## 6. Usar otra UART

El código está hecho para **USART3** (`huart3`). Para usar otra hay que cambiarla en todos estos sitios:

| Archivo | Qué cambiar |
|---|---|
| `TxUart_Cfg.c` | El `extern` y `.huart` |
| `txTeleGramUart_Cfg.c` | El `extern` y `.huart` |
| `RxUart.c` y `TestUart.c` | `huart3` |
| Bloque de `main.c` | `USART3` y `huart3` |
| Bloque de `usart.c` | `hdma_usart3_rx` y `DMA_REQUEST_USART3_RX` |
| Bloque de `stm32h7xx_it.c` | `hdma_usart3_rx` |

## 7. Enviar mensajes

```c
MSG_Send(MSG_GENERAL, "Hola\r\n", Uart1);
```

| Parámetro | Qué es |
|---|---|
| `MSG_GENERAL` | El tipo. Decide el prefijo: aquí, `[GEN]`. |
| `"Hola\r\n"` | El texto. Termínalo en `\r\n` para que salga en su propia línea. |
| `Uart1` | Siempre `Uart1`. Sirve para callar los mensajes normales durante `TEST_TX`. |

Para enviar números, prepara antes el texto:

```c
void StartDefaultTask(void *argument)
{
  char texto[64];
  int  vuelta = 0;

  for(;;)
  {
    snprintf(texto, sizeof(texto), "Vuelta %d, heap libre: %u\r\n", vuelta++, (unsigned)xPortGetFreeHeapSize());
    MSG_Send(MSG_GENERAL, texto, Uart1);
    osDelay(1000);
  }
}
```

**Límites**

- El texto puede tener hasta **241 caracteres**. Si es más largo, sale un `[ERR]` en su lugar.
- Solo admite texto, `\r` y `\n`. Con otros caracteres de control también sale un `[ERR]`.
- Si la cola está llena, el mensaje se descarta y tu tarea sigue.
- **No lo llames desde una interrupción**, porque reserva memoria. Avisa a una tarea y envía desde ella.
- La tarea que lo llama necesita stack para un texto de 256 bytes y `snprintf`. Con 2048 bytes va bien.

**Añadir un prefijo.** Primero en la lista de `txUart_cfg.h`, antes de `TYPE_MSG_UART_COUNT`:

```c
typedef enum {
    MSG_GENERAL,
    MSG_TEST,
    MSG_FLASH_1,
    MSG_WEB,
    MSG_ERROR,
    MSG_MOTOR,              // nuevo
    TYPE_MSG_UART_COUNT
} E_TYPE_MSG_UART;
```

Y luego en la tabla de `TxUart_Cfg.c`. El máximo son 5 caracteres, contando los corchetes:

```c
    [MSG_MOTOR]   = "[MOT]",
```

## 8. Recibir comandos

Los comandos se comprueban en `ThreadFunc_Uart_Rx`, dentro de `RxUart.c`. Para añadir uno, pon un `else if` después del de `TEST_TX`,
con el texto y su número de letras:

```c
        	if (strncmp((char *)processingBuffer, "TEST_TX", 7) == 0) {
        		Test_TX(Uart1, true);
        	}
        	else if (strncmp((char *)processingBuffer, "LED_ON", 6) == 0) {
        		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
        		MSG_Send(MSG_GENERAL,"LED encendido\r\n", Uart1);
        	}
```

Con esto, al enviar `LED_ON` se enciende el LED verde de la NUCLEO-H753ZI y la placa contesta:

![MonitorUART con el comando del ejemplo](img/monitor.png)

*El ejemplo de este manual en MonitorUART, con el código en una placa simulada.*

**A tener en cuenta**

- Se compara **el principio** del texto. Si tienes `LED` y `LED_ON`, pon `LED_ON` antes.
- Un comando puede tener hasta **127 caracteres**, contando el fin de línea. Si envías más, la recepción puede quedarse parada.
- Se atiende un comando cada vez. Si llega otro mientras tanto, puede perderse.
- Mientras se atiende un comando, `defaultTask` está parada.
- Un texto que no conoce responde `COMANDO DESCONOCIDO EN RX`.
- Si la línea da un error (ruido, baudios distintos, un cable suelto), la recepción puede quedarse parada hasta que reinicies la placa.
  El envío sigue funcionando.

## 9. Telemetría

Envía el valor de tus variables para verlas en gráficas con el
[Visor de telemetría](https://github.com/edujimser/visor_telemetria). Se activa con la
línea de `ThreadId_TelegramUart` que pegaste en `freertos.c`.

De fábrica envía cinco variables de ejemplo, `data1` a `data5`. Para enviar las tuyas:

1. Añade su nombre a la lista de `txTeleGramUart_Cfg.h`, antes de `TELEM_ID_COUNT`:
   ```c
   TELEM_ID_TEMP,
   ```
2. Añade su fila a la tabla de `txTeleGramUart_Cfg.c`:
   ```c
   extern volatile float temperatura;
   ```
   ```c
   [TELEM_ID_TEMP] = { .id = TELEM_ID_TEMP, .ptr = &temperatura, .tipo = T_F32, .periodo_ms = 500, .nombre = "temp" },
   ```
3. Añade la misma variable a [`config_telemetria_crc16.json`](../Core/Src/MsgUart/ProgramUartApp/TelegramApp/config_telemetria_crc16.json), con el mismo `id` y `tipo`,
   y abre ese archivo en el Visor.

Tipos: `T_BOOL`, `T_CHAR`, `T_U8`, `T_I8`, `T_U16`, `T_I16`, `T_U32`, `T_I32` y `T_F32`.

![Visor de telemetría](img/visor.png)

Así es cada trama:

![Trama de telemetría](img/trama.png)

El CRC es CRC-16/CCITT-FALSE y se calcula desde `N` hasta el final, con sus dos bytes a 0.

**Qué programa abrir.** Un puerto COM solo lo puede usar un programa a la vez. Con la telemetría activada usa el **Visor**, que
separa las tramas de los mensajes de texto y los enseña en su pestaña *Consola*. Sin telemetría, usa **MonitorUART**.

Esta parte es la misma que se publica en [telemetria_stm32](https://github.com/edujimser/telemetria_stm32). Su manual explica
todos los detalles.

## 10. La prueba TEST_TX

Envía `TEST_TX` desde el PC. Durante unos 45 segundos, el código se pone a prueba a sí mismo:

| Prueba | Qué hace |
|---|---|
| 1 | Envía un texto largo, de 199 caracteres. |
| 2 | Envía un texto vacío y un puntero `NULL`. |
| 3 | Envía caracteres de control. |
| 4 | Lanza 200 mensajes en 200 ms. |
| 5 | Envía sin parar durante 20 segundos. |
| 6 | Arranca y aborta el DMA 20 veces. |

Ha ido bien si al final aparece `TEST SUITE COMPLETED SUCCESSFULLY` y la placa sigue respondiendo.

- Mientras dura, `MSG_Send` no envía nada, para no mezclar mensajes.
- Las pruebas 1 y 3 anuncian un mensaje de error que hoy **no aparece**: la función de prueba, `MSG_Send_Test`, no filtra el
  largo ni los caracteres. `MSG_Send` sí lo hace.
- MonitorUART busca los mensajes de prueba con `[TST]`, y este código envía `[TES]`. Para verlos en su pestaña, cambia el filtro en
  *Terminales > Gestionar terminales*.

## 11. Ajustes

| Archivo | Constante | De fábrica | Qué es |
|---|---|---|---|
| `txUart_cfg.h` | `LONG_MAX_UART_TX` | 256 | Tamaño máximo de un mensaje. Con telemetría, como mucho 260. |
| `txUart_cfg.h` | `UART_STACK_SIZE_UART_TX` | 2048 | Stack de la tarea de envío, en bytes. |
| `txUart_cfg.h` | `UART_TX_MARGEN_MS` | 50 | Tiempo de más que se espera a que termine un envío. |
| `freertos.c` | `QUEUE_UART_TX_SIZE` | 15 | Mensajes que caben en la cola. Pon el mismo número en `UART_QUEUE_UART_TX_SIZE`, de `txUart_cfg.h`. |
| `RxUart.h` | `LONG_TYPE_TEXT_RX` | 128 | Buffer de recepción. Usa un múltiplo de 32. |
| `RxUart.h` | `STACK_SIZE_UART_RX` | 3072 | Stack de la tarea de recepción. Tus comandos se ejecutan en ella. |
| `freertos.c` | `STACK_SIZE_TELEGRAM_UART` | 1536 | Stack de la telemetría. Pon el mismo valor en `TELEM_STACK_SIZE`, de `txTeleGramUart_Cfg.h`. |
| `txTeleGramUart_Cfg.h` | `TELEM_PERIODO_BASE_MS` | 250 | Cada cuánto se revisa la tabla. Ninguna variable va más rápido. |

La prioridad de las tareas se cambia en `ThreadAttr_Uart_Tx` (`TxUart_Cfg.c`), `ThreadAttr_Uart_Rx` (`RxUart.c`) y
`ThreadAttr_TelegramUart` (`freertos.c`).

## 12. Ver el estado con el depurador

Añade `StatusUartMsg` a *Live Expressions*:

| Campo | Qué dice |
|---|---|
| `TX.Msg_TX_Ok` | Mensajes enviados bien. |
| `TX.Msg_TX_Timeout` | Envíos que no terminaron a tiempo. |
| `TX.Msg_TX_Error` | Envíos con error. |
| `TX.Msg_TX_Recovery` | Veces que se ha reiniciado la UART. |
| `Queue.Msg_Queue_Use_Max` | Lo más llena que ha estado la cola. |
| `Thread.Thread_Stack_Uart_TX_Free` | Bytes de stack que la tarea de envío nunca ha usado. |

Para la telemetría, mira `TelemCfg`.

## 13. Si algo no funciona

| Qué pasa | Qué revisar |
|---|---|
| No llega nada al PC | Los baudios del PC y de CubeMX, y que has pegado los bloques de `RTOS_QUEUES` y `RTOS_THREADS`. |
| Llegan símbolos raros | Los baudios. O la telemetría está activada y usas MonitorUART en vez del Visor. |
| Sale una línea en blanco tras cada mensaje | Es normal en MonitorUART: el código envía también el `'\0'` del final del texto. |
| `Msg_TX_Timeout` sube con cada mensaje | Falta `HAL_UART_TxCpltCallback` en `main.c`, o la interrupción de USART3 en CubeMX. |
| Envía pero no recibe | Los bloques de `usart.c` y `HAL_UARTEx_RxEventCallback` en `main.c`. |
| Recibía y ha dejado de hacerlo | Un error en la línea o un texto de más de 127 caracteres. Reinicia la placa. |
| `Msg_TX_Timeout` sube y no sale nada | El DMA no llega a la memoria. DMA1 no puede leer la DTCM (`0x20000000`): las variables y el heap de FreeRTOS deben estar en `RAM_D1`, `RAM_D2` o `RAM_D3`. |
| No arranca ninguna tarea | Poca memoria: sube `TOTAL_HEAP_SIZE`. |
| La UART falla desde el arranque | En `main.c`, `MX_DMA_Init()` tiene que ir antes que `MX_USART3_UART_Init()`. |

**Si no compila**

| Mensaje | Solución |
|---|---|
| `SPI_Flash_Memory/...: No such file or directory` | Borra las dos líneas de `RxUart.c` ([paso 3](#3-copiar-la-carpeta)). |
| `MsgUart/...: No such file or directory` | Falta copiar `Core/Inc/MsgUART`. En Linux, revisa las mayúsculas ([paso 3](#3-copiar-la-carpeta)). |
| `undefined reference to 'defaultTaskHandle'` | La tarea de CubeMX tiene otro nombre: llámala `defaultTask`. |
| `undefined reference to 'Uart1'` o `'ThreadId_Uart_Rx'` | Falta el bloque `Variables` de `freertos.c`. |
| `multiple definition of 'hdma_usart3_rx'` | Has añadido `USART3_RX` en CubeMX: quítalo de ahí. |
| `multiple definition of 'HAL_UART_TxCpltCallback'` | Tu proyecto ya la tenía: junta las dos en una. |
