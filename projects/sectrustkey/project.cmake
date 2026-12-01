# Populate pinned SecTrustKey upstream before project() so ESP-IDF discovers its components.
include(FetchContent)
FetchContent_Declare(sectrustkey_src
    URL https://codeload.github.com/TakMashhido/SecTrustKey/tar.gz/97cb168cf991385a382a15023d2cdce62dd82a49
    URL_HASH SHA256=bbe0b57cc5dbb9480647c4c2acd2c1ff7e01ed189f312f75727140d1b0f890d0
    PATCH_COMMAND git apply --no-index --whitespace=nowarn "${EH_PROJECT_DIR}/esphub.patch")
FetchContent_GetProperties(sectrustkey_src)
if(NOT sectrustkey_src_POPULATED)
    FetchContent_Populate(sectrustkey_src)
endif()

set(SECTRUSTKEY_SRC_DIR "${sectrustkey_src_SOURCE_DIR}" CACHE PATH "SecTrustKey source dir" FORCE)
set(CARDPUTER_ADV ON CACHE BOOL "Build Cardputer ADV port" FORCE)
set(STK_COMPONENTS fido)
set(USB_ITF_HID 1 CACHE BOOL "" FORCE)
set(USB_ITF_CCID 1 CACHE BOOL "" FORCE)
set(ENABLE_OATH_APP ON CACHE BOOL "" FORCE)
set(ENABLE_OTP_APP ON CACHE BOOL "" FORCE)
set(ENABLE_OPENPGP_APP ON CACHE BOOL "" FORCE)

add_compile_definitions(CARDPUTER_ADV=1 ENABLE_OPENPGP_APP=1)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wno-error=maybe-uninitialized")
set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -Wno-error=maybe-uninitialized")

set(SDKCONFIG_DEFAULTS "${CMAKE_SOURCE_DIR}/sdkconfig.defaults")
include("${SECTRUSTKEY_SRC_DIR}/platform/platform_import.cmake")
list(APPEND EXTRA_COMPONENT_DIRS "${SECTRUSTKEY_SRC_DIR}/board")

set(SOURCES
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cardputer_credentials.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/fido.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/object_authorization.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/object_provider.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/resident_container.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/files.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cmd_register.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cmd_authenticate.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cmd_version.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_reset.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_get_info.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_make_credential.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/event.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/known_apps.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_client_pin.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/credential.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_get_assertion.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_selection.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_cred_mgmt.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_config.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_vendor.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/fido_vault.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/cbor_large_blobs.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/management.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/defs.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/oath_container.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/oath.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/stk_totp.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/otp_container.c"
    "${SECTRUSTKEY_SRC_DIR}/apps/fido/otp.c"
)
foreach(_f openpgp object_provider key_container openpgp_vault piv
           cmd_select cmd_get_data cmd_verify cmd_put_data cmd_select_data
           cmd_import_data cmd_version cmd_change_pin cmd_mse cmd_internal_aut
           cmd_challenge cmd_activate_file cmd_terminate_df cmd_pso
           cmd_keypair_gen cmd_reset_retry do stk_isolation)
    list(APPEND SOURCES "${SECTRUSTKEY_SRC_DIR}/apps/openpgp/${_f}.c")
endforeach()
foreach(_f cmd_version cmd_select cmd_get_serial cmd_verify cmd_get_data
           cmd_get_metadata cmd_authenticate cmd_asym_keygen cmd_put_data
           cmd_set_mgmkey cmd_move_key cmd_change_pin cmd_reset_retry
           cmd_set_retries cmd_reset cmd_attestation cmd_import_asym)
    list(APPEND SOURCES "${SECTRUSTKEY_SRC_DIR}/apps/piv/${_f}.c")
endforeach()

SET_BUILD_NUMBER("${SECTRUSTKEY_SRC_DIR}")
SET_VERSION(ver_major ver_minor "${SECTRUSTKEY_SRC_DIR}/apps/fido/version.h")
