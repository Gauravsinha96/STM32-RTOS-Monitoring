#include "mock_rtos.h"
#include <string.h>
#include <stdlib.h>

MockRTOSControl mock_rtos;

void Mock_RTOS_Reset(void)
{
    memset(&mock_rtos, 0, sizeof(mock_rtos));
}

uint32_t osThreadFlagsClear(uint32_t flags)
{
    uint32_t previous;

    mock_rtos.clear_calls++;

    if (mock_rtos.clear_error != 0U)
    {
        return mock_rtos.clear_error;
    }

    previous = mock_rtos.pending_flags;

    mock_rtos.pending_flags &= ~flags;

    return previous;
}

uint32_t osThreadFlagsWait(
    uint32_t flags,
    uint32_t options,
    uint32_t timeout)
{
    uint32_t matched;

    mock_rtos.wait_calls++;

    mock_rtos.last_wait_flags = flags;
    mock_rtos.last_wait_options = options;
    mock_rtos.last_wait_timeout = timeout;

    if (mock_rtos.wait_error != 0U)
    {
        return mock_rtos.wait_error;
    }

    if (mock_rtos.wait_hook != NULL)
    {
        mock_rtos.wait_hook();
    }

    matched = mock_rtos.pending_flags & flags;

    if ((options & osFlagsWaitAll) != 0U)
    {
        if (matched != flags)
        {
            return osFlagsErrorTimeout;
        }
    }
    else if (matched == 0U)
    {
        return osFlagsErrorTimeout;
    }

    if ((options & osFlagsNoClear) == 0U)
    {
        mock_rtos.pending_flags &= ~matched;
    }

    return matched;
}

void vTaskSuspend(void *task)
{
    (void)task;

    mock_rtos.suspend_calls++;
    mock_rtos.task_suspended = 1U;

    if (mock_rtos.suspend_target != NULL)
    {
        longjmp(*mock_rtos.suspend_target, 1);
    }

    abort();
}
