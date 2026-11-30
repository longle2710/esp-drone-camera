# Camera MJPEG stream (XIAO ESP32S3 Sense)

The drone can stream live JPEG video over its own Wi-Fi access point. The feature is ported from [NelsenEW/espdrone-nh](https://github.com/NelsenEW/espdrone-nh) and uses [esp32-camera](https://github.com/espressif/esp32-camera).

## Hardware
- Seeed **XIAO ESP32S3 Sense**: XIAO ESP32S3 plus the camera expansion board (OV2640 or OV3660), with 8 MB octal PSRAM.
- Drone wiring is the same as the plain XIAO build (`sdkconfig.xiao`):

| Function | GPIO |
|---|---|
| Motors M1–M4 | 4, 2, 1, 3 |
| MPU6050 I2C0 | SDA 8, SCL 9 |
| MPU INT | 7 |
| Battery ADC | 5 |
| LEDs | blue 43, green 6, red 21 |

- The camera is pre-wired by the Sense board on GPIO 10–18, 38–40, 47 and 48. Do not use those pins for anything else.
- Differences from the plain XIAO build:
  - **Buzzer is off.** Its default pins 38/39 are camera pins.
  - **I2C1 (EEPROM/deck bus) is on SDA 40 / SCL 39.** The camera's SCCB control bus shares it, because the S3 has only two I2C controllers.
  - **Flow deck (PMW3901, SPI) is not available.** Its SPI pins are used by the octal PSRAM.

## Build and flash
ESP-IDF **v5.0** (`release/v5.0`). IDF 5.0–5.3 should work. IDF ≥ 5.4 switches esp32-camera to the new I2C driver, which cannot share the bus with the drone's legacy I2C driver.

```bash
cp sdkconfig.xiao_sense sdkconfig      # or: idf.py -D SDKCONFIG=sdkconfig.xiao_sense ...
idf.py set-target esp32s3              # only needed once / after fullclean
idf.py build flash monitor
```

On the first build, the IDF Component Manager downloads `espressif/esp32-camera` and `espressif/esp-now` from components.espressif.com.

To change settings: `idf.py menuconfig` → **ESPDrone Camera**. The options are:
- enable or disable the camera
- stream port (default 81)
- frame size (default QVGA 320×240)
- JPEG quality and frame-buffer count
- XCLK frequency
- pin mapping, for a different camera board
- the optional espdrone-nh sensor tuning: flip/mirror plus fixed exposure

## Viewing the stream
1. Power the drone and join its Wi-Fi network `ESP-DRONE_<MAC>`. The password is `CONFIG_WIFI_PASSWORD`, default `12345678`.
2. Open **`http://192.168.43.42:81/stream.jpg`** in any browser, or in VLC / ffplay.

The stream server starts after the camera initialises. It restarts when a station joins and stops when the last station leaves. Flight control over UDP (the app or cfclient) keeps working at the same time.

If the camera fails to initialise, the drone still boots and flies. Look for `camera_setup` / `camera_http` messages in the serial monitor.

## Notes
- Streaming shares the Wi-Fi radio with flight control. Lower resolution or a higher JPEG quality number reduces latency.
- The stream is unauthenticated. Anyone on the drone's AP can watch.
- Future work: a full web UI with the video plus joystick/gyroscope control, replacing the phone apps. See [plans/web-ui-plan.md](plans/web-ui-plan.md).
