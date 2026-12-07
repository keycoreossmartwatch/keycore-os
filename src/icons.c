#include "kos.h"
/* Iconos: fuente Font Awesome Free (generada con lv_font_conv, ~pocos KB) sobre una placa con 3 estilos */
static const int GLY[12] = {0xF017,0xF2F2,0xF0EB,0xF249,0xF073,0xF013,0xF53F,0xF11B,0xF009,0xF1B3,0xF0E7,0xF294};
static const uint32_t ICOL[12] = {0x2D7DD2,0xF18F01,0xE0A800,0x2E9E5B,0xE4572E,0x7D8597,0xFF4D8D,0x1FB5A8,0x8338EC,0xE76F51,0x00A86B,0x2F80ED};
const char *gl(int cp) { static char b[4]; b[0] = (char)(0xE0 | (cp >> 12)); b[1] = (char)(0x80 | ((cp >> 6) & 63)); b[2] = (char)(0x80 | (cp & 63)); b[3] = 0; return b; }
lv_obj_t *icon_s(lv_obj_t *p, int id, int st) {
  lv_obj_t *o = lv_obj_create(p); lv_obj_set_size(o, 44, 44); lv_obj_set_style_pad_all(o, 0, 0); lv_obj_set_style_radius(o, 10, 0);
  lv_obj_clear_flag(o, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE); lv_color_t c = lv_color_hex(ICOL[id]);
  if (st == 0) { lv_obj_set_style_bg_color(o, lv_color_mix(lv_color_white(), c, 70), 0); lv_obj_set_style_bg_grad_color(o, lv_color_mix(lv_color_black(), c, 80), 0);
    lv_obj_set_style_bg_grad_dir(o, LV_GRAD_DIR_VER, 0); lv_obj_set_style_border_width(o, 1, 0); lv_obj_set_style_border_color(o, lv_color_mix(lv_color_white(), c, 120), 0);
    lv_obj_set_style_shadow_width(o, 8, 0); lv_obj_set_style_shadow_color(o, lv_color_black(), 0); lv_obj_set_style_shadow_opa(o, LV_OPA_50, 0); lv_obj_set_style_shadow_ofs_y(o, 2, 0); }
  else if (st == 1) { lv_obj_set_style_bg_color(o, PANEL, 0); lv_obj_set_style_border_width(o, 2, 0); lv_obj_set_style_border_color(o, ACC, 0); }
  else { lv_obj_set_style_bg_color(o, c, 0); lv_obj_set_style_border_width(o, 0, 0); }
  lv_obj_t *g = mk_label(o, &kic32, st == 1 ? ACC : st == 2 ? lv_color_hex(0x10141A) : FG); lv_label_set_text(g, gl(GLY[id])); lv_obj_center(g); return o; }
lv_obj_t *icon(lv_obj_t *p, int id) { return icon_s(p, id, sv.ist); }
