# CLAUDE.md

Context for Claude Code sessions, both local (VS Code / CLI) and cloud.

## Project
A fork of Espressif **ESP-Drone**: Wi-Fi quadcopter firmware whose flight stack is ported from Bitcraze Crazyflie (GPL-3.0). It is written in C on **ESP-IDF** with FreeRTOS. This fork targets small ESP32-S3 boards (Seeed XIAO ESP32S3, ESP32-S3 SuperMini) and adds camera streaming for the XIAO ESP32S3 Sense.

## Toolchain
- **ESP-IDF v5.0** (`release/v5.0`). Install it with the VS Code "ESP-IDF" extension or `git clone -b release/v5.0 --recursive https://github.com/espressif/esp-idf && ./install.sh esp32s3`.
- IDF 5.1+ (GCC 12) fails to build the Crazyflie code (`-Werror=stringop-overflow` in `crtp_commander_generic.c`). This was verified with v5.1.4.
- All configs were verified to build on v5.0.7.
- IDF ≥ 5.4 also breaks camera SCCB sharing of I2C1.
- Managed components (`espressif/esp-now`, `espressif/esp32-camera`) are fetched from components.espressif.com on the first build.

## Build configs (full `sdkconfig` files, committed per board)
| File | Board |
|---|---|
| `sdkconfig.xiao` | XIAO ESP32S3 drone |
| `sdkconfig.xiao_sense` | XIAO ESP32S3 Sense + camera stream |
| `sdkconfig.supermini` | ESP32-S3 SuperMini drone (branch `esp32supermini`) |

```bash
cp sdkconfig.xiao_sense sdkconfig    # pick a board
idf.py set-target esp32s3            # once
idf.py build flash monitor
```

## Layout
- `main/`: entry point and `Kconfig.projbuild` (all drone pin/board options under "ESPDrone Config")
- `components/core/crazyflie/`: flight stack
  - `modules/src/system.c`: boot sequence; the camera init is hooked here
  - `hal/src/sensors_mpu6050_hm5883L_ms5611.c`: IMU and deck probing
- `components/drivers/general/wifi/wifi_esp32.c`:
  - soft-AP `192.168.43.42` and the UDP CRTP link (port 2390)
  - ESP-NOW joystick injection into `udpDataRx`
- `components/drivers/general/camera/`: OV2640 init (`camera_setup.c`) and MJPEG server on `:81/stream.jpg` (`camera_http.c`). Kconfig menu "ESPDrone Camera".
- `components/drivers/i2c_bus/`: legacy I2C driver; I2C0 = IMU, I2C1 = deck/EEPROM (shared with the camera SCCB on the Sense)
- `components/config/include/config.h`: task priorities and stack sizes

## XIAO ESP32S3 (Sense) pin map
| Function | GPIO |
|---|---|
| Motors M1–M4 | 4, 2, 1, 3 |
| I2C0 (MPU6050) | SDA 8, SCL 9 |
| MPU INT | 7 |
| Battery ADC | 5 |
| LEDs | B43, G6, R21 |

Sense camera pins (fixed by the board):

| Signal | GPIO |
|---|---|
| XCLK | 10 |
| SIOD | 40 |
| SIOC | 39 |
| D0–D7 | 15, 17, 18, 16, 14, 12, 11, 48 |
| VSYNC | 38 |
| HREF | 47 |
| PCLK | 13 |

On Sense builds:
- the buzzer is off
- I2C1 runs on 40/39, shared with the camera
- the flow deck is compiled out (`CONFIG_ENABLE_FLOW_DECK` depends on `!SPIRAM_MODE_OCT`)

LEDC: the motors use timer 0, the buzzer timer 1, and the camera XCLK timer 2.

## Branches
- `master`: upstream esp-drone
- `esp32xiao`, `esp32supermini`: board ports
- `claude/ide-sdk-requirements-xs32s2`: `esp32xiao` + camera streaming (Phase 1)

## Plans / roadmap
- `docs/plans/camera-stream-plan.md`: Phase 1, camera streaming (done; hardware test pending)
- `docs/plans/web-ui-plan.md`: Phase 2, a browser UI with live video and joystick/gyroscope control replacing the phone apps (not started)

## Conventions
- Keep board-specific behaviour behind Kconfig options, not `#ifdef BOARD` in C files.
- New features must not break `sdkconfig.xiao` / `sdkconfig.supermini` builds. Build all configs before pushing.
- A failed camera or other optional peripheral must never fail the flight self-test.
