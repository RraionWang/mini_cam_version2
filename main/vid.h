#pragma once

#include <stdint.h>
#include "esp_err.h"

// Record MJPEG by concatenating camera JPEG frames into a file.
// Suggest calling from a dedicated task to avoid blocking the UI.
esp_err_t vid_record_mjpeg(const char *path, uint32_t duration_ms, uint32_t fps);
