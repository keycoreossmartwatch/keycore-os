#pragma once
#include "lvgl/lvgl.h"
#include "esp_log.h"
#include "kos_err.h"
extern int ui_nav_visible(void);
extern void ui_nav_back(void);
extern lv_color_t ui_accent(void);
/* la flecha ahora se dibuja en la franja negra inferior (main.c) */
static inline void kos_nav_install(void) {}
