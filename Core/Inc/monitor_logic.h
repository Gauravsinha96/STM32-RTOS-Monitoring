#ifndef MONITOR_LOGIC_H
#define MONITOR_LOGIC_H

#include <stdint.h>
#include <stddef.h>

typedef enum
{
    MONITOR_ADC_OK = 0,
    MONITOR_ADC_TIMEOUT,
    MONITOR_ADC_FLAG_ERROR
} MonitorAdcStatus_t;

uint32_t Monitor_DMA_Delta(uint32_t previous,
                           uint32_t current);

uint32_t Monitor_DMA_MissedSamples(uint32_t delta);

MonitorAdcStatus_t Monitor_ADC_ClassifyFlags(
    uint32_t flags,
    uint32_t timeoutCode,
    uint32_t errorMask);
typedef enum
{
    MONITOR_QUEUE_SUCCESS = 0,
    MONITOR_QUEUE_FULL,
    MONITOR_QUEUE_ERROR
} MonitorQueueStatus_t;

MonitorQueueStatus_t Monitor_Queue_ClassifyStatus(
    int32_t status,
    int32_t successCode,
    int32_t resourceErrorCode
);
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
);
uint32_t Monitor_Sample_Age(
    uint32_t now,
    uint32_t timestamp
);

uint8_t Monitor_Sample_IsFresh(
    uint32_t now,
    uint32_t timestamp,
    uint32_t maxAge
);
uint32_t Monitor_Recovery_NextTimeout(
    uint32_t currentCount
);

uint8_t Monitor_Recovery_ShouldStart(
    uint32_t consecutiveTimeouts,
    uint32_t threshold
);

uint8_t Monitor_Recovery_ShouldRetry(
    uint32_t completedAttempts,
    uint32_t maxAttempts
);

uint32_t Monitor_Recovery_ResetTimeout(void);
#endif
