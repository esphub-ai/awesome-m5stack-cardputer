# Build hengmyj/xiaozhi-adv-car for M5Stack Cardputer-Adv from pinned upstream source.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(xiaozhi_adv_car_src
        URL https://codeload.github.com/hengmyj/xiaozhi-adv-car/tar.gz/16a40f4a370d6af3925ec94e1cd795263b8e39da
        URL_HASH SHA256=90e8ee1effca1b3a1c5d638b861b049f6523715dce61b3568c72b9c1e5ee1333
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(xiaozhi_adv_car_src)
    if(NOT xiaozhi_adv_car_src_POPULATED)
        FetchContent_Populate(xiaozhi_adv_car_src)
    endif()

    set(demo "${xiaozhi_adv_car_src_SOURCE_DIR}/main")
    set(BOARD_TYPE "m5stack-cardputer-adv-car")
    set(BOARD_NAME "m5stack-cardputer-adv-car")
    set(BUILTIN_TEXT_FONT font_puhui_basic_20_4)
    set(BUILTIN_ICON_FONT font_awesome_20_4)

    if(CONFIG_LANGUAGE_ZH_TW)
        set(LANG_DIR "zh-TW")
    elseif(CONFIG_LANGUAGE_EN_US)
        set(LANG_DIR "en-US")
    elseif(CONFIG_LANGUAGE_JA_JP)
        set(LANG_DIR "ja-JP")
    else()
        set(LANG_DIR "zh-CN")
    endif()

    set(LANG_HEADER "${demo}/assets/lang_config.h")
    execute_process(
        COMMAND python3 "${xiaozhi_adv_car_src_SOURCE_DIR}/scripts/gen_lang.py"
                --language "${LANG_DIR}"
                --output "${LANG_HEADER}"
        RESULT_VARIABLE gen_lang_result
    )
    if(NOT gen_lang_result EQUAL 0)
        message(FATAL_ERROR "Failed to generate ${LANG_HEADER} for ${LANG_DIR}")
    endif()

    file(GLOB lang_sounds "${demo}/assets/locales/${LANG_DIR}/*.ogg")
    if(NOT LANG_DIR STREQUAL "en-US")
        file(GLOB en_us_sounds "${demo}/assets/locales/en-US/*.ogg")
        set(existing_names "")
        foreach(sound_file ${lang_sounds})
            get_filename_component(filename ${sound_file} NAME)
            list(APPEND existing_names ${filename})
        endforeach()
        foreach(en_sound ${en_us_sounds})
            get_filename_component(filename ${en_sound} NAME)
            if(NOT ${filename} IN_LIST existing_names)
                list(APPEND lang_sounds ${en_sound})
            endif()
        endforeach()
    endif()
    file(GLOB common_sounds "${demo}/assets/common/*.ogg")

    set(BOARD_DIR "${demo}/boards/${BOARD_TYPE}")
    set(BOARD_IR_DIR "${BOARD_DIR}/ir")
    set(IRREMOTE_SRC_DIR "${BOARD_IR_DIR}/IRremoteESP8266/src")
    file(GLOB board_sources
        "${BOARD_DIR}/*.cc"
        "${BOARD_DIR}/common/*.cc"
        "${BOARD_DIR}/pages/*/*.cc"
    )
    file(GLOB board_page_includes "${BOARD_DIR}/pages/*")

    set(sources
        "${demo}/audio/audio_codec.cc"
        "${demo}/audio/audio_service.cc"
        "${demo}/audio/demuxer/ogg_demuxer.cc"
        "${demo}/audio/codecs/no_audio_codec.cc"
        "${demo}/audio/codecs/es8311_audio_codec.cc"
        "${demo}/audio/codecs/dummy_audio_codec.cc"
        "${demo}/audio/processors/audio_debugger.cc"
        "${demo}/audio/processors/no_audio_processor.cc"
        "${demo}/audio/wake_words/afe_wake_word.cc"
        "${demo}/audio/wake_words/custom_wake_word.cc"
        "${demo}/display/display.cc"
        "${demo}/display/lcd_display.cc"
        "${demo}/display/oled_display.cc"
        "${demo}/display/emote_display.cc"
        "${demo}/display/pet_eye_face.cc"
        "${demo}/display/lvgl_display/lvgl_display.cc"
        "${demo}/display/lvgl_display/emoji_collection.cc"
        "${demo}/display/lvgl_display/lvgl_theme.cc"
        "${demo}/display/lvgl_display/lvgl_font.cc"
        "${demo}/display/lvgl_display/lvgl_image.cc"
        "${demo}/display/lvgl_display/gif/lvgl_gif.cc"
        "${demo}/display/lvgl_display/gif/gifdec.c"
        "${demo}/display/lvgl_display/jpg/image_to_jpeg.cpp"
        "${demo}/display/lvgl_display/jpg/jpeg_to_image.c"
        "${demo}/protocols/protocol.cc"
        "${demo}/protocols/mqtt_protocol.cc"
        "${demo}/protocols/websocket_protocol.cc"
        "${demo}/mcp_server.cc"
        "${demo}/system_info.cc"
        "${demo}/application.cc"
        "${demo}/ota.cc"
        "${demo}/settings.cc"
        "${demo}/device_state_machine.cc"
        "${demo}/assets.cc"
        "${demo}/main.cc"
        "${demo}/suppress_printf.cc"
        "${demo}/boards/common/board.cc"
        "${demo}/boards/common/wifi_board.cc"
        "${demo}/boards/common/afsk_demod.cc"
        "${demo}/boards/common/backlight.cc"
        "${demo}/boards/common/button.cc"
        "${demo}/boards/common/i2c_device.cc"
        "${demo}/boards/common/power_save_timer.cc"
        "${demo}/boards/common/press_to_talk_mcp_tool.cc"
        "${demo}/boards/common/sleep_timer.cc"
        "${demo}/boards/common/system_reset.cc"
        ${board_sources}
        "${BOARD_IR_DIR}/mitsubishi_ir.cc"
        "${BOARD_IR_DIR}/ir_utils_stub.cpp"
        "${IRREMOTE_SRC_DIR}/IRsend.cpp"
        "${IRREMOTE_SRC_DIR}/IRtimer.cpp"
        "${IRREMOTE_SRC_DIR}/ir_Mitsubishi.cpp"
        "${BOARD_IR_DIR}/arduino_shim/arduino_shim.cpp"
    )

    set_source_files_properties("${demo}/main.cc" PROPERTIES COMPILE_DEFINITIONS "app_main=xiaozhi_adv_car_main")
    set(includes
        "${demo}"
        "${demo}/display"
        "${demo}/display/lvgl_display"
        "${demo}/display/lvgl_display/jpg"
        "${demo}/audio"
        "${demo}/audio/demuxer"
        "${demo}/protocols"
        "${demo}/boards/common"
        "${BOARD_DIR}"
        "${BOARD_DIR}/common"
        ${board_page_includes}
        "${BOARD_IR_DIR}"
        "${IRREMOTE_SRC_DIR}"
        "${BOARD_IR_DIR}/arduino_shim/include"
    )
endif()

idf_component_register(
    SRCS ${sources}
    EMBED_FILES ${lang_sounds} ${common_sounds}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES
        eh_agent driver esp_wifi esp_netif esp_event esp_http_client esp_http_server
        esp-tls esp_timer esp_lcd esp_psram esp_pm esp_partition esp_app_format
        app_update efuse mbedtls json nvs_flash spi_flash pthread mqtt
        esp_driver_gpio esp_driver_uart esp_driver_spi esp_driver_i2c
        esp_driver_i2s esp_driver_ledc esp_driver_jpeg esp_driver_ppa esp_driver_rmt
    WHOLE_ARCHIVE
)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_definitions(${COMPONENT_LIB}
        PRIVATE BOARD_TYPE=\"${BOARD_TYPE}\" BOARD_NAME=\"${BOARD_NAME}\"
        PRIVATE BUILTIN_TEXT_FONT=${BUILTIN_TEXT_FONT} BUILTIN_ICON_FONT=${BUILTIN_ICON_FONT}
        PRIVATE
            ARDUINO=1
            _IR_ENABLE_DEFAULT_=false
            SEND_MITSUBISHI_AC=true
            DECODE_MITSUBISHI_AC=false
            SEND_MITSUBISHI=false
            DECODE_MITSUBISHI=false
            SEND_MITSUBISHI2=false
            DECODE_MITSUBISHI2=false
            SEND_MITSUBISHI112=false
            DECODE_MITSUBISHI112=false
            SEND_MITSUBISHI136=false
            DECODE_MITSUBISHI136=false
            SEND_MITSUBISHIHEAVY=false
            DECODE_MITSUBISHIHEAVY=false
    )
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)
    target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=printf")
endif()
