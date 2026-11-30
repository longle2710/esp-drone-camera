/*
 * MJPEG HTTP stream server for the ESP-Drone camera.
 * Ported from NelsenEW/espdrone-nh (components/drivers/general/wifi/http.c).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 */
#ifndef CAMERA_HTTP_H_
#define CAMERA_HTTP_H_

#include "sdkconfig.h"

#ifdef CONFIG_DRONE_CAMERA_ENABLE

/**
 * Start the stream server (GET /stream.jpg on CONFIG_DRONE_CAMERA_STREAM_PORT).
 * Does nothing if the camera failed to initialise or the server is already running.
 */
void cameraHttpStart(void);

/** Stop the stream server if it is running. */
void cameraHttpStop(void);

#else

static inline void cameraHttpStart(void) {}
static inline void cameraHttpStop(void) {}

#endif /* CONFIG_DRONE_CAMERA_ENABLE */

#endif /* CAMERA_HTTP_H_ */
