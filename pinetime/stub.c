/* Capa de hardware MINIMA del reloj: arranca, mantiene el tiempo y corre la interfaz.
   Aun NO maneja pantalla, tactil, boton, cargador, bateria ni Bluetooth reales. */
#include <stdio.h>
#include "lvgl/lvgl.h"
#include "hal.h"
#include "ui.h"
extern volatile uint32_t kos_loops;
extern volatile uint32_t kos_ticks;
void hal_localtime(const char *tz, hal_time_t *t) {  /* reloj por software: cuenta desde 2026-01-01 00:00 con el temporizador del chip */
  (void)tz; uint32_t sec = kos_ticks / 1000, days = sec / 86400, r = sec % 86400; int y = 2026, mo = 1;
  static const unsigned char dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  for (;;) { int leap = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0)); uint32_t n = dm[mo - 1] + (mo == 2 && leap);
    if (days < n) break; days -= n; if (++mo > 12) { mo = 1; y++; } }
  t->y = y; t->mo = mo; t->d = (int)days + 1; t->h = (int)(r / 3600); t->mi = (int)(r % 3600 / 60); t->s = (int)(r % 60); }
void hal_set_brightness(int p) { (void)p; }
int hal_battery(void) { return 100; }
bool hal_charging(void) { return false; }
#define FICR(off) (*(volatile unsigned int *)(0x10000000u + (off)))
void hal_sysinfo(char *o, int n) {  /* lee los registros FICR del chip Nordic (solo lectura) */
  snprintf(o, n, "SoC: nRF%X, 64 MHz\nRAM: %u KB\nFlash: %u KB + 4 MB SPI\nDisplay: 240x240", FICR(0x100), FICR(0x10C), FICR(0x110)); }
void hal_save(const void *d, int n) { (void)d; (void)n; }
int hal_load(void *d, int n) { (void)d; (void)n; return 0; }
void hal_beep(void) {}
int hal_ble_available(void) { return 0; }
void hal_ble_enable(int on) { (void)on; }
void hal_ble_scan_start(void) {}
int hal_ble_scan_poll(hal_ble_dev_t *d, int m, int *done) { (void)d; (void)m; *done = 1; return 0; }
void hal_ble_pair(const char *a) { (void)a; }
int hal_ble_pair_poll(void) { return 0; }
void hal_ble_shutdown(void) {}
void hal_ble_link(const char *a) { (void)a; }
int hal_ble_link_state(void) { return 0; }
void hal_ble_forget(const char *a) { (void)a; }
int hal_ble_conn_poll(hal_ble_dev_t *d, int m) { (void)d; (void)m; return 0; }
#define BUFLINES 8
static lv_disp_draw_buf_t db; static lv_color_t buf[240 * BUFLINES];
static void flush(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *c) { (void)a; (void)c; lv_disp_flush_ready(d); }
int main(void) {
  lv_init(); lv_disp_draw_buf_init(&db, buf, NULL, 240 * BUFLINES);
  static lv_disp_drv_t dd; lv_disp_drv_init(&dd); dd.draw_buf = &db; dd.flush_cb = flush; dd.hor_res = 240; dd.ver_res = 240; lv_disp_drv_register(&dd);
  ui_init();
  for (;;) { lv_timer_handler(); kos_loops++; } }
