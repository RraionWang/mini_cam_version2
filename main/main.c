#include "lcd.h"
#include "ui.h"
#include "screens.h"
#include "esp_lvgl_port.h"
#include "cam.h"
#include "nvs_flash.h"
void app_main()
{
    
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
}
