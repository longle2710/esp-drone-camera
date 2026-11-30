# Plan (Phase 1): camera MJPEG streaming on the XIAO ESP32S3 Sense drone

Status: **implemented on branch `claude/ide-sdk-requirements-xs32s2`**. The firmware compiles, but nothing has been tested on hardware yet; see the checklist at the bottom.
Next phase: [web-ui-plan.md](web-ui-plan.md)

## Context
An earlier fork of this drone was based on
[NelsenEW/espdrone-nh](https://github.com/NelsenEW/espdrone-nh), which can stream camera video over HTTP. That repo has diverged a lot from this one:

- its Crazyflie core is renamed to `espdrone`
- it targets IDF 4.x
- it vendors a 2021 `esp32-camera` that builds only on ESP32

So **only the camera streaming feature** was ported. The base is the `esp32xiao` branch (Seeed XIAO ESP32S3 drone), and the new hardware target is the **XIAO ESP32S3 Sense**, which is the same board plus the OV2640/OV3660 camera expansion board.

## What NH had, and where it lives now
| espdrone-nh | this repo |
|---|---|
| `components/core/espdrone/modules/src/camera_setup.c` | `components/drivers/general/camera/camera_setup.c` |
| `components/drivers/general/wifi/http.c` | `components/drivers/general/camera/camera_http.c` |
| hard-coded NH pins in `camera_setup.h` | menuconfig: *ESPDrone Camera → Camera pins* |
| vendored `components/lib/esp32-camera` | managed component `espressif/esp32-camera` (`idf_component.yml`) |
| `cameraInit()` in `system.c` | same, after `configblockInit()`; failure is non-fatal |
| httpd started on AP station connect | same, and the server stops when the last station leaves |

## Pin plan (XIAO ESP32S3 Sense)
Drone pins are unchanged from `sdkconfig.xiao`:

| Function | GPIO |
|---|---|
| Motors M1–M4 | 4, 2, 1, 3 |
| I2C0 (MPU6050) | SDA 8, SCL 9 |
| MPU INT | 7 |
| Battery ADC | 5 |
| LEDs | blue 43, green 6, red 21 |

The camera is wired by the Sense board:

| Signal | GPIO |
|---|---|
| XCLK | 10 |
| SIOD | 40 |
| SIOC | 39 |
| D0–D7 | 15, 17, 18, 16, 14, 12, 11, 48 |
| VSYNC | 38 |
| HREF | 47 |
| PCLK | 13 |

Three pin conflicts had to be resolved:
1. **Buzzer 39/38** shares pins with camera SIOC/VSYNC, so the buzzer is turned off in `sdkconfig.xiao_sense`.
2. **I2C1** (EEPROM and decks) was on 40/41. The S3 has only two I2C controllers and both are already used, so I2C1 now runs on **SDA 40 / SCL 39** and the camera shares it (`pin_sccb_sda = -1`, `sccb_i2c_port = 1`). This needs esp32-camera < 2.2 and IDF < 5.4, where SCCB still uses the legacy I2C driver.
3. **Flow-deck SPI 34–37** overlaps the octal PSRAM pins. `CONFIG_ENABLE_FLOW_DECK` (sensors config) depends on `!SPIRAM_MODE_OCT`, so the PMW3901 probe is compiled out of camera builds.

LEDC allocation: the motors use timer 0 (channels 4–7), the buzzer uses timer 1 (channel 0), and the camera XCLK uses timer 2 (channel 2).

## Checklist
- [x] `components/drivers/general/camera` component (Kconfig, setup, MJPEG server on port 81)
- [x] Hooks in `system.c` and `wifi_esp32.c`; `camera` added to REQUIRES
- [x] Flow deck gated with `CONFIG_ENABLE_FLOW_DECK`
- [x] `sdkconfig.xiao_sense` (camera on, octal PSRAM, buzzer off, I2C1 on 40/39)
- [x] Docs: `docs/camera_stream.md`, README, `CLAUDE.md`
- [x] Build check on ESP-IDF v5.0.7 with esp32-camera 2.0.15 and esp-now 2.5.4:
  - `sdkconfig.xiao_sense` links: app 0xF0ED0, 36% free in the 1.5 MB partition
  - `sdkconfig.xiao` and `sdkconfig.supermini` still link: 15% free
  - (ESP-IDF v5.1.4 fails on the *existing* code in `crtp_commander_generic.c`, so stay on 5.0)
- [ ] **Hardware test:** flash, join `ESP-DRONE_xxxx`, open `http://192.168.43.42:81/stream.jpg`
- [ ] **Hardware test:** IMU/I2C0 OK, motors spin, self-test passes while streaming
- [ ] Tune frame size, JPEG quality and fps against control latency during real flights
