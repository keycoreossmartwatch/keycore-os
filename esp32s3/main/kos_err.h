#pragma once
#include <stdio.h>
#include <string.h>
#include "lvgl/lvgl.h"
#include "esp_log.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_flash.h"
#include "esp_partition.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "kos_test.h"

extern void ui_init(void);
extern void ui_calc(void);
extern void ui_nav_back(void);

#define KE_RED lv_color_hex(0xFF1A2E)
#define KE_WHT lv_color_hex(0xFFFFFF)

static const struct { int code; const char *title, *cause, *fix; } KERR[] = {
  {0x01, "Memory chip not found", "The extra memory (PSRAM) did not start.",
   "1. Unplug the USB cable and plug it in again.\n2. Press the RESET button.\n3. Still failing? This board may have no PSRAM."},
  {0x02, "Saved data is damaged", "The settings storage could not be read.",
   "1. Tap Reset data below. It deletes your settings, not the OS.\n2. The device restarts by itself."},
  {0x0A, "The system crashed", "Keycore OS stopped unexpectedly.",
   "1. Tap Restart.\n2. If it happens again, install the latest Keycore OS.\n3. Report it with the Details screen."},
  {0x0B, "The system froze", "A task took too long and was stopped.",
   "1. Tap Restart.\n2. If it happens again, install the latest Keycore OS.\n3. Report it with the Details screen."},
  {0x0C, "Power too low", "The battery or USB gave too little power.",
   "1. Charge the device.\n2. Try another USB cable or port.\n3. Tap Restart."},
  {0x51, "Missing system file", "A required part of Keycore OS is not in this firmware.",
   "1. Install the official firmware again.\n2. Do not remove files from the source code."},
};
static char ke_extra[40];
static esp_reset_reason_t ke_rr;

static int kos_boot_check(void) {
  ke_rr = esp_reset_reason();
  if (ke_rr == ESP_RST_PANIC) return 0x0A;
  if (ke_rr == ESP_RST_INT_WDT || ke_rr == ESP_RST_TASK_WDT || ke_rr == ESP_RST_WDT) return 0x0B;
  if (ke_rr == ESP_RST_BROWNOUT) return 0x0C;
  if (heap_caps_get_total_size(MALLOC_CAP_SPIRAM) < 4u * 1024 * 1024) return 0x01;
  esp_err_t r = nvs_flash_init();
  if (r != ESP_OK && r != ESP_ERR_NVS_NO_FREE_PAGES && r != ESP_ERR_NVS_NEW_VERSION_FOUND) return 0x02;
  static const struct { const char *n; const void *p; } mod[] = {
    {"ui_init", (const void *)ui_init}, {"ui_calc", (const void *)ui_calc}, {"ui_nav", (const void *)ui_nav_back},
#if KOS_ERR_TEST
    {"kos_ext_apps", NULL},
#endif
  };
  for (size_t i = 0; i < sizeof mod / sizeof *mod; i++)
    if (!mod[i].p) { snprintf(ke_extra, sizeof ke_extra, "%s", mod[i].n); return 0x51; }
  return 0;
}

static const char *kf_rr(esp_reset_reason_t r) {
  switch (r) {
    case ESP_RST_POWERON: return "power-on";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "panic";
    case ESP_RST_INT_WDT: return "int-wdt";
    case ESP_RST_TASK_WDT: return "task-wdt";
    case ESP_RST_WDT: return "wdt";
    case ESP_RST_BROWNOUT: return "brownout";
    case ESP_RST_DEEPSLEEP: return "deepsleep";
    default: return "other";
  }
}

/* ---------- graphics ---------- */
typedef struct { lv_obj_t *ring, *t[8]; } kf_gear_t;

static lv_obj_t *kf_box(lv_obj_t *p, int x, int y, int w, int h) {
  lv_obj_t *o = lv_obj_create(p); lv_obj_set_size(o, w, h); lv_obj_set_pos(o, x, y);
  lv_obj_set_style_bg_opa(o, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(o, 0, 0);
  lv_obj_set_style_radius(o, 0, 0); lv_obj_set_style_pad_all(o, 0, 0); lv_obj_set_style_shadow_width(o, 0, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); return o;
}
static void kf_gear(lv_obj_t *p, kf_gear_t *g, int cx, int cy, int R, lv_color_t c) {
  int rd = R * 3 / 2, rw = R * 12 / 52, aw = R * 14 / 52; if (rw < 2) rw = 2; if (aw < 3) aw = 3;
  g->ring = kf_box(p, cx - rd / 2, cy - rd / 2, rd, rd);
  lv_obj_set_style_border_width(g->ring, rw, 0); lv_obj_set_style_border_color(g->ring, c, 0);
  lv_obj_set_style_radius(g->ring, LV_RADIUS_CIRCLE, 0);
  for (int i = 0; i < 8; i++) {
    lv_obj_t *a = lv_arc_create(p); g->t[i] = a;
    lv_obj_set_size(a, 2 * R, 2 * R); lv_obj_set_pos(a, cx - R, cy - R);
    lv_obj_remove_style(a, NULL, LV_PART_KNOB); lv_obj_clear_flag(a, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_opa(a, LV_OPA_TRANSP, 0); lv_obj_set_style_border_width(a, 0, 0); lv_obj_set_style_pad_all(a, 0, 0);
    lv_obj_set_style_arc_width(a, aw, LV_PART_MAIN); lv_obj_set_style_arc_color(a, c, LV_PART_MAIN);
    lv_obj_set_style_arc_rounded(a, 0, LV_PART_MAIN); lv_obj_set_style_arc_opa(a, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_arc_set_bg_angles(a, 0, 18); lv_arc_set_rotation(a, (uint16_t)((i * 45 - 9 + 360) % 360));
  }
}
static void kf_gear_rot(kf_gear_t *g, int deg) {
  for (int i = 0; i < 8; i++) lv_arc_set_rotation(g->t[i], (uint16_t)((((i * 45 - 9 + deg) % 360) + 360) % 360));
}
static void kf_gear_col(kf_gear_t *g, lv_color_t c) {
  lv_obj_set_style_border_color(g->ring, c, 0);
  for (int i = 0; i < 8; i++) lv_obj_set_style_arc_color(g->t[i], c, LV_PART_MAIN);
}
static lv_point_t kf_kp[6];
static lv_obj_t *kf_k(lv_obj_t *p, int cx, int cy, int h, int w, int lw, lv_color_t c) {
  const int P[6][2] = {{-1,-1},{-1,1},{-1,0},{1,-1},{-1,0},{1,1}};
  for (int i = 0; i < 6; i++) { kf_kp[i].x = cx + P[i][0] * w; kf_kp[i].y = cy + P[i][1] * h; }
  lv_obj_t *l = lv_line_create(p); lv_obj_set_size(l, 240, 240); lv_obj_set_pos(l, 0, 0);
  lv_line_set_points(l, kf_kp, 6);
  lv_obj_set_style_line_width(l, lw, 0); lv_obj_set_style_line_color(l, c, 0); lv_obj_set_style_line_rounded(l, 1, 0);
  return l;
}
static lv_obj_t *kf_lbl(lv_obj_t *p, const lv_font_t *f, lv_color_t c, const char *s, int y) {
  lv_obj_t *l = lv_label_create(p); lv_obj_set_style_text_font(l, f, 0); lv_obj_set_style_text_color(l, c, 0);
  lv_label_set_text(l, s); lv_obj_align(l, LV_ALIGN_TOP_MID, 0, y); return l;
}

static lv_obj_t *kf_lf, *kf_ll[3]; static lv_point_t kf_lp[3][2];
static void kf_logo(lv_obj_t *p, int x0, int y0, int w, lv_color_t c) {
  int in = 5 * w / 64; kf_lf = kf_box(p, x0 + in, y0 + in, w - 2 * in, w - 2 * in);
  lv_obj_set_style_border_width(kf_lf, w / 64 + 1, 0); lv_obj_set_style_border_color(kf_lf, c, 0);
  static const int Q[3][4] = {{23,15,23,49},{25,33,43,15},{30,29,43,49}};
  for (int i = 0; i < 3; i++) {
    kf_lp[i][0].x = x0 + Q[i][0] * w / 64; kf_lp[i][0].y = y0 + Q[i][1] * w / 64;
    kf_lp[i][1].x = x0 + Q[i][2] * w / 64; kf_lp[i][1].y = y0 + Q[i][3] * w / 64;
    kf_ll[i] = lv_line_create(p); lv_obj_set_size(kf_ll[i], 240, 240); lv_obj_set_pos(kf_ll[i], 0, 0); lv_line_set_points(kf_ll[i], kf_lp[i], 2);
    lv_obj_set_style_line_width(kf_ll[i], 4 * w / 64 + 1, 0); lv_obj_set_style_line_color(kf_ll[i], c, 0); lv_obj_set_style_line_rounded(kf_ll[i], 1, 0); } }
static void kf_logo_col(lv_color_t c) { lv_obj_set_style_border_color(kf_lf, c, 0); for (int i = 0; i < 3; i++) lv_obj_set_style_line_color(kf_ll[i], c, 0); }
/* ---------- sequence ---------- */
static lv_obj_t *kf_root, *kf_logo_k, *kf_logo_t, *kf_title, *kf_bar, *kf_sh, *kf_errt;
static kf_gear_t kf_lg, kf_g1, kf_g2;
static uint32_t kf_t0; static int kf_ph, kf_code, kf_det, kf_shown = -1;
static char kf_full[480], kf_view[500];

static void kf_build_shell(int code) {
  uint32_t fl = 0; esp_flash_get_size(NULL, &fl);
  const esp_partition_t *pa = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, NULL);
  const esp_partition_t *pd = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "storage");
  nvs_stats_t st; char nv[32];
  if (nvs_get_stats(NULL, &st) == ESP_OK) snprintf(nv, sizeof nv, "ok %u/%u", (unsigned)st.used_entries, (unsigned)st.total_entries);
  else snprintf(nv, sizeof nv, "ERROR");
  snprintf(kf_full, sizeof kf_full,
    "Keycore 1.5\nrecovery shell\n\n"
    "$ mem\nram   %u KB free\npsram %u KB free\n\n"
    "$ df\nflash %u MB\napp   %u KB\ndata  %u KB\nnvs   %s\n\n"
    "$ boot --check\nFAIL KOS-E%03X",
    (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
    (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
    (unsigned)(fl / (1024 * 1024)), pa ? (unsigned)(pa->size / 1024) : 0, pd ? (unsigned)(pd->size / 1024) : 0, nv, code);
}

static void kf_btn_det(lv_event_t *e) { (void)e; kf_det = !kf_det; }
static void kf_btn_act(lv_event_t *e) {
  (void)e;
  if (kf_code == 0x02) { nvs_flash_deinit(); nvs_flash_erase(); }
  esp_restart();
}
static void kf_mkbtn(int x, const char *txt, lv_event_cb_t cb) {
  lv_obj_t *b = lv_btn_create(kf_root); lv_obj_set_size(b, 108, 30); lv_obj_set_pos(b, x, 204);
  lv_obj_set_style_bg_color(b, lv_color_hex(0x300008), 0); lv_obj_set_style_bg_color(b, KE_RED, LV_STATE_PRESSED);
  lv_obj_set_style_border_color(b, KE_RED, 0); lv_obj_set_style_border_width(b, 1, 0);
  lv_obj_set_style_radius(b, 6, 0); lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_t *l = lv_label_create(b); lv_label_set_text(l, txt);
  lv_obj_set_style_text_font(l, &lv_font_montserrat_14, 0); lv_obj_set_style_text_color(l, KE_WHT, 0); lv_obj_center(l);
  lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, NULL);
}

static void kf_ui(void) {
  int k = -1;
  for (size_t i = 0; i < sizeof KERR / sizeof *KERR; i++) if (KERR[i].code == kf_code) k = (int)i;
  lv_obj_clean(kf_root); kf_shown = kf_det;
  kf_errt = kf_lbl(kf_root, &lv_font_montserrat_28, KE_RED, "ERROR", 4);
  lv_obj_t *d = lv_label_create(kf_root); lv_obj_set_style_text_font(d, &lv_font_unscii_8, 0);
  lv_obj_set_style_text_color(d, KE_WHT, 0); lv_obj_set_style_text_line_space(d, 3, 0);
  lv_label_set_recolor(d, true); lv_obj_set_width(d, 232); lv_label_set_long_mode(d, LV_LABEL_LONG_WRAP); lv_obj_set_pos(d, 6, 44);
  static char b[600];
  if (!kf_det) {
    snprintf(b, sizeof b, "#ff1a2e %s# (KOS-E%03X)\n%s\n\n#ff1a2e How to fix:#\n%s",
      k >= 0 ? KERR[k].title : "Unknown error", kf_code,
      k >= 0 ? KERR[k].cause : "Something unexpected happened.",
      k >= 0 ? KERR[k].fix : "1. Tap Restart.\n2. If it repeats, install Keycore OS again.");
  } else {
    snprintf(b, sizeof b,
      "#ff1a2e KOS-E%03X#\nreset : %s\nbuild : %s\n        %s\nidf   : %s\nram   : %u KB\npsram : %u KB\nuptime: %u s\n%s%s%s\n"
      "report: github.com/keycoreossmartwatch/keycore-os",
      kf_code, kf_rr(ke_rr), __DATE__, __TIME__, esp_get_idf_version(),
      (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024), (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024),
      (unsigned)(lv_tick_get() / 1000), ke_extra[0] ? "module: " : "", ke_extra, "");
  }
  lv_label_set_text(d, b);
  kf_mkbtn(8, kf_det ? "Back" : "Details", kf_btn_det);
  kf_mkbtn(124, kf_code == 0x02 ? "Reset data" : "Restart", kf_btn_act);
}

static void kf_step(lv_timer_t *t) {
  (void)t; uint32_t e = lv_tick_elaps(kf_t0);
  if (kf_ph == 0 && e >= 3000) {
    kf_ph = 1; kf_logo_col(KE_RED); lv_obj_set_style_text_color(kf_logo_t, KE_RED, 0);
  } else if (kf_ph == 1 && e >= 5000) {
    kf_ph = 2; lv_obj_clean(kf_root);
    kf_title = kf_lbl(kf_root, &lv_font_montserrat_28, KE_RED, "Keycore 1.5", 14);
    kf_gear(kf_root, &kf_g1, 92, 100, 34, KE_RED); kf_gear(kf_root, &kf_g2, 154, 100, 34, KE_RED);
    kf_bar = lv_bar_create(kf_root); lv_obj_set_size(kf_bar, 160, 6); lv_obj_set_pos(kf_bar, 40, 170);
    lv_bar_set_range(kf_bar, 0, 100); lv_obj_set_style_bg_color(kf_bar, lv_color_hex(0x300008), 0);
    lv_obj_set_style_bg_color(kf_bar, KE_RED, LV_PART_INDICATOR); lv_obj_set_style_radius(kf_bar, 0, 0);
    lv_obj_set_style_radius(kf_bar, 0, LV_PART_INDICATOR);
    kf_lbl(kf_root, &lv_font_unscii_8, KE_WHT, "starting recovery...", 190);
  } else if (kf_ph == 2 && e >= 7000) {
    kf_ph = 3; lv_obj_clean(kf_root); kf_build_shell(kf_code);
    kf_sh = lv_label_create(kf_root); lv_obj_set_style_text_font(kf_sh, &lv_font_unscii_8, 0);
    lv_obj_set_style_text_color(kf_sh, KE_WHT, 0); lv_obj_set_style_text_line_space(kf_sh, 3, 0);
    lv_obj_set_width(kf_sh, 232); lv_label_set_long_mode(kf_sh, LV_LABEL_LONG_WRAP); lv_obj_set_pos(kf_sh, 6, 8);
  } else if (kf_ph == 3 && e >= 9000) {
    kf_ph = 4; kf_det = 0; kf_shown = -1;
    ESP_LOGE("kos", "ERROR KOS-E%03X %s | reset=%s", kf_code, ke_extra, kf_rr(ke_rr));
  }
  if (kf_ph == 2) {
    int d = (int)(e - 5000) * 9 / 100;
    kf_gear_rot(&kf_g1, d); kf_gear_rot(&kf_g2, -d + 23);
    lv_bar_set_value(kf_bar, (int)(e - 5000) * 100 / 2000, LV_ANIM_OFF);
  } else if (kf_ph == 3) {
    int n = (int)(e - 7000) * 250 / 1000, len = (int)strlen(kf_full); if (n > len) n = len;
    memcpy(kf_view, kf_full, (size_t)n); kf_view[n] = 0;
    if ((e / 300) % 2) strcat(kf_view, "_");
    lv_label_set_text(kf_sh, kf_view);
  } else if (kf_ph == 4) {
    if (kf_shown != kf_det) kf_ui();
    int g = lv_rand(0, 9) < 2;
    lv_obj_align(kf_errt, LV_ALIGN_TOP_MID, g ? (int)lv_rand(0, 8) - 4 : 0, 4);
  }
}

static void kos_error_screen(int code) {
  kf_code = code; kf_ph = 0; kf_t0 = lv_tick_get();
  lv_obj_t *s = lv_scr_act(); lv_obj_set_style_bg_color(s, lv_color_black(), 0); lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
  kf_root = kf_box(s, 0, 0, 240, 240); lv_obj_set_style_bg_color(kf_root, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(kf_root, LV_OPA_COVER, 0);
  kf_logo(kf_root, 56, 28, 128, KE_WHT);
  kf_logo_t = kf_lbl(kf_root, &lv_font_montserrat_14, KE_WHT, "KEYCORE OS", 168);
  lv_obj_set_style_text_letter_space(kf_logo_t, 3, 0); lv_obj_align(kf_logo_t, LV_ALIGN_TOP_MID, 0, 168);
  lv_timer_create(kf_step, 40, NULL);
}

#define KOS_BOOT() do { int e_ = kos_boot_check(); if (e_) kos_error_screen(e_); else { ui_init(); kos_nav_install(); } } while (0)
