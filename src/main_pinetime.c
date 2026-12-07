/* Entry point for the PineTime (nRF52832) build.
 * Uses the HAL API from include/keycore/hal.h. Shows a splash screen and
 * handles touch input. The full Keycore UI (core.c) is not linked yet. */
#include <stdbool.h>
#include <stdint.h>
#include "lvgl.h"
#include "keycore/hal.h"

#define BAND_PIXELS (KC_W * KC_BAND_H)

static lv_disp_draw_buf_t s_draw;
static lv_color_t s_buf1[BAND_PIXELS];
static lv_disp_drv_t s_disp;
static lv_indev_drv_t s_indev;
static lv_coord_t s_tx, s_ty;
static bool s_pressed;

/* Only full-width areas are sent to the panel: the band API writes whole rows. */
static void flush_cb(lv_disp_drv_t *drv, const lv_area_t *area, lv_color_t *color_p)
{
    if (area->x1 == 0 && area->x2 == KC_W - 1) {
        int16_t h = (int16_t)(area->y2 - area->y1 + 1);
        hal_display_write_band((int16_t)area->y1, (uint16_t *)color_p, h);
    }
    if (lv_disp_flush_is_last(drv)) {
        hal_display_present();
    }
    lv_disp_flush_ready(drv);
}

static void indev_read(lv_indev_drv_t *drv, lv_indev_data_t *data)
{
    (void)drv;
    hal_event_t ev;
    while (hal_poll(&ev)) {
        if (ev.type == HAL_EV_TOUCH_DOWN || ev.type == HAL_EV_TOUCH_MOVE) {
            s_tx = ev.x;
            s_ty = ev.y;
            s_pressed = true;
        } else if (ev.type == HAL_EV_TOUCH_UP) {
            s_pressed = false;
        }
    }
    data->point.x = s_tx;
    data->point.y = s_ty;
    data->state = s_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

int main(void)
{
    hal_init();
    lv_init();

    lv_disp_draw_buf_init(&s_draw, s_buf1, NULL, BAND_PIXELS);
    lv_disp_drv_init(&s_disp);
    s_disp.draw_buf = &s_draw;
    s_disp.hor_res = KC_W;
    s_disp.ver_res = KC_H;
    s_disp.flush_cb = flush_cb;
    lv_disp_drv_register(&s_disp);

    lv_indev_drv_init(&s_indev);
    s_indev.type = LV_INDEV_TYPE_POINTER;
    s_indev.read_cb = indev_read;
    lv_indev_drv_register(&s_indev);

    lv_obj_t *lbl = lv_label_create(lv_scr_act());
    lv_label_set_text(lbl, "Keycore OS");
    lv_obj_center(lbl);

    hal_display_on(true);
    hal_backlight(2);

    /* lv_tick_inc() is driven by SysTick_Handler in pinetime/startup.c. */
    for (;;) {
        lv_timer_handler();
        hal_idle();
    }
    return 0;
}
