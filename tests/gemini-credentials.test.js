import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { execFileSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';
const native = fileURLToPath(new URL('../projects/m5gemini/m5gemini_native', import.meta.url));

test('native SDK credential bridge: selection, preservation and memory-only bootstrap', () => {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'gemini-credentials-'));
  try {
    // SDK 9.1.0 ABI; no credentials or output are emitted by the test binary.
    fs.writeFileSync(path.join(tmp, 'eh_agent.h'), `#pragma once
#define EH_WIFI_MAX 5
struct eh_wifi_config_t { char ssid[33]; char password[65]; bool hidden; };
int eh_wifi_list(eh_wifi_config_t*, int);
`);
    fs.writeFileSync(path.join(tmp, 'test.cpp'), `
#include <cassert>
#include <string>
#include <cstring>
#include "gemini_credentials_bridge.h"
static eh_wifi_config_t saved[EH_WIFI_MAX];
static int count = 0, reads = 0;
int eh_wifi_list(eh_wifi_config_t* out, int cap) {
  ++reads; assert(cap == EH_WIFI_MAX); std::memcpy(out, saved, sizeof(saved)); return count;
}
struct Settings {
  std::string ssid, pass; bool enabled = false; int writes = 0;
  std::string getString(const char* ns, const char* key) { assert(std::string(ns)=="wifi"); assert(std::string(key)=="ssid"); return ssid; }
  bool setString(const char* ns, const char* key, const char* val, bool persist) {
    assert(std::string(ns)=="wifi" && !persist); ++writes;
    if (std::string(key)=="ssid") ssid=val; else { assert(std::string(key)=="pass"); pass=val; } return true;
  }
  bool setBool(const char* ns, const char* key, bool val, bool persist) {
    assert(std::string(ns)=="wifi" && std::string(key)=="enabled" && !persist); ++writes; enabled=val; return true;
  }
};
int main() {
  Settings empty; gemini_seed_credentials(empty); assert(empty.writes==0 && !empty.enabled);
  count=-1; gemini_seed_credentials(empty); assert(empty.writes==0);
  count=3;
  std::memset(saved[1].ssid, 'x', sizeof(saved[1].ssid)); // invalid first nonempty entry
  std::strcpy(saved[2].ssid, "SDK test SSID"); std::strcpy(saved[2].password, "test-password-! exact");
  gemini_seed_credentials(empty);
  assert(empty.ssid==saved[2].ssid && empty.pass==saved[2].password && empty.enabled && empty.writes==3);
  for (bool on : {false,true}) {
    Settings own; own.ssid="native-profile"; own.pass="native-password"; own.enabled=on;
    int before=reads; gemini_seed_credentials(own);
    assert(reads==before && own.writes==0 && own.ssid=="native-profile" && own.pass=="native-password" && own.enabled==on);
  }
  std::memset(saved, 0, sizeof(saved)); count=2;
  std::strcpy(saved[0].ssid, "newest"); std::strcpy(saved[0].password, "newest-pass");
  std::strcpy(saved[1].ssid, "older");
  Settings newest; gemini_seed_credentials(newest); assert(newest.ssid=="newest" && newest.pass=="newest-pass");
  std::memset(saved[0].password, 'x', sizeof(saved[0].password));
  Settings open; gemini_seed_credentials(open); assert(open.ssid=="older" && open.pass.empty() && open.enabled);
  std::memset(saved[1].ssid, 0, sizeof(saved[1].ssid));
  Settings invalid; gemini_seed_credentials(invalid); assert(invalid.writes==0 && !invalid.enabled);
  std::memset(saved, 0, sizeof(saved));
  std::memset(saved[0].ssid, 's', 32); std::memset(saved[0].password, 'p', 64); count=1;
  Settings max; gemini_seed_credentials(max); assert(max.ssid.size()==32 && max.pass.size()==64);
  assert(gemini_credentials::first_valid(saved, 50, 0)==-1);
  assert(gemini_credentials::first_valid<eh_wifi_config_t>(nullptr, 1, 1)==-1);
}
`);
    execFileSync('c++', ['-std=c++17', '-Wall', '-Wextra', '-Werror', '-I', tmp, '-I', native, path.join(tmp, 'test.cpp'), '-o', path.join(tmp, 'test')]);
    assert.equal(execFileSync(path.join(tmp, 'test'), { encoding: 'utf8' }), '');
  } finally { fs.rmSync(tmp, { recursive: true, force: true }); }
});

test('clean patch wires bridge between settings and HAL, with opt-in nonpersistent setters', () => {
  const patch = fs.readFileSync(path.join(native, 'esphub.patch'), 'utf8');
  assert.match(patch, /settings\.init\(\);\n\+    gemini_seed_credentials\(settings\);\n     hal\.init\(\);/);
  assert.equal((patch.match(/\+        if \(!persist\) return true;/g) || []).length, 2);
  assert.match(patch, /bool persist = true/);
  assert.match(fs.readFileSync(path.join(native, 'CMakeLists.txt'), 'utf8'), /PRIV_REQUIRES eh_agent/);
  const bridge = fs.readFileSync(path.join(native, 'gemini_credentials_bridge.h'), 'utf8');
  assert.doesNotMatch(bridge, /eh_manage_wifi|ESP_LOG|printf|saveAll|nvs_commit/);
});
