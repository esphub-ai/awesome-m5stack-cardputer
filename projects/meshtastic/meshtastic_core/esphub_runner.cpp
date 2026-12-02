// SPDX-License-Identifier: GPL-3.0-or-later
// Runs upstream Meshtastic setup()/loop() like arduino-esp32's loopTask, but from
// the EspHub app_main after Esc recovery and eh_agent_start() (AUTOSTART is off).
#include <Arduino.h>

void setup();
void loop();

extern "C" void meshtastic_main(void)
{
    initArduino();
    setup();
    for (;;) {
        loop();
        if (serialEventRun) serialEventRun();
    }
}
