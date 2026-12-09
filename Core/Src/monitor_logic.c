#include "monitor_logic.h"
#include <stdio.h>

uint32_t Monitor_DMA_Delta(uint32_t previous,
                           uint32_t current)
{
    return current - previous;
}

uint32_t Monitor_DMA_MissedSamples(uint32_t delta)
{
    if (delta > 1U)
    {
        return delta - 1U;
    }

    return 0U;
}

MonitorAdcStatus_t Monitor_ADC_ClassifyFlags(
    uint32_t flags,
    uint32_t timeoutCode,
    uint32_t errorMask)
{
    if (flags == timeoutCode)
    {
        return MONITOR_ADC_TIMEOUT;
    }

    if ((flags & errorMask) != 0U)
    {
        return MONITOR_ADC_FLAG_ERROR;
    }

    return MONITOR_ADC_OK;
}
MonitorQueueStatus_t Monitor_Queue_ClassifyStatus(
    int32_t status,
    int32_t successCode,
    int32_t resourceErrorCode)
{
    if (status == successCode)
    {
        return MONITOR_QUEUE_SUCCESS;
    }

    if (status == resourceErrorCode)
    {
        return MONITOR_QUEUE_FULL;
    }

    return MONITOR_QUEUE_ERROR;
}
int Monitor_UART_Format(
    char *buffer,
    size_t capacity,
    uint16_t adc0,
    uint16_t adc1,
    uint32_t timestamp,
    uint32_t dmaCount,
    uint32_t missedCount,
    uint32_t flagErrors,
    uint32_t timeouts,
    uint32_t adcErrors,
    uint32_t lastErrorCode,
    uint32_t sampleAge,
    const char *dataStatus,
    const char *healthStatus,
    uint32_t staleDrops
)
{
    if (buffer == NULL ||
        capacity == 0U ||
        dataStatus == NULL ||
        healthStatus == NULL)
    {
        return -1;
    }

    return snprintf(
        buffer,
        capacity,
        "ADC0:%u ADC1:%u Tick:%lu | "
        "DMA:%lu Miss:%lu FlagErr:%lu "
        "Timeout:%lu ADCErr:%lu Code:0x%08lX | "
        "Age:%lu Data:%s Health:%s StaleDrop:%lu\r\n",

        (unsigned int)adc0,
        (unsigned int)adc1,
        (unsigned long)timestamp,
        (unsigned long)dmaCount,
        (unsigned long)missedCount,
        (unsigned long)flagErrors,
        (unsigned long)timeouts,
        (unsigned long)adcErrors,
        (unsigned long)lastErrorCode,
        (unsigned long)sampleAge,
        dataStatus,
        healthStatus,
        (unsigned long)staleDrops
    );
}
    uint32_t Monitor_Sample_Age(
        uint32_t now,
        uint32_t timestamp
    )
    {
        return now - timestamp;
    }

    uint8_t Monitor_Sample_IsFresh(
        uint32_t now,
        uint32_t timestamp,
        uint32_t maxAge
    )
    {
        return (Monitor_Sample_Age(
                    now,
                    timestamp
                ) <= maxAge) ? 1U : 0U;
    }
    uint32_t Monitor_Recovery_NextTimeout(
        uint32_t currentCount
    )
    {
        if (currentCount == UINT32_MAX)
        {
            return UINT32_MAX;
        }

        return currentCount + 1U;
    }

    uint8_t Monitor_Recovery_ShouldStart(
        uint32_t consecutiveTimeouts,
        uint32_t threshold
    )
    {
        if (threshold == 0U)
        {
            return 0U;
        }

        return (consecutiveTimeouts >= threshold)
               ? 1U : 0U;
    }

    uint8_t Monitor_Recovery_ShouldRetry(
        uint32_t completedAttempts,
        uint32_t maxAttempts
    )
    {
        return (completedAttempts < maxAttempts)
               ? 1U : 0U;
    }

    uint32_t Monitor_Recovery_ResetTimeout(void)
    {
        return 0U;
    }
