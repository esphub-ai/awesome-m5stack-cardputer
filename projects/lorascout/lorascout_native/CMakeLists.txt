# Build meister5/lorascout from pinned upstream source as an Arduino-as-component app.
# Upstream is PlatformIO/Arduino; the user explicitly requested this port, so the
# pinned arduino-esp32 3.x component replaces PlatformIO's arduino-esp32 2.x core.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(lorascout_src
        URL https://codeload.github.com/meister5/lorascout/tar.gz/66e76fb8c333baeffcfb6bfd87e2ed8339dbfd1a
        URL_HASH SHA256=f3b2effc3e05f536aeb0ca58f7a45a189dbf8468617224c560940e25163b9871
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    # M5Cardputer 1.1.1 (the PlatformIO registry release matching upstream's
    # ^1.0.3 constraint) provides the ADV TCA8418 keyboard reader.
    FetchContent_Declare(m5cardputer_src
        URL https://codeload.github.com/m5stack/M5Cardputer/tar.gz/e0232804763d3e42d7e9be90e43cf6e1c9e7565b
        URL_HASH SHA256=6f9f80a019c9362f0f432e43e4a778786c429c1baa1d1cf6ffda468874896ef7)
    foreach(dep lorascout_src m5cardputer_src)
        FetchContent_GetProperties(${dep})
        if(NOT ${dep}_POPULATED)
            FetchContent_Populate(${dep})
        endif()
    endforeach()
    set(ls "${lorascout_src_SOURCE_DIR}")
    set(m5c "${m5cardputer_src_SOURCE_DIR}/src")
    file(GLOB sources
        "${ls}/lib/core/*.cpp"
        "${ls}/src/app/*.cpp"
        "${ls}/src/hal/*.cpp")
    file(GLOB_RECURSE m5c_sources "${m5c}/*.cpp")
    list(APPEND sources ${m5c_sources} "${ls}/src/main.cpp" "lorascout_entry.cpp")
    set(includes "${ls}/lib/core" "${ls}/src" "${m5c}")
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES
        driver
        esp_timer
        nvs_flash
)
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    # Upstream builds with -Wall -Wextra but without -Werror. On Xtensa,
    # uint32_t is "long unsigned int", so its "%x"/"%u" formats only warn (both
    # types are 32-bit), and RadioLib 7.2.1's headers trip GCC 14's
    # -Woverloaded-virtual. Keep both visible without failing the build.
    target_compile_options(${COMPONENT_LIB} PRIVATE -std=gnu++17 -Wno-error=format
        -Wno-error=overloaded-virtual -Wno-unused-parameter -Wno-missing-field-initializers)
endif()
