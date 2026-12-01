# Upstream workaround for GCC ICE in esp_lcd on some toolchain builds.
idf_component_get_property(_m5mc5_esp_lcd_lib esp_lcd COMPONENT_LIB)
if(_m5mc5_esp_lcd_lib)
    target_compile_options(${_m5mc5_esp_lcd_lib} PRIVATE -O1)
endif()
