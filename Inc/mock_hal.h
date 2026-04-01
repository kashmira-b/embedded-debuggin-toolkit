/**
 * @file    mock_hal.h
 * @brief   Simulated STM32 HAL layer for hardware-independent development.
 *
 * NOTE: This file replaces the real stm32l4xx_hal.h for simulation purposes.
 *       Hardware interactions are simulated. No physical hardware is required.
 *
 * @target  STM32L476RG (Simulated)
 */

#ifndef MOCK_HAL_H
#define MOCK_HAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* =========================================================================
 * HAL Type Definitions
 * =========================================================================*/

/** @brief HAL status return codes, mirroring STM32 HAL conventions. */
typedef enum {
    HAL_OK      = 0x00U,
    HAL_ERROR   = 0x01U,
    HAL_BUSY    = 0x02U,
    HAL_TIMEOUT = 0x03U
} HAL_StatusTypeDef;

/** @brief UART peripheral handle (simulated). */
typedef struct {
    void    *Instance;       /*!< UART register base address (unused in simulation) */
    uint32_t Init;           /*!< Init parameters placeholder */
} UART_HandleTypeDef;

/** @brief I2C peripheral handle (simulated). */
typedef struct {
    void    *Instance;       /*!< I2C register base address (unused in simulation) */
    uint32_t Init;           /*!< Init parameters placeholder */
} I2C_HandleTypeDef;

/* =========================================================================
 * Simulated Tick Counter
 * =========================================================================*/
extern uint32_t g_mock_tick_ms;

/* =========================================================================
 * HAL Function Declarations (Mocked)
 * =========================================================================*/

/**
 * @brief  Simulate system-level initialization.
 * @retval HAL_OK always.
 */
HAL_StatusTypeDef HAL_Init(void);

/**
 * @brief  Returns simulated system tick (milliseconds since start).
 *         Internally increments by a small amount each call to simulate time passing.
 * @retval Simulated tick value in milliseconds.
 */
uint32_t HAL_GetTick(void);

/**
 * @brief  Simulate a HAL delay by advancing the internal tick counter.
 * @param  Delay  Number of milliseconds to delay.
 */
void HAL_Delay(uint32_t Delay);

/**
 * @brief  Simulate UART byte transmission.
 *         In simulation mode, writes to stdout.
 * @param  huart   Pointer to UART handle (ignored in simulation).
 * @param  pData   Pointer to data buffer.
 * @param  Size    Number of bytes to transmit.
 * @param  Timeout Timeout in ms (ignored in simulation).
 * @retval HAL_OK on success, HAL_ERROR if pData is NULL.
 */
HAL_StatusTypeDef HAL_UART_Transmit(UART_HandleTypeDef *huart,
                                    const uint8_t *pData,
                                    uint16_t       Size,
                                    uint32_t       Timeout);

/**
 * @brief  Simulate I2C device presence check.
 *         Returns HAL_OK only for whitelisted mock addresses (0x3C, 0x68).
 * @param  hi2c       Pointer to I2C handle (ignored in simulation).
 * @param  DevAddress 7-bit device address (shifted left by 1 per HAL convention).
 * @param  Trials     Number of retry attempts (used to simulate retry logic).
 * @param  Timeout    Timeout in ms (ignored in simulation).
 * @retval HAL_OK if device is simulated as present, HAL_ERROR otherwise.
 */
HAL_StatusTypeDef HAL_I2C_IsDeviceReady(I2C_HandleTypeDef *hi2c,
                                        uint16_t            DevAddress,
                                        uint32_t            Trials,
                                        uint32_t            Timeout);

#ifdef __cplusplus
}
#endif

#endif /* MOCK_HAL_H */
