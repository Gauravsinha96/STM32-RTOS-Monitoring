#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <setjmp.h>

#include "mock_hal_control.h"
#include "mock_rtos.h"

/* Production dependencies */

typedef enum
{
    SENSOR_HEALTH_INITIALIZING = 0,
    SENSOR_HEALTH_HEALTHY,
    SENSOR_HEALTH_DEGRADED,
    SENSOR_HEALTH_RECOVERING,
    SENSOR_HEALTH_FAULT
} SensorHealthState_t;

#define ADC_DMA_COMPLETE_FLAG (1U << 0)

/* Simulated peripheral registers */

static DMA_Channel_TypeDef dma_registers;
static TIM_TypeDef timer_registers;

/* Production-compatible handles */

static DMA_HandleTypeDef hdma_adc1;
static ADC_HandleTypeDef hadc1;
static TIM_HandleTypeDef htim3;

/* Production-compatible shared variables */

_Alignas(uint32_t) static uint16_t adcBuffer[2];

static volatile uint32_t adcDmaCompleteCount;
static volatile uint32_t sensorFaultCleanupErrorCount;

static volatile SensorHealthState_t sensorHealthState;

/* Include verified production functions */

#include "production_recovery.inc"

/* Test statistics */

static unsigned int tests_passed;
static unsigned int tests_failed;

static void Check(int condition, const char *name)
{
    if (condition)
    {
        tests_passed++;
        printf("[PASS] %s\n", name);
    }
    else
    {
        tests_failed++;
        printf("[FAIL] %s\n", name);
    }
}

/* Reset simulated hardware and RTOS */

static void ResetFixture(void)
{
    Mock_HAL_Reset();
    Mock_RTOS_Reset();

    dma_registers = (DMA_Channel_TypeDef){0};
    timer_registers = (TIM_TypeDef){0};

    hdma_adc1 = (DMA_HandleTypeDef){0};
    hadc1 = (ADC_HandleTypeDef){0};
    htim3 = (TIM_HandleTypeDef){0};

    hdma_adc1.Instance = &dma_registers;
    hdma_adc1.State = HAL_DMA_STATE_READY;

    hadc1.Instance = ADC1;
    hadc1.DMA_Handle = &hdma_adc1;

    htim3.Instance = &timer_registers;

    adcBuffer[0] = 0U;
    adcBuffer[1] = 0U;

    adcDmaCompleteCount = 0U;
    sensorFaultCleanupErrorCount = 0U;

    sensorHealthState = SENSOR_HEALTH_HEALTHY;
}

/* Simulate a fresh DMA completion */

static void SimulateDMACompletion(void)
{
    if ((mock_hal.timer_running != 0U) &&
        (mock_hal.irq_enabled != 0U) &&
        (hdma_adc1.State == HAL_DMA_STATE_BUSY) &&
        ((dma_registers.CCR & DMA_CCR_EN) != 0U))
    {
        adcDmaCompleteCount++;

        mock_rtos.pending_flags |=
            ADC_DMA_COMPLETE_FLAG;
    }
}

/* Test 1: ADC DMA reinitialization */

static void TestReinitialization(void)
{
    ResetFixture();

    Check(
        ADC_DMA_Reinitialize() == HAL_OK,
        "ADC DMA reinitialization succeeds"
    );

    Check(
        mock_hal.adc_deinit_calls == 1U &&
        mock_hal.adc_init_calls == 1U,
        "ADC deinit and init executed"
    );

    Check(
        mock_hal.channel_config_calls == 2U,
        "Both ADC channels configured"
    );

    Check(
        mock_hal.calibration_calls == 1U,
        "ADC calibration executed"
    );

    Check(
        mock_hal.dma_clock_enabled == 1U,
        "DMA clock enabled"
    );
}

/* Test 2: Successful recovery */

static void TestSuccessfulRecovery(void)
{
    ResetFixture();

    mock_rtos.wait_hook = SimulateDMACompletion;

    Check(
        ADC_DMA_Recover() == 1U,
        "Production recovery succeeds"
    );

    Check(
        adcDmaCompleteCount == 1U,
        "Fresh DMA completion observed"
    );

    Check(
        mock_hal.timer_running == 1U,
        "Timer running after recovery"
    );

    Check(
        mock_hal.irq_enabled == 1U,
        "DMA IRQ enabled after recovery"
    );

    Check(
        hdma_adc1.State == HAL_DMA_STATE_BUSY &&
        (dma_registers.CCR & DMA_CCR_EN) != 0U,
        "DMA active after recovery"
    );

    Check(
        (dma_registers.CCR & DMA_IT_HT) == 0U &&
        (dma_registers.CCR & DMA_IT_TC) != 0U &&
        (dma_registers.CCR & DMA_IT_TE) != 0U,
        "DMA interrupt configuration restored"
    );

    Check(
        mock_rtos.last_wait_timeout == 50U &&
        mock_rtos.last_wait_flags ==
            ADC_DMA_COMPLETE_FLAG &&
        mock_rtos.last_wait_options ==
            (osFlagsWaitAny | osFlagsNoClear),
        "Recovery verification wait configured"
    );

    Check(
        (mock_rtos.pending_flags &
         ADC_DMA_COMPLETE_FLAG) != 0U,
        "Completion flag preserved"
    );
}

/* Test 3: Missing DMA completion */

static void TestRecoveryTimeout(void)
{
    ResetFixture();

    Check(
        ADC_DMA_Recover() == 0U,
        "Recovery rejects missing completion"
    );

    Check(
        mock_hal.timer_running == 0U,
        "Timer stopped after failed recovery"
    );

    Check(
        mock_hal.irq_enabled == 0U,
        "DMA IRQ disabled after failed recovery"
    );

    Check(
        (dma_registers.CCR & DMA_CCR_EN) == 0U,
        "DMA disabled after failed recovery"
    );
}

/* Test 4: Fault containment */

static void TestFaultContainment(void)
{
    jmp_buf suspend_target;

    ResetFixture();

    mock_hal.timer_running = 1U;
    mock_hal.irq_enabled = 1U;

    hdma_adc1.State = HAL_DMA_STATE_BUSY;
    dma_registers.CCR = DMA_CCR_EN;

    mock_rtos.pending_flags = ADC_DMA_COMPLETE_FLAG;
    mock_rtos.suspend_target = &suspend_target;

    if (setjmp(suspend_target) == 0)
    {
        Sensor_EnterFaultState();

        Check(0, "Fault containment unexpectedly returned");
    }

    mock_rtos.suspend_target = NULL;

    Check(
        sensorHealthState == SENSOR_HEALTH_FAULT,
        "Sensor enters FAULT state"
    );

    Check(
        mock_rtos.task_suspended == 1U &&
        mock_rtos.suspend_calls == 1U,
        "Sensor task suspension intercepted"
    );

    Check(
        mock_hal.timer_running == 0U,
        "Fault containment stops timer"
    );

    Check(
        mock_hal.irq_enabled == 0U,
        "Fault containment disables DMA IRQ"
    );

    Check(
        (dma_registers.CCR & DMA_CCR_EN) == 0U,
        "Fault containment disables DMA"
    );

    Check(
        mock_rtos.pending_flags == 0U,
        "Fault containment clears notification"
    );

    Check(
        sensorFaultCleanupErrorCount == 0U,
        "No fault cleanup errors"
    );
}

int main(void)
{
    printf("===== PRODUCTION RECOVERY INTEGRATION =====\n");

    TestReinitialization();
    TestSuccessfulRecovery();
    TestRecoveryTimeout();
    TestFaultContainment();

    printf("\n===== INTEGRATION SUMMARY =====\n");

    printf("Total  : %u\n",
           tests_passed + tests_failed);

    printf("Passed : %u\n", tests_passed);
    printf("Failed : %u\n", tests_failed);

    return tests_failed == 0U
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
