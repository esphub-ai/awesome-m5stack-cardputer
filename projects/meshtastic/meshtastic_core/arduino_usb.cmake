# Upstream env: board m5stack-stamps3 (ARDUINO_USB_MODE=1) + ARDUINO_USB_CDC_ON_BOOT=1,
# i.e. Arduino `Serial` is the ESP32-S3 USB Serial/JTAG port (Meshtastic serial API).
# The Arduino component must be compiled with the same macros as its users.
idf_build_get_property(_mt_components BUILD_COMPONENTS)
if(espressif__arduino-esp32 IN_LIST _mt_components)
    idf_component_get_property(_mt_arduino espressif__arduino-esp32 COMPONENT_LIB)
    target_compile_definitions(${_mt_arduino} PUBLIC ARDUINO_USB_MODE=1 ARDUINO_USB_CDC_ON_BOOT=1)
endif()
