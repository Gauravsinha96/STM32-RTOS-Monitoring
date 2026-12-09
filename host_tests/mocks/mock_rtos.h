#ifndef MOCK_RTOS_H
#define MOCK_RTOS_H

#include <stdint.h>
#include <stddef.h>
#include <setjmp.h>

/* CMSIS-RTOS2 flag constants */

#define osFlagsWaitAny       0x00000000U
#define osFlagsWaitAll       0x00000001U
#define osFlagsNoClear       0x00000002U
#define osFlagsError         0x80000000U
#define osFlagsErrorUnknown  0xFFFFFFFFU
#define osFlagsErrorTimeout  0xFFFFFFFEU
#define osFlagsErrorResource 0xFFFFFFFDU
#define osFlagsErrorParameter 0xFFFFFFFCU

typedef struct
{
    uint32_t pending_flags;
    uint32_t clear_error;
    uint32_t wait_error;

    uint32_t wait_calls;
    uint32_t clear_calls;
    uint32_t suspend_calls;

    uint32_t last_wait_flags;
    uint32_t last_wait_options;
    uint32_t last_wait_timeout;

    uint8_t task_suspended;

    void (*wait_hook)(void);
    jmp_buf *suspend_target;

} MockRTOSControl;

extern MockRTOSControl mock_rtos;

void Mock_RTOS_Reset(void);

uint32_t osThreadFlagsClear(uint32_t flags);

uint32_t osThreadFlagsWait(
    uint32_t flags,
    uint32_t options,
    uint32_t timeout);

void vTaskSuspend(void *task);

#endif
