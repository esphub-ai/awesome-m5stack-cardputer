from pathlib import Path
import unittest

P = Path(__file__).resolve().parents[1]

class SourceContract(unittest.TestCase):
    def test_boot_order_and_single_agent_owner(self):
        wrapper = (P/'main.c').read_text()
        main = wrapper[wrapper.index('void app_main(void)'):]
        self.assertLess(main.index('cardputer_check_bootloader_button();'), main.index('eh_agent_start();'))
        self.assertLess(main.index('eh_agent_start();'), main.index('esphub_micropython_main();'))
        self.assertEqual(main.count('eh_agent_start();'), 1)
        self.assertNotIn('eh_manage_wifi(', wrapper)
    def test_native_unix_sntp_and_tls_not_weakened(self):
        self.assertIn('#include "cardputer_clock.h"', (P/'main.c').read_text())
        self.assertIn('cardputer_start_clock();', (P/'main.c').read_text())
        self.assertIn('#define MICROPY_EPOCH_IS_1970 (1)', (P/'board/mpconfigboard.h').read_text())
        config = (P/'sdkconfig.defaults').read_text()
        for setting in ('CONFIG_MBEDTLS_HAVE_TIME_DATE=y', 'CONFIG_MBEDTLS_HAVE_TIME=y', 'CONFIG_MBEDTLS_CERTIFICATE_BUNDLE=y'):
            self.assertIn(setting, config)
    def test_no_psram_and_full_engine_entry(self):
        self.assertIn('CONFIG_SPIRAM=n', (P/'sdkconfig.defaults').read_text())
        cmake = (P/'micropython_port/CMakeLists.txt').read_text()
        self.assertIn('esp32_common.cmake', cmake)
        self.assertIn('MICROPY_ESP_IDF_ENTRY=esphub_micropython_main', cmake)
        self.assertIn('78ff170de9e32c79db6e64d3e33d2bd60002bdcd', cmake)
        self.assertIn('b68b38f922b1d0f6537b88c6b4139f21ffd8503a', cmake)
    def test_shell_boot_features_retained(self):
        boot = (P/'modules/_boot.py').read_text()
        for feature in ('dev._Init()', 'shell._Init()', 'shell._OpenEditor', 'def run(path)', 'def edit(path=None)'):
            self.assertIn(feature, boot)
        self.assertNotIn('inisetup.setup', boot)
        self.assertNotIn('factory reprogramming', (P/'modules/inisetup.py').read_text())

if __name__ == '__main__':
    unittest.main()
