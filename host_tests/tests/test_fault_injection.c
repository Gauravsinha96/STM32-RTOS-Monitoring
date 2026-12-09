#define main IntegrationTestMain
#include "test_recovery_integration.c"
#undef main

/* Common recovery failure assertions */

static void VerifyRecoveryFailure(
    const char *name)
{
    printf("\n===== %s =====\n", name);

    Check(
        ADC_DMA_Recover() == 0U,
        "Recovery correctly rejects failure"
    );

    Check(
        mock_hal.irq_enabled == 0U,
        "DMA interrupt isolated"
    );

    Check(
        mock_hal.timer_running == 0U,
        "Timer remains stopped"
    );

    Check(
        (dma_registers.CCR & DMA_CCR_EN) == 0U,
        "DMA remains disabled"
    );
}

/* Notification without fresh completion */

static void SimulateStaleCompletion(void)
{
    mock_rtos.pending_flags |=
        ADC_DMA_COMPLETE_FLAG;
}

/* Fresh completion with ADC error */

static void SimulateADCError(void)
{
    SimulateDMACompletion();

    hadc1.ErrorCode = 1U;
}

/* Fault cleanup error verification */

static void TestCleanupFailure(void)
{
    jmp_buf suspend_target;

    ResetFixture();

    mock_hal.timer_running = 1U;
    mock_hal.irq_enabled = 1U;

    hdma_adc1.State = HAL_DMA_STATE_BUSY;
    dma_registers.CCR = DMA_CCR_EN;

    mock_hal.timer_stop = HAL_ERROR;
    mock_hal.dma_stop = HAL_ERROR;

    mock_rtos.clear_error =
        osFlagsErrorResource;

    mock_rtos.suspend_target =
        &suspend_target;

    printf("\n===== FI-17 Cleanup failures =====\n");

    if (setjmp(suspend_target) == 0)
    {
        Sensor_EnterFaultState();

        Check(
            0,
            "Fault containment unexpectedly returned"
        );
    }

    mock_rtos.suspend_target = NULL;

    Check(
        sensorHealthState == SENSOR_HEALTH_FAULT,
        "FAULT state maintained"
    );

    Check(
        sensorFaultCleanupErrorCount == 3U,
        "All three cleanup failures recorded"
    );

    Check(
        mock_hal.irq_enabled == 0U,
        "DMA interrupt isolated despite failures"
    );

    Check(
        mock_rtos.task_suspended == 1U,
        "Sensor task suspended despite failures"
    );

    Check(
        mock_hal.timer_stop_calls == 1U &&
        mock_hal.dma_stop_calls == 1U &&
        mock_rtos.clear_calls == 1U,
        "All cleanup operations attempted"
    );

    Check(
        mock_hal.timer_running == 1U &&
        (dma_registers.CCR & DMA_CCR_EN) != 0U,
        "Failed shutdown remains observable"
    );
}

int main(void)
{
    printf("===== COMPREHENSIVE FAULT INJECTION =====\n");

    ResetFixture();
    mock_hal.adc_deinit = HAL_ERROR;
    VerifyRecoveryFailure("FI-01 ADC deinit failure");

    ResetFixture();
    mock_hal.msp_deinit = HAL_ERROR;
    VerifyRecoveryFailure("FI-02 MSP deinit failure");

    ResetFixture();
    mock_hal.adc_init = HAL_ERROR;
    VerifyRecoveryFailure("FI-03 ADC init failure");

    ResetFixture();
    mock_hal.msp_init = HAL_ERROR;
    VerifyRecoveryFailure("FI-04 MSP init failure");

    ResetFixture();
    mock_hal.channel_0 = HAL_ERROR;
    VerifyRecoveryFailure("FI-05 Channel 0 failure");

    ResetFixture();
    mock_hal.channel_1 = HAL_ERROR;
    VerifyRecoveryFailure("FI-06 Channel 1 failure");

    ResetFixture();
    mock_hal.calibration = HAL_ERROR;
    VerifyRecoveryFailure("FI-07 Calibration failure");

    ResetFixture();
    mock_hal.dma_start = HAL_ERROR;
    VerifyRecoveryFailure("FI-08 DMA startup failure");

    ResetFixture();
    mock_hal.dma_start_state = HAL_DMA_STATE_READY;
    VerifyRecoveryFailure("FI-09 Incorrect DMA state");

    ResetFixture();
    mock_hal.dma_enable_on_start = 0U;
    VerifyRecoveryFailure("FI-10 DMA enable missing");

    ResetFixture();
    mock_hal.timer_start = HAL_ERROR;
    VerifyRecoveryFailure("FI-11 Timer startup failure");

    ResetFixture();
    mock_hal.timer_stop = HAL_ERROR;
    VerifyRecoveryFailure("FI-12 Timer shutdown failure");

    ResetFixture();
    mock_rtos.clear_error = osFlagsErrorResource;
    VerifyRecoveryFailure("FI-13 RTOS clear failure");

    ResetFixture();
    mock_rtos.wait_error = osFlagsErrorUnknown;
    VerifyRecoveryFailure("FI-14 RTOS wait failure");

    ResetFixture();
    mock_rtos.wait_hook = SimulateStaleCompletion;
    VerifyRecoveryFailure("FI-15 Stale DMA completion");

    ResetFixture();
    mock_rtos.wait_hook = SimulateADCError;
    VerifyRecoveryFailure("FI-16 ADC hardware error");

    TestCleanupFailure();

    printf("\n===== FAULT INJECTION SUMMARY =====\n");

    printf("Total  : %u\n",
           tests_passed + tests_failed);

    printf("Passed : %u\n", tests_passed);
    printf("Failed : %u\n", tests_failed);

    return tests_failed == 0U
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
