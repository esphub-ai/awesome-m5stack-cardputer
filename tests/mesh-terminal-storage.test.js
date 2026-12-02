import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join, resolve } from "node:path";
import test from "node:test";

// Compiles the exact dataFormatAllowed() added by projects/mesh-terminal's
// esphub.patch against a fake esp_partition API.
function patchedStoreLines() {
  const patch = readFileSync(
    resolve("projects/mesh-terminal/mesh_terminal_native/esphub.patch"),
    "utf8",
  ).split("\n");
  const start = patch.indexOf("+++ b/src/platform/message_store.cpp");
  assert.ok(start >= 0, "patch must modify message_store.cpp");
  const lines = [];
  for (const line of patch.slice(start + 1)) {
    if (line.startsWith("diff --git ")) break;
    if (line.startsWith("+")) lines.push(line.slice(1));
  }
  return lines;
}

function extractGuard(lines) {
  const label = lines.find((line) => line.startsWith("constexpr const char* kPartitionLabel"));
  assert.equal(label, 'constexpr const char* kPartitionLabel = "data";');
  const begin = lines.indexOf("bool dataFormatAllowed() {");
  assert.ok(begin >= 0, "patch must add dataFormatAllowed()");
  const end = lines.indexOf("}", begin);
  assert.ok(end > begin);
  return [label, ...lines.slice(begin, end + 1)].join("\n");
}

test("mesh-terminal formats EspHub data only when it is blank or LittleFS", async (t) => {
  const lines = patchedStoreLines();
  assert.ok(lines.some((line) => line.includes('LittleFS.begin(false, kBasePath, 10, kPartitionLabel)')),
    "the first mount attempt must not format");
  assert.ok(lines.some((line) => line.includes("dataFormatAllowed() &&")),
    "formatting must be gated by dataFormatAllowed()");
  const dir = mkdtempSync(join(tmpdir(), "esphub-mesh-terminal-storage-"));
  try {
    writeFileSync(join(dir, "guard.cpp"), `#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
using esp_err_t = int;
#define ESP_OK 0
#define ESP_FAIL -1
#define ESP_PARTITION_TYPE_DATA 1
#define ESP_PARTITION_SUBTYPE_ANY 0xff
struct esp_partition_t { std::size_t size; };
static std::string scenario;
static std::vector<std::uint8_t> image;
static esp_partition_t part;
static const esp_partition_t *esp_partition_find_first(int type, int subtype, const char *label) {
    assert(type == ESP_PARTITION_TYPE_DATA && subtype == ESP_PARTITION_SUBTYPE_ANY);
    if (scenario == "missing" || std::string(label) != "data") return nullptr;
    part.size = image.size();
    return &part;
}
static esp_err_t esp_partition_read(const esp_partition_t *p, std::size_t offset, void *dst, std::size_t len) {
    assert(p == &part && offset + len <= image.size());
    if (scenario == "read-error") return ESP_FAIL;
    std::memcpy(dst, image.data() + offset, len);
    return ESP_OK;
}
namespace {
${extractGuard(lines)}
}
int main(int argc, char **argv) {
    assert(argc == 2);
    scenario = argv[1];
    image.assign(0x1e0000, 0xff);  // reference device: 1.875 MiB tail data partition
    bool expected = false;
    if (scenario == "blank") expected = true;
    else if (scenario == "littlefs-block0" || scenario == "littlefs-block1") {
        std::size_t base = scenario == "littlefs-block0" ? 0 : 4096;
        std::memcpy(image.data() + base + 8, "littlefs", 8);
        image[base] = 0x01;
        expected = true;
    } else if (scenario == "foreign-head") image[0] = 0x42;
    else if (scenario == "foreign-tail") image[image.size() - 1] = 0x00;
    else if (scenario == "magic-elsewhere") std::memcpy(image.data() + 8192 + 8, "littlefs", 8);
    else if (scenario == "tiny") image.assign(4096, 0xff);
    else assert(scenario == "missing" || scenario == "read-error");
    assert(dataFormatAllowed() == expected);
}
`);
    const exe = join(dir, "guard-test");
    execFileSync("c++", ["-std=c++17", "-Wall", "-Wextra", "-Werror", join(dir, "guard.cpp"), "-o", exe], {
      stdio: "pipe",
    });
    for (const scenario of [
      "blank", "littlefs-block0", "littlefs-block1", "foreign-head", "foreign-tail",
      "magic-elsewhere", "tiny", "missing", "read-error",
    ]) {
      await t.test(scenario, () => execFileSync(exe, [scenario], { timeout: 5000, stdio: "pipe" }));
    }
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
});
