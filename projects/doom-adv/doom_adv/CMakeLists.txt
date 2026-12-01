# Native ESP-IDF source integration; no Arduino framework and no bundled game data.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(doom_adv_src
        URL https://codeload.github.com/zspuspoki/CardPuterAdvancedDoom/tar.gz/64ca89862472a2cdbdc5d57a8094c19ab4f2f9a5
        URL_HASH SHA256=25cc03d704ca33b8fd9660405ced6663fc7ab9452bec3c822205384d052a53db
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(doom_adv_src)
    if(NOT doom_adv_src_POPULATED)
        FetchContent_Populate(doom_adv_src)
    endif()
    set(doom "${doom_adv_src_SOURCE_DIR}")
    set(engine "${doom}/components/GBADoom")
    set(lgfx "${doom}/components/LovyanGFX/src")
    file(GLOB_RECURSE sources "${engine}/source/*.c")
    # Upstream's IWAD and its C-array wrapper are intentionally NOT distributed.
    list(FILTER sources EXCLUDE REGEX "/iwad/|/(doom_iwad|m_recip)\\.c$")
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
    list(APPEND sources ${display_sources} "${doom}/main/main.cpp"
        "${doom}/main/tca8418.c" "${doom}/main/libc_wrap.c")
    set_source_files_properties("${doom}/main/main.cpp" PROPERTIES
        COMPILE_DEFINITIONS "app_main=doom_adv_main")
    set(includes "${doom}/main" "${engine}/include" "${lgfx}")
endif()

idf_component_register(SRCS ${sources} INCLUDE_DIRS ${includes}
    PRIV_INCLUDE_DIRS "${EH_PROJECT_DIR}"
    REQUIRES mbedtls
    PRIV_REQUIRES driver esp_timer esp_partition spi_flash fatfs sdmmc nvs_flash
        esp_lcd efuse esp_event esp_netif)
# Legacy PrBoom/GBA engine and the pinned display driver predate current GCC.
# Keep warning relaxation scoped to upstream code, not our entrypoint/loader.
target_compile_options(${COMPONENT_LIB} PRIVATE -Os
    -Wno-unused-variable -Wno-unused-but-set-variable -Wno-unused-but-set-parameter
    -Wno-unused-value -Wno-implicit-fallthrough -Wno-maybe-uninitialized
    -Wno-char-subscripts -Wno-unused-const-variable -Wno-missing-field-initializers
    -Wno-stringop-truncation -Wno-format-truncation -Wno-format-overflow
    -Wno-misleading-indentation -Wno-type-limits
    -Wno-int-to-pointer-cast -Wno-parentheses -Wno-address
    -Wno-nonnull -Wno-sizeof-pointer-div -Wno-switch
    -Wno-uninitialized -Wno-attributes -Wno-overflow -Wno-deprecated-declarations
    -Wno-unused-function -Wno-cast-function-type
    -Wno-write-strings -Wno-dangling-pointer -Wno-error=format
    "$<$<COMPILE_LANGUAGE:C>:-Wno-pointer-sign;-Wno-duplicate-decl-specifier;-Wno-implicit-function-declaration;-Wno-discarded-qualifiers;-Wno-incompatible-pointer-types>")
