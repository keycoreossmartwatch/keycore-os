/* Punto de entrada del PineTime: inicia la pantalla y corre la interfaz.
   Las funciones hal_* estan en pinetime/hal_pinetime.c */
#include "lvgl/lvgl.h"
#include "ui.h"

extern volatile uint32_t kos_loops;

#define BUFLINES 8
static lv_disp_draw_buf_t db;
static lv_color_t buf[240 * BUFLINES];

void lcd_init(void);
void lcd_flush(int x1, int y1, int x2, int y2, void *px, uint32_t bytes);

static void flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) {
  lcd_flush(a->x1, a->y1, a->x2, a->y2, c,
            (uint32_t)(a->x2 - a->x1 + 1) * (a->y2 - a->y1 + 1) * sizeof(lv_color_t));
  lv_disp_flush_ready(d);
}

int main(void) {
  lcd_init();
  lv_init();
  lv_disp_draw_buf_init(&db, buf, NULL, 240 * BUFLINES);
  static lv_disp_drv_t dd;
  lv_disp_drv_init(&dd);
  dd.draw_buf = &db;
  dd.flush_cb = flush;
  dd.hor_res = 240;
  dd.ver_res = 240;
  lv_disp_drv_register(&dd);
  ui_init();
  for (;;) { lv_timer_handler(); kos_loops++; }
}
