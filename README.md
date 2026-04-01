# Embedded Debugging Toolkit

> **Hardware interactions are simulated. No physical hardware is required.**
> This toolkit is designed for development, testing, and portfolio demonstration
> on STM32L476RG without a connected Nucleo board.

---

## Overview

A modular, reusable C debugging library for STM32L476RG following STM32 HAL conventions.

| Module | Files | Description |
|---|---|---|
| Debug Logging | `debug_log.h/.c` | Tiered UART log output with runtime level control |
| Error Handling | `error_handler.h/.c` | Error codes, string descriptors, LED indication |
| I2C Scanner | `i2c_scanner.h/.c` | Bus scan with retries, annotation, summary table |
| Timing Macros | `timing.h/.c` | Execution-time profiling via `HAL_GetTick()` |
| Mock HAL | `mock_hal.h/.c` | STM32 HAL stub — simulates UART, I2C, tick |

---

## Project Structure

```
embedded-debugging-toolkit/
├── Inc/
│   ├── mock_hal.h          # Simulated STM32 HAL types and functions
│   ├── debug_log.h         # Logging API, level macros, runtime filter
│   ├── error_handler.h     # Error codes and reporting API
│   ├── i2c_scanner.h       # I2C bus scan API
│   └── timing.h            # Timing macros and functions
├── Src/
│   ├── mock_hal.c          # HAL stubs (stdout = UART, I2C whitelist, bus-busy injection)
│   ├── debug_log.c         # Formatted log engine with timestamp + file:line prefix
│   ├── error_handler.c     # Error table + simulated LED indication
│   ├── i2c_scanner.c       # Per-address probe, bus-busy retry, summary table
│   ├── timing.c            # Elapsed time logger
│   └── main.c              # Integration demo
├── logs/
│   └── scan_output.log     # Captured run output (generated at runtime)
└── README.md
```

---

## Simulation Rules

| Aspect | Simulation Behavior |
|---|---|
| UART output | `fwrite` to stdout (captured via `tee` to log file) |
| `HAL_GetTick()` | Simulated counter, increments on every call |
| I2C device presence | Only `0x3C` (SSD1306) and `0x68` (MPU-6050) return ACK |
| Bus-busy injection | Every ~15th probe returns `HAL_BUSY` → scanner retries + logs `WARN` |
| LED indication | Logged as `WARN` messages describing blink pattern |
| `HAL_Delay()` | Advances the internal tick counter only |

---

## Quick Start

### STM32CubeIDE Integration

1. Copy `Inc/` and `Src/` into your CubeIDE project (exclude `mock_hal.h/.c`).
2. Replace `#include "mock_hal.h"` with `#include "stm32l4xx_hal.h"`.
3. Initialize `huart2` and `hi2c1` via `MX_USART2_UART_Init()` and `MX_I2C1_Init()`.

---

## Feature: Debug Log Level Control

Control which severity levels are emitted at runtime — no recompile needed:

```c
DEBUG_SetMinLevel(LOG_LEVEL_INFO);   // All messages (default)
DEBUG_SetMinLevel(LOG_LEVEL_WARN);   // Suppress INFO — keep WARN + ERROR only
DEBUG_SetMinLevel(LOG_LEVEL_ERROR);  // Suppress INFO + WARN — errors only
```

Query the active level:
```c
LogLevel_t lvl = DEBUG_GetMinLevel();
```

---

## Feature: I2C Bus Scanner

Probes every address from `0x08` to `0x77`, logs each result, handles bus-busy with a retry, and prints a summary table at the end.

**Sample output (excerpt):**

```text
============================================
I2C Bus Scanner  |  STM32L476RG  [SIM]
Probing addresses 0x08 to 0x77 ...
============================================
  Probing 0x08 ... NACK
  ...
  0x24: I2C bus busy, retrying... (arbitration lost)
  Probing 0x24 ... NACK
  ...
  Probing 0x3C ... ACK  <- SSD1306 OLED Display         [FOUND]
  ...
  Probing 0x68 ... ACK  <- MPU-6050 IMU (AD0=GND)       [FOUND]
  ...
============================================
  I2C SCAN SUMMARY
  Addr    Device
  ------  ------------------------------
  0x3C    SSD1306 OLED Display
  0x68    MPU-6050 IMU (AD0=GND)
  ------  ------------------------------
  Total found : 2 device(s)
  Bus retries : 7 event(s)
============================================
```

---

## API Reference

### `debug_log.h`

```c
void       DEBUG_LogInit(UART_HandleTypeDef *huart);
void       DEBUG_SetMinLevel(LogLevel_t level);   // Runtime level filter
LogLevel_t DEBUG_GetMinLevel(void);

LOG_INFO("msg %d", val);
LOG_WARN("msg %s", str);
LOG_ERROR("msg 0x%02X", code);
```

### `error_handler.h`

```c
void        ERROR_Initialize(void);
void        ERROR_Report(ErrorCode_t code, const char *details);
const char *ERROR_CodeToString(ErrorCode_t code);
ErrorCode_t ERROR_GetLastCode(void);
```

### `i2c_scanner.h`

```c
// Full bus sweep (0x08–0x77) with retry, annotation, summary table
HAL_StatusTypeDef I2C_Scanner_ScanBus(I2C_HandleTypeDef *hi2c, uint8_t *found_count);

// Single address check
HAL_StatusTypeDef I2C_Scanner_PingDevice(I2C_HandleTypeDef *hi2c, uint8_t address);
```

### `timing.h`

```c
TIMING_MEASURE_START(tag);      // Capture start tick
TIMING_MEASURE_STOP(tag);       // Log elapsed time

uint32_t TIMING_GetTimestamp(void);
void     TIMING_LogElapsed(const char *label, uint32_t start_tick);
```

---

## Design Principles

- **HAL-style API**: Mirrors STM32 HAL naming for seamless real-hardware porting.
- **Defensive programming**: Null pointer checks on all public APIs.
- **Modular**: Each module is independently usable with minimal dependencies.
- **Simulation-first**: Runs without hardware for CI and portfolio demonstration.
- **Bus-busy resilience**: I2C scanner automatically retries on `HAL_BUSY` with a `WARN` log.
