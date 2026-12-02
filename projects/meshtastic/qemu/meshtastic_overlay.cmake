# Simulation only: mirror the ST7789 pixel stream to QEMU's virtual RGB panel and
# feed host keys (GDB mailbox) into Meshtastic's InputBroker. Never used by release builds.
list(APPEND MESHTASTIC_OVERLAY_SOURCES "${EH_PROJECT_DIR}/overlay/qemu_sim.cpp")
list(APPEND MESHTASTIC_OVERLAY_DEFINES MESHTASTIC_QEMU_SIM=1)
if(DEFINED ENV{MESHTASTIC_QEMU_DUMP_AFTER_MS})
    # Debug aid: print every task backtrace after this many milliseconds.
    set_source_files_properties("${EH_PROJECT_DIR}/overlay/qemu_sim.cpp" PROPERTIES
        COMPILE_DEFINITIONS MESHTASTIC_QEMU_DUMP_AFTER_MS=$ENV{MESHTASTIC_QEMU_DUMP_AFTER_MS})
endif()
list(APPEND MESHTASTIC_OVERLAY_LIB_PATCH_DIRS "${EH_PROJECT_DIR}/libpatches")
