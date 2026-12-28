/* Linker script de Keycore OS para PineTime (nRF52832). MIT.
 * Flash con MCUboot: slot 0 empieza en 0x8000; imgtool antepone 256 bytes de
 * cabecera, asi que el codigo empieza en 0x8100 (vectores alineados a 256). */
ENTRY(Reset_Handler)
MEMORY
{
  FLASH (rx) : ORIGIN = 0x00008100, LENGTH = 0x73F00
  RAM (rwx)  : ORIGIN = 0x20000000, LENGTH = 64K
}
__flash_origin = ORIGIN(FLASH);
_estack = ORIGIN(RAM) + LENGTH(RAM);
SECTIONS
{
  .text :
  {
    KEEP(*(.isr_vector))
    *(.text*)
    *(.rodata*)
    . = ALIGN(4);
  } > FLASH
  .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } > FLASH
  .ARM.exidx : { *(.ARM.exidx* .gnu.linkonce.armexidx.*) } > FLASH
  _sidata = LOADADDR(.data);
  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data*)
    . = ALIGN(4);
    _edata = .;
  } > RAM AT> FLASH
  .bss (NOLOAD) :
  {
    . = ALIGN(4);
    _sbss = .;
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
  } > RAM
  PROVIDE(end = _ebss);
  ASSERT(_ebss <= _estack - 0x1000, "RAM fija: no quedan 4 KB para la pila")
}
