#include "actions.h"
#include "esp_log.h"
#include <stdint.h>
#include "lcd.h"

extern  lv_indev_t *my_indev  ;

void action_record_func(lv_event_t *e) {
    // TODO: Implement action record_func here
ESP_LOGI("TAG","按下");

}



void action_analysis_gesture(lv_event_t *e) {


    //     const char *name = "UNKNOWN";

    //    switch (my_gesture) {
    // case 0x00: name = "NONE"; break;
    // case 0x01: name = "SLIDE_UP"; break;
    // case 0x02: name = "SLIDE_DOWN"; break;
    // case 0x03: name = "SLIDE_LEFT"; break;
    // case 0x04: name = "SLIDE_RIGHT"; break;
    // case 0x05: name = "SINGLE_CLICK"; break;
    // case 0x0B: name = "DOUBLE_CLICK"; break;
    // case 0x0C: name = "LONG_PRESS"; break;
    // default: break;
    // }

    //  ESP_LOGI("CTP", "GestureID=0x%02X (%s)", my_gesture, name);



}





void action_shot(lv_event_t *e) {
    // TODO: Implement action shot here
}
