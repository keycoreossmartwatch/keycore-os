#ifndef LV_CONF_H
#define LV_CONF_H
/* Config LVGL 8.3 para ESP32-S3 (RGB565, memoria en PSRAM) */
#include "esp_heap_caps.h"

#define LV_COLOR_DEPTH 16
#define LV_COLOR_16_SWAP 0          /* se ajustará cuando haya panel real */

#define LV_MEM_CUSTOM 1
#define LV_MEM_CUSTOM_INCLUDE "esp_heap_caps.h"
#define LV_MEM_CUSTOM_ALLOC(s)      heap_caps_malloc((s), MALLOC_CAP_SPIRAM)
#define LV_MEM_CUSTOM_FREE(p)       heap_caps_free(p)
#define LV_MEM_CUSTOM_REALLOC(p, s) heap_caps_realloc((p), (s), MALLOC_CAP_SPIRAM)

#define LV_DISP_DEF_REFR_PERIOD 16
#define LV_FONT_MONTSERRAT_14 1

#define LV_USE_LOG 1
#define LV_LOG_LEVEL LV_LOG_LEVEL_WARN
#define LV_LOG_PRINTF 1
#endif

/* KOS_FONT28 */
#undef LV_FONT_MONTSERRAT_28
#define LV_FONT_MONTSERRAT_28 1

/* KOS_UNSCII */
#undef LV_FONT_UNSCII_8
#define LV_FONT_UNSCII_8 1
