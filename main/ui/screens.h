#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct _objects_t {
    lv_obj_t *shot;
    lv_obj_t *shot_window_obj;
    lv_obj_t *bt_shot;
    lv_obj_t *panel_utils;
    lv_obj_t *sd_sbl;
    lv_obj_t *dram_bar;
    lv_obj_t *lab_dram;
    lv_obj_t *lab_psram;
    lv_obj_t *psram_bar;
    lv_obj_t *lab_brightness;
    lv_obj_t *slider_brightness;
    lv_obj_t *db_reso;
    lv_obj_t *lab_reso;
    lv_obj_t *lab_pok;
    lv_obj_t *db_pok;
    lv_obj_t *lab_reso2;
} objects_t;

extern objects_t objects;

enum ScreensEnum {
    SCREEN_ID_SHOT = 1,
};

void create_screen_shot();
void tick_screen_shot();

void tick_screen_by_id(enum ScreensEnum screenId);
void tick_screen(int screen_index);

void create_screens();


#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/