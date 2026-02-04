#include "lcd.h"
#include "ui.h"
#include "screens.h"
#include "esp_lvgl_port.h"
#include "cam.h"
#include "nvs_flash.h"
#include "my_fs.h"
#include "vid.h"
#include "vars.h"

static void record_task(void *arg)
{
 
    vid_record_mjpeg("/sdcard/rec.mjpeg", 10000, 10); // 录 10s, 10fps
    vTaskDelete(NULL);
}



void tick_task(void *pvParam)
{


  while (1)
  {
    if (lvgl_port_lock(pdMS_TO_TICKS(50))) {
      ui_tick();
      lvgl_port_unlock();
    }
   
  
    vTaskDelay(pdMS_TO_TICKS(100)); // 每隔 1 秒执行一次
  }
}


void print_ram_info()
{
   // ===== 内部 RAM =====
    size_t internal_total = heap_caps_get_total_size(MALLOC_CAP_INTERNAL);
    size_t internal_free  = heap_caps_get_free_size(MALLOC_CAP_INTERNAL);
    size_t internal_used  = internal_total - internal_free;

    // ===== PSRAM =====
    size_t psram_total = heap_caps_get_total_size(MALLOC_CAP_SPIRAM);
    size_t psram_free  = heap_caps_get_free_size(MALLOC_CAP_SPIRAM);
    size_t psram_used  = psram_total - psram_free;

    // ===== 历史最低剩余（所有 heap）=====
    size_t min_free = esp_get_minimum_free_heap_size();

    // ===== 计算百分比 =====
    int internal_used_pct = internal_total ? (internal_used * 100 / internal_total) : 0;
    int psram_used_pct    = psram_total    ? (psram_used * 100 / psram_total)       : 0;

    ESP_LOGI("ram", "\n========== 内存状态报告 ==========");
    ESP_LOGI("ram", "内部 RAM : 总 %6d KB | 已用 %6d KB | 剩余 %6d KB | 使用率 %3d%%",
             internal_total / 1024,
             internal_used  / 1024,
             internal_free  / 1024,
             internal_used_pct);

             set_var_dram_percent((int32_t)internal_used_pct); 
    

    ESP_LOGI("ram", "PSRAM    : 总 %6d KB | 已用 %6d KB | 剩余 %6d KB | 使用率 %3d%%",
             psram_total / 1024,
             psram_used  / 1024,
             psram_free  / 1024,
             psram_used_pct);
             set_var_psram_percent((int32_t)psram_used_pct); 

    ESP_LOGI("ram", "历史最低剩余 (全部 heap): %6d KB", min_free / 1024);
    ESP_LOGI("ram", "=================================\n");
}

static void print_mem_task(void *arg)
{

  while (1)
  {
    print_ram_info();
    vTaskDelay(pdMS_TO_TICKS(3000));
  }
}






static void lvgl_ui_timer_cb(lv_timer_t *timer)
{
  (void)timer;

  ui_tick();
 
}


 lv_indev_t *my_indev =NULL; 



void app_main()
{


 



xTaskCreateWithCaps(
    print_mem_task,          // 任务函数
    "cam_task",               // 任务名
   4096,                // 栈大小（单位：word，不是字节！）
    NULL,             // 参数
    5,                        // 优先级
    NULL,                     // TaskHandle_t*

    MALLOC_CAP_SPIRAM         // 👈 强制栈从 PSRAM 分配
);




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


     if (lvgl_port_lock(10))
  {
    lv_timer_create(lvgl_ui_timer_cb, 50, NULL); //

    lvgl_port_unlock();
  }




     cam_init_and_start(objects.shot_window_obj);
    

//  xTaskCreatePinnedToCore(record_task, "rec_task", 6 * 1024, NULL, 5, NULL,0);
    
       ctp_init() ; 
     my_indev =    ctp_register_lvgl(lvgl_disp) ; 

         start_sd_detect_task() ; 

        //  ctp_print_gesture_id() ; 

}
