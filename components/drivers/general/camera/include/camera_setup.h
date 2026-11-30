/*
 * Camera initialisation for the ESP-Drone.
 * Ported from NelsenEW/espdrone-nh (components/core/espdrone/modules/src/camera_setup.c).
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 */
#ifndef CAMERA_SETUP_H_
#define CAMERA_SETUP_H_

#include <stdbool.h>
#include "sdkconfig.h"
#include "esp_err.h"

#ifdef CONFIG_DRONE_CAMERA_ENABLE

/**
 * Initialise the camera sensor (pins and image settings from menuconfig).
 * Safe to call more than once.
 */
esp_err_t cameraInit(void);

/** @return true if the camera was initialised successfully. */
bool cameraTest(void);

#else

static inline esp_err_t cameraInit(void) { return ESP_OK; }
static inline bool cameraTest(void) { return true; }

#endif /* CONFIG_DRONE_CAMERA_ENABLE */

#endif /* CAMERA_SETUP_H_ */
