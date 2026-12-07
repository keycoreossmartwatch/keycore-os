#pragma once
#include <stdbool.h>
typedef struct { int y, mo, d, h, mi, s; } hal_time_t;
typedef struct { char label[32]; char addr[18]; int rssi; } hal_ble_dev_t;
void hal_localtime(const char *tz, hal_time_t *t);
void hal_set_brightness(int pct);
int  hal_battery(void);
bool hal_charging(void);
void hal_sysinfo(char *out, int n);
void hal_save(const void *d, int n);
int  hal_load(void *d, int n);
void hal_beep(void);
int  hal_ble_available(void);
void hal_ble_enable(int on);
void hal_ble_scan_start(void);
int  hal_ble_scan_poll(hal_ble_dev_t *d, int max, int *done);
void hal_ble_pair(const char *addr);
int  hal_ble_pair_poll(void);   /* 0 nada, 1 pendiente, 2 ok, 3 fallo */
void hal_ble_shutdown(void);
void hal_ble_link(const char *addr);   /* mantiene la conexion ("" = ninguna) */
int  hal_ble_link_state(void);          /* 1 = conectado */
void hal_ble_forget(const char *addr);
int  hal_ble_conn_poll(hal_ble_dev_t *d, int max);  /* dispositivos conectados ahora mismo */  /* desconecta y olvida para siempre */
