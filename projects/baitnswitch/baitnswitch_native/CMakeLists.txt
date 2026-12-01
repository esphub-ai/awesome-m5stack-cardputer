# Pinned native ESP-IDF upstream application (MIT).
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(baitnswitch_src
        URL https://codeload.github.com/integerQuant/baitnswitch/tar.gz/6908419ef2dce71cb43e6c2d52a0c3afc47c9493
        URL_HASH SHA256=c3270cf9c58e14373a1685ed128589a3a9b6e1c86fcfa1e57df3d5536288dbbe)
    FetchContent_GetProperties(baitnswitch_src)
    if(NOT baitnswitch_src_POPULATED)
        FetchContent_Populate(baitnswitch_src)
    endif()
    set(up "${baitnswitch_src_SOURCE_DIR}/main")
    set(sources
        "${up}/app/app.c"
        "${up}/backend/backend.c"
        "${up}/backend/rcm_usb.c"
        "${up}/backend/rcm_exploit.c"
        "${up}/backend/intermezzo.c"
        "${up}/config/app_config.c"
        "${up}/diagnostics/diagnostics.c"
        "${up}/logging/bs_log.c"
        "${up}/platform/platform.c"
        "${up}/policy/policy.c"
        "${up}/storage/storage.c"
        "${up}/transfer/transfer.c"
        "${up}/ui/ui.c"
        "${up}/usb_host/usb_host_mgr.c")
    set(includes
        "${up}"
        "${up}/app"
        "${up}/backend"
        "${up}/config"
        "${up}/diagnostics"
        "${up}/logging"
        "${up}/platform"
        "${up}/policy"
        "${up}/storage"
        "${up}/transfer"
        "${up}/ui"
        "${up}/usb_host")
endif()

idf_component_register(
    SRCS ${sources}
    INCLUDE_DIRS ${includes}
    PRIV_REQUIRES driver esp_adc esp_lcd esp_timer fatfs freertos mbedtls sdmmc usb)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-deprecated-declarations -Wno-unused-function)
