/**
 * @file    i2c_scanner.c
 * @brief   I2C bus scanner with bus-busy retry, per-address probe log, and summary table.
 *
 * Iterates through valid 7-bit I2C addresses (0x08–0x77) and probes each using
 * HAL_I2C_IsDeviceReady. HAL_BUSY responses trigger a retry with a WARN message.
 * Found devices are collected and displayed in a formatted summary table at the end.
 *
 * Simulation: HAL_OK returned only for 0x3C (SSD1306) and 0x68 (MPU-6050).
 *             HAL_BUSY injected every ~15 probes to simulate bus contention.
 *
 * Hardware interactions are simulated.
 */

#include "i2c_scanner.h"
#include "debug_log.h"
#include "error_handler.h"
#include "mock_hal.h"
#include <stdio.h>
#include <string.h>

/* =========================================================================
 * Known Device Table (for annotation of scan results)
 * =========================================================================*/

static const I2C_KnownDevice_t s_known_devices[] = {
    { 0x3C, "SSD1306 OLED Display"       },
    { 0x3D, "SSD1306 OLED Display (alt)" },
    { 0x48, "ADS1115 ADC / TMP102"       },
    { 0x50, "AT24Cxx EEPROM"             },
    { 0x57, "MAX30102 Heart Rate"        },
    { 0x68, "MPU-6050 IMU (AD0=GND)"    },
    { 0x69, "MPU-6050 IMU (AD0=VCC)"    },
    { 0x76, "BMP280 Pressure Sensor"     },
    { 0x77, "BMP280 Pressure (alt)"      },
};

#define KNOWN_DEVICE_COUNT (sizeof(s_known_devices) / sizeof(s_known_devices[0]))

/* =========================================================================
 * Private Helpers
 * =========================================================================*/

static const I2C_KnownDevice_t *priv_lookup_device(uint8_t addr)
{
    for (size_t i = 0; i < KNOWN_DEVICE_COUNT; i++) {
        if (s_known_devices[i].address == addr) {
            return &s_known_devices[i];
        }
    }
    return NULL;
}

/* =========================================================================
 * Public API
 * =========================================================================*/

HAL_StatusTypeDef I2C_Scanner_ScanBus(I2C_HandleTypeDef *hi2c,
                                       uint8_t           *found_count)
{
    /* --- Defensive null check --- */
    if (hi2c == NULL) {
        LOG_ERROR("I2C_Scanner_ScanBus: null hi2c handle.");
        ERROR_Report(ERR_NULL_POINTER, "I2C_Scanner_ScanBus");
        return HAL_ERROR;
    }

    /* Buffers for building the summary table after the scan */
    uint8_t found_addrs[I2C_SCAN_MAX_DEVICES];
    char    found_names[I2C_SCAN_MAX_DEVICES][32];
    uint8_t count      = 0;
    uint8_t busy_count = 0;

    LOG_INFO("============================================");
    LOG_INFO("I2C Bus Scanner  |  STM32L476RG  [SIM]");
    LOG_INFO("Probing addresses 0x%02X to 0x%02X ...",
             I2C_SCAN_ADDR_MIN, I2C_SCAN_ADDR_MAX);
    LOG_INFO("============================================");

    for (uint8_t addr = I2C_SCAN_ADDR_MIN; addr <= I2C_SCAN_ADDR_MAX; addr++) {
        /*
         * HAL convention: 7-bit address shifted left by 1 for the write byte.
         *   0x3C -> 0x78, 0x68 -> 0xD0
         */
        uint16_t hal_addr = (uint16_t)(addr << 1);

        HAL_StatusTypeDef result = HAL_I2C_IsDeviceReady(
            hi2c, hal_addr, I2C_SCAN_TRIALS, I2C_SCAN_TIMEOUT_MS);

        /* ---- Simulated bus-busy: retry once with a WARN message ---- */
        if (result == HAL_BUSY) {
            busy_count++;
            LOG_WARN("  0x%02X: I2C bus busy, retrying... (arbitration lost)", addr);
            g_mock_tick_ms += 3U;   /* simulated back-off */
            result = HAL_I2C_IsDeviceReady(
                hi2c, hal_addr, I2C_SCAN_TRIALS, I2C_SCAN_TIMEOUT_MS);
        }

        if (result == HAL_OK) {
            const I2C_KnownDevice_t *dev  = priv_lookup_device(addr);
            const char              *name = (dev != NULL) ? dev->name : "Unknown device";

            LOG_INFO("  Probing 0x%02X ... ACK  <- %-28s [FOUND]", addr, name);

            if (count < I2C_SCAN_MAX_DEVICES) {
                found_addrs[count] = addr;
                snprintf(found_names[count], sizeof(found_names[count]), "%s", name);
                count++;
            } else {
                LOG_WARN("Max device limit (%d) reached. Halting scan.",
                         I2C_SCAN_MAX_DEVICES);
                break;
            }
        } else {
            /* NACK or unrecoverable BUSY — address not populated */
            LOG_INFO("  Probing 0x%02X ... NACK", addr);
        }
    }

    /* ----------------------------------------------------------------
     * Summary Table
     * ---------------------------------------------------------------- */
    LOG_INFO("============================================");
    LOG_INFO("  I2C SCAN SUMMARY");
    LOG_INFO("  %-6s  %-30s", "Addr", "Device");
    LOG_INFO("  ------  ------------------------------");

    if (count == 0) {
        LOG_INFO("  (no devices found)");
    } else {
        for (uint8_t i = 0; i < count; i++) {
            LOG_INFO("  0x%02X    %-30s", found_addrs[i], found_names[i]);
        }
    }

    LOG_INFO("  ------  ------------------------------");
    LOG_INFO("  Total found : %d device(s)", count);
    LOG_INFO("  Bus retries : %d event(s)", busy_count);
    LOG_INFO("============================================");

    if (count == 0) {
        LOG_WARN("No devices responded. Check bus connections.");
        ERROR_Report(ERR_I2C_DEVICE_NOT_FOUND, "No I2C devices found");
    }

    if (found_count != NULL) {
        *found_count = count;
    }

    return HAL_OK;
}

HAL_StatusTypeDef I2C_Scanner_PingDevice(I2C_HandleTypeDef *hi2c, uint8_t address)
{
    if (hi2c == NULL) {
        LOG_ERROR("I2C_Scanner_PingDevice: null hi2c handle.");
        return HAL_ERROR;
    }

    uint16_t          hal_addr = (uint16_t)(address << 1);
    HAL_StatusTypeDef result   = HAL_I2C_IsDeviceReady(
        hi2c, hal_addr, I2C_SCAN_TRIALS, I2C_SCAN_TIMEOUT_MS);

    if (result == HAL_BUSY) {
        LOG_WARN("Ping 0x%02X -> BUSY (bus contention on verify)", address);
        result = HAL_I2C_IsDeviceReady(hi2c, hal_addr, I2C_SCAN_TRIALS, I2C_SCAN_TIMEOUT_MS);
    }

    if (result == HAL_OK) {
        const I2C_KnownDevice_t *dev = priv_lookup_device(address);
        LOG_INFO("Ping 0x%02X -> ACK  [%s]",
                 address,
                 (dev != NULL) ? dev->name : "Unknown");
    } else {
        LOG_WARN("Ping 0x%02X -> NACK (device absent or not responding)", address);
    }

    return result;
}
