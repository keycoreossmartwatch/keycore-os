#include <stdint.h>
extern uint32_t _estack, _sidata, _sdata, _edata, _sbss, _ebss, __flash_origin;
int main(void);
void lv_tick_inc(uint32_t ms);
volatile uint32_t kos_ticks, kos_loops;   /* contadores de latido: sirven para comprobar en Renode que corre */
typedef void (*isr_t)(void);
void Default_Handler(void) { for (;;) {} }
void SysTick_Handler(void) { kos_ticks++; lv_tick_inc(1); }
void Reset_Handler(void) {
  *(volatile uint32_t *)0xE000ED08 = (uint32_t)&__flash_origin;   /* VTOR */
  *(volatile uint32_t *)0xE000ED88 |= 0xFu << 20;                 /* CPACR: activa la FPU */
  __asm volatile("dsb\n\tisb");
  uint32_t *s = &_sidata, *d = &_sdata; while (d < &_edata) *d++ = *s++;
  for (uint32_t *b = &_sbss; b < &_ebss;) *b++ = 0;
  *(volatile uint32_t *)0xE000E014 = 64000 - 1; *(volatile uint32_t *)0xE000E018 = 0; *(volatile uint32_t *)0xE000E010 = 7;  /* SysTick 1 kHz a 64 MHz */
  main(); for (;;) {} }
__attribute__((section(".isr_vector"), used)) const isr_t kos_vectors[16 + 40] = {
  (isr_t)&_estack, Reset_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler, Default_Handler,
  0, 0, 0, 0, Default_Handler, Default_Handler, 0, Default_Handler, SysTick_Handler,
  [16 ... 55] = Default_Handler };
