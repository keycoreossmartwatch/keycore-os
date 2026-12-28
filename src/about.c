/* KOS_VER */
#ifdef ESP_PLATFORM
#define KOS_NAME "Keycore 1.5"
#define KOS_VERS "1.5"
#else
#define KOS_NAME "KeyCore OS 1.0"
#define KOS_VERS "1.0"
#endif
#include <stdio.h>
#include <string.h>
#include "kos.h"
void ui_set_parent(void (*f)(void));
#define EGG_TAPS 10   /* toques para entrar al easter egg; pon 1 si lo quieres con un solo toque */

/* ---- Acerca del dispositivo: texto decorado, ligero ---- */
/* KOS_ABOUT */
#include <stdio.h>
#include <time.h>
#ifdef ESP_PLATFORM
#include "build_epoch.h"
#endif
static const char *AV[7] = {"Version","Versión","Version","Versão","Версия","Versi","Version"};
static const char *AS[7] = {"Source code","Código fuente","Code source","Código-fonte","Исходный код","Kode sumber","Quellcode"};
static const char *AB[7] = {"Build code","Código de compilación","Code de compilation","Código de compilação","Код сборки","Kode build","Build-Code"};
static void build_code(char *o, int n) {
#ifdef KOS_BUILD_EPOCH
  time_t t = (time_t)KOS_BUILD_EPOCH; struct tm g; gmtime_r(&t, &g);
  snprintf(o, n, "KOS-" KOS_VERS "-%04d%02d%02d-%02d%02d", g.tm_year + 1900, g.tm_mon + 1, g.tm_mday, g.tm_hour, g.tm_min);
#else
  snprintf(o, n, "KOS-" KOS_VERS "-%s", __DATE__);
#endif
}
static void ab_row(int *y, const char *k, const char *v) {
  lv_obj_t *a = mk_label(page, &kf12, lv_color_hex(0x8A8F98)); lv_label_set_text(a, k); lv_obj_set_pos(a, 14, *y); *y += 16;
  lv_obj_t *b = mk_label(page, &kf12, FG); lv_label_set_long_mode(b, LV_LABEL_LONG_WRAP); lv_obj_set_width(b, 212); lv_label_set_text(b, v); lv_obj_set_pos(b, 14, *y);
  lv_obj_update_layout(b); int hh = lv_obj_get_height(b); *y += (hh < 16 ? 16 : hh) + 10; }
void ui_about(void) {
  ui_set_parent(ui_settings); new_page(); lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scroll_dir(page, LV_DIR_VER); lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);
  title(page, T(S_ABOUT));
  int L = (sv.lang < 0 || sv.lang > 6) ? 0 : sv.lang;
  lv_obj_t *h = mk_label(page, &kf16, FG); lv_label_set_text(h, KOS_NAME); lv_obj_set_pos(h, 14, 42);
  lv_obj_t *r = lv_obj_create(page); lv_obj_set_size(r, 212, 2); lv_obj_set_pos(r, 14, 68); lv_obj_set_style_bg_color(r, ACC, 0); lv_obj_set_style_border_width(r, 0, 0);
  lv_obj_set_style_radius(r, 0, 0); lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  char bc[48]; build_code(bc, sizeof bc); int y = 84;
  ab_row(&y, AV[L], KOS_VERS); ab_row(&y, AS[L], "github.com/keycoreossmartwatch/keycore-os"); ab_row(&y, AB[L], bc);
  lv_obj_t *sp = lv_obj_create(page); lv_obj_set_size(sp, 2, 2); lv_obj_set_pos(sp, 0, y + 40); lv_obj_set_style_bg_opa(sp, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(sp, 0, 0); lv_obj_clear_flag(sp, LV_OBJ_FLAG_CLICKABLE); }

/* ---- Logo K (cuadro negro, borde blanco) con animacion; al completar los toques entra al easter egg ---- */
static lv_obj_t *logo, *bar; static int taps, ring_cx, ring_cy;
/* KOS_TRI2 */
static void logo_draw(lv_event_t *e) {
  lv_obj_t *o = lv_event_get_target(e); lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(o, &a); int w = a.x2 - a.x1 + 1;
#define LP(x, y) {(lv_coord_t)(a.x1 + (x) * w / 64), (lv_coord_t)(a.y1 + (y) * w / 64)}
  lv_point_t p0 = LP(32, 4), pl = LP(4, 58), pr = LP(60, 58), pm = LP(32, 58);
  lv_draw_rect_dsc_t f; lv_draw_rect_dsc_init(&f); f.radius = 0; f.border_width = 0; f.bg_opa = LV_OPA_COVER;
  lv_point_t lf[3] = {p0, pl, pm}, rf[3] = {p0, pm, pr};
  f.bg_color = lv_color_mix(lv_color_white(), ACC, 70); lv_draw_polygon(c, &f, lf, 3);
  f.bg_color = lv_color_mix(lv_color_black(), ACC, 70); lv_draw_polygon(c, &f, rf, 3);
  lv_draw_line_dsc_t d; lv_draw_line_dsc_init(&d); d.width = 2 * w / 64 + 1; d.round_start = 1; d.round_end = 1;
  d.color = lv_color_mix(lv_color_white(), ACC, 120);
  lv_draw_line(c, &d, &p0, &pl); lv_draw_line(c, &d, &pl, &pr); lv_draw_line(c, &d, &pr, &p0);
  d.width = 4 * w / 64 + 1; d.color = BG;
  lv_point_t k1 = LP(25, 34), k2 = LP(25, 53), k3 = LP(26, 44), k4 = LP(38, 33), k5 = LP(30, 41), k6 = LP(39, 53);
  lv_draw_line(c, &d, &k1, &k2); lv_draw_line(c, &d, &k3, &k4); lv_draw_line(c, &d, &k5, &k6);
#undef LP
}
static void del_ready(lv_anim_t *a) { lv_obj_del_async(a->var); }
static void sz_anim(void *o, int32_t v) { lv_obj_set_size(o, v, v); lv_obj_center(o); }
static void ring_anim(void *o, int32_t v) { int op = 255 - (v - 64) * 255 / 80; if (op < 0) op = 0;
  lv_obj_set_size(o, v, v); lv_obj_set_pos(o, ring_cx - v / 2, ring_cy - v / 2); lv_obj_set_style_border_opa(o, op, 0); }
static void flash_anim(void *o, int32_t v) { lv_obj_set_style_bg_opa(o, v, 0); }
static void bounce(void) { lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, logo); lv_anim_set_exec_cb(&a, sz_anim); lv_anim_set_values(&a, 64, 76);
  lv_anim_set_time(&a, 90); lv_anim_set_playback_time(&a, 160); lv_anim_set_path_cb(&a, lv_anim_path_ease_out); lv_anim_start(&a); }
static void ring(int delay) {
  lv_obj_t *r = lv_obj_create(lv_layer_top()); lv_obj_set_style_bg_opa(r, LV_OPA_TRANSP, 0); lv_obj_set_style_border_color(r, ACC, 0); lv_obj_set_style_border_width(r, 2, 0);
  lv_obj_set_style_radius(r, 0, 0); lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); ring_anim(r, 64);
  lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, r); lv_anim_set_exec_cb(&a, ring_anim); lv_anim_set_values(&a, 64, 144); lv_anim_set_time(&a, 520);
  lv_anim_set_delay(&a, delay); lv_anim_set_path_cb(&a, lv_anim_path_ease_out); lv_anim_set_ready_cb(&a, del_ready); lv_anim_start(&a); }
static void flash(void) {
  lv_obj_t *f = lv_obj_create(lv_layer_top()); lv_obj_set_size(f, 240, 240); lv_obj_set_pos(f, 0, 0); lv_obj_set_style_bg_color(f, FG, 0); lv_obj_set_style_bg_opa(f, 0, 0);
  lv_obj_set_style_border_width(f, 0, 0); lv_obj_set_style_radius(f, 0, 0); lv_obj_clear_flag(f, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, f); lv_anim_set_exec_cb(&a, flash_anim); lv_anim_set_values(&a, 170, 0); lv_anim_set_time(&a, 500);
  lv_anim_set_delay(&a, 120); lv_anim_set_ready_cb(&a, del_ready); lv_anim_start(&a); }
static void egg_go(lv_timer_t *t) { (void)t; ui_pong(); }
static void logo_tap(lv_event_t *e) { (void)e; taps++; lv_bar_set_value(bar, taps, LV_ANIM_ON);
  lv_area_t a; lv_obj_get_coords(logo, &a); ring_cx = (a.x1 + a.x2) / 2; ring_cy = (a.y1 + a.y2) / 2; bounce(); ring(0);
  if (taps >= EGG_TAPS) { taps = 0; ring(120); ring(240); flash(); lv_timer_t *t = lv_timer_create(egg_go, 700, NULL); lv_timer_set_repeat_count(t, 1); } }
void ui_logo_button(lv_obj_t *p) {
  taps = 0; lv_obj_t *c = lv_obj_create(p); lv_obj_set_size(c, 80, 80); lv_obj_set_style_bg_opa(c, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(c, 0, 0);
  lv_obj_set_style_pad_all(c, 0, 0); lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE);
  logo = lv_obj_create(c); lv_obj_set_size(logo, 64, 64); lv_obj_center(logo); lv_obj_set_style_bg_color(logo, BG, 0); lv_obj_set_style_border_color(logo, FG, 0);
  lv_obj_set_style_border_width(logo, 0, 0); lv_obj_set_style_radius(logo, 0, 0); lv_obj_set_style_pad_all(logo, 0, 0); lv_obj_clear_flag(logo, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(logo, logo_draw, LV_EVENT_DRAW_MAIN, NULL); lv_obj_add_event_cb(logo, logo_tap, LV_EVENT_CLICKED, NULL);
  bar = lv_bar_create(p); lv_obj_set_size(bar, 64, 4); lv_bar_set_range(bar, 0, EGG_TAPS); lv_bar_set_value(bar, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(bar, PANEL, 0); lv_obj_set_style_bg_color(bar, ACC, LV_PART_INDICATOR); lv_obj_set_style_radius(bar, 0, 0); lv_obj_set_style_radius(bar, 0, LV_PART_INDICATOR); }
