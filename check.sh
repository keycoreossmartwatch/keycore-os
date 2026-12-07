#!/bin/sh
cd "$(dirname "$0")" || exit 1
echo "== 1. Telemetria / codigo de red =="
if grep -rnEi "telemetr|analytics|socket\(|getaddrinfo|curl_|wget|https?://" src/ *.h pinetime/ Makefile 2>/dev/null | grep -v "^src/kf\|^src/kic"; then echo ">> REVISA las lineas de arriba"; else echo "OK: sin telemetria ni codigo de red"; fi
echo; echo "== 2. Compilar para el reloj y medir =="
rm -f lv_conf_arm.h pinetime.elf
if make renode LVMEM=44 >build.log 2>&1; then
  arm-none-eabi-size pinetime.elf | awk 'NR==2{f=$1+$2; r=$2+$3; printf "Flash: %d KB (limite 464 KB)\nRAM fija: %d KB (limite 64 KB, deja 4 KB para la pila)\n", f/1024, r/1024}'
  arm-none-eabi-nm -S --radix=d pinetime.elf | awk '/work_mem_int/{printf "Pool interno de LVGL: %d bytes\n", $2; ok=1} END{if(!ok) print "AVISO: no aparece el pool de LVGL (usa malloc?)"}'
  grep -E "kos_(ticks|loops)" build.log
else echo "ERROR de compilacion, ultimas lineas:"; tail -15 build.log; fi
echo; echo "== 3. En Renode (monitor) =="
echo "  sysbus LoadELF @$(pwd)/pinetime.elf"
echo "  start"
echo "  sysbus ReadDoubleWord 0x<direccion de kos_ticks>   (repitelo: si sube, el reloj interno cuenta)"
