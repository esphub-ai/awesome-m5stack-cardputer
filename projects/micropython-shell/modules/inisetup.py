# SPDX-License-Identifier: MIT
# Generic MicroPython setup assumes exclusive flash ownership. EspHub does not.
def setup():
    raise OSError("Generic setup disabled: use the safe Shell boot mount; existing data is preserved")
