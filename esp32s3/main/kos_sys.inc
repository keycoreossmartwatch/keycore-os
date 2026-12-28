/* kos_sys.inc - "Acerca de" con datos reales del chip. Todo local, sin telemetria. */
#include "esp_chip_info.h"
#include "esp_flash.h"
#include "esp_system.h"
#include "esp_mac.h"
#include "esp_heap_caps.h"
#include "esp_psram.h"
#include "board.h"

void hal_sysinfo(char *out, int n)
{
    esp_chip_info_t ci;
    esp_chip_info(&ci);
    uint32_t fl = 0;
    esp_flash_get_size(NULL, &fl);
    unsigned ps = 0;
#if CONFIG_SPIRAM
    ps = (unsigned)esp_psram_get_size();
#endif
    uint8_t mac[6] = {0};
    esp_efuse_mac_get_default(mac);
    const char *model =
        ci.model == CHIP_ESP32S3 ? "ESP32-S3" :
        ci.model == CHIP_ESP32S2 ? "ESP32-S2" :
        ci.model == CHIP_ESP32C3 ? "ESP32-C3" :
        ci.model == CHIP_ESP32   ? "ESP32"    : "ESP32";
#ifdef BOARD_NAME
    const char *board = BOARD_NAME;
#else
    const char *board = "ESP32";
#endif
    snprintf(out, n,
             "Keycore OS\n"
             "%s\n"
             "%s rev v%d.%d\n"
             "%d nucleos  %d MHz\n"
             "Flash %u MB  PSRAM %u MB\n"
             "%sBLE 5\n"
             "RAM libre %u KB\n"
             "MAC %02x:%02x:%02x:%02x:%02x:%02x\n"
             "ESP-IDF %s",
             board, model, ci.revision / 100, ci.revision % 100,
             ci.cores, CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ,
             (unsigned)(fl >> 20), ps >> 20,
             (ci.features & CHIP_FEATURE_WIFI_BGN) ? "WiFi 2.4G  " : "",
             (unsigned)(heap_caps_get_free_size(MALLOC_CAP_INTERNAL) >> 10),
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5],
             esp_get_idf_version());
}
