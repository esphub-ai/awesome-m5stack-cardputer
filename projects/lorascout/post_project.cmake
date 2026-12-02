# Upstream lorascout drives the SX1262 through RadioLib's Arduino HAL
# (Module(..., SPIClass&)), as it does under PlatformIO. The registry RadioLib
# component is built without Arduino and excludes src/hal, so compile it in the
# same Arduino mode as the application and add the Arduino HAL source.
idf_component_get_property(_ls_radiolib jgromes__radiolib COMPONENT_LIB)
idf_component_get_property(_ls_radiolib_dir jgromes__radiolib COMPONENT_DIR)
idf_component_get_property(_ls_arduino espressif__arduino-esp32 COMPONENT_LIB)
if(NOT TARGET "${_ls_radiolib}" OR NOT TARGET "${_ls_arduino}")
    message(FATAL_ERROR "lorascout requires the jgromes__radiolib and espressif__arduino-esp32 components")
endif()
target_link_libraries(${_ls_radiolib} PRIVATE ${_ls_arduino})
target_sources(${_ls_radiolib} PRIVATE "${_ls_radiolib_dir}/src/hal/Arduino/ArduinoHal.cpp")
target_compile_options(${_ls_radiolib} PRIVATE -Wno-error=overloaded-virtual)
