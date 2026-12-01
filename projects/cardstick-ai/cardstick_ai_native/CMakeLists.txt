# Pinned native ESP-IDF upstream application (GPL-3.0).
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(cardstick_ai_src
        URL https://codeload.github.com/AndryTheBeast/CARDSTICK-AI/tar.gz/5cd545dc15c6cf22d68dc35ed034e00f4c0b59d0
        URL_HASH SHA256=8b518acf9b2e929dffb819e1da73849a85c2b4067a15acd8760809ddc7cc774b
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(cardstick_ai_src)
    if(NOT cardstick_ai_src_POPULATED)
        FetchContent_Populate(cardstick_ai_src)
    endif()
    set(up "${cardstick_ai_src_SOURCE_DIR}")
    set(lgfx "${up}/components/LovyanGFX/src")
    file(GLOB_RECURSE sources "${up}/main/app/*.c" "${up}/main/app/*.cpp"
        "${up}/main/hal/*.c" "${up}/main/hal/*.cpp"
        "${up}/main/settings/*.c" "${up}/main/settings/*.cpp")
    file(GLOB display_sources
        "${lgfx}/lgfx/Fonts/efont/*.c" "${lgfx}/lgfx/Fonts/IPA/*.c"
        "${lgfx}/lgfx/utility/*.c" "${lgfx}/lgfx/v1/*.cpp"
        "${lgfx}/lgfx/v1/misc/*.cpp" "${lgfx}/lgfx/v1/panel/*.cpp"
        "${lgfx}/lgfx/v1/platforms/arduino_default/*.cpp"
        "${lgfx}/lgfx/v1/platforms/esp32/*.cpp"
        "${lgfx}/lgfx/v1/platforms/esp32c3/*.cpp"
        "${lgfx}/lgfx/v1/platforms/esp32s2/*.cpp"
        "${lgfx}/lgfx/v1/platforms/esp32s3/*.cpp"
        "${lgfx}/lgfx/v1/touch/*.cpp")
    list(APPEND sources ${display_sources} "${up}/main/main.cpp" "${up}/components/mjson/src/mjson.c")
    set_source_files_properties("${up}/main/main.cpp" PROPERTIES COMPILE_DEFINITIONS "app_main=cardstick_ai_native_main")
    set(includes "${up}/main" "${up}/main/hal" "${lgfx}" "${up}/components/mjson/src" "${CMAKE_CURRENT_LIST_DIR}")
    file(STRINGS "${up}/version.txt" cs_version LIMIT_COUNT 1)
endif()

idf_component_register(
    SRCS ${sources}
    INCLUDE_DIRS ${includes}
    REQUIRES nvs_flash esp_wifi esp_adc driver fatfs mbedtls esp_websocket_client
        esp_timer esp_event esp_netif esp_lcd efuse sdmmc esp_http_client esp_http_server esp_system)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    target_add_binary_data(${COMPONENT_LIB} "${CMAKE_CURRENT_LIST_DIR}/sound/error.wav" BINARY)
    target_add_binary_data(${COMPONENT_LIB} "${CMAKE_CURRENT_LIST_DIR}/sound/snap.wav" BINARY)
endif()
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_23)
target_compile_definitions(${COMPONENT_LIB} PRIVATE BUILD_NUMBER="${cs_version}" MJSON_ENABLE_PRINT=1 MJSON_ENABLE_RPC=0
    MJSON_ENABLE_PRETTY=0 MJSON_ENABLE_MERGE=0 MJSON_ENABLE_NEXT=0 MJSON_ENABLE_BASE64=1)
target_compile_options(${COMPONENT_LIB} PRIVATE -Os -Wno-error)
