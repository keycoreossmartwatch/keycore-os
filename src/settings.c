#include <stdio.h>
#include <string.h>
#include "kos.h"

/* instalacion: idioma y zona horaria; la hora se pone sola */
static wheel_t *wl, *wt; static lv_obj_t *wpre; static const char *zp[64]; static int taps;
static const char *LN[7] = {"English", "Español", "Français", "Português", "Русский", "Bahasa Indonesia", "Deutsch"};
static void wiz_next(lv_event_t *e) { (void)e; sv.lang = wheel_sel(wl); save(); ui_wiz(1); }
static void wiz_fin(lv_event_t *e) { (void)e; sv.tz = wheel_sel(wt); sv.done = 1; save(); ui_lock(); }
static void tz_pre(int s, void *u) { (void)u; hal_time_t h; sv.tz = s; kos_time(&h); setf(wpre, "%02d:%02d", h.h, h.mi); }
void ui_wiz(int s) {
  new_page();
  if (s == 0) { title(page, T(S_LANG)); wl = wheel_new(page, 200, 5, 0, -9, LN, 7, sv.lang, 0, NULL, NULL);
    lv_obj_align(btn(page, T(S_NEXT), 180, wiz_next), LV_ALIGN_BOTTOM_MID, 0, -4); }
  else { title(page, T(S_TZ)); for (int i = 0; i < NZ; i++) zp[i] = ZN[i].n;
    wpre = mk_label(page, &kf28, FG); lv_obj_align(wpre, LV_ALIGN_TOP_MID, 0, 36);
    wt = wheel_new(page, 200, 3, 0, 28, zp, NZ, sv.tz, 0, tz_pre, NULL); tz_pre(sv.tz, NULL);
    lv_obj_align(btn(page, T(S_FIN), 180, wiz_fin), LV_ALIGN_BOTTOM_MID, 0, -4); } }

/* restablecer: pantalla gris, 15 s, mensajes traducidos, vuelve al inicio de la instalacion */
static lv_obj_t *rs_txt, *rs_pct; static int rs_t;
static void rs_tick(lv_timer_t *t) { (void)t; rs_t++;
  static const int ids[6] = {S_R1, S_R2, S_R3, S_R4, S_R5, S_R5}; int step = rs_t / 25; if (step > 5) step = 5;
  lv_label_set_text(rs_txt, T(ids[step])); setf(rs_pct, "%s  %d%%", T(S_LOADING), rs_t * 100 / 150);
  if (rs_t >= 150) { kos_defaults(); save(); hal_set_brightness(sv.bri); busy = 0; ui_wiz(0); } }
void ui_reset(void) {
  busy = 1; new_page(); lv_obj_set_style_bg_color(page, lv_color_hex(0x2B2D31), 0);
  lv_obj_t *o = lv_spinner_create(page, 1500, 100); lv_obj_set_size(o, 124, 124); lv_obj_align(o, LV_ALIGN_CENTER, 0, -28);
  lv_obj_set_style_arc_color(o, ACC, LV_PART_INDICATOR); lv_obj_set_style_arc_width(o, 8, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(o, lv_color_hex(0x3A3D44), LV_PART_MAIN); lv_obj_set_style_arc_width(o, 8, LV_PART_MAIN);
  lv_obj_t *i = lv_spinner_create(page, 800, 70); lv_obj_set_size(i, 80, 80); lv_obj_align(i, LV_ALIGN_CENTER, 0, -28);
  lv_obj_set_style_arc_color(i, lv_color_hex(0xDDDDDD), LV_PART_INDICATOR); lv_obj_set_style_arc_width(i, 5, LV_PART_INDICATOR);
  lv_obj_set_style_arc_color(i, lv_color_hex(0x3A3D44), LV_PART_MAIN); lv_obj_set_style_arc_width(i, 5, LV_PART_MAIN);
  rs_pct = mk_label(page, &kf16, FG); lv_obj_align(rs_pct, LV_ALIGN_CENTER, 0, 54);
  rs_txt = mk_label(page, &kf12, lv_color_hex(0xB5B8BF)); lv_obj_set_width(rs_txt, 220); lv_obj_set_style_text_align(rs_txt, LV_TEXT_ALIGN_CENTER, 0); lv_obj_align(rs_txt, LV_ALIGN_CENTER, 0, 82);
  rs_t = 0; tick = lv_timer_create(rs_tick, 100, NULL); rs_tick(NULL); }

/* ajustes: brillo, PIN, caracteristicas del equipo y boton del easter egg */
static void bri_cb(lv_event_t *e) { sv.bri = lv_slider_get_value(lv_event_get_target(e)); hal_set_brightness(sv.bri); save(); }
static void pin_cb(lv_event_t *e) { (void)e; if (sv.pin_on) { sv.pin_on = 0; save(); ui_settings(); } else ui_pad(1); }
static void rst_cb(lv_event_t *e) { (void)e; ui_confirm(T(S_SURERESET), ui_reset); }
static void about_cb(lv_event_t *e) { (void)e; if (++taps >= 10) { taps = 0; ui_pong(); } }
static void aboutdev_cb(lv_event_t *e) { (void)e; ui_about(); }
static void touch_cb(lv_event_t *e) { (void)e; ui_touch_toggle(); ui_settings(); }
void ui_settings(void) {
  new_page(); taps = 0; lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scroll_dir(page, LV_DIR_VER); lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_style_pad_all(page, 8, 0); lv_obj_set_style_pad_row(page, 8, 0);
  lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN); lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *t = mk_label(page, &kf16, ACC); lv_label_set_text(t, T(S_SET));
  lv_obj_t *b = mk_label(page, &kf14, FG); lv_label_set_text(b, T(S_BRI));
  lv_obj_t *s = lv_slider_create(page); lv_obj_set_width(s, 180); lv_slider_set_range(s, 5, 100); lv_slider_set_value(s, sv.bri, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(s, ACC, LV_PART_INDICATOR); lv_obj_set_style_bg_color(s, ACC, LV_PART_KNOB); lv_obj_add_event_cb(s, bri_cb, LV_EVENT_VALUE_CHANGED, NULL);
  char pb[48]; snprintf(pb, sizeof pb, "PIN: %s", sv.pin_on ? T(S_ON) : T(S_OFF)); btn(page, pb, 200, pin_cb); char tb[56]; snprintf(tb, sizeof tb, "%s: %s", T(S_TOUCH), sv.touch ? T(S_ON) : T(S_OFF)); btn(page, tb, 200, touch_cb);
  btn(page, T(S_ABOUT), 200, aboutdev_cb);
  btn(page, T(S_RESET), 200, rst_cb); ui_logo_button(page); }

/* temas: color, 6 fondos y estilo de iconos */
static void th_cb(lv_event_t *e) { sv.th = (int)(intptr_t)lv_event_get_user_data(e); save(); ui_themes(); }
static void wp_cb(lv_event_t *e) { sv.wp = (int)(intptr_t)lv_event_get_user_data(e); save(); ui_themes(); }
static void ist_cb(lv_event_t *e) { if (sv.launcher == 1) { ui_notice(T(S_NOICONS)); return; } sv.ist = (int)(intptr_t)lv_event_get_user_data(e); save(); ui_themes(); }
static void ln_cb(lv_event_t *e) { sv.launcher = (int)(intptr_t)lv_event_get_user_data(e); save(); ui_themes(); }
void ui_themes(void) {
  new_page(); title(page, T(S_THEMES)); lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scroll_dir(page, LV_DIR_VER); lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);
  for (int i = 0; i < 8; i++) { lv_obj_t *b = lv_btn_create(page); lv_obj_set_size(b, 32, 32); lv_obj_set_pos(b, 16 + (i % 4) * 56, 38 + (i / 4) * 38);
    lv_obj_set_style_radius(b, 0, 0); lv_obj_set_style_bg_color(b, lv_color_hex(THEMES[i]), 0); lv_obj_set_style_shadow_width(b, 0, 0);
    lv_obj_set_style_border_width(b, i == sv.th ? 3 : 0, 0); lv_obj_set_style_border_color(b, FG, 0); lv_obj_add_event_cb(b, th_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i); }
  lv_obj_t *l = mk_label(page, &kf12, FG); lv_label_set_text(l, T(S_WALL)); lv_obj_set_pos(l, 10, 116);
  for (int i = 0; i < 6; i++) { lv_obj_t *b = lv_btn_create(page); lv_obj_set_size(b, 68, 30); lv_obj_set_pos(b, 10 + (i % 3) * 74, 134 + (i / 3) * 38);
    lv_obj_set_style_bg_color(b, lv_color_hex(WPC[i][0]), 0); lv_obj_set_style_bg_grad_color(b, lv_color_hex(WPC[i][1]), 0); lv_obj_set_style_bg_grad_dir(b, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_shadow_width(b, 0, 0); lv_obj_set_style_radius(b, 0, 0); lv_obj_set_style_border_width(b, i == sv.wp ? 3 : 1, 0); lv_obj_set_style_border_color(b, i == sv.wp ? FG : PANEL, 0);
    lv_obj_add_event_cb(b, wp_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i); }
  l = mk_label(page, &kf12, FG); lv_label_set_text(l, T(S_ICONS)); lv_obj_set_pos(l, 10, 212);
  for (int i = 0; i < 3; i++) { lv_obj_t *o = icon_s(page, 0, i); lv_obj_set_pos(o, 24 + i * 72, 232); lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE);
    if (i == sv.ist) { lv_obj_set_style_outline_width(o, 3, 0); lv_obj_set_style_outline_color(o, FG, 0); lv_obj_set_style_outline_pad(o, 2, 0); }
    if (sv.launcher == 1) { lv_obj_set_style_outline_width(o, 0, 0); lv_obj_set_style_bg_color(o, lv_color_hex(0x3A3D44), 0); lv_obj_set_style_bg_grad_dir(o, LV_GRAD_DIR_NONE, 0);
      lv_obj_set_style_border_color(o, lv_color_hex(0x4A4D55), 0); lv_obj_set_style_shadow_width(o, 0, 0); lv_obj_set_style_text_color(lv_obj_get_child(o, 0), lv_color_hex(0x7A7D85), 0); }
    lv_obj_add_event_cb(o, ist_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i); }
  lv_obj_t *ll = mk_label(page, &kf12, FG); lv_label_set_text(ll, T(S_LAUNCHER)); lv_obj_set_pos(ll, 10, 290);
  for (int i = 0; i < 2; i++) { lv_obj_t *b = btn(page, i ? "Keycore Default" : T(S_CLASSIC), 114, NULL); lv_obj_set_size(b, 114, 36); lv_obj_set_pos(b, 4 + i * 118, 308);
    lv_obj_set_style_border_color(b, i == sv.launcher ? FG : ACC, 0); lv_obj_set_style_border_width(b, i == sv.launcher ? 4 : 1, 0); lv_obj_add_event_cb(b, ln_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i); } }
