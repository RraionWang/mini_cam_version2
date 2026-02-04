#include <string.h>

#include "screens.h"
#include "images.h"
#include "fonts.h"
#include "actions.h"
#include "vars.h"
#include "styles.h"
#include "ui.h"

#include <string.h>

objects_t objects;
lv_obj_t *tick_value_change_obj;

static void event_handler_cb_shot_shot_window_obj(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_PRESSED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 0, 0, e);
    }
}

static void event_handler_cb_shot_bt_shot(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_PRESSED) {
        e->user_data = (void *)0;
        action_shot(e);
    }
}

static void event_handler_cb_shot_panel_utils(lv_event_t *e) {
    lv_event_code_t event = lv_event_get_code(e);
    void *flowState = lv_event_get_user_data(e);
    (void)flowState;
    
    if (event == LV_EVENT_CLICKED) {
        e->user_data = (void *)0;
        flowPropagateValueLVGLEvent(flowState, 8, 0, e);
    }
}

void create_screen_shot() {
    void *flowState = getFlowState(0, 0);
    (void)flowState;
    lv_obj_t *obj = lv_obj_create(0);
    objects.shot = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 320, 240);
    lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // shot_window_obj
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.shot_window_obj = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 320, 240);
            lv_obj_add_event_cb(obj, event_handler_cb_shot_shot_window_obj, LV_EVENT_ALL, flowState);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_GESTURE_BUBBLE|LV_OBJ_FLAG_SCROLLABLE);
        }
        {
            // sd_sbl
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.sd_sbl = obj;
            lv_obj_set_pos(obj, 307, 2);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_image_recolor(obj, lv_color_hex(0xff000000), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xffff0000), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // dram_bar
            lv_obj_t *obj = lv_bar_create(parent_obj);
            objects.dram_bar = obj;
            lv_obj_set_pos(obj, 17, 5);
            lv_obj_set_size(obj, 64, 10);
        }
        {
            // lab_dram
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lab_dram = obj;
            lv_obj_set_pos(obj, 5, 2);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xff000000), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "D");
        }
        {
            // lab_psram
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lab_psram = obj;
            lv_obj_set_pos(obj, 6, 20);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xff000000), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xff000000), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "P");
        }
        {
            // psram_bar
            lv_obj_t *obj = lv_bar_create(parent_obj);
            objects.psram_bar = obj;
            lv_obj_set_pos(obj, 17, 23);
            lv_obj_set_size(obj, 64, 10);
        }
        {
            // bt_shot
            lv_obj_t *obj = lv_button_create(parent_obj);
            objects.bt_shot = obj;
            lv_obj_set_pos(obj, 138, 184);
            lv_obj_set_size(obj, 45, 45);
            lv_obj_add_event_cb(obj, event_handler_cb_shot_bt_shot, LV_EVENT_ALL, flowState);
            lv_obj_set_style_radius(obj, 90, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 80, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0xff2196f3), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &ui_font_cn_font_16, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // panel_utils
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.panel_utils = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 320, 240);
            lv_obj_add_event_cb(obj, event_handler_cb_shot_panel_utils, LV_EVENT_ALL, flowState);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(obj, LV_OBJ_FLAG_GESTURE_BUBBLE|LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_set_style_border_opa(obj, 100, LV_PART_MAIN | LV_STATE_SCROLLED);
            lv_obj_set_style_bg_opa(obj, 100, LV_PART_MAIN | LV_STATE_SCROLLED);
            {
                lv_obj_t *parent_obj = obj;
                {
                    // lab_brightness
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lab_brightness = obj;
                    lv_obj_set_pos(obj, -8, 120);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xff000000), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &ui_font_cn_font_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "亮度");
                }
                {
                    // slider_brightness
                    lv_obj_t *obj = lv_slider_create(parent_obj);
                    objects.slider_brightness = obj;
                    lv_obj_set_pos(obj, 61, 124);
                    lv_obj_set_size(obj, 169, 12);
                    lv_slider_set_value(obj, 25, LV_ANIM_OFF);
                }
                {
                    // db_reso
                    lv_obj_t *obj = lv_dropdown_create(parent_obj);
                    objects.db_reso = obj;
                    lv_obj_set_pos(obj, 61, 70);
                    lv_obj_set_size(obj, 169, LV_SIZE_CONTENT);
                    lv_dropdown_set_options(obj, "1920x720\n1600x1400\n640x480");
                    lv_dropdown_set_selected(obj, 0);
                    lv_obj_set_style_text_font(obj, &ui_font_cn_font_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
                {
                    // lab_reso
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lab_reso = obj;
                    lv_obj_set_pos(obj, -8, 66);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xff000000), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &ui_font_cn_font_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "分辨率");
                }
                {
                    // lab_pok
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.lab_pok = obj;
                    lv_obj_set_pos(obj, -8, 34);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xff000000), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &ui_font_cn_font_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text(obj, "滤镜");
                }
                {
                    // db_pok
                    lv_obj_t *obj = lv_dropdown_create(parent_obj);
                    objects.db_pok = obj;
                    lv_obj_set_pos(obj, 61, 24);
                    lv_obj_set_size(obj, 169, LV_SIZE_CONTENT);
                    lv_dropdown_set_options(obj, "童年失焦\n欧根纱");
                    lv_dropdown_set_selected(obj, 0);
                    lv_obj_set_style_text_font(obj, &ui_font_cn_font_16, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
        {
            // lab_reso2
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lab_reso2 = obj;
            lv_obj_set_pos(obj, 233, 2);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_label_set_text(obj, "1920x1080");
        }
    }
    
    tick_screen_shot();
}

void tick_screen_shot() {
    void *flowState = getFlowState(0, 0);
    (void)flowState;
    {
        const char *new_val = evalTextProperty(flowState, 2, 3, "Failed to evaluate Text in Label widget");
        const char *cur_val = lv_label_get_text(objects.sd_sbl);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.sd_sbl;
            lv_label_set_text(objects.sd_sbl, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        int32_t new_val = evalIntegerProperty(flowState, 3, 3, "Failed to evaluate Value in Bar widget");
        int32_t cur_val = lv_bar_get_value(objects.dram_bar);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.dram_bar;
            lv_bar_set_value(objects.dram_bar, new_val, LV_ANIM_OFF);
            tick_value_change_obj = NULL;
        }
    }
    {
        int32_t new_val = evalIntegerProperty(flowState, 6, 3, "Failed to evaluate Value in Bar widget");
        int32_t cur_val = lv_bar_get_value(objects.psram_bar);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.psram_bar;
            lv_bar_set_value(objects.psram_bar, new_val, LV_ANIM_OFF);
            tick_value_change_obj = NULL;
        }
    }
}


extern void add_style(lv_obj_t *obj, int32_t styleIndex);
extern void remove_style(lv_obj_t *obj, int32_t styleIndex);

static const char *screen_names[] = { "shot" };
static const char *object_names[] = { "shot", "shot_window_obj", "bt_shot", "panel_utils", "sd_sbl", "dram_bar", "lab_dram", "lab_psram", "psram_bar", "lab_brightness", "slider_brightness", "db_reso", "lab_reso", "lab_pok", "db_pok", "lab_reso2" };
static const char *style_names[] = { "red_sd_symbol", "green_sd_symbol" };


typedef void (*tick_screen_func_t)();
tick_screen_func_t tick_screen_funcs[] = {
    tick_screen_shot,
};
void tick_screen(int screen_index) {
    tick_screen_funcs[screen_index]();
}
void tick_screen_by_id(enum ScreensEnum screenId) {
    tick_screen_funcs[screenId - 1]();
}

void create_screens() {
    eez_flow_init_styles(add_style, remove_style);
    
    eez_flow_init_screen_names(screen_names, sizeof(screen_names) / sizeof(const char *));
    eez_flow_init_object_names(object_names, sizeof(object_names) / sizeof(const char *));
    eez_flow_init_style_names(style_names, sizeof(style_names) / sizeof(const char *));
    
    lv_disp_t *dispp = lv_disp_get_default();
    lv_theme_t *theme = lv_theme_default_init(dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED), false, LV_FONT_DEFAULT);
    lv_disp_set_theme(dispp, theme);
    
    create_screen_shot();
}
