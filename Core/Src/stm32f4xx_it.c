#include "stm32f4xx_hal.h"

/* External handles */
extern DMA_HandleTypeDef hdma_adc1;

/******************************************************************************/
/*            Cortex-M4 Processor Interruption and Exception Handlers        */
/******************************************************************************/

void NMI_Handler(void)
{
    while (1) {}
}

void HardFault_Handler(void)
{
    while (1) {}
}

void MemManage_Handler(void)
{
    while (1) {}
}

void BusFault_Handler(void)
{
    while (1) {}
}

void UsageFault_Handler(void)
{
    while (1) {}
}

void DebugMon_Handler(void) {}
void SysTick_Handler(void)
{
    HAL_IncTick();
}

/******************************************************************************/
/*                 Peripheral Interrupt Handlers                              */
/******************************************************************************/

/* DMA2 Stream0 → ADC1 */
void DMA2_Stream0_IRQHandler(void)
{
    HAL_DMA_IRQHandler(&hdma_adc1);
}
