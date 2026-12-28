#!/bin/bash
cd "$(dirname "$0")" || exit 1
pkill -f idf_monitor 2>/dev/null; pkill -f esptool 2>/dev/null
. ~/esp/esp-idf/export.sh >/dev/null 2>&1
stamp() { echo "#define KOS_BUILD_EPOCH $(date -u +%s)L" > main/build_epoch.h; touch main/hal_esp32s3.c; }
stamp; idf.py build || exit 1
stamp; idf.py build >/dev/null || exit 1
P=""
echo "Esperando la placa (conecta el USB, o BOOT+RESET)..."
for i in $(seq 1 60); do
  P=$(ls /dev/ttyACM* /dev/ttyUSB* 2>/dev/null | head -1)
  [ -n "$P" ] && break
  sleep 1
done
[ -z "$P" ] && { echo "No aparece ningun puerto. Revisa cable/USB."; exit 1; }
fuser -k "$P" 2>/dev/null
echo "Puerto: $P"
idf.py -p "$P" flash monitor
