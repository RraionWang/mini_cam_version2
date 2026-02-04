#include "cam.h"
#include <esp_log.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <sys/param.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <inttypes.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"

#include "esp_camera.h"
#include "esp_timer.h"
#include "esp_lvgl_port.h"
#include "esp_jpeg_dec.h"
#include "esp_heap_caps.h"

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_http_server.h"

#include "iot_button.h"
#include "camera_pinout.h"

#include "ui.h"
#include "screens.h"
#include "vars.h"


static const char *TAG = "CAM_CTRL";

/* ================== WiFi ================== */
#define WIFI_SSID "RX-Bridge"
#define WIFI_PASS "RX3.14159"

/* ================== Feature Switch ================== */
#define CAM_ENABLE_WIFI_STREAM 0

/* ================== Camera Config ================== */
static camera_config_t camera_config = {
    .pin_pwdn = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK,
    .pin_sccb_sda = CAM_PIN_SIOD,
    .pin_sccb_scl = CAM_PIN_SIOC,

    .pin_d7 = CAM_PIN_D7,
    .pin_d6 = CAM_PIN_D6,
    .pin_d5 = CAM_PIN_D5,
    .pin_d4 = CAM_PIN_D4,
    .pin_d3 = CAM_PIN_D3,
    .pin_d2 = CAM_PIN_D2,
    .pin_d1 = CAM_PIN_D1,
    .pin_d0 = CAM_PIN_D0,

    .pin_vsync = CAM_PIN_VSYNC,
    .pin_href  = CAM_PIN_HREF,
    .pin_pclk  = CAM_PIN_PCLK,

    .xclk_freq_hz = 10000000,
    .ledc_timer   = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_JPEG,
    .frame_size   = FRAMESIZE_VGA,

    .jpeg_quality = 5,
    .fb_count     = 2,
    .fb_location  = CAMERA_FB_IN_PSRAM,
    .grab_mode    = CAMERA_GRAB_LATEST,
};

/* ================== Globals ================== */
bool g_camera_streaming = false;

static lv_image_dsc_t cam_dsc;
static uint8_t *cam_buf = NULL;
static lv_obj_t *cam_img_obj = NULL;

typedef struct {
    uint8_t *jpeg_buf;
    size_t jpeg_buf_size;
    size_t jpeg_len;
    uint64_t jpeg_ts_us;
    uint32_t jpeg_seq;
    SemaphoreHandle_t lock;
} cam_frame_store_t;

static cam_frame_store_t s_frame_store;

static bool cam_frame_store_update(const camera_fb_t *fb)
{
    if (!fb || !s_frame_store.lock) {
        return false;
    }
    if (fb->len < 4) {
        return false;
    }
    if (fb->buf[0] != 0xFF || fb->buf[1] != 0xD8 ||
        fb->buf[fb->len - 2] != 0xFF || fb->buf[fb->len - 1] != 0xD9) {
        return false;
    }

    if (xSemaphoreTake(s_frame_store.lock, pdMS_TO_TICKS(50)) != pdTRUE) {
        return false;
    }

    if (s_frame_store.jpeg_buf_size < fb->len) {
        uint8_t *new_buf = heap_caps_realloc(
            s_frame_store.jpeg_buf,
            fb->len,
            MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
        if (!new_buf) {
            xSemaphoreGive(s_frame_store.lock);
            return false;
        }
        s_frame_store.jpeg_buf = new_buf;
        s_frame_store.jpeg_buf_size = fb->len;
    }

    memcpy(s_frame_store.jpeg_buf, fb->buf, fb->len);
    s_frame_store.jpeg_len = fb->len;
    s_frame_store.jpeg_ts_us = esp_timer_get_time();
    s_frame_store.jpeg_seq++;

    xSemaphoreGive(s_frame_store.lock);
    return true;
}

bool cam_copy_latest_jpeg(uint8_t **io_buf,
                          size_t *io_buf_size,
                          size_t *out_len,
                          uint32_t *out_seq,
                          uint64_t *out_ts_us)
{
    if (!io_buf || !io_buf_size || !out_len || !s_frame_store.lock) {
        return false;
    }

    if (xSemaphoreTake(s_frame_store.lock, pdMS_TO_TICKS(50)) != pdTRUE) {
        return false;
    }

    if (!s_frame_store.jpeg_buf || s_frame_store.jpeg_len == 0) {
        xSemaphoreGive(s_frame_store.lock);
        return false;
    }

    if (*io_buf_size < s_frame_store.jpeg_len) {
        uint8_t *new_buf = realloc(*io_buf, s_frame_store.jpeg_len);
        if (!new_buf) {
            xSemaphoreGive(s_frame_store.lock);
            return false;
        }
        *io_buf = new_buf;
        *io_buf_size = s_frame_store.jpeg_len;
    }

    memcpy(*io_buf, s_frame_store.jpeg_buf, s_frame_store.jpeg_len);
    *out_len = s_frame_store.jpeg_len;
    if (out_seq) {
        *out_seq = s_frame_store.jpeg_seq;
    }
    if (out_ts_us) {
        *out_ts_us = s_frame_store.jpeg_ts_us;
    }

    xSemaphoreGive(s_frame_store.lock);
    return true;
}

/* ================== WiFi ================== */
#if CAM_ENABLE_WIFI_STREAM
static void wifi_init_sta(void)
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();
    esp_wifi_connect();

    ESP_LOGI("WIFI", "Connecting to %s ...", WIFI_SSID);
}
#endif

/* ================== Web Stream ================== */
#define PART_BOUNDARY "123456789000000000000987654321"

#if CAM_ENABLE_WIFI_STREAM
static esp_err_t stream_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req,
        "multipart/x-mixed-replace;boundary=" PART_BOUNDARY);

    char part_buf[128];
    uint8_t *stream_buf = NULL;
    size_t stream_buf_size = 0;
    uint32_t stream_last_seq = 0;
    uint32_t stream_frame_count = 0;
    uint64_t stream_window_start = esp_timer_get_time();

    while (true)
    {
        size_t jpeg_len = 0;
        uint32_t jpeg_seq = 0;
        if (!cam_copy_latest_jpeg(&stream_buf, &stream_buf_size,
                                  &jpeg_len, &jpeg_seq, NULL)) {
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }
        if (jpeg_seq == stream_last_seq) {
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }
        stream_last_seq = jpeg_seq;

        int hlen = snprintf(part_buf, sizeof(part_buf),
            "--" PART_BOUNDARY "\r\n"
            "Content-Type: image/jpeg\r\n"
            "Content-Length: %u\r\n\r\n",
            (unsigned)jpeg_len);

        esp_err_t ret = httpd_resp_send_chunk(req, part_buf, hlen);
        if (ret == ESP_OK) {
            ret = httpd_resp_send_chunk(req,
                (const char *)stream_buf, jpeg_len);
        }
        if (ret == ESP_OK) {
            ret = httpd_resp_send_chunk(req, "\r\n", 2);
        }
        if (ret != ESP_OK) {
            break;
        }

        stream_frame_count++;
        uint64_t now = esp_timer_get_time();
        if (now - stream_window_start >= 5000000ULL) {
            double fps = (stream_frame_count * 1000000.0) /
                         (double)(now - stream_window_start);
            ESP_LOGI(TAG, "HTTP stream FPS: %.2f", fps);
            stream_frame_count = 0;
            stream_window_start = now;
        }

        vTaskDelay(pdMS_TO_TICKS(30));
    }

    free(stream_buf);
    return ESP_OK;
}

static httpd_handle_t start_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK) {
        httpd_uri_t stream_uri = {
            .uri      = "/stream",
            .method   = HTTP_GET,
            .handler  = stream_handler,
        };
        httpd_register_uri_handler(server, &stream_uri);
        ESP_LOGI(TAG, "Web stream ready: http://<IP>/stream");
    }
    return server;
}
#endif

/* ================== LVGL Preview Task ================== */
void cam_render_task(void *pvParam)
{
    lv_obj_t *parent = (lv_obj_t *)pvParam;

    lvgl_port_lock(50);
    cam_img_obj = lv_image_create(parent);
    lv_obj_center(cam_img_obj);
    // lv_image_set_rotation(cam_img_obj, -900);
    lvgl_port_unlock();

    cam_buf = heap_caps_malloc(240 * 320 * 2, MALLOC_CAP_SPIRAM);

    cam_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    cam_dsc.header.w = 320;
    cam_dsc.header.h = 240;
    cam_dsc.data_size = 240 * 320 * 2;
    cam_dsc.data = cam_buf;

    uint8_t *jpeg_tmp ;
    uint8_t *jpeg_src = NULL;
    size_t jpeg_src_size = 0;
    uint32_t last_seq = 0;
    uint32_t fps_frames = 0;
    uint64_t fps_window_start = esp_timer_get_time();


    jpeg_tmp = (uint8_t *)heap_caps_malloc(240 * 320 * 2, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
if (jpeg_tmp == NULL) {
    ESP_LOGE(TAG, "Failed to allocate jpeg_tmp in PSRAM!");
    vTaskDelete(NULL);
}


    while (1)
    {
        
        if (!g_camera_streaming) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        size_t jpeg_len = 0;
        uint32_t jpeg_seq = 0;
        if (!cam_copy_latest_jpeg(&jpeg_src, &jpeg_src_size,
                                  &jpeg_len, &jpeg_seq, NULL)) {
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }
        if (jpeg_seq == last_seq) {
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }
        last_seq = jpeg_seq;

        if (jpeg_tmp) {
            jpeg_dec_config_t cfg = DEFAULT_JPEG_DEC_CONFIG();
            cfg.output_type = JPEG_PIXEL_FORMAT_RGB565_LE;
            cfg.scale.width = 320;
            cfg.scale.height = 240;

            jpeg_dec_handle_t dec;
            jpeg_dec_io_t io = {.inbuf = jpeg_src, .inbuf_len = jpeg_len};
            jpeg_dec_header_info_t info;

            if (jpeg_dec_open(&cfg, &dec) == JPEG_ERR_OK &&
                jpeg_dec_parse_header(dec, &io, &info) == JPEG_ERR_OK) {
                io.outbuf = jpeg_tmp;

               if (jpeg_dec_process(dec, &io) == JPEG_ERR_OK) {
    // 关键：在操作 cam_buf 前必须加锁，因为 LVGL 随时可能读取它
    if (lvgl_port_lock(pdMS_TO_TICKS(20))) { 
        vTaskDelay(2);
        memcpy(cam_buf, jpeg_tmp, cam_dsc.data_size);
        lv_image_set_src(cam_img_obj, &cam_dsc);
        lv_obj_invalidate(cam_img_obj); // 强制提醒更新
        lvgl_port_unlock();
        fps_frames++;
    } else {
        ESP_LOGW(TAG, "Skipping frame: LVGL port busy");
    }
}


                jpeg_dec_close(dec);
            }
        }

        uint64_t now = esp_timer_get_time();
        if (now - fps_window_start >= 5000000ULL) {
            double fps = (fps_frames * 1000000.0) /
                         (double)(now - fps_window_start);
            ESP_LOGI(TAG, "LCD FPS: %.2f", fps);
            fps_frames = 0;
            fps_window_start = now;
        }
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

static void cam_capture_task(void *pvParam)
{
    (void)pvParam;

    while (1) {
        if (!g_camera_streaming) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) {
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }

        cam_frame_store_update(fb);
        esp_camera_fb_return(fb);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

static void cam_save_task(void *pvParam)
{
    (void)pvParam;

    uint8_t *jpeg_buf = NULL;
    size_t jpeg_buf_size = 0;
    uint32_t last_seq = 0;
    uint32_t photo_idx = 0;

    while (1) {
        if (!g_camera_streaming) {
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        size_t jpeg_len = 0;
        uint32_t jpeg_seq = 0;
        if (!cam_copy_latest_jpeg(&jpeg_buf, &jpeg_buf_size,
                                  &jpeg_len, &jpeg_seq, NULL)) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        if (jpeg_seq == last_seq) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }
        last_seq = jpeg_seq;

        uint64_t ts_us = esp_timer_get_time();
        char path[64];
        snprintf(path, sizeof(path), "/sdcard/cam_%llu_%" PRIu32 ".jpg",
                 (unsigned long long)(ts_us / 1000000ULL), photo_idx++);

        FILE *f = fopen(path, "wb");
        if (!f) {
            ESP_LOGW(TAG, "Open %s failed", path);
            vTaskDelay(pdMS_TO_TICKS(3000));
            continue;
        }

        size_t written = fwrite(jpeg_buf, 1, jpeg_len, f);
        fclose(f);
        if (written != jpeg_len) {
            ESP_LOGW(TAG, "Write %s failed (%u/%u)",
                     path, (unsigned)written, (unsigned)jpeg_len);
        } else {
            ESP_LOGI(TAG, "Saved %s (%u bytes)", path, (unsigned)jpeg_len);
        }

        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}

/* ================== Entry ================== */
void cam_init_and_start(lv_obj_t *ui_container)
{
#if CAM_ENABLE_WIFI_STREAM
    wifi_init_sta();
    start_webserver();
#endif

    esp_err_t err = esp_camera_init(&camera_config);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Camera init failed: 0x%x", err);
        return;
    }

    sensor_t *s = esp_camera_sensor_get();
    if (s) {
        ESP_LOGI(TAG, "Camera ID PID=0x%02x VER=0x%02x",
                 s->id.PID, s->id.VER);
        s->set_vflip(s, 1);
    }

    if (!s_frame_store.lock) {
        s_frame_store.lock = xSemaphoreCreateMutex();
    }

    g_camera_streaming = true;
    xTaskCreatePinnedToCoreWithCaps(
        cam_capture_task,
        "cam_capture",
        8 * 1024,
        NULL,
        6,
        NULL,
        0,
        MALLOC_CAP_SPIRAM
    );
    xTaskCreatePinnedToCoreWithCaps(
        cam_render_task,
        "cam_task",
        8 * 1024,
        ui_container,
        5,
        NULL,
        1,
        MALLOC_CAP_SPIRAM

    );
    // xTaskCreatePinnedToCore(
    //     cam_save_task,
    //     "cam_save",
    //     6 * 1024,
    //     NULL,
    //     3,
    //     NULL,
    //     0
    // );
}
