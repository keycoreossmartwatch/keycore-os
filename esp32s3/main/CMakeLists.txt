set(KOS_ROOT ${CMAKE_CURRENT_LIST_DIR}/../..)

file(GLOB_RECURSE LVGL_SRCS ${KOS_ROOT}/lvgl/src/*.c)
file(GLOB KOS_SRCS ${KOS_ROOT}/src/*.c)
list(FILTER KOS_SRCS EXCLUDE REGEX "hal_sdl\\.c$|main_pinetime\\.c$")

idf_component_register(
    SRCS "main.c" "hal_esp32s3.c" ${KOS_SRCS} ${LVGL_SRCS}
    INCLUDE_DIRS "." "../boards" "../.." "../../lvgl"
    REQUIRES app_update esp_partition nvs_flash driver esp_timer esp_lcd bt spi_flash esp_psram esp_hw_support esp_rom)

target_compile_definitions(${COMPONENT_LIB} PRIVATE LV_CONF_INCLUDE_SIMPLE)

# El código de Keycore tiene varias sentencias por línea; ESP-IDF usa -Werror=all
target_compile_options(${COMPONENT_LIB} PRIVATE
    -Wno-misleading-indentation
    -Wno-error=misleading-indentation
    -Wno-error=format-truncation
    -Wno-error=stringop-truncation
    -Wno-error=maybe-uninitialized
    -Wno-error=unused-const-variable)
