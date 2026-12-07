ENTRY(Reset_Handler)
/* Linker script de KOS para PineTime (nRF52832).
 *
 * Mapa de flash con el bootloader MCUboot del PineTime:
 *   0x00000000  bootloader (MCUboot)
 *   0x00008000  slot 0 = firmware, termina en 0x0007C000
 * imgtool antepone una cabecera de 256 bytes (--header-size 256 --pad-header),
 * asi que el codigo empieza en 0x8100. La tabla de vectores queda alineada a 256 bytes.
 */

SEARCH_DIR(.)
GROUP(-lgcc -lc)

MEMORY
{
  FLASH (rx) : ORIGIN = 0x00008100, LENGTH = 0x73F00
  RAM (rwx)  : ORIGIN = 0x20000000, LENGTH = 0x10000
}

__flash_origin = ORIGIN(FLASH);

INCLUDE "nrf_common.ld"
