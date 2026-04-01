/**
 * @file    main.c
 * @brief   Embedded Debugging Toolkit — I2C Scanner Demo
 *
 * Demonstrates:
 *  1. Full I2C bus scan with per-address ACK/NACK output
 *  2. Bus-busy simulation (retries with WARN log)
 *  3. Debug log level control (suppress INFO, keep WARN/ERROR)
 *  4. Device summary table at end of scan
 *
 * Target: STM32L476RG  [SIMULATION MODE]
 * Hardware interactions are simulated.
 */

#include "mock_hal.h"
#include "debug_log.h"
#include "error_handler.h"
#include "i2c_scanner.h"
#include "timing.h"

/* Simulated peripheral handles
 * On real hardware: populated by MX_USART2_UART_Init() and MX_I2C1_Init() */
UART_HandleTypeDef huart2;
I2C_HandleTypeDef  hi2c1;

int main(void)
{
    /* --- Subsystem init --- */
    HAL_Init();
    DEBUG_LogInit(&huart2);
    ERROR_Initialize();

    /* ----------------------------------------------------------------
     * Log Level Control Demo
     *
     * Default level is LOG_LEVEL_INFO (all messages shown).
     * Uncomment one of the lines below to filter:
     *
     *   DEBUG_SetMinLevel(LOG_LEVEL_WARN);   // Suppress INFO
     *   DEBUG_SetMinLevel(LOG_LEVEL_ERROR);  // Suppress INFO + WARN
     * ---------------------------------------------------------------- */
    DEBUG_SetMinLevel(LOG_LEVEL_INFO);   /* Show everything (default) */

    LOG_INFO("System clock     : 4 MHz MSI (simulated)");
    LOG_INFO("I2C1 config      : 100 kHz Standard Mode");
    LOG_INFO("Active log level : %s",
             (DEBUG_GetMinLevel() == LOG_LEVEL_INFO)  ? "INFO (all messages)" :
             (DEBUG_GetMinLevel() == LOG_LEVEL_WARN)  ? "WARN (suppressing INFO)" :
                                                         "ERROR (suppressing INFO+WARN)");
    LOG_INFO("");

    /* --- Run full I2C bus scan with timing --- */
    uint8_t found = 0;

    TIMING_MEASURE_START(I2C_SCAN);
    I2C_Scanner_ScanBus(&hi2c1, &found);
    TIMING_MEASURE_STOP(I2C_SCAN);

    /* --- Verify a critical device expected by the application --- */
    if (found > 0) {
        LOG_INFO("");
        LOG_INFO("Post-scan verification:");
        I2C_Scanner_PingDevice(&hi2c1, 0x68);   /* MPU-6050 — required    */
        I2C_Scanner_PingDevice(&hi2c1, 0x50);   /* EEPROM   — optional    */
    }

    /* ----------------------------------------------------------------
     * Example: switch to WARN-only after scan (silence scan chatter)
     * ---------------------------------------------------------------- */
    LOG_INFO("");
    LOG_INFO("Switching log level to WARN (suppressing INFO for runtime)...");
    DEBUG_SetMinLevel(LOG_LEVEL_WARN);

    /* This INFO will be suppressed */
    LOG_INFO("This message will NOT appear (INFO suppressed).");

    /* These will still appear */
    LOG_WARN("Runtime mode active. Only WARN and ERROR will be logged.");
    LOG_ERROR("Test ERROR message — always visible regardless of level.");

    return 0;
}
