#include <stdio.h>
#include <stdint.h>
#include "monitor_logic.h"

static unsigned int total = 0U;
static unsigned int passed = 0U;
static unsigned int failed = 0U;

static void check(const char *name, int condition)
{
    total++;

    if (condition)
    {
        passed++;
        printf("[PASS] %s\n", name);
    }
    else
    {
        failed++;
        printf("[FAIL] %s\n", name);
    }
}

int main(void)
{
    const uint32_t timeoutCode = 0xFFFFFFFEU;
    const uint32_t errorMask = 0x80000000U;

    const int32_t successCode = 0;
    const int32_t resourceCode = -3;

    printf("===== DMA DELTA TESTS =====\n");

    check("DMA: zero counters",
        Monitor_DMA_Delta(0U, 0U) == 0U);

    check("DMA: unchanged counter",
        Monitor_DMA_Delta(100U, 100U) == 0U);

    check("DMA: single increment",
        Monitor_DMA_Delta(100U, 101U) == 1U);

    check("DMA: multiple increments",
        Monitor_DMA_Delta(100U, 110U) == 10U);

    check("DMA: maximum counter",
        Monitor_DMA_Delta(0U, UINT32_MAX)
        == UINT32_MAX);

    check("DMA: single rollover",
        Monitor_DMA_Delta(UINT32_MAX, 0U) == 1U);

    check("DMA: multiple rollover increments",
        Monitor_DMA_Delta(UINT32_MAX - 2U, 2U)
        == 5U);

    check("DMA: near maximum increment",
        Monitor_DMA_Delta(UINT32_MAX - 1U,
                          UINT32_MAX) == 1U);


    printf("\n===== DMA MISSED SAMPLE TESTS =====\n");

    check("Missed: zero delta",
        Monitor_DMA_MissedSamples(0U) == 0U);

    check("Missed: single sample",
        Monitor_DMA_MissedSamples(1U) == 0U);

    check("Missed: one lost sample",
        Monitor_DMA_MissedSamples(2U) == 1U);

    check("Missed: multiple lost samples",
        Monitor_DMA_MissedSamples(10U) == 9U);

    check("Missed: maximum delta",
        Monitor_DMA_MissedSamples(UINT32_MAX)
        == UINT32_MAX - 1U);

    check("Missed: rollover integration",
        Monitor_DMA_MissedSamples(
            Monitor_DMA_Delta(UINT32_MAX - 2U, 2U))
        == 4U);


    printf("\n===== ADC FLAG TESTS =====\n");

    check("ADC: normal completion flag",
        Monitor_ADC_ClassifyFlags(
            1U, timeoutCode, errorMask)
        == MONITOR_ADC_OK);

    check("ADC: multiple valid flags",
        Monitor_ADC_ClassifyFlags(
            3U, timeoutCode, errorMask)
        == MONITOR_ADC_OK);

    check("ADC: exact timeout",
        Monitor_ADC_ClassifyFlags(
            timeoutCode, timeoutCode, errorMask)
        == MONITOR_ADC_TIMEOUT);

    check("ADC: generic error",
        Monitor_ADC_ClassifyFlags(
            0xFFFFFFFFU, timeoutCode, errorMask)
        == MONITOR_ADC_FLAG_ERROR);

    check("ADC: resource error",
        Monitor_ADC_ClassifyFlags(
            0xFFFFFFFDU, timeoutCode, errorMask)
        == MONITOR_ADC_FLAG_ERROR);

    check("ADC: parameter error",
        Monitor_ADC_ClassifyFlags(
            0xFFFFFFFCU, timeoutCode, errorMask)
        == MONITOR_ADC_FLAG_ERROR);

    check("ADC: error mask boundary",
        Monitor_ADC_ClassifyFlags(
            errorMask, timeoutCode, errorMask)
        == MONITOR_ADC_FLAG_ERROR);


    printf("\n===== QUEUE STATUS TESTS =====\n");

    check("Queue: successful operation",
        Monitor_Queue_ClassifyStatus(
            0, successCode, resourceCode)
        == MONITOR_QUEUE_SUCCESS);

    check("Queue: full resource status",
        Monitor_Queue_ClassifyStatus(
            -3, successCode, resourceCode)
        == MONITOR_QUEUE_FULL);

    check("Queue: generic error",
        Monitor_Queue_ClassifyStatus(
            -1, successCode, resourceCode)
        == MONITOR_QUEUE_ERROR);

    check("Queue: timeout error",
        Monitor_Queue_ClassifyStatus(
            -2, successCode, resourceCode)
        == MONITOR_QUEUE_ERROR);

    check("Queue: parameter error",
        Monitor_Queue_ClassifyStatus(
            -4, successCode, resourceCode)
        == MONITOR_QUEUE_ERROR);

    check("Queue: unexpected positive status",
        Monitor_Queue_ClassifyStatus(
            INT32_MAX, successCode, resourceCode)
        == MONITOR_QUEUE_ERROR);

    check("Queue: minimum signed status",
        Monitor_Queue_ClassifyStatus(
            INT32_MIN, successCode, resourceCode)
        == MONITOR_QUEUE_ERROR);


    printf("\n===== TEST SUMMARY =====\n");
    printf("Total  : %u\n", total);
    printf("Passed : %u\n", passed);
    printf("Failed : %u\n", failed);

    return (failed == 0U) ? 0 : 1;
}
