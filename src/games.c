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
