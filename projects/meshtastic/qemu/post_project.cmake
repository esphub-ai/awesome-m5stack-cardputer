# Simulation only: QEMU has no USB Serial/JTAG model, so route Arduino `Serial`
# (Meshtastic logs and serial API) to UART0 instead of the release USB CDC.
idf_build_get_property(_mt_components BUILD_COMPONENTS)
if(espressif__arduino-esp32 IN_LIST _mt_components)
    idf_component_get_property(_mt_arduino espressif__arduino-esp32 COMPONENT_LIB)
    target_compile_definitions(${_mt_arduino} PUBLIC ARDUINO_USB_MODE=1 ARDUINO_USB_CDC_ON_BOOT=0)
endif()

# Simulation only: QEMU models neither the SAR ADC, RMT nor I2S. IDF's ADC
# self-calibration constructor, Arduino's blocking rmtWrite() (NeoPixel status
# LED) and the key-press beep (an RTTTL tone pumped into I2S from the main loop)
# would wait forever for hardware that is not there, so all three become no-ops
# (see overlay/qemu_sim.cpp). Release builds keep the real implementations.
idf_build_get_property(_mt_exe EXECUTABLE)
target_link_options(${_mt_exe} PRIVATE "-Wl,--wrap=adc_calc_hw_calibration_code" "-Wl,--wrap=rmtWrite" "-Wl,--wrap=i2s_write")
