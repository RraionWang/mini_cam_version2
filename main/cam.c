#include "cam.h"
#include <esp_log.h>
#include <esp_system.h>
#include <nvs_flash.h>
#include <sys/param.h>
#include <string.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_camera.h"
#include "esp_timer.h"
#include "esp_jpeg_dec.h"
#include "esp_lvgl_port.h"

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

/* ================== WiFi 配置 ================== */
#define WIFI_SSID "RX-Bridge"
#define WIFI_PASS "RX3.14159"

/* ================== 功能开关 ================== */
#define CAM_ENABLE_WIFI_STREAM 1

/* ================== Camera 配置 ================== */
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
    .frame_size   = FRAMESIZE_P_HD,
    .jpeg_quality = 30,
    .fb_count     = 2,
    .fb_location  = CAMERA_FB_IN_PSRAM,
    .grab_mode    = CAMERA_GRAB_WHEN_EMPTY,
};

/* ================== 全局状态 ================== */
bool g_camera_streaming = false;

static lv_image_dsc_t cam_dsc;
static uint8_t *cam_buf = NULL;
static lv_obj_t *cam_img_obj = NULL;

/* ================== WiFi ================== */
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

/* ================== Web Stream ================== */
#define PART_BOUNDARY "123456789000000000000987654321"

#if CAM_ENABLE_WIFI_STREAM
static esp_err_t stream_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req,
        "multipart/x-mixed-replace;boundary=" PART_BOUNDARY);

    char part_buf[128];

    while (true)
    {
        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) continue;

        int hlen = snprintf(part_buf, sizeof(part_buf),
            "--" PART_BOUNDARY "\r\n"
            "Content-Type: image/jpeg\r\n"
            "Content-Length: %u\r\n\r\n",
            fb->len);

        esp_err_t ret = httpd_resp_send_chunk(req, part_buf, hlen);
        if (ret == ESP_OK)
            ret = httpd_resp_send_chunk(req,
                (const char *)fb->buf, fb->len);
        if (ret == ESP_OK)
            ret = httpd_resp_send_chunk(req, "\r\n", 2);

        esp_camera_fb_return(fb);
        if (ret != ESP_OK) break;

        vTaskDelay(pdMS_TO_TICKS(30));
    }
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

/* ================== 按键 ================== */


/* ================== LVGL 预览任务 ================== */
void cam_render_task(void *pvParam)
{
    lv_obj_t *parent = (lv_obj_t *)pvParam;

    lvgl_port_lock(50);
    cam_img_obj = lv_image_create(parent);
    lv_obj_center(cam_img_obj);
    // lv_image_set_rotation(cam_img_obj, -900);
    lvgl_port_unlock();

    cam_buf = heap_caps_malloc(144 * 256 * 2, MALLOC_CAP_SPIRAM);

    cam_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    cam_dsc.header.w = 144;
    cam_dsc.header.h = 256;
    cam_dsc.data_size = 144 * 256 * 2;
    cam_dsc.data = cam_buf;

    while (1)
    {
        
        if (!g_camera_streaming) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        camera_fb_t *fb = esp_camera_fb_get();
        if (!fb) continue;

        jpeg_dec_config_t cfg = DEFAULT_JPEG_DEC_CONFIG();
        cfg.output_type = JPEG_PIXEL_FORMAT_RGB565_LE;
        cfg.scale.width = 144;
        cfg.scale.height = 256;

        jpeg_dec_handle_t dec;
        jpeg_dec_io_t io = {.inbuf = fb->buf, .inbuf_len = fb->len};
        jpeg_dec_header_info_t info;

        if (jpeg_dec_open(&cfg, &dec) == JPEG_ERR_OK &&
            jpeg_dec_parse_header(dec, &io, &info) == JPEG_ERR_OK) {

            uint8_t *tmp = jpeg_calloc_align(144 * 256 * 2, 16);
            io.outbuf = tmp;
            if (jpeg_dec_process(dec, &io) == JPEG_ERR_OK) {
                memcpy(cam_buf, tmp, cam_dsc.data_size);
             
                lvgl_port_lock(10);
                lv_image_set_src(cam_img_obj, &cam_dsc);
                lvgl_port_unlock();
            }
            jpeg_free_align(tmp);
            jpeg_dec_close(dec);
        }

        esp_camera_fb_return(fb);
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

/* ================== 入口 ================== */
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

  

    g_camera_streaming = true;
    xTaskCreatePinnedToCore(
        cam_render_task,
        "cam_task",
        20 * 1024,
        ui_container,
        5,
        NULL,
        1
    );
}
