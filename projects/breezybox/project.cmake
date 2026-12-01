# Populate pinned BreezyBox upstream before project() so ESP-IDF discovers its components.
include(FetchContent)
FetchContent_Declare(breezybox_src
    URL https://codeload.github.com/chrisdiana/breezybox-cardputer/tar.gz/0a168b28b255a90d852b823957af42303a8cda29
    URL_HASH SHA256=58302fd70fbeffa3566c6c9e2f00133d448507cc14e879a9be6923427eeef51c
    PATCH_COMMAND git apply --no-index --whitespace=nowarn "${EH_PROJECT_DIR}/esphub.patch")
FetchContent_GetProperties(breezybox_src)
if(NOT breezybox_src_POPULATED)
    FetchContent_Populate(breezybox_src)
endif()

if(EH_BOARD_ID STREQUAL "m5stack/cardputer-adv")
    set(BREEZY_BOARD "cardputer-adv" CACHE STRING "Target BreezyBox board" FORCE)
    add_compile_definitions(
        BREEZY_BOARD_CARDPUTER=1
        BREEZY_BOARD_CARDPUTER_ADV=1
        BREEZY_DISPLAY_COLS=40
        BREEZY_DISPLAY_ROWS=16
        BREEZY_VTERM_COLS=40
        BREEZY_VTERM_ROWS=16
        BREEZY_VTERM_COUNT=2
        BREEZY_VTERM_SCROLLBACK_LINES=96
    )
else()
    set(BREEZY_BOARD "cardputer" CACHE STRING "Target BreezyBox board" FORCE)
    add_compile_definitions(
        BREEZY_BOARD_CARDPUTER=1
        BREEZY_BOARD_CARDPUTER_UNIVERSAL=1
        BREEZY_DISPLAY_COLS=40
        BREEZY_DISPLAY_ROWS=16
        BREEZY_VTERM_COLS=40
        BREEZY_VTERM_ROWS=16
        BREEZY_VTERM_COUNT=2
        BREEZY_VTERM_SCROLLBACK_LINES=96
    )
endif()

set(BREEZYBOX_SRC_DIR "${breezybox_src_SOURCE_DIR}" CACHE PATH "BreezyBox upstream source dir" FORCE)
list(APPEND EXTRA_COMPONENT_DIRS
    "${BREEZYBOX_SRC_DIR}/breezybox-cardputer"
    "${BREEZYBOX_SRC_DIR}/breezybox-firmware/components"
)
