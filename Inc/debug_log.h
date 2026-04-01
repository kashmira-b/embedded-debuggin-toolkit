/**
 * @file    debug_log.h
 * @brief   UART-based debug logging system with severity levels.
 *
 * Provides a clean, HAL-style API for formatted log output. Log messages are
 * automatically prefixed with a timestamp and severity level tag.
 *
 * Hardware interactions are simulated via mock_hal.h.
 *
 * Usage:
 *   DEBUG_LogInit(&huart2);
 *   LOG_INFO("System ready. Version: %d.%d", 1, 0);
 *   LOG_WARN("Voltage drop detected: %.2f V", 3.1f);
 *   LOG_ERROR("Bus fault on I2C1");
 */

#ifndef DEBUG_LOG_H
#define DEBUG_LOG_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mock_hal.h"

/* =========================================================================
 * Configuration
 * =========================================================================*/

/** @brief Maximum length of a single formatted log message, including header. */
#define DEBUG_LOG_MAX_MSG_LEN  256U

/** @brief Set to 1 to enable compile-time filtering of LOG_INFO messages. */
#define DEBUG_LOG_ENABLE_INFO  1
#define DEBUG_LOG_ENABLE_WARN  1
#define DEBUG_LOG_ENABLE_ERROR 1

/* =========================================================================
 * Log Level Enumeration
 * =========================================================================*/

/** @brief Log severity levels, ordered by increasing priority. */
typedef enum {
    LOG_LEVEL_INFO  = 0,  /*!< Informational: normal operational messages   */
    LOG_LEVEL_WARN  = 1,  /*!< Warning: recoverable anomalies               */
    LOG_LEVEL_ERROR = 2   /*!< Error: critical failures requiring attention  */
} LogLevel_t;

/**
 * @brief  Default minimum log level at startup.
 *         Change to LOG_LEVEL_WARN to suppress INFO logs,
 *         or LOG_LEVEL_ERROR to suppress both INFO and WARN.
 */
#define DEBUG_LOG_DEFAULT_MIN_LEVEL  LOG_LEVEL_INFO

/* =========================================================================
 * API Functions
 * =========================================================================*/

/**
 * @brief  Initialize the debug logging subsystem.
 * @note   Must be called before any LOG_* macros are used.
 *         Passing NULL disables UART output (logs go only to stdout in simulation).
 * @param  huart  Pointer to initialized UART handle. May be NULL in simulation.
 */
void DEBUG_LogInit(UART_HandleTypeDef *huart);

/**
 * @brief  Set the minimum log level at runtime.
 *         Messages below this level are silently suppressed.
 * @param  level  One of: LOG_LEVEL_INFO, LOG_LEVEL_WARN, LOG_LEVEL_ERROR.
 *
 * Example — disable INFO, keep WARN and ERROR:
 *   DEBUG_SetMinLevel(LOG_LEVEL_WARN);
 */
void DEBUG_SetMinLevel(LogLevel_t level);

/**
 * @brief  Get the currently active minimum log level.
 * @retval Active LogLevel_t threshold.
 */
LogLevel_t DEBUG_GetMinLevel(void);

/**
 * @brief  Internal log dispatch function. Use LOG_INFO / LOG_WARN / LOG_ERROR macros.
 * @param  level   Severity of the log entry.
 * @param  file    Source file name (__FILE__).
 * @param  line    Source line number (__LINE__).
 * @param  format  printf-style format string.
 * @param  ...     Variadic arguments.
 */
void DEBUG_Log(LogLevel_t level, const char *file, uint32_t line,
               const char *format, ...);

/* =========================================================================
 * Convenience Macros
 * =========================================================================*/

#if DEBUG_LOG_ENABLE_INFO
  #define LOG_INFO(fmt, ...)  DEBUG_Log(LOG_LEVEL_INFO,  __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#else
  #define LOG_INFO(fmt, ...)  ((void)0)
#endif

#if DEBUG_LOG_ENABLE_WARN
  #define LOG_WARN(fmt, ...)  DEBUG_Log(LOG_LEVEL_WARN,  __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#else
  #define LOG_WARN(fmt, ...)  ((void)0)
#endif

#if DEBUG_LOG_ENABLE_ERROR
  #define LOG_ERROR(fmt, ...) DEBUG_Log(LOG_LEVEL_ERROR, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
#else
  #define LOG_ERROR(fmt, ...) ((void)0)
#endif

#ifdef __cplusplus
}
#endif

#endif /* DEBUG_LOG_H */
