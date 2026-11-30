# Plan (Phase 2, future): web UI with live camera and phone-tilt control

Status: **not started.** Begin only after Phase 1 ([camera-stream-plan.md](camera-stream-plan.md)) has been flight-tested.

## Goal
Replace the ESP-Drone iOS/Android apps, which have no camera view, with a single web page served by the drone itself:

1. Join the `ESP-DRONE_xxxx` Wi-Fi network.
2. Open `http://192.168.43.42/`.
3. See the live camera feed with flight controls overlaid.

You can fly with on-screen joysticks or by **tilting the phone** (gyroscope → pitch/roll). No app install is needed, and it works on iOS, Android and desktop.

## Design

### 1. Two HTTP servers, so the stream never blocks control
The MJPEG handler loops inside an httpd worker for as long as a client watches. Phase 1 therefore already runs the stream on its own httpd instance on **port 81** (`/stream.jpg`). The UI and control server goes on **port 80**.

### 2. Static UI from flash
- New component `components/drivers/general/webui/`.
- `index.html`, `app.js` and `style.css` are gzipped and embedded with `EMBED_FILES`, then served from `/` with `Content-Encoding: gzip`.
- Plain vanilla JS with no build step, to keep the bundle small and avoid a toolchain.

### 3. Control over WebSocket
Browsers can't send UDP, so set `CONFIG_HTTPD_WS_SUPPORT=y` and register `/ws` on the port-80 server.

- **Page → drone**, at about 25–50 Hz: `{roll, pitch, yawRate, thrust, armed}`, as a binary frame of 4 floats + 1 u16 + flags.
- **Firmware:** convert the setpoint into a CRTP commander packet (port 3 `CRTP_PORT_SETPOINT`, the same RPYT format the phone apps send). Push it into the existing `udpDataRx` queue in `components/drivers/general/wifi/wifi_esp32.c`.
  - Precedent: `espnow_ctrl_data_cb()` already injects ESP-NOW joystick packets into that queue.
  - The commander, the stabilizer and the existing setpoint timeout therefore stay untouched.
- **Drone → page**, at about 5–10 Hz: battery voltage (`pmGetBatteryVoltage()`), roll/pitch/yaw from the stabilizer state, link quality and armed state.

### 4. Gyroscope control
- Read `DeviceOrientationEvent` `beta`/`gamma` and map them to pitch/roll setpoints:
  - deadzone (around 3°)
  - clamp to a max angle (around 20°)
  - expo curve
  - a **"Calibrate level"** button that stores the phone's neutral pose
- Thrust and yaw stay on an on-screen slider/stick.
- On iOS, `DeviceOrientationEvent.requestPermission()` must be called from a user tap.
- **iOS Safari and Android Chrome expose motion sensors only in a secure context (HTTPS).** Options:
  - **Preferred:** `esp_https_server` with a self-signed cert. Generate it once into `components/drivers/general/webui/certs/`; it must not be the same key in every build if this is ever shared. The user accepts the certificate warning once, and the page then runs on `https://192.168.43.42/` with `wss://`. The extra TLS RAM is fine because PSRAM is present.
  - **Fallback:** joysticks-only mode over plain HTTP.

### 5. Safety (must-haves)
- An explicit **ARM** control. A **KILL** button that is always visible sends thrust 0 and disarms.
- Firmware watchdog: if no WebSocket setpoint arrives for 500 ms, send zero thrust. The tab being hidden, closed or locked triggers the same zero-thrust path.
- One controlling client at a time; any other connection is view-only.
- Gyro mode is disabled until it has been calibrated. Thrust never comes from tilt.
- Bench-test with props off.

### 6. Layout
- A full-screen video background: `<img src="http://192.168.43.42:81/stream.jpg">`. When the page is served over HTTPS, the stream must also be HTTPS or proxied, or mixed content will block it. Plan for that: either serve the stream from the HTTPS server too, or use a `ws` binary JPEG channel.
- Overlay: left stick (thrust/yaw), right stick or tilt (pitch/roll), a battery/link HUD, ARM/KILL, and gyro on/off/calibrate.
- Landscape-first; `navigator.wakeLock` keeps the screen on; fullscreen API.

## Files expected to change
- New: `components/drivers/general/webui/{CMakeLists.txt,Kconfig,webui.c,include/webui.h,www/*}`
- `components/drivers/general/wifi/wifi_esp32.c`: expose a `wifiInjectCrtp(const uint8_t*, size_t)` helper (wraps `xQueueSend(udpDataRx, ...)`)
- `components/core/crazyflie/modules/src/system.c`: `webuiInit()` after the camera init
- `sdkconfig.xiao_sense`: `CONFIG_HTTPD_WS_SUPPORT=y`, HTTPS server options

## Verification
1. Desktop browser: the video plays while joystick input reaches the commander (check the serial log, or cfclient's log of `stabilizer.roll`, etc.).
2. iOS Safari and Android Chrome: the permission prompt works, tilt moves roll/pitch, and the calibrate button zeroes it.
3. Close or background the tab: the motors stop within 500 ms (props off).
4. A second phone connects and is view-only.
5. Measure the latency impact of the stream on control, and pick default resolution/fps.
