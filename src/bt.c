/* KOS_BTNAME */
#ifdef ESP_PLATFORM
#define KOS_BTNAME "Keycore 1.5"
#else
#define KOS_BTNAME "KeycoreWatch1.0"
#endif
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "kos.h"
void ui_set_parent(void (*f)(void));
#define MAXR 6
typedef struct { char label[32], addr[18]; int rssi, own, live; } Row;
static lv_obj_t *st, *rw[MAXR], *rn[MAXR], *rs[MAXR], *rx[MAXR];
static Row R[MAXR]; static int nr, pairing; static uint32_t hold; static char pa[18], pn[32], fa[18], fn[32];
static void do_pair(void) { if (pairing) return; hal_ble_pair(pa); pairing = 1; hold = 0; setf(st, "%s: %s", pn, T(S_BTREQ)); }
static void pair_cb(lv_event_t *e) { int i = (int)(intptr_t)lv_event_get_user_data(e); if (i >= nr || pairing || R[i].own) return;
  snprintf(pa, sizeof pa, "%s", R[i].addr); snprintf(pn, sizeof pn, "%s", R[i].label); char m[120]; snprintf(m, sizeof m, T(S_SUREPAIR), pn); ui_confirm(m, do_pair); }
static void do_forget(void) { hal_ble_forget(fa); if (!strcmp(sv.bt_addr, fa)) { sv.bt_addr[0] = 0; sv.bt_name[0] = 0; save(); } }
static void x_cb(lv_event_t *e) { int i = (int)(intptr_t)lv_event_get_user_data(e); if (i >= nr || !R[i].own) return;
  snprintf(fa, sizeof fa, "%s", R[i].addr); snprintf(fn, sizeof fn, "%s", R[i].label); char m[120]; snprintf(m, sizeof m, T(S_SUREDISC), fn); ui_confirm(m, do_forget); }
static void add(const char *l, const char *a, int rssi, int own, int live) { if (nr >= MAXR) return; for (int i = 0; i < nr; i++) if (!strcmp(R[i].addr, a)) return;
  Row *r = &R[nr++]; snprintf(r->label, sizeof r->label, "%s", l[0] ? l : "Bluetooth"); snprintf(r->addr, sizeof r->addr, "%s", a); r->rssi = rssi; r->own = own; r->live = live; }
static int dist_m(int rssi) { return (int)(powf(10.0f, (-59.0f - (float)rssi) / 20.0f) + 0.5f); }
static void bt_upd(lv_timer_t *t) { (void)t; hal_ble_dev_t cv[MAXR], dv[MAXR]; int done, nc = hal_ble_conn_poll(cv, MAXR), nd = hal_ble_scan_poll(dv, MAXR, &done), p = hal_ble_pair_poll();
  if (pairing && p >= 2) { pairing = 0;
    if (p == 2) { snprintf(sv.bt_addr, sizeof sv.bt_addr, "%s", pa); snprintf(sv.bt_name, sizeof sv.bt_name, "%s", pn); save(); hal_ble_link(sv.bt_addr); }
    setf(st, "%s", T(p == 2 ? S_BTOK : S_BTFAIL)); hold = lv_tick_get(); }
  nr = 0; for (int i = 0; i < nc; i++) add(cv[i].label, cv[i].addr, 0, 1, 1);          /* 1) conectados ahora mismo */
  if (sv.bt_addr[0]) add(sv.bt_name, sv.bt_addr, 0, 1, 0);                              /* 2) tu dispositivo guardado (reconectando) */
  for (int i = 0; i < nd; i++) if (!(sv.bt_maxm > 0 && dv[i].rssi && dist_m(dv[i].rssi) > sv.bt_maxm)) add(dv[i].label, dv[i].addr, dv[i].rssi, 0, 0);          /* 3) el resto */
  for (int i = 0; i < MAXR; i++) { if (i >= nr) { lv_obj_add_flag(rw[i], LV_OBJ_FLAG_HIDDEN); continue; }
    lv_obj_clear_flag(rw[i], LV_OBJ_FLAG_HIDDEN); lv_label_set_text(rn[i], R[i].label); lv_obj_set_width(rn[i], R[i].own ? 92 : 150);
    if (R[i].own) { lv_label_set_text(rs[i], R[i].live ? T(S_CONNECTED) : "..."); lv_obj_align(rs[i], LV_ALIGN_RIGHT_MID, -38, 0); lv_obj_clear_flag(rx[i], LV_OBJ_FLAG_HIDDEN); }
    else { lv_obj_add_flag(rx[i], LV_OBJ_FLAG_HIDDEN); lv_obj_align(rs[i], LV_ALIGN_RIGHT_MID, -4, 0);
      if (R[i].rssi) setf(rs[i], "~%d m", (int)(powf(10.0f, (-59.0f - (float)R[i].rssi) / 20.0f) + 0.5f)); else lv_label_set_text(rs[i], ""); } }
  if (!pairing && (!hold || lv_tick_elaps(hold) > 6000)) { hold = 0;
    lv_label_set_text(st, !sv.ble ? T(S_OFF) : nr ? (done ? "" : T(S_SCANNING)) : (done ? T(S_NODEV) : T(S_SCANNING))); } }
static void bt_sw(lv_event_t *e) { sv.ble = lv_obj_has_state(lv_event_get_target(e), LV_STATE_CHECKED); save(); hal_ble_enable(sv.ble); hal_ble_link(sv.ble ? sv.bt_addr : ""); if (sv.ble) hal_ble_scan_start(); }
static void scan_cb(lv_event_t *e) { (void)e; if (sv.ble) hal_ble_scan_start(); }
static void dist_cb(lv_event_t *e) { (void)e; ui_bt_dist(); }
void ui_bt(void) {
  ui_set_parent(NULL); new_page(); title(page, "Bluetooth"); pairing = 0; hold = 0; nr = 0;
  if (!hal_ble_available()) { lv_obj_t *l = mk_label(page, &kf14, FG); lv_label_set_text(l, T(S_BTNA)); lv_obj_center(l); return; }
  lv_obj_t *r = mk_label(page, &kf14, FG); lv_label_set_text(r, "Bluetooth"); lv_obj_set_pos(r, 14, 40);
  lv_obj_t *sw = lv_switch_create(page); lv_obj_align(sw, LV_ALIGN_TOP_RIGHT, -14, 36); if (sv.ble) lv_obj_add_state(sw, LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(sw, ACC, LV_PART_INDICATOR | LV_STATE_CHECKED); lv_obj_add_event_cb(sw, bt_sw, LV_EVENT_VALUE_CHANGED, NULL);
  lv_obj_t *b = btn(page, T(S_SCAN), 108, scan_cb); lv_obj_set_size(b, 108, 32); lv_obj_set_pos(b, 8, 64);
  lv_obj_t *dbt = btn(page, "", 108, dist_cb); lv_obj_set_size(dbt, 108, 32); lv_obj_set_pos(dbt, 124, 64);
  { char dl[56], mv[16]; if (sv.bt_maxm) snprintf(mv, sizeof mv, "%d m", sv.bt_maxm); else snprintf(mv, sizeof mv, "-"); snprintf(dl, sizeof dl, "%s: %s", T(S_DIST), mv);
    lv_obj_t *l = lv_obj_get_child(dbt, 0); lv_obj_set_style_text_font(l, &kf12, 0); lv_label_set_text(l, dl); }
  lv_obj_t *vis = mk_label(page, &kf12, ACC); setf(vis, "%s %s", T(S_VISIBLE), KOS_BTNAME); lv_obj_set_pos(vis, 10, 102);
  st = mk_label(page, &kf12, FG); lv_label_set_long_mode(st, LV_LABEL_LONG_DOT); lv_obj_set_size(st, 220, 20); lv_obj_set_pos(st, 10, 124);
  lv_obj_t *c = lv_obj_create(page); lv_obj_set_size(c, 232, 88); lv_obj_set_pos(c, 4, 150); lv_obj_set_style_bg_opa(c, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(c, 0, 0);
  lv_obj_set_style_pad_all(c, 2, 0); lv_obj_set_style_pad_row(c, 4, 0); lv_obj_set_scrollbar_mode(c, LV_SCROLLBAR_MODE_OFF); lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  for (int i = 0; i < MAXR; i++) { lv_obj_t *x = lv_btn_create(c); rw[i] = x; lv_obj_set_size(x, 224, 32);
    lv_obj_set_style_radius(x, 0, 0); lv_obj_set_style_bg_color(x, PANEL, 0); lv_obj_set_style_shadow_width(x, 0, 0);
    lv_obj_set_style_border_side(x, LV_BORDER_SIDE_LEFT, 0); lv_obj_set_style_border_width(x, 3, 0); lv_obj_set_style_border_color(x, ACC, 0);
    rn[i] = mk_label(x, &kf14, FG); lv_label_set_long_mode(rn[i], LV_LABEL_LONG_DOT); lv_obj_set_width(rn[i], 150); lv_obj_align(rn[i], LV_ALIGN_LEFT_MID, 6, 0);
    rs[i] = mk_label(x, &kf12, ACC); lv_obj_align(rs[i], LV_ALIGN_RIGHT_MID, -4, 0);
    rx[i] = btn(x, "x", 30, NULL); lv_obj_set_size(rx[i], 30, 24); lv_obj_align(rx[i], LV_ALIGN_RIGHT_MID, -2, 0); lv_obj_add_event_cb(rx[i], x_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    lv_obj_add_event_cb(x, pair_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i); lv_obj_add_flag(x, LV_OBJ_FLAG_HIDDEN); }
  hal_ble_enable(sv.ble); if (sv.ble) hal_ble_scan_start(); tick = lv_timer_create(bt_upd, 500, NULL); bt_upd(NULL); }

/* distancia maxima escrita por el usuario (en metros); 0 = sin limite */
static lv_obj_t *dta;
static void dsave_cb(lv_event_t *e) { (void)e; int v = atoi(lv_textarea_get_text(dta)); if (v < 0) v = 0; if (v > 100) v = 100; sv.bt_maxm = v; save(); ui_bt(); }
static void dany_cb(lv_event_t *e) { (void)e; sv.bt_maxm = 0; save(); ui_bt(); }
void ui_bt_dist(void) {
  ui_set_parent(ui_bt); new_page(); title(page, T(S_DIST)); char b[8]; snprintf(b, sizeof b, "%d", sv.bt_maxm ? sv.bt_maxm : 5);
  dta = lv_textarea_create(page); g_ta = dta; lv_obj_set_size(dta, 100, 40); lv_obj_set_pos(dta, 12, 40); lv_textarea_set_one_line(dta, true); lv_textarea_set_max_length(dta, 3);
  lv_textarea_set_accepted_chars(dta, "0123456789"); lv_textarea_set_text(dta, b);
  lv_obj_set_style_bg_color(dta, PANEL, 0); lv_obj_set_style_text_color(dta, FG, 0); lv_obj_set_style_text_font(dta, &kf16, 0); lv_obj_set_style_border_color(dta, ACC, 0);
  lv_obj_t *u = mk_label(page, &kf16, ACC); lv_label_set_text(u, "m"); lv_obj_set_pos(u, 120, 50);
  lv_obj_t *sb = btn(page, T(S_SAVE), 92, dsave_cb); lv_obj_set_size(sb, 92, 40); lv_obj_set_pos(sb, 140, 40);
  lv_obj_t *ab = btn(page, T(S_ANY), 224, dany_cb); lv_obj_set_size(ab, 224, 32); lv_obj_set_pos(ab, 8, 88);
  lv_obj_t *kb = lv_keyboard_create(page); lv_obj_set_size(kb, 240, 112); lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0); lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER); lv_keyboard_set_textarea(kb, dta);
  lv_obj_set_style_bg_color(kb, BG, 0); lv_obj_set_style_bg_color(kb, PANEL, LV_PART_ITEMS); lv_obj_set_style_text_color(kb, FG, LV_PART_ITEMS); lv_obj_set_style_text_font(kb, &lv_font_montserrat_14, LV_PART_ITEMS); }
