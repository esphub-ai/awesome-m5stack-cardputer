"""Idempotently stage precisely pinned sources; only build-tree sources are patched."""
from pathlib import Path
import shutil
import sys

engine, shell, btree, lib = map(Path, sys.argv[1:])
project = Path(__file__).resolve().parent
for src, dst in ((btree, engine/'lib/berkeley-db-1.xx'), (lib, engine/'lib/micropython-lib')):
    shutil.copytree(src, dst, dirs_exist_ok=True)
port = engine/'ports/esp32'
main = port/'main.c'
text = main.read_text()
# Reconfigure may revisit the same source tree; retain exactly one own marker.
text = text.replace('    // EspHub shares NVS identity/credentials with Launcher: never erase on failure.\n', '')
text = text.replace('return tv.tv_sec + TIMEUTILS_SECONDS_1970_TO_2000;', 'if (timer != NULL) { *timer = tv.tv_sec; }\n    return tv.tv_sec;')
text = text.replace('if (err != ESP_OK) {\n        ESP_LOGE("esp_init"', 'if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {\n        ESP_LOGE("esp_init"')
start = text.index('    esp_err_t ret = nvs_flash_init();', text.index('void boardctrl_startup'))
end = text.index('\n}\n\nvoid MICROPY_ESP_IDF_ENTRY', start)
text = text[:start] + '''    // EspHub shares NVS identity/credentials with Launcher: never erase on failure.
    esp_err_t ret = nvs_flash_init();
    if (ret != ESP_OK) {
        ESP_LOGE("esphub_shell", "NVS unavailable (preserved): %s", esp_err_to_name(ret));
    }
    esp_flash_get_physical_size(NULL, &esp_flash_default_chip->size);
    // Never register a synthetic partition in unallocated flash.
''' + text[end:]
main.write_text(text)
# Replace only upstream instructed overlay and the unsafe stock filesystem bootstrap.
for src in (shell/'modules').glob('*.py'):
    if src.name not in ('t5200c_8x16.py', '_boot.py'):
        shutil.copy2(src, port/'modules'/src.name)
for src in (project/'modules').glob('*.py'):
    shutil.copy2(src, port/'modules'/src.name)
# Original menu remains owner; offer a saved password only for the selected SSID.
wlan = port/'modules/WLANM.py'
text = wlan.read_text()
text = text.replace('p=self.ret[self.pending]\n', 'p=self.ret[self.pending]\n            self.saved_password=__import__("eh_native").saved_password(p[0].decode())\n')
text = text.replace('self.ret[self.pending][0].decode(),self.tle_pwd.GetText(),bssid=', 'self.ret[self.pending][0].decode(),self.tle_pwd.GetText() or self.saved_password,bssid=')
text = text.replace('self.tle_pwd.Clear()', 'self.tle_pwd.Clear()\n            self.saved_password=""')
wlan.write_text(text)
# The original Toshiba BIOS extraction must not enter build/frozen manifests.
font = port/'modules/t5200c_8x16.py'
if not font.is_file():
    raise SystemExit('licensed replacement font missing')
