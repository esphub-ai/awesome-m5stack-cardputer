import { execFileSync } from "node:child_process";
import { mkdtempSync, writeFileSync, rmSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, resolve } from "node:path";
import test from "node:test";

test("native App clock follows IP events without owning WiFi or resetting another clock", async (t) => {
  const dir = mkdtempSync(join(tmpdir(), "esphub-app-clock-"));
  try {
    writeFileSync(join(dir, "boundary.h"), `#pragma once
#include <cstdint>
using esp_err_t = int;
using esp_event_base_t = const char *;
using esp_event_handler_t = void (*)(void *, esp_event_base_t, int32_t, void *);
#define ESP_OK 0
#define ESP_ERR_INVALID_STATE 0x103
#define ESP_ERR_NO_MEM 0x101
#define IP_EVENT_STA_GOT_IP 7
extern esp_event_base_t IP_EVENT;
struct esp_netif_t {};
struct esp_netif_ip_info_t { struct { unsigned addr; } ip; };
struct esp_sntp_config_t { bool start; const char *server; };
#define ESP_NETIF_SNTP_DEFAULT_CONFIG(server) esp_sntp_config_t{true, server}
int esp_netif_sntp_init(const esp_sntp_config_t *);
int esp_netif_sntp_start(void);
void esp_netif_sntp_deinit(void);
int esp_event_handler_register(esp_event_base_t, int32_t, esp_event_handler_t, void *);
esp_netif_t *esp_netif_get_handle_from_ifkey(const char *);
int esp_netif_get_ip_info(esp_netif_t *, esp_netif_ip_info_t *);
void fake_warn(void);
#define ESP_LOGW(...) fake_warn()
`);
    for (const name of ["esp_event.h", "esp_log.h", "esp_netif.h", "esp_netif_sntp.h"]) {
      writeFileSync(join(dir, name), '#pragma once\n#include "boundary.h"\n');
    }
    writeFileSync(join(dir, "clock.cpp"), `#include <cassert>
#include <string>
#include "cardputer_clock.h"
esp_event_base_t IP_EVENT = "IP";
static std::string scenario;
static unsigned starts, registers, deinitializes, warnings;
static esp_event_handler_t handler;
static esp_netif_t sta;
int esp_netif_sntp_init(const esp_sntp_config_t *config) {
    assert(!config->start && std::string(config->server) == "pool.ntp.org");
    if (scenario == "already-owned") return ESP_ERR_INVALID_STATE;
    return scenario == "init-error" ? ESP_ERR_NO_MEM : ESP_OK;
}
int esp_netif_sntp_start(void) {
    ++starts;
    return scenario == "start-error" ? ESP_ERR_NO_MEM : ESP_OK;
}
void esp_netif_sntp_deinit(void) { ++deinitializes; }
int esp_event_handler_register(esp_event_base_t base, int32_t id, esp_event_handler_t fn, void *arg) {
    ++registers;
    assert(base == IP_EVENT && id == IP_EVENT_STA_GOT_IP && !arg && fn);
    handler = fn;
    return scenario == "register-error" ? ESP_ERR_NO_MEM : ESP_OK;
}
esp_netif_t *esp_netif_get_handle_from_ifkey(const char *key) {
    assert(std::string(key) == "WIFI_STA_DEF");
    return scenario == "no-interface" ? nullptr : &sta;
}
int esp_netif_get_ip_info(esp_netif_t *netif, esp_netif_ip_info_t *ip) {
    assert(netif == &sta);
    ip->ip.addr = scenario == "already-online" ? 1 : 0;
    return ESP_OK;
}
void fake_warn(void) { ++warnings; }
int main(int argc, char **argv) {
    assert(argc == 2);
    scenario = argv[1];
    int rc = cardputer_start_clock();
    if (scenario == "already-owned") {
        assert(rc == ESP_OK && !registers && !starts && !deinitializes);
        return 0;
    }
    if (scenario == "init-error") {
        assert(rc == ESP_ERR_NO_MEM && !registers && !starts && !deinitializes);
        return 0;
    }
    if (scenario == "register-error") {
        assert(rc == ESP_ERR_NO_MEM && registers == 1 && deinitializes == 1 && !starts);
        return 0;
    }
    assert(rc == ESP_OK && registers == 1 && !deinitializes && handler);
    unsigned initial_starts = scenario == "already-online" ? 1 : 0;
    assert(starts == initial_starts);
    handler(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
    assert(starts == initial_starts + 1);
    assert(warnings == (scenario == "start-error" ? 1u : 0u));
    if (scenario != "start-error") {
        handler(nullptr, IP_EVENT, IP_EVENT_STA_GOT_IP, nullptr);
        assert(starts == initial_starts + 2);
    }
}
`);
    const exe = join(dir, "clock-test");
    execFileSync("c++", [
      "-std=c++17", "-Wall", "-Wextra", "-Werror", `-I${dir}`,
      `-I${resolve("common/app/main")}`, join(dir, "clock.cpp"), "-o", exe,
    ], { stdio: "pipe" });
    for (const scenario of ["no-interface", "no-ip", "already-online", "already-owned", "init-error", "register-error", "start-error"]) {
      await t.test(scenario, () => execFileSync(exe, [scenario], { timeout: 5000, stdio: "pipe" }));
    }
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});
