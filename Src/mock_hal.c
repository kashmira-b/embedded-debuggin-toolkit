/**
 * @file    mock_hal.c
 * @brief   Simulated STM32 HAL function implementations.
 *
 * NOTE: Hardware interactions are simulated.
 *       All HAL functions here are stubs that mimic real STM32 HAL behavior
 *       for testing purposes without physical hardware.
 */

#include "mock_hal.h"
#include <time.h>

/* =========================================================================
 * Internal State
 * =========================================================================*/

/** @brief Global simulated tick counter in milliseconds. */
uint32_t g_mock_tick_ms = 0U;

/**
 * @brief  Simulated I2C device whitelist.
 *         Only addresses in this list will return HAL_OK from
 *         HAL_I2C_IsDeviceReady(). All others return HAL_ERROR.
 *
 * 0x3C  -> SSD1306 OLED Display (common address)
 * 0x68  -> MPU-6050 IMU (AD0 = GND)
 */
static const uint16_t s_simulated_devices[] = {
    0x3C << 1,  /* SSD1306 OLED: HAL uses 8-bit address (7-bit shifted left) */
    0x68 << 1,  /* MPU-6050 IMU                                               */
};

#define SIMULATED_DEVICE_COUNT (sizeof(s_simulated_devices) / sizeof(s_simulated_devices[0]))

/**
 * @brief  Counter used to inject occasional HAL_BUSY responses.
 *         Every I2C_BUSY_INJECT_INTERVAL probes, one probe returns HAL_BUSY
 *         on the first attempt (before retrying), mimicking real bus contention.
 */
static uint32_t s_probe_count = 0U;

/** @brief Inject a HAL_BUSY every N probes (first attempt only). */
#define I2C_BUSY_INJECT_INTERVAL  15U

/* =========================================================================
 * HAL Function Implementations
 * =========================================================================*/

HAL_StatusTypeDef HAL_Init(void)
{
    g_mock_tick_ms = 0U;
    return HAL_OK;
}

uint32_t HAL_GetTick(void)
{
    /* Advance simulated time to make timing results non-trivial */
    g_mock_tick_ms += 5U;
    return g_mock_tick_ms;
}

void HAL_Delay(uint32_t Delay)
{
    g_mock_tick_ms += Delay;
}

HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart,
                                    const uint8_t       *pData,
                                    uint16_t             Size,
                                    uint32_t             Timeout)
{
    (void)huart;
    (void)Timeout;

    if (pData == NULL) {
        return HAL_ERROR;
    }

    /* In simulation, write directly to stdout (replaces real UART peripheral) */
    fwrite(pData, 1, Size, stdout);
    fflush(stdout);

    return HAL_OK;
}

HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *hi2c,
                                         uint16_t            DevAddress,
                                         uint32_t            Trials,
                                         uint32_t            Timeout)
{
    (void)Timeout;

    if (hi2c == NULL) {
        return HAL_ERROR;
    }

    s_probe_count++;

    /*
     * Simulate occasional bus-busy condition on the FIRST trial.
     * The scanner's retry logic (Trials > 1) handles this transparently,
     * but the caller can detect HAL_BUSY and log a warning if it propagates.
     * Here we inject BUSY every I2C_BUSY_INJECT_INTERVAL probes.
     */
    if ((s_probe_count % I2C_BUSY_INJECT_INTERVAL) == 0U) {
        g_mock_tick_ms += 2U;   /* simulate arbitration-loss delay */
        return HAL_BUSY;
    }

    /* Simulate per-trial delay to mimic bus timing */
    g_mock_tick_ms += (Trials * 2U);

    /* Check against simulated device whitelist */
    for (size_t i = 0; i < SIMULATED_DEVICE_COUNT; i++) {
        if (s_simulated_devices[i] == DevAddress) {
            return HAL_OK;
        }
    }

    return HAL_ERROR;
}
