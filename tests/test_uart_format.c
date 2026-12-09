#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "monitor_logic.h"

static unsigned int passed = 0;
static unsigned int failed = 0;

static void check(const char *name, int condition)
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

static int format(
    char *buffer,
    size_t capacity,
    uint16_t adc,
    uint32_t value,
    const char *data,
    const char *health)
{
    return Monitor_UART_Format(
        buffer,
        capacity,
        adc,
        adc,
        value,
        value,
        value,
        value,
        value,
        value,
        value,
        value,
        data,
        health,
        value
    );
}

int main(void)
{
    char buffer[256];
    char small[16];
    int len;

    printf("===== UART FORMAT TESTS =====\n");

    len = format(buffer, sizeof(buffer),
                 2048U, 10U, "FRESH", "HEALTHY");

    check("Normal telemetry",
        len > 0 &&
        len < (int)sizeof(buffer) &&
        strcmp(buffer,
            "ADC0:2048 ADC1:2048 Tick:10 | "
            "DMA:10 Miss:10 FlagErr:10 "
            "Timeout:10 ADCErr:10 Code:0x0000000A | "
            "Age:10 Data:FRESH Health:HEALTHY "
            "StaleDrop:10\r\n") == 0);

    len = format(buffer, sizeof(buffer),
                 0U, 0U, "FRESH", "HEALTHY");

    check("Zero readings",
        len > 0 &&
        strstr(buffer, "ADC0:0 ADC1:0") != NULL);

    len = format(buffer, sizeof(buffer),
                 4095U, 100U, "FRESH", "HEALTHY");

    check("Maximum 12-bit ADC readings",
        len > 0 &&
        strstr(buffer, "ADC0:4095 ADC1:4095") != NULL);

    len = format(buffer, sizeof(buffer),
                 4095U, UINT32_MAX,
                 "STALE", "INITIALIZING");

    check("Maximum counters and buffer capacity",
        len > 0 &&
        len < (int)sizeof(buffer) &&
        strstr(buffer, "4294967295") != NULL &&
        strstr(buffer, "Code:0xFFFFFFFF") != NULL &&
        (size_t)len == strlen(buffer));

    printf("Maximum-value message: %d bytes\n", len);
    printf("Buffer capacity: %zu bytes\n", sizeof(buffer));

    len = format(buffer, sizeof(buffer),
                 1234U, 101U, "STALE", "DEGRADED");

    check("Stale data reporting",
        len > 0 &&
        strstr(buffer, "Data:STALE") != NULL &&
        strstr(buffer, "Age:101") != NULL);

    len = format(buffer, sizeof(buffer),
                 0U, 500U, "STALE", "FAULT");

    check("Fault state reporting",
        len > 0 &&
        strstr(buffer, "Health:FAULT") != NULL);

    check("NULL buffer rejection",
        format(NULL, 256U,
               0U, 0U, "FRESH", "HEALTHY") == -1);

    check("Zero capacity rejection",
        format(buffer, 0U,
               0U, 0U, "FRESH", "HEALTHY") == -1);

    check("NULL data status rejection",
        format(buffer, sizeof(buffer),
               0U, 0U, NULL, "HEALTHY") == -1);

    check("NULL health status rejection",
        format(buffer, sizeof(buffer),
               0U, 0U, "FRESH", NULL) == -1);

    memset(small, 'X', sizeof(small));

    len = format(small, sizeof(small),
                 4095U, UINT32_MAX,
                 "STALE", "FAULT");

    check("Buffer truncation handling",
        len >= (int)sizeof(small) &&
        small[sizeof(small) - 1U] == '\0');

    printf("\n===== TEST SUMMARY =====\n");
    printf("Total  : %u\n", passed + failed);
    printf("Passed : %u\n", passed);
    printf("Failed : %u\n", failed);

    return failed == 0U ? 0 : 1;
}
