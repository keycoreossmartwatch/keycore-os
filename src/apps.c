#include <stdio.h>
#include <string.h>
#include "kos.h"

static lv_obj_t *mkta(int h) { lv_obj_t *ta = lv_textarea_create(page); lv_obj_set_size(ta, 232, h); lv_obj_align(ta, LV_ALIGN_TOP_MID, 0, 4);
  lv_obj_set_style_bg_color(ta, PANEL, 0); lv_obj_set_style_text_color(ta, FG, 0); lv_obj_set_style_text_font(ta, &kf14, 0); lv_obj_set_style_border_color(ta, ACC, 0); g_ta = ta; return ta; }
/* KOS_KB */
#include <string.h>
LV_FONT_DECLARE(kf14);
static const char *KR[7][6] = {
  {"qwertyuiop","asdfghjkl","zxcvbnm","QWERTYUIOP","ASDFGHJKL","ZXCVBNM"},
  {"qwertyuiop","asdfghjklñ","zxcvbnm","QWERTYUIOP","ASDFGHJKLÑ","ZXCVBNM"},
  {"azertyuiop","qsdfghjklm","wxcvbnéèà","AZERTYUIOP","QSDFGHJKLM","WXCVBNÉÈÀ"},
  {"qwertyuiop","asdfghjklç","zxcvbnmãé","QWERTYUIOP","ASDFGHJKLÇ","ZXCVBNMÃÉ"},
  {"йцукенгшщзх","фывапролджэ","ячсмитьбюъ","ЙЦУКЕНГШЩЗХ","ФЫВАПРОЛДЖЭ","ЯЧСМИТЬБЮЪ"},
  {"qwertyuiop","asdfghjkl","zxcvbnm","QWERTYUIOP","ASDFGHJKL","ZXCVBNM"},
  {"qwertzuiopü","asdfghjklöä","yxcvbnmß","QWERTZUIOPÜ","ASDFGHJKLÖÄ","YXCVBNMß"}};
static char kb_buf[2][320]; static const char *kb_map[2][64]; static lv_btnmatrix_ctrl_t kb_ctl[2][64], kb_ctl_sym[64];
static const char *KB_SYM[] = {"1","2","3","4","5","6","7","8","9","0","\n","@","#","$","%","&","*","+","=","(",")","\n","-","_","!","?",":",";","/","'","<","\n","abc",","," ",".","Enter",""};
static void kb_build(int up, int lg) {
  const char **r = KR[lg] + (up ? 3 : 0); char *b = kb_buf[up]; const char **m = kb_map[up]; int n = 0;
  for (int row = 0; row < 3; row++) {
    if (row == 2) m[n++] = up ? "abc" : "ABC";
    for (const unsigned char *p = (const unsigned char *)r[row]; *p;) { int l = *p < 0x80 ? 1 : *p < 0xE0 ? 2 : *p < 0xF0 ? 3 : 4; m[n++] = b; for (int i = 0; i < l && *p; i++) *b++ = *p++; *b++ = 0; }
    if (row == 2) m[n++] = "<";
    m[n++] = "\n"; }
  m[n++] = "123"; m[n++] = ","; m[n++] = " "; m[n++] = "."; m[n++] = "Enter"; m[n++] = ""; }
static void kb_ctrl(const char **m, lv_btnmatrix_ctrl_t *c) { int n = 0;
  for (int i = 0; m[i][0]; i++) { const char *t = m[i]; if (t[0] == '\n') continue; int w = 1;
    if (!strcmp(t, "ABC") || !strcmp(t, "abc") || !strcmp(t, "123") || !strcmp(t, "<")) w = 2; else if (!strcmp(t, " ")) w = 4; else if (!strcmp(t, "Enter")) w = 3;
    c[n++] = (lv_btnmatrix_ctrl_t)w; } }
static void kb_ev(lv_event_t *e) {
  lv_obj_t *kb = lv_event_get_target(e); uint16_t id = lv_btnmatrix_get_selected_btn(kb); if (id == LV_BTNMATRIX_BTN_NONE) return;
  const char *t = lv_btnmatrix_get_btn_text(kb, id); if (!t) return; lv_obj_t *ta = lv_keyboard_get_textarea(kb); if (!ta) return;
  if (!strcmp(t, "ABC")) lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_2);
  else if (!strcmp(t, "abc")) lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_1);
  else if (!strcmp(t, "123")) lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_3);
  else if (!strcmp(t, "<")) lv_textarea_del_char(ta);
  else if (!strcmp(t, "Enter")) lv_textarea_add_char(ta, '\n');
  else { lv_textarea_add_text(ta, t); if (lv_keyboard_get_mode(kb) == LV_KEYBOARD_MODE_USER_2) lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_1); } }
static void kb_tr(lv_obj_t *kb) {
  int lg = (sv.lang < 0 || sv.lang > 6) ? 0 : sv.lang; kb_build(0, lg); kb_build(1, lg);
  kb_ctrl(kb_map[0], kb_ctl[0]); kb_ctrl(kb_map[1], kb_ctl[1]); kb_ctrl(KB_SYM, kb_ctl_sym);
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_1, kb_map[0], kb_ctl[0]); lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_2, kb_map[1], kb_ctl[1]);
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_3, KB_SYM, kb_ctl_sym); lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_USER_1);
  lv_obj_remove_event_cb(kb, lv_keyboard_def_event_cb); lv_obj_add_event_cb(kb, kb_ev, LV_EVENT_VALUE_CHANGED, NULL); }
static lv_obj_t *mkkb(lv_obj_t *ta, int h) { lv_obj_t *kb = lv_keyboard_create(page); lv_obj_set_size(kb, 240, h); lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0); lv_keyboard_set_textarea(kb, ta);
  lv_obj_set_style_bg_color(kb, BG, 0); lv_obj_set_style_bg_color(kb, PANEL, LV_PART_ITEMS); lv_obj_set_style_text_color(kb, FG, LV_PART_ITEMS);
  if (sv.touch) { kb_tr(kb); lv_obj_set_style_text_font(kb, &kf14, LV_PART_ITEMS); lv_obj_set_style_text_font(ta, &kf14, 0); }
  else lv_obj_set_style_text_font(kb, &lv_font_montserrat_14, LV_PART_ITEMS);
  return kb; }

/* notas con teclado QWERTY (tambien acepta tu teclado fisico) */
static void note_cb(lv_event_t *e) { snprintf(sv.note, sizeof sv.note, "%s", lv_textarea_get_text(lv_event_get_target(e))); save(); }
void ui_notes(void) { new_page(); lv_obj_t *ta = mkta(84); lv_textarea_set_text(ta, sv.note); lv_obj_add_event_cb(ta, note_cb, LV_EVENT_VALUE_CHANGED, NULL); mkkb(ta, 146); }

/* cronometro */
static uint32_t sw_acc, sw_t0; static int sw_run;
static void sw_upd(lv_timer_t *t) { (void)t; uint32_t m = sw_acc + (sw_run ? lv_tick_elaps(sw_t0) : 0);
  setf(l1, "%02u:%02u.%02u", (unsigned)(m / 60000), (unsigned)(m / 1000 % 60), (unsigned)(m / 10 % 100)); }
static void sw_go(lv_event_t *e) { (void)e; if (sw_run) { sw_acc += lv_tick_elaps(sw_t0); sw_run = 0; } else { sw_t0 = lv_tick_get(); sw_run = 1; } }
static void sw_rst(lv_event_t *e) { (void)e; sw_acc = 0; sw_run = 0; sw_upd(NULL); }
void ui_stop(void) {
  new_page(); title(page, T(S_STOPW)); l1 = mk_label(page, &kf28, FG); lv_obj_align(l1, LV_ALIGN_CENTER, 0, -10);
  lv_obj_align(btn(page, T(S_STARTSTOP), 108, sw_go), LV_ALIGN_BOTTOM_LEFT, 6, -24); lv_obj_align(btn(page, T(S_RST), 108, sw_rst), LV_ALIGN_BOTTOM_RIGHT, -6, -24);
  tick = lv_timer_create(sw_upd, 50, NULL); sw_upd(NULL); }

/* linterna: toca para cambiar de color, se apaga sola a los 60 s */
static int fl_m; static uint32_t fl_t0; static const uint32_t FLC[] = {0xFFFFFF, 0xFFB347, 0xFF2D2D, 0x000000};
static void fl_apply(void) { lv_obj_set_style_bg_color(page, lv_color_hex(FLC[fl_m]), 0); }
static void fl_tap(lv_event_t *e) { (void)e; fl_m = (fl_m + 1) % 4; fl_t0 = lv_tick_get(); fl_apply(); }
static void fl_auto(lv_timer_t *t) { (void)t; if (fl_m < 3 && lv_tick_elaps(fl_t0) > 60000) { fl_m = 3; fl_apply(); } }
void ui_torch(void) { new_page(); fl_m = 0; fl_t0 = lv_tick_get(); fl_apply(); lv_obj_add_event_cb(page, fl_tap, LV_EVENT_CLICKED, NULL); tick = lv_timer_create(fl_auto, 1000, NULL); }

/* calendario con eventos y cumpleaños */
static int cy, cm, sd_y, sd_m, sd_d, et; static lv_obj_t *cal, *chd, *eta, *etb; static lv_calendar_date_t hl[16];
static char dbuf[48]; static const char *dnp[7];
static const char *DAYN[7] = {"Su Mo Tu We Th Fr Sa", "Do Lu Ma Mi Ju Vi Sa", "Di Lu Ma Me Je Ve Sa", "Do Sg Te Qa Qi Sx Sb", "Вс Пн Вт Ср Чт Пт Сб", "Mg Sn Sl Rb Km Jm Sb", "So Mo Di Mi Do Fr Sa"};
static int ev_on(const Ev *e, int m, int d, int y) { return e->m == m && e->d == d && (e->t || e->y == y); }
static void cal_hl(void) { int n = 0; for (int i = 0; i < sv.nev && n < 16; i++) { const Ev *e = &sv.ev[i]; if (!e->t && e->y != cy) continue; hl[n].year = cy; hl[n].month = e->m; hl[n].day = e->d; n++; }
  lv_calendar_set_highlighted_dates(cal, hl, n); }
static void day_show(void);
static void nav_cb(lv_event_t *e) { cm += (int)(intptr_t)lv_event_get_user_data(e); if (cm < 1) { cm = 12; cy--; } if (cm > 12) { cm = 1; cy++; }
  lv_calendar_set_showed_date(cal, cy, cm); cal_hl(); setf(chd, "%04d-%02d", cy, cm); }
static void pick_cb(lv_event_t *e) { lv_calendar_date_t d; if (lv_calendar_get_pressed_date(lv_event_get_target(e), &d) == LV_RES_OK) { sd_y = d.year; sd_m = d.month; sd_d = d.day; day_show(); } }
void ui_cal(void) {
  new_page(); hal_time_t h; kos_time(&h); cy = h.y; cm = h.mo;
  lv_obj_t *p = btn(page, "<", 44, NULL); lv_obj_set_size(p, 44, 32); lv_obj_align(p, LV_ALIGN_TOP_LEFT, 6, 4); lv_obj_add_event_cb(p, nav_cb, LV_EVENT_CLICKED, (void *)(intptr_t)-1);
  lv_obj_t *n = btn(page, ">", 44, NULL); lv_obj_set_size(n, 44, 32); lv_obj_align(n, LV_ALIGN_TOP_RIGHT, -6, 4); lv_obj_add_event_cb(n, nav_cb, LV_EVENT_CLICKED, (void *)(intptr_t)1);
  chd = mk_label(page, &kf16, ACC); lv_obj_align(chd, LV_ALIGN_TOP_MID, 0, 12); setf(chd, "%04d-%02d", cy, cm);
  cal = lv_calendar_create(page); lv_obj_set_size(cal, 232, 190); lv_obj_align(cal, LV_ALIGN_BOTTOM_MID, 0, -2);
  lv_obj_set_style_bg_color(cal, BG, 0); lv_obj_set_style_text_color(cal, FG, 0); lv_obj_set_style_text_font(cal, &kf12, 0); lv_obj_set_style_border_width(cal, 0, 0);
  snprintf(dbuf, sizeof dbuf, "%s", DAYN[sv.lang]); int k = 0; for (char *s = strtok(dbuf, " "); s && k < 7; s = strtok(NULL, " ")) dnp[k++] = s;
  lv_calendar_set_day_names(cal, dnp); lv_calendar_set_today_date(cal, h.y, h.mo, h.d); lv_calendar_set_showed_date(cal, cy, cm); cal_hl();
  lv_obj_add_event_cb(cal, pick_cb, LV_EVENT_VALUE_CHANGED, NULL); }
static void del_cb(lv_event_t *e) { int i = (int)(intptr_t)lv_event_get_user_data(e); for (int j = i; j < sv.nev - 1; j++) sv.ev[j] = sv.ev[j + 1]; sv.nev--; save(); day_show(); }
static void et_cb(lv_event_t *e) { (void)e; et ^= 1; lv_label_set_text(lv_obj_get_child(etb, 0), et ? T(S_BDAY) : T(S_EVENT)); }
static void es_cb(lv_event_t *e) { (void)e; const char *s = lv_textarea_get_text(eta);
  if (*s && sv.nev < 16) { Ev *v = &sv.ev[sv.nev++]; v->y = sd_y; v->m = sd_m; v->d = sd_d; v->t = et; snprintf(v->n, sizeof v->n, "%s", s); save(); } day_show(); }
static void add_cb(lv_event_t *e) { (void)e; new_page(); et = 0; eta = mkta(36); lv_textarea_set_one_line(eta, true); lv_textarea_set_max_length(eta, 19);
  etb = btn(page, T(S_EVENT), 110, et_cb); lv_obj_align(etb, LV_ALIGN_TOP_LEFT, 4, 44); lv_obj_align(btn(page, T(S_SAVE), 110, es_cb), LV_ALIGN_TOP_RIGHT, -4, 44); mkkb(eta, 140); }
static void day_show(void) {
  new_page(); char t[24]; snprintf(t, sizeof t, "%04d-%02d-%02d", sd_y, sd_m, sd_d); title(page, t); int y = 38;
  for (int i = 0; i < sv.nev && y < 150; i++) if (ev_on(&sv.ev[i], sd_m, sd_d, sd_y)) {
    lv_obj_t *l = mk_label(page, &kf14, FG); setf(l, "%s%s", sv.ev[i].t ? "* " : "", sv.ev[i].n); lv_obj_set_pos(l, 12, y + 8);
    lv_obj_t *b = btn(page, "x", 40, NULL); lv_obj_set_size(b, 40, 32); lv_obj_set_pos(b, 188, y); lv_obj_add_event_cb(b, del_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i); y += 38; }
  lv_obj_align(btn(page, T(S_ADD), 180, add_cb), LV_ALIGN_BOTTOM_MID, 0, -8); }
