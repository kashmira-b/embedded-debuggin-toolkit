/**
 * @file    timing.c
 * @brief   Timing utility function implementations.
 *
 * Provides function-based wrappers for the timing macros defined in timing.h.
 *
 * Hardware interactions are simulated.
 */

#include "timing.h"

/* =========================================================================
 * Public API
 * =========================================================================*/

uint32_t TIMING_GetTimestamp(void)
{
    return HAL_GetTick();
}

void TIMING_LogElapsed(const char *label, uint32_t start_tick)
{
    if (label == NULL) {
        label = "(unlabeled)";
    }

    uint32_t elapsed = HAL_GetTick() - start_tick;
    LOG_INFO("TIMING [%s]: %lu ms", label, (unsigned long)elapsed);
}
