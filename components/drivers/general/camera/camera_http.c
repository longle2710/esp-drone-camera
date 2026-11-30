/*
 * MJPEG HTTP stream server for the ESP-Drone camera.
 * Ported from NelsenEW/espdrone-nh (components/drivers/general/wifi/http.c).
 *
 * GET http://<drone-ip>:<CONFIG_DRONE_CAMERA_STREAM_PORT>/stream.jpg returns a
 * multipart/x-mixed-replace MJPEG stream that any browser can display.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3.
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_http_server.h"
#include "esp_camera.h"

#include "camera_setup.h"
#include "camera_http.h"

#define PART_BOUNDARY "123456789000000000000987654321"
static const char *STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char *STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char *STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

static const char *TAG = "camera_http";

static httpd_handle_t server = NULL;

static esp_err_t jpg_stream_httpd_handler(httpd_req_t *req)
{
    esp_err_t res = ESP_OK;
    char part_buf[64];
    int64_t last_frame = esp_timer_get_time();

    res = httpd_resp_set_type(req, STREAM_CONTENT_TYPE);
    if (res != ESP_OK) {
        return res;
    }
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

    while (true) {
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) {
            ESP_LOGE(TAG, "Camera capture failed");
            res = ESP_FAIL;
            break;
        }

        uint8_t *jpg_buf = NULL;
        size_t jpg_len = 0;
        bool converted = false;

        if (fb->format == PIXFORMAT_JPEG) {
            jpg_buf = fb->buf;
            jpg_len = fb->len;
        } else {
            converted = frame2jpg(fb, 80, &jpg_buf, &jpg_len);
            if (!converted) {
                ESP_LOGE(TAG, "JPEG compression failed");
                esp_camera_fb_return(fb);
                res = ESP_FAIL;
                break;
            }
        }

        res = httpd_resp_send_chunk(req, STREAM_BOUNDARY, strlen(STREAM_BOUNDARY));
        if (res == ESP_OK) {
            int hlen = snprintf(part_buf, sizeof(part_buf), STREAM_PART, (unsigned int)jpg_len);
            res = httpd_resp_send_chunk(req, part_buf, hlen);
        }
        if (res == ESP_OK) {
            res = httpd_resp_send_chunk(req, (const char *)jpg_buf, jpg_len);
        }

        if (converted) {
            free(jpg_buf);
        }
        esp_camera_fb_return(fb);

        if (res != ESP_OK) {
            /* Client went away; this is the normal way a stream ends */
            break;
        }

        int64_t now = esp_timer_get_time();
        int64_t frame_ms = (now - last_frame) / 1000;
        last_frame = now;
        ESP_LOGD(TAG, "MJPEG: %uKB %" PRId64 "ms (%.1ffps)",
                 (unsigned int)(jpg_len / 1024), frame_ms,
                 frame_ms > 0 ? 1000.0 / frame_ms : 0.0);
    }

    return res;
}

static const httpd_uri_t uri_handler_jpg = {
    .uri = "/stream.jpg",
    .method = HTTP_GET,
    .handler = jpg_stream_httpd_handler,
};

void cameraHttpStart(void)
{
    if (server != NULL) {
        return;
    }
    if (!cameraTest()) {
        ESP_LOGW(TAG, "Camera not initialised, stream server not started");
        return;
    }

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.server_port = CONFIG_DRONE_CAMERA_STREAM_PORT;
    /* Separate control port so a future web UI server on :80 can coexist */
    config.ctrl_port = 32768 + CONFIG_DRONE_CAMERA_STREAM_PORT;
    /* Keep the network side on core 0 and below the flight-critical tasks */
    config.core_id = 0;
    config.task_priority = 1;
    config.max_open_sockets = 2;
    config.lru_purge_enable = true;

    ESP_LOGI(TAG, "Starting MJPEG stream server on port %d", config.server_port);
    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_register_uri_handler(server, &uri_handler_jpg);
    } else {
        ESP_LOGE(TAG, "Error starting stream server");
        server = NULL;
    }
}

void cameraHttpStop(void)
{
    if (server != NULL) {
        ESP_LOGI(TAG, "Stopping MJPEG stream server");
        httpd_stop(server);
        server = NULL;
    }
}
