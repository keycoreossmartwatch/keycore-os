#!/bin/sh
# Prepara LVGL, su configuracion y las fuentes. Ejecutar una vez antes de "make".
set -e
[ -d lvgl ] || git clone --depth 1 -b release/v8.3 https://github.com/lvgl/lvgl.git
echo "Listo. Ahora: make -j\$(nproc) && ./kos"
