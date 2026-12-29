/* PineTime (nRF52832): implementacion del HAL (hal.h).
   Implementado: pantalla ST7789, boton, cargador, bateria (SAADC), reloj, info del chip.
   Simulado por ahora: guardado, vibracion, BLE. Tactil I2C pendiente.
   SIN PROBAR EN HARDWARE. Verificar pines, polaridad del cargador y boton. */
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "hal.h"

#define REG32(a) (*(volatile uint32_t *)(a))

extern volatile uint32_t kos_ticks;

/* GPIO P0 (nRF52832) */
#define GPIO_IN         REG32(0x50000510u)
#define GPIO_OUTSET     REG32(0x50000508u)
#define GPIO_OUTCLR     REG32(0x5000050Cu)
#define GPIO_DIRSET     REG32(0x50000518u)
#define GPIO_PIN_CNF(p) REG32(0x50000700u + 4u * (p))

/* SPIM0 */
#define SPIM0_BASE        0x40003000u
#define SPIM_TASKS_START  REG32(SPIM0_BASE + 0x010u)
#define SPIM_EVENTS_END   REG32(SPIM0_BASE + 0x118u)
#define SPIM_ENABLE       REG32(SPIM0_BASE + 0x500u)
#define SPIM_PSEL_SCK     REG32(SPIM0_BASE + 0x508u)
#define SPIM_PSEL_MOSI    REG32(SPIM0_BASE + 0x50Cu)
#define SPIM_PSEL_MISO    REG32(SPIM0_BASE + 0x510u)
#define SPIM_FREQUENCY    REG32(SPIM0_BASE + 0x524u)
#define SPIM_RXD_MAXCNT   REG32(SPIM0_BASE + 0x538u)
#define SPIM_TXD_PTR      REG32(SPIM0_BASE + 0x544u)
#define SPIM_TXD_MAXCNT   REG32(SPIM0_BASE + 0x548u)
#define SPIM_CONFIG       REG32(SPIM0_BASE + 0x554u)

/* SAADC (bateria) */
#define SAADC_BASE          0x40007000u
#define SAADC_TASKS_START   REG32(SAADC_BASE + 0x000u)
#define SAADC_TASKS_SAMPLE  REG32(SAADC_BASE + 0x004u)
#define SAADC_EVENTS_STARTED REG32(SAADC_BASE + 0x100u)
#define SAADC_EVENTS_END    REG32(SAADC_BASE + 0x104u)
#define SAADC_ENABLE        REG32(SAADC_BASE + 0x500u)
#define SAADC_CH0_PSELP     REG32(SAADC_BASE + 0x510u)
#define SAADC_CH0_CONFIG    REG32(SAADC_BASE + 0x518u)
#define SAADC_RESOLUTION    REG32(SAADC_BASE + 0x5F0u)
#define SAADC_RESULT_PTR    REG32(SAADC_BASE + 0x62Cu)
#define SAADC_RESULT_MAXCNT REG32(SAADC_BASE + 0x630u)

/* Pines: verificar con el esquema de PineTime */
#define PIN_SCK  2
#define PIN_MOSI 3
#define PIN_CS   25
#define PIN_DC   18
#define PIN_RST  26
#define PIN_BL   14
#define PIN_BTN  13
#define PIN_CHG  19
#define LCD_YOFFS 0   /* algunas versiones necesitan otro offset: verificar */

#define FICR(off) REG32(0x10000000u + (off))

static void pin_out(uint32_t p) { GPIO_PIN_CNF(p) = 3u; GPIO_DIRSET = 1u << p; }
static void pin_set(uint32_t p, int v) { if (v) GPIO_OUTSET = 1u << p; else GPIO_OUTCLR = 1u << p; }
static int pin_read(uint32_t p) { return (GPIO_IN >> p) & 1u; }
static void init_inputs(void);

/* Espera aproximada: ajustar si los tiempos no cuadran */
static void delay_ms(uint32_t ms) { for (volatile uint32_t i = 0; i < ms * 4000u; i++); }

/* EasyDMA solo lee RAM: los buffers deben ser static o de pila, no const de flash */
static void spi_tx(uint8_t *p, uint32_t n) {
  if (!n) return;
  SPIM_TXD_PTR = (uint32_t)p;
  SPIM_TXD_MAXCNT = n;
  SPIM_EVENTS_END = 0;
  SPIM_TASKS_START = 1;
  while (!SPIM_EVENTS_END);
}

static void lcd_cmd(uint8_t c, uint8_t *d, uint32_t n) {
  static uint8_t cb;
  cb = c;
  pin_set(PIN_CS, 0);
  pin_set(PIN_DC, 0);
  spi_tx(&cb, 1);
  if (n) { pin_set(PIN_DC, 1); spi_tx(d, n); }
  pin_set(PIN_CS, 1);
}

void lcd_init(void) {
  init_inputs();
  static uint8_t colmod[1] = {0x55};   /* 16 bits por pixel */
  static uint8_t madctl[1] = {0x00};

  pin_out(PIN_SCK); pin_out(PIN_MOSI); pin_out(PIN_CS);
  pin_out(PIN_DC);  pin_out(PIN_RST);  pin_out(PIN_BL);

  SPIM_PSEL_SCK  = PIN_SCK;
  SPIM_PSEL_MOSI = PIN_MOSI;
  SPIM_PSEL_MISO = 0xFFFFFFFFu;        /* MISO desconectado */
  SPIM_FREQUENCY = 0x80000000u;        /* 8 MHz */
  SPIM_CONFIG    = 0;
  SPIM_RXD_MAXCNT = 0;
  SPIM_ENABLE    = 7;

  pin_set(PIN_CS, 1);
  pin_set(PIN_BL, 0);
  pin_set(PIN_RST, 1); delay_ms(10);
  pin_set(PIN_RST, 0); delay_ms(10);
  pin_set(PIN_RST, 1); delay_ms(120);

  lcd_cmd(0x01, NULL, 0); delay_ms(150);   /* SWRESET */
  lcd_cmd(0x11, NULL, 0); delay_ms(120);   /* SLPOUT */
  lcd_cmd(0x3A, colmod, 1);                /* COLMOD */
  lcd_cmd(0x36, madctl, 1);                /* MADCTL */
  lcd_cmd(0x21, NULL, 0);                  /* INVON (verificar) */
  lcd_cmd(0x13, NULL, 0);                  /* NORON */
  lcd_cmd(0x29, NULL, 0);                  /* DISPON */
  pin_set(PIN_BL, 1);
}

void lcd_flush(int x1, int y1, int x2, int y2, void *px, uint32_t bytes) {
  static uint8_t ca[4], ra[4];
  uint16_t ya1 = (uint16_t)(y1 + LCD_YOFFS), ya2 = (uint16_t)(y2 + LCD_YOFFS);
  ca[0] = x1 >> 8; ca[1] = x1; ca[2] = x2 >> 8; ca[3] = x2;
  ra[0] = ya1 >> 8; ra[1] = ya1; ra[2] = ya2 >> 8; ra[3] = ya2;
  lcd_cmd(0x2A, ca, 4);
  lcd_cmd(0x2B, ra, 4);
  lcd_cmd(0x2C, (uint8_t *)px, bytes);     /* RAMWR */
}

/* ---- Entradas: boton y cargador ---- */
static void init_inputs(void) {
  GPIO_PIN_CNF(PIN_BTN) = 1u << 2;   /* entrada, pull-down (boton activo en alto: verificar) */
  GPIO_PIN_CNF(PIN_CHG) = 3u << 2;   /* entrada, pull-up (salida abierta, baja al cargar: verificar) */
}

int hal_button_pressed(void) { return pin_read(PIN_BTN); }

bool hal_charging(void) { return pin_read(PIN_CHG) == 0; }

/* ---- Bateria: SAADC con AIN7 (P0.31), divisor 2:1 ---- */
static int adc_read(void) {
  static uint16_t r;
  uint32_t t;
  r = 0;
  SAADC_ENABLE = 1;
  SAADC_RESOLUTION = 2;                /* 12 bits */
  SAADC_CH0_PSELP = 8;                 /* AIN7 */
  SAADC_CH0_CONFIG = 2u << 16;         /* tiempo de adquisicion 10 us, ganancia 1/6, ref interna 0.6 V */
  SAADC_RESULT_PTR = (uint32_t)&r;
  SAADC_RESULT_MAXCNT = 1;
  SAADC_EVENTS_STARTED = 0;
  SAADC_EVENTS_END = 0;
  SAADC_TASKS_START = 1;
  for (t = 0; t < 100000u && !SAADC_EVENTS_STARTED; t++);
  SAADC_TASKS_SAMPLE = 1;
  for (t = 0; t < 100000u && !SAADC_EVENTS_END; t++);
  SAADC_ENABLE = 0;
  return (int)r;
}

int hal_battery(void) {
  int mv = adc_read() * 7200 / 4096;   /* 3.6 V de escala completa x divisor 2 */
  int pct = (mv - 3000) * 100 / 1200;  /* 3.0 V = 0 %, 4.2 V = 100 % */
  if (pct < 0) pct = 0;
  if (pct > 100) pct = 100;
  return pct;
}

/* ---- Interfaz hal.h ---- */
void hal_localtime(const char *tz, hal_time_t *t) {
  /* Reloj por software: cuenta desde 2026-01-01 00:00 con el temporizador del chip */
  static const unsigned char dm[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
  uint32_t sec = kos_ticks / 1000, days = sec / 86400, r = sec % 86400;
  int y = 2026, mo = 1;
  (void)tz;
  for (;;) {
    int leap = (y % 4 == 0 && (y % 100 != 0 || y % 400 == 0));
    uint32_t n = dm[mo - 1] + (mo == 2 && leap);
    if (days < n) break;
    days -= n;
    if (++mo > 12) { mo = 1; y++; }
  }
  t->y = y; t->mo = mo; t->d = (int)days + 1;
  t->h = (int)(r / 3600); t->mi = (int)(r % 3600 / 60); t->s = (int)(r % 60);
}

void hal_set_brightness(int pct) { pin_set(PIN_BL, pct > 0); }   /* solo encendido/apagado por ahora */

void hal_sysinfo(char *o, int n) {
  /* Lee los registros FICR del chip Nordic (solo lectura) */
  snprintf(o, n, "SoC: nRF%X, 64 MHz\nRAM: %u KB\nFlash: %u KB + 4 MB SPI\nDisplay: 240x240",
           (unsigned)FICR(0x100), (unsigned)FICR(0x10C), (unsigned)FICR(0x110));
}

/* Pendiente: guardado en flash interna o SPI flash externa */
void hal_save(const void *d, int n) { (void)d; (void)n; }
int hal_load(void *d, int n) { (void)d; (void)n; return 0; }

/* Pendiente: vibracion (motor en P0.16) */
void hal_beep(void) {}

/* BLE pendiente (requiere SoftDevice o stack propio) */
int hal_ble_available(void) { return 0; }
void hal_ble_enable(int on) { (void)on; }
void hal_ble_scan_start(void) {}
int hal_ble_scan_poll(hal_ble_dev_t *d, int m, int *done) { (void)d; (void)m; *done = 1; return 0; }
void hal_ble_pair(const char *a) { (void)a; }
int hal_ble_pair_poll(void) { return 0; }
void hal_ble_shutdown(void) {}
void hal_ble_link(const char *a) { (void)a; }
int hal_ble_link_state(void) { return 0; }
void hal_ble_forget(const char *a) { (void)a; }
int hal_ble_conn_poll(hal_ble_dev_t *d, int m) { (void)d; (void)m; return 0; }
