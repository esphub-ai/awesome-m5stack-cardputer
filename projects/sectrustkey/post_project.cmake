# Managed M5Unified 0.2.13 has a -Werror=maybe-uninitialized warning in optional PowerHub RTC code,
# and upstream SecTrustKey components trigger GCC 14 -Werror=stringop-truncation / format-truncation.
idf_build_get_property(_stk_components BUILD_COMPONENTS)
foreach(_stk_comp ${_stk_components})
    if(_stk_comp MATCHES "m5unified|m5gfx")
        idf_component_get_property(_stk_lib ${_stk_comp} COMPONENT_LIB)
        if(TARGET ${_stk_lib})
            target_compile_options(${_stk_lib} PRIVATE -Wno-error=maybe-uninitialized)
        endif()
    elseif(_stk_comp MATCHES "^(platform|fido|board|tinycbor)$")
        idf_component_get_property(_stk_lib ${_stk_comp} COMPONENT_LIB)
        if(TARGET ${_stk_lib})
            target_compile_options(${_stk_lib} PRIVATE
                -Wno-error=stringop-truncation
                -Wno-error=format-truncation
                -Wno-error=maybe-uninitialized)
        endif()
    endif()
endforeach()

# Ensure esp-tls and eh_agent link against SecTrustKey's custom mbedtls component
# (including its TLS/DRBG/entropy/net_sockets objects and minimal PSA SHA-256 bridge).
idf_component_get_property(_stk_mbedtls_lib mbedtls COMPONENT_LIB)
idf_component_get_property(_stk_esptls_lib esp-tls COMPONENT_LIB)
idf_component_get_property(_stk_eh_lib eh_agent COMPONENT_LIB)
if(TARGET ${_stk_mbedtls_lib})
    target_sources(${_stk_mbedtls_lib} PRIVATE "${EH_PROJECT_DIR}/shims/psa_sha256_shim.c")
    if(TARGET ${_stk_esptls_lib})
        target_link_libraries(${_stk_esptls_lib} PRIVATE ${_stk_mbedtls_lib})
    endif()
    if(TARGET ${_stk_eh_lib})
        target_link_libraries(${_stk_eh_lib} PRIVATE ${_stk_mbedtls_lib})
    endif()
endif()
