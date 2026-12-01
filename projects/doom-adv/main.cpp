// SPDX-License-Identifier: MIT
#include "eh_agent.h"
#include "cardputer_bootloader.h"
#include "esp_partition.h"
#include "esp_log.h"
#include "mbedtls/sha256.h"
#include "wad_format.h"

extern "C" {
void doom_adv_main();
// The upstream data definition is excluded together with its embedded IWAD.
unsigned char *doom_iwad = nullptr;
unsigned int doom_iwad_len = 0;
}

extern "C" bool init_wad()
{
    const char *tag = "doom_adv";
    const esp_partition_t *partition = esp_partition_find_first(
        ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, "doom_wad");
    if (!partition || partition->size < doom_adv::header_size + 12) {
        ESP_LOGW(tag, "Missing doom_wad data partition; see projects/doom-adv/README.md");
        return false;
    }
    const void *mapped = nullptr;
    esp_partition_mmap_handle_t handle = 0;
    esp_err_t err = esp_partition_mmap(partition, 0, partition->size,
        ESP_PARTITION_MMAP_DATA, &mapped, &handle);
    if (err != ESP_OK) {
        ESP_LOGE(tag, "Cannot map IWAD: %s", esp_err_to_name(err));
        return false;
    }
    const auto *image = static_cast<const uint8_t *>(mapped);
    size_t size = 0;
    uint8_t digest[32];
    bool valid = doom_adv::inspect_wad(image, partition->size, &size);
    if (valid) {
        valid = mbedtls_sha256(image + doom_adv::header_size, size, digest, 0) == 0 &&
                std::memcmp(digest, image + 16, sizeof(digest)) == 0;
    }
    if (!valid) {
        ESP_LOGE(tag, "Invalid or incomplete IWAD image; prepare_wad.py requires converted input");
        esp_partition_munmap(handle);
        return false;
    }
    // Keep the mapping until reboot. No multi-megabyte RAM allocation/PSRAM is
    // needed; this is the same read-only access model as upstream's const array.
    doom_iwad = const_cast<unsigned char *>(image + doom_adv::header_size);
    doom_iwad_len = static_cast<unsigned int>(size);
    ESP_LOGI(tag, "Mapped user-provided IWAD (%u bytes)", doom_iwad_len);
    return true;
}

extern "C" void app_main()
{
    cardputer_check_bootloader_button();
    ESP_ERROR_CHECK(eh_agent_start());
    ESP_ERROR_CHECK(eh_manage_wifi());
    doom_adv_main();
}
