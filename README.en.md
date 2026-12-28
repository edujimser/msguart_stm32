# MsgUart: UART with DMA and FreeRTOS for STM32H7

[Español](README.md) | **English**

A C library to send messages, receive commands and stream telemetry over **a single UART**, without your tasks waiting for
the serial port.

![How messages travel](docs/img/arquitectura.en.png)

## What it does

- **Sends** text messages with a prefix (`[GEN]`, `[ERR]`, `[WEB]`...) through a queue and DMA.
- **Receives** commands over DMA and runs whatever you wrote for each one in `RxUart.c`.
- **Streams telemetry**: your variables, each at its own pace, with a counter and a CRC16. Optional.
- **Restarts the UART** if transmission gets stuck in an error state.
- **Keeps count** of sent, lost and failed messages, and of the stack it uses.
- Includes a **self-test** you start from the PC with the `TEST_TX` command.

## What you need

- An STM32H7 with ST's HAL. The reference board is the **NUCLEO-H753ZI**, with STM32CubeIDE. Other families are untested.
- **FreeRTOS with CMSIS-RTOS2** (`CMSIS_V2` in CubeMX).
- **USART3 with DMA** on TX and RX. For another UART, see the [manual](docs/MANUAL.en.md#6-use-another-uart).

## Quick install

1. In CubeMX, set up USART3, its TX DMA and FreeRTOS ([step by step](docs/MANUAL.en.md#2-set-up-the-project-in-cubemx)).
2. Download this repository (*Code > Download ZIP*) and copy **the contents of `Core`** into your project's `Core`.
3. In `RxUart.c`, delete these two lines, which belong to another module:
   ```c
   #include "SPI_Flash_Memory/SPI_Flash_Memory.h"
   #include "SPI_Flash_Memory/SPI_Flash_Sections/SPI_flash_section_log_monitor/SPI_Flash_Logs_Monitor.h"
   ```
4. Paste the blocks from the [`Integracion`](Integracion) folder into your files. Each block says which `USER CODE` section it goes in:

| File | What you paste |
|---|---|
| [`main.c`](Integracion/main.c) | The transmit and receive callbacks |
| [`freertos.c`](Integracion/freertos.c) | The queues and tasks |
| [`usart.c`](Integracion/usart.c) | The receive DMA |
| [`stm32h7xx_it.c`](Integracion/stm32h7xx_it.c) | The interrupt for that DMA |

The [manual](docs/MANUAL.en.md#4-paste-the-blocks) shows each one.

## Sending

From any task:

```c
MSG_Send(MSG_GENERAL, "Hello\r\n", Uart1);      // [GEN] Hello
MSG_Send(MSG_ERROR,   "No sensor\r\n", Uart1);  // [ERR] No sensor
```

## Receiving

In `RxUart.c`, add one `else if` per command:

```c
        	if (strncmp((char *)processingBuffer, "TEST_TX", 7) == 0) {
        		Test_TX(Uart1, true);
        	}
        	else if (strncmp((char *)processingBuffer, "LED_ON", 6) == 0) {
        		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_SET);
        		MSG_Send(MSG_GENERAL,"LED on\r\n", Uart1);
        	}
```

This is what it looks like on the PC:

![MonitorUART showing the library's messages](docs/img/monitor.png)

*MonitorUART connected to this code, running here on a simulated board. The example messages are in Spanish.*

## PC programs

| Program | What for | Download |
|---|---|---|
| **MonitorUART** | Read the messages, split by type, and send commands. | [Latest release](https://github.com/edujimser/MonitorUart/releases/latest) |
| **Telemetry viewer** (Visor) | See your variables as plots. | [Latest release](https://github.com/edujimser/visor_telemetria/releases/latest) |

Both have their interface in Spanish. The viewer needs to know which variables you send: use
[`config_telemetria_crc16.json`](Core/Src/MsgUart/ProgramUartApp/TelegramApp/config_telemetria_crc16.json), which already matches the ones in the example.

![Telemetry viewer](docs/img/visor.png)

## Which files you edit

![Library files](docs/img/carpetas.en.png)

📖 **The [Manual](docs/MANUAL.en.md) explains every step**, the settings and what to check if something doesn't work.

## License

[MIT](LICENSE)
