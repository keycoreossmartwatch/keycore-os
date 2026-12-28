#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>
#include <sys/time.h>
#include "esp_log.h"
#include "esp_system.h"
#include "esp_heap_caps.h"
#include "esp_idf_version.h"
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_mac.h"
#include "esp_psram.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "host/ble_hs.h"
#include "host/util/util.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"
#include "hal.h"
#include "hal_esp32s3.h"
#include "board.h"
#if __has_include("build_epoch.h")
#include "build_epoch.h"
#endif
#ifndef KOS_BUILD_EPOCH
#define KOS_BUILD_EPOCH 1767225600L
#endif

static const char *TAG = "hal";
static bool s_ledc_ready = false;
void ble_store_config_init(void);

__attribute__((weak)) int  board_battery_pct(void) { return 100; }
__attribute__((weak)) bool board_is_charging(void) { return false; }
__attribute__((weak)) void board_beep(void)        { }

/* ---------- hora: sin RTC, se restaura de NVS o de la hora de compilación (UTC) ---------- */
static void tsave_cb(void *a)
{
    (void)a;
    nvs_handle_t h;
    if (nvs_open("kos", NVS_READWRITE, &h) != ESP_OK) return;
    nvs_set_i64(h, "t", (int64_t)time(NULL));
    nvs_commit(h);
    nvs_close(h);
}
static void time_restore(void)
{
    time_t base = (time_t)KOS_BUILD_EPOCH;
    int64_t s = 0;
    nvs_handle_t h;
    if (nvs_open("kos", NVS_READONLY, &h) == ESP_OK) { nvs_get_i64(h, "t", &s); nvs_close(h); }
    if ((time_t)s > base) base = (time_t)s;
    struct timeval tv;
    gettimeofday(&tv, NULL);
    if (tv.tv_sec < base) { tv.tv_sec = base; tv.tv_usec = 0; settimeofday(&tv, NULL); }
    const esp_timer_create_args_t ta = { .callback = tsave_cb, .name = "tsave" };
    esp_timer_handle_t th;
    if (esp_timer_create(&ta, &th) == ESP_OK) esp_timer_start_periodic(th, 600ULL * 1000000ULL);
}

void hal_esp32_init(void)
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        e = nvs_flash_init();
    }
    ESP_ERROR_CHECK(e);
    time_restore();
}

void hal_localtime_old(const char *tz, hal_time_t *t)
{
    static char last_tz[64] = "";
    if (tz && *tz && strcmp(tz, last_tz) != 0) {
        setenv("TZ", tz, 1);
        tzset();
        strncpy(last_tz, tz, sizeof(last_tz) - 1);
    }
    time_t now = time(NULL);
    struct tm tm;
    localtime_r(&now, &tm);
    t->y  = tm.tm_year + 1900;
    t->mo = tm.tm_mon + 1;
    t->d  = tm.tm_mday;
    t->h  = tm.tm_hour;
    t->mi = tm.tm_min;
    t->s  = tm.tm_sec;
}

void hal_set_brightness(int pct)
{
    if (BOARD_PIN_BL < 0) return;
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    if (!s_ledc_ready) {
        ledc_timer_config_t tc = {
            .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_8_BIT,
            .timer_num = LEDC_TIMER_0, .freq_hz = 5000, .clk_cfg = LEDC_AUTO_CLK,
        };
        ESP_ERROR_CHECK(ledc_timer_config(&tc));
        ledc_channel_config_t cc = {
            .gpio_num = BOARD_PIN_BL, .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = LEDC_CHANNEL_0, .timer_sel = LEDC_TIMER_0, .duty = 0, .hpoint = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&cc));
        s_ledc_ready = true;
    }
    uint32_t duty = (uint32_t)pct * 255 / 100;
    if (!BOARD_BL_ACTIVE) duty = 255 - duty;
    ledc_set_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, LEDC_CHANNEL_0);
}

int  hal_battery(void)  { return board_battery_pct(); }
bool hal_charging(void) { return board_is_charging(); }

/* Datos leídos del chip en el momento. Todo local, sin red. */
void hal_sysinfo(char *out, int n)
{
    esp_chip_info_t ci;
    esp_chip_info(&ci);
    uint32_t fl = 0;
    esp_flash_get_size(NULL, &fl);
    uint8_t m[6] = {0};
    esp_read_mac(m, ESP_MAC_WIFI_STA);
    snprintf(out, n,
             "%s\n%s v%d.%d %dx %uMHz\nFlash %uMB  PSRAM %uMB\n%s%s\nMAC %02x:%02x:%02x:%02x:%02x:%02x\nIDF %s\nRAM libre %uKB  PSRAM %uKB",
             BOARD_NAME,
             ci.model == CHIP_ESP32S3 ? "ESP32-S3" : "ESP32",
             ci.revision / 100, ci.revision % 100, ci.cores,
             (unsigned)esp_rom_get_cpu_ticks_per_us(),
             (unsigned)(fl / (1024 * 1024)),
             (unsigned)(esp_psram_get_size() / (1024 * 1024)),
             (ci.features & CHIP_FEATURE_WIFI_BGN) ? "WiFi " : "",
             (ci.features & CHIP_FEATURE_BLE) ? "BLE" : "",
             m[0], m[1], m[2], m[3], m[4], m[5],
             esp_get_idf_version(),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) / 1024),
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_SPIRAM) / 1024));
}

void hal_save(const void *d, int n)
{
    nvs_handle_t h;
    if (nvs_open("kos", NVS_READWRITE, &h) != ESP_OK) return;
    if (nvs_set_blob(h, "cfg", d, n) == ESP_OK) nvs_commit(h);
    nvs_close(h);
}
int hal_load(void *d, int n)
{
    nvs_handle_t h;
    if (nvs_open("kos", NVS_READONLY, &h) != ESP_OK) return 0;
    size_t len = n;
    esp_err_t e = nvs_get_blob(h, "cfg", d, &len);
    nvs_close(h);
    return (e == ESP_OK) ? (int)len : 0;
}
void hal_beep(void) { board_beep(); }

/* ======================= BLE (NimBLE, central) ======================= */
#define MAXD 24
#define MAXC 3
typedef struct { hal_ble_dev_t d; uint8_t type; } bdev_t;
typedef struct { bool used; uint16_t h; char addr[18]; } bconn_t;

static bdev_t   s_dev[MAXD];
static int      s_ndev;
static bconn_t  s_conn[MAXC];
static char     s_link[18], s_pend[18];
static volatile int  s_scan_done = 1, s_pair, s_synced, s_want_scan, s_started, s_enabled;
static volatile bool s_connecting, s_pairing;
static uint8_t  s_own, s_try_type;
static SemaphoreHandle_t s_mu;
#define LOCK()   xSemaphoreTake(s_mu, portMAX_DELAY)
#define UNLOCK() xSemaphoreGive(s_mu)

static int gap_cb(struct ble_gap_event *ev, void *arg);

static void a2s(const ble_addr_t *a, char *o)
{
    snprintf(o, 18, "%02X:%02X:%02X:%02X:%02X:%02X",
             a->val[5], a->val[4], a->val[3], a->val[2], a->val[1], a->val[0]);
}
static bool s2a(const char *s, ble_addr_t *a)
{
    unsigned v[6];
    if (sscanf(s, "%x:%x:%x:%x:%x:%x", &v[5], &v[4], &v[3], &v[2], &v[1], &v[0]) != 6) return false;
    for (int i = 0; i < 6; i++) a->val[i] = (uint8_t)v[i];
    return true;
}
static uint8_t type_of(const char *s, uint8_t dflt)
{
    uint8_t t = dflt;
    LOCK();
    for (int i = 0; i < s_ndev; i++)
        if (!strcasecmp(s_dev[i].d.addr, s)) { t = s_dev[i].type; break; }
    UNLOCK();
    return t;
}
static uint16_t conn_by_addr(const char *s)
{
    uint16_t h = 0xFFFF;
    LOCK();
    for (int i = 0; i < MAXC; i++)
        if (s_conn[i].used && !strcasecmp(s_conn[i].addr, s)) h = s_conn[i].h;
    UNLOCK();
    return h;
}
static bool link_connected(void)
{
    return s_link[0] && conn_by_addr(s_link) != 0xFFFF;
}
static void disc_all(void)
{
    uint16_t hs[MAXC]; int n = 0;
    LOCK();
    for (int i = 0; i < MAXC; i++) if (s_conn[i].used) hs[n++] = s_conn[i].h;
    UNLOCK();
    for (int i = 0; i < n; i++) ble_gap_terminate(hs[i], BLE_ERR_REM_USER_CONN_TERM);
}
static void start_scan(void)
{
    if (!s_synced) return;
    struct ble_gap_disc_params p;
    memset(&p, 0, sizeof p);
    /* KOS_SCAN2 */
    p.filter_duplicates = 0;   /* deja pasar la scan response (aqui viene el nombre) */
    p.passive = 0;
    p.itvl = 0x30;             /* ventana = intervalo: escucha continua */
    p.window = 0x30;
    s_want_scan = 0;
    if (ble_gap_disc(s_own, 10000, &p, gap_cb, NULL) != 0) s_scan_done = 1;
}
/* KOS_NEAR */
static int s_pflip; static char s_paddr[18];
static void do_connect(const char *addr, int pairing)
{
    ble_addr_t a;
    if (!s_synced || s_connecting || !s2a(addr, &a)) {
        if (pairing) { s_pair = 3; s_pairing = false; }
        return;
    }
    a.type = type_of(addr, s_try_type);
    if (pairing && s_pflip) a.type ^= 1;
    if (pairing && addr != s_paddr) { strncpy(s_paddr, addr, 17); s_paddr[17] = 0; }
    ble_gap_disc_cancel();
    s_scan_done = 1;
    if (ble_gap_connect(s_own, &a, 8000, NULL, gap_cb, NULL) == 0) s_connecting = true;
    else if (pairing) { s_pair = 3; s_pairing = false; }
}

/* KOS_CTS */
static int cts_cb(uint16_t ch, const struct ble_gatt_error *er, struct ble_gatt_attr *at, void *arg)
{
    (void)ch; (void)arg;
    if (er->status == BLE_HS_EDONE) return 0;
    if (er->status == 0 && at && at->om) {
        uint8_t b[10]; int n = OS_MBUF_PKTLEN(at->om); if (n > 10) n = 10;
        if (n >= 7 && os_mbuf_copydata(at->om, 0, n, b) == 0)
            ESP_LOGI(TAG, "CTS hora telefono: %04d-%02d-%02d %02d:%02d:%02d", b[0] | (b[1] << 8), b[2], b[3], b[4], b[5], b[6]);
    } else ESP_LOGW(TAG, "CTS no disponible (status %d)", er->status);
    return 0;
}
static int gap_cb(struct ble_gap_event *ev, void *arg)
{
    (void)arg;
    struct ble_gap_conn_desc d;
    char as[18];
    switch (ev->type) {
    case BLE_GAP_EVENT_DISC: {
        struct ble_hs_adv_fields f;
        memset(&f, 0, sizeof f);
        ble_hs_adv_parse_fields(&f, ev->disc.data, ev->disc.length_data);
        a2s(&ev->disc.addr, as);
        LOCK();
        int i;
        for (i = 0; i < s_ndev; i++) if (!strcmp(s_dev[i].d.addr, as)) break;
        if (i == s_ndev) {
            if (s_ndev >= MAXD) { UNLOCK(); return 0; }
            memset(&s_dev[i], 0, sizeof s_dev[i]);
            strcpy(s_dev[i].d.addr, as);
            strcpy(s_dev[i].d.label, as);
            s_dev[i].type = ev->disc.addr.type;
            s_ndev++;
        }
        s_dev[i].d.rssi = ev->disc.rssi;
        if (f.name && f.name_len &&
            (f.name_is_complete || !s_dev[i].d.label[0] ||
             !strcmp(s_dev[i].d.label, s_dev[i].d.addr))) {
            int k = f.name_len > 31 ? 31 : f.name_len;
            memcpy(s_dev[i].d.label, f.name, k);
            s_dev[i].d.label[k] = 0;
        }
        UNLOCK();
        return 0;
    }
    case BLE_GAP_EVENT_DISC_COMPLETE:
        s_scan_done = 1;
        return 0;
    case BLE_GAP_EVENT_CONNECT:
        s_connecting = false;
        if (ev->connect.status == 0) {
            if (ble_gap_conn_find(ev->connect.conn_handle, &d) == 0) {
                a2s(&d.peer_ota_addr, as);
                LOCK();
                for (int i = 0; i < MAXC; i++)
                    if (!s_conn[i].used) {
                        s_conn[i].used = true;
                        s_conn[i].h = ev->connect.conn_handle;
                        strcpy(s_conn[i].addr, as);
                        break;
                    }
                UNLOCK();
            }
            if (s_pairing && ble_gap_security_initiate(ev->connect.conn_handle) != 0) {
                s_pair = 3; s_pairing = false;
            }
        } else {
            if (s_pairing && !s_pend[0] && !s_pflip && s_paddr[0]) { s_pflip = 1; do_connect(s_paddr, 1); return 0; }
            if (s_pairing && !s_pend[0]) { s_pair = 3; s_pairing = false; }
            if (s_pend[0]) {
                char t[18]; strcpy(t, s_pend); s_pend[0] = 0;
                do_connect(t, 1);
            } else if (s_want_scan) start_scan();
        }
        return 0;
    case BLE_GAP_EVENT_DISCONNECT:
        LOCK();
        for (int i = 0; i < MAXC; i++)
            if (s_conn[i].used && s_conn[i].h == ev->disconnect.conn.conn_handle) s_conn[i].used = false;
        UNLOCK();
        if (s_pairing) { s_pair = 3; s_pairing = false; }
        return 0;
    case BLE_GAP_EVENT_ENC_CHANGE:
        if (s_pairing) {
            s_pairing = false;
            if (ev->enc_change.status == 0) {
                s_pair = 2;
                ble_gattc_read_by_uuid(ev->enc_change.conn_handle, 1, 0xFFFF, BLE_UUID16_DECLARE(0x2A2B), cts_cb, NULL);
                LOCK();
                for (int i = 0; i < MAXC; i++)
                    if (s_conn[i].used && s_conn[i].h == ev->enc_change.conn_handle) {
                        strcpy(s_link, s_conn[i].addr);
                        break;
                    }
                UNLOCK();
            } else {
                s_pair = 3;
            }
        }
        return 0;
    case BLE_GAP_EVENT_REPEAT_PAIRING:
        if (ble_gap_conn_find(ev->repeat_pairing.conn_handle, &d) == 0)
            ble_store_util_delete_peer(&d.peer_id_addr);
        return BLE_GAP_REPEAT_PAIRING_RETRY;
    default:
        return 0;
    }
}

static void on_sync(void)
{
    ble_hs_util_ensure_addr(0);
    ble_hs_id_infer_auto(0, &s_own);
    s_synced = 1;
    ESP_LOGI(TAG, "BLE listo");
    if (s_pend[0]) {
        char t[18]; strcpy(t, s_pend); s_pend[0] = 0;
        do_connect(t, 1);
    } else if (s_want_scan) start_scan();
}
static void on_reset(int r) { (void)r; s_synced = 0; }
static void host_task(void *p) { (void)p; nimble_port_run(); nimble_port_freertos_deinit(); }

static void retry_cb(void *a)
{
    (void)a;
    if (!s_enabled || !s_synced || !s_link[0] || s_connecting || s_pairing || !s_scan_done) return;
    if (link_connected()) return;
    s_try_type ^= 1;
    do_connect(s_link, 0);
}

static void ble_ensure(void)
{
    s_enabled = 1;
    if (s_started) return;
    s_mu = xSemaphoreCreateMutex();
    if (nimble_port_init() != ESP_OK) { ESP_LOGE(TAG, "nimble_port_init fallo"); return; }
    ble_hs_cfg.reset_cb = on_reset;
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_hs_cfg.sm_io_cap = BLE_HS_IO_NO_INPUT_OUTPUT;
    ble_hs_cfg.sm_bonding = 1;
    ble_hs_cfg.sm_mitm = 0;
    ble_hs_cfg.sm_sc = 1;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    ble_svc_gap_device_name_set("Keycore 1.5");
    ble_store_config_init();
    const esp_timer_create_args_t ta = { .callback = retry_cb, .name = "blretry" };
    esp_timer_handle_t th;
    if (esp_timer_create(&ta, &th) == ESP_OK) esp_timer_start_periodic(th, 5000000);
    nimble_port_freertos_init(host_task);
    s_started = 1;
}

int  hal_ble_available(void) { return 1; }

void hal_ble_enable(int on)
{
    if (on) { ble_ensure(); return; }
    s_enabled = 0;
    if (!s_started) return;
    s_want_scan = 0;
    ble_gap_disc_cancel();
    s_scan_done = 1;
    disc_all();
}

void hal_ble_scan_start(void)
{
    ble_ensure();
    if (!s_started) return;
    if (!s_pairing) s_pair = 0;
    bool active = !s_scan_done;
    LOCK(); s_ndev = 0; UNLOCK();
    if (active) return;
    s_scan_done = 0;
    s_want_scan = 1;
    if (!s_synced) return;
    if (s_connecting) { ble_gap_conn_cancel(); return; }
    start_scan();
}

static int hal_ble_scan_poll_raw(hal_ble_dev_t *d, int max, int *done)
{
    if (!s_started) { if (done) *done = 1; return 0; }
    LOCK();
    int n = s_ndev < max ? s_ndev : max;
    for (int i = 0; i < n; i++) d[i] = s_dev[i].d;
    UNLOCK();
    if (done) *done = s_scan_done;
    return n;
}

void hal_ble_pair(const char *addr)
{
    if (!addr || !*addr) return;
    ble_ensure();
    if (!s_started) return;
    s_pflip = 0;
    s_pair = 1;
    s_pairing = true;
    uint16_t h = conn_by_addr(addr);
    if (h != 0xFFFF) {
        if (ble_gap_security_initiate(h) != 0) { s_pair = 3; s_pairing = false; }
        return;
    }
    if (!s_synced) { strncpy(s_pend, addr, 17); s_pend[17] = 0; return; }
    if (s_connecting) { strncpy(s_pend, addr, 17); s_pend[17] = 0; ble_gap_conn_cancel(); return; }
    do_connect(addr, 1);
}
int hal_ble_pair_poll(void) { return s_pair; }

void hal_ble_shutdown(void) { hal_ble_enable(0); }

void hal_ble_link(const char *addr)
{
    ble_ensure();
    if (!s_started) return;
    strncpy(s_link, addr ? addr : "", 17);
    s_link[17] = 0;
    if (!s_link[0]) { disc_all(); return; }
    if (!link_connected()) retry_cb(NULL);
}
int hal_ble_link_state(void) { return s_started && link_connected() ? 1 : 0; }

void hal_ble_forget(const char *addr)
{
    if (!addr || !*addr || !s_started) return;
    uint16_t h = conn_by_addr(addr);
    if (h != 0xFFFF) ble_gap_terminate(h, BLE_ERR_REM_USER_CONN_TERM);
    ble_addr_t a;
    if (s2a(addr, &a)) {
        for (uint8_t t = 0; t < 2; t++) { a.type = t; ble_store_util_delete_peer(&a); }
    }
    if (!strcasecmp(s_link, addr)) s_link[0] = 0;
}

static int hal_ble_conn_poll_raw(hal_ble_dev_t *d, int max)
{
    if (!s_started) return 0;
    int n = 0;
    LOCK();
    for (int i = 0; i < MAXC && n < max; i++) {
        if (!s_conn[i].used) continue;
        memset(&d[n], 0, sizeof d[n]);
        strcpy(d[n].addr, s_conn[i].addr);
        strcpy(d[n].label, s_conn[i].addr);
        for (int k = 0; k < s_ndev; k++)
            if (!strcasecmp(s_dev[k].d.addr, s_conn[i].addr)) { strcpy(d[n].label, s_dev[k].d.label); break; }
        n++;
    }
    UNLOCK();
    return n;
}
/* KOS_TIME_V2 */
#include <time.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "nvs.h"
#include "build_epoch.h"

#define Z_CET "CET-1CEST,M3.5.0,M10.5.0/3"
#define Z_EET "EET-2EEST,M3.5.0/3,M10.5.0/4"
#define Z_WET "WET0WEST,M3.5.0/1,M10.5.0"
#define Z_GMT "GMT0BST,M3.5.0/1,M10.5.0"
#define Z_EST "EST5EDT,M3.2.0,M11.1.0"
#define Z_CST "CST6CDT,M3.2.0,M11.1.0"
#define Z_MST "MST7MDT,M3.2.0,M11.1.0"
#define Z_PST "PST8PDT,M3.2.0,M11.1.0"
#define Z_AET "AEST-10AEDT,M10.1.0,M4.1.0/3"
typedef struct { const char *n, *p; } kt_zone_t;
static const kt_zone_t KT[] = {
  {"madrid",Z_CET},{"paris",Z_CET},{"berlin",Z_CET},{"rome",Z_CET},{"amsterdam",Z_CET},{"brussels",Z_CET},
  {"vienna",Z_CET},{"zurich",Z_CET},{"stockholm",Z_CET},{"oslo",Z_CET},{"copenhagen",Z_CET},{"prague",Z_CET},
  {"warsaw",Z_CET},{"budapest",Z_CET},{"belgrade",Z_CET},{"zagreb",Z_CET},{"luxembourg",Z_CET},{"malta",Z_CET},
  {"monaco",Z_CET},{"canary",Z_WET},{"london",Z_GMT},{"dublin",Z_GMT},{"lisbon",Z_WET},{"reykjavik","GMT0"},
  {"athens",Z_EET},{"helsinki",Z_EET},{"kiev",Z_EET},{"kyiv",Z_EET},{"bucharest",Z_EET},{"sofia",Z_EET},
  {"riga",Z_EET},{"tallinn",Z_EET},{"vilnius",Z_EET},{"istanbul","TRT-3"},{"moscow","MSK-3"},{"minsk","MSK-3"},
  {"new_york",Z_EST},{"toronto",Z_EST},{"detroit",Z_EST},{"montreal",Z_EST},{"chicago",Z_CST},{"winnipeg",Z_CST},
  {"denver",Z_MST},{"edmonton",Z_MST},{"phoenix","MST7"},{"los_angeles",Z_PST},{"vancouver",Z_PST},{"tijuana",Z_PST},
  {"anchorage","AKST9AKDT,M3.2.0,M11.1.0"},{"honolulu","HST10"},{"halifax","AST4ADT,M3.2.0,M11.1.0"},
  {"mexico_city","CST6"},{"monterrey","CST6"},{"guadalajara","CST6"},{"guatemala","CST6"},{"costa_rica","CST6"},
  {"el_salvador","CST6"},{"tegucigalpa","CST6"},{"managua","CST6"},{"panama","EST5"},{"havana","CST5CDT,M3.2.0/0,M11.1.0/1"},
  {"jamaica","EST5"},{"santo_domingo","AST4"},{"puerto_rico","AST4"},{"bogota","COT5"},{"lima","PET5"},
  {"guayaquil","ECT5"},{"caracas","VET4"},{"la_paz","BOT4"},{"manaus","AMT4"},
  {"santiago","CLT4CLST,M9.1.6/24,M4.1.6/24"},{"punta_arenas","CLT3"},{"asuncion","PYT3"},
  {"buenos_aires","ART3"},{"cordoba","ART3"},{"mendoza","ART3"},{"ushuaia","ART3"},{"salta","ART3"},
  {"montevideo","UYT3"},{"sao_paulo","BRT3"},{"brasilia","BRT3"},{"rio_de_janeiro","BRT3"},{"fortaleza","BRT3"},
  {"recife","BRT3"},{"bahia","BRT3"},{"belem","BRT3"},{"cayenne","GFT3"},{"paramaribo","SRT3"},
  {"tokyo","JST-9"},{"seoul","KST-9"},{"shanghai","CST-8"},{"beijing","CST-8"},{"taipei","CST-8"},
  {"hong_kong","HKT-8"},{"macau","CST-8"},{"singapore","SGT-8"},{"kuala_lumpur","MYT-8"},{"manila","PST-8"},
  {"jakarta","WIB-7"},{"bangkok","ICT-7"},{"ho_chi_minh","ICT-7"},{"saigon","ICT-7"},{"hanoi","ICT-7"},
  {"kolkata","IST-5:30"},{"calcutta","IST-5:30"},{"mumbai","IST-5:30"},{"delhi","IST-5:30"},{"karachi","PKT-5"},
  {"dhaka","BST-6"},{"kathmandu","NPT-5:45"},{"tashkent","UZT-5"},{"almaty","ALMT-5"},{"dubai","GST-4"},
  {"riyadh","AST-3"},{"baghdad","AST-3"},{"kuwait","AST-3"},{"qatar","AST-3"},{"tehran","IRST-3:30"},
  {"jerusalem","IST-2IDT,M3.4.4/26,M10.5.0"},{"beirut","EET-2EEST,M3.5.0/0,M10.5.0/0"},
  {"sydney",Z_AET},{"melbourne",Z_AET},{"canberra",Z_AET},{"hobart",Z_AET},{"brisbane","AEST-10"},
  {"perth","AWST-8"},{"adelaide","ACST-9:30ACDT,M10.1.0,M4.1.0/3"},{"darwin","ACST-9:30"},
  {"auckland","NZST-12NZDT,M9.5.0,M4.1.0/3"},{"fiji","FJT-12"},
  {"cairo","EET-2EEST,M4.5.5/0,M10.5.4/24"},{"johannesburg","SAST-2"},{"lagos","WAT-1"},{"nairobi","EAT-3"},
  {"casablanca","WET0"},{"algiers","CET-1"},{"tunis","CET-1"},{"accra","GMT0"},{"addis_ababa","EAT-3"},
  {"utc","UTC0"},{"gmt","UTC0"},{"universal","UTC0"},
};

/* KOS_RTC: reloj con pila (PCF8563 0x51 o DS3231 0x68) por I2C; sin el, todo sigue igual */
#include "driver/i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#ifndef KOS_RTC_PORT
#define KOS_RTC_PORT I2C_NUM_0
#endif
static int kr_type, kr_probed, kt_rtc_ok;
static int kr_bcd(int v) { return (v >> 4) * 10 + (v & 15); }
static int kr_enc(int v) { return ((v / 10) << 4) | (v % 10); }
static int64_t kr_days(int y, int m, int d) {
  y -= m <= 2; int64_t era = (y >= 0 ? y : y - 399) / 400; int yoe = (int)(y - era * 400);
  int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468; }
static void kr_civil(int64_t z, int *y, int *m, int *d) {
  z += 719468; int64_t era = (z >= 0 ? z : z - 146096) / 146097; int doe = (int)(z - era * 146097);
  int yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; int64_t yy = yoe + era * 400;
  int doy = doe - (365 * yoe + yoe / 4 - yoe / 100); int mp = (5 * doy + 2) / 153;
  *d = doy - (153 * mp + 2) / 5 + 1; *m = mp + (mp < 10 ? 3 : -9); *y = (int)(yy + (*m <= 2)); }
static int kr_rd(int addr, int reg, uint8_t *b, int n) {
  uint8_t r = (uint8_t)reg;
  return i2c_master_write_read_device(KOS_RTC_PORT, (uint8_t)addr, &r, 1, b, n, pdMS_TO_TICKS(30)) == ESP_OK; }
static int kr_wr(int addr, int reg, const uint8_t *b, int n) {
  uint8_t t[9]; if (n > 8) return 0; t[0] = (uint8_t)reg; memcpy(t + 1, b, n);
  return i2c_master_write_to_device(KOS_RTC_PORT, (uint8_t)addr, t, n + 1, pdMS_TO_TICKS(30)) == ESP_OK; }
static void kr_probe(void) {
  if (kr_probed) return; kr_probed = 1; uint8_t b[7];
  if (kr_rd(0x51, 0x02, b, 7)) kr_type = 1; else if (kr_rd(0x68, 0x00, b, 7)) kr_type = 2;
  ESP_LOGI("hal", "RTC externo: %s", kr_type == 1 ? "PCF8563" : kr_type == 2 ? "DS3231" : "ninguno"); }
static int kr_read(int64_t *ep) {
  uint8_t b[7]; int y, mo, d, h, mi, s;
  if (kr_type == 1) {
    if (!kr_rd(0x51, 0x02, b, 7) || (b[0] & 0x80)) return 0;
    s = kr_bcd(b[0] & 0x7F); mi = kr_bcd(b[1] & 0x7F); h = kr_bcd(b[2] & 0x3F); d = kr_bcd(b[3] & 0x3F); mo = kr_bcd(b[5] & 0x1F); y = 2000 + kr_bcd(b[6]);
  } else if (kr_type == 2) {
    uint8_t st;
    if (!kr_rd(0x68, 0x0F, &st, 1) || (st & 0x80) || !kr_rd(0x68, 0x00, b, 7) || (b[2] & 0x40)) return 0;
    s = kr_bcd(b[0] & 0x7F); mi = kr_bcd(b[1] & 0x7F); h = kr_bcd(b[2] & 0x3F); d = kr_bcd(b[4] & 0x3F); mo = kr_bcd(b[5] & 0x1F); y = 2000 + kr_bcd(b[6]);
  } else return 0;
  if (s > 59 || mi > 59 || h > 23 || d < 1 || d > 31 || mo < 1 || mo > 12) return 0;
  *ep = kr_days(y, mo, d) * 86400 + h * 3600 + mi * 60 + s; return 1; }
static int kr_write(int64_t ep) {
  if (!kr_type || ep < 0) return 0;
  int64_t dd = ep / 86400; int sec = (int)(ep - dd * 86400); int y, mo, d; kr_civil(dd, &y, &mo, &d);
  if (y < 2000 || y > 2099) return 0;
  int wd = (int)((dd + 4) % 7);
  uint8_t b[7] = {(uint8_t)kr_enc(sec % 60), (uint8_t)kr_enc(sec / 60 % 60), (uint8_t)kr_enc(sec / 3600), (uint8_t)kr_enc(d), (uint8_t)wd, (uint8_t)kr_enc(mo), (uint8_t)kr_enc(y - 2000)};
  if (kr_type == 1) { uint8_t z = 0; kr_wr(0x51, 0x00, &z, 1); return kr_wr(0x51, 0x02, b, 7); }
  uint8_t c[7] = {b[0], b[1], b[2], (uint8_t)(wd + 1), b[3], b[5], b[6]}; uint8_t z = 0;
  if (!kr_wr(0x68, 0x00, c, 7)) return 0;
  return kr_wr(0x68, 0x0F, &z, 1); }
static void kos_rtc_sync(void) {
  int64_t e; if (!kr_type || !kr_read(&e)) return;
  struct timeval tv; gettimeofday(&tv, NULL);
  int64_t df = (int64_t)tv.tv_sec - e; if (df < 0) df = -df;
  if (df >= 2) { tv.tv_sec = (time_t)e; tv.tv_usec = 0; settimeofday(&tv, NULL); ESP_LOGI("hal", "RTC: reloj del sistema corregido (%lld s)", (long long)df); } }
static int kt_ready; static int64_t kt_last;
/* KOS_TRIM: ms por dia que el reloj adelanta (+) o atrasa (-); se corrige de a 1 s */
static int32_t kt_cal; static int64_t kt_acc, kt_cal_t;
static void kt_trim(void) {
  int64_t now = esp_timer_get_time();
  if (kt_cal_t == 0) kt_cal_t = now;
  if (kt_cal) {
    const int64_t S1 = 86400000000000LL;
    kt_acc += (now - kt_cal_t) * (int64_t)kt_cal;
    while (kt_acc >= S1) { kt_acc -= S1; struct timeval tv; gettimeofday(&tv, NULL); tv.tv_sec -= 1; settimeofday(&tv, NULL); }
    while (kt_acc <= -S1) { kt_acc += S1; struct timeval tv; gettimeofday(&tv, NULL); tv.tv_sec += 1; settimeofday(&tv, NULL); }
  }
  kt_cal_t = now;
}
static char kt_in[64], kt_cur[64];

static void kt_init(void) {
  kt_ready = 1;
  int64_t want = KOS_BUILD_EPOCH, t = 0, be = 0; int fresh = 1;
  nvs_handle_t h;
  if (nvs_open("kos_t", NVS_READWRITE, &h) == ESP_OK) {
    nvs_get_i64(h, "be", &be); nvs_get_i64(h, "t", &t); { int32_t cc = 0; if (nvs_get_i32(h, "cal", &cc) == ESP_OK) kt_cal = cc; }
    if (be == want) { fresh = 0; if (t > 0) want = t; }
    else { nvs_set_i64(h, "be", want); nvs_set_i64(h, "t", want); nvs_commit(h); }
    nvs_close(h);
  }
  if (fresh || (int64_t)time(NULL) < want) { struct timeval tv = { .tv_sec = (time_t)want, .tv_usec = 0 }; settimeofday(&tv, NULL); }
  kt_last = esp_timer_get_time() / 1000000;
  kr_probe();
  { int64_t e; if (kr_type && kr_read(&e) && e > 1700000000) { struct timeval tv = { .tv_sec = (time_t)e, .tv_usec = 0 }; settimeofday(&tv, NULL); kt_rtc_ok = 1; } }
  ESP_LOGI("hal", "reloj: %s, base=%lld", fresh ? "nuevo flash, hora del PC" : "restaurado", (long long)want);
}

static const char *kt_posix(const char *tz) {
  if (!tz || !*tz) return "UTC0";
  const char *c = strrchr(tz, '/'); c = c ? c + 1 : tz;
  char k[40]; size_t i = 0;
  for (; c[i] && i < sizeof k - 1; i++) { char ch = c[i]; if (ch >= 'A' && ch <= 'Z') ch += 32; if (ch == ' ') ch = '_'; k[i] = ch; }
  k[i] = 0;
  for (size_t j = 0; j < sizeof KT / sizeof *KT; j++) if (!strcmp(KT[j].n, k)) return KT[j].p;
  if (strchr(tz, '/')) { ESP_LOGW("hal", "zona desconocida '%s' -> UTC", tz); return "UTC0"; }
  return tz;
}

void hal_localtime(const char *tz, hal_time_t *t) {
  if (!kt_ready) kt_init();
  if (!tz) tz = "";
  int changed = 0;
  if (strcmp(tz, kt_in)) {
    strncpy(kt_in, tz, sizeof kt_in - 1);
    strncpy(kt_cur, kt_posix(tz), sizeof kt_cur - 1);
    setenv("TZ", kt_cur, 1); tzset(); changed = 1;
  }
  kt_trim();
  time_t n = time(NULL); struct tm l; localtime_r(&n, &l);
  t->y = l.tm_year + 1900; t->mo = l.tm_mon + 1; t->d = l.tm_mday;
  t->h = l.tm_hour; t->mi = l.tm_min; t->s = l.tm_sec;
  if (changed) ESP_LOGI("hal", "hora: tz='%s' posix='%s' -> %04d-%02d-%02d %02d:%02d", kt_in, kt_cur, t->y, t->mo, t->d, t->h, t->mi);
  int64_t up = esp_timer_get_time() / 1000000;
  if (up - kt_last >= 300) {
    kt_last = up; kos_rtc_sync(); nvs_handle_t h;
    if (nvs_open("kos_t", NVS_READWRITE, &h) == ESP_OK) { nvs_set_i64(h, "t", (int64_t)n); nvs_commit(h); nvs_close(h); }
  }
}
/* KOS_BLE_NAMES: nunca mostrar una MAC como nombre */
static int kb_isaddr(const char *s) {
  int n = 0, sep = 0;
  for (; *s; s++, n++) { char c = *s;
    if (c == ':' || c == '-') sep++;
    else if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return 0; }
  return n >= 11 && sep >= 2;
}
int hal_ble_scan_poll(hal_ble_dev_t *d, int max, int *done) {
  int n = hal_ble_scan_poll_raw(d, max, done), k = 0;
  for (int i = 0; i < n; i++) {
    if (!d[i].label[0] || kb_isaddr(d[i].label)) continue;
    if (k != i) d[k] = d[i];
    k++;
  }
  return k;
}
int hal_ble_conn_poll(hal_ble_dev_t *d, int max) {
  int n = hal_ble_conn_poll_raw(d, max);
  for (int i = 0; i < n; i++)
    if (!d[i].label[0] || kb_isaddr(d[i].label)) { strncpy(d[i].label, "Dispositivo BLE", sizeof d[i].label - 1); d[i].label[sizeof d[i].label - 1] = 0; }
  return n;
}

/* KOS_PWR: apagar como un telefono (deep sleep; despierta con BOOT o tocando) */
#include "esp_sleep.h"
#include "driver/gpio.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#ifdef BOARD_PIN_BL
#define KOS_BL_PIN BOARD_PIN_BL
#else
#define KOS_BL_PIN 45
#endif
#ifdef BOARD_BL_ACTIVE
#define KOS_BL_ON BOARD_BL_ACTIVE
#else
#define KOS_BL_ON 1
#endif
#ifndef KOS_WAKE_GPIO
#define KOS_WAKE_GPIO 17
#endif
__attribute__((constructor)) static void kos_wake_release(void) { gpio_hold_dis(KOS_BL_PIN); gpio_deep_sleep_hold_dis(); }
void hal_power_off(void) {
  nvs_handle_t h;
  if (nvs_open("kos_t", NVS_READWRITE, &h) == ESP_OK) { nvs_set_i64(h, "t", (int64_t)time(NULL)); nvs_commit(h); nvs_close(h); }
  gpio_reset_pin(KOS_BL_PIN); gpio_set_direction(KOS_BL_PIN, GPIO_MODE_OUTPUT); gpio_set_level(KOS_BL_PIN, !KOS_BL_ON);
  gpio_hold_en(KOS_BL_PIN); gpio_deep_sleep_hold_en();
  gpio_set_direction(KOS_WAKE_GPIO, GPIO_MODE_INPUT); gpio_set_direction(GPIO_NUM_0, GPIO_MODE_INPUT);
  for (int i = 0; i < 200 && (gpio_get_level(KOS_WAKE_GPIO) == 0 || gpio_get_level(GPIO_NUM_0) == 0); i++) vTaskDelay(pdMS_TO_TICKS(10));
  vTaskDelay(pdMS_TO_TICKS(150));
  esp_err_t r0 = esp_sleep_enable_ext0_wakeup(KOS_WAKE_GPIO, 0);
  esp_err_t r1 = esp_sleep_enable_ext1_wakeup(1ULL << 0, ESP_EXT1_WAKEUP_ANY_LOW);
  ESP_LOGI("hal", "apagando: wake touch=%d boot=%d", (int)r0, (int)r1);
  esp_deep_sleep_start();
}

/* KOS_SETTIME */
void hal_set_time(int h, int mi);
void hal_set_time(int h, int mi)
{
    if (!kt_ready) kt_init();
    time_t n = time(NULL); struct tm l; localtime_r(&n, &l);
    l.tm_hour = h; l.tm_min = mi; l.tm_sec = 0; l.tm_isdst = -1;
    time_t nt = mktime(&l);
    if (nt <= 0) return;
    struct timeval tv = { .tv_sec = nt, .tv_usec = 0 };
    settimeofday(&tv, NULL);
    kt_last = esp_timer_get_time() / 1000000;
    nvs_handle_t nh;
    if (nvs_open("kos_t", NVS_READWRITE, &nh) == ESP_OK) { nvs_set_i64(nh, "t", (int64_t)nt); nvs_commit(nh); nvs_close(nh); }
    if (kr_type) ESP_LOGI("hal", "RTC externo: %s", kr_write((int64_t)nt) ? "hora escrita" : "fallo al escribir");
    ESP_LOGI("hal", "hora fijada a mano: %02d:%02d", h, mi);
}

/* KOS_STORAGE: datos reales del chip + ajuste fino del reloj */
#include "esp_partition.h"
#include "esp_ota_ops.h"
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "nvs_flash.h"
int hal_storage(uint32_t *v, int n);
int hal_get_trim(void);
void hal_set_trim(int ms);
static uint32_t k_rd32(const uint8_t *p) { return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t k_fwsize(const esp_partition_t *p) {
  uint8_t h[24];
  if (esp_partition_read(p, 0, h, 24) != ESP_OK || h[0] != 0xE9) return 0;
  uint32_t pos = 24; int ns = h[1], hash = h[23];
  for (int i = 0; i < ns; i++) {
    uint8_t s[8];
    if (esp_partition_read(p, pos, s, 8) != ESP_OK) return 0;
    pos += 8 + k_rd32(s + 4);
    if (pos > p->size) return 0;
  }
  pos = (pos + 16) & ~15u;
  if (hash) pos += 32;
  return pos;
}
int hal_storage(uint32_t *v, int n) {
  if (n < 12) return 0;
  memset(v, 0, (size_t)n * sizeof *v);
  uint32_t tot = 0; esp_flash_get_physical_size(NULL, &tot); v[0] = tot;
  const esp_partition_t *run = esp_ota_get_running_partition();
  if (run) { v[2] = run->size; v[1] = k_fwsize(run); ESP_LOGI("hal", "firmware: imagen %u bytes (0x%x) en particion de %u", (unsigned)v[1], (unsigned)v[1], (unsigned)v[2]); }
  v[3] = 0x9000; v[11] = 0x9000;
  esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_ANY, ESP_PARTITION_SUBTYPE_ANY, NULL);
  for (; it; it = esp_partition_next(it)) {
    const esp_partition_t *p = esp_partition_get(it);
    v[11] += p->size;
    if (p->type == ESP_PARTITION_TYPE_DATA) {
      if (p->subtype == ESP_PARTITION_SUBTYPE_DATA_NVS) v[5] = p->size;
      if (p->subtype == ESP_PARTITION_SUBTYPE_DATA_NVS || p->subtype == ESP_PARTITION_SUBTYPE_DATA_PHY ||
          p->subtype == ESP_PARTITION_SUBTYPE_DATA_OTA || p->subtype == ESP_PARTITION_SUBTYPE_DATA_NVS_KEYS) v[3] += p->size;
      else v[4] += p->size;
    }
  }
  nvs_stats_t st;
  if (nvs_get_stats(NULL, &st) == ESP_OK) v[6] = (uint32_t)st.used_entries * 32u;
  multi_heap_info_t mi;
  heap_caps_get_info(&mi, MALLOC_CAP_INTERNAL);
  v[7] = (uint32_t)(mi.total_free_bytes + mi.total_allocated_bytes); v[8] = (uint32_t)mi.total_free_bytes;
  heap_caps_get_info(&mi, MALLOC_CAP_SPIRAM);
  v[9] = (uint32_t)(mi.total_free_bytes + mi.total_allocated_bytes); v[10] = (uint32_t)mi.total_free_bytes;
  return 12;
}
int hal_get_trim(void) { if (!kt_ready) kt_init(); return (int)kt_cal; }
void hal_set_trim(int ms) {
  if (!kt_ready) kt_init();
  if (ms > 20000) ms = 20000;
  if (ms < -20000) ms = -20000;
  kt_cal = ms; kt_acc = 0; kt_cal_t = esp_timer_get_time();
  nvs_handle_t h;
  if (nvs_open("kos_t", NVS_READWRITE, &h) == ESP_OK) { nvs_set_i32(h, "cal", (int32_t)ms); nvs_commit(h); nvs_close(h); }
  ESP_LOGI("hal", "ajuste fino: %d ms/dia", ms);
}

/* KOS_COLD: 1 si el arranque fue por corte de energia (la hora guardada puede estar atrasada) */
#include "esp_system.h"
int hal_cold_boot(void);
int hal_cold_boot(void) {
  esp_reset_reason_t r = esp_reset_reason();
  ESP_LOGI("hal", "arranque: motivo %d (1 = corte de energia)", (int)r);
  if (!kt_ready) kt_init(); return !kt_rtc_ok && (r == ESP_RST_POWERON || r == ESP_RST_BROWNOUT);
}
