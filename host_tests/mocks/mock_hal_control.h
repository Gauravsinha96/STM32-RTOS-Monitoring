#ifndef MOCK_HAL_CONTROL_H
#define MOCK_HAL_CONTROL_H

#include "mock_hal.h"

typedef struct
{
    HAL_StatusTypeDef adc_init;
    HAL_StatusTypeDef adc_deinit;
    HAL_StatusTypeDef msp_init;
    HAL_StatusTypeDef msp_deinit;
    HAL_StatusTypeDef channel_0;
    HAL_StatusTypeDef channel_1;
    HAL_StatusTypeDef calibration;
    HAL_StatusTypeDef dma_start;
    HAL_StatusTypeDef dma_stop;
    HAL_StatusTypeDef timer_start;
    HAL_StatusTypeDef timer_stop;

    HAL_DMA_StateTypeDef dma_start_state;

    uint8_t dma_enable_on_start;
    uint8_t irq_enabled;
    uint8_t timer_running;
    uint8_t dma_clock_enabled;

    uint32_t adc_init_calls;
    uint32_t adc_deinit_calls;
    uint32_t channel_config_calls;
    uint32_t calibration_calls;
    uint32_t dma_start_calls;
    uint32_t dma_stop_calls;
    uint32_t timer_start_calls;
    uint32_t timer_stop_calls;
    uint32_t irq_enable_calls;
    uint32_t irq_disable_calls;
    uint32_t irq_clear_calls;
    uint32_t dma_clear_calls;

} MockHALControl;

extern MockHALControl mock_hal;

extern volatile HAL_StatusTypeDef adcMspInitStatus;
extern volatile HAL_StatusTypeDef adcMspDeInitStatus;

void Mock_HAL_Reset(void);

#endif
