# Pinned, native ESP-IDF upstream application; no Arduino or game data.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(m5gemini_src
        URL https://codeload.github.com/d4rkmen/M5Gemini/tar.gz/d66dc1e7e199a1b75aa49ab2b05fe1477534f908
        URL_HASH SHA256=b3c002af922a936de0512ce6a2737d2453ac44dd2733694f1481083187fb2db8
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(m5gemini_src)
    if(NOT m5gemini_src_POPULATED)
        FetchContent_Populate(m5gemini_src)
    endif()
    set(up "${m5gemini_src_SOURCE_DIR}")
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
    set_source_files_properties("${up}/main/main.cpp" PROPERTIES COMPILE_DEFINITIONS "app_main=m5gemini_main")
    set(includes "${up}/main" "${up}/main/hal" "${lgfx}" "${up}/components/mjson/src" "${CMAKE_CURRENT_LIST_DIR}")
endif()
idf_component_register(SRCS ${sources} INCLUDE_DIRS ${includes}
    REQUIRES nvs_flash esp_wifi esp_adc driver fatfs mbedtls esp_websocket_client
        esp_timer esp_event esp_netif esp_lcd efuse sdmmc esp_http_client esp_system
    PRIV_REQUIRES eh_agent)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    # Original synthesized replacements: never compile upstream's unproven samples.
    target_add_binary_data(${COMPONENT_LIB} "${CMAKE_CURRENT_LIST_DIR}/sound/error.wav" BINARY)
    target_add_binary_data(${COMPONENT_LIB} "${CMAKE_CURRENT_LIST_DIR}/sound/snap.wav" BINARY)
endif()
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_23)
target_compile_definitions(${COMPONENT_LIB} PRIVATE BUILD_NUMBER="${PROJECT_VER}" MJSON_ENABLE_PRINT=1 MJSON_ENABLE_RPC=0
    MJSON_ENABLE_PRETTY=0 MJSON_ENABLE_MERGE=0 MJSON_ENABLE_NEXT=0 MJSON_ENABLE_BASE64=1)
# Upstream predates strict GCC 14 warnings; do not relax our wrapper's warnings.
target_compile_options(${COMPONENT_LIB} PRIVATE -Os -Wno-error)
