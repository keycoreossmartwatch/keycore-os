#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_heap_caps.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "driver/i2c.h"
#include "esp_lcd_panel_io.h"
#include "lvgl/lvgl.h"
#include "hal.h"
#include "hal_esp32s3.h"
#include "ui.h"
#include "es3c28p.h"
#include "kos_nav.h"

int ui_game_active(void);
static const char *TAG = "main";

#define KOS_W 240
#define KOS_H 240
#define LCD_Y_OFF ((ES3C28P_LCD_H - KOS_H) / 2)
#define LCD_HZ    40000000
#define LCD_INVERT 1
#define LCD_BGR    1
#define TP_SWAP_XY 0
#define TP_FLIP_X  0
#define TP_FLIP_Y  0
#define TP_USE_EVENT 1      /* 0 si el tactil no responde: desactiva el filtro del evento "lift" */
#define TP_DEB_PX  40
#define SWIPE_PX   24
#define BUF_LINES  40
#define BTN_BOOT   GPIO_NUM_0
/* flecha de volver: franja negra bajo la pantalla, centrada */
#define NAV_Y0    (LCD_Y_OFF + KOS_H)
#define NAV_X0    52
#define NAV_X1    188
#define ST_W      64
#define ST_H      40
#define ST_X      ((KOS_W - ST_W) / 2)

static esp_lcd_panel_io_handle_t io;
static lv_disp_drv_t *s_drv;
static lv_color_t *dbuf;
static uint16_t *st_buf;
static volatile bool s_raw, s_nav_req, s_nav_press;

static void tick_cb(void *arg) { (void)arg; lv_tick_inc(2); }

static bool done_cb(esp_lcd_panel_io_handle_t h, esp_lcd_panel_io_event_data_t *e, void *u)
{
    (void)h; (void)e; (void)u;
    if (s_raw) { s_raw = false; return false; }   /* envio propio (franja), no es de LVGL */
    if (s_drv) lv_disp_flush_ready(s_drv);
    return false;
}
static void cmd(uint8_t c, const void *d, size_t n)
{
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_param(io, c, d, n));
}
static void set_win(int x1, int y1, int x2, int y2)
{
    uint8_t c[4] = { x1 >> 8, x1 & 255, x2 >> 8, x2 & 255 };
    uint8_t r[4] = { y1 >> 8, y1 & 255, y2 >> 8, y2 & 255 };
    cmd(0x2A, c, 4);
    cmd(0x2B, r, 4);
}
static void flush_cb(lv_disp_drv_t *d, const lv_area_t *a, lv_color_t *p)
{
    (void)d;
    int n = (a->x2 - a->x1 + 1) * (a->y2 - a->y1 + 1);
    uint16_t *q = (uint16_t *)p;
    for (int i = 0; i < n; i++) q[i] = __builtin_bswap16(q[i]);
    set_win(a->x1, a->y1 + LCD_Y_OFF, a->x2, a->y2 + LCD_Y_OFF);
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(io, 0x2C, p, n * 2));
}
static void lcd_init(void)
{
    gpio_config_t g = { .pin_bit_mask = 1ULL << ES3C28P_LCD_BL, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&g);
    gpio_set_level(ES3C28P_LCD_BL, 0);
    spi_bus_config_t bus = {
        .mosi_io_num = ES3C28P_LCD_MOSI, .miso_io_num = -1,
        .sclk_io_num = ES3C28P_LCD_SCLK, .quadwp_io_num = -1, .quadhd_io_num = -1,
        .max_transfer_sz = KOS_W * BUF_LINES * 2 + 16,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(ES3C28P_LCD_HOST, &bus, SPI_DMA_CH_AUTO));
    esp_lcd_panel_io_spi_config_t ic = {
        .dc_gpio_num = ES3C28P_LCD_DC, .cs_gpio_num = ES3C28P_LCD_CS,
        .pclk_hz = LCD_HZ, .lcd_cmd_bits = 8, .lcd_param_bits = 8,
        .spi_mode = 0, .trans_queue_depth = 10, .on_color_trans_done = done_cb,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)ES3C28P_LCD_HOST, &ic, &io));
    cmd(0x01, NULL, 0); vTaskDelay(pdMS_TO_TICKS(150));
    cmd(0x11, NULL, 0); vTaskDelay(pdMS_TO_TICKS(120));
    uint8_t v = 0x55; cmd(0x3A, &v, 1);
    v = LCD_BGR ? 0x48 : 0x40; cmd(0x36, &v, 1);
    if (LCD_INVERT) cmd(0x21, NULL, 0);
    cmd(0x29, NULL, 0); vTaskDelay(pdMS_TO_TICKS(20));
    dbuf = heap_caps_malloc(KOS_W * BUF_LINES * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    st_buf = heap_caps_malloc(ST_W * ST_H * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    assert(dbuf && st_buf);
    memset(dbuf, 0, KOS_W * BUF_LINES * sizeof(lv_color_t));
    set_win(0, 0, ES3C28P_LCD_W - 1, ES3C28P_LCD_H - 1);
    for (int i = 0; i < ES3C28P_LCD_H / BUF_LINES; i++)
        ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(io, i ? 0x3C : 0x2C, dbuf, KOS_W * BUF_LINES * 2));
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(ES3C28P_LCD_BL, 1);
}

/* ---- flecha de volver dibujada en la franja negra (fuera del area de LVGL) ---- */
static float seg_d(float px, float py, float ax, float ay, float bx, float by)
{
    float vx = bx - ax, vy = by - ay, wx = px - ax, wy = py - ay;
    float t = (wx * vx + wy * vy) / (vx * vx + vy * vy);
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    float dx = wx - t * vx, dy = wy - t * vy;
    return sqrtf(dx * dx + dy * dy);
}
static void strip_draw(bool vis, bool pr, uint32_t rgb)
{
    set_win(ST_X, NAV_Y0, ST_X + ST_W - 1, NAV_Y0 + ST_H - 1);   /* espera envios previos */
    int cr = pr ? 255 : (int)((rgb >> 16) & 255), cg = pr ? 255 : (int)((rgb >> 8) & 255), cb = pr ? 255 : (int)(rgb & 255);
    for (int y = 0; y < ST_H; y++)
        for (int x = 0; x < ST_W; x++) {
            float fx = x + 0.5f, fy = y + 0.5f, cov = 0;
            int bg = 0;
            if (vis) {
                float d = fminf(seg_d(fx, fy, 38, 9, 26, 20), seg_d(fx, fy, 26, 20, 38, 31));
                cov = 2.3f - d; if (cov < 0) cov = 0; if (cov > 1) cov = 1;
                if (pr && hypotf(fx - 32, fy - 20) <= 19.0f) bg = 0x2A;
            }
            int r = bg + (int)((cr - bg) * cov), gg = bg + (int)((cg - bg) * cov), b = bg + (int)((cb - bg) * cov);
            uint16_t px = (uint16_t)(((r & 0xF8) << 8) | ((gg & 0xFC) << 3) | (b >> 3));
            st_buf[y * ST_W + x] = __builtin_bswap16(px);
        }
    s_raw = true;
    ESP_ERROR_CHECK(esp_lcd_panel_io_tx_color(io, 0x2C, st_buf, ST_W * ST_H * 2));
}
static void nav_strip_update(void)
{
    static int shown = -1;
    static uint32_t shown_col;
    bool v = ui_nav_visible(), p = v && s_nav_press;
    uint32_t col = v ? (lv_color_to32(ui_accent()) & 0xFFFFFF) : 0;
    int st = (v ? 1 : 0) | (p ? 2 : 0);
    if (st == shown && (!v || col == shown_col)) return;
    shown = st; shown_col = col;
    strip_draw(v, p, col);
}

/* ---- tactil FT6336 ---- */
static void tp_init(void)
{
    gpio_config_t r = { .pin_bit_mask = 1ULL << ES3C28P_TP_RST, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&r);
    gpio_set_level(ES3C28P_TP_RST, 0); vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level(ES3C28P_TP_RST, 1); vTaskDelay(pdMS_TO_TICKS(150));
    gpio_config_t i = { .pin_bit_mask = 1ULL << ES3C28P_TP_INT, .mode = GPIO_MODE_INPUT, .pull_up_en = 1 };
    gpio_config(&i);
    i2c_config_t c = {
        .mode = I2C_MODE_MASTER, .sda_io_num = ES3C28P_TP_SDA, .scl_io_num = ES3C28P_TP_SCL,
        .sda_pullup_en = 1, .scl_pullup_en = 1, .master.clk_speed = 400000,
    };
    ESP_ERROR_CHECK(i2c_param_config(I2C_NUM_0, &c));
    ESP_ERROR_CHECK(i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0));
}
static bool tp_sample(int *ox, int *oy)
{
    uint8_t reg = 0x02, b[5];
    if (i2c_master_write_read_device(I2C_NUM_0, ES3C28P_TP_ADDR, &reg, 1, b, 5, pdMS_TO_TICKS(20)) != ESP_OK) return false;
    int cnt = b[0] & 0x0f;
    if (cnt < 1 || cnt > 2) return false;
#if TP_USE_EVENT
    int ev = b[1] >> 6;                 /* 0 down, 2 contact; 1 = lift y 3 = nada: se descartan */
    if (ev == 1 || ev == 3) return false;
#endif
    int x = ((b[1] & 0x0f) << 8) | b[2];
    int y = ((b[3] & 0x0f) << 8) | b[4];
    if (x > 400 || y > 400) return false;
#if TP_SWAP_XY
    int t = x; x = y; y = t;
#endif
#if TP_FLIP_X
    x = ES3C28P_LCD_W - 1 - x;
#endif
#if TP_FLIP_Y
    y = ES3C28P_LCD_H - 1 - y;
#endif
    *ox = x; *oy = y;
    return true;
}
/* en un juego, arrastrar el dedo = flechas (0 izq, 1 der, 2 arriba, 3 abajo) */
static void swipe(bool down, int x, int y)
{
    static bool was;
    static int ax, ay;
    if (down && !was) {
        ax = x; ay = y;
    } else if (down && ui_game_active()) {
        int dx = x - ax, dy = y - ay;
        if (abs(dx) >= SWIPE_PX || abs(dy) >= SWIPE_PX) {
            ui_dir(abs(dx) > abs(dy) ? (dx < 0 ? 0 : 1) : (dy < 0 ? 2 : 3));
            ax = x; ay = y;
        }
    }
    was = down;
}
static void tp_read(lv_indev_drv_t *d, lv_indev_data_t *data)
{
    (void)d;
    static int16_t lx, ly, px, py;
    static int hit, miss, owner;          /* owner: 0 nada, 1 pantalla, 2 flecha */
    static bool down;
    int x, y;
    if (tp_sample(&x, &y)) {
        miss = 0;
        if (hit && abs(x - px) <= TP_DEB_PX && abs(y - py) <= TP_DEB_PX) { if (hit < 100) hit++; } else hit = 1;
        px = x; py = y;
        if (hit >= 2) {
            if (!down) {
                down = true;
                owner = (y >= NAV_Y0) ? 2 : (y < LCD_Y_OFF ? 0 : 1);
                ESP_LOGI("touch", "raw %d,%d zona=%s", x, y, owner == 2 ? "flecha" : owner == 1 ? "pantalla" : "ignorada");
            }
            if (owner == 1) {
                int ux = x > KOS_W - 1 ? KOS_W - 1 : x;
                int uy = y - LCD_Y_OFF; if (uy < 0) uy = 0; if (uy > KOS_H - 1) uy = KOS_H - 1;
                lx = ux; ly = uy;
            }
        }
    } else {
        hit = 0;
        if (down && ++miss >= 2) {
            down = false; miss = 0;
            if (owner == 2 && py >= NAV_Y0 && px >= NAV_X0 && px <= NAV_X1) s_nav_req = true;
            owner = 0;
        }
    }
    s_nav_press = down && owner == 2;
    bool ui_down = down && owner == 1;
    swipe(ui_down, lx, ly);
    data->point.x = lx; data->point.y = ly;
    data->state = ui_down ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}
static void log_mem(const char *when)
{
    ESP_LOGI(TAG, "%s: interna libre %u KB, PSRAM libre %u KB", when,
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
}
void app_main(void)
{
    hal_esp32_init();
    log_mem("antes de LVGL");
    lv_init();
    lcd_init();
    tp_init();
    gpio_config_t bb = { .pin_bit_mask = 1ULL << BTN_BOOT, .mode = GPIO_MODE_INPUT, .pull_up_en = 1 };
    gpio_config(&bb);
    static lv_disp_draw_buf_t draw_buf;
    lv_disp_draw_buf_init(&draw_buf, dbuf, NULL, KOS_W * BUF_LINES);
    static lv_disp_drv_t dd;
    lv_disp_drv_init(&dd);
    dd.hor_res = KOS_W;
    dd.ver_res = KOS_H;
    dd.flush_cb = flush_cb;
    dd.draw_buf = &draw_buf;
    s_drv = lv_disp_drv_register(&dd) ? &dd : NULL;
    static lv_indev_drv_t id;
    lv_indev_drv_init(&id);
    id.type = LV_INDEV_TYPE_POINTER;
    id.read_cb = tp_read;
    lv_indev_t *ix = lv_indev_drv_register(&id);
    if (ix && ix->driver && ix->driver->read_timer) lv_timer_set_period(ix->driver->read_timer, 15);
    const esp_timer_create_args_t ta = { .callback = tick_cb, .name = "lvtick" };
    esp_timer_handle_t th;
    ESP_ERROR_CHECK(esp_timer_create(&ta, &th));
    ESP_ERROR_CHECK(esp_timer_start_periodic(th, 2000));
    ESP_LOGI(TAG, "llamando a ui_init()...");
    KOS_BOOT();
    ESP_LOGI(TAG, "ui_init() terminó");
    log_mem("tras ui_init");
    int bl = 1;
    uint32_t bt = 0;
    for (uint32_t n = 1;; n++) {
        uint32_t ms = lv_timer_handler();
        if (s_nav_req) { s_nav_req = false; ESP_LOGI("nav", "volver"); ui_nav_back(); }
        int lvl = gpio_get_level(BTN_BOOT);
        if (!lvl && bl && lv_tick_elaps(bt) > 250) { bt = lv_tick_get(); ESP_LOGI("btn", "BOOT"); ui_button(); }
        bl = lvl;
        nav_strip_update();
        if (ms < 5) ms = 5;
        if (ms > 12) ms = 12;
        vTaskDelay(pdMS_TO_TICKS(ms));
        if (n % 400 == 0) log_mem("en marcha");
    }
}
