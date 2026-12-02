import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, writeFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, resolve } from "node:path";
import test from "node:test";

const projects = [
  { slug: "babel-usb", entry: "babel_usb_native_main", managedWifi: true },
  { slug: "baitnswitch", entry: "bs_app_main", managedWifi: true },
  { slug: "breezybox", entry: "breezybox_native_main", managedWifi: false },
  { slug: "cardstick-ai", entry: "cardstick_ai_native_main", managedWifi: false },
  { slug: "lorascout", entry: "lorascout_main", managedWifi: true },
  { slug: "m5gemini", entry: "m5gemini_main", managedWifi: false },
  { slug: "m5monsterc5", entry: "m5monsterc5_native_main", managedWifi: true },
  { slug: "meshtastic", entry: "meshtastic_main", managedWifi: false },
  { slug: "m5tuna", entry: "m5tuna_native_main", managedWifi: true },
  { slug: "mesh-terminal", entry: "mesh_terminal_main", managedWifi: true },
  { slug: "plai", entry: "plai_main", managedWifi: true },
  { slug: "sectrustkey", entry: "sectrustkey_native_main", managedWifi: false, returnInt: true },
];

for (const { slug, entry, managedWifi, returnInt = false } of projects) {
  test(`${slug}: recovery and SDK start precede native application; WiFi has one owner`, async (t) => {
    const dir = mkdtempSync(join(tmpdir(), `esphub-${slug}-entry-`));
    try {
      writeFileSync(join(dir, "eh_agent.h"), `#pragma once
struct SdkError { int code; };
#define ESP_OK 0
#define ESP_ERROR_CHECK(expr) do { int rc = (expr); if (rc != ESP_OK) throw SdkError{rc}; } while (0)
extern "C" int eh_agent_start(void);
extern "C" int eh_manage_wifi(void);
`);
      writeFileSync(join(dir, "cardputer_bootloader.h"), `#pragma once
extern "C" void cardputer_check_bootloader_button(void);
`);
      writeFileSync(join(dir, "cardputer_clock.h"), `#pragma once
extern "C" int cardputer_start_clock(void);
`);
      writeFileSync(join(dir, "harness.cpp"), `#include <cassert>
#include <string>
#include <vector>
#include "eh_agent.h"
#include "cardputer_clock.h"
struct BootloaderEntered {};
static std::vector<std::string> calls;
static std::string scenario;
extern "C" void app_main(void);
extern "C" void cardputer_check_bootloader_button(void) {
    calls.push_back("key");
    if (scenario == "escape") throw BootloaderEntered{};
}
extern "C" int eh_agent_start(void) {
    calls.push_back("agent");
    return scenario == "agent-error" ? 0x101 : ESP_OK;
}
extern "C" int eh_manage_wifi(void) {
    calls.push_back("wifi");
    return scenario == "wifi-error" ? 0x103 : ESP_OK;
}
extern "C" int cardputer_start_clock(void) {
    calls.push_back("clock");
    return scenario == "clock-error" ? 0x105 : ESP_OK;
}
#if UPSTREAM_RETURNS_INT
extern "C" int UPSTREAM_MAIN(void) { calls.push_back("upstream"); return 0; }
#else
extern "C" void UPSTREAM_MAIN(void) { calls.push_back("upstream"); }
#endif
int main(int argc, char **argv) {
    assert(argc == 2);
    scenario = argv[1];
    bool recovered = false, failed = false;
    try { app_main(); }
    catch (const BootloaderEntered &) { recovered = true; }
    catch (const SdkError &err) {
        failed = true;
        assert(err.code == (scenario == "agent-error" ? 0x101 : scenario == "wifi-error" ? 0x103 : 0x105));
    }
    if (scenario == "escape") {
        assert(recovered && !failed);
        assert((calls == std::vector<std::string>{"key"}));
    } else if (scenario == "agent-error") {
        assert(failed && !recovered);
        assert((calls == std::vector<std::string>{"key", "agent"}));
    } else if (scenario == "wifi-error") {
        assert(MANAGED_WIFI && failed && !recovered);
        assert((calls == std::vector<std::string>{"key", "agent", "wifi"}));
    } else if (scenario == "clock-error") {
        assert(failed && !recovered);
        std::vector<std::string> expected{"key", "agent"};
        if (MANAGED_WIFI) expected.push_back("wifi");
        expected.push_back("clock");
        assert(calls == expected);
    } else {
        assert(scenario == "normal" && !failed && !recovered);
        std::vector<std::string> expected{"key", "agent"};
        if (MANAGED_WIFI) expected.push_back("wifi");
        expected.push_back("clock");
        expected.push_back("upstream");
        assert(calls == expected);
    }
}
`);
      const exe = join(dir, "entry-test");
      execFileSync("c++", [
        "-std=c++17", "-Wall", "-Wextra", "-Werror", `-I${dir}`,
        `-DUPSTREAM_MAIN=${entry}`, `-DMANAGED_WIFI=${Number(managedWifi)}`,
        `-DUPSTREAM_RETURNS_INT=${Number(returnInt)}`,
        resolve("projects", slug, "main.cpp"), join(dir, "harness.cpp"), "-o", exe,
      ], { stdio: "pipe" });
      const scenarios = ["normal", "escape", "agent-error", "clock-error"];
      if (managedWifi) scenarios.push("wifi-error");
      for (const scenario of scenarios) {
        await t.test(scenario, () => {
          assert.doesNotThrow(() => execFileSync(exe, [scenario], { timeout: 5000, stdio: "pipe" }));
        });
      }
    } finally {
      rmSync(dir, { recursive: true, force: true });
    }
  });
}
