# Build WuSiYu/M5Cardputer-UserDemo-Plus (CardputerADV branch) from pinned upstream source.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(userdemo_plus_src
        URL https://codeload.github.com/WuSiYu/M5Cardputer-UserDemo-Plus/tar.gz/2bfbc389feca8d10e94664eae87ee98e59c39c62
        URL_HASH SHA256=57cb3110223ea0186a1ebc1fdee0bba3b0fc07ead12209d536007b124f229818
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(userdemo_plus_src)
    if(NOT userdemo_plus_src_POPULATED)
        FetchContent_Populate(userdemo_plus_src)
    endif()
    set(demo "${userdemo_plus_src_SOURCE_DIR}/main")
    file(GLOB_RECURSE sources
        "${demo}/hal/*.c" "${demo}/hal/*.cc" "${demo}/hal/*.cpp"
        "${demo}/apps/*.c" "${demo}/apps/*.cc" "${demo}/apps/*.cpp")
    list(APPEND sources "${demo}/main.cpp")
    set_source_files_properties("${demo}/main.cpp" PROPERTIES COMPILE_DEFINITIONS "app_main=userdemo_plus_main")
    set(includes
        "${demo}"
        "${demo}/assets"
        "${demo}/hal"
        "${demo}/apps"
        "${demo}/apps/app_repl/PikaScript/pikascript-api"
        "${demo}/apps/app_repl/PikaScript/pikascript-core")
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES
        eh_agent
        driver
        esp_wifi
        esp_netif
        esp_event
        esp_hid
        bt
        fatfs
        sdmmc
        esp_timer
        nvs_flash
        lwip
)
