# Build RuView ESP32 CSI Node from pinned upstream source.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(ruview_src
        URL https://codeload.github.com/ruvnet/RuView/tar.gz/20fba4d97bb718f3f5a8e165ad810442d481443e
        URL_HASH SHA256=07b676cd6392ac409c70fe804d43fd550ebf5357445bbc74d41bab14500d072b
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(ruview_src)
    if(NOT ruview_src_POPULATED)
        FetchContent_Populate(ruview_src)
    endif()
    set(csi_main "${ruview_src_SOURCE_DIR}/firmware/esp32-csi-node/main")
    set(sources
        "${csi_main}/main.c"
        "${csi_main}/csi_collector.c"
        "${csi_main}/config_api.c"
        "${csi_main}/config_rules.c"
        "${csi_main}/node_log.c"
        "${csi_main}/thermal.c"
        "${csi_main}/stream_sender.c"
        "${csi_main}/nvs_config.c"
        "${csi_main}/serial_onboarding.c"
        "${csi_main}/serial_onboarding_protocol.c"
        "${csi_main}/edge_processing.c"
        "${csi_main}/ota_update.c"
        "${csi_main}/ota_health.c"
        "${csi_main}/power_mgmt.c"
        "${csi_main}/wasm_runtime.c"
        "${csi_main}/wasm_upload.c"
        "${csi_main}/rvf_parser.c"
        "${csi_main}/mmwave_sensor.c"
        "${csi_main}/swarm_bridge.c"
        "${csi_main}/rv_radio_ops_esp32.c"
        "${csi_main}/rv_feature_state.c"
        "${csi_main}/rv_mesh.c"
        "${csi_main}/adaptive_controller.c"
        "${csi_main}/c6_twt.c"
        "${csi_main}/c6_timesync.c"
        "${csi_main}/c6_lp_core.c"
        "${csi_main}/c6_antenna_select.c"
        "${csi_main}/c6_sync_espnow.c"
        "${csi_main}/c6_softap_he.c"
        "${csi_main}/node_mdns.c"
    )
    set_source_files_properties("${csi_main}/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=ruview_csi_main")
    set(includes "${csi_main}")
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES
        eh_agent
        esp_wifi
        esp_netif
        esp_event
        nvs_flash
        app_update
        esp_http_server
        esp_http_client
        esp_app_format
        esp_timer
        fatfs
        wear_levelling
        espcoredump
        esp_pm
        esp_driver_uart
        esp_driver_gpio
        esp_driver_spi
        esp_driver_i2c
        driver
        lwip
        mbedtls
        efuse
        json
)
