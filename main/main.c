#include "lcd.h"
#include "ui.h"
#include "screens.h"
#include "esp_lvgl_port.h"
#include "cam.h"
#include "nvs_flash.h"
#include "my_fs.h"
#include "vid.h"

static void record_task(void *arg)
{
 
    vid_record_mjpeg("/sdcard/rec.mjpeg", 10000, 10); // 录 10s, 10fps
    vTaskDelete(NULL);
}


void io40_set_high(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = 1ULL << 40,
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };

    gpio_config(&io_conf);
    gpio_set_level(40, 1);   // 输出高电平
}


void app_main()
{
    io40_set_high() ;
       init_sdcard();

    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);


    ESP_ERROR_CHECK(app_lcd_init());
    ESP_ERROR_CHECK(app_lvgl_init());
    ui_init();

    cam_init_and_start(objects.shot_window_obj);
    

//  xTaskCreatePinnedToCore(record_task, "rec_task", 6 * 1024, NULL, 5, NULL,0);
    

}
