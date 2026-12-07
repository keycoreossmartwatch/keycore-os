#include <stdio.h>
#include <string.h>
#include "kos.h"

/* reloj + alarma con boton "Poner alarma" */
static lv_obj_t *al_info, *al_lbl;
static void clk_upd(lv_timer_t *t) { (void)t; hal_time_t h; kos_time(&h); setf(l1, "%02d:%02d:%02d", h.h, h.mi, h.s); }
static void al_h(int s, void *u) { (void)u; sv.al_h = s; save(); }
static void al_m(int s, void *u) { (void)u; sv.al_m = s; save(); }
static void al_refresh(void) { if (sv.al_on) setf(al_info, "%s  %02d:%02d", T(S_ALARM), sv.al_h, sv.al_m); else lv_label_set_text(al_info, "");
  lv_label_set_text(al_lbl, sv.al_on ? T(S_CANCELAL) : T(S_SETAL)); }
static void al_set(lv_event_t *e) { (void)e; sv.al_on = !sv.al_on; al_fired = -1; save(); al_refresh(); }
void ui_clock(void) {
  static char hb[24][8], mb[60][8]; static const char *hp[24], *mp[60];
  new_page(); title(page, T(S_CLOCK)); l1 = mk_label(page, &kf28, FG); lv_obj_align(l1, LV_ALIGN_TOP_MID, 0, 34);
  numtab(hb, hp, 0, 24, "%02d"); numtab(mb, mp, 0, 60, "%02d");
  wheel_new(page, 76, 3, -46, 6, hp, 24, sv.al_h, 1, al_h, NULL); wheel_new(page, 76, 3, 46, 6, mp, 60, sv.al_m, 1, al_m, NULL);
  lv_obj_t *c = mk_label(page, &kf28, FG); lv_label_set_text(c, ":"); lv_obj_align(c, LV_ALIGN_CENTER, 0, 4);
  al_info = mk_label(page, &kf14, ACC); lv_obj_align(al_info, LV_ALIGN_BOTTOM_MID, 0, -50);
  lv_obj_t *b = btn(page, "", 200, al_set); lv_obj_align(b, LV_ALIGN_BOTTOM_MID, 0, -6); al_lbl = lv_obj_get_child(b, 0); al_refresh();
  tick = lv_timer_create(clk_upd, 500, NULL); clk_upd(NULL); }

/* easter egg: Pong directo; sales con cualquier tecla o Esc */
int ui_anykey(void) { if (in_pong) { in_pong = 0; ui_settings(); return 1; } return 0; }
static lv_obj_t *pl, *ai, *ball; static float bx, by, vx, vy, py, ay; static int ps, as_;
static lv_obj_t *rect(int w, int h) { lv_obj_t *o = lv_obj_create(page); lv_obj_set_size(o, w, h); lv_obj_set_style_bg_color(o, FG, 0);
  lv_obj_set_style_radius(o, 0, 0); lv_obj_set_style_border_width(o, 0, 0); lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); return o; }
static void serve(void) { bx = 120; by = 130; vx = (lv_tick_get() & 1) ? 3 : -3; vy = 2; }
static void pong_press(lv_event_t *e) { (void)e; lv_point_t pt; lv_indev_get_point(lv_indev_get_act(), &pt); py = pt.y - 20; if (py < 24) py = 24; if (py > 196) py = 196; }
static void pong_tick(lv_timer_t *t) { (void)t; bx += vx; by += vy; if (by < 26 || by > 228) vy = -vy;
  ay += (by - 20 - ay) * .08f; if (ay < 24) ay = 24; if (ay > 196) ay = 196;
  if (vx < 0 && bx < 14 && by > py - 4 && by < py + 44) { vx = -vx * 1.05f; vy += (by - py - 20) * .1f; }
  if (vx > 0 && bx > 218 && by > ay - 4 && by < ay + 44) vx = -vx;
  if (vy > 5) vy = 5; if (vy < -5) vy = -5; if (bx < 0) { as_++; serve(); } if (bx > 240) { ps++; serve(); }
  lv_obj_set_pos(pl, 6, (int)py); lv_obj_set_pos(ai, 228, (int)ay); lv_obj_set_pos(ball, (int)bx - 4, (int)by - 4); setf(l1, "%d : %d", ps, as_); }
void ui_pong(void) {
  new_page(); in_pong = 1; title(page, "1.0 Keycore OS"); l1 = mk_label(page, &kf14, FG); lv_obj_align(l1, LV_ALIGN_TOP_MID, 0, 30);
  pl = rect(6, 40); ai = rect(6, 40); ball = rect(8, 8); py = ay = 100; ps = as_ = 0; serve();
  lv_obj_add_event_cb(page, pong_press, LV_EVENT_PRESSING, NULL); tick = lv_timer_create(pong_tick, 16, NULL); }
