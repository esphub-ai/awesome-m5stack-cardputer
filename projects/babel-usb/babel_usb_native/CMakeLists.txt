# Pinned native ESP-IDF upstream application (MIT) + pinned TinyUSB MTP submodule (MIT).
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(babel_usb_src
        URL https://codeload.github.com/BenjaminAddison/babel-USB-Cardputer/tar.gz/2d4e51e16c5edb219af053be1c7a72b09f7e50cd
        URL_HASH SHA256=83c5265eab870e42fccd45b67b49e68625530747b4300ba08c725cb4cc3d236e
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_Declare(babel_tinyusb_src
        URL https://codeload.github.com/RigoLigoRLC/espressif-tinyusb-component/tar.gz/db3c264587fe807d43fbd6b8270ca98936e507c7
        URL_HASH SHA256=e6290ecfd2d340c3291464f5e81546cc4ec007c418272cc00404874c3d202559)
    foreach(dep babel_usb_src babel_tinyusb_src)
        FetchContent_GetProperties(${dep})
        if(NOT ${dep}_POPULATED)
            FetchContent_Populate(${dep})
        endif()
    endforeach()

    set(up "${babel_usb_src_SOURCE_DIR}/firmware")
    set(tusb "${babel_tinyusb_src_SOURCE_DIR}")

    file(GLOB_RECURSE app_sources "${up}/src/*.c")
    set(tusb_sources
        "${tusb}/src/class/cdc/cdc_device.c"
        "${tusb}/src/class/hid/hid_device.c"
        "${tusb}/src/class/midi/midi_device.c"
        "${tusb}/src/class/msc/msc_device.c"
        "${tusb}/src/class/mtp/mtp_device.c"
        "${tusb}/src/class/vendor/vendor_device.c"
        "${tusb}/src/class/audio/audio_device.c"
        "${tusb}/src/class/video/video_device.c"
        "${tusb}/src/class/bth/bth_device.c"
        "${tusb}/src/class/usbtmc/usbtmc_device.c"
        "${tusb}/src/class/net/ecm_rndis_device.c"
        "${tusb}/lib/networking/rndis_reports.c"
        "${tusb}/src/class/net/ncm_device.c"
        "${tusb}/src/class/dfu/dfu_device.c"
        "${tusb}/src/class/dfu/dfu_rt_device.c"
        "${tusb}/src/portable/synopsys/dwc2/dcd_dwc2.c"
        "${tusb}/src/portable/synopsys/dwc2/dwc2_common.c"
        "${tusb}/src/common/tusb_fifo.c"
        "${tusb}/src/device/usbd_control.c"
        "${tusb}/src/device/usbd.c"
        "${tusb}/src/tusb.c")

    set(sources ${app_sources} ${tusb_sources})
    set_source_files_properties("${up}/src/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=babel_usb_native_main")
    set_source_files_properties("${tusb}/src/device/usbd.c" PROPERTIES COMPILE_OPTIONS "-Wno-type-limits")

    idf_component_get_property(freertos_include freertos ORIG_INCLUDE_PATH)
    set(includes
        "${up}/include"
        "${up}/src"
        "${up}/src/screen"
        "${tusb}/src"
        "${tusb}/src/device"
        "${tusb}/lib/networking"
        "${freertos_include}")
endif()

idf_component_register(
    SRCS ${sources}
    INCLUDE_DIRS ${includes}
    PRIV_REQUIRES esp_lcd driver esp_driver_ledc esp_driver_gpio esp_driver_spi
        esp_driver_i2c esp_adc esp_timer nvs_flash spi_flash usb esp_netif)

target_compile_definitions(${COMPONENT_LIB} PRIVATE CFG_TUSB_MCU=OPT_MCU_ESP32S3)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-deprecated-declarations -Wno-unused-function -Wno-unused-variable)
