// SPDX-License-Identifier: MIT
#include <string.h>
#include "py/runtime.h"
#include "eh_agent.h"
// Only called on the interpreter task, never from SDK/event callbacks.
static mp_obj_t saved_password(mp_obj_t ssid_obj) {
    const char *ssid = mp_obj_str_get_str(ssid_obj);
    eh_wifi_config_t configs[EH_WIFI_MAX];
    int count = eh_wifi_list(configs, EH_WIFI_MAX);
    mp_obj_t result = mp_obj_new_str("", 0);
    for (int i = 0; i < count; ++i) {
        if (strcmp(ssid, configs[i].ssid) == 0) {
            result = mp_obj_new_str(configs[i].password, strlen(configs[i].password));
            break;
        }
    }
    memset(configs, 0, sizeof(configs));
    return result;
}
static MP_DEFINE_CONST_FUN_OBJ_1(saved_password_obj, saved_password);
static const mp_rom_map_elem_t globals_table[] = {
    {MP_ROM_QSTR(MP_QSTR___name__), MP_ROM_QSTR(MP_QSTR_eh_native)},
    {MP_ROM_QSTR(MP_QSTR_saved_password), MP_ROM_PTR(&saved_password_obj)},
};
static MP_DEFINE_CONST_DICT(module_globals, globals_table);
const mp_obj_module_t eh_native_module = {
    .base = { &mp_type_module }, .globals = (mp_obj_dict_t *)&module_globals,
};
MP_REGISTER_MODULE(MP_QSTR_eh_native, eh_native_module);
