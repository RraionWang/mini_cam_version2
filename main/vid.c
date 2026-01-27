#include "vid.h"

#include "sdkconfig.h"

#include <stdio.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/FreeRTOSConfig.h"
#include "cam.h"

static const char *TAG = "VID_REC";





esp_err_t vid_record_mjpeg(const char *path,
                                    uint32_t duration_ms,
                                    uint32_t fps)
{



    if (!path || fps == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    FILE *f = fopen(path, "wb");


    // 预估文件大小 = duration * fps * 每帧大小
uint32_t est_frame_size = 30 * 1024; // 30 KB 保险值
uint32_t est_size =
    (duration_ms / 1000.0) * fps * est_frame_size;

ESP_LOGI(TAG, "Pre-alloc file size: %u bytes", est_size);

// 把文件一次性扩展到目标大小
fseek(f, est_size - 1, SEEK_SET);
fputc(0, f);
fflush(f);

// 回到文件头，开始真实写数据
fseek(f, 0, SEEK_SET);



    if (!f) {
        ESP_LOGE(TAG, "Failed to open %s", path);
        return ESP_FAIL;
    }

    const uint64_t frame_interval_us = 1000000ULL / fps;

    uint64_t start_us      = esp_timer_get_time();
    uint64_t next_frame_us = start_us;

    uint32_t frame_count = 0;
    uint32_t last_seq = 0;

    ESP_LOGI(TAG,
             "MJPEG REC start: %s, dur=%ums, target_fps=%u",
             path, duration_ms, fps);

    while ((esp_timer_get_time() - start_us) <
           (uint64_t)duration_ms * 1000ULL)
    {


        vTaskDelay(pdMS_TO_TICKS(2));

        /* ===== 等到“该拍下一帧的时间点” ===== */
        int64_t wait_us = next_frame_us - esp_timer_get_time();
        if (wait_us > 2000) {
            // 只在 >2ms 时才睡，避免频繁调度抖动
            vTaskDelay(pdMS_TO_TICKS(wait_us / 1000));
        }

        /* ===== 抓一帧 ===== */
     uint64_t t0 = esp_timer_get_time();
        size_t jpeg_len = 0;
        uint32_t jpeg_seq = 0;
        static uint8_t *jpeg_buf = NULL;
        static size_t jpeg_buf_size = 0;
        if (!cam_copy_latest_jpeg(&jpeg_buf, &jpeg_buf_size,
                                  &jpeg_len, &jpeg_seq, NULL)) {
            ESP_LOGW(TAG, "cam_copy_latest_jpeg() failed");
            vTaskDelay(pdMS_TO_TICKS(2));
            continue;
        }
        if (jpeg_seq == last_seq) {
            vTaskDelay(pdMS_TO_TICKS(1));
            continue;
        }
        last_seq = jpeg_seq;
        uint64_t t1 = esp_timer_get_time();

        /* ===== 写入 JPEG 数据 ===== */
        size_t written = fwrite(jpeg_buf, 1, jpeg_len, f);
        uint64_t t2 = esp_timer_get_time();

        ESP_LOGI(TAG, "len=%u, fb_get=%.1fms, fwrite=%.1fms",
         (unsigned)jpeg_len,
         (t1 - t0) / 1000.0,
         (t2 - t1) / 1000.0);


        if (written != jpeg_len) {
            ESP_LOGE(TAG, "Write failed (%u / %u)",
                     (unsigned)written, (unsigned)jpeg_len);
            fclose(f);
            return ESP_FAIL;
        }

        frame_count++;

        /* ===== 计算下一帧“理论时间点” ===== */
        next_frame_us += frame_interval_us;

        /* ===== 如果已经严重落后，直接跳时间轴 ===== */
        int64_t late_us = esp_timer_get_time() - next_frame_us;
        if (late_us > (int64_t)frame_interval_us) {
            // 已经慢了一帧以上 → 直接对齐当前时间
            next_frame_us = esp_timer_get_time();
        }
    }

    fclose(f);

    uint64_t total_us = esp_timer_get_time() - start_us;
    double real_fps  = (frame_count * 1000000.0) / (double)total_us;

    ESP_LOGI(TAG,
             "MJPEG REC done: %s, frames=%u, time=%.2fs, real_fps=%.2f",
             path,
             frame_count,
             total_us / 1000000.0,
             real_fps);

    return ESP_OK;
}
