#include <stdio.h>
#include <string.h>
#include "kos.h"
#define EGG_TAPS 10   /* toques para entrar al easter egg; pon 1 si lo quieres con un solo toque */

/* ---- Acerca del dispositivo: texto decorado, ligero ---- */
void ui_about(void) {
  new_page(); lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scroll_dir(page, LV_DIR_VER); lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);
  title(page, T(S_ABOUT));
  lv_obj_t *h = mk_label(page, &kf14, FG); lv_obj_set_style_text_letter_space(h, 3, 0); lv_label_set_text(h, "KEYCORE OS"); lv_obj_set_pos(h, 14, 42);
  lv_obj_t *v = mk_label(page, &kf12, ACC); lv_label_set_text(v, "1.0  -  MIT"); lv_obj_set_pos(v, 14, 62);
  lv_obj_t *r = lv_obj_create(page); lv_obj_set_size(r, 212, 2); lv_obj_set_pos(r, 14, 84); lv_obj_set_style_bg_color(r, ACC, 0); lv_obj_set_style_border_width(r, 0, 0);
  lv_obj_set_style_radius(r, 0, 0); lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  char sb[400]; hal_sysinfo(sb, sizeof sb); int y = 98;
  for (char *ln = strtok(sb, "\n"); ln; ln = strtok(NULL, "\n")) { char *c = strstr(ln, ": "); if (!c) continue; *c = 0;
    lv_obj_t *k = mk_label(page, &kf12, lv_color_hex(0x8A8F98)); lv_label_set_text(k, ln); lv_obj_set_pos(k, 14, y);
    lv_obj_t *val = mk_label(page, &kf12, FG); lv_label_set_long_mode(val, LV_LABEL_LONG_WRAP); lv_obj_set_width(val, 128); lv_label_set_text(val, c + 2); lv_obj_set_pos(val, 98, y);
    lv_obj_update_layout(val); int hh = lv_obj_get_height(val); y += (hh < 16 ? 16 : hh) + 8; }
  lv_obj_t *f = mk_label(page, &kf12, lv_color_hex(0x8A8F98)); lv_label_set_long_mode(f, LV_LABEL_LONG_WRAP); lv_obj_set_width(f, 212); lv_label_set_text(f, T(S_READ)); lv_obj_set_pos(f, 14, y + 6);
  lv_obj_t *sp = lv_obj_create(page); lv_obj_set_size(sp, 2, 2); lv_obj_set_pos(sp, 0, y + 56); lv_obj_set_style_bg_opa(sp, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(sp, 0, 0); lv_obj_clear_flag(sp, LV_OBJ_FLAG_CLICKABLE); }

/* ---- Logo K (cuadro negro, borde blanco) con animacion; al completar los toques entra al easter egg ---- */
static lv_obj_t *logo, *bar; static int taps, ring_cx, ring_cy;
static void logo_draw(lv_event_t *e) {
  lv_obj_t *o = lv_event_get_target(e); lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(o, &a); int w = a.x2 - a.x1 + 1;
  lv_draw_rect_dsc_t rd; lv_draw_rect_dsc_init(&rd); rd.bg_opa = LV_OPA_TRANSP; rd.border_color = FG; rd.border_width = 1; rd.border_opa = LV_OPA_COVER; rd.radius = 0;
  int in = 5 * w / 64; lv_area_t ia = {a.x1 + in, a.y1 + in, a.x2 - in, a.y2 - in}; lv_draw_rect(c, &rd, &ia);
  lv_draw_line_dsc_t d; lv_draw_line_dsc_init(&d); d.color = FG; d.width = 4 * w / 64 + 1; d.round_start = 1; d.round_end = 1;
  lv_point_t p1 = {a.x1 + 23 * w / 64, a.y1 + 15 * w / 64}, p2 = {a.x1 + 23 * w / 64, a.y1 + 49 * w / 64}, p3 = {a.x1 + 25 * w / 64, a.y1 + 33 * w / 64},
             p4 = {a.x1 + 43 * w / 64, a.y1 + 15 * w / 64}, p5 = {a.x1 + 30 * w / 64, a.y1 + 29 * w / 64}, p6 = {a.x1 + 43 * w / 64, a.y1 + 49 * w / 64};
  lv_draw_line(c, &d, &p1, &p2); lv_draw_line(c, &d, &p3, &p4); lv_draw_line(c, &d, &p5, &p6); }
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
  lv_obj_set_style_border_width(logo, 2, 0); lv_obj_set_style_radius(logo, 0, 0); lv_obj_set_style_pad_all(logo, 0, 0); lv_obj_clear_flag(logo, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(logo, logo_draw, LV_EVENT_DRAW_MAIN, NULL); lv_obj_add_event_cb(logo, logo_tap, LV_EVENT_CLICKED, NULL);
  bar = lv_bar_create(p); lv_obj_set_size(bar, 64, 4); lv_bar_set_range(bar, 0, EGG_TAPS); lv_bar_set_value(bar, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(bar, PANEL, 0); lv_obj_set_style_bg_color(bar, ACC, LV_PART_INDICATOR); lv_obj_set_style_radius(bar, 0, 0); lv_obj_set_style_radius(bar, 0, LV_PART_INDICATOR); }
