# Build dfanx/Cardputer-Mesh-Terminal from pinned upstream source with
# arduino-esp32 as an ESP-IDF component. Upstream's PlatformIO-only Arduino
# libraries are fetched at their pinned releases and compiled here so they see
# the same Arduino build mode (-DARDUINO) as the application.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(cmt_src
        URL https://codeload.github.com/dfanx/Cardputer-Mesh-Terminal/tar.gz/f95938be302ea8aa3c262db4f9c5a66ae20c01fe
        URL_HASH SHA256=d5c8f527281287bddb099497d65db27a33553ddc652641883c27b4ef10505d9d
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    # m5stack/M5Cardputer 1.1.1
    FetchContent_Declare(m5cardputer_src
        URL https://codeload.github.com/m5stack/M5Cardputer/tar.gz/e0232804763d3e42d7e9be90e43cf6e1c9e7565b
        URL_HASH SHA256=6f9f80a019c9362f0f432e43e4a778786c429c1baa1d1cf6ffda468874896ef7)
    # jgromes/RadioLib 7.7.1
    FetchContent_Declare(radiolib_src
        URL https://codeload.github.com/jgromes/RadioLib/tar.gz/034126ef3b5305394d1e4e14a5049482ec10c1c4
        URL_HASH SHA256=370958665091c12c45d510018c418638ccc62e926206e971e30b96e0e26243ad)
    # mikalhart/TinyGPSPlus 1.1.0
    FetchContent_Declare(tinygpsplus_src
        URL https://codeload.github.com/mikalhart/TinyGPSPlus/tar.gz/c093432911f5e1a2f54844976d3a14ec212f2403
        URL_HASH SHA256=5c6bdea9ea489eb5e5c175f6431d0595dd8b9877d7723b7b15f6c42f775692a7)
    # sh123/esp32_codec2 1.0.7
    FetchContent_Declare(codec2_src
        URL https://codeload.github.com/sh123/esp32_codec2_arduino/tar.gz/15a27e1e7531f7f3f1c82deadbef6c4372f41d76
        URL_HASH SHA256=1f2c9d68ed8bb344fa038d1da604b28f0ac2c42330c7066124921561c546162a)
    foreach(dep cmt_src m5cardputer_src radiolib_src tinygpsplus_src codec2_src)
        FetchContent_GetProperties(${dep})
        if(NOT ${dep}_POPULATED)
            FetchContent_Populate(${dep})
        endif()
    endforeach()

    set(cmt "${cmt_src_SOURCE_DIR}")
    set(m5cardputer "${m5cardputer_src_SOURCE_DIR}/src")
    set(radiolib "${radiolib_src_SOURCE_DIR}/src")
    set(tinygps "${tinygpsplus_src_SOURCE_DIR}/src")
    set(codec2 "${codec2_src_SOURCE_DIR}/src")

    file(GLOB app_sources
        "${cmt}/src/core/*.cpp" "${cmt}/src/platform/*.cpp" "${cmt}/src/ui/*.cpp"
        "${cmt}/src/mesh_terminal_app.cpp" "${cmt}/src/main.cpp")
    file(GLOB_RECURSE m5cardputer_sources "${m5cardputer}/*.cpp")
    # Same selection as RadioLib's own CMakeLists, plus its Arduino HAL.
    file(GLOB_RECURSE radiolib_sources "${radiolib}/*.cpp")
    list(FILTER radiolib_sources EXCLUDE REGEX "/src/hal/")
    list(APPEND radiolib_sources "${radiolib}/hal/Arduino/ArduinoHal.cpp")
    file(GLOB codec2_sources "${codec2}/*.c")
    set(sources
        ${app_sources} ${m5cardputer_sources} ${radiolib_sources}
        "${tinygps}/TinyGPS++.cpp" ${codec2_sources}
        "${CMAKE_CURRENT_LIST_DIR}/esphub_entry.cpp")
    set(includes "${cmt}/include" "${m5cardputer}" "${radiolib}" "${tinygps}" "${codec2}")
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES mbedtls nvs_flash esp_partition)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    # Upstream platformio.ini [env:cardputer-adv] build flags. USB CDC flags are
    # deliberately not set: Serial stays on UART0, so Arduino's HWCDC driver does
    # not take over the USB Serial/JTAG port used by the ESP-IDF console.
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        CMT_REGION_TW=1
        CMT_ENABLE_VOICE=1
        CODEC2_MODE_EN_DEFAULT=0
        CODEC2_MODE_700C_EN=1)
    target_compile_options(${COMPONENT_LIB} PRIVATE
        $<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17>
        -Wno-unused-variable -Wno-unused-function -Wno-unused-but-set-variable
        -Wno-deprecated-declarations -Wno-missing-field-initializers)
endif()
