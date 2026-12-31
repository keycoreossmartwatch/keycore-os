#include <stdio.h>
#include <string.h>
#include "kos.h"

static lv_obj_t *board(int w, int h, int x, int y, lv_event_cb_t draw) {
  lv_obj_t *o = lv_obj_create(page); lv_obj_set_size(o, w, h); lv_obj_set_pos(o, x, y); lv_obj_set_style_bg_color(o, BG, 0);
  lv_obj_set_style_border_color(o, PANEL, 0); lv_obj_set_style_border_width(o, 1, 0); lv_obj_set_style_radius(o, 0, 0); lv_obj_set_style_pad_all(o, 0, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); lv_obj_add_event_cb(o, draw, LV_EVENT_DRAW_MAIN, NULL); return o; }
static void head(void) { l1 = mk_label(page, &kf14, FG); lv_obj_align(l1, LV_ALIGN_TOP_LEFT, 12, 8); }

/* KeyRUN (snake) */
static int sx[200], sy[200], sl, sdx, sdy, sndx, sndy, fx, fy, sc, ov; static lv_obj_t *bd;
static int onsnake(int x, int y) { for (int i = 0; i < sl; i++) if (sx[i] == x && sy[i] == y) return 1; return 0; }
static void food(void) { do { fx = lv_rand(0, 11); fy = lv_rand(0, 10); } while (onsnake(fx, fy)); }
static void snake_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int i = 0; i < sl; i++) kos_rect(c, &a, sx[i] * 18 + 1, sy[i] * 18 + 1, 16, 16, i ? lv_color_hex(0xDDDDDD) : FG, 3);
  kos_rect(c, &a, fx * 18 + 3, fy * 18 + 3, 12, 12, ACC, 6); }
static void snake_tick(lv_timer_t *t) { (void)t; if (ov) return; sdx = sndx; sdy = sndy; int nx = sx[0] + sdx, ny = sy[0] + sdy;
  if (nx < 0 || ny < 0 || nx > 11 || ny > 10 || onsnake(nx, ny)) { ov = 1; setf(l1, "KeyRUN %d - %s", sc, T(S_GAMEEND)); return; }
  int eat = (nx == fx && ny == fy); if (eat) sl++; for (int i = sl - 1; i > 0; i--) { sx[i] = sx[i - 1]; sy[i] = sy[i - 1]; } sx[0] = nx; sy[0] = ny;
  if (eat) { sc++; food(); setf(l1, "KeyRUN %d", sc); } lv_obj_invalidate(bd); }
static void snake_dir(int d) { if (ov) { if (d == 4) ui_keyrun(); return; } static const int dx[] = {-1, 1, 0, 0}, dy[] = {0, 0, -1, 1};
  if (d < 4 && (dx[d] != -sdx || dy[d] != -sdy)) { sndx = dx[d]; sndy = dy[d]; } }
void ui_keyrun(void) {
  new_page(); head(); bd = board(216, 198, 12, 32, snake_draw); sl = 3; sx[0] = 5; sx[1] = 4; sx[2] = 3; sy[0] = sy[1] = sy[2] = 5; sdx = sndx = 1; sdy = sndy = 0; sc = 0; ov = 0; food();
  setf(l1, "KeyRUN 0"); gest_on(); gdir = snake_dir; tick = lv_timer_create(snake_tick, 130, NULL); }

/* 5098 */
static int g[16], gs; static lv_obj_t *tl[16], *tll[16];
static void g_add(void) { int e[16], n = 0; for (int i = 0; i < 16; i++) if (!g[i]) e[n++] = i; if (n) g[e[lv_rand(0, n - 1)]] = lv_rand(0, 9) ? 2 : 4; }
static void g_draw(void) { for (int i = 0; i < 16; i++) { char b[8]; snprintf(b, sizeof b, "%d", g[i]); lv_label_set_text(tll[i], g[i] ? b : "");
    int l = 0; for (int v = g[i]; v > 1; v >>= 1) l++; lv_obj_set_style_bg_color(tl[i], g[i] ? lv_color_hsv_to_rgb((190 + l * 28) % 360, 55, 45) : PANEL, 0); }
  setf(l1, "5098   %d", gs); }
static int g_move(int d) { int ch = 0;
  for (int a = 0; a < 4; a++) { int ix[4], v[4], n = 0, o[4] = {0, 0, 0, 0}, k = 0;
    for (int b = 0; b < 4; b++) ix[b] = d == 0 ? a * 4 + b : d == 1 ? a * 4 + 3 - b : d == 2 ? b * 4 + a : (3 - b) * 4 + a;
    for (int b = 0; b < 4; b++) if (g[ix[b]]) v[n++] = g[ix[b]];
    for (int i = 0; i < n; i++) { if (i + 1 < n && v[i] == v[i + 1]) { o[k++] = v[i] * 2; gs += v[i] * 2; i++; } else o[k++] = v[i]; }
    for (int b = 0; b < 4; b++) { if (g[ix[b]] != o[b]) ch = 1; g[ix[b]] = o[b]; } } return ch; }
static void g_dir(int d) { if (d > 3) return; if (g_move(d)) g_add(); g_draw(); }
void ui_5098(void) {
  new_page(); head(); memset(g, 0, sizeof g); gs = 0;
  for (int i = 0; i < 16; i++) { lv_obj_t *t = lv_obj_create(page); lv_obj_set_size(t, 46, 46); lv_obj_set_pos(t, 22 + (i % 4) * 50, 36 + (i / 4) * 50);
    lv_obj_set_style_radius(t, 0, 0); lv_obj_set_style_border_width(t, 0, 0); lv_obj_set_style_pad_all(t, 0, 0); lv_obj_clear_flag(t, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *l = mk_label(t, &kf14, FG); lv_obj_center(l); tl[i] = t; tll[i] = l; }
  g_add(); g_add(); g_draw(); gest_on(); gdir = g_dir; }

/* Blocks: menu + partida con puntaje, contador de bloques y FIN */
static int B[16][10], P[4][2], px, py_, bs, bov, bp, pc; static lv_obj_t *bb, *bpan, *bfin;
static const uint32_t PAL[7] = {0x00BCD4, 0xFFC107, 0xAB47BC, 0xFF9800, 0x2979FF, 0x4CAF50, 0xF44336};
static const int8_t SH[7][4][2] = {{{0,0},{1,0},{2,0},{3,0}},{{0,0},{1,0},{0,1},{1,1}},{{0,0},{1,0},{2,0},{1,1}},{{0,0},{1,0},{2,0},{0,1}},{{0,0},{1,0},{2,0},{2,1}},{{1,0},{2,0},{0,1},{1,1}},{{0,0},{1,0},{1,1},{2,1}}};
static void cell(lv_draw_ctx_t *c, const lv_area_t *a, int x, int y, uint32_t col) { lv_color_t k = lv_color_hex(col);
  kos_rect(c, a, x, y, 12, 12, k, 2); kos_rect(c, a, x + 1, y + 1, 10, 3, lv_color_mix(lv_color_white(), k, 90), 1); }
static int hit(int q[4][2], int x, int y) { for (int i = 0; i < 4; i++) { int X = q[i][0] + x, Y = q[i][1] + y; if (X < 0 || X > 9 || Y > 15 || (Y >= 0 && B[Y][X])) return 1; } return 0; }
static void spawn(void) { pc = lv_rand(0, 6); for (int i = 0; i < 4; i++) { P[i][0] = SH[pc][i][0]; P[i][1] = SH[pc][i][1]; } px = 3; py_ = 0; if (hit(P, px, py_)) bov = 1; }
static void fix(void) { for (int i = 0; i < 4; i++) B[P[i][1] + py_][P[i][0] + px] = pc + 1; bp++;
  int w = 15; for (int y = 15; y >= 0; y--) { int f = 1; for (int x = 0; x < 10; x++) if (!B[y][x]) f = 0; if (!f) { if (w != y) memcpy(B[w], B[y], sizeof B[0]); w--; } }
  for (int y = w; y >= 0; y--) memset(B[y], 0, sizeof B[0]); bs += (w + 1) * 10 + 1;
  int per = 500 - (bp / 5) * 30; lv_timer_set_period(tick, per < 140 ? 140 : per); spawn(); }
static void bl_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int y = 0; y < 16; y++) for (int x = 0; x < 10; x++) if (B[y][x]) cell(c, &a, x * 13, y * 13, PAL[B[y][x] - 1]);
  if (!bov) for (int i = 0; i < 4; i++) cell(c, &a, (P[i][0] + px) * 13, (P[i][1] + py_) * 13, PAL[pc]); }
static void bl_show(void) { lv_obj_invalidate(bb);
  setf(bpan, "%s\n%d\n\n%s\n%d\n\n%s\n%d", T(S_SCORE), bs, T(S_PIECES), bp, T(S_BEST), sv.best > bs ? sv.best : bs);
  if (bov && !bfin) { if (bs > sv.best) { sv.best = bs; save(); }
    bfin = lv_obj_create(page); lv_obj_set_size(bfin, 130, 70); lv_obj_set_pos(bfin, 12, 90); lv_obj_set_style_bg_color(bfin, PANEL, 0); lv_obj_set_style_bg_opa(bfin, 235, 0);
    lv_obj_set_style_border_color(bfin, ACC, 0); lv_obj_set_style_border_width(bfin, 2, 0); lv_obj_set_style_radius(bfin, 0, 0); lv_obj_clear_flag(bfin, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_t *t = mk_label(bfin, &kf16, ACC); lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0); lv_obj_set_width(t, 120); setf(t, "%s\n%d", T(S_GAMEEND), bs); lv_obj_center(t); } }
static void bl_down(void) { if (hit(P, px, py_ + 1)) fix(); else py_++; }
static void bl_tick(lv_timer_t *t) { (void)t; if (!bov) bl_down(); bl_show(); }
static void bl_dir(int d) { if (bov) { if (d == 4) ui_blocks(); return; }
  if (d == 0 && !hit(P, px - 1, py_)) px--; if (d == 1 && !hit(P, px + 1, py_)) px++; if (d == 3) bl_down();
  if (d == 2 || d == 4) { int r[4][2], mx = 99, my = 99; for (int i = 0; i < 4; i++) { r[i][0] = -P[i][1]; r[i][1] = P[i][0]; if (r[i][0] < mx) mx = r[i][0]; if (r[i][1] < my) my = r[i][1]; }
    for (int i = 0; i < 4; i++) { r[i][0] -= mx; r[i][1] -= my; } if (!hit(r, px, py_)) memcpy(P, r, sizeof P); }
  bl_show(); }
static void blocks_play(lv_event_t *e) { (void)e;
  new_page(); memset(B, 0, sizeof B); bs = 0; bp = 0; bov = 0; bfin = NULL; bb = board(130, 208, 12, 26, bl_draw);
  bpan = mk_label(page, &kf12, FG); lv_label_set_long_mode(bpan, LV_LABEL_LONG_WRAP); lv_obj_set_width(bpan, 84); lv_obj_set_pos(bpan, 152, 34);
  spawn(); bl_show(); gest_on(); gdir = bl_dir; tick = lv_timer_create(bl_tick, 500, NULL); }
static const int8_t ART[][3] = {{0,5,0},{1,5,0},{2,5,1},{3,5,1},{4,5,4},{5,5,4},{0,4,0},{1,4,3},{2,4,1},{3,4,6},{4,4,4},{5,4,5},{1,3,3},{2,3,2},{3,3,6},{5,3,5},{2,2,2},{3,2,2},{3,1,2}};
static void art_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int i = 0; i < (int)(sizeof ART / sizeof *ART); i++) cell(c, &a, 6 + ART[i][0] * 14, 6 + ART[i][1] * 14, PAL[ART[i][2]]); }
void ui_blocks(void) {
  new_page(); title(page, "Blocks"); board(96, 96, 72, 40, art_draw);
  lv_obj_t *b = mk_label(page, &kf14, FG); setf(b, "%s   %d", T(S_BEST), sv.best); lv_obj_align(b, LV_ALIGN_CENTER, 0, 46);
  lv_obj_align(btn(page, T(S_PLAY), 180, blocks_play), LV_ALIGN_BOTTOM_MID, 0, -14); }

/* KOS_GAMES4: Eco, Ricochet, Tremor y Quad */
void ui_eco(void); void ui_ricochet(void); void ui_tremor(void); void ui_quad(void);
static uint32_t gx_ovt;
static int gx_late(void) { return lv_tick_elaps(gx_ovt) > 700; }
static void gx_nop(int d) { (void)d; }
static lv_obj_t *gx_board(int w, int h, int x, int y, lv_event_cb_t draw) { lv_obj_t *o = board(w, h, x, y, draw); lv_obj_add_flag(o, LV_OBJ_FLAG_CLICKABLE); return o; }
static int gx_pt(lv_obj_t *o, int *x, int *y) { lv_indev_t *i = lv_indev_get_act(); if (!i) return 0; lv_point_t p; lv_indev_get_point(i, &p);
  lv_area_t a; lv_obj_get_coords(o, &a); *x = p.x - a.x1; *y = p.y - a.y1; return 1; }
static void gx_txt(lv_draw_ctx_t *c, const lv_area_t *o, int x, int y, int w, int h, const char *s, const lv_font_t *f, lv_color_t col) {
  lv_draw_label_dsc_t d; lv_draw_label_dsc_init(&d); d.color = col; d.font = f; d.align = LV_TEXT_ALIGN_CENTER;
  int yy = y + (h - (int)f->line_height) / 2; lv_area_t a = {o->x1 + x, o->y1 + yy, o->x1 + x + w - 1, o->y1 + yy + (int)f->line_height - 1}; lv_draw_label(c, &d, &a, s, NULL); }
static void gx_menu(const char *name, lv_event_cb_t art, int best, lv_event_cb_t play) {
  new_page(); title(page, name); board(96, 96, 72, 40, art);
  lv_obj_t *b = mk_label(page, &kf14, FG); setf(b, "%s   %d", T(S_BEST), best); lv_obj_align(b, LV_ALIGN_CENTER, 0, 46);
  lv_obj_align(btn(page, T(S_PLAY), 180, play), LV_ALIGN_BOTTOM_MID, 0, -14); }

/* ---------- Eco (memoria) ---------- */
static const uint32_t ECO_C[4] = {0x4CAF50, 0xF44336, 0xFFC107, 0x2979FF};
static int eco_seq[64], eco_n, eco_pos, eco_ph, eco_lit, eco_t, eco_hold; static lv_obj_t *eco_bd;
static void eco_start(void);
static void eco_head(void) { setf(l1, "Eco  %d   %s %d", eco_n - 1, T(S_BEST), sv.eco_best); }
static void eco_art(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int i = 0; i < 4; i++) kos_rect(c, &a, 2 + (i % 2) * 48, 2 + (i / 2) * 48, 44, 44, lv_color_hex(ECO_C[i]), 8); }
static void eco_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int i = 0; i < 4; i++) { lv_color_t k = lv_color_hex(ECO_C[i]); int on = (i == eco_lit), x = (i % 2) * 104, y = (i / 2) * 104;
    kos_rect(c, &a, x, y, 96, 96, on ? k : lv_color_mix(k, BG, 70), 14);
    if (on) kos_rect(c, &a, x + 14, y + 12, 68, 20, lv_color_mix(lv_color_white(), k, 110), 10); } }
static void eco_tick(lv_timer_t *t) { (void)t; if (eco_ph == 2) return; int old = eco_lit;
  if (eco_ph == 0) {
    if (eco_t < 0) { eco_t++; if (eco_t == -2) eco_lit = -1; }
    else { int k = eco_t / 3, s = eco_t % 3;
      if (k >= eco_n) { eco_ph = 1; eco_pos = 0; eco_lit = -1; } else eco_lit = s < 2 ? eco_seq[k] : -1;
      eco_t++; }
  } else if (eco_lit >= 0 && --eco_hold <= 0) eco_lit = -1;
  if (old != eco_lit) lv_obj_invalidate(eco_bd); }
static void eco_press(lv_event_t *e) { int x, y; if (!gx_pt(lv_event_get_target(e), &x, &y)) return;
  if (eco_ph == 2) { if (gx_late()) eco_start(); return; }
  if (eco_ph != 1) return;
  int q = (y >= 100) * 2 + (x >= 100); eco_lit = q; eco_hold = 2;
  if (q != eco_seq[eco_pos]) { eco_ph = 2; gx_ovt = lv_tick_get(); if (eco_n - 1 > sv.eco_best) { sv.eco_best = eco_n - 1; save(); } setf(l1, "Eco  %d - %s", eco_n - 1, T(S_GAMEEND)); }
  else if (++eco_pos >= eco_n) { if (eco_n < 64) eco_seq[eco_n++] = lv_rand(0, 3); eco_ph = 0; eco_t = -4; eco_hold = 0; eco_head(); }
  lv_obj_invalidate(eco_bd); }
static void eco_start(void) {
  new_page(); head(); gdir = gx_nop; eco_bd = gx_board(200, 200, 20, 32, eco_draw); lv_obj_add_event_cb(eco_bd, eco_press, LV_EVENT_PRESSED, NULL);
  eco_n = 1; eco_seq[0] = lv_rand(0, 3); eco_ph = 0; eco_t = -4; eco_lit = -1; eco_hold = 0; eco_pos = 0; eco_head();
  tick = lv_timer_create(eco_tick, 200, NULL); }
static void eco_play(lv_event_t *e) { (void)e; eco_start(); }
void ui_eco(void) { gx_menu("Eco", eco_art, sv.eco_best, eco_play); }

/* ---------- Ricochet (ladrillos) ---------- */
#define RIC_W 216
#define RIC_H 196
#define RIC_PW 44
#define RIC_PY 182
static uint8_t ric_b[7][8]; static int ric_px, ric_bx, ric_by, ric_vx, ric_vy, ric_go, ric_lv, ric_lives, ric_sc, ric_left, ric_ov, ric_tx, ric_tpx; static lv_obj_t *ric_bd;
static void ric_start(void);
static void ric_head(void) { setf(l1, "Ricochet  %d", ric_sc); }
static void ric_inv(int x1, int y1, int x2, int y2) { lv_area_t b, a; lv_obj_get_coords(ric_bd, &b);
  a.x1 = b.x1 + x1; a.y1 = b.y1 + y1; a.x2 = b.x1 + x2; a.y2 = b.y1 + y2; lv_obj_invalidate_area(ric_bd, &a); }
static int ric_spd(void) { int s = 40 + ric_lv * 4; return s > 72 ? 72 : s; }
static void ric_launch(void) { int s = ric_spd(), vx = s / 3; ric_vx = lv_rand(0, 1) ? vx : -vx; ric_vy = -(s - vx / 2); ric_go = 1; }
static void ric_level(void) { int rows = 3 + ric_lv, hard = ric_lv - 1; if (rows > 7) rows = 7; if (hard > 3) hard = 3;
  memset(ric_b, 0, sizeof ric_b); ric_left = 0;
  for (int r = 0; r < rows; r++) for (int c = 0; c < 8; c++) { if (ric_lv % 3 == 0 && (r + c) % 4 == 3) continue; ric_b[r][c] = r < hard ? 2 : 1; ric_left++; }
  ric_go = 0; }
static void ric_art_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int r = 0; r < 4; r++) for (int k = 0; k < 4; k++) kos_rect(c, &a, 4 + k * 23, 6 + r * 12, 21, 9, lv_color_hex(PAL[r]), 2);
  kos_rect(c, &a, 46, 66, 8, 8, FG, 4); kos_rect(c, &a, 28, 84, 40, 6, ACC, 3); }
static void ric_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int r = 0; r < 7; r++) for (int k = 0; k < 8; k++) { int hp = ric_b[r][k]; if (!hp) continue; lv_color_t col = lv_color_hex(PAL[r % 7]);
    kos_rect(c, &a, k * 27 + 1, 18 + r * 12, 25, 10, col, 2);
    if (hp == 2) kos_rect(c, &a, k * 27 + 3, 20 + r * 12, 21, 3, lv_color_mix(lv_color_white(), col, 130), 1); }
  kos_rect(c, &a, ric_px, RIC_PY, RIC_PW, 6, ACC, 3);
  kos_rect(c, &a, ric_bx >> 4, ric_by >> 4, 8, 8, FG, 4);
  for (int i = 0; i < ric_lives; i++) kos_rect(c, &a, RIC_W - 12 - i * 12, 4, 8, 8, ACC, 4);
  char b[8]; snprintf(b, sizeof b, "Lv%d", ric_lv); gx_txt(c, &a, 2, 2, 34, 12, b, &kf12, ACC); }
static void ric_tick(lv_timer_t *t) { (void)t; if (ric_ov) return;
  if (!ric_go) { ric_bx = (ric_px + RIC_PW / 2 - 4) * 16; ric_by = (RIC_PY - 8) * 16; ric_inv(0, RIC_PY - 10, RIC_W - 1, RIC_PY + 8); return; }
  int ox = ric_bx >> 4, oy = ric_by >> 4, nx = ric_bx + ric_vx, ny = ric_by + ric_vy, spd = ric_spd();
  if (nx < 0) { nx = 0; ric_vx = -ric_vx; }
  if (nx > (RIC_W - 8) * 16) { nx = (RIC_W - 8) * 16; ric_vx = -ric_vx; }
  if (ny < 0) { ny = 0; ric_vy = -ric_vy; }
  int X = nx >> 4, Y = ny >> 4, hit = 0;
  for (int r = 0; r < 7 && !hit; r++) for (int k = 0; k < 8; k++) { if (!ric_b[r][k]) continue;
    int bx = k * 27 + 1, by = 18 + r * 12;
    if (X + 8 <= bx || X >= bx + 25 || Y + 8 <= by || Y >= by + 10) continue;
    if (ox + 8 <= bx || ox >= bx + 25) ric_vx = -ric_vx; else ric_vy = -ric_vy;
    if (--ric_b[r][k] == 0) ric_left--;
    ric_sc += 10; hit = 1; nx = ric_bx; ny = ric_by; X = ox; Y = oy; ric_head(); ric_inv(bx, by, bx + 24, by + 9); break; }
  if (hit && ric_left <= 0) { ric_lv++; ric_sc += 50; ric_level(); ric_head(); ric_inv(0, 0, RIC_W - 1, RIC_H - 1); return; }
  int cx = X + 4;
  if (ric_vy > 0 && oy + 8 <= RIC_PY + 2 && Y + 8 >= RIC_PY && cx >= ric_px - 3 && cx <= ric_px + RIC_PW + 3) {
    int lim = RIC_PW / 2 + 3, vx = (cx - (ric_px + RIC_PW / 2)) * (spd * 3 / 4) / lim;
    if (!vx) vx = lv_rand(0, 1) ? 4 : -4;
    ric_vx = vx; ric_vy = -(spd - (vx < 0 ? -vx : vx) / 2); ny = (RIC_PY - 8) * 16; Y = RIC_PY - 8; }
  if (Y >= RIC_H) { ric_lives--; ric_go = 0; ric_inv(0, 0, RIC_W - 1, RIC_H - 1);
    if (ric_lives <= 0) { ric_ov = 1; gx_ovt = lv_tick_get(); if (ric_sc > sv.ric_best) { sv.ric_best = ric_sc; save(); } setf(l1, "Ricochet  %d - %s", ric_sc, T(S_GAMEEND)); }
    return; }
  ric_bx = nx; ric_by = ny;
  ric_inv((ox < X ? ox : X) - 1, (oy < Y ? oy : Y) - 1, (ox > X ? ox : X) + 9, (oy > Y ? oy : Y) + 9); }
static void ric_ev(lv_event_t *e) { lv_event_code_t k = lv_event_get_code(e); int x, y;
  if (k == LV_EVENT_RELEASED) { if (ric_ov) { if (gx_late()) ric_start(); } else if (!ric_go) ric_launch(); return; }
  if (!gx_pt(lv_event_get_target(e), &x, &y)) return;
  if (k == LV_EVENT_PRESSED) { ric_tx = x; ric_tpx = ric_px; return; }
  int n = ric_tpx + x - ric_tx; if (n < 0) n = 0; if (n > RIC_W - RIC_PW) n = RIC_W - RIC_PW;
  if (n != ric_px) { ric_inv(ric_px - 1, RIC_PY - 10, ric_px + RIC_PW, RIC_PY + 8); ric_px = n; ric_inv(n - 1, RIC_PY - 10, n + RIC_PW, RIC_PY + 8); } }
static void ric_start(void) {
  new_page(); head(); gdir = gx_nop; ric_bd = gx_board(RIC_W, RIC_H, 12, 32, ric_draw);
  lv_obj_add_event_cb(ric_bd, ric_ev, LV_EVENT_PRESSED, NULL); lv_obj_add_event_cb(ric_bd, ric_ev, LV_EVENT_PRESSING, NULL); lv_obj_add_event_cb(ric_bd, ric_ev, LV_EVENT_RELEASED, NULL);
  ric_lv = 1; ric_lives = 3; ric_sc = 0; ric_ov = 0; ric_px = (RIC_W - RIC_PW) / 2; ric_level(); ric_head();
  tick = lv_timer_create(ric_tick, 30, NULL); }
static void ric_play(lv_event_t *e) { (void)e; ric_start(); }
void ui_ricochet(void) { gx_menu("Ricochet", ric_art_draw, sv.ric_best, ric_play); }

/* ---------- Tremor (buscaminas) ---------- */
#define TRM_N 8
#define TRM_MINES 10
static const uint32_t TRM_C[8] = {0x4FC3F7, 0x66BB6A, 0xEF5350, 0xAB47BC, 0xFFA726, 0x26C6DA, 0xEEEEEE, 0x9E9E9E};
static uint8_t trm_m[64], trm_s[64], trm_n[64]; static int trm_ov, trm_started, trm_flags, trm_rev, trm_secs, trm_hit; static lv_obj_t *trm_bd;
static void trm_start(void);
static void trm_head(void) { setf(l1, "Tremor   *%d   %ds", TRM_MINES - trm_flags, trm_secs); }
static int trm_nb(int i, int k) { int dx = k % 3 - 1, dy = k / 3 - 1, x = i % TRM_N + dx, y = i / TRM_N + dy;
  if (!dx && !dy) return -1; if (x < 0 || y < 0 || x >= TRM_N || y >= TRM_N) return -1; return y * TRM_N + x; }
static void trm_place(int safe) { memset(trm_m, 0, sizeof trm_m); int k = 0;
  while (k < TRM_MINES) { int i = lv_rand(0, TRM_N * TRM_N - 1), dx = i % TRM_N - safe % TRM_N, dy = i / TRM_N - safe / TRM_N;
    if (trm_m[i] || (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1)) continue; trm_m[i] = 1; k++; }
  for (int i = 0; i < TRM_N * TRM_N; i++) { int n = 0; for (int q = 0; q < 9; q++) { int j = trm_nb(i, q); if (j >= 0 && trm_m[j]) n++; } trm_n[i] = (uint8_t)n; } }
static void trm_open(int i) { int st[64], sp = 0; trm_s[i] = 1; trm_rev++; st[sp++] = i;
  while (sp) { int k = st[--sp]; if (trm_n[k]) continue;
    for (int q = 0; q < 9; q++) { int j = trm_nb(k, q); if (j >= 0 && trm_s[j] == 0) { trm_s[j] = 1; trm_rev++; st[sp++] = j; } } } }
static void trm_lose(int hit) { trm_ov = 1; trm_hit = hit; for (int i = 0; i < 64; i++) if (trm_m[i] && trm_s[i] != 2) trm_s[i] = 1;
  gx_ovt = lv_tick_get(); setf(l1, "Tremor - %s", T(S_GAMEEND)); }
static void trm_win(void) { trm_ov = 2; for (int i = 0; i < 64; i++) if (trm_m[i]) trm_s[i] = 2; trm_flags = TRM_MINES;
  if (!sv.trm_best || trm_secs < sv.trm_best) { sv.trm_best = trm_secs; save(); } gx_ovt = lv_tick_get(); setf(l1, "Tremor  %ds  %s %d", trm_secs, T(S_BEST), sv.trm_best); }
static void trm_try(int j) { if (trm_s[j]) return; if (trm_m[j]) { trm_lose(j); return; } trm_open(j); }
static void trm_art(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int i = 0; i < 9; i++) { int x = 3 + (i % 3) * 31, y = 3 + (i / 3) * 31;
    kos_rect(c, &a, x, y, 29, 29, i == 4 ? lv_color_hex(0xF44336) : i == 0 ? PANEL : lv_color_mix(ACC, BG, 120), 4);
    if (i == 4) kos_rect(c, &a, x + 9, y + 9, 11, 11, FG, 6);
    if (i == 0) gx_txt(c, &a, x, y, 29, 29, "1", &kf14, lv_color_hex(TRM_C[0]));
    if (i == 8) { kos_rect(c, &a, x + 12, y + 6, 2, 16, FG, 0); kos_rect(c, &a, x + 14, y + 6, 9, 7, lv_color_hex(0xF44336), 1); } } }
static void trm_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  for (int i = 0; i < 64; i++) { int x = (i % TRM_N) * 25 + 1, y = (i / TRM_N) * 25 + 1, s = trm_s[i];
    if (s == 1) { kos_rect(c, &a, x, y, 23, 23, (trm_m[i] && i == trm_hit) ? lv_color_hex(0xF44336) : PANEL, 3);
      if (trm_m[i]) { kos_rect(c, &a, x + 6, y + 6, 11, 11, FG, 6); kos_rect(c, &a, x + 3, y + 11, 17, 2, FG, 1); kos_rect(c, &a, x + 11, y + 3, 2, 17, FG, 1); }
      else if (trm_n[i]) { char b[2] = {(char)('0' + trm_n[i]), 0}; gx_txt(c, &a, x, y, 23, 23, b, &kf14, lv_color_hex(TRM_C[trm_n[i] - 1])); } }
    else { lv_color_t k = lv_color_mix(ACC, BG, 120); kos_rect(c, &a, x, y, 23, 23, k, 3); kos_rect(c, &a, x + 2, y + 1, 19, 3, lv_color_mix(lv_color_white(), k, 60), 1);
      if (s == 2) { kos_rect(c, &a, x + 10, y + 5, 2, 13, FG, 0); kos_rect(c, &a, x + 12, y + 5, 8, 6, lv_color_hex(0xF44336), 1); kos_rect(c, &a, x + 7, y + 17, 9, 2, FG, 0); } } } }
static void trm_tap(lv_event_t *e) { int x, y; if (!gx_pt(lv_event_get_target(e), &x, &y)) return;
  if (trm_ov) { if (gx_late()) trm_start(); return; }
  if (x < 0 || y < 0) return; int cx = x / 25, cy = y / 25; if (cx >= TRM_N || cy >= TRM_N) return; int i = cy * TRM_N + cx;
  if (trm_s[i] == 2) return;
  if (!trm_started) { trm_place(i); trm_started = 1; }
  if (trm_s[i] == 1) { int f = 0; for (int q = 0; q < 9; q++) { int j = trm_nb(i, q); if (j >= 0 && trm_s[j] == 2) f++; }
    if (trm_n[i] && f == trm_n[i]) for (int q = 0; q < 9 && !trm_ov; q++) { int j = trm_nb(i, q); if (j >= 0 && trm_s[j] == 0) trm_try(j); } }
  else trm_try(i);
  if (!trm_ov && trm_rev == TRM_N * TRM_N - TRM_MINES) trm_win();
  trm_head(); lv_obj_invalidate(trm_bd); }
static void trm_lp(lv_event_t *e) { int x, y; if (trm_ov || !gx_pt(lv_event_get_target(e), &x, &y)) return;
  if (x < 0 || y < 0) return; int cx = x / 25, cy = y / 25; if (cx >= TRM_N || cy >= TRM_N) return; int i = cy * TRM_N + cx;
  if (trm_s[i] == 1) return; trm_s[i] = trm_s[i] == 2 ? 0 : 2; trm_flags += trm_s[i] == 2 ? 1 : -1; trm_head(); lv_obj_invalidate(trm_bd); }
static void trm_tick(lv_timer_t *t) { (void)t; if (trm_started && !trm_ov) { trm_secs++; trm_head(); } }
static void trm_start(void) {
  new_page(); head(); gdir = gx_nop; trm_bd = gx_board(200, 200, 20, 32, trm_draw);
  lv_obj_add_event_cb(trm_bd, trm_tap, LV_EVENT_SHORT_CLICKED, NULL); lv_obj_add_event_cb(trm_bd, trm_lp, LV_EVENT_LONG_PRESSED, NULL);
  memset(trm_m, 0, sizeof trm_m); memset(trm_s, 0, sizeof trm_s); memset(trm_n, 0, sizeof trm_n);
  trm_ov = 0; trm_started = 0; trm_flags = 0; trm_rev = 0; trm_secs = 0; trm_hit = -1; trm_head(); tick = lv_timer_create(trm_tick, 1000, NULL); }
static void trm_play(lv_event_t *e) { (void)e; trm_start(); }
void ui_tremor(void) { gx_menu("Tremor", trm_art, sv.trm_best, trm_play); }

/* ---------- Quad (cuatro en linea contra la placa) ---------- */
#define QD_Y 0xFFC107
#define QD_R 0xF44336
#define QD_O 26
static const int8_t QD[4][2] = {{0, 1}, {1, 0}, {1, 1}, {1, -1}};
static const int8_t QD_ORD[7] = {3, 2, 4, 1, 5, 0, 6};
static int qd_g[6][7], qd_turn, qd_ov, qd_an, qd_ac, qd_ar, qd_aw, qd_ay, qd_av, qd_think, qd_w1, qd_w2, qd_rounds, qd_wl[4][2]; static lv_obj_t *qd_bd;
static int qd_row(int c) { for (int r = 5; r >= 0; r--) if (!qd_g[r][c]) return r; return -1; }
static int qd_win(int p) { for (int r = 0; r < 6; r++) for (int c = 0; c < 7; c++) { if (qd_g[r][c] != p) continue;
    for (int d = 0; d < 4; d++) { int k; for (k = 1; k < 4; k++) { int rr = r + QD[d][0] * k, cc = c + QD[d][1] * k; if (rr < 0 || rr > 5 || cc < 0 || cc > 6 || qd_g[rr][cc] != p) break; }
      if (k == 4) { for (int j = 0; j < 4; j++) { qd_wl[j][0] = r + QD[d][0] * j; qd_wl[j][1] = c + QD[d][1] * j; } return 1; } } } return 0; }
static int qd_eval(int p) { int o = 3 - p, s = 0;
  for (int r = 0; r < 6; r++) { if (qd_g[r][3] == p) s += 3; else if (qd_g[r][3] == o) s -= 3; }
  for (int r = 0; r < 6; r++) for (int c = 0; c < 7; c++) for (int d = 0; d < 4; d++) {
    int er = r + QD[d][0] * 3, ec = c + QD[d][1] * 3; if (er < 0 || er > 5 || ec < 0 || ec > 6) continue;
    int a = 0, b = 0; for (int k = 0; k < 4; k++) { int v = qd_g[r + QD[d][0] * k][c + QD[d][1] * k]; if (v == p) a++; else if (v == o) b++; }
    if (a && b) continue; if (a == 3) s += 5; else if (a == 2) s += 2; if (b == 3) s -= 6; else if (b == 2) s -= 2; }
  return s; }
static int qd_nm(int p, int d, int a, int b) {
  if (qd_win(3 - p)) return -100000 - d;
  if (d == 0) return qd_eval(p);
  int any = 0, best = -1000000;
  for (int i = 0; i < 7; i++) { int c = QD_ORD[i], r = qd_row(c); if (r < 0) continue; any = 1;
    qd_g[r][c] = p; int v = -qd_nm(3 - p, d - 1, -b, -a); qd_g[r][c] = 0;
    if (v > best) best = v; if (best > a) a = best; if (a >= b) break; }
  return any ? best : 0; }
static int qd_ai(void) { int bs = -2000000, bc = 3, n = 0;
  for (int i = 0; i < 7; i++) { int c = QD_ORD[i], r = qd_row(c); if (r < 0) continue;
    qd_g[r][c] = 2; int v = -qd_nm(1, 4, -1000000, 1000000); qd_g[r][c] = 0;
    if (v > bs) { bs = v; bc = c; n = 1; } else if (v == bs) { n++; if (lv_rand(0, n - 1) == 0) bc = c; } }
  return bc; }
static void qd_head(void) { if (qd_ov) setf(l1, "Quad  %d - %d  %s", qd_w1, qd_w2, T(S_GAMEEND)); else setf(l1, "Quad  %d - %d", qd_w1, qd_w2); }
static void qd_inv_col(void) { lv_area_t b, a; lv_obj_get_coords(qd_bd, &b); a.x1 = b.x1 + qd_ac * 30; a.x2 = a.x1 + 31; a.y1 = b.y1; a.y2 = b.y1 + 207; lv_obj_invalidate_area(qd_bd, &a); }
static int qd_drop(int c, int w) { int r = qd_row(c); if (r < 0) return 0; qd_ac = c; qd_ar = r; qd_aw = w; qd_ay = 0; qd_av = 4; qd_an = 1; qd_inv_col(); lv_obj_invalidate(qd_bd); return 1; }
static void qd_land(void) { qd_g[qd_ar][qd_ac] = qd_aw; qd_an = 0;
  if (qd_win(qd_aw)) { qd_ov = qd_aw; if (qd_aw == 1) { qd_w1++; if (qd_w1 > sv.qd_best) { sv.qd_best = qd_w1; save(); } } else qd_w2++; }
  else { int f = 1; for (int c = 0; c < 7; c++) if (!qd_g[0][c]) f = 0; if (f) qd_ov = 3; }
  if (qd_ov) gx_ovt = lv_tick_get(); else { qd_turn = 3 - qd_aw; qd_think = 3; }
  qd_head(); lv_obj_invalidate(qd_bd); }
static void qd_tick(lv_timer_t *t) { (void)t;
  if (qd_an) { int ty = QD_O + qd_ar * 30; qd_ay += qd_av; qd_av += 3; if (qd_ay >= ty) { qd_ay = ty; qd_land(); } else qd_inv_col(); return; }
  if (!qd_ov && qd_turn == 2) { if (qd_think > 0) { qd_think--; return; } qd_drop(qd_ai(), 2); } }
static void qd_disc(lv_draw_ctx_t *c, const lv_area_t *a, int x, int y, int w) { lv_color_t k = lv_color_hex(w == 1 ? QD_Y : QD_R);
  kos_rect(c, a, x, y, 26, 26, k, LV_RADIUS_CIRCLE); kos_rect(c, a, x + 5, y + 5, 16, 16, lv_color_mix(k, lv_color_black(), 190), LV_RADIUS_CIRCLE); }
static void qd_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  kos_rect(c, &a, 0, QD_O, 210, 180, lv_color_hex(0x1E40AF), 10);
  for (int r = 0; r < 6; r++) for (int k = 0; k < 7; k++) { int x = k * 30 + 2, y = QD_O + r * 30 + 2;
    if (qd_g[r][k]) qd_disc(c, &a, x, y, qd_g[r][k]); else kos_rect(c, &a, x, y, 26, 26, BG, LV_RADIUS_CIRCLE); }
  if (qd_ov == 1 || qd_ov == 2) for (int j = 0; j < 4; j++) kos_rect(c, &a, qd_wl[j][1] * 30 + 11, QD_O + qd_wl[j][0] * 30 + 11, 8, 8, lv_color_white(), LV_RADIUS_CIRCLE);
  if (qd_an) qd_disc(c, &a, qd_ac * 30 + 2, qd_ay + 2, qd_aw);
  else if (qd_ov == 1 || qd_ov == 2) qd_disc(c, &a, 92, 0, qd_ov);
  else if (!qd_ov) qd_disc(c, &a, 92, 0, qd_turn); }
static void qd_round(void) { memset(qd_g, 0, sizeof qd_g); qd_ov = 0; qd_an = 0; qd_turn = (qd_rounds++ % 2) ? 2 : 1; qd_think = 3; qd_head(); lv_obj_invalidate(qd_bd); }
static void qd_tap(lv_event_t *e) { int x, y; if (!gx_pt(lv_event_get_target(e), &x, &y)) return;
  if (qd_ov) { if (gx_late()) qd_round(); return; }
  if (qd_an || qd_turn != 1 || x < 0) return; int c = x / 30; if (c > 6) return; qd_drop(c, 1); }
static void qd_start(void) {
  new_page(); head(); gdir = gx_nop; qd_bd = gx_board(210, 208, 15, 30, qd_draw); lv_obj_add_event_cb(qd_bd, qd_tap, LV_EVENT_SHORT_CLICKED, NULL);
  qd_rounds = 0; qd_round(); tick = lv_timer_create(qd_tick, 30, NULL); }
static void qd_art_draw(lv_event_t *e) { lv_draw_ctx_t *c = lv_event_get_draw_ctx(e); lv_area_t a; lv_obj_get_coords(lv_event_get_target(e), &a);
  static const int8_t P3[3][3] = {{0, 0, 0}, {0, 1, 2}, {1, 2, 1}};
  kos_rect(c, &a, 2, 2, 92, 92, lv_color_hex(0x1E40AF), 8);
  for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) { int p = P3[r][k], x = 10 + k * 27, y = 10 + r * 27;
    kos_rect(c, &a, x, y, 22, 22, p == 0 ? BG : lv_color_hex(p == 1 ? QD_Y : QD_R), LV_RADIUS_CIRCLE); } }
static void qd_play(lv_event_t *e) { (void)e; qd_w1 = 0; qd_w2 = 0; qd_start(); }
void ui_quad(void) { gx_menu("Quad", qd_art_draw, sv.qd_best, qd_play); }
