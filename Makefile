.RECIPEPREFIX = >
LVMEM ?= 36
CFLAGS = -O1 -g -DLV_CONF_INCLUDE_SIMPLE -I. -Ilvgl $(shell sdl2-config --cflags)
LVSRC = $(shell find lvgl/src -name '*.c')
SRC = $(LVSRC) $(filter-out src/main_pinetime.c,$(wildcard src/*.c))
OBJ = $(SRC:.c=.o)
ARMF = -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16 -Os -flto -fno-unwind-tables -fno-asynchronous-unwind-tables -ffunction-sections -fdata-sections -w -DLV_CONF_PATH=lv_conf_arm.h -I. -Ilvgl
ASRC = $(filter-out src/hal_sdl.c,$(SRC)) pinetime/stub.c pinetime/hal_pinetime.c pinetime/startup.c
ARML = -nostartfiles -specs=nano.specs -specs=nosys.specs -Wl,--gc-sections
kos: $(OBJ)
> $(CC) -o $@ $(OBJ) $(shell sdl2-config --libs) -lm
lv_conf_arm.h: lv_conf.h Makefile
> sed -E 's/^[[:space:]]*#define LV_COLOR_DEPTH .*/#define LV_COLOR_DEPTH 16/; s/^[[:space:]]*#define LV_MEM_CUSTOM .*/#define LV_MEM_CUSTOM 0/; s/^[[:space:]]*#define LV_MEM_SIZE .*/#define LV_MEM_SIZE ($(LVMEM)U * 1024U)/; s/^[[:space:]]*#define LV_FONT_MONTSERRAT_(12|16|28|48) .*/#define LV_FONT_MONTSERRAT_\1 0/; s/^[[:space:]]*#define LV_USE_(CHART|COLORWHEEL|IMGBTN|LED|LIST|MENU|METER|SPAN|SPINBOX|TABVIEW|TILEVIEW|WIN|ANIMIMG|CANVAS|CHECKBOX|DROPDOWN|ROLLER|TABLE) .*/#define LV_USE_\1 0/' lv_conf.h > $@
> printf '\n#undef LV_MEM_CUSTOM\n#define LV_MEM_CUSTOM 0\n#undef LV_MEM_SIZE\n#define LV_MEM_SIZE (%sU * 1024U)\n#undef LV_USE_LOG\n#define LV_USE_LOG 0\n#undef LV_ASSERT_HANDLER\n#define LV_ASSERT_HANDLER while(1);\n' $(LVMEM) >> $@
pinetime.elf: lv_conf_arm.h $(ASRC) pinetime/pinetime.ld
> arm-none-eabi-gcc $(ARMF) $(ASRC) -T pinetime/pinetime.ld $(ARML) -Wl,-Map=pinetime.map -o $@ -lm
> arm-none-eabi-size $@
> arm-none-eabi-objcopy -O binary $@ keycore.bin
renode: pinetime.elf
> @arm-none-eabi-nm pinetime.elf | grep -E " (kos_ticks|kos_loops)$$"
clean:
> rm -f $(OBJ) kos pinetime.elf pinetime.map keycore.bin lv_conf_arm.h build.log
measure: lv_conf_arm.h
> sed 's/LENGTH = 64K/LENGTH = 256K/; /ASSERT/d' pinetime/pinetime.ld > pinetime/measure.ld
> arm-none-eabi-gcc $(ARMF) $(ASRC) -T pinetime/measure.ld $(ARML) -o size.elf -lm 2>/dev/null || echo "FALLO al enlazar"
> arm-none-eabi-size size.elf
> arm-none-eabi-nm -S --size-sort -t d size.elf | grep -E " [bBdD] " | tail -12
