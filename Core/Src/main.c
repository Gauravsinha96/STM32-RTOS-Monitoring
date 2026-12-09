/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "monitor_logic.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

typedef struct
{
    uint16_t adcChannel0;
    uint16_t adcChannel1;
    uint32_t timestamp;
} SensorData_t;
typedef enum
{
    SENSOR_HEALTH_INITIALIZING = 0,
    SENSOR_HEALTH_HEALTHY,
    SENSOR_HEALTH_DEGRADED,
    SENSOR_HEALTH_RECOVERING,
    SENSOR_HEALTH_FAULT
} SensorHealthState_t;

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

#define HW_FAULT_INJECTION_ENABLE  0U
#define HW_FAULT_INJECTION_DELAY_MS 5000U
#define ADC_DMA_COMPLETE_FLAG (1U << 0)
#define ADC_RECOVERY_TIMEOUT_THRESHOLD  3U
#define ADC_RECOVERY_MAX_ATTEMPTS       3U
#define SENSOR_MAX_SAMPLE_AGE_TICKS     100U

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

I2C_HandleTypeDef hi2c1;

TIM_HandleTypeDef htim3;

UART_HandleTypeDef huart1;

/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 128 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for SensorTask */
osThreadId_t SensorTaskHandle;
const osThreadAttr_t SensorTask_attributes = {
  .name = "SensorTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityAboveNormal,
};
/* Definitions for ProcessingTask */
osThreadId_t ProcessingTaskHandle;
const osThreadAttr_t ProcessingTask_attributes = {
  .name = "ProcessingTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityBelowNormal,
};
/* Definitions for CommunicationTa */
osThreadId_t CommunicationTaHandle;
const osThreadAttr_t CommunicationTa_attributes = {
  .name = "CommunicationTa",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityLow,
};
/* Definitions for SensorQueue */
osMessageQueueId_t SensorQueueHandle;
const osMessageQueueAttr_t SensorQueue_attributes = {
  .name = "SensorQueue"
};
/* Definitions for UARTMutex */
osMutexId_t UARTMutexHandle;
const osMutexAttr_t UARTMutex_attributes = {
  .name = "UARTMutex"
};
/* USER CODE BEGIN PV */
volatile uint32_t faultInjectionCount = 0U;
volatile uint32_t faultInjectionTick = 0U;
volatile uint32_t faultInjectionDmaBaseline = 0U;
volatile uint32_t latestSensorValue = 0;
volatile size_t freeHeap = 0;
volatile size_t minEverFreeHeap = 0;
volatile UBaseType_t defaultStack = 0;
volatile UBaseType_t sensorStack = 0;
volatile UBaseType_t processingStack = 0;
volatile UBaseType_t communicationStack = 0;
volatile uint32_t queueSendSuccess = 0;
volatile uint32_t queueDropCount = 0;
volatile uint32_t queueErrorCount = 0;
volatile uint32_t queueReceiveSuccess = 0;
volatile uint32_t queueReceiveError = 0;
volatile uint32_t uartTxSuccess = 0;
volatile uint32_t uartTxError = 0;
volatile uint32_t uartTxTimeout = 0;
volatile uint32_t uartMutexError = 0;
volatile uint16_t adcBuffer[2] = {0};
volatile uint16_t latestADCChannel0 = 0;
volatile uint16_t latestADCChannel1 = 0;
volatile uint32_t latestSensorTimestamp = 0;
volatile uint32_t adcDmaCompleteCount = 0;
volatile uint16_t adcSnapshot[2] = {0};
volatile uint32_t adcMissedSampleCount = 0;
volatile uint32_t adcFlagErrorCount = 0;
volatile uint32_t adcTimeoutCount = 0;
volatile uint32_t adcErrorCount = 0;
volatile uint32_t adcLastErrorCode = 0;
volatile uint32_t adcRecoveryAttemptCount = 0;
volatile uint32_t adcRecoverySuccessCount = 0;
volatile uint32_t adcRecoveryFailureCount = 0;
volatile uint32_t sensorFaultCleanupErrorCount = 0U;
volatile uint32_t adcConsecutiveTimeoutCount = 0;
volatile uint32_t staleSampleDropCount = 0U;
volatile uint8_t latestSampleAvailable = 0U;
volatile SensorHealthState_t sensorHealthState =
    SENSOR_HEALTH_INITIALIZING;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_I2C1_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_TIM3_Init(void);
void StartDefaultTask(void *argument);
void StartSensorTask(void *argument);
void StartProcessingTask(void *argument);
void StartCommunicationTask(void *argument);

/* USER CODE BEGIN PFP */

static uint8_t ADC_DMA_Recover(void);
static void Sensor_EnterFaultState(void);
static HAL_StatusTypeDef ADC_DMA_Reinitialize(void);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

static void Sensor_EnterFaultState(void)
{
    sensorHealthState = SENSOR_HEALTH_FAULT;

    /* Isolate ADC DMA interrupt delivery */
    HAL_NVIC_DisableIRQ(DMA1_Channel1_IRQn);

    /* Stop timer-triggered ADC conversions */
    if (HAL_TIM_Base_Stop(&htim3) != HAL_OK)
    {
        sensorFaultCleanupErrorCount++;
    }

    /* Stop ADC and DMA operation */
    if (HAL_ADC_Stop_DMA(&hadc1) != HAL_OK)
    {
        sensorFaultCleanupErrorCount++;
    }

    /* Clear pending DMA interrupt flags */
    __HAL_DMA_CLEAR_FLAG(
        &hdma_adc1,
        __HAL_DMA_GET_GI_FLAG_INDEX(&hdma_adc1)
    );

    HAL_NVIC_ClearPendingIRQ(DMA1_Channel1_IRQn);

    /* Clear pending task notification */
    uint32_t flags =
        osThreadFlagsClear(ADC_DMA_COMPLETE_FLAG);

    if ((flags & osFlagsError) != 0U)
    {
        sensorFaultCleanupErrorCount++;
    }

    /* Park only the failed sensor task */
    for (;;)
    {
        vTaskSuspend(NULL);
    }
}

static HAL_StatusTypeDef ADC_DMA_Reinitialize(void)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    /* Deinitialize ADC and associated MSP resources */
    adcMspDeInitStatus = HAL_ERROR;

    if ((HAL_ADC_DeInit(&hadc1) != HAL_OK) ||
        (adcMspDeInitStatus != HAL_OK))
    {
        return HAL_ERROR;
    }

    /* Ensure DMA peripheral clock is available */
    __HAL_RCC_DMA1_CLK_ENABLE();

    /* Restore ADC configuration */
    hadc1.Instance = ADC1;

    hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;

    hadc1.Init.ExternalTrigConv =
        ADC_EXTERNALTRIGCONV_T3_TRGO;

    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 2;

    /*
     * HAL_ADC_Init invokes HAL_ADC_MspInit
     * because ADC state is RESET after DeInit.
     */
    adcMspInitStatus = HAL_ERROR;

    if ((HAL_ADC_Init(&hadc1) != HAL_OK) ||
        (adcMspInitStatus != HAL_OK))
    {
        return HAL_ERROR;
    }

    /* Restore ADC channel 0 */
    sConfig.Channel = ADC_CHANNEL_0;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Restore ADC channel 1 */
    sConfig.Channel = ADC_CHANNEL_1;
    sConfig.Rank = ADC_REGULAR_RANK_2;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* Recalibrate ADC */
    if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
    {
        return HAL_ERROR;
    }

    return HAL_OK;
}

static uint8_t ADC_DMA_Recover(void)
{
    uint32_t baseline;
    uint32_t flags;

    /* Stop timer-triggered ADC conversions */
    if (HAL_TIM_Base_Stop(&htim3) != HAL_OK)
    {
        goto recovery_failed;
    }

    /* Prevent DMA interrupts during reinitialization */
    HAL_NVIC_DisableIRQ(DMA1_Channel1_IRQn);

    /* Stop existing ADC-DMA operation */
    (void)HAL_ADC_Stop_DMA(&hadc1);

    /* Fully restore ADC and DMA configuration */
    if (ADC_DMA_Reinitialize() != HAL_OK)
    {
        goto recovery_failed;
    }

    /* Clear stale DMA interrupt flags */
    __HAL_DMA_CLEAR_FLAG(
        &hdma_adc1,
        __HAL_DMA_GET_GI_FLAG_INDEX(&hdma_adc1)
    );

    HAL_NVIC_ClearPendingIRQ(DMA1_Channel1_IRQn);

    /* Clear stale RTOS notification */
    flags = osThreadFlagsClear(ADC_DMA_COMPLETE_FLAG);

    if ((flags & osFlagsError) != 0U)
    {
        goto recovery_failed;
    }

    /* Record completion counter before restart */
    baseline = adcDmaCompleteCount;

    /* Restart ADC-DMA */
    if (HAL_ADC_Start_DMA(
            &hadc1,
            (uint32_t *)adcBuffer,
            2U) != HAL_OK)
    {
        goto recovery_failed;
    }

    /* Independently verify DMA startup */
    if ((HAL_DMA_GetState(&hdma_adc1) != HAL_DMA_STATE_BUSY) ||
        ((hdma_adc1.Instance->CCR & DMA_CCR_EN) == 0U))
    {
        goto recovery_failed;
    }

    /* Configure required DMA interrupts */
    __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT);
    __HAL_DMA_ENABLE_IT(&hdma_adc1, DMA_IT_TC | DMA_IT_TE);

    /* Restore DMA interrupt delivery */
    HAL_NVIC_ClearPendingIRQ(DMA1_Channel1_IRQn);
    HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    /* Reset timer counter and update flag */
    __HAL_TIM_SET_COUNTER(&htim3, 0U);
    __HAL_TIM_CLEAR_FLAG(&htim3, TIM_FLAG_UPDATE);

    /* Restart ADC trigger generation */
    if (HAL_TIM_Base_Start(&htim3) != HAL_OK)
    {
        goto recovery_failed;
    }

    /* Verify a fresh DMA completion */
    flags = osThreadFlagsWait(
        ADC_DMA_COMPLETE_FLAG,
        osFlagsWaitAny | osFlagsNoClear,
        50U
    );

    if (((flags & osFlagsError) == 0U) &&
        ((flags & ADC_DMA_COMPLETE_FLAG) != 0U) &&
        (adcDmaCompleteCount != baseline) &&
        (HAL_ADC_GetError(&hadc1) == HAL_ADC_ERROR_NONE) &&
        (HAL_DMA_GetState(&hdma_adc1) == HAL_DMA_STATE_BUSY) &&
        ((hdma_adc1.Instance->CCR & DMA_CCR_EN) != 0U))
    {
        return 1U;
    }

recovery_failed:

    HAL_NVIC_DisableIRQ(DMA1_Channel1_IRQn);

    (void)HAL_TIM_Base_Stop(&htim3);
    (void)HAL_ADC_Stop_DMA(&hadc1);

    HAL_NVIC_ClearPendingIRQ(DMA1_Channel1_IRQn);

    (void)osThreadFlagsClear(ADC_DMA_COMPLETE_FLAG);

    return 0U;
}


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_USART1_UART_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */

  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
  {
      Error_Handler();
  }
  if (HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adcBuffer, 2) != HAL_OK)
  {
      Error_Handler();
  }

  __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT);
  __HAL_DMA_ENABLE_IT(&hdma_adc1, DMA_IT_TC | DMA_IT_TE);
  /* USER CODE END 2 */

  /* Init scheduler */
  osKernelInitialize();
  /* Create the mutex(es) */
  /* creation of UARTMutex */
  UARTMutexHandle = osMutexNew(&UARTMutex_attributes);

  /* USER CODE BEGIN RTOS_MUTEX */

  if (osKernelGetState() != osKernelReady)
  {
      Error_Handler();
  }

  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of SensorQueue */
  SensorQueueHandle = osMessageQueueNew (16, sizeof(SensorData_t), &SensorQueue_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of SensorTask */
  SensorTaskHandle = osThreadNew(StartSensorTask, NULL, &SensorTask_attributes);

  /* creation of ProcessingTask */
  ProcessingTaskHandle = osThreadNew(StartProcessingTask, NULL, &ProcessingTask_attributes);

  /* creation of CommunicationTa */
  CommunicationTaHandle = osThreadNew(StartCommunicationTask, NULL, &CommunicationTa_attributes);

  /* USER CODE BEGIN RTOS_THREADS */

  if ((defaultTaskHandle == NULL) ||
      (SensorTaskHandle == NULL) ||
      (ProcessingTaskHandle == NULL) ||
      (CommunicationTaHandle == NULL) ||
      (SensorQueueHandle == NULL) ||
      (UARTMutexHandle == NULL))
  {
      Error_Handler();
  }

  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */

  /* USER CODE END RTOS_EVENTS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  Error_Handler();

  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Common config
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ScanConvMode = ADC_SCAN_ENABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv = ADC_EXTERNALTRIGCONV_T3_TRGO;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 2;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_0;
  sConfig.Rank = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Regular Channel
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = ADC_REGULAR_RANK_2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  if (adcMspInitStatus != HAL_OK)
  {
      Error_Handler();
  }

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 7199;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 99;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel1_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel1_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel1_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  __HAL_RCC_GPIOB_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, GPIO_PIN_RESET);

  GPIO_InitTypeDef diagnosticGPIO = {0};

  diagnosticGPIO.Pin = GPIO_PIN_0;
  diagnosticGPIO.Mode = GPIO_MODE_OUTPUT_PP;
  diagnosticGPIO.Pull = GPIO_NOPULL;
  diagnosticGPIO.Speed = GPIO_SPEED_FREQ_LOW;

  HAL_GPIO_Init(GPIOB, &diagnosticGPIO);


  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void vApplicationStackOverflowHook(TaskHandle_t xTask,
                                   char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;

    __disable_irq();

    while (1)
    {
        /* Stack overflow detected */
    }
}

void vApplicationMallocFailedHook(void)
{
    __disable_irq();

    while (1)
    {
        /* Heap allocation failed */
    }
}
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        adcSnapshot[0] = adcBuffer[0];
        adcSnapshot[1] = adcBuffer[1];

        adcDmaCompleteCount++;
        HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);

        if (SensorTaskHandle != NULL)
        {
            uint32_t result = osThreadFlagsSet(
                SensorTaskHandle,
                ADC_DMA_COMPLETE_FLAG
            );

            if ((result & osFlagsError) != 0U)
            {
                adcFlagErrorCount++;
            }
        }
    }
}
void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        adcErrorCount++;
        adcLastErrorCode = HAL_ADC_GetError(hadc);
    }
}

/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN 5 */

  (void)argument;

#if HW_FAULT_INJECTION_ENABLE
  const uint32_t injectionStartTick = osKernelGetTickCount();
#endif

  for (;;)
  {
      freeHeap = xPortGetFreeHeapSize();

      minEverFreeHeap = xPortGetMinimumEverFreeHeapSize();

      defaultStack = uxTaskGetStackHighWaterMark(NULL);

      if (SensorTaskHandle != NULL)
          sensorStack = uxTaskGetStackHighWaterMark(
              (TaskHandle_t)SensorTaskHandle);

      if (ProcessingTaskHandle != NULL)
          processingStack = uxTaskGetStackHighWaterMark(
              (TaskHandle_t)ProcessingTaskHandle);

      if (CommunicationTaHandle != NULL)
          communicationStack = uxTaskGetStackHighWaterMark(
              (TaskHandle_t)CommunicationTaHandle);

#if HW_FAULT_INJECTION_ENABLE

      if ((faultInjectionCount == 0U) &&
          ((osKernelGetTickCount() - injectionStartTick) >=
           pdMS_TO_TICKS(HW_FAULT_INJECTION_DELAY_MS)))
      {
          taskENTER_CRITICAL();

          if ((sensorHealthState == SENSOR_HEALTH_HEALTHY) &&
              ((htim3.Instance->CR1 & TIM_CR1_CEN) != 0U))
          {
              faultInjectionTick = osKernelGetTickCount();

              faultInjectionDmaBaseline = adcDmaCompleteCount;

              /* Simulate unexpected timer stoppage */
              CLEAR_BIT(htim3.Instance->CR1, TIM_CR1_CEN);

              faultInjectionCount++;
          }

          taskEXIT_CRITICAL();
      }

#endif

      osDelay(1000);
  }

  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_StartSensorTask */
/**
* @brief Function implementing the SensorTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartSensorTask */
void StartSensorTask(void *argument)
{
  /* USER CODE BEGIN StartSensorTask */

	SensorData_t sensorData = {0};
	osStatus_t queueStatus;
	uint32_t lastDmaCount = 0;
	uint32_t currentDmaCount = 0;

	if (HAL_TIM_Base_Start(&htim3) != HAL_OK)
	{
	    Sensor_EnterFaultState();
	}

	for (;;)
	{
		uint32_t flags = osThreadFlagsWait(
		    ADC_DMA_COMPLETE_FLAG,
		    osFlagsWaitAny,
		    50U
		);

		MonitorAdcStatus_t adcStatus =
		    Monitor_ADC_ClassifyFlags(
		        flags,
		        osFlagsErrorTimeout,
		        osFlagsError
		    );

		if (adcStatus == MONITOR_ADC_TIMEOUT)
		{
		    adcTimeoutCount++;
		    adcConsecutiveTimeoutCount =
		        Monitor_Recovery_NextTimeout(
		            adcConsecutiveTimeoutCount
		        );
		    sensorHealthState = SENSOR_HEALTH_DEGRADED;

		    if (Monitor_Recovery_ShouldStart(
		            adcConsecutiveTimeoutCount,
		            ADC_RECOVERY_TIMEOUT_THRESHOLD) == 1U)
		    {
		        uint8_t recovered = 0U;

		        sensorHealthState = SENSOR_HEALTH_RECOVERING;

		        for (uint32_t attempt = 0U;
		             Monitor_Recovery_ShouldRetry(
		                 attempt,
		                 ADC_RECOVERY_MAX_ATTEMPTS) == 1U;
		             attempt++)
		        {
		            adcRecoveryAttemptCount++;

		            if (ADC_DMA_Recover() == 1U)
		            {
		                adcRecoverySuccessCount++;
		                adcConsecutiveTimeoutCount =
		                    Monitor_Recovery_ResetTimeout();

		                recovered = 1U;
		                break;
		            }

		            adcRecoveryFailureCount++;

		            if (Monitor_Recovery_ShouldRetry(
		                    attempt + 1U,
		                    ADC_RECOVERY_MAX_ATTEMPTS) == 1U)
		            {
		                osDelay(10U);
		            }
		        }

		        if (recovered == 0U)
		        {
		            Sensor_EnterFaultState();
		        }
		    }

		    continue;
		}

		if (adcStatus == MONITOR_ADC_FLAG_ERROR)
		{
		    taskENTER_CRITICAL();

		    adcFlagErrorCount++;

		    taskEXIT_CRITICAL();

		    Sensor_EnterFaultState();
		}

		taskENTER_CRITICAL();

		currentDmaCount = adcDmaCompleteCount;

		sensorData.adcChannel0 = adcSnapshot[0];
		sensorData.adcChannel1 = adcSnapshot[1];

		taskEXIT_CRITICAL();

		uint32_t dmaDelta =
		    Monitor_DMA_Delta(lastDmaCount, currentDmaCount);

		if (dmaDelta == 0U)
		{
		    continue;
		}

		adcConsecutiveTimeoutCount =
		    Monitor_Recovery_ResetTimeout();

		sensorHealthState = SENSOR_HEALTH_HEALTHY;

		adcMissedSampleCount +=
		    Monitor_DMA_MissedSamples(dmaDelta);

		lastDmaCount = currentDmaCount;

		sensorData.timestamp = osKernelGetTickCount();

	    queueStatus = osMessageQueuePut(
	        SensorQueueHandle,
	        &sensorData,
	        0,
	        0
	    );


	    MonitorQueueStatus_t queueResult =
	        Monitor_Queue_ClassifyStatus(
	            (int32_t)queueStatus,
	            (int32_t)osOK,
	            (int32_t)osErrorResource
	        );

	    if (queueResult == MONITOR_QUEUE_SUCCESS)
	    {
	        queueSendSuccess++;
	    }
	    else if (queueResult == MONITOR_QUEUE_FULL)
	    {
	        queueDropCount++;
	    }
	    else
	    {
	        queueErrorCount++;
	    }

	}

  /* USER CODE END StartSensorTask */
}

/* USER CODE BEGIN Header_StartProcessingTask */
/**
* @brief Function implementing the ProcessingTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartProcessingTask */
void StartProcessingTask(void *argument)
{
  /* USER CODE BEGIN StartProcessingTask */


	SensorData_t receivedData = {0};
	osStatus_t receiveStatus;

	for (;;)
	{
	    receiveStatus = osMessageQueueGet(
	        SensorQueueHandle,
	        &receivedData,
	        NULL,
	        osWaitForever
	    );

	    if (receiveStatus == osOK)
	    {
	        queueReceiveSuccess++;

	        uint32_t now = osKernelGetTickCount();

	        if (Monitor_Sample_IsFresh(
	                now,
	                receivedData.timestamp,
	                SENSOR_MAX_SAMPLE_AGE_TICKS) == 0U)
	        {
	            staleSampleDropCount++;
	            continue;
	        }

	        taskENTER_CRITICAL();

	        latestADCChannel0 = receivedData.adcChannel0;
	        latestADCChannel1 = receivedData.adcChannel1;
	        latestSensorTimestamp = receivedData.timestamp;

	        latestSensorValue = receivedData.adcChannel0;
	        latestSampleAvailable = 1U;

	        taskEXIT_CRITICAL();

	    }
	    else
	    {
	        queueReceiveError++;
	        osDelay(10);
	    }
	}


  /* USER CODE END StartProcessingTask */
}

/* USER CODE BEGIN Header_StartCommunicationTask */
/**
* @brief Function implementing the CommunicationTa thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartCommunicationTask */
void StartCommunicationTask(void *argument)
{
  /* USER CODE BEGIN StartCommunicationTask */

	static char txBuffer[256];
	  HAL_StatusTypeDef txStatus;

	  for (;;)
	  {

		  SensorData_t snapshot;

		  uint32_t dmaCountSnapshot;
		  uint32_t missedCountSnapshot;
		  uint32_t flagErrorSnapshot;
		  uint32_t timeoutSnapshot;
		  uint32_t adcErrorSnapshot;
		  uint32_t lastErrorSnapshot;
		  uint8_t sampleAvailableSnapshot;
		  uint32_t staleDropSnapshot;
		  uint32_t sampleAge;
		  const char *dataStatus;
		  const char *healthStatus;
		  SensorHealthState_t healthSnapshot;

		  taskENTER_CRITICAL();

		  snapshot.adcChannel0 = latestADCChannel0;
		  snapshot.adcChannel1 = latestADCChannel1;
		  snapshot.timestamp = latestSensorTimestamp;

		  dmaCountSnapshot = adcDmaCompleteCount;
		  missedCountSnapshot = adcMissedSampleCount;
		  flagErrorSnapshot = adcFlagErrorCount;
		  timeoutSnapshot = adcTimeoutCount;
		  adcErrorSnapshot = adcErrorCount;
		  lastErrorSnapshot = adcLastErrorCode;
		  sampleAvailableSnapshot = latestSampleAvailable;
		  staleDropSnapshot = staleSampleDropCount;
		  healthSnapshot = sensorHealthState;

		  taskEXIT_CRITICAL();

		  sampleAge = 0U;

		  if (sampleAvailableSnapshot == 0U)
		  {
		      dataStatus = "NO_DATA";
		  }
		  else
		  {
		      sampleAge = Monitor_Sample_Age(
		          osKernelGetTickCount(),
		          snapshot.timestamp
		      );

		      if (sampleAge <= SENSOR_MAX_SAMPLE_AGE_TICKS)
		      {
		          dataStatus = "FRESH";
		      }
		      else
		      {
		          dataStatus = "STALE";
		      }
		  }

		  switch (healthSnapshot)
		  {
		      case SENSOR_HEALTH_INITIALIZING:
		          healthStatus = "INITIALIZING";
		          break;

		      case SENSOR_HEALTH_HEALTHY:
		          healthStatus = "HEALTHY";
		          break;

		      case SENSOR_HEALTH_DEGRADED:
		          healthStatus = "DEGRADED";
		          break;

		      case SENSOR_HEALTH_RECOVERING:
		          healthStatus = "RECOVERING";
		          break;

		      case SENSOR_HEALTH_FAULT:
		          healthStatus = "FAULT";
		          break;

		      default:
		          healthStatus = "UNKNOWN";
		          break;
		  }

		  int len = Monitor_UART_Format(
		      txBuffer,
		      sizeof(txBuffer),
		      snapshot.adcChannel0,
		      snapshot.adcChannel1,
		      snapshot.timestamp,
		      dmaCountSnapshot,
		      missedCountSnapshot,
		      flagErrorSnapshot,
		      timeoutSnapshot,
		      adcErrorSnapshot,
		      lastErrorSnapshot,
		      sampleAge,
		      dataStatus,
		      healthStatus,
		      staleDropSnapshot
		  );


	      if (len > 0 && len < (int)sizeof(txBuffer))
	      {
	    	  if (osMutexAcquire(UARTMutexHandle,
	    	                     150U) == osOK)
	          {
	              txStatus = HAL_UART_Transmit(
	                  &huart1,
	                  (uint8_t *)txBuffer,
	                  (uint16_t)len,
	                  100
	              );

	              if (txStatus == HAL_OK)
	              {
	                  uartTxSuccess++;
	              }
	              else if (txStatus == HAL_TIMEOUT)
	              {
	                  uartTxTimeout++;
	              }
	              else
	              {
	                  uartTxError++;
	              }

	              if (osMutexRelease(UARTMutexHandle) != osOK)
	              {
	                  uartMutexError++;
	              }
	          }
	          else
	          {
	              uartMutexError++;
	          }
	      }

	      osDelay(1000);
	  }

  /* USER CODE END StartCommunicationTask */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM4 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM4)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
