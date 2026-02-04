#ifndef EEZ_LVGL_UI_VARS_H
#define EEZ_LVGL_UI_VARS_H

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// enum declarations



// Flow global variables

enum FlowGlobalVariables {
    FLOW_GLOBAL_VARIABLE_HIDE_OBJ_FLAG = 0
};

// Native global variables

extern bool get_var_has_sdcard();
extern void set_var_has_sdcard(bool value);
extern int32_t get_var_dram_percent();
extern void set_var_dram_percent(int32_t value);
extern int32_t get_var_psram_percent();
extern void set_var_psram_percent(int32_t value);


#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_VARS_H*/