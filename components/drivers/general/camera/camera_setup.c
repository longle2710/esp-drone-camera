/*
 * Camera initialisation for the ESP-Drone.
 * Ported from NelsenEW/espdrone-nh (components/core/espdrone/modules/src/camera_setup.c),
 * adapted to esp32-camera 2.x, ESP32-S3 and menuconfig-selectable pins.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 */
#include <stdbool.h>
#include "esp_log.h"
#include "esp_camera.h"
#include "driver/ledc.h"

#include "camera_setup.h"

#ifdef CONFIG_DRONE_CAMERA_SCCB_SHARE_I2C1
#include "i2cdev.h"
#include "driver/i2c.h"
#endif

static const char *TAG = "camera_setup";
static bool isInit = false;

#if defined(CONFIG_DRONE_CAMERA_FRAME_QQVGA)
#define DRONE_CAMERA_FRAME_SIZE FRAMESIZE_QQVGA
#elif defined(CONFIG_DRONE_CAMERA_FRAME_CIF)
#define DRONE_CAMERA_FRAME_SIZE FRAMESIZE_CIF
#elif defined(CONFIG_DRONE_CAMERA_FRAME_VGA)
#define DRONE_CAMERA_FRAME_SIZE FRAMESIZE_VGA
#elif defined(CONFIG_DRONE_CAMERA_FRAME_SVGA)
#define DRONE_CAMERA_FRAME_SIZE FRAMESIZE_SVGA
#else
#define DRONE_CAMERA_FRAME_SIZE FRAMESIZE_QVGA
#endif

esp_err_t cameraInit(void)
{
    if (isInit) {
        return ESP_OK;
    }

    camera_config_t camera_config = {
        .pin_pwdn = CONFIG_DRONE_CAMERA_PIN_PWDN,
        .pin_reset = CONFIG_DRONE_CAMERA_PIN_RESET,
        .pin_xclk = CONFIG_DRONE_CAMERA_PIN_XCLK,
#ifdef CONFIG_DRONE_CAMERA_SCCB_SHARE_I2C1
        /* -1 tells esp32-camera to reuse an I2C port that is already installed */
        .pin_sccb_sda = -1,
        .pin_sccb_scl = -1,
        .sccb_i2c_port = I2C_NUM_1,
#else
        .pin_sccb_sda = CONFIG_DRONE_CAMERA_PIN_SIOD,
        .pin_sccb_scl = CONFIG_DRONE_CAMERA_PIN_SIOC,
#endif
        .pin_d7 = CONFIG_DRONE_CAMERA_PIN_D7,
        .pin_d6 = CONFIG_DRONE_CAMERA_PIN_D6,
        .pin_d5 = CONFIG_DRONE_CAMERA_PIN_D5,
        .pin_d4 = CONFIG_DRONE_CAMERA_PIN_D4,
        .pin_d3 = CONFIG_DRONE_CAMERA_PIN_D3,
        .pin_d2 = CONFIG_DRONE_CAMERA_PIN_D2,
        .pin_d1 = CONFIG_DRONE_CAMERA_PIN_D1,
        .pin_d0 = CONFIG_DRONE_CAMERA_PIN_D0,
        .pin_vsync = CONFIG_DRONE_CAMERA_PIN_VSYNC,
        .pin_href = CONFIG_DRONE_CAMERA_PIN_HREF,
        .pin_pclk = CONFIG_DRONE_CAMERA_PIN_PCLK,

        .xclk_freq_hz = CONFIG_DRONE_CAMERA_XCLK_FREQ,
        /* Motors use LEDC timer 0 (ch 4-7), the buzzer uses timer 1 (ch 0) */
        .ledc_timer = LEDC_TIMER_2,
        .ledc_channel = LEDC_CHANNEL_2,

        .pixel_format = PIXFORMAT_JPEG,
        .frame_size = DRONE_CAMERA_FRAME_SIZE,
        .jpeg_quality = CONFIG_DRONE_CAMERA_JPEG_QUALITY,
        .fb_count = CONFIG_DRONE_CAMERA_FB_COUNT,
#ifdef CONFIG_SPIRAM
        .fb_location = CAMERA_FB_IN_PSRAM,
#else
        .fb_location = CAMERA_FB_IN_DRAM,
#endif
        /* Always stream the newest frame; never queue stale ones */
        .grab_mode = CAMERA_GRAB_LATEST,
    };

#ifdef CONFIG_DRONE_CAMERA_SCCB_SHARE_I2C1
    /* Make sure the shared deck bus (I2C1) driver is installed before the
     * camera tries to use it. i2cdevInit() is a no-op if already done. */
    i2cdevInit(I2C1_DEV);
#endif

    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed: %s (0x%x)", esp_err_to_name(err), err);
        return err;
    }

    sensor_t *s = esp_camera_sensor_get();
    if (s != NULL) {
        ESP_LOGI(TAG, "Camera sensor PID 0x%04x detected", s->id.PID);
#ifdef CONFIG_DRONE_CAMERA_NH_TUNING
        s->set_vflip(s, 1);
        s->set_hmirror(s, 1);
        s->set_exposure_ctrl(s, 0);
        s->set_gain_ctrl(s, 0);
        s->set_aec_value(s, 75);
        s->set_agc_gain(s, 4);
        s->set_contrast(s, 1);
        s->set_aec2(s, 0);
        s->set_ae_level(s, -2);
#endif
    }

    isInit = true;
    return ESP_OK;
}

bool cameraTest(void)
{
    return isInit;
}
