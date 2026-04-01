/**
 * @file    timing.h
 * @brief   Execution-time profiling utilities using HAL_GetTick().
 *
 * Provides lightweight macros and functions for measuring elapsed time between
 * code points. Uses the simulated HAL tick counter in this environment.
 *
 * Hardware interactions are simulated via mock_hal.h.
 *
 * Usage (macro-based, zero overhead when disabled):
 *   TIMING_MEASURE_START(I2C_SCAN);
 *   I2C_Scanner_ScanBus(&hi2c1, NULL);
 *   TIMING_MEASURE_STOP(I2C_SCAN);
 *
 * Usage (function-based, for dynamic labels):
 *   uint32_t t0 = TIMING_GetTimestamp();
 *   // ... work ...
 *   TIMING_LogElapsed("ADC Read", t0);
 */

#ifndef TIMING_H
#define TIMING_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mock_hal.h"
#include "debug_log.h"

/* =========================================================================
 * Configuration
 * =========================================================================*/

/** @brief Set to 0 to disable all timing instrumentation at compile time. */
#define TIMING_ENABLED  1

/* =========================================================================
 * Function-Based API
 * =========================================================================*/

/**
 * @brief  Return the current system tick in milliseconds.
 * @retval Current HAL tick value.
 */
uint32_t TIMING_GetTimestamp(void);

/**
 * @brief  Calculate and log elapsed time since a captured timestamp.
 * @param  label      Human-readable label for the timed section.
 * @param  start_tick Tick value captured at section start via TIMING_GetTimestamp().
 */
void TIMING_LogElapsed(const char *label, uint32_t start_tick);

/* =========================================================================
 * Macro-Based API (Preferred for performance)
 * =========================================================================*/

#if TIMING_ENABLED

/**
 * @brief  Mark the start of a timed section.
 *         Declares a local variable `_timing_start_<tag>` to hold the tick.
 * @param  tag  Identifier token (not a string; used as a C variable suffix).
 */
#define TIMING_MEASURE_START(tag) \
    uint32_t _timing_start_##tag = HAL_GetTick()

/**
 * @brief  Mark the end of a timed section and log elapsed time.
 * @param  tag  Must match the tag used in the corresponding TIMING_MEASURE_START.
 */
#define TIMING_MEASURE_STOP(tag) \
    do { \
        uint32_t _timing_end_##tag = HAL_GetTick(); \
        uint32_t _timing_elapsed_##tag = _timing_end_##tag - _timing_start_##tag; \
        LOG_INFO("TIMING [" #tag "]: %lu ms", (unsigned long)_timing_elapsed_##tag); \
    } while (0)

#else  /* TIMING_ENABLED == 0 */
  #define TIMING_MEASURE_START(tag)   ((void)0)
  #define TIMING_MEASURE_STOP(tag)    ((void)0)
#endif /* TIMING_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* TIMING_H */
