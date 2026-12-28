#include <stdio.h>
#include <string.h>
#include "kos.h"
void ui_set_parent(void (*f)(void));

/* instalacion: idioma y zona horaria; la hora se pone sola */
static wheel_t *wl, *wt; static lv_obj_t *wpre; static const char *zp[64]; static int taps;
static const char *LN[7] = {"English", "Español", "Français", "Português", "Русский", "Bahasa Indonesia", "Deutsch"};
static void wiz_next(lv_event_t *e) { (void)e; sv.lang = wheel_sel(wl); save(); ui_wiz(1); }
static void wiz_fin(lv_event_t *e) { (void)e; sv.tz = wheel_sel(wt); sv.done = 1; ui_set_parent(NULL); save(); ui_lock(); }
static void tz_pre(int s, void *u) { (void)u; hal_time_t h; sv.tz = s; kos_time(&h); setf(wpre, "%02d:%02d", h.h, h.mi); }
static void wiz_back(void) { ui_wiz(0); }
/* KOS_WIZBT */
void ui_wiz(int s);
static const char *WBS[7] = {"Searching...","Buscando...","Recherche...","Procurando...","Поиск...","Mencari...","Suche..."};
static const char *WBP[7] = {"Pairing","Emparejando","Association","Emparelhando","Сопряжение","Memasangkan","Koppeln"};
static const char *WBO[7] = {"Paired","Emparejado","Associé","Emparelhado","Подключено","Terhubung","Gekoppelt"};
static const char *WBF[7] = {"Failed, tap again","Falló, toca otra vez","Échec, réessayez","Falhou, toque de novo","Ошибка, повторите","Gagal, ketuk lagi","Fehler, nochmal"};
typedef struct { char n[32]; char a[18]; int r; } wbd_t;
/* KOS_NEAR */ static wbd_t wbl[48]; static int wbn, wbpair;
static lv_obj_t *wb_list, *wb_st; static char wb_pn[32], wb_pa[18];
static int wbL(void) { return (sv.lang < 0 || sv.lang > 6) ? 0 : sv.lang; }
static void wb_nop(lv_event_t *e) { (void)e; }
static void wb_pick(lv_event_t *e) {
  int i = (int)(intptr_t)lv_event_get_user_data(e);
  if (i < 0 || i >= wbn || wbpair == 1) return;
  snprintf(wb_pn, sizeof wb_pn, "%s", wbl[i].n); snprintf(wb_pa, sizeof wb_pa, "%s", wbl[i].a);
  wbpair = 1; hal_ble_pair(wb_pa);
  setf(wb_st, "%s: %s", WBP[wbL()], wb_pn); }
static void wb_build(void) {
  int idx[48]; for (int i = 0; i < wbn; i++) idx[i] = i;
  for (int i = 1; i < wbn; i++) { int k = idx[i], j = i - 1; while (j >= 0 && wbl[idx[j]].r < wbl[k].r) { idx[j + 1] = idx[j]; j--; } idx[j + 1] = k; }
  lv_obj_clean(wb_list);
  for (int k = 0; k < wbn; k++) { lv_obj_t *b = btn(wb_list, wbl[idx[k]].n, 200, wb_nop);
    lv_obj_add_event_cb(b, wb_pick, LV_EVENT_CLICKED, (void *)(intptr_t)idx[k]); } }
/* KOS_WDIST */
static void ui_wizbt(void);
static const int WBM[6] = {0, 1, 3, 5, 10, 20};
static const int WBR[6] = {-127, -59, -71, -77, -84, -92};
static const char *WBD[7] = {"Distance","Distancia","Distance","Distância","Дистанция","Jarak","Abstand"};
static const char *WBA[7] = {"Any","Todas","Toutes","Todas","Любая","Semua","Alle"};
static int wb_far(int rssi) {
  int m = sv.bt_maxm; if (m <= 0 || m > 20) return 0;
  int k = 1; while (k < 5 && WBM[k] < m) k++;
  return rssi < WBR[k]; }
static void wb_dcb(lv_event_t *e) { (void)e;
  if (wbpair == 1) return;
  int k = 0; for (int i = 0; i < 6; i++) if (WBM[i] <= sv.bt_maxm) k = i;
  sv.bt_maxm = WBM[(k + 1) % 6]; save(); ui_wizbt(); }
static void wb_upd(lv_timer_t *t) { (void)t;
  hal_ble_dev_t dv[64]; int done = 0, ch = 0, n = hal_ble_scan_poll(dv, 64, &done);
  for (int i = 0; i < n; i++) { const char *lb = dv[i].label;
    if (!lb[0] || (strlen(lb) == 17 && lb[2] == ':')) continue;
    int j; for (j = 0; j < wbn; j++) if (!strcmp(wbl[j].a, dv[i].addr)) break;
    if (j == wbn) { if (wbn >= 48 || wb_far(dv[i].rssi)) continue; wbn++; snprintf(wbl[j].a, sizeof wbl[j].a, "%s", dv[i].addr); snprintf(wbl[j].n, sizeof wbl[j].n, "%s", lb); ch = 1; }
    else if (strcmp(wbl[j].n, lb)) { snprintf(wbl[j].n, sizeof wbl[j].n, "%s", lb); ch = 1; }
    wbl[j].r = dv[i].rssi; }
  if (ch) wb_build();
  if (wbpair == 1) { int p = hal_ble_pair_poll();
    if (p == 2) { wbpair = 2; snprintf(sv.bt_addr, sizeof sv.bt_addr, "%s", wb_pa); snprintf(sv.bt_name, sizeof sv.bt_name, "%s", wb_pn);
      sv.ble = 1; save(); hal_ble_link(sv.bt_addr); setf(wb_st, "%s: %s", WBO[wbL()], wb_pn); }
    else if (p == 3) { wbpair = 3; setf(wb_st, "%s", WBF[wbL()]); } }
  else if (wbpair != 2 && done) hal_ble_scan_start(); }
static void wb_leave(void) { if (!sv.ble) hal_ble_enable(0); }
static void wizbt_next(lv_event_t *e) { (void)e; wb_leave(); ui_wiz(1); }
static void wizbt_back(void) { wb_leave(); ui_wiz(0); }
static void ui_wizbt(void) {
  new_page(); ui_set_parent(wizbt_back); title(page, "Bluetooth");
  wbn = 0; wbpair = 0;
  wb_st = mk_label(page, &kf12, ACC); lv_obj_set_width(wb_st, 212); lv_label_set_long_mode(wb_st, LV_LABEL_LONG_DOT);
  lv_obj_set_pos(wb_st, 14, 36); setf(wb_st, "%s", WBS[wbL()]);
  { char tb[48]; if (sv.bt_maxm > 0) snprintf(tb, sizeof tb, "%s: %d m", WBD[wbL()], sv.bt_maxm); else snprintf(tb, sizeof tb, "%s: %s", WBD[wbL()], WBA[wbL()]);
    lv_obj_set_pos(btn(page, tb, 200, wb_dcb), 20, 50); }
  wb_list = lv_obj_create(page); lv_obj_set_size(wb_list, 220, 100); lv_obj_set_pos(wb_list, 10, 94);
  lv_obj_set_style_bg_opa(wb_list, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(wb_list, 0, 0);
  lv_obj_set_style_pad_all(wb_list, 0, 0); lv_obj_set_style_pad_row(wb_list, 6, 0);
  lv_obj_set_scrollbar_mode(wb_list, LV_SCROLLBAR_MODE_OFF); lv_obj_set_scroll_dir(wb_list, LV_DIR_VER);
  lv_obj_set_flex_flow(wb_list, LV_FLEX_FLOW_COLUMN); lv_obj_set_flex_align(wb_list, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_align(btn(page, T(S_NEXT), 180, wizbt_next), LV_ALIGN_BOTTOM_MID, 0, -4);
  hal_ble_enable(1); hal_ble_scan_start();
  tick = lv_timer_create(wb_upd, 500, NULL); }
static void wiz_back2(void) { ui_wizbt(); }
static void ui_wiztime(void);
static void wiz_lang(lv_event_t *e) { wiz_next(e); ui_wiztime(); }

void ui_wiz(int s) {
  new_page(); ui_set_parent(s ? wiz_back2 : NULL);
  if (s == 0) { title(page, T(S_LANG)); wl = wheel_new(page, 200, 5, 0, -9, LN, 7, sv.lang, 0, NULL, NULL);
    lv_obj_align(btn(page, T(S_NEXT), 180, wiz_lang), LV_ALIGN_BOTTOM_MID, 0, -4); }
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
/* KOS_PWR */
void hal_power_off(void);
__attribute__((weak)) void hal_power_off(void) {}
static const char *KBN[7] = {"Keyboard","Teclado","Clavier","Teclado","Клавиатура","Keyboard","Tastatur"};
static const char *KBL[7] = {"Language","Idioma","Langue","Idioma","Язык","Bahasa","Sprache"};
static const char *KBC[7] = {"Classic","Clásico","Classique","Clássico","Классика","Klasik","Klassisch"};
static const char *PWB[7] = {"Power off","Apagar","Éteindre","Desligar","Выключить","Matikan","Ausschalten"};
static const char *PWQ[7] = {"Power off?","Apagar?","Éteindre ?","Desligar?","Выключить?","Matikan?","Ausschalten?"};
static const char *PWY[7] = {"Yes","Sí","Oui","Sim","Да","Ya","Ja"};
static const char *PWX[7] = {"No","No","Non","Não","Нет","Tidak","Nein"};
static void kbmode_cb(lv_event_t *e) { (void)e; sv.touch = sv.touch ? 0 : 1; save(); ui_settings(); }
static void pwr_do(lv_event_t *e) { (void)e; save(); hal_power_off(); }
static void pwr_no(lv_event_t *e) { (void)e; ui_settings(); }
static void pwr_ask(lv_event_t *e) { (void)e; ui_set_parent(ui_settings); new_page();
  int L = (sv.lang < 0 || sv.lang > 6) ? 0 : sv.lang;
  lv_obj_t *q = mk_label(page, &kf16, ACC); lv_label_set_text(q, PWQ[L]); lv_obj_align(q, LV_ALIGN_TOP_MID, 0, 56);
  lv_obj_t *y = btn(page, PWY[L], 160, pwr_do); lv_obj_set_pos(y, 40, 104);
  lv_obj_t *n = btn(page, PWX[L], 160, pwr_no); lv_obj_set_pos(n, 40, 156); }

/* KOS_SETTIME */
#include <time.h>
void hal_set_time(int h, int mi);
__attribute__((weak)) void hal_set_time(int h, int mi) { (void)h; (void)mi; }
static const char *KST_T[7] = {"Set time","Fijar hora","Régler l'heure","Acertar hora","Установить время","Atur jam","Zeit setzen"};
static const char *KST_O[7] = {"Set","Fijar","Régler","Definir","Задать","Atur","Setzen"};
static char kst_hb[24][3], kst_mb[60][3];
static const char *kst_hp[24], *kst_mp[60];
static int kst_h, kst_m;
static void kst_hcb(int i, void *u) { (void)u; kst_h = i; }
static void kst_mcb(int i, void *u) { (void)u; kst_m = i; }
static void kst_ok(lv_event_t *e) { (void)e; hal_set_time(kst_h, kst_m); ui_settings(); }
/* KOS_WIZTIME */
static void wzt_back(void) { ui_wiz(0); }
static void wzt_ok(lv_event_t *e) {
  for (int i = 0; i < NZ; i++) if (strstr(ZN[i].n, "UTC")) { sv.tz = i; break; }
  { hal_time_t tt; hal_localtime(ZN[sv.tz].n, &tt); }
  hal_set_time(kst_h, kst_m); ui_wiz(1); wiz_fin(e); }
static void ui_wiztime(void) {
  int L = wbL();
  time_t n = time(NULL); struct tm l; localtime_r(&n, &l); kst_h = l.tm_hour; kst_m = l.tm_min;
  for (int i = 0; i < 24; i++) { snprintf(kst_hb[i], 3, "%02d", i); kst_hp[i] = kst_hb[i]; }
  for (int i = 0; i < 60; i++) { snprintf(kst_mb[i], 3, "%02d", i); kst_mp[i] = kst_mb[i]; }
  new_page(); ui_set_parent(wzt_back); title(page, KST_T[L]);
  wheel_new(page, 76, 3, -46, 6, kst_hp, 24, kst_h, 1, kst_hcb, NULL);
  wheel_new(page, 76, 3, 46, 6, kst_mp, 60, kst_m, 1, kst_mcb, NULL);
  lv_obj_t *c = mk_label(page, &kf28, FG); lv_label_set_text(c, ":"); lv_obj_align(c, LV_ALIGN_CENTER, 0, 6);
  lv_obj_align(btn(page, KST_O[L], 180, wzt_ok), LV_ALIGN_BOTTOM_MID, 0, -4); }
/* KOS_COLD */
void ui_lock(void);
static void cold_ok(lv_event_t *e) { (void)e; hal_set_time(kst_h, kst_m); ui_lock(); }
void ui_coldtime(void) {
  int L = wbL();
  { hal_time_t tt; hal_localtime(ZN[sv.tz].n, &tt); kst_h = tt.h; kst_m = tt.mi; }
  for (int i = 0; i < 24; i++) { snprintf(kst_hb[i], 3, "%02d", i); kst_hp[i] = kst_hb[i]; }
  for (int i = 0; i < 60; i++) { snprintf(kst_mb[i], 3, "%02d", i); kst_mp[i] = kst_mb[i]; }
  ui_set_parent(NULL); new_page(); title(page, KST_T[L]);
  wheel_new(page, 76, 3, -46, 6, kst_hp, 24, kst_h, 1, kst_hcb, NULL);
  wheel_new(page, 76, 3, 46, 6, kst_mp, 60, kst_m, 1, kst_mcb, NULL);
  lv_obj_t *c = mk_label(page, &kf28, FG); lv_label_set_text(c, ":"); lv_obj_align(c, LV_ALIGN_CENTER, 0, 6);
  lv_obj_align(btn(page, KST_O[L], 180, cold_ok), LV_ALIGN_BOTTOM_MID, 0, -4); }
static void kst_open(lv_event_t *e) { (void)e;
  int L = (sv.lang < 0 || sv.lang > 6) ? 0 : sv.lang;
  time_t n = time(NULL); struct tm l; localtime_r(&n, &l); kst_h = l.tm_hour; kst_m = l.tm_min;
  for (int i = 0; i < 24; i++) { snprintf(kst_hb[i], 3, "%02d", i); kst_hp[i] = kst_hb[i]; }
  for (int i = 0; i < 60; i++) { snprintf(kst_mb[i], 3, "%02d", i); kst_mp[i] = kst_mb[i]; }
  new_page(); ui_set_parent(ui_settings); title(page, KST_T[L]);
  wheel_new(page, 76, 3, -46, 6, kst_hp, 24, kst_h, 1, kst_hcb, NULL);
  wheel_new(page, 76, 3, 46, 6, kst_mp, 60, kst_m, 1, kst_mcb, NULL);
  lv_obj_t *c = mk_label(page, &kf28, FG); lv_label_set_text(c, ":"); lv_obj_align(c, LV_ALIGN_CENTER, 0, 6);
  lv_obj_align(btn(page, KST_O[L], 180, kst_ok), LV_ALIGN_BOTTOM_MID, 0, -4); }

/* KOS_STORAGE */
int hal_storage(uint32_t *v, int n);
int hal_get_trim(void);
void hal_set_trim(int ms);
__attribute__((weak)) int hal_storage(uint32_t *v, int n) { (void)v; (void)n; return 0; }
__attribute__((weak)) int hal_get_trim(void) { return 0; }
__attribute__((weak)) void hal_set_trim(int ms) { (void)ms; }
static const char *const STG[7][14] = {
 {"Storage","Firmware","Used","Free","Total","Saved data","Flash chip","Files area","Unallocated","RAM","External RAM","Not available","Fine adjust","Clock gains (+) / loses (-) seconds per day"},
 {"Almacenamiento","Firmware","Usado","Libre","Total","Datos guardados","Chip flash","Zona de archivos","Sin asignar","RAM","RAM externa","No disponible","Ajuste fino","El reloj adelanta (+) / atrasa (-) segundos al día"},
 {"Stockage","Micrologiciel","Utilisé","Libre","Total","Données","Puce flash","Zone fichiers","Non alloué","RAM","RAM externe","Indisponible","Réglage fin","L'horloge avance (+) / retarde (-), secondes/jour"},
 {"Armazenamento","Firmware","Usado","Livre","Total","Dados guardados","Chip flash","Área de ficheiros","Não atribuído","RAM","RAM externa","Indisponível","Ajuste fino","O relógio adianta (+) / atrasa (-), segundos/dia"},
 {"Память","Прошивка","Занято","Свободно","Всего","Данные","Флеш-чип","Область файлов","Не выделено","ОЗУ","Внешняя ОЗУ","Недоступно","Точная настройка","Часы спешат (+) / отстают (-), секунд в сутки"},
 {"Penyimpanan","Firmware","Terpakai","Tersedia","Total","Data tersimpan","Chip flash","Area berkas","Belum dialokasikan","RAM","RAM eksternal","Tidak tersedia","Penyetelan halus","Jam maju (+) / mundur (-), detik per hari"},
 {"Speicher","Firmware","Belegt","Frei","Gesamt","Gespeicherte Daten","Flash-Chip","Dateibereich","Nicht zugewiesen","RAM","Externer RAM","Nicht verfügbar","Feinabgleich","Uhr geht vor (+) / nach (-), Sekunden pro Tag"} };
static void stg_fmt(char *o, int n, uint32_t b) {
  if (b >= 1048576u) { uint32_t t = (uint32_t)(((uint64_t)b * 10 + 524288) / 1048576u); snprintf(o, n, "%u.%u MB", (unsigned)(t / 10), (unsigned)(t % 10)); }
  else snprintf(o, n, "%u KB", (unsigned)((b + 512) / 1024)); }
static void stg_plain(lv_obj_t *o) {
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(o, 0, 0); lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_set_style_radius(o, 0, 0); lv_obj_set_style_shadow_width(o, 0, 0); lv_obj_clear_flag(o, LV_OBJ_FLAG_SCROLLABLE); }
static void stg_sec(const char *t) {
  lv_obj_t *l = mk_label(page, &kf14, ACC); lv_label_set_text(l, t); lv_obj_set_width(l, 224); lv_obj_set_style_pad_top(l, 8, 0);
  lv_obj_t *r = lv_obj_create(page); lv_obj_set_size(r, 224, 2); stg_plain(r); lv_obj_set_style_bg_color(r, ACC, 0); lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0); }
static void stg_row(const char *k, const char *v) {
  lv_obj_t *r = lv_obj_create(page); lv_obj_set_size(r, 224, 18); stg_plain(r);
  lv_obj_t *a = mk_label(r, &kf14, FG); lv_label_set_text(a, k); lv_obj_align(a, LV_ALIGN_LEFT_MID, 0, 0);
  lv_obj_t *b = mk_label(r, &kf14, lv_color_hex(0x9A9A9A)); lv_label_set_text(b, v); lv_obj_align(b, LV_ALIGN_RIGHT_MID, 0, 0); }
static void stg_bar(uint32_t u, uint32_t t) {
  int val = t ? (int)((uint64_t)u * 1000 / t) : 0; if (u && val < 4) val = 4;
  lv_obj_t *b = lv_bar_create(page); lv_obj_set_size(b, 224, 10); lv_bar_set_range(b, 0, 1000); lv_bar_set_value(b, val, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(b, lv_color_hex(0x2A2A2A), 0); lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_set_style_border_color(b, lv_color_hex(0x555555), 0); lv_obj_set_style_border_width(b, 1, 0); lv_obj_set_style_radius(b, 2, 0);
  lv_obj_set_style_bg_color(b, ACC, LV_PART_INDICATOR); lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_INDICATOR); lv_obj_set_style_radius(b, 2, LV_PART_INDICATOR); }
static void stg_blk(const char *nm, uint32_t u, uint32_t t, const char *const *S) {
  char a[24]; stg_sec(nm); stg_bar(u, t);
  stg_fmt(a, sizeof a, u); stg_row(S[2], a);
  stg_fmt(a, sizeof a, t > u ? t - u : 0); stg_row(S[3], a);
  stg_fmt(a, sizeof a, t); stg_row(S[4], a); }
static void stg_open(lv_event_t *e) {
  (void)e; const char *const *S = STG[(sv.lang < 0 || sv.lang > 6) ? 0 : sv.lang]; uint32_t v[12]; char a[24];
  ui_set_parent(ui_settings); new_page(); lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scroll_dir(page, LV_DIR_VER); lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_style_pad_all(page, 8, 0); lv_obj_set_style_pad_row(page, 4, 0);
  lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN); lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *t = mk_label(page, &kf16, ACC); lv_label_set_text(t, S[0]);
  if (!hal_storage(v, 12)) { lv_obj_t *m = mk_label(page, &kf14, FG); lv_label_set_text(m, S[11]); return; }
  stg_blk(S[1], v[1], v[2], S);
  stg_blk(S[5], v[6], v[5], S);
  stg_sec(S[6]);
  stg_fmt(a, sizeof a, v[0]); stg_row(S[4], a);
  stg_fmt(a, sizeof a, v[4]); stg_row(S[7], a);
  stg_fmt(a, sizeof a, v[0] > v[11] ? v[0] - v[11] : 0); stg_row(S[8], a);
  if (v[7]) stg_blk(S[9], v[7] - v[8], v[7], S);
  if (v[9]) stg_blk(S[10], v[9] - v[10], v[9], S); }
static char cal_b[81][8]; static const char *cal_p[81]; static int cal_sel = 40;
static void cal_cb(int i, void *u) { (void)u; cal_sel = i; }
static void cal_ok(lv_event_t *e) { (void)e; hal_set_trim((cal_sel - 40) * 500); ui_settings(); }
static void cal_open(lv_event_t *e) {
  (void)e; const char *const *S = STG[(sv.lang < 0 || sv.lang > 6) ? 0 : sv.lang];
  for (int i = 0; i < 81; i++) { int d = i - 40; int a = (d < 0 ? -d : d) * 5; snprintf(cal_b[i], 8, "%s%d.%d", d > 0 ? "+" : d < 0 ? "-" : "", a / 10, a % 10); cal_p[i] = cal_b[i]; }
  cal_sel = 40 + hal_get_trim() / 500; if (cal_sel < 0) cal_sel = 0; if (cal_sel > 80) cal_sel = 80;
  new_page(); ui_set_parent(ui_settings); title(page, S[12]);
  lv_obj_t *d = mk_label(page, &kf14, lv_color_hex(0x9A9A9A)); lv_label_set_long_mode(d, LV_LABEL_LONG_WRAP); lv_obj_set_width(d, 224); lv_label_set_text(d, S[13]); lv_obj_align(d, LV_ALIGN_TOP_MID, 0, 32);
  wheel_new(page, 120, 3, 0, 6, cal_p, 81, cal_sel, 0, cal_cb, NULL);
  lv_obj_align(btn(page, T(S_SAVE), 180, cal_ok), LV_ALIGN_BOTTOM_MID, 0, -4); }
void ui_settings(void) {
  ui_set_parent(NULL); new_page(); taps = 0; lv_obj_add_flag(page, LV_OBJ_FLAG_SCROLLABLE); lv_obj_set_scroll_dir(page, LV_DIR_VER); lv_obj_set_scrollbar_mode(page, LV_SCROLLBAR_MODE_OFF);
  lv_obj_set_style_pad_all(page, 8, 0); lv_obj_set_style_pad_row(page, 8, 0);
  lv_obj_set_flex_flow(page, LV_FLEX_FLOW_COLUMN); lv_obj_set_flex_align(page, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *t = mk_label(page, &kf16, ACC); lv_label_set_text(t, T(S_SET));
  lv_obj_t *b = mk_label(page, &kf14, FG); lv_label_set_text(b, T(S_BRI));
  lv_obj_t *s = lv_slider_create(page); lv_obj_set_width(s, 180); lv_slider_set_range(s, 5, 100); lv_slider_set_value(s, sv.bri, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(s, ACC, LV_PART_INDICATOR); lv_obj_set_style_bg_color(s, ACC, LV_PART_KNOB); lv_obj_add_event_cb(s, bri_cb, LV_EVENT_VALUE_CHANGED, NULL);
  char pb[48]; snprintf(pb, sizeof pb, "PIN: %s", sv.pin_on ? T(S_ON) : T(S_OFF)); btn(page, pb, 200, pin_cb);
  btn(page, T(S_ABOUT), 200, aboutdev_cb);
  { int L = (sv.lang < 0 || sv.lang > 6) ? 0 : sv.lang; char kbs[72];
    snprintf(kbs, sizeof kbs, "%s: %s", KBN[L], sv.touch ? KBL[L] : KBC[L]); btn(page, kbs, 200, kbmode_cb);
    btn(page, KST_T[L], 200, kst_open);
    btn(page, STG[L][12], 200, cal_open);
    btn(page, STG[L][0], 200, stg_open);
    btn(page, PWB[L], 200, pwr_ask); }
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
