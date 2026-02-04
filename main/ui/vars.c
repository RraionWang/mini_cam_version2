#include "vars.h"

bool has_sdcard;

bool get_var_has_sdcard() {
    return has_sdcard;
}

void set_var_has_sdcard(bool value) {
    has_sdcard = value;
}


int32_t dram_percent;

int32_t get_var_dram_percent() {
    return dram_percent;
}

void set_var_dram_percent(int32_t value) {
    dram_percent = value;
}



int32_t psram_percent;

int32_t get_var_psram_percent() {
    return psram_percent;
}

void set_var_psram_percent(int32_t value) {
    psram_percent = value;
}
