#include <stdio.h>
#include <stdint.h>
#include "monitor_logic.h"

static unsigned int passed = 0;
static unsigned int failed = 0;

static void run_test(
    const char *name,
    uint32_t now,
    uint32_t timestamp,
    uint32_t maxAge,
    uint32_t expectedAge,
    uint8_t expectedFresh)
{
    uint32_t age =
        Monitor_Sample_Age(now, timestamp);

    uint8_t fresh =
        Monitor_Sample_IsFresh(
            now, timestamp, maxAge);

    if (age == expectedAge &&
        fresh == expectedFresh)
    {
        printf("[PASS] %s\n", name);
        passed++;
    }
    else
    {
        printf("[FAIL] %s\n", name);
        printf("  Age: %lu, Expected: %lu\n",
               (unsigned long)age,
               (unsigned long)expectedAge);
        printf("  Fresh: %u, Expected: %u\n",
               (unsigned int)fresh,
               (unsigned int)expectedFresh);
        failed++;
    }
}

int main(void)
{
    printf("===== SAMPLE FRESHNESS TESTS =====\n");

    run_test("Fresh sample",
             110U, 100U, 100U, 10U, 1U);

    run_test("Zero age",
             100U, 100U, 100U, 0U, 1U);

    run_test("Below boundary",
             199U, 100U, 100U, 99U, 1U);

    run_test("Exact boundary",
             200U, 100U, 100U, 100U, 1U);

    run_test("Above boundary",
             201U, 100U, 100U, 101U, 0U);

    run_test("Old sample",
             600U, 100U, 100U, 500U, 0U);

    run_test("Tick rollover fresh",
             5U, UINT32_MAX - 10U,
             100U, 16U, 1U);

    run_test("Tick rollover stale",
             5U, UINT32_MAX - 10U,
             10U, 16U, 0U);

    printf("\n===== TEST SUMMARY =====\n");
    printf("Total  : %u\n", passed + failed);
    printf("Passed : %u\n", passed);
    printf("Failed : %u\n", failed);

    return failed == 0U ? 0 : 1;
}
