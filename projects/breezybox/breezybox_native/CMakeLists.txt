# Wrapper component compiling upstream breezybox-firmware/main sources.
set(bb_main "${BREEZYBOX_SRC_DIR}/breezybox-firmware/main")
set(bb_ccleste "${BREEZYBOX_SRC_DIR}/breezybox-cardputer/apps/ccleste")

set(sources
    "${bb_main}/main.c"
    "${bb_main}/my_console_io.c"
    "${bb_main}/cmd_app_compat.c"
    "${bb_main}/cmd_testgfx.c"
    "${bb_main}/cmd_plasma_builtin.c"
    "${bb_main}/cmd_termbench_builtin.c"
    "${bb_main}/cmd_vi_builtin.c"
    "${bb_main}/cmd_wget_builtin.c"
    "${bb_main}/cmd_gzip_builtin.c"
    "${bb_main}/cmd_gunzip_builtin.c"
    "${bb_main}/board_cardputer.c"
    "${bb_main}/cardputer_keyboard.c"
    "${bb_main}/cmd_ccleste_builtin.c"
    "${bb_main}/ssh_app_mode.c"
    "${bb_ccleste}/player.c"
    "${bb_ccleste}/level.c"
    "${bb_ccleste}/vfx.c"
    "${bb_ccleste}/gfx_esp32.c"
    "${bb_ccleste}/sprites.c"
)

idf_component_register(
    SRCS ${sources}
    INCLUDE_DIRS "${bb_main}" "${bb_ccleste}"
    REQUIRES
        spi_flash
        driver
        fatfs
        esp_lcd
        breezybox-cardputer
        valdanylchuk__breezy_bt
        valdanylchuk__breezy_rgb_lcd
        heap
        esp_hid
        bt
        nvs_flash
        hal
        libssh_esp32
)

set_source_files_properties("${bb_main}/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=breezybox_native_main")
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-deprecated-declarations -Wno-unused-function -Wno-unused-variable)
