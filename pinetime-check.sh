#!/bin/sh
cd "$(dirname "$0")" || exit 1
F=0; HW=0
ok() { echo "  OK     $1"; }; bad() { echo "  FALLA  $1"; F=1; }; warn() { echo "  AVISO  $1"; }
echo "== Compatibilidad con el PineTime (nRF52832: Cortex-M4F, 512 KB flash, 64 KB RAM) =="
command -v arm-none-eabi-gcc >/dev/null 2>&1 || { echo "Falta: sudo apt install gcc-arm-none-eabi libnewlib-arm-none-eabi"; exit 1; }
rm -f lv_conf_arm.h pinetime.elf keycore.bin
make pinetime.elf >pt_build.log 2>&1 || { echo "FALLA: no compila para el reloj"; tail -8 pt_build.log; exit 1; }
A=$(arm-none-eabi-readelf -A pinetime.elf)
echo "$A" | grep -q "v7E-M" && ok "CPU: ARMv7E-M (Cortex-M4)" || bad "no es ARMv7E-M"
echo "$A" | grep -qi "VFP" && ok "FPU de precision simple (el nRF52832 la tiene)" || warn "sin FPU"
set -- $(od -An -tx4 -N8 -v keycore.bin); H1=$1; H2=$2; SP=$((0x$H1)); RV=$((0x$H2))
[ "$SP" -eq $((0x20010000)) ] && ok "vectores: pila inicial en el tope de la RAM (0x$H1)" || bad "pila inicial invalida: 0x$H1"
[ $((RV % 2)) -eq 1 ] && [ "$RV" -lt $((0x80000)) ] && ok "vectores: Reset_Handler en flash, modo Thumb (0x$H2)" || bad "Reset_Handler invalido: 0x$H2"
set -- $(arm-none-eabi-size pinetime.elf | awk 'NR==2{print $1+$2, $2+$3}'); FL=$1; RM=$2
[ "$FL" -le 475136 ] && ok "flash: $((FL/1024)) KB, caben en los 464 KB de la ranura de aplicacion" || bad "flash: $((FL/1024)) KB supera los 464 KB"
[ "$RM" -le 61440 ] && ok "RAM estatica: $((RM/1024)) KB, deja 4 KB o mas para la pila" || bad "RAM estatica: $((RM/1024)) KB"
if [ -f pinetime/hal_pinetime.c ]; then ok "capa de hardware del PineTime presente"
else warn "FALTA pinetime/hal_pinetime.c: pantalla, tactil, boton, cargador, bateria, hora, guardado y BLE NO estan implementados (solo hay un stub)"; HW=1; fi
warn "enlazado en 0x0 sin bootloader: pisaria el bootloader de fabrica; NO es compatible con el arranque por MCUboot (aplicacion en 0x8000)"
B=keycore-os-1.0-pinetime-DEVONLY; rm -rf "$B" "$B.tar.gz"; mkdir "$B"
cp pinetime.elf keycore.bin pinetime.map "$B/" 2>/dev/null
cat > "$B/LEEME-DEVONLY.txt" <<'TXT'
SOLO PARA EMULADORES (Renode) Y ANALISIS DE TAMANO. NO GRABAR EN UN RELOJ REAL.
- Enlazado en 0x0, sin bootloader: sobrescribe el bootloader de fabrica.
- No tiene controlador de pantalla ni de tactil: el reloj quedaria con la pantalla negra.
- Solo se recupera con un programador SWD.
TXT
tar -czf "$B.tar.gz" "$B"; rm -rf "$B"
echo
[ "$F" -eq 0 ] && echo "RESULTADO CPU / MEMORIA / IMAGEN: COMPATIBLE" || echo "RESULTADO CPU / MEMORIA / IMAGEN: HAY FALLAS"
[ "$HW" -eq 0 ] && echo "RESULTADO HARDWARE: capa presente (sin probar en un reloj)" || echo "RESULTADO HARDWARE: NO COMPATIBLE TODAVIA (falta hal_pinetime.c)"
echo "Archivo para emuladores y analisis: $B.tar.gz  (no se sube a GitHub)"
exit $F
