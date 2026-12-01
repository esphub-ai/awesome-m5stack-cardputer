# Pinned native ESP-IDF upstream application (MIT).
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(m5monsterc5_src
        URL https://codeload.github.com/C5Lab/M5MonsterC5-CardputerADV/tar.gz/e2a1f370689bdac30e5973edfd668cb8c9c205ca
        URL_HASH SHA256=59d831354f366ada1816d077999afb3c0e64e090275caec25dccb2f1f45a7329
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(m5monsterc5_src)
    if(NOT m5monsterc5_src_POPULATED)
        FetchContent_Populate(m5monsterc5_src)
    endif()
    set(up "${m5monsterc5_src_SOURCE_DIR}/main")
    file(GLOB screen_sources "${up}/screens/*.c")
    set(sources
        "${up}/main.c"
        "${up}/uart_handler.c"
        "${up}/settings.c"
        "${up}/screen_manager.c"
        "${up}/wardrive_config.c"
        "${up}/iot_recon.c"
        "${up}/nfc_parser.c"
        "${up}/subghz_parser.c"
        "${up}/subghz_rf_settings.c"
        "${up}/drivers/display.c"
        "${up}/drivers/screenshot.c"
        "${up}/drivers/battery.c"
        "${up}/drivers/cap_gps.c"
        "${up}/ui/text_ui.c"
        ${screen_sources})
    if(EH_BOARD_ID STREQUAL "m5stack/cardputer")
        list(APPEND sources
            "${up}/drivers/keyboard_k132.c"
            "${up}/drivers/buzzer_k132.c")
    else()
        list(APPEND sources
            "${up}/drivers/keyboard_adv.c"
            "${up}/drivers/buzzer_adv.c")
    endif()
    set_source_files_properties("${up}/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=m5monsterc5_native_main")
    set(includes "${up}" "${up}/drivers" "${up}/screens" "${up}/ui")
endif()

idf_component_register(
    SRCS ${sources}
    INCLUDE_DIRS ${includes}
    PRIV_REQUIRES driver esp_lcd esp_timer esp_driver_uart esp_driver_gpio
        esp_driver_spi esp_driver_i2s esp_driver_ledc fatfs vfs sdmmc
        esp_adc nvs_flash espressif__qrcode)

if(EH_BOARD_ID STREQUAL "m5stack/cardputer")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE BOARD_K132=1)
else()
    target_compile_definitions(${COMPONENT_LIB} PRIVATE BOARD_ADV=1)
endif()
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=format-truncation -Wno-deprecated-declarations -Wno-unused-variable -Wno-unused-function)
