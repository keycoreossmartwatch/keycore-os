#include <math.h>
#include <stdio.h>
#include <string.h>
#include "kos.h"
/* Rueda propia: arrastre, inercia, ajuste a un valor, scroll del mouse y flechas. No usa lv_roller. */
struct wheel { lv_obj_t *box, *lab[7]; const char *const *it; int n, wrap, rows, rh, w, last, target, moved, dragpx;
  float pos, vel; void (*cb)(int, void *); void *ud; lv_timer_t *tm; };
static wheel_t *curw;
static int wm(int i, int n) { i %= n; return i < 0 ? i + n : i; }
static void w_draw(wheel_t *w) {
  int L = w->rows + 2, lh = lv_font_get_line_height(&kf16), base = (int)floorf(w->pos);
  for (int j = 0; j < L; j++) { int idx = base - L / 2 + j; float d = (float)idx - w->pos; lv_obj_t *l = w->lab[j];
    if (!w->wrap && (idx < 0 || idx >= w->n)) { lv_obj_add_flag(l, LV_OBJ_FLAG_HIDDEN); continue; }
    lv_obj_clear_flag(l, LV_OBJ_FLAG_HIDDEN);
    const char *s = w->it[wm(idx, w->n)]; if ((const char *)lv_label_get_text(l) != s) lv_label_set_text_static(l, s);
    lv_obj_set_y(l, (w->rows * w->rh - w->rh) / 2 + (int)(d * w->rh) + (w->rh - lh) / 2);
    int op = 255 - (int)(fabsf(d) * 90); lv_obj_set_style_text_opa(l, op < 40 ? 40 : op, 0); } }
static void w_set(wheel_t *w, float p) {
  if (!w->wrap) { if (p < 0) p = 0; if (p > w->n - 1) p = (float)(w->n - 1); }
  w->pos = p; int s = wm((int)lroundf(p), w->n);
  if (s != w->last) { w->last = s; if (w->cb) w->cb(s, w->ud); } w_draw(w); }
static void w_snap(wheel_t *w, int t) { if (!w->wrap) { if (t < 0) t = 0; if (t > w->n - 1) t = w->n - 1; } w->target = t; lv_timer_resume(w->tm); }
static void w_tick(lv_timer_t *t) { wheel_t *w = t->user_data; float d = (float)w->target - w->pos;
  if (fabsf(d) < 0.02f) { w_set(w, (float)w->target); if (w->wrap) { w->pos = (float)wm(w->target, w->n); w->target = (int)w->pos; } lv_timer_pause(t); w_draw(w); return; }
  w_set(w, w->pos + d * 0.28f); }
static void w_ev(lv_event_t *e) {
  wheel_t *w = lv_event_get_user_data(e); lv_event_code_t c = lv_event_get_code(e); lv_indev_t *in = lv_indev_get_act();
  if (c == LV_EVENT_DELETE) { lv_timer_del(w->tm); if (curw == w) curw = NULL; lv_mem_free(w); return; }
  if (c == LV_EVENT_PRESSED) { lv_timer_pause(w->tm); w->vel = 0; w->moved = 0; w->dragpx = 0; curw = w; w->target = (int)lroundf(w->pos); }
  else if (c == LV_EVENT_PRESSING) { lv_point_t v; lv_indev_get_vect(in, &v); w->dragpx += v.y < 0 ? -v.y : v.y; if (w->dragpx > 6) w->moved = 1;
    float dr = -(float)v.y / w->rh; w->vel = w->vel * 0.5f + dr * 0.5f; if (w->moved) w_set(w, w->pos + dr); }
  else if (c == LV_EVENT_RELEASED || c == LV_EVENT_PRESS_LOST) {
    if (!w->moved && c == LV_EVENT_RELEASED) { lv_point_t p; lv_indev_get_point(in, &p); lv_area_t a; lv_obj_get_coords(w->box, &a); int cy = (a.y1 + a.y2) / 2;
      w_snap(w, (int)lroundf(w->pos) + (p.y < cy - w->rh / 2 ? -1 : p.y > cy + w->rh / 2 ? 1 : 0)); }
    else w_snap(w, (int)lroundf(w->pos + w->vel * 5)); } }
wheel_t *wheel_new(lv_obj_t *p, int w, int rows, int x, int y, const char *const *it, int n, int sel, int wrap, void (*cb)(int, void *), void *ud) {
  wheel_t *o = lv_mem_alloc(sizeof *o); memset(o, 0, sizeof *o); o->it = it; o->n = n; o->wrap = wrap; o->rows = rows; o->rh = 32; o->w = w; o->cb = cb; o->ud = ud;
  o->pos = (float)sel; o->target = sel; o->last = sel;
  lv_obj_t *b = lv_obj_create(p); o->box = b; lv_obj_set_size(b, w, rows * o->rh); lv_obj_align(b, LV_ALIGN_CENTER, x, y);
  lv_obj_set_style_bg_color(b, PANEL, 0); lv_obj_set_style_border_width(b, 0, 0); lv_obj_set_style_radius(b, 0, 0); lv_obj_set_style_pad_all(b, 0, 0);
  lv_obj_clear_flag(b, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t *band = lv_obj_create(b); lv_obj_set_size(band, w, o->rh); lv_obj_set_pos(band, 0, (rows - 1) * o->rh / 2);
  lv_obj_set_style_bg_color(band, ACC, 0); lv_obj_set_style_bg_opa(band, 70, 0); lv_obj_set_style_border_width(band, 0, 0); lv_obj_set_style_radius(band, 0, 0);
  lv_obj_clear_flag(band, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  for (int j = 0; j < rows + 2; j++) { lv_obj_t *l = lv_label_create(b); o->lab[j] = l; lv_obj_set_width(l, w); lv_obj_set_x(l, 0);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0); lv_obj_set_style_text_font(l, &kf16, 0); lv_obj_set_style_text_color(l, FG, 0); }
  o->tm = lv_timer_create(w_tick, 16, o); lv_timer_pause(o->tm);
  lv_obj_add_event_cb(b, w_ev, LV_EVENT_ALL, o); if (!curw) curw = o; w_draw(o); return o; }
int wheel_sel(wheel_t *w) { return wm((int)lroundf(w->pos), w->n); }
void wheel_reset(void) { curw = NULL; }
void wheel_nudge(int d) { if (curw && d) w_snap(curw, curw->target + d); }
void ui_scroll(int dy) { wheel_nudge(dy > 0 ? -1 : dy < 0 ? 1 : 0); }
void numtab(char (*buf)[8], const char **p, int from, int n, const char *fmt) { for (int i = 0; i < n; i++) { snprintf(buf[i], 8, fmt, from + i); p[i] = buf[i]; } }
