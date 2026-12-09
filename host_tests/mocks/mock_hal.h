#ifndef MOCK_HAL_H
#define MOCK_HAL_H

#include <stdint.h>
#include <stddef.h>

/* HAL status codes */

typedef enum
{
    HAL_OK = 0,
    HAL_ERROR = 1,
    HAL_BUSY = 2,
    HAL_TIMEOUT = 3
} HAL_StatusTypeDef;

/* Mock peripheral registers */

typedef struct
{
    uint32_t CCR;
} DMA_Channel_TypeDef;

typedef struct
{
    uint32_t CNT;
    uint32_t SR;
} TIM_TypeDef;

/* DMA states */

typedef enum
{
    HAL_DMA_STATE_RESET = 0,
    HAL_DMA_STATE_READY = 1,
    HAL_DMA_STATE_BUSY = 2,
    HAL_DMA_STATE_TIMEOUT = 3,
    HAL_DMA_STATE_ERROR = 4
} HAL_DMA_StateTypeDef;

/* DMA handle */

typedef struct
{
    DMA_Channel_TypeDef *Instance;
    HAL_DMA_StateTypeDef State;
} DMA_HandleTypeDef;

/* ADC configuration */

typedef struct
{
    uint32_t ScanConvMode;
    uint32_t ContinuousConvMode;
    uint32_t DiscontinuousConvMode;
    uint32_t ExternalTrigConv;
    uint32_t DataAlign;
    uint32_t NbrOfConversion;
} ADC_InitTypeDef;

typedef struct
{
    void *Instance;
    ADC_InitTypeDef Init;
    DMA_HandleTypeDef *DMA_Handle;
    uint32_t ErrorCode;
} ADC_HandleTypeDef;

typedef struct
{
    uint32_t Channel;
    uint32_t Rank;
    uint32_t SamplingTime;
} ADC_ChannelConfTypeDef;

/* Timer handle */

typedef struct
{
    TIM_TypeDef *Instance;
} TIM_HandleTypeDef;

/* Host-side symbolic constants */

#define ADC1 ((void *)(uintptr_t)1U)

#define ENABLE  1U
#define DISABLE 0U

#define ADC_SCAN_ENABLE          1U
#define ADC_EXTERNALTRIGCONV_T3_TRGO  4U
#define ADC_DATAALIGN_RIGHT      0U

#define ADC_CHANNEL_0            0U
#define ADC_CHANNEL_1            1U

#define ADC_REGULAR_RANK_1       1U
#define ADC_REGULAR_RANK_2       2U

#define ADC_SAMPLETIME_55CYCLES_5  5U

#define HAL_ADC_ERROR_NONE       0U

#define DMA_CCR_EN               (1U << 0)
#define DMA_IT_TC                (1U << 1)
#define DMA_IT_HT                (1U << 2)
#define DMA_IT_TE                (1U << 3)

#define TIM_FLAG_UPDATE          1U

#define DMA1_Channel1_IRQn       11

/* HAL function declarations */

HAL_StatusTypeDef HAL_ADC_Init(
    ADC_HandleTypeDef *hadc);

HAL_StatusTypeDef HAL_ADC_DeInit(
    ADC_HandleTypeDef *hadc);

HAL_StatusTypeDef HAL_ADC_ConfigChannel(
    ADC_HandleTypeDef *hadc,
    ADC_ChannelConfTypeDef *config);

HAL_StatusTypeDef HAL_ADCEx_Calibration_Start(
    ADC_HandleTypeDef *hadc);

HAL_StatusTypeDef HAL_ADC_Start_DMA(
    ADC_HandleTypeDef *hadc,
    uint32_t *buffer,
    uint32_t length);

HAL_StatusTypeDef HAL_ADC_Stop_DMA(
    ADC_HandleTypeDef *hadc);

uint32_t HAL_ADC_GetError(
    ADC_HandleTypeDef *hadc);

HAL_DMA_StateTypeDef HAL_DMA_GetState(
    DMA_HandleTypeDef *hdma);

HAL_StatusTypeDef HAL_TIM_Base_Start(
    TIM_HandleTypeDef *htim);

HAL_StatusTypeDef HAL_TIM_Base_Stop(
    TIM_HandleTypeDef *htim);

void HAL_NVIC_EnableIRQ(int irq);
void HAL_NVIC_DisableIRQ(int irq);
void HAL_NVIC_ClearPendingIRQ(int irq);

/* Mock peripheral operations */

void Mock_HAL_DMA_ClockEnable(void);

void Mock_HAL_DMA_ClearFlag(
    DMA_HandleTypeDef *hdma,
    uint32_t flag);

#define __HAL_RCC_DMA1_CLK_ENABLE() \
    Mock_HAL_DMA_ClockEnable()

#define __HAL_DMA_GET_GI_FLAG_INDEX(hdma) \
    (1U)

#define __HAL_DMA_CLEAR_FLAG(hdma, flag) \
    Mock_HAL_DMA_ClearFlag((hdma), (flag))

#define __HAL_DMA_DISABLE_IT(hdma, mask) \
    ((hdma)->Instance->CCR &= ~(mask))

#define __HAL_DMA_ENABLE_IT(hdma, mask) \
    ((hdma)->Instance->CCR |= (mask))

#define __HAL_TIM_SET_COUNTER(htim, value) \
    ((htim)->Instance->CNT = (value))

#define __HAL_TIM_CLEAR_FLAG(htim, flag) \
    ((htim)->Instance->SR &= ~(flag))

#endif
