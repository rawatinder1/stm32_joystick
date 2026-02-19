#include "stm32f4xx_hal.h"

/* ===== Peripheral Handles ===== */
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;
UART_HandleTypeDef huart2;

/* ===== CONFIG ===== */
#define FILTER_SHIFT   2
#define DEADZONE       20
#define SEND_PERIOD_MS 10

/* ===== GLOBALS ===== */
volatile uint16_t adc_buffer[2];

int32_t filtered_x = 0;
int32_t filtered_y = 0;

int16_t center_x = 0;
int16_t center_y = 0;

uint8_t tx_buffer[6];

/* ===== Function Prototypes ===== */
void SystemClock_Config(void);
void GPIO_Init(void);
void DMA_Init(void);
void ADC1_Init(void);
void USART2_Init(void);

/* ========================================================= */

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    GPIO_Init();
    DMA_Init();
    ADC1_Init();
    USART2_Init();

    HAL_ADC_Start_DMA(&hadc1, (uint32_t*)adc_buffer, 2);

    int32_t sum_x = 0;
    int32_t sum_y = 0;

    for(int i = 0; i < 1000; i++)
    {
        sum_x += adc_buffer[0];
        sum_y += adc_buffer[1];
        HAL_Delay(1);
    }

    center_x = sum_x / 1000;
    center_y = sum_y / 1000;

    filtered_x = center_x;
    filtered_y = center_y;

    uint32_t last_tx = HAL_GetTick();

    while (1)
    {
        /* IIR Filter */
        filtered_x += ((int32_t)adc_buffer[0] - filtered_x) >> FILTER_SHIFT;
        filtered_y += ((int32_t)adc_buffer[1] - filtered_y) >> FILTER_SHIFT;

        int16_t out_x = filtered_x - center_x;
        int16_t out_y = filtered_y - center_y;

        if (out_x > -DEADZONE && out_x < DEADZONE) out_x = 0;
        if (out_y > -DEADZONE && out_y < DEADZONE) out_y = 0;

        tx_buffer[0] = 0xAA;
        tx_buffer[1] = 0x55;

        tx_buffer[2] = (out_x & 0xFF) ;
        tx_buffer[3] = (out_x >> 8) & 0xFF;
        tx_buffer[4] = out_y & 0xFF;
        tx_buffer[5] = (out_y >> 8) & 0xFF;



        if (HAL_GetTick() - last_tx >= SEND_PERIOD_MS)
        {
        	HAL_UART_Transmit(&huart2, tx_buffer, 6, HAL_MAX_DELAY);
            last_tx = HAL_GetTick();
        }
    }
}

/* ========================================================= */
/* ================= CLOCK CONFIG ========================== */
/* ========================================================= */

void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_RCC_PWR_CLK_ENABLE();
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM = 8;
    RCC_OscInitStruct.PLL.PLLN = 84;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
    RCC_OscInitStruct.PLL.PLLQ = 4;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_SYSCLK |
                                  RCC_CLOCKTYPE_HCLK |
                                  RCC_CLOCKTYPE_PCLK1 |
                                  RCC_CLOCKTYPE_PCLK2;

    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}

/* ========================================================= */
/* ================= GPIO INIT ============================= */
/* ========================================================= */

void GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* PA0 & PA1 → ADC */
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* PA2 → USART2_TX */
    GPIO_InitStruct.Pin = GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* ========================================================= */
/* ================= DMA INIT ============================== */
/* ========================================================= */

void DMA_Init(void)
{
    __HAL_RCC_DMA2_CLK_ENABLE();

    hdma_adc1.Instance = DMA2_Stream0;
    hdma_adc1.Init.Channel = DMA_CHANNEL_0;
    hdma_adc1.Init.Direction = DMA_PERIPH_TO_MEMORY;
    hdma_adc1.Init.PeriphInc = DMA_PINC_DISABLE;
    hdma_adc1.Init.MemInc = DMA_MINC_ENABLE;
    hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD;
    hdma_adc1.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;
    hdma_adc1.Init.Mode = DMA_CIRCULAR;
    hdma_adc1.Init.Priority = DMA_PRIORITY_HIGH;
    hdma_adc1.Init.FIFOMode = DMA_FIFOMODE_DISABLE;

    HAL_DMA_Init(&hdma_adc1);

    __HAL_LINKDMA(&hadc1, DMA_Handle, hdma_adc1);
}

/* ========================================================= */
/* ================= ADC INIT ============================== */
/* ========================================================= */

void ADC1_Init(void)
{
    __HAL_RCC_ADC1_CLK_ENABLE();

    ADC_ChannelConfTypeDef sConfig = {0};

    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = ENABLE;
    hadc1.Init.ContinuousConvMode = ENABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 2;
    hadc1.Init.DMAContinuousRequests = ENABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;

    HAL_ADC_Init(&hadc1);

    sConfig.Channel = ADC_CHANNEL_0;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_144CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);

    sConfig.Channel = ADC_CHANNEL_1;
    sConfig.Rank = 2;
    HAL_ADC_ConfigChannel(&hadc1, &sConfig);
}

/* ========================================================= */
/* ================= UART INIT ============================= */
/* ========================================================= */

void USART2_Init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();

    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;

    HAL_UART_Init(&huart2);
}
