/**
 * @file    i2c_scanner.h
 * @brief   I2C bus scanner with simulated device detection.
 *
 * Scans I2C address space 0x01–0x7F and reports active devices via the
 * debug logging system. In simulation mode, devices at 0x3C (OLED/SSD1306)
 * and 0x68 (MPU-6050 IMU) are mocked as always present.
 *
 * Hardware interactions are simulated via mock_hal.h.
 *
 * Usage:
 *   uint8_t count = 0;
 *   I2C_Scanner_ScanBus(&hi2c1, &count);
 */

#ifndef I2C_SCANNER_H
#define I2C_SCANNER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "mock_hal.h"

/* =========================================================================
 * Configuration
 * =========================================================================*/

/** @brief Start address for bus scan (7-bit). Reserved addresses below 0x08 are skipped. */
#define I2C_SCAN_ADDR_MIN   0x08U

/** @brief End address for bus scan (7-bit). */
#define I2C_SCAN_ADDR_MAX   0x77U

/** @brief Number of probe retry attempts per address before marking as absent. */
#define I2C_SCAN_TRIALS     2U

/** @brief Per-address probe timeout in milliseconds. */
#define I2C_SCAN_TIMEOUT_MS 5U

/** @brief Maximum number of devices to record in the result buffer. */
#define I2C_SCAN_MAX_DEVICES 10U

/* =========================================================================
 * Simulated Device Table
 * =========================================================================*/

/**
 * @brief Well-known simulated device descriptors.
 *        Used to annotate scan results with device names.
 */
typedef struct {
    uint8_t     address;   /*!< 7-bit I2C address */
    const char *name;      /*!< Human-readable device description */
} I2C_KnownDevice_t;

/* =========================================================================
 * API Functions
 * =========================================================================*/

/**
 * @brief  Perform a full scan of the I2C bus.
 *         Iterates through each valid address, probes with HAL_I2C_IsDeviceReady,
 *         and logs found devices. Annotates addresses matching the known-device table.
 * @param  hi2c        Pointer to an initialized I2C handle. Must not be NULL.
 * @param  found_count Pointer to a uint8_t that receives the number of devices found.
 *                     May be NULL if count is not needed.
 * @retval HAL_OK    if scan completed successfully (even if no devices found).
 * @retval HAL_ERROR if hi2c is NULL or an internal fault occurred.
 */
HAL_StatusTypeDef I2C_Scanner_ScanBus(I2C_HandleTypeDef *hi2c,
                                      uint8_t           *found_count);

/**
 * @brief  Check for a single specific address on the I2C bus.
 * @param  hi2c     Pointer to an initialized I2C handle. Must not be NULL.
 * @param  address  7-bit target address.
 * @retval HAL_OK    if device acknowledged.
 * @retval HAL_ERROR if address not acknowledged.
 */
HAL_StatusTypeDef I2C_Scanner_PingDevice(I2C_HandleTypeDef *hi2c, uint8_t address);

#ifdef __cplusplus
}
#endif

#endif /* I2C_SCANNER_H */
