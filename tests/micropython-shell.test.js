import { execFileSync } from "node:child_process";
import { resolve } from "node:path";
import test from "node:test";

test("MicroPython Shell safe boot, dynamic partitions and preserved source contracts", () => {
  // Stdlib-only host cases; genuine engine/time/LittleFS checks are separate
  // post-build commands documented by the project, not fake hardware evidence.
  execFileSync("python3", [
    "-m", "unittest", "discover", "-s", resolve("projects/micropython-shell/tests"),
    "-p", "test_*.py",
  ], { timeout: 20000, stdio: "pipe" });
});
