// SPDX-License-Identifier: MIT
// Runs the pinned upstream Arduino sketch (src/main.cpp: setup()/loop() and
// SET_LOOP_TASK_STACK_SIZE) with arduino-esp32 as an ESP-IDF component.
#include <Arduino.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void setup();
void loop();

namespace {

void meshTerminalLoopTask(void*)
{
    setup();
    for (;;) {
        loop();
        if (serialEventRun) {
            serialEventRun();
        }
    }
}

}  // namespace

// initArduino() is intentionally not called: on ESP_ERR_NVS_NO_FREE_PAGES /
// ESP_ERR_NVS_NEW_VERSION_FOUND it erases the whole default NVS partition,
// which EspHub shares with the Launcher. eh_agent_start() has already
// initialized that NVS without erasing it; the remaining initArduino() steps
// (PSRAM, app rollback, Bluetooth memory release, weak init hooks) are unused
// in this no-PSRAM, no-rollback, Bluetooth-disabled build.
extern "C" void mesh_terminal_main(void)
{
    // Same task shape as arduino-esp32's loopTask, using the 32 KiB stack the
    // upstream sketch requests for Codec2 (getArduinoLoopTaskStackSize()).
    const BaseType_t created = xTaskCreatePinnedToCore(
        meshTerminalLoopTask, "loopTask", getArduinoLoopTaskStackSize(), nullptr, 1, nullptr,
        ARDUINO_RUNNING_CORE);
    configASSERT(created == pdPASS);
}
