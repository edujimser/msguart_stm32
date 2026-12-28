# MsgUart: UART con DMA y FreeRTOS para STM32H7

**Español** | [English](README.en.md)

Librería en C para enviar mensajes, recibir comandos y mandar telemetría por **una sola UART**, sin que tus tareas esperen
al puerto serie.

![Cómo viajan los mensajes](docs/img/arquitectura.png)

## Qué hace

- **Envía** mensajes de texto con prefijo (`[GEN]`, `[ERR]`, `[WEB]`...) a través de una cola y del DMA.
- **Recibe** comandos por DMA y ejecuta lo que hayas puesto para cada uno en `RxUart.c`.
- **Manda telemetría**: tus variables, cada una a su ritmo, con contador y CRC16. Es opcional.
- **Reinicia la UART** si el envío se queda en un estado de error.
- **Lleva la cuenta** de mensajes enviados, perdidos y con error, y del stack que usa.
- Incluye una **prueba** que se lanza desde el PC con el comando `TEST_TX`.

## Qué hace falta

- Un STM32H7 con la HAL de ST. La placa de referencia es la **NUCLEO-H753ZI**, con STM32CubeIDE. No se ha probado en otras familias.
- **FreeRTOS con CMSIS-RTOS2** (`CMSIS_V2` en CubeMX).
- **USART3 con DMA** en TX y en RX. Para otra UART, mira el [manual](docs/MANUAL.md#6-usar-otra-uart).

## Instalación rápida

1. En CubeMX, configura USART3, su DMA de TX y FreeRTOS ([paso a paso](docs/MANUAL.md#2-preparar-el-proyecto-en-cubemx)).
2. Descarga este repositorio (*Code > Download ZIP*) y copia **el contenido de `Core`** dentro del `Core` de tu proyecto.
3. En `RxUart.c`, borra estas dos líneas, que son de otro módulo:
   ```c
   #include "SPI_Flash_Memory/SPI_Flash_Memory.h"
   #include "SPI_Flash_Memory/SPI_Flash_Sections/SPI_flash_section_log_monitor/SPI_Flash_Logs_Monitor.h"
   ```
4. Pega los bloques de la carpeta [`Integracion`](Integracion) en tus archivos. Cada bloque dice en qué `USER CODE` va:

| Archivo | Qué se pega |
|---|---|
| [`main.c`](Integracion/main.c) | Las callbacks de envío y recepción |
| [`freertos.c`](Integracion/freertos.c) | Las colas y las tareas |
| [`usart.c`](Integracion/usart.c) | El DMA de recepción |
| [`stm32h7xx_it.c`](Integracion/stm32h7xx_it.c) | La interrupción de ese DMA |

El [manual](docs/MANUAL.md#4-pegar-los-bloques) muestra cada uno.

## Enviar

Desde cualquier tarea:

```c
MSG_Send(MSG_GENERAL, "Hola\r\n", Uart1);        // [GEN] Hola
MSG_Send(MSG_ERROR,   "Sin sensor\r\n", Uart1);  // [ERR] Sin sensor
```

## Recibir

En `RxUart.c`, añade un `else if` por cada comando:

```c
        	if (strncmp((char *)processingBuffer, "TEST_TX", 7) == 0) {
        		Test_TX(Uart1, true);
        	}
        	else if (strncmp((char *)processingBuffer, "LED_ON", 6) == 0) {
        		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
        		MSG_Send(MSG_GENERAL,"LED encendido\r\n", Uart1);
        	}
```

Y así se ve desde el PC:

![MonitorUART con los mensajes de la librería](docs/img/monitor.png)

*MonitorUART conectado a este código, que aquí se ejecuta en una placa simulada.*

## Programas para el PC

| Programa | Para qué | Descarga |
|---|---|---|
| **MonitorUART** | Leer los mensajes, separados por tipo, y enviar comandos. | [Última versión](https://github.com/edujimser/MonitorUart/releases/latest) |
| **Visor de telemetría** | Ver tus variables en gráficas. | [Última versión](https://github.com/edujimser/visor_telemetria/releases/latest) |

El Visor necesita saber qué variables envías: usa [`config_telemetria_crc16.json`](Core/Src/MsgUart/ProgramUartApp/TelegramApp/config_telemetria_crc16.json), que ya
corresponde a las del ejemplo.

![Visor de telemetría](docs/img/visor.png)

## Qué archivos se tocan

![Archivos de la librería](docs/img/carpetas.png)

📖 **El [Manual](docs/MANUAL.md) explica cada paso**, los ajustes y qué mirar si algo no funciona.

## Licencia

[MIT](LICENSE)
