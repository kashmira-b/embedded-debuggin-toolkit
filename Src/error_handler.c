/**
 * @file    error_handler.c
 * @brief   Centralized error reporting and LED indication implementation.
 *
 * Maps error codes to descriptive strings, logs at ERROR severity, and
 * simulates a hardware LED response with a WARN-level log message.
 *
 * Hardware interactions are simulated.
 */

#include "error_handler.h"
#include "debug_log.h"
#include <string.h>

/* =========================================================================
 * Internal State
 * =========================================================================*/

/** @brief Stores the most recently reported error code. */
static ErrorCode_t s_last_error = ERR_NONE;

/** @brief Tracks initialization state. */
static uint8_t s_initialized = 0U;

/* =========================================================================
 * Error Code Descriptor Table
 * =========================================================================*/

/**
 * @brief  Internal mapping from error code to description string.
 */
typedef struct {
    ErrorCode_t  code;
    const char  *description;
} ErrorDescriptor_t;

static const ErrorDescriptor_t s_error_table[] = {
    { ERR_NONE,                 "No error"                               },
    { ERR_I2C_BUS_FAULT,        "I2C bus fault detected"                 },
    { ERR_I2C_DEVICE_NOT_FOUND, "I2C device not found (no ACK)"          },
    { ERR_UART_INIT_FAIL,       "UART initialization failed"             },
    { ERR_TIMING_OVERFLOW,      "Timing counter overflow"                },
    { ERR_BOOT_FAILURE,         "System boot sequence failed"            },
    { ERR_NULL_POINTER,         "Null pointer passed to function"        },
    { ERR_INVALID_PARAM,        "Invalid parameter"                      },
    { ERR_GENERIC,              "Unclassified general error"             },
};

#define ERROR_TABLE_SIZE (sizeof(s_error_table) / sizeof(s_error_table[0]))

/* =========================================================================
 * Private Helpers
 * =========================================================================*/

/**
 * @brief  Map an ErrorCode_t to a simulated LED state and return a string label.
 * @param  code  Error code.
 * @retval LED description string for logging.
 */
static const char *priv_code_to_led_string(ErrorCode_t code)
{
    if (code == ERR_NONE) {
        return "OFF";
    } else if (code == ERR_I2C_BUS_FAULT  ||
               code == ERR_BOOT_FAILURE   ||
               code == ERR_UART_INIT_FAIL) {
        return "BLINKING FAST (5 Hz) — Critical Error";
    } else if (code == ERR_I2C_DEVICE_NOT_FOUND ||
               code == ERR_TIMING_OVERFLOW) {
        return "BLINKING SLOW (1 Hz) — Warning";
    } else {
        return "SOLID ON — General Error";
    }
}

/* =========================================================================
 * Public API
 * =========================================================================*/

void ERROR_Initialize(void)
{
    s_last_error  = ERR_NONE;
    s_initialized = 1U;
    LOG_INFO("Error handler initialized. LED state: OFF (Simulated).");
}

void ERROR_Report(ErrorCode_t code, const char *details)
{
    if (s_initialized == 0U) {
        return;  /* Silently drop: logging subsystem not ready */
    }

    s_last_error = code;

    /* --- Log the error with code and description --- */
    const char *desc = ERROR_CodeToString(code);

    if (details != NULL && details[0] != '\0') {
        LOG_ERROR("CODE [0x%02X] %s: %s", (unsigned int)code, desc, details);
    } else {
        LOG_ERROR("CODE [0x%02X] %s", (unsigned int)code, desc);
    }

    /* --- Simulate LED Indication --- */
    if (code != ERR_NONE) {
        const char *led_state = priv_code_to_led_string(code);
        LOG_WARN("Simulated LED Indication -> %s", led_state);
    }
}

const char *ERROR_CodeToString(ErrorCode_t code)
{
    for (size_t i = 0; i < ERROR_TABLE_SIZE; i++) {
        if (s_error_table[i].code == code) {
            return s_error_table[i].description;
        }
    }
    return "Unknown error code";
}

ErrorCode_t ERROR_GetLastCode(void)
{
    return s_last_error;
}
