/**
 * @file    debug_log.c
 * @brief   UART-based tiered logging system implementation.
 *
 * Formats messages with [TICK] [LEVEL] [file:line] prefix and outputs via
 * HAL_UART_Transmit (simulated). Thread-safe in single-core bare-metal context.
 *
 * Hardware interactions are simulated.
 */

#include "debug_log.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* =========================================================================
 * Internal State
 * =========================================================================*/

/** @brief UART handle registered during initialization. */
static UART_HandleTypeDef *s_huart = NULL;

/** @brief Tracks whether the subsystem has been initialized. */
static uint8_t s_initialized = 0U;

/**
 * @brief  Active minimum log level — messages below this are dropped.
 *         Defaults to DEBUG_LOG_DEFAULT_MIN_LEVEL (INFO).
 *         Change via DEBUG_SetMinLevel() at any point after init.
 */
static LogLevel_t s_min_level = LOG_LEVEL_INFO;

/* =========================================================================
 * Private Helpers
 * =========================================================================*/

/**
 * @brief  Convert a LogLevel_t to its uppercase string tag.
 * @param  level  Log severity level.
 * @retval Constant string: "INFO", "WARN", or "ERROR".
 */
static const char *priv_level_to_str(LogLevel_t level)
{
    switch (level) {
        case LOG_LEVEL_INFO:  return "INFO ";
        case LOG_LEVEL_WARN:  return "WARN ";
        case LOG_LEVEL_ERROR: return "ERROR";
        default:              return "UNKN ";
    }
}

/**
 * @brief  Extract the base filename from a full __FILE__ path.
 * @param  path  Full file path string.
 * @retval Pointer to the last path component (filename only).
 */
static const char *priv_basename(const char *path)
{
    const char *slash = strrchr(path, '/');
    if (slash == NULL) {
        slash = strrchr(path, '\\');
    }
    return (slash != NULL) ? (slash + 1) : path;
}

/* =========================================================================
 * Public API
 * =========================================================================*/

void DEBUG_LogInit(UART_HandleTypeDef *huart)
{
    s_huart      = huart;  /* May be NULL in pure simulation */
    s_initialized = 1U;
    s_min_level   = DEBUG_LOG_DEFAULT_MIN_LEVEL;

    /* Emit a startup banner */
    const char *banner =
        "\r\n"
        "┌─────────────────────────────────────────────┐\r\n"
        "│  Embedded Debugging Toolkit v1.0.0          │\r\n"
        "│  Target: STM32L476RG  [SIMULATION MODE]     │\r\n"
        "│  Hardware interactions are simulated.       │\r\n"
        "└─────────────────────────────────────────────┘\r\n"
        "\r\n";

    HAL_UART_Transmit(s_huart, (const uint8_t *)banner,
                      (uint16_t)strlen(banner), 100U);
}

void DEBUG_SetMinLevel(LogLevel_t level)
{
    s_min_level = level;
}

LogLevel_t DEBUG_GetMinLevel(void)
{
    return s_min_level;
}

void DEBUG_Log(LogLevel_t level, const char *file, uint32_t line,
               const char *format, ...)
{
    if (s_initialized == 0U) {
        return;  /* Defensive: silently drop if not initialized */
    }

    /* --- Runtime level filter --- */
    if (level < s_min_level) {
        return;
    }

    char    buf[DEBUG_LOG_MAX_MSG_LEN];
    int     offset = 0;
    int     remaining = (int)sizeof(buf);

    /* --- Header: [TICK_MS] [LEVEL] [filename:line] --- */
    uint32_t tick = HAL_GetTick();
    offset = snprintf(buf, (size_t)remaining,
                      "[%08lu] [%s] [%s:%lu] ",
                      (unsigned long)tick,
                      priv_level_to_str(level),
                      priv_basename(file),
                      (unsigned long)line);

    if (offset < 0 || offset >= remaining) {
        /* Header overflow — truncate gracefully */
        offset = remaining - 1;
    }
    remaining -= offset;

    /* --- User message via variadic args --- */
    if (remaining > 1) {
        va_list args;
        va_start(args, format);
        int written = vsnprintf(buf + offset, (size_t)remaining, format, args);
        va_end(args);

        if (written > 0) {
            offset += (written < remaining) ? written : (remaining - 1);
        }
    }

    /* --- Append CRLF for UART terminal compatibility --- */
    if (offset < (int)(sizeof(buf) - 2)) {
        buf[offset++] = '\r';
        buf[offset++] = '\n';
    }
    buf[offset] = '\0';

    /* --- Transmit via HAL (simulated -> stdout) --- */
    HAL_UART_Transmit(s_huart, (const uint8_t *)buf, (uint16_t)offset, 100U);
}
