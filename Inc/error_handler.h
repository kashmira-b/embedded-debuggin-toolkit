/**
 * @file    error_handler.h
 * @brief   Centralized error management framework for the debugging toolkit.
 *
 * Provides a structured mechanism to report, log, and indicate firmware errors.
 * Errors are classified by code, paired with a human-readable description, and
 * optionally trigger a simulated LED indication to mimic hardware behavior.
 *
 * Hardware interactions are simulated via mock_hal.h.
 *
 * Usage:
 *   ERROR_Initialize();
 *   ERROR_Report(ERR_I2C_DEVICE_NOT_FOUND, "EEPROM at 0x50 unreachable");
 */

#ifndef ERROR_HANDLER_H
#define ERROR_HANDLER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mock_hal.h"

/* =========================================================================
 * Error Code Enumeration
 * =========================================================================*/

/**
 * @brief  Toolkit-wide error code definitions.
 * @note   ERR_NONE (0) must always indicate success.
 */
typedef enum {
    ERR_NONE                  = 0x00, /*!< No error                             */
    ERR_I2C_BUS_FAULT         = 0x01, /*!< I2C bus-level communication failure  */
    ERR_I2C_DEVICE_NOT_FOUND  = 0x02, /*!< I2C target device not acknowledged   */
    ERR_UART_INIT_FAIL        = 0x03, /*!< UART peripheral failed to initialize */
    ERR_TIMING_OVERFLOW       = 0x04, /*!< Timing counter wrapped or overflowed */
    ERR_BOOT_FAILURE          = 0x05, /*!< System failed to boot correctly      */
    ERR_NULL_POINTER          = 0x06, /*!< Null pointer passed to a function    */
    ERR_INVALID_PARAM         = 0x07, /*!< Invalid parameter provided           */
    ERR_GENERIC               = 0xFF  /*!< Unclassified general error           */
} ErrorCode_t;

/* =========================================================================
 * LED Indication State (Simulated)
 * =========================================================================*/

/**
 * @brief  Simulated LED states used for visual error indication.
 *         In hardware, these would drive a GPIO. Here they are logged.
 */
typedef enum {
    LED_STATE_OFF       = 0,
    LED_STATE_ON_SOLID  = 1,
    LED_STATE_BLINK_SLOW = 2,  /*!< ~1 Hz blink (non-critical warning) */
    LED_STATE_BLINK_FAST = 3   /*!< ~5 Hz blink (critical error)       */
} LedState_t;

/* =========================================================================
 * API Functions
 * =========================================================================*/

/**
 * @brief  Initialize the error handler subsystem.
 * @note   Must be called before ERROR_Report().
 *         Clears all internal error state and sets LED to OFF.
 */
void ERROR_Initialize(void);

/**
 * @brief  Report an error by code and optional detail message.
 *         Logs the error at ERROR level, maps it to a description string,
 *         and triggers a simulated LED indication.
 * @param  code     One of the ErrorCode_t enumeration values.
 * @param  details  Optional context string (e.g. function name, address).
 *                  May be NULL.
 */
void ERROR_Report(ErrorCode_t code, const char *details);

/**
 * @brief  Retrieve the human-readable string for an error code.
 * @param  code  Error code to look up.
 * @retval Constant string descriptor. Never returns NULL.
 */
const char *ERROR_CodeToString(ErrorCode_t code);

/**
 * @brief  Get the last reported error code.
 * @retval Most recent ErrorCode_t, or ERR_NONE if none reported.
 */
ErrorCode_t ERROR_GetLastCode(void);

#ifdef __cplusplus
}
#endif

#endif /* ERROR_HANDLER_H */
