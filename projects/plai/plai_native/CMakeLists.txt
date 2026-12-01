# Native upstream Plai, its bundled IDF display/keyboard/audio/framework drivers.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(plai_source
        URL https://codeload.github.com/d4rkmen/plai/tar.gz/9f2a6120d1504f9ed4b319579d4510ca5908b930
        URL_HASH SHA256=613b9ecc6635e9396c34268cc0ea411512a5fdb1a30431fbe7d86d463f1e53cb
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch"
        COMMAND "${PYTHON}" "${CMAKE_CURRENT_LIST_DIR}/replace_assets.py" <SOURCE_DIR>)
    FetchContent_GetProperties(plai_source)
    if(NOT plai_source_POPULATED)
        FetchContent_Populate(plai_source)
    endif()
    set(plai "${plai_source_SOURCE_DIR}")
    set(lgfx "${plai}/components/LovyanGFX/src")
    file(GLOB_RECURSE sources "${plai}/main/apps/*.cpp" "${plai}/main/apps/*.c"
        "${plai}/main/hal/*.cpp" "${plai}/main/hal/*.c"
        "${plai}/main/settings/*.cpp" "${plai}/main/mesh/*.cpp"
        "${plai}/components/mooncake/src/*.cpp" "${plai}/components/mooncake/apps/*.cpp"
        "${CMAKE_CURRENT_LIST_DIR}/proto/meshtastic/*.cpp")
    file(GLOB display_sources
        "${lgfx}/lgfx/Fonts/efont/*.c" "${lgfx}/lgfx/Fonts/IPA/*.c"
        "${lgfx}/lgfx/utility/*.c" "${lgfx}/lgfx/v1/*.cpp"
        "${lgfx}/lgfx/v1/misc/*.cpp" "${lgfx}/lgfx/v1/panel/*.cpp"
        "${lgfx}/lgfx/v1/platforms/arduino_default/*.cpp"
        "${lgfx}/lgfx/v1/platforms/esp32/*.cpp"
        "${lgfx}/lgfx/v1/platforms/esp32c3/*.cpp"
        "${lgfx}/lgfx/v1/platforms/esp32s2/*.cpp"
        "${lgfx}/lgfx/v1/platforms/esp32s3/*.cpp" "${lgfx}/lgfx/v1/touch/*.cpp"
        "${plai}/components/Nanopb/*.c")
    list(APPEND sources ${display_sources} "${plai}/main/main.cpp")
    set_source_files_properties("${plai}/main/main.cpp" PROPERTIES COMPILE_DEFINITIONS "app_main=plai_main")
    set(includes "${plai}/main" "${plai}/main/hal" "${lgfx}"
        "${plai}/components/mooncake/src" "${plai}/components/mooncake/apps"
        "${plai}/components/Nanopb" "${CMAKE_CURRENT_LIST_DIR}/proto")
endif()
idf_component_register(SRCS ${sources} INCLUDE_DIRS ${includes}
    PRIV_REQUIRES fatfs esp_adc driver mbedtls esp_timer esp_lcd efuse
        nvs_flash esp_event esp_netif esp_wifi sdmmc spi_flash esp_partition)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_compile_definitions(${COMPONENT_LIB} PRIVATE BUILD_NUMBER="2.1-esphub")
    target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers
        -Wno-unused-variable -Wno-unused-function -Wno-deprecated-declarations)
    # All paths below have already been replaced by the original asset generator.
    foreach(sound error boot_sound knock morse seagull pum_pam tum_tum eight_bit gps eagle parrot trace duck chicken woodpecker cb_press cb_release)
        target_add_binary_data(${COMPONENT_LIB} "${plai}/main/sound/${sound}.wav" BINARY)
    endforeach()
    target_add_binary_data(${COMPONENT_LIB} "${plai}/main/image/boot_logo.png" BINARY)
endif()
