import assert from "node:assert/strict";
import { createHash } from "node:crypto";
import { execFileSync, spawnSync } from "node:child_process";
import { mkdtemp, readFile, rm, writeFile } from "node:fs/promises";
import { tmpdir } from "node:os";
import { dirname, join, resolve } from "node:path";
import test, { after, before } from "node:test";
import { fileURLToPath } from "node:url";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "..");
const project = join(root, "projects", "doom-adv");
let work;
let checker;

// Invented test data only; never includes Doom game assets.
function fixture() {
  const names = ["PLAYPAL", "COLORMAP", "TEXTURE1", "SEGS"];
  const wad = Buffer.alloc(12 + 32 + names.length * 16);
  wad.write("IWAD");
  wad.writeUInt32LE(names.length, 4);
  wad.writeUInt32LE(44, 8);
  names.forEach((name, i) => {
    wad.writeUInt32LE(12, 44 + i * 16);
    wad.writeUInt32LE(name === "SEGS" ? 32 : 1, 48 + i * 16);
    wad.write(name, 52 + i * 16, 8, "ascii");
  });
  return wad;
}

function envelope(wad) {
  const header = Buffer.alloc(64);
  header.write("EHDOOM01");
  header.writeUInt32LE(wad.length, 8);
  header.writeUInt32LE(1, 12);
  createHash("sha256").update(wad).digest().copy(header, 16);
  return Buffer.concat([header, wad]);
}

function inspect(image) {
  return spawnSync(checker, [], { input: image }).status === 0;
}

before(async () => {
  work = await mkdtemp(join(tmpdir(), "doom-wad-test-"));
  checker = join(work, "inspect");
  const source = join(work, "inspect.cpp");
  await writeFile(source, `#include "wad_format.h"
#include "doom_reciprocal.h"
#include <iostream>
#include <iterator>
#include <vector>
int main(int argc, char **) {
  if (argc > 1) {
    for (uint32_t value = 0; value <= 65536; ++value) {
      uint64_t expected = value ? ((uint64_t(1) << 32) + value / 2) / value : 0;
      if (expected > UINT32_MAX) expected = UINT32_MAX;
      if (doom_reciprocal(value) != expected) return 1;
    }
    return 0;
  }
  std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(std::cin)), {});
  size_t size = 0;
  return doom_adv::inspect_wad(bytes.data(), bytes.size(), &size) ? 0 : 1;
}
`);
  execFileSync("g++", ["-std=c++17", "-Wall", "-Wextra", "-Werror", "-I", project, source, "-o", checker]);
});
after(async () => { if (work) await rm(work, { recursive: true, force: true }); });

test("Doom IWAD envelope accepts bounded converted input and partition padding", () => {
  const image = envelope(fixture());
  assert.equal(inspect(image), true);
  assert.equal(inspect(Buffer.concat([image, Buffer.alloc(4096, 0xff)])), true);
});

test("Doom IWAD envelope rejects erased, truncated, stock and wrong-version images", () => {
  const image = envelope(fixture());
  assert.equal(inspect(Buffer.alloc(128, 0xff)), false);
  assert.equal(inspect(image.subarray(0, 70)), false);
  assert.equal(inspect(fixture()), false);
  image.writeUInt32LE(2, 12);
  assert.equal(inspect(image), false);
});

test("Doom IWAD envelope bounds directory counts and offsets without integer overflow", () => {
  for (const [offset, value] of [[64 + 4, 0xffffffff], [64 + 8, 0xffffffff], [8, 0xffffffff]]) {
    const image = envelope(fixture());
    image.writeUInt32LE(value, offset);
    assert.equal(inspect(image), false);
  }
});

test("Doom IWAD envelope rejects lumps that extend past the provided image", () => {
  const image = envelope(fixture());
  image.writeUInt32LE(0xfffffff0, 64 + 44);
  image.writeUInt32LE(0x100, 64 + 48);
  assert.equal(inspect(image), false);
});

test("Doom asset preparation emits the same native format and the full payload SHA-256", async () => {
  const input = join(work, "converted.wad");
  const output = join(work, "doom-wad.bin");
  const wad = fixture();
  await writeFile(input, wad);
  execFileSync("python3", [join(project, "prepare_wad.py"), "--converted", "--input", input, "--output", output]);
  const image = await readFile(output);
  assert.deepEqual(image, envelope(wad));
  assert.equal(inspect(image), true);
});

test("Doom asset preparation requires explicit conversion acknowledgement", async () => {
  const input = join(work, "no-ack.wad");
  await writeFile(input, fixture());
  const result = spawnSync("python3", [join(project, "prepare_wad.py"), "--input", input,
    "--output", join(work, "must-not-exist.bin")]);
  assert.notEqual(result.status, 0);
});

test("Doom asset preparation rejects an unconverted SEGS layout", async () => {
  const input = join(work, "stock-layout.wad");
  const wad = fixture();
  wad.writeUInt32LE(12, 48 + 3 * 16);
  await writeFile(input, wad);
  const result = spawnSync("python3", [join(project, "prepare_wad.py"), "--converted", "--input", input,
    "--output", join(work, "must-not-exist2.bin")]);
  assert.notEqual(result.status, 0);
});

test("Doom compact reciprocal matches all 65,537 upstream-table input values", () => {
  execFileSync(checker, ["--reciprocal"]);
});

test("Doom partition planner preserves the EspHub prefix and rejects flash overflow", () => {
  const script = `import sys\nsys.path.insert(0, sys.argv[1])\nfrom prepare_wad import plan_partitions\np = plan_partitions(0x140020, 4778556 + 64)['partitions']\nassert p[0] == {'label':'app','type':'app','subtype':'ota_2','size':0x150000}\nassert p[1] == {'label':'doom_wad','type':'data','subtype':'0x40','size':0x48f000}\nassert 0x220000 + sum(x['size'] for x in p) <= 0x800000\ntry:\n    plan_partitions(0x190000, 4778556 + 64)\nexcept ValueError:\n    pass\nelse:\n    raise AssertionError('oversized layout was accepted')\n`;
  execFileSync("python3", ["-c", script, project]);
});
