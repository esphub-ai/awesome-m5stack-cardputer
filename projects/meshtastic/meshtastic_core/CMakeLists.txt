# Shared Meshtastic 2.7.26.54e0d8d build for EspHub Cardputer ADV projects.
#
# Equivalent of upstream `pio run -e m5stack-cardputer-adv` (platformio.ini,
# variants/esp32/esp32-common.ini, variants/esp32s3/esp32s3.ini and
# variants/esp32s3/m5stack_cardputer_adv/platformio.ini) on stock ESP-IDF 5.5
# with arduino-esp32 3.3 as an IDF component. Upstream source and every lib_dep
# are fetched at a fixed commit/tag and verified by SHA-256; nothing is vendored.
#
# A project may provide ${EH_PROJECT_DIR}/meshtastic_overlay.cmake to append
# MESHTASTIC_OVERLAY_PATCH_COMMAND / MESHTASTIC_OVERLAY_SOURCES /
# MESHTASTIC_OVERLAY_INCLUDES / MESHTASTIC_OVERLAY_DEFINES and
# MESHTASTIC_OVERLAY_LIB_PATCH_DIRS (<dir>/<lib>.patch), used by meshtastic-adv
# and the QEMU simulation harness in qemu/.
set(MESHTASTIC_COMMIT 54e0d8d0ab2ff56b3a9ce967e53f79e49af560fb)
set(MESHTASTIC_VERSION_SHORT 2.7.26)
set(MESHTASTIC_VERSION_LONG 2.7.26.54e0d8d)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    set(core "${CMAKE_CURRENT_LIST_DIR}")
    set(MESHTASTIC_OVERLAY_PATCH_COMMAND "")
    set(MESHTASTIC_OVERLAY_SOURCES "")
    set(MESHTASTIC_OVERLAY_INCLUDES "")
    set(MESHTASTIC_OVERLAY_DEFINES "")
    set(MESHTASTIC_OVERLAY_LIB_PATCH_DIRS "")
    if(EXISTS "${EH_PROJECT_DIR}/meshtastic_overlay.cmake")
        include("${EH_PROJECT_DIR}/meshtastic_overlay.cmake")
    endif()

    FetchContent_Declare(meshtastic_fw
        URL https://codeload.github.com/meshtastic/firmware/tar.gz/${MESHTASTIC_COMMIT}
        URL_HASH SHA256=f594b4c3606209845f3fc76962a398133b1947c0e2aec098358f58d6ae61450b
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${core}/esphub.patch"
        ${MESHTASTIC_OVERLAY_PATCH_COMMAND})
    FetchContent_GetProperties(meshtastic_fw)
    if(NOT meshtastic_fw_POPULATED)
        FetchContent_Populate(meshtastic_fw)
    endif()
    set(fw "${meshtastic_fw_SOURCE_DIR}")

    # lib_deps: flat (name url sha256) triples.
    include("${core}/deps.cmake")
    set(lib_sources "")
    set(lib_includes "")
    list(LENGTH MESHTASTIC_LIB_DEPS dep_count)
    math(EXPR dep_last "${dep_count} - 1")
    foreach(i RANGE 0 ${dep_last} 3)
        math(EXPR j "${i} + 1")
        math(EXPR k "${i} + 2")
        list(GET MESHTASTIC_LIB_DEPS ${i} name)
        list(GET MESHTASTIC_LIB_DEPS ${j} url)
        list(GET MESHTASTIC_LIB_DEPS ${k} sha)
        set(patch "")
        set(patch_files "")
        foreach(patch_dir "${core}/patches" ${MESHTASTIC_OVERLAY_LIB_PATCH_DIRS})
            if(EXISTS "${patch_dir}/${name}.patch")
                list(APPEND patch_files "${patch_dir}/${name}.patch")
            endif()
        endforeach()
        if(patch_files)
            set(patch PATCH_COMMAND git apply --no-index --whitespace=nowarn ${patch_files})
        endif()
        FetchContent_Declare(mtlib_${name} URL "${url}" URL_HASH SHA256=${sha} ${patch})
        FetchContent_GetProperties(mtlib_${name})
        if(NOT mtlib_${name}_POPULATED)
            FetchContent_Populate(mtlib_${name})
        endif()
        set(dir "${mtlib_${name}_SOURCE_DIR}")
        # PlatformIO library layout: src/ (recursive) or Arduino 1.0 root + utility/.
        if(IS_DIRECTORY "${dir}/src")
            file(GLOB_RECURSE found "${dir}/src/*.c" "${dir}/src/*.cpp")
            list(APPEND lib_includes "${dir}/src")
        else()
            file(GLOB found "${dir}/*.c" "${dir}/*.cpp" "${dir}/utility/*.c" "${dir}/utility/*.cpp")
            list(APPEND lib_includes "${dir}")
        endif()
        list(APPEND lib_sources ${found})
    endforeach()

    # build_src_filter of arduino_base + esp32_common, plus the upstream
    # Arduino 3.x (esp32c6_base) exclusions: -<mesh/http>.
    file(GLOB_RECURSE mt_sources "${fw}/src/*.c" "${fw}/src/*.cpp")
    list(FILTER mt_sources EXCLUDE REGEX
        "/src/(platform/(portduino|nrf52|stm32wl|rp2xx0)|graphics/niche|mesh/(eth|raspihttp|http))/")
    set(variant "${fw}/variants/esp32s3/m5stack_cardputer_adv")
    set(sources ${mt_sources} ${lib_sources} ${MESHTASTIC_OVERLAY_SOURCES} "${core}/esphub_runner.cpp")
    set(includes ${MESHTASTIC_OVERLAY_INCLUDES} "${variant}" "${fw}/src" "${fw}/src/mesh"
        "${fw}/src/mesh/generated" "${fw}/src/gps" "${fw}/src/buzz" "${fw}/src/platform/esp32"
        ${lib_includes})
endif()

idf_component_register(SRCS ${sources} INCLUDE_DIRS ${includes}
    PRIV_REQUIRES nvs_flash esp_partition app_update esp_wifi esp_netif esp_event
        esp_timer driver esp_adc mbedtls spi_flash efuse)

if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    # Macros from bin/platformio-custom.py (version, BUILD_EPOCH, userPrefs.jsonc).
    # BUILD_EPOCH is fixed to the pinned commit date (2026-06-23 00:00 UTC) instead
    # of the build day so EspHub builds are reproducible.
    file(READ "${fw}/userPrefs.jsonc" user_prefs)
    string(REGEX MATCH "\"USERPREFS_RINGTONE_RTTTL\": \"([^\"]*)\"" _ "${user_prefs}")
    set(ringtone "${CMAKE_MATCH_1}")
    string(REGEX MATCH "\"USERPREFS_TZ_STRING\": \"([^\"]*)\"" _ "${user_prefs}")
    set(tz_string "${CMAKE_MATCH_1}")
    target_compile_definitions(${COMPONENT_LIB} PRIVATE
        APP_VERSION=${MESHTASTIC_VERSION_LONG}
        APP_VERSION_SHORT=${MESHTASTIC_VERSION_SHORT}
        APP_ENV=m5stack-cardputer-adv
        APP_REPO=meshtastic/firmware
        BUILD_EPOCH=1782172800
        "USERPREFS_RINGTONE_RTTTL=\"${ringtone}\""
        "USERPREFS_TZ_STRING=\"${tz_string}\""
        # [env] build_flags
        USE_THREAD_NAMES TINYGPS_OPTION_NO_CUSTOM_FIELDS PB_ENABLE_MALLOC=1 PB_VALIDATE_UTF8=1
        RADIOLIB_EXCLUDE_CC1101=1 RADIOLIB_EXCLUDE_NRF24=1 RADIOLIB_EXCLUDE_RF69=1
        RADIOLIB_EXCLUDE_SX1231=1 RADIOLIB_EXCLUDE_SX1233=1 RADIOLIB_EXCLUDE_SI443X=1
        RADIOLIB_EXCLUDE_RFM2X=1 RADIOLIB_EXCLUDE_AFSK=1 RADIOLIB_EXCLUDE_BELL=1
        RADIOLIB_EXCLUDE_HELLSCHREIBER=1 RADIOLIB_EXCLUDE_MORSE=1 RADIOLIB_EXCLUDE_RTTY=1
        RADIOLIB_EXCLUDE_SSTV=1 RADIOLIB_EXCLUDE_AX25=1 RADIOLIB_EXCLUDE_DIRECT_RECEIVE=1
        RADIOLIB_EXCLUDE_PAGER=1 RADIOLIB_EXCLUDE_FSK4=1 RADIOLIB_EXCLUDE_APRS=1
        RADIOLIB_EXCLUDE_LORAWAN=1
        MESHTASTIC_EXCLUDE_DROPZONE=1 MESHTASTIC_EXCLUDE_REPLYBOT=1
        MESHTASTIC_EXCLUDE_REMOTEHARDWARE=1 MESHTASTIC_EXCLUDE_HEALTH_TELEMETRY=1
        MESHTASTIC_EXCLUDE_POWERSTRESS=1 MESHTASTIC_EXCLUDE_GENERIC_THREAD_MODULE=1
        MESHTASTIC_EXCLUDE_POWERMON=1 MESHTASTIC_EXCLUDE_STATUS=1 MAX_THREADS=40
        # [esp32_common] build_flags (NimBLE/libpax ones dropped with those libraries)
        LOG_LOCAL_LEVEL=ESP_LOG_DEBUG CORE_DEBUG_LEVEL=ARDUHAL_LOG_LEVEL_DEBUG
        AXP_DEBUG_PORT=Serial ESP_OPENSSL_SUPPRESS_LEGACY_WARNING SERIAL_BUFFER_SIZE=4096
        SERIAL_HAS_ON_RECEIVE HAS_UDP_MULTICAST=1 CAN_RECLOCK_I2C
        # [env:m5stack-cardputer-adv]
        M5STACK_CARDPUTER_ADV
        # Upstream's own Arduino 3.x exclusions (esp32c6_base): NimBLE-Arduino 1.4,
        # libpax and the openssl-based esp32_https_server do not build on IDF 5.
        MESHTASTIC_EXCLUDE_WEBSERVER=1 MESHTASTIC_EXCLUDE_PAXCOUNTER=1
        MESHTASTIC_EXCLUDE_BLUETOOTH=1 HAS_BLUETOOTH=0
        ${MESHTASTIC_OVERLAY_DEFINES})
    target_compile_options(${COMPONENT_LIB} PRIVATE -Os -include mbedtls/error.h
        -Wno-missing-field-initializers -Wno-format -Wno-unused-variable
        -Wno-unused-but-set-variable -Wno-unused-function -Wno-deprecated-declarations
        -Wno-sign-compare -Wno-unused-parameter -Wno-type-limits -Wno-maybe-uninitialized
        -Wno-implicit-fallthrough -Wno-unused-const-variable -Wno-misleading-indentation
        -Wno-error -Wno-error=all -Wno-error=extra -Wno-address -Wno-overloaded-virtual
        -Wno-cpp -Wno-narrowing -Wno-unused-value -Wno-parentheses
        -Wno-array-bounds -Wno-stringop-overflow -Wno-stringop-truncation
        -Wno-format-truncation -Wno-dangling-pointer -Wno-use-after-free -Wno-uninitialized
        -Wno-nonnull -Wno-enum-int-mismatch -Wno-calloc-transposed-args -Wno-comment
        "$<$<COMPILE_LANGUAGE:CXX>:-std=gnu++17;-Wno-reorder;-Wno-class-memaccess>"
        "$<$<COMPILE_LANGUAGE:C>:-Wno-pointer-sign;-Wno-old-style-declaration>")
endif()
