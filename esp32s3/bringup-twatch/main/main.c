/* Keycore OS - T-Watch S3 bring-up tool. UNTESTED on real hardware.
   Pins: LilyGoLib variants/lilygo_twatch_s3/pins_arduino.h (MIT).
   AXP2101 registers: XPowersLib (MIT). Panel offset/invert/colour order are GUESSES. */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/i2c.h"
#include "driver/spi_master.h"
#include "esp_lcd_panel_io.h"
#include "esp_heap_caps.h"
#define PMU_SDA 10
#define PMU_SCL 11
#define TP_SDA  39
#define TP_SCL  40
#define TP_INT  16
#define LCD_MOSI 13
#define LCD_SCLK 18
#define LCD_CS   12
#define LCD_DC   38
#define LCD_BL   45
#define PMU_ADDR 0x34
#define TP_ADDR  0x38
#define LINES 20
static esp_lcd_panel_io_handle_t io;
static esp_err_t rd(i2c_port_t p, uint8_t a, uint8_t r, uint8_t *v, int n)
{ return i2c_master_write_read_device(p, a, &r, 1, v, n, pdMS_TO_TICKS(100)); }
static esp_err_t wr(i2c_port_t p, uint8_t a, uint8_t r, uint8_t v)
{ uint8_t b[2] = { r, v }; return i2c_master_write_to_device(p, a, b, 2, pdMS_TO_TICKS(100)); }
static void scan(i2c_port_t p, const char *n)
{
    int c = 0; printf("i2c scan %s:", n);
    for (int a = 1; a < 127; a++) {
        i2c_cmd_handle_t h = i2c_cmd_link_create();
        i2c_master_start(h); i2c_master_write_byte(h, (a << 1) | I2C_MASTER_WRITE, true); i2c_master_stop(h);
        if (i2c_master_cmd_begin(p, h, pdMS_TO_TICKS(20)) == ESP_OK) { printf(" 0x%02x", a); c++; }
        i2c_cmd_link_delete(h);
    }
    printf("  (%d found)\n", c);
}
static void i2c_up(i2c_port_t p, int sda, int scl)
{
    i2c_config_t c = { .mode = I2C_MODE_MASTER, .sda_io_num = sda, .scl_io_num = scl,
        .sda_pullup_en = 1, .scl_pullup_en = 1, .master.clk_speed = 400000 };
    i2c_param_config(p, &c); i2c_driver_install(p, I2C_MODE_MASTER, 0, 0, 0);
}
static void cmd(uint8_t c, const void *d, int n) { esp_lcd_panel_io_tx_param(io, c, d, n); }
static void fill(uint16_t col, uint8_t *buf)
{
    for (int i = 0; i < 240 * LINES; i++) { buf[2 * i] = col >> 8; buf[2 * i + 1] = col & 255; }
    uint8_t x[4] = { 0, 0, 0, 239 };
    cmd(0x2A, x, 4); cmd(0x2B, x, 4);
    for (int i = 0; i < 240 / LINES; i++) esp_lcd_panel_io_tx_color(io, i ? 0x3C : 0x2C, buf, 240 * LINES * 2);
}
void app_main(void)
{
    vTaskDelay(pdMS_TO_TICKS(3000));
    printf("\n=== Keycore T-Watch S3 bring-up (UNTESTED tool) ===\n");
    i2c_up(I2C_NUM_0, PMU_SDA, PMU_SCL);
    i2c_up(I2C_NUM_1, TP_SDA, TP_SCL);
    scan(I2C_NUM_0, "bus A (SDA10 SCL11)");
    uint8_t id = 0, v = 0;
    esp_err_t e = rd(I2C_NUM_0, PMU_ADDR, 0x03, &id, 1);
    printf("AXP2101 reg 0x03 = 0x%02x (err %d, expected 0x4A)\n", id, (int)e);
    bool pmu_ok = (e == ESP_OK && id == 0x4A);
    if (pmu_ok) {
        rd(I2C_NUM_0, PMU_ADDR, 0x93, &v, 1); wr(I2C_NUM_0, PMU_ADDR, 0x93, (v & 0xE0) | 28);   /* ALDO2 3.3 V */
        rd(I2C_NUM_0, PMU_ADDR, 0x94, &v, 1); wr(I2C_NUM_0, PMU_ADDR, 0x94, (v & 0xE0) | 28);   /* ALDO3 3.3 V */
        rd(I2C_NUM_0, PMU_ADDR, 0x90, &v, 1); wr(I2C_NUM_0, PMU_ADDR, 0x90, v | 0x06);          /* enable ALDO2+ALDO3 */
        vTaskDelay(pdMS_TO_TICKS(50));
        uint8_t a = 0, b = 0, c = 0; rd(I2C_NUM_0, PMU_ADDR, 0x90, &a, 1); rd(I2C_NUM_0, PMU_ADDR, 0x93, &b, 1); rd(I2C_NUM_0, PMU_ADDR, 0x94, &c, 1);
        printf("readback: 0x90=0x%02x 0x93=0x%02x 0x94=0x%02x\n", a, b, c);
    } else printf("PMU ID mismatch: NOT writing any PMU register.\n");
    scan(I2C_NUM_0, "bus A after PMU");
    scan(I2C_NUM_1, "bus B (SDA39 SCL40)");
    gpio_config_t g = { .pin_bit_mask = 1ULL << LCD_BL, .mode = GPIO_MODE_OUTPUT };
    gpio_config(&g); gpio_set_level(LCD_BL, 1);
    gpio_config_t ti = { .pin_bit_mask = 1ULL << TP_INT, .mode = GPIO_MODE_INPUT, .pull_up_en = 1 };
    gpio_config(&ti);
    spi_bus_config_t bus = { .mosi_io_num = LCD_MOSI, .miso_io_num = -1, .sclk_io_num = LCD_SCLK,
        .quadwp_io_num = -1, .quadhd_io_num = -1, .max_transfer_sz = 240 * LINES * 2 + 16 };
    spi_bus_initialize(SPI2_HOST, &bus, SPI_DMA_CH_AUTO);
    esp_lcd_panel_io_spi_config_t ic = { .dc_gpio_num = LCD_DC, .cs_gpio_num = LCD_CS, .pclk_hz = 40000000,
        .lcd_cmd_bits = 8, .lcd_param_bits = 8, .spi_mode = 0, .trans_queue_depth = 10 };
    esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)SPI2_HOST, &ic, &io);
    uint8_t *buf = heap_caps_malloc(240 * LINES * 2, MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
    if (!buf) { printf("no DMA memory\n"); return; }
    cmd(0x01, NULL, 0); vTaskDelay(pdMS_TO_TICKS(150));
    cmd(0x11, NULL, 0); vTaskDelay(pdMS_TO_TICKS(120));
    uint8_t m = 0x55; cmd(0x3A, &m, 1);
    m = 0x00; cmd(0x36, &m, 1);          /* GUESS: RGB order, no mirror */
    cmd(0x21, NULL, 0);                  /* GUESS: inversion on */
    cmd(0x29, NULL, 0); vTaskDelay(pdMS_TO_TICKS(20));
    static const uint16_t col[4] = { 0xF800, 0x07E0, 0x001F, 0xFFFF };
    static const char *nm[4] = { "RED", "GREEN", "BLUE", "WHITE" };
    for (int n = 0;; n = (n + 1) & 3) {
        printf("screen should be %s | pmu_ok=%d id=0x%02x\n", nm[n], pmu_ok, id);
        fill(col[n], buf); vTaskDelay(pdMS_TO_TICKS(100));
        for (int k = 0; k < 20; k++) {
            uint8_t t[5];
            if (rd(I2C_NUM_1, TP_ADDR, 0x02, t, 5) == ESP_OK && (t[0] & 15) > 0)
                printf("touch n=%d x=%d y=%d\n", t[0] & 15, ((t[1] & 15) << 8) | t[2], ((t[3] & 15) << 8) | t[4]);
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}
