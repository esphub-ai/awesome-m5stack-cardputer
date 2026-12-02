// SPDX-License-Identifier: MIT
// EspHub entry for the Arduino-as-component build of meister5/lorascout.
//
// CONFIG_AUTOSTART_ARDUINO is off, so nothing runs upstream's setup()/loop()
// for us. Recreate Arduino's loopTask (core 1) so upstream's split holds:
// its sampler task is pinned to core 0, while UI, keys and microSD writes run
// on core 1.
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void setup();
void loop();

namespace {
constexpr uint32_t kLoopStackBytes = 16384;

void lorascout_loop_task(void *)
{
    setup();
    for (;;) {
        loop();
    }
}
}  // namespace

extern "C" void lorascout_main(void)
{
    // initArduino() is deliberately not called. With this configuration (no
    // PSRAM, no app rollback, no Bluetooth) it would only set the log level and
    // call nvs_flash_init(), which erases the whole default NVS partition on
    // NO_FREE_PAGES/NEW_VERSION_FOUND. That partition is shared with EspHub and
    // was already initialised, without erasing, by eh_agent_start().
    xTaskCreatePinnedToCore(lorascout_loop_task, "loopTask", kLoopStackBytes, nullptr, 1,
                            nullptr, 1);
}
