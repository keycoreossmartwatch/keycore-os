#pragma once
#include <stdbool.h>
void hal_esp32_init(void);   /* llamar una vez al arrancar */

/* Ganchos por placa (versión por defecto = no hace nada) */
int  board_battery_pct(void);
bool board_is_charging(void);
void board_beep(void);
