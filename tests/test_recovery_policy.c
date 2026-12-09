#include <stdio.h>
#include <stdint.h>
#include "monitor_logic.h"

static unsigned int passed = 0;
static unsigned int failed = 0;

static void check(
    const char *name,
    int condition)
{
    if (condition)
    {
        printf("[PASS] %s\n", name);
        passed++;
    }
    else
    {
        printf("[FAIL] %s\n", name);
        failed++;
    }
}

int main(void)
{
    printf("===== RECOVERY POLICY TESTS =====\n");

    check("Increment from zero",
        Monitor_Recovery_NextTimeout(0U) == 1U);

    check("Increment from one",
        Monitor_Recovery_NextTimeout(1U) == 2U);

    check("Increment from two",
        Monitor_Recovery_NextTimeout(2U) == 3U);

    check("Increment near maximum",
        Monitor_Recovery_NextTimeout(
            UINT32_MAX - 1U) == UINT32_MAX);

    check("Maximum counter saturation",
        Monitor_Recovery_NextTimeout(
            UINT32_MAX) == UINT32_MAX);

    check("Recovery below threshold",
        Monitor_Recovery_ShouldStart(2U, 3U) == 0U);

    check("Recovery exact threshold",
        Monitor_Recovery_ShouldStart(3U, 3U) == 1U);

    check("Recovery above threshold",
        Monitor_Recovery_ShouldStart(4U, 3U) == 1U);

    check("Zero timeout count",
        Monitor_Recovery_ShouldStart(0U, 3U) == 0U);

    check("Zero threshold protection",
        Monitor_Recovery_ShouldStart(3U, 0U) == 0U);

    check("First recovery attempt allowed",
        Monitor_Recovery_ShouldRetry(0U, 3U) == 1U);

    check("Second recovery attempt allowed",
        Monitor_Recovery_ShouldRetry(1U, 3U) == 1U);

    check("Third recovery attempt allowed",
        Monitor_Recovery_ShouldRetry(2U, 3U) == 1U);

    check("Retry limit reached",
        Monitor_Recovery_ShouldRetry(3U, 3U) == 0U);

    check("Zero retry limit",
        Monitor_Recovery_ShouldRetry(0U, 0U) == 0U);

    check("Timeout counter reset",
        Monitor_Recovery_ResetTimeout() == 0U);

    uint32_t count = 0U;

    count = Monitor_Recovery_NextTimeout(count);

    check("Sequence: first timeout",
        count == 1U &&
        Monitor_Recovery_ShouldStart(count, 3U) == 0U);

    count = Monitor_Recovery_NextTimeout(count);

    check("Sequence: second timeout",
        count == 2U &&
        Monitor_Recovery_ShouldStart(count, 3U) == 0U);

    count = Monitor_Recovery_NextTimeout(count);

    check("Sequence: third timeout triggers recovery",
        count == 3U &&
        Monitor_Recovery_ShouldStart(count, 3U) == 1U);

    count = Monitor_Recovery_ResetTimeout();

    check("Sequence: successful recovery reset",
        count == 0U &&
        Monitor_Recovery_ShouldStart(count, 3U) == 0U);

    printf("\n===== TEST SUMMARY =====\n");
    printf("Total  : %u\n", passed + failed);
    printf("Passed : %u\n", passed);
    printf("Failed : %u\n", failed);

    return failed == 0U ? 0 : 1;
}
