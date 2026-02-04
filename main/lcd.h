#pragma once 

#include "esp_err.h"
#include "lvgl.h"
#include "driver/i2c_master.h"



extern i2c_master_bus_handle_t s_bus ; 
extern lv_display_t *lvgl_disp ; 
 esp_err_t app_lcd_init(void) ; 
 esp_err_t app_lvgl_init(void) ;

 esp_err_t ctp_init(void);

    // 将触摸注册为 LVGL 输入设备；返回 indev 句柄，可忽略返回值
    lv_indev_t *ctp_register_lvgl(lv_display_t *disp);



extern uint8_t my_gesture  ; 
void ctp_print_gesture_id(void); 