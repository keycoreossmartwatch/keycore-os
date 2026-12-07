#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include "kos.h"

Save sv;
const uint32_t THEMES[8] = {0x00A8DF, 0x2ECC71, 0xFF9F1C, 0xFF4D6D, 0xA66CFF, 0x00D1B2, 0xF2C94C, 0xFFFFFF};
const uint32_t WPC[6][2] = {{0x0A1A2A, 0}, {0x2A0A2A, 0}, {0x0A2A1A, 0}, {0, 0}, {0x2A0A0A, 0}, {0x23262B, 0}};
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
static void clk(lv_obj_t *l) { lv_obj_add_flag(l, LV_OBJ_FLAG_CLICKABLE); lv_obj_set_ext_click_area(l, 14); lv_obj_add_event_cb(l, back_cb, LV_EVENT_CLICKED, NULL); }
void title(lv_obj_t *p, const char *t) {
  lv_obj_t *c = mk_label(p, &kic20, ACC); lv_label_set_text(c, gl(0xF053)); lv_obj_set_pos(c, 12, 10); clk(c);
  lv_obj_t *l = mk_label(p, &kf16, ACC); lv_label_set_text(l, t); lv_obj_set_pos(l, 34, 8); clk(l); }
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
static lv_obj_t *f1, *f2, *f3, *fb;
static void face_upd(lv_timer_t *t) { (void)t; hal_time_t h; kos_time(&h); int b = hal_battery();
  setf(f1, "%02d:%02d", h.h, h.mi); setf(f2, "%04d-%02d-%02d", h.y, h.mo, h.d); setf(f3, "%d%%%s", b, hal_charging() ? "  +" : ""); lv_bar_set_value(fb, b, LV_ANIM_OFF); }
static void ui_grid(void);
static void grid_cb(lv_event_t *e) { (void)e; ui_grid(); }
void ui_face(void) {
  new_page(); cur = 0; locked = 0;
  lv_obj_set_style_bg_color(page, lv_color_hex(WPC[sv.wp][0]), 0); lv_obj_set_style_bg_grad_color(page, lv_color_hex(WPC[sv.wp][1]), 0); lv_obj_set_style_bg_grad_dir(page, LV_GRAD_DIR_VER, 0);
  f1 = mk_label(page, &kf48, FG); lv_obj_set_pos(f1, 14, 50);
  f2 = mk_label(page, &kf16, ACC); lv_obj_set_pos(f2, 16, 112);
  if (sv.al_on) { lv_obj_t *a = mk_label(page, &kf14, FG); setf(a, "%s  %02d:%02d", T(S_ALARM), sv.al_h, sv.al_m); lv_obj_set_pos(a, 16, 140); }
  f3 = mk_label(page, &kf14, FG); lv_obj_set_pos(f3, 16, 196);
  fb = lv_bar_create(page); lv_obj_set_size(fb, 208, 4); lv_obj_set_pos(fb, 16, 220); lv_bar_set_range(fb, 0, 100);
  lv_obj_set_style_bg_color(fb, PANEL, 0); lv_obj_set_style_bg_color(fb, ACC, LV_PART_INDICATOR); lv_obj_set_style_radius(fb, 0, 0); lv_obj_set_style_radius(fb, 0, LV_PART_INDICATOR);
  lv_obj_add_event_cb(page, grid_cb, LV_EVENT_CLICKED, NULL); tick = lv_timer_create(face_upd, 500, NULL); face_upd(NULL); }

/* menu de mosaicos: icono arriba, nombre pequeño y ordenado abajo */
typedef struct { int ic, sid; const char *lit; void (*open)(void); } App;
static const App apps[] = {
  {0, S_CLOCK, 0, ui_clock}, {1, S_STOPW, 0, ui_stop}, {2, S_TORCH, 0, ui_torch}, {3, S_NOTES, 0, ui_notes}, {4, S_CAL, 0, ui_cal}, {11, 0, "Bluetooth", ui_bt},
  {6, S_THEMES, 0, ui_themes}, {5, S_SET, 0, ui_settings}, {7, 0, "KeyRUN", ui_keyrun}, {8, 0, "5098", ui_5098}, {9, 0, "Blocks", ui_blocks} };
static void tile_cb(lv_event_t *e) { apps[(int)(intptr_t)lv_event_get_user_data(e)].open(); }
static void ui_tiles(void) {
  new_page(); cur = 1; lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_style_pad_all(page, 6, 0); lv_obj_set_style_pad_row(page, 4, 0); lv_obj_set_style_pad_column(page, 4, 0);
  lv_obj_set_flex_flow(page, LV_FLEX_FLOW_ROW_WRAP); lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  for (int i = 0; i < (int)(sizeof apps / sizeof *apps); i++) {
    lv_obj_t *b = lv_btn_create(page); lv_obj_set_size(b, 110, 84);
    lv_obj_set_style_radius(b, 0, 0); lv_obj_set_style_shadow_width(b, 0, 0); lv_obj_set_style_border_width(b, 0, 0);
    lv_obj_set_style_bg_color(b, lv_color_mix(ACC, BG, i % 3 == 0 ? 150 : i % 3 == 1 ? 110 : 80), 0); lv_obj_set_style_bg_opa(b, 200, LV_STATE_PRESSED);
    lv_obj_align(icon(b, apps[i].ic), LV_ALIGN_TOP_LEFT, 8, 6);
    lv_obj_t *n = mk_label(b, &kf12, FG); lv_obj_set_style_text_letter_space(n, 1, 0); lv_label_set_long_mode(n, LV_LABEL_LONG_DOT); lv_obj_set_width(n, 96);
    lv_label_set_text(n, apps[i].lit ? apps[i].lit : T(apps[i].sid)); lv_obj_align(n, LV_ALIGN_BOTTOM_LEFT, 8, -8);
    lv_obj_add_event_cb(b, tile_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i); } }
/* Keycore Default: lanzador de rueda, sin iconos; se controla arrastrando, con la rueda del mouse o flechas + espacio */
static wheel_t *wmw; static const char *wmn[16];
static void wm_open(lv_event_t *e) { (void)e; apps[wheel_sel(wmw)].open(); }
static void wm_dir(int d) { if (d == 2) wheel_nudge(-1); else if (d == 3) wheel_nudge(1); else if (d == 4) wm_open(NULL); }
static void ui_wheelmenu(void) {
  new_page(); cur = 1; int n = (int)(sizeof apps / sizeof *apps);
  for (int i = 0; i < n; i++) wmn[i] = apps[i].lit ? apps[i].lit : T(apps[i].sid);
  lv_obj_t *t = mk_label(page, &kf12, ACC); lv_obj_set_style_text_letter_space(t, 2, 0); lv_label_set_text(t, "KEYCORE"); lv_obj_set_pos(t, 14, 12);
  wmw = wheel_new(page, 212, 5, 0, -10, wmn, n, 0, 1, NULL, NULL);
  lv_obj_align(btn(page, T(S_OPEN), 212, wm_open), LV_ALIGN_BOTTOM_MID, 0, -8); gdir = wm_dir; }
static void ui_grid(void) { if (sv.launcher == 1) ui_wheelmenu(); else ui_tiles(); }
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
int ui_touch(void) { return sv.touch; }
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
  new_page(); pad_mode = mode; pad_n = 0; pad_b[0] = 0; if (!mode) locked = 1; title(page, mode ? T(S_NEWPIN) : T(S_ENTERPIN));
  pad_l = mk_label(page, &kf16, FG); lv_label_set_text(pad_l, "- - - -"); lv_obj_align(pad_l, LV_ALIGN_TOP_MID, 0, 36);
  lv_obj_t *m = lv_btnmatrix_create(page); lv_btnmatrix_set_map(m, PADMAP); lv_obj_set_size(m, 210, 150); lv_obj_align(m, LV_ALIGN_BOTTOM_MID, 0, -8);
  lv_obj_set_style_bg_opa(m, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(m, 0, 0); lv_obj_set_style_bg_color(m, PANEL, LV_PART_ITEMS);
  lv_obj_set_style_text_color(m, FG, LV_PART_ITEMS); lv_obj_set_style_text_font(m, &kf16, LV_PART_ITEMS); lv_obj_add_event_cb(m, pad_cb, LV_EVENT_VALUE_CHANGED, NULL); }

void ui_init(void) {
  kos_defaults(); if (hal_load(&sv, sizeof sv) != (int)sizeof sv) kos_defaults();
  sv.note[sizeof sv.note - 1] = 0; if (sv.lang < 0 || sv.lang > 6) sv.lang = 0; if (sv.tz < 0 || sv.tz >= NZ) sv.tz = 0;
  if (sv.th < 0 || sv.th > 7) sv.th = 0; if (sv.wp < 0 || sv.wp > 5) sv.wp = 0; if (sv.ist < 0 || sv.ist > 2) sv.ist = 0; if (sv.nev < 0 || sv.nev > 16) sv.nev = 0;
  lv_obj_set_style_bg_color(lv_scr_act(), BG, 0); hal_set_brightness(sv.bri); lastchg = hal_charging(); sv.bt_addr[17] = 0; sv.bt_name[31] = 0; if (sv.ble && sv.bt_addr[0]) hal_ble_link(sv.bt_addr);
  lv_timer_create(alarm_tick, 1000, NULL); lv_timer_create(chg_poll, 300, NULL);
  if (sv.done) ui_lock(); else ui_wiz(0); }
