#pragma once

#include <cstdint>
#include <string>
#include "esp_err.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_partition.h"
#include "config.h"

namespace nvswrap
{
    // Robust NVS RAII wrapper (optionally encrypted), ESP-IDF only
    class NvsMemory
    {
    public:
        // If partition_label is nullptr or "nvs", uses default NVS.
        // If encrypted=true, requires a valid nvs_keys partition (not used in your current table).
        NvsMemory(const char *partition_label,
                  const char *storage_name,
                  bool encrypted = false);

        NvsMemory(const NvsMemory &) = delete;
        NvsMemory &operator=(const NvsMemory &) = delete;

        ~NvsMemory();

        // Open/close namespace
        esp_err_t open();
        void close();

        // Erase only current namespace (commit inside)
        esp_err_t eraseAll();

        // Erase whole data partition and reinit (dangerous)
        esp_err_t erasePartitionAndReinit();

        // -------- Setters (commit inside) --------
        esp_err_t setU32(const char *key, uint32_t value);
        esp_err_t setI32(const char *key, int32_t value);
        esp_err_t setU8(const char *key, uint8_t value);
        esp_err_t setI8(const char *key, int8_t value);
        esp_err_t setI16(const char *key, int16_t value);
        esp_err_t setU16(const char *key, uint16_t value);
        esp_err_t setStr(const char *key, const char *value);
        esp_err_t setBlob(const char *key, const void *data, size_t size);

        // -------- Getters --------
        esp_err_t getU32(const char *key, uint32_t &out_value) const;
        esp_err_t getI32(const char *key, int32_t &out_value) const;
        esp_err_t getU8(const char *key, uint8_t &out_value) const;
        esp_err_t getI8(const char *key, int8_t &out_value) const;
        esp_err_t getU16(const char *key, uint16_t &out_value) const;
        esp_err_t getI16(const char *key, int16_t &out_value) const;

        esp_err_t getStr(const char *key, std::string &out_value) const;

        // If *inout_size == 0, returns required size in *inout_size.
        esp_err_t getBlob(const char *key, void *buffer, size_t *inout_size) const;

        void printStats() const;

    private:
        esp_err_t ensureFlashInit();
        esp_err_t handleInitErrors(esp_err_t err_init);
        esp_err_t tryRecoverCorruptKeys();
        esp_err_t secureInitFromKeys();

        bool isDefaultNvsLabel(const char *label) const;

    private:
        const char *partition_label_;
        const char *storage_name_;
        bool encrypted_{false};

        // Internal state
        nvs_handle_t nvs_handle_{0};
        bool is_open_{false};
        bool flash_ready_{false};

        // Whether we successfully bound to a named partition.
        // If false, we operate on default 'nvs' (and must use nvs_open).
        bool using_named_partition_{false};

        static constexpr const char *TAG = "NvsMemory";
    };
} // namespace nvswrap
