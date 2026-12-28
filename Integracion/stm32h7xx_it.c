// Fragmentos copiados de stm32h7xx_it.c (configSTM32_Nucleo-H753ZI).
// Este archivo no se compila: copia cada bloque en el stm32h7xx_it.c de tu proyecto.
// Snippets to paste into your own stm32h7xx_it.c. This file is not meant to be compiled.


// =====> USER CODE BEGIN EV
extern DMA_HandleTypeDef hdma_usart3_rx;


// =====> USER CODE BEGIN 1
void DMA1_Stream1_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream1_IRQn 0 */

  /* USER CODE END DMA1_Stream1_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart3_rx);
  /* USER CODE BEGIN DMA1_Stream1_IRQn 1 */

  /* USER CODE END DMA1_Stream1_IRQn 1 */
}
