# Native ESP-IDF integration. All archives are immutable and hash-checked.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(m5tuna_src
        URL https://codeload.github.com/d4rkmen/M5Tuna/tar.gz/1b7930ea93dcc63a12a40ac6f418fbea87f8c065
        URL_HASH SHA256=08ca6f4da356e9c5c91cb9cfed62b6ef47afcb2d253f028f3eaef9d001766b25)
    # Upstream .gitmodules names these forks but its tree contains no gitlinks.
    # Q is header-only; compile the real DSP and infra headers, not a substitute.
    FetchContent_Declare(m5tuna_q
        URL https://codeload.github.com/joulupukki/q/tar.gz/3048b9e489135ec13fd2b3fb3f80b3ae755fbdda
        URL_HASH SHA256=89f04f938da84bc91d6a9b4cc03f8d896b4e034ea44d02fd320b6c05a8b92738)
    FetchContent_Declare(m5tuna_infra
        URL https://codeload.github.com/joulupukki/q-infra/tar.gz/ecd71d47f3c47368d4d51cecd2ebae48a4843e0e
        URL_HASH SHA256=e0db636167af25e08d53edb8defe9727ab0fbebe0ea9fc3fb339bd6195738237)
    foreach(dep m5tuna_src m5tuna_q m5tuna_infra)
        FetchContent_GetProperties(${dep})
        if(NOT ${dep}_POPULATED)
            FetchContent_Populate(${dep})
        endif()
    endforeach()
    set(tuna "${m5tuna_src_SOURCE_DIR}")
    set(lgfx "${tuna}/components/LovyanGFX/src")
    file(GLOB_RECURSE sources "${tuna}/main/app/*.c" "${tuna}/main/app/*.cpp"
        "${tuna}/main/hal/*.c" "${tuna}/main/hal/*.cpp")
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
    list(APPEND sources ${display_sources} "${tuna}/main/main.cpp" "${tuna}/main/pitch_detector_task.cpp")
    set_source_files_properties("${tuna}/main/main.cpp" PROPERTIES COMPILE_DEFINITIONS "app_main=m5tuna_native_main")
    # Q's fast_inverse type-puns IEEE754 floats via integer references.
    # Keep its established algorithm without GCC strict-aliasing assumptions.
    set_source_files_properties("${tuna}/main/pitch_detector_task.cpp" PROPERTIES
        COMPILE_OPTIONS "-fno-strict-aliasing")
    set(includes "${tuna}/main" "${tuna}/main/hal" "${lgfx}"
        "${m5tuna_q_SOURCE_DIR}/q_lib/include" "${m5tuna_infra_SOURCE_DIR}/include")
    file(STRINGS "${tuna}/version.txt" tuna_version LIMIT_COUNT 1)
endif()
idf_component_register(SRCS ${sources} INCLUDE_DIRS ${includes}
    PRIV_REQUIRES esp_adc driver esp_timer esp_lcd nvs_flash efuse)
# HAVE_WIFI is deliberately not enabled: the upstream has no active Wi-Fi owner.
target_compile_definitions(${COMPONENT_LIB} PRIVATE HAVE_MIC BUILD_NUMBER="${tuna_version}")
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_20)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers
    -Wno-deprecated-declarations -Wno-unused-variable -Wno-unused-function)
