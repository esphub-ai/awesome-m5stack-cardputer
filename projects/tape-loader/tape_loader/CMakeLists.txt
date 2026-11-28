# Build Cardputer 8-Bit Tape Loader from pinned upstream source.
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    include(FetchContent)
    FetchContent_Declare(tape_loader_src
        URL https://codeload.github.com/slowlane112/Cardputer_8_Bit_Tape_Loader/tar.gz/40bdeda4c30b8d7b74e28b87ab0cea68277718d6
        URL_HASH SHA256=f502ee153af245b6056a3226c157fe13549db8938dd41be20fdcc27c9975c613
        PATCH_COMMAND git apply --no-index --whitespace=nowarn "${CMAKE_CURRENT_LIST_DIR}/esphub.patch")
    FetchContent_GetProperties(tape_loader_src)
    if(NOT tape_loader_src_POPULATED)
        FetchContent_Populate(tape_loader_src)
    endif()
    set(src_dir "${tape_loader_src_SOURCE_DIR}/main")
    file(GLOB sources "${src_dir}/*.c")
    set_source_files_properties("${src_dir}/main.c" PROPERTIES COMPILE_DEFINITIONS "app_main=tape_loader_main")
    set(includes "${src_dir}")
endif()

idf_component_register(
    SRCS ${sources}
    PRIV_INCLUDE_DIRS ${includes}
    PRIV_REQUIRES eh_agent esp_lcd driver fatfs vfs esp_timer nvs_flash esp_adc
)
