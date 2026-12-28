/* kos_time.inc - reloj sin WiFi ni RTC externo.
 * Fuentes de hora, en orden:
 *  1) Hora del PC al flashear (flash.sh la mete en build_epoch.h).
 *  2) Ultima hora guardada en NVS (cada 60 s).
 *  3) Reloj RTC interno del ESP32 (sobrevive a resets por software).
 *  4) Sincronizacion por BLE (CTS 0x2A2B o caracteristica 0xFFF2).
 * Zonas: reglas POSIX derivadas de la base IANA (tz database). */
#include <time.h>
#include <sys/time.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include <strings.h>
#include <stdint.h>
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "build_epoch.h"

static const char *KZT = "kos-time";

/* ---------- NVS propio (namespace "kos2") ---------- */
static nvs_handle_t kz_nvs;
static int kz_nvs_ok;
static int kz_nvs_open(void)
{
    if (kz_nvs_ok) return 1;
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        e = nvs_flash_init();
    }
    if (e != ESP_OK) return 0;
    kz_nvs_ok = (nvs_open("kos2", NVS_READWRITE, &kz_nvs) == ESP_OK);
    return kz_nvs_ok;
}

/* ---------- Tabla de zonas horarias ---------- */
#define Z_CET "CET-1CEST,M3.5.0,M10.5.0/3"
#define Z_EET "EET-2EEST,M3.5.0/3,M10.5.0/4"
#define Z_WET "WET0WEST,M3.5.0/1,M10.5.0"
#define Z_GB  "GMT0BST,M3.5.0/1,M10.5.0"
#define Z_USE "EST5EDT,M3.2.0,M11.1.0"
#define Z_USC "CST6CDT,M3.2.0,M11.1.0"
#define Z_USM "MST7MDT,M3.2.0,M11.1.0"
#define Z_USP "PST8PDT,M3.2.0,M11.1.0"
#define Z_AU  "AEST-10AEDT,M10.1.0,M4.1.0/3"

static const struct { const char *k; const char *v; } KZ_TZ[] = {
    {"utc","UTC0"},{"gmt","GMT0"},{"universal","UTC0"},{"zulu","UTC0"},
    /* Europa */
    {"madrid",Z_CET},{"ceuta",Z_CET},{"barcelona",Z_CET},{"spain",Z_CET},{"espana",Z_CET},
    {"paris",Z_CET},{"france",Z_CET},{"berlin",Z_CET},{"germany",Z_CET},{"rome",Z_CET},
    {"roma",Z_CET},{"amsterdam",Z_CET},{"brussels",Z_CET},{"vienna",Z_CET},{"zurich",Z_CET},
    {"stockholm",Z_CET},{"oslo",Z_CET},{"copenhagen",Z_CET},{"prague",Z_CET},{"warsaw",Z_CET},
    {"budapest",Z_CET},{"belgrade",Z_CET},{"zagreb",Z_CET},{"luxembourg",Z_CET},{"monaco",Z_CET},
    {"malta",Z_CET},{"andorra",Z_CET},{"ljubljana",Z_CET},{"bratislava",Z_CET},{"sarajevo",Z_CET},
    {"skopje",Z_CET},{"tirane",Z_CET},{"vaduz",Z_CET},{"berne",Z_CET},{"bern",Z_CET},
    {"lisbon",Z_WET},{"lisboa",Z_WET},{"portugal",Z_WET},{"canary",Z_WET},{"madeira",Z_WET},
    {"london",Z_GB},{"dublin",Z_GB},{"uk",Z_GB},{"belfast",Z_GB},
    {"athens",Z_EET},{"helsinki",Z_EET},{"kyiv",Z_EET},{"kiev",Z_EET},{"bucharest",Z_EET},
    {"sofia",Z_EET},{"riga",Z_EET},{"tallinn",Z_EET},{"vilnius",Z_EET},{"chisinau",Z_EET},
    {"istanbul","TRT-3"},{"moscow","MSK-3"},{"minsk","MSK-3"},{"kaliningrad","EET-2"},
    {"samara","SAMT-4"},{"yekaterinburg","YEKT-5"},{"novosibirsk","NOVT-7"},{"vladivostok","VLAT-10"},
    {"reykjavik","GMT0"},
    /* America */
    {"new_york",Z_USE},{"toronto",Z_USE},{"detroit",Z_USE},{"washington",Z_USE},{"miami",Z_USE},
    {"boston",Z_USE},{"atlanta",Z_USE},{"montreal",Z_USE},
    {"chicago",Z_USC},{"winnipeg",Z_USC},{"dallas",Z_USC},{"houston",Z_USC},
    {"denver",Z_USM},{"edmonton",Z_USM},{"phoenix","MST7"},
    {"los_angeles",Z_USP},{"vancouver",Z_USP},{"tijuana",Z_USP},{"seattle",Z_USP},{"san_francisco",Z_USP},
    {"anchorage","AKST9AKDT,M3.2.0,M11.1.0"},{"honolulu","HST10"},
    {"halifax","AST4ADT,M3.2.0,M11.1.0"},{"st_johns","NST3:30NDT,M3.2.0,M11.1.0"},
    {"mexico_city","CST6"},{"mexico","CST6"},{"ciudad_de_mexico","CST6"},{"cdmx","CST6"},
    {"monterrey","CST6"},{"guadalajara","CST6"},{"merida","CST6"},{"cancun","EST5"},
    {"mazatlan","MST7"},{"chihuahua","CST6"},{"hermosillo","MST7"},
    {"guatemala","CST6"},{"costa_rica","CST6"},{"el_salvador","CST6"},{"tegucigalpa","CST6"},
    {"managua","CST6"},{"belize","CST6"},{"panama","EST5"},{"jamaica","EST5"},
    {"havana","CST5CDT,M3.2.0/0,M11.1.0/1"},
    {"bogota","COT5"},{"colombia","COT5"},{"medellin","COT5"},{"lima","PET5"},{"peru","PET5"},
    {"quito","ECT5"},{"guayaquil","ECT5"},{"caracas","VET4"},{"venezuela","VET4"},{"la_paz","BOT4"},
    {"santo_domingo","AST4"},{"puerto_rico","AST4"},{"san_juan","AST4"},
    {"santiago","CLT4CLST,M9.1.6/24,M4.1.6/24"},{"chile","CLT4CLST,M9.1.6/24,M4.1.6/24"},
    {"buenos_aires","ART3"},{"argentina","ART3"},{"cordoba","ART3"},{"montevideo","UYT3"},
    {"asuncion","PYT3"},{"sao_paulo","BRT3"},{"brasilia","BRT3"},{"rio_de_janeiro","BRT3"},
    {"brazil","BRT3"},{"fortaleza","BRT3"},{"manaus","AMT4"},
    /* Asia */
    {"tokyo","JST-9"},{"japan","JST-9"},{"seoul","KST-9"},{"shanghai","CST-8"},{"beijing","CST-8"},
    {"china","CST-8"},{"hong_kong","HKT-8"},{"taipei","CST-8"},{"singapore","SGT-8"},
    {"kuala_lumpur","MYT-8"},{"manila","PST-8"},{"perth","AWST-8"},{"bangkok","ICT-7"},
    {"jakarta","WIB-7"},{"ho_chi_minh","ICT-7"},{"hanoi","ICT-7"},{"makassar","WITA-8"},
    {"jayapura","WIT-9"},{"kolkata","IST-5:30"},{"calcutta","IST-5:30"},{"delhi","IST-5:30"},
    {"mumbai","IST-5:30"},{"india","IST-5:30"},{"colombo","IST-5:30"},{"kathmandu","NPT-5:45"},
    {"dhaka","BDT-6"},{"karachi","PKT-5"},{"tashkent","UZT-5"},{"almaty","ALMT-5"},
    {"kabul","AFT-4:30"},{"yangon","MMT-6:30"},{"dubai","GST-4"},{"abu_dhabi","GST-4"},
    {"muscat","GST-4"},{"baku","AZT-4"},{"yerevan","AMT-4"},{"tbilisi","GET-4"},
    {"tehran","IRST-3:30"},{"riyadh","AST-3"},{"baghdad","AST-3"},{"kuwait","AST-3"},
    {"qatar","AST-3"},{"doha","AST-3"},{"amman","TRT-3"},
    {"jerusalem","IST-2IDT,M3.4.4/26,M10.5.0"},{"tel_aviv","IST-2IDT,M3.4.4/26,M10.5.0"},
    {"beirut","EET-2EEST,M3.5.0/0,M10.5.0/0"},
    /* Oceania */
    {"sydney",Z_AU},{"melbourne",Z_AU},{"canberra",Z_AU},{"hobart",Z_AU},{"brisbane","AEST-10"},
    {"adelaide","ACST-9:30ACDT,M10.1.0,M4.1.0/3"},{"darwin","ACST-9:30"},
    {"auckland","NZST-12NZDT,M9.5.0,M4.1.0/3"},{"wellington","NZST-12NZDT,M9.5.0,M4.1.0/3"},
    {"fiji","FJT-12"},
    /* Africa */
    {"cairo","EET-2EEST,M4.5.5/0,M10.5.4/24"},{"johannesburg","SAST-2"},{"cape_town","SAST-2"},
    {"lagos","WAT-1"},{"nairobi","EAT-3"},{"addis_ababa","EAT-3"},{"casablanca","MAR-1"},
    {"algiers","CET-1"},{"tunis","CET-1"},{"accra","GMT0"},{"dakar","GMT0"},{"abidjan","GMT0"},
    {"khartoum","CAT-2"},{"kinshasa","WAT-1"},{"luanda","WAT-1"},{"maputo","CAT-2"},
    {"harare","CAT-2"},{"dar_es_salaam","EAT-3"},{"kampala","EAT-3"},{"tripoli","EET-2"},
};

/* minusculas, sin acentos comunes, espacios/guiones -> '_' */
static void kz_norm(const char *in, char *out, int n)
{
    int o = 0;
    for (const unsigned char *p = (const unsigned char *)in; *p && o < n - 1; p++) {
        unsigned c = *p;
        if (c == 0xC3 && p[1]) {
            p++;
            switch (*p) {
            case 0xA1: case 0x81: case 0xA3: c = 'a'; break;
            case 0xA9: case 0x89: c = 'e'; break;
            case 0xAD: case 0x8D: c = 'i'; break;
            case 0xB3: case 0x93: case 0xB5: c = 'o'; break;
            case 0xBA: case 0x9A: case 0xBC: c = 'u'; break;
            case 0xB1: case 0x91: c = 'n'; break;
            case 0xA7: case 0x87: c = 'c'; break;
            default: continue;
            }
        } else if (c >= 0x80) {
            continue;
        } else if (c == ' ' || c == '-' || c == '\\') {
            c = '_';
        } else {
            c = (unsigned)tolower((int)c);
        }
        out[o++] = (char)c;
    }
    out[o] = 0;
}

static const char *kz_tz_lookup(const char *key)
{
    for (unsigned i = 0; i < sizeof KZ_TZ / sizeof KZ_TZ[0]; i++)
        if (!strcmp(KZ_TZ[i].k, key)) return KZ_TZ[i].v;
    return NULL;
}

/* "UTC+1", "GMT-5", "+05:30", "+0530"  (signo humano: + = al este de Greenwich) */
static int kz_parse_off(const char *s, char *out, int n)
{
    const char *p = s;
    if (!strncasecmp(p, "UTC", 3) || !strncasecmp(p, "GMT", 3)) p += 3;
    if (*p != '+' && *p != '-') return 0;
    int east = (*p == '+');
    p++;
    if (!isdigit((unsigned char)*p)) return 0;
    int num = 0, cnt = 0, h, m = 0;
    while (isdigit((unsigned char)*p) && cnt < 4) { num = num * 10 + (*p - '0'); p++; cnt++; }
    if (cnt >= 3) { h = num / 100; m = num % 100; } else h = num;
    if (*p == ':') {
        p++; m = 0;
        while (isdigit((unsigned char)*p)) { m = m * 10 + (*p - '0'); p++; }
    }
    while (*p == ' ') p++;
    if (*p) return 0;
    if (h > 14 || m > 59) return 0;
    if (h == 0 && m == 0) { snprintf(out, n, "UTC0"); return 1; }
    /* POSIX invierte el signo */
    if (m) snprintf(out, n, "UTC%s%d:%02d", east ? "-" : "+", h, m);
    else   snprintf(out, n, "UTC%s%d", east ? "-" : "+", h);
    return 1;
}

static const char *kz_tz_resolve(const char *tz)
{
    static char buf[96];
    if (!tz) return "UTC0";
    while (*tz == ' ') tz++;
    if (!*tz) return "UTC0";
    if (!strncasecmp(tz, "etc/gmt", 7) && (tz[7] == '+' || tz[7] == '-')) {
        snprintf(buf, sizeof buf, "GMT%s", tz + 7);   /* ya es signo POSIX */
        return buf;
    }
    if (strchr(tz, ',')) return tz;                    /* regla POSIX completa */
    if (kz_parse_off(tz, buf, sizeof buf)) return buf;

    char key[64];
    kz_norm(tz, key, sizeof key);
    const char *r = kz_tz_lookup(key);
    if (r) return r;
    char *sl = strrchr(key, '/');
    if (sl && (r = kz_tz_lookup(sl + 1))) return r;
    /* "EST5EDT", "JST-9"... ya es POSIX */
    if (!strchr(tz, '/') && strpbrk(tz, "0123456789") && (isalpha((unsigned char)tz[0]) || tz[0] == '<'))
        return tz;
    ESP_LOGW(KZT, "zona '%s' desconocida, uso UTC", tz);
    return "UTC0";
}

/* ---------- Reloj ---------- */
static int      kz_boot_done;
static int64_t  kz_floor = 1704067200LL;   /* 2024-01-01: nunca bajar de aqui */
static int64_t  kz_saved_at;
static char     kz_tz_cur[96];
static int      kz_log_pending;

static void kz_set_epoch(int64_t e)
{
    struct timeval tv;
    tv.tv_sec = (time_t)e;
    tv.tv_usec = 0;
    settimeofday(&tv, NULL);
}

static void kz_time_persist(int force)
{
    int64_t now = (int64_t)time(NULL);
    if (now < kz_floor) return;
    if (!force && now - kz_saved_at < 60) return;
    if (kz_nvs_open()) {
        nvs_set_i64(kz_nvs, "t", now);
        nvs_commit(kz_nvs);
    }
    kz_saved_at = now;
}

static void kz_time_boot(void)
{
    if (kz_boot_done) return;
    kz_boot_done = 1;
    int64_t be = (int64_t)KOS_BUILD_EPOCH, saved = 0, sbe = 0;
    if (kz_nvs_open()) {
        nvs_get_i64(kz_nvs, "t", &saved);
        nvs_get_i64(kz_nvs, "be", &sbe);
    }
    int64_t now = (int64_t)time(NULL);
    int fresh = (sbe != be);                 /* firmware nuevo = hora del PC */
    int64_t target = fresh ? be : (saved > be ? saved : be);
    kz_floor = be < 1704067200LL ? 1704067200LL : be;
    if (fresh || now < target) kz_set_epoch(target);
    if (fresh && kz_nvs_ok) { nvs_set_i64(kz_nvs, "be", be); nvs_commit(kz_nvs); }
    ESP_LOGI(KZT, "reloj: %s build=%lld nvs=%lld rtc=%lld -> %lld",
             fresh ? "FLASH NUEVO (hora del PC)" : "arranque",
             (long long)be, (long long)saved, (long long)now, (long long)time(NULL));
    kz_time_persist(1);
}

void hal_localtime(const char *tz, hal_time_t *t)
{
    kz_time_boot();
    const char *p = kz_tz_resolve(tz);
    if (strcmp(p, kz_tz_cur)) {
        strlcpy(kz_tz_cur, p, sizeof kz_tz_cur);
        setenv("TZ", kz_tz_cur, 1);
        tzset();
        kz_log_pending = 1;
    }
    time_t now = time(NULL);
    if ((int64_t)now < kz_floor) { kz_set_epoch(kz_floor); now = (time_t)kz_floor; }
    struct tm tm;
    localtime_r(&now, &tm);
    t->y  = tm.tm_year + 1900;
    t->mo = tm.tm_mon + 1;
    t->d  = tm.tm_mday;
    t->h  = tm.tm_hour;
    t->mi = tm.tm_min;
    t->s  = tm.tm_sec;
    if (kz_log_pending) {
        kz_log_pending = 0;
        ESP_LOGI(KZT, "hora: tz='%s' posix='%s' -> %04d-%02d-%02d %02d:%02d:%02d",
                 tz ? tz : "(null)", kz_tz_cur, t->y, t->mo, t->d, t->h, t->mi, t->s);
    }
    kz_time_persist(0);
}

/* Poner la hora (epoch UTC) desde BLE u otra fuente */
static int kz_time_set_epoch(int64_t e)
{
    if (e < 1704067200LL || e > 4102444800LL) return 0;
    kz_time_boot();
    kz_set_epoch(e);
    kz_floor = 1704067200LL;
    kz_time_persist(1);
    ESP_LOGI(KZT, "hora sincronizada: %lld", (long long)e);
    return 1;
}

/* Hora local (la del telefono) -> usa la zona elegida en el reloj */
static int kz_time_set_local(int y, int mo, int d, int h, int mi, int s)
{
    if (y < 2024 || y > 2099 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 59)
        return 0;
    struct tm tm;
    memset(&tm, 0, sizeof tm);
    tm.tm_year = y - 1900; tm.tm_mon = mo - 1; tm.tm_mday = d;
    tm.tm_hour = h; tm.tm_min = mi; tm.tm_sec = s; tm.tm_isdst = -1;
    time_t e = mktime(&tm);
    return kz_time_set_epoch((int64_t)e);
}

/* 8 bytes = epoch LE | 4 bytes = epoch u32 | 7 o 10 bytes = formato CTS (hora local) */
static int kz_time_from_bytes(const uint8_t *b, int len)
{
    if (len == 8) {
        int64_t e = 0;
        for (int i = 7; i >= 0; i--) e = (e << 8) | b[i];
        return kz_time_set_epoch(e);
    }
    if (len == 4) {
        uint32_t e = (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16) | ((uint32_t)b[3] << 24);
        return kz_time_set_epoch((int64_t)e);
    }
    if (len == 7 || len == 10)
        return kz_time_set_local(b[0] | (b[1] << 8), b[2], b[3], b[4], b[5], b[6]);
    return 0;
}
