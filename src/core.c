#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include <stdarg.h>
#include "kos.h"

Save sv;
const uint32_t THEMES[8] = {0x00A8DF, 0x2ECC71, 0xFF9F1C, 0xFF4D6D, 0xA66CFF, 0x00D1B2, 0xF2C94C, 0xFFFFFF};
/* KOS_BLACK */ const uint32_t WPC[6][2] = {{0, 0}, {0x2A0A2A, 0}, {0x0A2A1A, 0}, {0x0A1A2A, 0}, {0x2A0A0A, 0}, {0x23262B, 0}};
const char *TX[N_STR][7] = {
#define X(id, ...) { __VA_ARGS__ },
STR_LIST
#undef X
};
const Zone ZN[] = {{"Santiago","America/Santiago"},{"Buenos Aires","America/Argentina/Buenos_Aires"},{"Montevideo","America/Montevideo"},{"Sao Paulo","America/Sao_Paulo"},{"Lima","America/Lima"},{"Bogota","America/Bogota"},{"Caracas","America/Caracas"},{"Mexico City","America/Mexico_City"},{"New York","America/New_York"},{"Chicago","America/Chicago"},{"Los Angeles","America/Los_Angeles"},{"Toronto","America/Toronto"},{"Honolulu","Pacific/Honolulu"},{"Reykjavik","Atlantic/Reykjavik"},{"London","Europe/London"},{"Madrid","Europe/Madrid"},{"Paris","Europe/Paris"},{"Berlin","Europe/Berlin"},{"Rome","Europe/Rome"},{"Athens","Europe/Athens"},{"Istanbul","Europe/Istanbul"},{"Moscow","Europe/Moscow"},{"Cairo","Africa/Cairo"},{"Lagos","Africa/Lagos"},{"Nairobi","Africa/Nairobi"},{"Johannesburg","Africa/Johannesburg"},{"Dubai","Asia/Dubai"},{"Tehran","Asia/Tehran"},{"Karachi","Asia/Karachi"},{"Delhi","Asia/Kolkata"},{"Dhaka","Asia/Dhaka"},{"Bangkok","Asia/Bangkok"},{"Jakarta","Asia/Jakarta"},{"Shanghai","Asia/Shanghai"},{"Singapore","Asia/Singapore"},{"Seoul","Asia/Seoul"},{"Tokyo","Asia/Tokyo"},{"Sydney","Australia/Sydney"},{"Auckland","Pacific/Auckland"}};
const int NZ = (int)(sizeof ZN / sizeof *ZN);

lv_obj_t *page, *g_ta, *l1; lv_timer_t *tick; void (*gdir)(int); int al_fired = -1, in_pong, busy;
static int cur, locked, gf;

void kos_defaults(void) { memset(&sv, 0, sizeof sv); sv.bri = 100; sv.al_h = 7; sv.al_m = 30; sv.ble = 1; sv.touch = 1; sv.launcher = 1; }
void save(void) { hal_save(&sv, sizeof sv); }
void setf(lv_obj_t *l, const char *f, ...) { char b[160]; va_list a; va_start(a, f); vsnprintf(b, sizeof b, f, a); va_end(a); lv_label_set_text(l, b); }
void kos_time(hal_time_t *t) { hal_localtime(ZN[sv.tz].tz, t); }

/* paginas con transicion deslizante */
static void clear_page(void) { if (tick) { lv_timer_del(tick); tick = NULL; } if (page) { lv_obj_del_async(page); page = NULL; } g_ta = NULL; }
static void pg_x(void *o, int32_t v) { lv_obj_set_x(o, v); }
lv_obj_t *new_page(void) {
  clear_page(); cur = 2; gdir = NULL; in_pong = 0; wheel_reset(); page = lv_obj_create(lv_scr_act());
  lv_obj_set_size(page, 240, 240); lv_obj_set_pos(page, 0, 0);
  lv_obj_set_style_bg_color(page, BG, 0); lv_obj_set_style_border_width(page, 0, 0);
  lv_obj_set_style_radius(page, 0, 0); lv_obj_set_style_pad_all(page, 0, 0);
  lv_obj_set_style_text_color(page, FG, 0); lv_obj_clear_flag(page, LV_OBJ_FLAG_SCROLLABLE);
  lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, page); lv_anim_set_exec_cb(&a, pg_x); lv_anim_set_values(&a, 48, 0);
  lv_anim_set_time(&a, 200); lv_anim_set_path_cb(&a, lv_anim_path_ease_out); lv_anim_start(&a); return page; }
lv_obj_t *mk_label(lv_obj_t *p, const lv_font_t *f, lv_color_t c) { lv_obj_t *l = lv_label_create(p); lv_obj_set_style_text_font(l, f, 0); lv_obj_set_style_text_color(l, c, 0); return l; }
static void back_cb(lv_event_t *e) { (void)e; ui_button(); }
__attribute__((unused)) static void clk(lv_obj_t *l) { lv_obj_add_flag(l, LV_OBJ_FLAG_CLICKABLE); lv_obj_set_ext_click_area(l, 14); lv_obj_add_event_cb(l, back_cb, LV_EVENT_CLICKED, NULL); }
/* KOS_ONE_ARROW */
void title(lv_obj_t *p, const char *t) {
#ifdef ESP_PLATFORM
  lv_obj_t *l = mk_label(p, &kf16, ACC); lv_label_set_text(l, t); lv_obj_set_pos(l, 12, 8);
#else
  lv_obj_t *c = mk_label(p, &kic20, ACC); lv_label_set_text(c, gl(0xF053)); lv_obj_set_pos(c, 12, 10); clk(c);
  lv_obj_t *l = mk_label(p, &kf16, ACC); lv_label_set_text(l, t); lv_obj_set_pos(l, 34, 8); clk(l);
#endif
}
lv_obj_t *btn(lv_obj_t *p, const char *t, int w, lv_event_cb_t cb) {
  lv_obj_t *b = lv_btn_create(p); lv_obj_set_size(b, w, 40);
  lv_obj_set_style_bg_color(b, PANEL, 0); lv_obj_set_style_text_color(b, FG, 0); lv_obj_set_style_shadow_width(b, 0, 0); lv_obj_set_style_radius(b, 0, 0);
  lv_obj_set_style_border_side(b, LV_BORDER_SIDE_BOTTOM, 0); lv_obj_set_style_border_width(b, 2, 0); lv_obj_set_style_border_color(b, ACC, 0);
  lv_obj_t *l = lv_label_create(b); lv_obj_set_style_text_font(l, &kf14, 0); lv_label_set_text(l, t); lv_obj_center(l);
  if (cb) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL); return b; }
void kos_rect(lv_draw_ctx_t *c, const lv_area_t *o, int x, int y, int w, int h, lv_color_t col, int r) {
  lv_draw_rect_dsc_t d; lv_draw_rect_dsc_init(&d); d.bg_color = col; d.radius = r; d.border_width = 0;
  lv_area_t a = {o->x1 + x, o->y1 + y, o->x1 + x + w - 1, o->y1 + y + h - 1}; lv_draw_rect(c, &d, &a); }

/* gestos y direcciones (juegos) */
static void gcb(lv_event_t *e) { lv_event_code_t c = lv_event_get_code(e); if (!gdir) return;
  if (c == LV_EVENT_PRESSED) gf = 0;
  else if (c == LV_EVENT_GESTURE) { gf = 1; lv_dir_t d = lv_indev_get_gesture_dir(lv_indev_get_act());
    int k = d == LV_DIR_LEFT ? 0 : d == LV_DIR_RIGHT ? 1 : d == LV_DIR_TOP ? 2 : d == LV_DIR_BOTTOM ? 3 : -1; if (k >= 0) gdir(k); lv_indev_wait_release(lv_indev_get_act()); }
  else if (c == LV_EVENT_CLICKED && !gf) gdir(4); }
void gest_on(void) { lv_obj_add_event_cb(page, gcb, LV_EVENT_ALL, NULL); }
void ui_dir(int d) { if (gdir) gdir(d); else wheel_nudge(d == 2 ? -1 : d == 3 ? 1 : 0); }
void ui_text(const char *s) { if (g_ta) lv_textarea_add_text(g_ta, s); }
void ui_back(void) { if (g_ta) lv_textarea_del_char(g_ta); }

/* pantalla principal */
static void (*parent)(void);
static lv_obj_t *f1, *f2, *f3, *fb;
static void face_upd(lv_timer_t *t) { (void)t; hal_time_t h; kos_time(&h); int b = hal_battery();
  setf(f1, "%02d:%02d", h.h, h.mi); setf(f2, "%04d-%02d-%02d", h.y, h.mo, h.d); setf(f3, "%d%%%s", b, hal_charging() ? "  +" : ""); lv_bar_set_value(fb, b, LV_ANIM_OFF); }
static void ui_grid(void);
static void grid_cb(lv_event_t *e) { (void)e; ui_grid(); }
void ui_face(void) {
  new_page(); cur = 0; locked = 0; parent = NULL;
  lv_obj_set_style_bg_color(page, lv_color_hex(WPC[sv.wp][0]), 0); lv_obj_set_style_bg_grad_color(page, lv_color_hex(WPC[sv.wp][1]), 0); lv_obj_set_style_bg_grad_dir(page, LV_GRAD_DIR_VER, 0);
  f1 = mk_label(page, &kf48, FG); lv_obj_set_pos(f1, 14, 50);
  f2 = mk_label(page, &kf16, ACC); lv_obj_set_pos(f2, 16, 112);
  if (sv.al_on) { lv_obj_t *a = mk_label(page, &kf14, FG); setf(a, "%s  %02d:%02d", T(S_ALARM), sv.al_h, sv.al_m); lv_obj_set_pos(a, 16, 140); }
  f3 = mk_label(page, &kf14, FG); lv_obj_set_pos(f3, 16, 196);
  fb = lv_bar_create(page); lv_obj_set_size(fb, 208, 4); lv_obj_set_pos(fb, 16, 220); lv_bar_set_range(fb, 0, 100);
  lv_obj_set_style_bg_color(fb, PANEL, 0); lv_obj_set_style_bg_color(fb, ACC, LV_PART_INDICATOR); lv_obj_set_style_radius(fb, 0, 0); lv_obj_set_style_radius(fb, 0, LV_PART_INDICATOR);
  lv_obj_add_event_cb(page, grid_cb, LV_EVENT_CLICKED, NULL); tick = lv_timer_create(face_upd, 500, NULL); face_upd(NULL); }

/* menu de mosaicos: icono arriba, nombre pequeño y ordenado abajo */
void ui_calc(void);
typedef struct { int ic, sid; const char *lit; void (*open)(void); } App;
void ui_eco(void), ui_ricochet(void), ui_tremor(void), ui_quad(void);
static const App apps[] = {
  {0, S_CLOCK, 0, ui_clock}, {1, S_STOPW, 0, ui_stop}, {2, S_TORCH, 0, ui_torch}, {3, S_NOTES, 0, ui_notes}, {4, S_CAL, 0, ui_cal}, {11, 0, "Bluetooth", ui_bt},
  {6, S_THEMES, 0, ui_themes}, {5, S_SET, 0, ui_settings}, {7, 0, "KeyRUN", ui_keyrun}, {8, 0, "5098", ui_5098}, {9, 0, "Blocks", ui_blocks}, {4, 0, "Calc", ui_calc},
  {4, 0, "Eco", ui_eco}, {4, 0, "Ricochet", ui_ricochet}, {4, 0, "Tremor", ui_tremor}, {4, 0, "Quad", ui_quad} };
/* nombre traducido de Calc y su icono */
static const char *app_name(int i) {
  static const char *CN[7] = {"Calc", "Calculadora", "Calculatrice", "Calculadora", "Калькулятор", "Kalkulator", "Rechner"};
  if (apps[i].open == ui_calc) return CN[sv.lang >= 0 && sv.lang < 7 ? sv.lang : 0];
  return apps[i].lit ? apps[i].lit : T(apps[i].sid); }
static void ic_box(lv_obj_t *p, int x, int y, int w, int h, lv_color_t c) {
  lv_obj_t *o = lv_obj_create(p); lv_obj_set_size(o, w, h); lv_obj_set_pos(o, x, y); lv_obj_set_style_bg_color(o, c, 0); lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(o, 0, 0); lv_obj_set_style_radius(o, 1, 0); lv_obj_set_style_pad_all(o, 0, 0); lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); }
static lv_obj_t *icon_calc(lv_obj_t *p) {
  lv_obj_t *o = lv_obj_create(p); lv_obj_set_size(o, 36, 36); lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_radius(o, 6, 0); lv_obj_set_style_pad_all(o, 0, 0); lv_obj_set_style_bg_color(o, BG, 0); lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(o, FG, 0); lv_obj_set_style_border_width(o, 2, 0);
  ic_box(o, 3, 3, 26, 8, ACC);
  for (int r = 0; r < 3; r++) for (int c = 0; c < 4; c++) ic_box(o, 3 + c * 7, 14 + r * 6, 5, 4, (r == 2 && c == 3) ? ACC : lv_color_mix(FG, BG, 200));
  return o; }
/* KOS_GAMES4: iconos Classic de los juegos nuevos */
static lv_obj_t *ic_frame(lv_obj_t *p) {
  lv_obj_t *o = lv_obj_create(p); lv_obj_set_size(o, 36, 36); lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_radius(o, 6, 0); lv_obj_set_style_pad_all(o, 0, 0); lv_obj_set_style_bg_color(o, BG, 0); lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(o, FG, 0); lv_obj_set_style_border_width(o, 2, 0); return o; }
static void ic_dot(lv_obj_t *p, int x, int y, int s, lv_color_t c) { ic_box(p, x, y, s, s, c); lv_obj_set_style_radius(lv_obj_get_child(p, -1), LV_RADIUS_CIRCLE, 0); }
static lv_obj_t *icon_eco(lv_obj_t *p) { lv_obj_t *o = ic_frame(p);
  ic_box(o, 1, 1, 14, 14, lv_color_hex(0x4CAF50)); ic_box(o, 17, 1, 14, 14, lv_color_hex(0xF44336));
  ic_box(o, 1, 17, 14, 14, lv_color_hex(0xFFC107)); ic_box(o, 17, 17, 14, 14, lv_color_hex(0x2979FF)); return o; }
static lv_obj_t *icon_ric(lv_obj_t *p) { lv_obj_t *o = ic_frame(p);
  static const uint32_t K[6] = {0xF44336, 0xFF9800, 0xFFC107, 0x4CAF50, 0x00BCD4, 0x2979FF};
  for (int i = 0; i < 6; i++) ic_box(o, 1 + (i % 3) * 10, 2 + (i / 3) * 6, 9, 4, lv_color_hex(K[i]));
  ic_dot(o, 19, 16, 5, FG); ic_box(o, 8, 25, 16, 3, ACC); return o; }
static lv_obj_t *icon_trm(lv_obj_t *p) { lv_obj_t *o = ic_frame(p);
  lv_color_t h = lv_color_mix(ACC, BG, 150);
  ic_box(o, 1, 1, 14, 14, h); ic_box(o, 17, 1, 14, 14, h); ic_box(o, 1, 17, 14, 14, PANEL); ic_box(o, 17, 17, 14, 14, lv_color_hex(0xF44336));
  ic_box(o, 22, 4, 2, 8, FG); ic_box(o, 24, 4, 5, 4, lv_color_hex(0xF44336)); ic_dot(o, 21, 21, 6, FG); return o; }
static lv_obj_t *icon_qd(lv_obj_t *p) { lv_obj_t *o = ic_frame(p);
  static const int8_t P3[3][3] = {{0, 0, 0}, {0, 1, 2}, {1, 2, 1}};
  ic_box(o, 1, 1, 30, 30, lv_color_hex(0x1E40AF));
  for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) { int q = P3[r][k]; ic_dot(o, 4 + k * 9, 4 + r * 9, 7, q == 0 ? BG : lv_color_hex(q == 1 ? 0xFFC107 : 0xF44336)); }
  return o; }
static lv_obj_t *app_icon(lv_obj_t *p, int i) { void (*f)(void) = apps[i].open;
  if (f == ui_calc) return icon_calc(p); if (f == ui_eco) return icon_eco(p); if (f == ui_ricochet) return icon_ric(p);
  if (f == ui_tremor) return icon_trm(p); if (f == ui_quad) return icon_qd(p); return icon(p, apps[i].ic); }
static void tile_cb(lv_event_t *e) { parent = NULL; cur = 2; apps[(int)(intptr_t)lv_event_get_user_data(e)].open(); }
static void ui_tiles(void) {
  new_page(); cur = 1; lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_style_pad_all(page, 6, 0); lv_obj_set_style_pad_row(page, 4, 0); lv_obj_set_style_pad_column(page, 4, 0);
  lv_obj_set_flex_flow(page, LV_FLEX_FLOW_ROW_WRAP); lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  for (int i = 0; i < (int)(sizeof apps / sizeof *apps); i++) {
    lv_obj_t *b = lv_btn_create(page); lv_obj_set_size(b, 110, 84);
    lv_obj_set_style_radius(b, 0, 0); lv_obj_set_style_shadow_width(b, 0, 0); lv_obj_set_style_border_width(b, 0, 0);
    lv_obj_set_style_bg_color(b, lv_color_mix(ACC, BG, i % 3 == 0 ? 150 : i % 3 == 1 ? 110 : 80), 0); lv_obj_set_style_bg_opa(b, 200, LV_STATE_PRESSED);
    lv_obj_align(app_icon(b, i), LV_ALIGN_TOP_LEFT, 8, 6);
    lv_obj_t *n = mk_label(b, &kf12, FG); lv_obj_set_style_text_letter_space(n, 1, 0); lv_label_set_long_mode(n, LV_LABEL_LONG_DOT); lv_obj_set_width(n, 96);
    lv_label_set_text(n, app_name(i)); lv_obj_align(n, LV_ALIGN_BOTTOM_LEFT, 8, -8);
    lv_obj_add_event_cb(b, tile_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i); } }
/* Keycore Default: lanzador de rueda, sin iconos; se controla arrastrando, con la rueda del mouse o flechas + espacio */
static wheel_t *wmw; static const char *wmn[16];
static void wm_open(lv_event_t *e) { (void)e; parent = NULL; cur = 2; apps[wheel_sel(wmw)].open(); }
static void wm_dir(int d) { if (d == 2) wheel_nudge(-1); else if (d == 3) wheel_nudge(1); else if (d == 4) wm_open(NULL); }
static void ui_wheelmenu(void) {
  new_page(); cur = 1; int n = (int)(sizeof apps / sizeof *apps); if (n > 16) n = 16;
  for (int i = 0; i < n; i++) wmn[i] = app_name(i);
  lv_obj_t *t = mk_label(page, &kf12, ACC); lv_obj_set_style_text_letter_space(t, 2, 0); lv_label_set_text(t, "KEYCORE"); lv_obj_set_pos(t, 14, 12);
  wmw = wheel_new(page, 212, 5, 0, -10, wmn, n, 0, 1, NULL, NULL);
  lv_obj_align(btn(page, T(S_OPEN), 212, wm_open), LV_ALIGN_BOTTOM_MID, 0, -8); gdir = wm_dir; }
static void ui_grid(void) { parent = NULL; if (sv.launcher == 1) ui_wheelmenu(); else ui_tiles(); }
/* confirmacion Si / No, traducida */
static void (*cf_yes)(void);
static void cf_cb(lv_event_t *e) { lv_obj_t *m = lv_event_get_current_target(e); int b = lv_msgbox_get_active_btn(m); lv_msgbox_close(m); void (*y)(void) = cf_yes; cf_yes = NULL; if (b == 0 && y) y(); }
void ui_confirm(const char *msg, void (*yes)(void)) { static const char *bt[3]; bt[0] = T(S_YES); bt[1] = T(S_NO); bt[2] = ""; cf_yes = yes;
  lv_obj_t *m = lv_msgbox_create(NULL, T(S_SURE), msg, bt, false); lv_obj_set_style_text_font(m, &kf14, 0); lv_obj_set_width(m, 216); lv_obj_center(m);
  lv_obj_add_event_cb(m, cf_cb, LV_EVENT_VALUE_CHANGED, NULL); }
static void nt_cb(lv_event_t *e) { lv_msgbox_close(lv_event_get_current_target(e)); }
void ui_notice(const char *msg) { static const char *b[2] = {"OK", ""};
  lv_obj_t *m = lv_msgbox_create(NULL, T(S_ICONS), msg, b, false); lv_obj_set_style_text_font(m, &kf14, 0); lv_obj_set_width(m, 216); lv_obj_center(m);
  lv_obj_add_event_cb(m, nt_cb, LV_EVENT_VALUE_CHANGED, NULL); }
int ui_touch(void) { return 1; }
void ui_touch_toggle(void) { sv.touch = !sv.touch; save(); }
void ui_button(void) { if (busy) return; if (in_pong) { ui_anykey(); return; } if (locked || !sv.done) return; if (cur == 1) ui_face(); else ui_grid(); }
void ui_lock(void) { if (busy) return; if (sv.pin_on) ui_pad(0); else ui_face(); }

/* animacion de carga: aparece sola cuando el sistema detecta el cargador */
static lv_obj_t *ov, *ova, *ovl; static int lastchg; static uint32_t ov_t0; static int demo;
static void anim_arc(void *a, int32_t v) { lv_arc_set_value(a, v); }
static void ov_close(void) { if (ov) { lv_obj_del_async(ov); ov = NULL; } demo = 0; }
static void ov_tap(lv_event_t *e) { (void)e; ov_close(); }
static void cnt_anim(void *o, int32_t v) { (void)o; if (ovl) setf(ovl, "%d%%", (int)v); }
static void pulse_anim(void *o, int32_t v) { lv_obj_set_style_opa(o, (lv_opa_t)v, 0); }
static void ripple_anim(void *o, int32_t v) { lv_obj_set_size(o, v, v); lv_obj_center(o); int op = 255 - (v - 90) * 255 / 110; lv_obj_set_style_border_opa(o, (lv_opa_t)(op < 0 ? 0 : op), 0); }
static void ripple(lv_obj_t *p, int delay) {
  lv_obj_t *r = lv_obj_create(p); lv_obj_set_style_bg_opa(r, LV_OPA_TRANSP, 0); lv_obj_set_style_border_color(r, ACC, 0); lv_obj_set_style_border_width(r, 2, 0);
  lv_obj_set_style_radius(r, LV_RADIUS_CIRCLE, 0); lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); ripple_anim(r, 90);
  lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, r); lv_anim_set_exec_cb(&a, ripple_anim); lv_anim_set_values(&a, 90, 200); lv_anim_set_time(&a, 1800);
  lv_anim_set_delay(&a, delay); lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE); lv_anim_set_path_cb(&a, lv_anim_path_ease_out); lv_anim_start(&a); }
static void show_charge(void) {
  ov_close(); ov = lv_obj_create(lv_layer_top()); lv_obj_set_size(ov, 240, 240); lv_obj_set_pos(ov, 0, 0);
  lv_obj_set_style_bg_color(ov, BG, 0); lv_obj_set_style_border_width(ov, 0, 0); lv_obj_set_style_radius(ov, 0, 0); lv_obj_set_style_pad_all(ov, 0, 0);
  lv_obj_clear_flag(ov, LV_OBJ_FLAG_SCROLLABLE); lv_obj_add_event_cb(ov, ov_tap, LV_EVENT_CLICKED, NULL); ov_t0 = lv_tick_get();
  ripple(ov, 0); ripple(ov, 900);
  ova = lv_arc_create(ov); lv_obj_set_size(ova, 170, 170); lv_obj_center(ova); lv_arc_set_rotation(ova, 270); lv_arc_set_bg_angles(ova, 0, 360);
  lv_arc_set_range(ova, 0, 100); lv_obj_remove_style(ova, NULL, LV_PART_KNOB); lv_obj_clear_flag(ova, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_arc_color(ova, ACC, LV_PART_INDICATOR); lv_obj_set_style_arc_width(ova, 12, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(ova, PANEL, LV_PART_MAIN); lv_obj_set_style_arc_width(ova, 12, LV_PART_MAIN);
  lv_obj_t *bolt = icon(ov, 10); lv_obj_align(bolt, LV_ALIGN_CENTER, 0, -42);
  ovl = mk_label(ov, &kf48, FG); lv_obj_align(ovl, LV_ALIGN_CENTER, 0, 14); setf(ovl, "%d%%", 0);
  lv_obj_t *c = mk_label(ov, &kf14, ACC); lv_label_set_text(c, T(S_CHG)); lv_obj_align(c, LV_ALIGN_BOTTOM_MID, 0, -8);
  int bat = hal_battery(); if (bat < 1) bat = 1;
  lv_anim_t a; lv_anim_init(&a); lv_anim_set_var(&a, ova); lv_anim_set_exec_cb(&a, anim_arc); lv_anim_set_values(&a, 0, bat);
  lv_anim_set_time(&a, 1200); lv_anim_set_path_cb(&a, lv_anim_path_ease_out); lv_anim_start(&a);
  lv_anim_init(&a); lv_anim_set_var(&a, ovl); lv_anim_set_exec_cb(&a, cnt_anim); lv_anim_set_values(&a, 0, bat);
  lv_anim_set_time(&a, 1200); lv_anim_set_path_cb(&a, lv_anim_path_ease_out); lv_anim_start(&a);
  lv_anim_init(&a); lv_anim_set_var(&a, bolt); lv_anim_set_exec_cb(&a, pulse_anim); lv_anim_set_values(&a, 120, 255);
  lv_anim_set_time(&a, 900); lv_anim_set_playback_time(&a, 900); lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE); lv_anim_start(&a); }
static void chg_poll(lv_timer_t *t) { (void)t; int c = hal_charging(); if (c && !lastchg) show_charge();
  if (ov && ((!c && !demo) || lv_tick_elaps(ov_t0) > 8000)) ov_close();
  if (ov && lv_tick_elaps(ov_t0) > 1400) setf(ovl, "%d%%", hal_battery()); lastchg = c; }
void ui_charge_demo(void) { show_charge(); demo = 1; }

/* alarma */
static void msg_cb(lv_event_t *e) { lv_msgbox_close(lv_event_get_current_target(e)); }
static void alarm_tick(lv_timer_t *t) { (void)t; if (!sv.al_on) return; hal_time_t h; kos_time(&h); int k = h.h * 60 + h.mi;
  if (h.h == sv.al_h && h.mi == sv.al_m && k != al_fired) { al_fired = k; static const char *mb[2]; mb[0] = T(S_STOPBTN); mb[1] = "";
    lv_obj_t *m = lv_msgbox_create(NULL, T(S_ALARM), T(S_WAKE), mb, false); lv_obj_set_style_text_font(m, &kf14, 0); lv_obj_center(m);
    lv_obj_add_event_cb(m, msg_cb, LV_EVENT_VALUE_CHANGED, NULL); hal_beep(); } }

/* PIN */
static int pad_mode, pad_n; static char pad_b[5]; static lv_obj_t *pad_l;
static const char *PADMAP[] = {"1","2","3","\n","4","5","6","\n","7","8","9","\n","X","0","<",""};
static void pad_cb(lv_event_t *e) {
  lv_obj_t *m = lv_event_get_target(e); const char *t = lv_btnmatrix_get_btn_text(m, lv_btnmatrix_get_selected_btn(m)); if (!t) return;
  if (t[0] == 'X') { if (pad_mode) ui_settings(); return; }
  if (t[0] == '<') { if (pad_n) pad_b[--pad_n] = 0; } else if (pad_n < 4) { pad_b[pad_n++] = t[0]; pad_b[pad_n] = 0; }
  char d[24] = ""; for (int i = 0; i < 4; i++) strcat(d, i < pad_n ? "* " : "- "); lv_label_set_text(pad_l, d);
  if (pad_n == 4) { int v = atoi(pad_b);
    if (pad_mode) { sv.pin = v; sv.pin_on = 1; save(); ui_settings(); }
    else if (v == sv.pin) ui_face(); else { pad_n = 0; pad_b[0] = 0; lv_label_set_text(pad_l, T(S_WRONG)); } } }
void ui_pad(int mode) {
  new_page(); parent = mode ? ui_settings : NULL; pad_mode = mode; pad_n = 0; pad_b[0] = 0; if (!mode) locked = 1; title(page, mode ? T(S_NEWPIN) : T(S_ENTERPIN));
  pad_l = mk_label(page, &kf16, FG); lv_label_set_text(pad_l, "- - - -"); lv_obj_align(pad_l, LV_ALIGN_TOP_MID, 0, 36);
  lv_obj_t *m = lv_btnmatrix_create(page); lv_btnmatrix_set_map(m, PADMAP); lv_obj_set_size(m, 210, 150); lv_obj_align(m, LV_ALIGN_BOTTOM_MID, 0, -8);
  lv_obj_set_style_bg_opa(m, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(m, 0, 0); lv_obj_set_style_bg_color(m, PANEL, LV_PART_ITEMS);
  lv_obj_set_style_text_color(m, FG, LV_PART_ITEMS); lv_obj_set_style_text_font(m, &kf16, LV_PART_ITEMS); lv_obj_add_event_cb(m, pad_cb, LV_EVENT_VALUE_CHANGED, NULL); }

/* KOS_COLD */
void ui_coldtime(void);
int hal_cold_boot(void);
__attribute__((weak)) int hal_cold_boot(void) { return 0; }
void ui_init(void) {
  kos_defaults(); { int n = hal_load(&sv, sizeof sv); if (n != (int)sizeof sv && n != (int)offsetof(Save, eco_best)) kos_defaults(); }
  sv.note[sizeof sv.note - 1] = 0; if (sv.lang < 0 || sv.lang > 6) sv.lang = 0; if (sv.tz < 0 || sv.tz >= NZ) sv.tz = 0;
  if (sv.th < 0 || sv.th > 7) sv.th = 0; if (sv.wp < 0 || sv.wp > 5) sv.wp = 0; if (sv.ist < 0 || sv.ist > 2) sv.ist = 0; if (sv.nev < 0 || sv.nev > 16) sv.nev = 0;
  lv_obj_set_style_bg_color(lv_scr_act(), BG, 0); hal_set_brightness(sv.bri); lastchg = hal_charging(); sv.bt_addr[17] = 0; sv.bt_name[31] = 0; if (sv.ble && sv.bt_addr[0]) hal_ble_link(sv.bt_addr);
  lv_timer_create(alarm_tick, 1000, NULL); lv_timer_create(chg_poll, 300, NULL);
  if (sv.done) { if (hal_cold_boot()) ui_coldtime(); else ui_lock(); } else ui_wiz(0); }
int ui_game_active(void) { return gdir != 0; }
int ui_cur(void) { return cur; }
lv_color_t ui_accent(void) { return ACC; }
void ui_set_parent(void (*f)(void)) { parent = f; }
int ui_nav_visible(void) { if (busy) return 0; if (!sv.done) return parent != NULL; return !locked && cur != 0; }
void ui_nav_back(void) {
  if (!ui_nav_visible()) return;
  if (in_pong) { ui_anykey(); return; }
  if (parent) { void (*p)(void) = parent; parent = NULL; p(); return; }
  if (cur == 1) ui_face(); else ui_grid(); }
/* calculadora */
static lv_obj_t *cc_l, *cc_x; static char cc_b[24] = "0", cc_op; static double cc_a; static int cc_fresh = 1, cc_err;
static void cc_show(void) { lv_label_set_text(cc_l, cc_err ? "Error" : cc_b);
  if (cc_op && !cc_err) setf(cc_x, "%.10g %c", cc_a, cc_op); else lv_label_set_text(cc_x, ""); }
static void cc_set(double v) { if (v != v || v > 1e15 || v < -1e15) { cc_err = 1; return; } if (v == 0) v = 0; snprintf(cc_b, sizeof cc_b, "%.8g", v); }
static void cc_eval(void) {
  if (!cc_op) return; double b = atof(cc_b), r = cc_a;
  switch (cc_op) { case '+': r += b; break; case '-': r -= b; break; case 'x': r *= b; break;
    case '/': if (b == 0) { cc_err = 1; return; } r /= b; break; }
  cc_set(r); }
static void cc_cb(lv_event_t *e) {
  lv_obj_t *m = lv_event_get_target(e); const char *t = lv_btnmatrix_get_btn_text(m, lv_btnmatrix_get_selected_btn(m)); if (!t || !t[0]) return;
  char c = t[0]; size_t n;
  if (cc_err && c != 'C') return;
  if (c >= '0' && c <= '9') {
    if (cc_fresh) { cc_b[0] = 0; cc_fresh = 0; }
    if (!strcmp(cc_b, "0")) cc_b[0] = 0;
    n = strlen(cc_b); if (n < 11) { cc_b[n] = c; cc_b[n + 1] = 0; } }
  else if (c == '.') { if (cc_fresh) { strcpy(cc_b, "0"); cc_fresh = 0; } if (!strchr(cc_b, '.') && strlen(cc_b) < 11) strcat(cc_b, "."); }
  else if (c == 'C') { strcpy(cc_b, "0"); cc_a = 0; cc_op = 0; cc_fresh = 1; cc_err = 0; }
  else if (c == '<') { n = strlen(cc_b); if (!cc_fresh) { if (n > 1) cc_b[n - 1] = 0; else strcpy(cc_b, "0"); } }
  else if (c == '+' && t[1] == '/') {
    if (strcmp(cc_b, "0")) { if (cc_b[0] == '-') memmove(cc_b, cc_b + 1, strlen(cc_b)); else if (strlen(cc_b) < 11) { memmove(cc_b + 1, cc_b, strlen(cc_b) + 1); cc_b[0] = '-'; } } }
  else if (c == '%') { cc_set(atof(cc_b) / 100.0); cc_fresh = 1; }
  else if (c == '=') { cc_eval(); cc_op = 0; cc_fresh = 1; }
  else { if (cc_op && !cc_fresh) cc_eval(); if (!cc_err) { cc_a = atof(cc_b); cc_op = c; cc_fresh = 1; } }
  cc_show(); }
static char cc_key(uint32_t id) { return id == 3 ? '/' : id == 7 ? 'x' : id == 11 ? '-' : id == 15 ? '+' : 0; }
static void cc_draw(lv_event_t *e) {
  lv_obj_draw_part_dsc_t *d = lv_event_get_param(e);
  if (d->class_p != &lv_btnmatrix_class || d->type != LV_BTNMATRIX_DRAW_PART_BTN || !d->rect_dsc) return;
  char k = cc_key(d->id); lv_color_t bg, tx = FG;
  if (k) { if (cc_op == k && cc_fresh) { bg = FG; tx = BG; } else bg = lv_color_mix(ACC, PANEL, 150); }
  else if (d->id == 19) { bg = ACC; tx = BG; }
  else if (d->id < 3) bg = lv_color_mix(FG, PANEL, 50);
  else return;
  d->rect_dsc->bg_color = bg; if (d->label_dsc) d->label_dsc->color = tx; }
#if LV_FONT_MONTSERRAT_28
#define CALC_BIG (&lv_font_montserrat_28)
#else
extern const lv_font_t kf14;
#define CALC_BIG (&kf14)
#endif
void ui_calc(void) {
  static const char *KEYS[] = {"C","+/-","%","/","\n","7","8","9","x","\n","4","5","6","-","\n","1","2","3","+","\n","0",".","<","=",""};
  new_page(); cur = 2; strcpy(cc_b, "0"); cc_a = 0; cc_op = 0; cc_fresh = 1; cc_err = 0;
  cc_x = mk_label(page, &kf12, lv_color_hex(0x8A8F98)); lv_obj_set_width(cc_x, 224); lv_obj_set_style_text_align(cc_x, LV_TEXT_ALIGN_RIGHT, 0); lv_obj_align(cc_x, LV_ALIGN_TOP_RIGHT, -8, 8);
  cc_l = lv_label_create(page); lv_obj_set_style_text_font(cc_l, CALC_BIG, 0); lv_obj_set_style_text_color(cc_l, FG, 0);
  lv_label_set_long_mode(cc_l, LV_LABEL_LONG_CLIP); lv_obj_set_width(cc_l, 224); lv_obj_set_style_text_align(cc_l, LV_TEXT_ALIGN_RIGHT, 0);
  lv_obj_align(cc_l, LV_ALIGN_TOP_RIGHT, -8, 24); cc_show();
  lv_obj_t *m = lv_btnmatrix_create(page); lv_btnmatrix_set_map(m, KEYS); lv_obj_set_size(m, 228, 164); lv_obj_align(m, LV_ALIGN_BOTTOM_MID, 0, -6);
  lv_obj_set_style_bg_opa(m, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(m, 0, 0); lv_obj_set_style_pad_all(m, 0, 0);
  lv_obj_set_style_pad_row(m, 4, 0); lv_obj_set_style_pad_column(m, 4, 0);
  lv_obj_set_style_bg_color(m, PANEL, LV_PART_ITEMS); lv_obj_set_style_text_color(m, FG, LV_PART_ITEMS);
  lv_obj_set_style_text_font(m, &lv_font_montserrat_14, LV_PART_ITEMS); lv_obj_set_style_radius(m, 8, LV_PART_ITEMS);
  lv_obj_set_style_border_width(m, 0, LV_PART_ITEMS); lv_obj_set_style_shadow_width(m, 0, LV_PART_ITEMS);
  lv_obj_set_style_bg_opa(m, 150, LV_PART_ITEMS | LV_STATE_PRESSED);
  lv_obj_add_event_cb(m, cc_draw, LV_EVENT_DRAW_PART_BEGIN, NULL);
  lv_obj_add_event_cb(m, cc_cb, LV_EVENT_VALUE_CHANGED, NULL); }
