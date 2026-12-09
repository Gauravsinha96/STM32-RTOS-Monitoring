#include "mock_hal_control.h"
#include <string.h>

MockHALControl mock_hal;

volatile HAL_StatusTypeDef adcMspInitStatus = HAL_OK;
volatile HAL_StatusTypeDef adcMspDeInitStatus = HAL_OK;

void Mock_HAL_Reset(void)
{
    memset(&mock_hal, 0, sizeof(mock_hal));

    mock_hal.dma_start_state = HAL_DMA_STATE_BUSY;
    mock_hal.dma_enable_on_start = 1U;

    adcMspInitStatus = HAL_OK;
    adcMspDeInitStatus = HAL_OK;
}

HAL_StatusTypeDef HAL_ADC_Init(
    ADC_HandleTypeDef *hadc)
{
    mock_hal.adc_init_calls++;

    adcMspInitStatus = mock_hal.msp_init;

    if (mock_hal.adc_init == HAL_OK)
    {
        hadc->ErrorCode = HAL_ADC_ERROR_NONE;
    }

    return mock_hal.adc_init;
}

HAL_StatusTypeDef HAL_ADC_DeInit(
    ADC_HandleTypeDef *hadc)
{
    mock_hal.adc_deinit_calls++;

    adcMspDeInitStatus = mock_hal.msp_deinit;

    if ((mock_hal.adc_deinit == HAL_OK) &&
        (mock_hal.msp_deinit == HAL_OK) &&
        (hadc->DMA_Handle != NULL))
    {
        hadc->DMA_Handle->State = HAL_DMA_STATE_RESET;

        hadc->DMA_Handle->Instance->CCR = 0U;
    }

    return mock_hal.adc_deinit;
}

HAL_StatusTypeDef HAL_ADC_ConfigChannel(
    ADC_HandleTypeDef *hadc,
    ADC_ChannelConfTypeDef *config)
{
    (void)hadc;

    mock_hal.channel_config_calls++;

    if (config->Channel == ADC_CHANNEL_0)
    {
        return mock_hal.channel_0;
    }

    if (config->Channel == ADC_CHANNEL_1)
    {
        return mock_hal.channel_1;
    }

    return HAL_ERROR;
}

HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(
    ADC_HandleTypeDef *hadc)
{
    (void)hadc;

    mock_hal.calibration_calls++;

    return mock_hal.calibration;
}

HAL_StatusTypeDef HAL_ADC_Start_DMA(
    ADC_HandleTypeDef *hadc,
    uint32_t *buffer,
    uint32_t length)
{
    mock_hal.dma_start_calls++;

    if ((buffer == NULL) ||
        (length != 2U) ||
        (hadc->DMA_Handle == NULL))
    {
        return HAL_ERROR;
    }

    if (mock_hal.dma_start != HAL_OK)
    {
        return mock_hal.dma_start;
    }

    hadc->DMA_Handle->State =
        mock_hal.dma_start_state;

    if (mock_hal.dma_enable_on_start != 0U)
    {
        hadc->DMA_Handle->Instance->CCR |= DMA_CCR_EN;
    }
    else
    {
        hadc->DMA_Handle->Instance->CCR &= ~DMA_CCR_EN;
    }

    return HAL_OK;
}

HAL_StatusTypeDef HAL_ADC_Stop_DMA(
    ADC_HandleTypeDef *hadc)
{
    mock_hal.dma_stop_calls++;

    if (mock_hal.dma_stop != HAL_OK)
    {
        return mock_hal.dma_stop;
    }

    if (hadc->DMA_Handle == NULL)
    {
        return HAL_ERROR;
    }

    hadc->DMA_Handle->State = HAL_DMA_STATE_READY;

    hadc->DMA_Handle->Instance->CCR &= ~DMA_CCR_EN;

    return HAL_OK;
}

uint32_t HAL_ADC_GetError(
    ADC_HandleTypeDef *hadc)
{
    return hadc->ErrorCode;
}

HAL_DMA_StateTypeDef HAL_DMA_GetState(
    DMA_HandleTypeDef *hdma)
{
    return hdma->State;
}

HAL_StatusTypeDef HAL_TIM_Base_Start(
    TIM_HandleTypeDef *htim)
{
    (void)htim;

    mock_hal.timer_start_calls++;

    if (mock_hal.timer_start == HAL_OK)
    {
        mock_hal.timer_running = 1U;
    }

    return mock_hal.timer_start;
}

HAL_StatusTypeDef HAL_TIM_Base_Stop(
    TIM_HandleTypeDef *htim)
{
    (void)htim;

    mock_hal.timer_stop_calls++;

    if (mock_hal.timer_stop == HAL_OK)
    {
        mock_hal.timer_running = 0U;
    }

    return mock_hal.timer_stop;
}

void HAL_NVIC_EnableIRQ(int irq)
{
    if (irq == DMA1_Channel1_IRQn)
    {
        mock_hal.irq_enable_calls++;
        mock_hal.irq_enabled = 1U;
    }
}

void HAL_NVIC_DisableIRQ(int irq)
{
    if (irq == DMA1_Channel1_IRQn)
    {
        mock_hal.irq_disable_calls++;
        mock_hal.irq_enabled = 0U;
    }
}

void HAL_NVIC_ClearPendingIRQ(int irq)
{
    if (irq == DMA1_Channel1_IRQn)
    {
        mock_hal.irq_clear_calls++;
    }
}

void Mock_HAL_DMA_ClockEnable(void)
{
    mock_hal.dma_clock_enabled = 1U;
}

void Mock_HAL_DMA_ClearFlag(
    DMA_HandleTypeDef *hdma,
    uint32_t flag)
{
    (void)hdma;
    (void)flag;

    mock_hal.dma_clear_calls++;
}
