#pragma once
void ui_init(void); void ui_button(void); void ui_lock(void);
void ui_text(const char *s); void ui_back(void); void ui_dir(int d);
int ui_anykey(void); void ui_scroll(int dy);
int ui_touch(void); void ui_touch_toggle(void);
void ui_charge_demo(void);
