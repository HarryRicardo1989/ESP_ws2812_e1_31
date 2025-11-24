#include "non_volatil_sto.hpp"
#include <vector>
#include <cstring>
#include <cstdlib> // malloc/free
#include <string>

namespace nvswrap
{
    bool NvsMemory::isDefaultNvsLabel(const char *label) const
    {
        if (label == nullptr)
            return true;
        // Treat empty or "nvs" as default
        return (label[0] == '\0') || (std::strcmp(label, "nvs") == 0);
    }

    NvsMemory::NvsMemory(const char *partition_label,
                         const char *storage_name,
                         bool encrypted)
        : partition_label_(partition_label ? partition_label : "nvs"),
          storage_name_(storage_name ? storage_name : "storage"),
          encrypted_(encrypted)
    {
        // Initialize flash now so we can repair issues early.
        esp_err_t err = ensureFlashInit();
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Flash init failed: %s", esp_err_to_name(err));
        }
    }

    NvsMemory::~NvsMemory()
    {
        close();
    }

    esp_err_t NvsMemory::ensureFlashInit()
    {
        if (flash_ready_)
            return ESP_OK;

        // If default label, init default NVS and be done.
        if (isDefaultNvsLabel(partition_label_))
        {
            using_named_partition_ = false;

            esp_err_t err = nvs_flash_init();
            if (err == ESP_OK)
            {
                flash_ready_ = true;
                return ESP_OK;
            }
            err = handleInitErrors(err);
            if (err == ESP_OK)
            {
                flash_ready_ = true;
            }
            return err;
        }

        // Named partition path.
        using_named_partition_ = true;

        if (!encrypted_)
        {
            esp_err_t err = nvs_flash_init_partition(partition_label_);
            if (err == ESP_ERR_NOT_FOUND)
            {
                // Fallback to default NVS if named partition doesn't exist.
                ESP_LOGW(TAG,
                         "Partition '%s' not found; falling back to default 'nvs'",
                         partition_label_);
                using_named_partition_ = false;
                esp_err_t e2 = nvs_flash_init();
                if (e2 != ESP_OK)
                {
                    e2 = handleInitErrors(e2);
                }
                if (e2 == ESP_OK)
                    flash_ready_ = true;
                return e2;
            }
            if (err != ESP_OK)
            {
                err = handleInitErrors(err);
                if (err != ESP_OK)
                    return err;
            }
            flash_ready_ = true;
            return ESP_OK;
        }

        // Encrypted named partition path:
        esp_err_t err = secureInitFromKeys();
        if (err == ESP_ERR_NOT_FOUND)
        {
            // Likely missing nvs_keys or data partition label. Fallback.
            ESP_LOGW(TAG,
                     "Secure init for '%s' failed (NOT_FOUND); falling back to default 'nvs'",
                     partition_label_);
            using_named_partition_ = false;
            esp_err_t e2 = nvs_flash_init();
            if (e2 != ESP_OK)
            {
                e2 = handleInitErrors(e2);
            }
            if (e2 == ESP_OK)
                flash_ready_ = true;
            return e2;
        }
        if (err == ESP_ERR_NVS_CORRUPT_KEY_PART)
        {
            ESP_LOGW(TAG, "Key partition corrupt; trying to regenerate keys...");
            esp_err_t rec = tryRecoverCorruptKeys();
            if (rec == ESP_OK)
            {
                flash_ready_ = true;
                return ESP_OK;
            }
            // As last resort, fallback to default nvs
            ESP_LOGW(TAG,
                     "Secure recovery failed; falling back to default 'nvs'");
            using_named_partition_ = false;
            esp_err_t e2 = nvs_flash_init();
            if (e2 != ESP_OK)
            {
                e2 = handleInitErrors(e2);
            }
            if (e2 == ESP_OK)
                flash_ready_ = true;
            return e2;
        }
        if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
        {
            ESP_LOGW(TAG, "Data partition needs erase (%s); erasing...",
                     esp_err_to_name(err));
            esp_err_t e = nvs_flash_erase_partition(partition_label_);
            if (e != ESP_OK)
                return e;
            err = secureInitFromKeys();
            if (err == ESP_OK)
            {
                flash_ready_ = true;
                return ESP_OK;
            }
        }

        if (err == ESP_OK)
            flash_ready_ = true;
        return err;
    }

    esp_err_t NvsMemory::handleInitErrors(esp_err_t err_init)
    {
        if (err_init == ESP_ERR_NVS_NO_FREE_PAGES || err_init == ESP_ERR_NVS_NEW_VERSION_FOUND)
        {
            if (using_named_partition_)
            {
                ESP_LOGW(TAG, "Init error %s -> erasing partition '%s' and reinitializing",
                         esp_err_to_name(err_init), partition_label_);
                ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_flash_deinit_partition(partition_label_));
                ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_flash_erase_partition(partition_label_));
                return nvs_flash_init_partition(partition_label_);
            }
            else
            {
                ESP_LOGW(TAG, "Init error %s -> erasing default 'nvs' and reinitializing",
                         esp_err_to_name(err_init));
                ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_flash_deinit());
                ESP_ERROR_CHECK_WITHOUT_ABORT(nvs_flash_erase());
                return nvs_flash_init();
            }
        }
        return err_init;
    }

    esp_err_t NvsMemory::secureInitFromKeys()
    {
        // Find first nvs_keys partition
        const esp_partition_t *keys_part =
            esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                     ESP_PARTITION_SUBTYPE_DATA_NVS_KEYS,
                                     nullptr);
        if (!keys_part)
        {
            ESP_LOGE(TAG, "No NVS_KEYS partition found");
            return ESP_ERR_NOT_FOUND;
        }

        nvs_sec_cfg_t cfg{};
        esp_err_t err = nvs_flash_read_security_cfg(keys_part, &cfg);
        if (err == ESP_OK)
        {
            // For default NVS there is nvs_flash_secure_init(cfg),
            // but we want named partition path here.
            err = nvs_flash_secure_init_partition(partition_label_, &cfg);
            if (err != ESP_OK)
            {
                ESP_LOGE(TAG, "nvs_flash_secure_init_partition failed: %s", esp_err_to_name(err));
                return err;
            }
            return ESP_OK;
        }

        ESP_LOGW(TAG, "read_security_cfg failed: %s", esp_err_to_name(err));
        return err; // could be KEYS_NOT_INITIALIZED or CORRUPT_KEY_PART
    }

    esp_err_t NvsMemory::tryRecoverCorruptKeys()
    {
        const esp_partition_t *keys_part =
            esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                     ESP_PARTITION_SUBTYPE_DATA_NVS_KEYS,
                                     nullptr);
        if (!keys_part)
        {
            ESP_LOGE(TAG, "No NVS_KEYS partition for recovery");
            return ESP_ERR_NOT_FOUND;
        }

        ESP_LOGW(TAG, "Erasing key partition and regenerating keys...");
        esp_err_t err = nvs_flash_erase_partition_ptr(keys_part);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Erase key partition failed: %s", esp_err_to_name(err));
            return err;
        }

        nvs_sec_cfg_t cfg{};
        err = nvs_flash_generate_keys(keys_part, &cfg);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "Key generation failed: %s", esp_err_to_name(err));
            return err;
        }

        err = nvs_flash_secure_init_partition(partition_label_, &cfg);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "secure_init after key regen failed: %s", esp_err_to_name(err));
            return err;
        }

        ESP_LOGI(TAG, "Keys regenerated and partition secured");
        return ESP_OK;
    }

    esp_err_t NvsMemory::open()
    {
        if (!flash_ready_)
        {
            esp_err_t err = ensureFlashInit();
            if (err != ESP_OK)
                return err;
        }
        if (is_open_)
            return ESP_OK;

        esp_err_t err;
        if (using_named_partition_)
        {
            err = nvs_open_from_partition(partition_label_,
                                          storage_name_,
                                          NVS_READWRITE,
                                          &nvs_handle_);
        }
        else
        {
            // Default 'nvs'
            err = nvs_open(storage_name_, NVS_READWRITE, &nvs_handle_);
        }

        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "nvs_open(%s) failed: %s",
                     using_named_partition_ ? partition_label_ : "nvs",
                     esp_err_to_name(err));
            return err;
        }
        is_open_ = true;
        return ESP_OK;
    }

    void NvsMemory::close()
    {
        if (is_open_)
        {
            nvs_close(nvs_handle_);
            is_open_ = false;
        }
    }

    esp_err_t NvsMemory::eraseAll()
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;

        err = nvs_erase_all(nvs_handle_);
        if (err != ESP_OK)
            return err;

        return nvs_commit(nvs_handle_);
    }

    esp_err_t NvsMemory::erasePartitionAndReinit()
    {
        close();
        flash_ready_ = false;

        if (using_named_partition_)
        {
            esp_err_t err = nvs_flash_erase_partition(partition_label_);
            if (err != ESP_OK)
                return err;
        }
        else
        {
            esp_err_t err = nvs_flash_erase();
            if (err != ESP_OK)
                return err;
        }

        return ensureFlashInit();
    }

    // -------- Setters --------
    esp_err_t NvsMemory::setU32(const char *key, uint32_t value)
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;
        err = nvs_set_u32(nvs_handle_, key, value);
        if (err != ESP_OK)
            return err;
        return nvs_commit(nvs_handle_);
    }

    esp_err_t NvsMemory::setI32(const char *key, int32_t value)
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;
        err = nvs_set_i32(nvs_handle_, key, value);
        if (err != ESP_OK)
            return err;
        return nvs_commit(nvs_handle_);
    }

    esp_err_t NvsMemory::setU8(const char *key, uint8_t value)
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;
        err = nvs_set_u8(nvs_handle_, key, value);
        if (err != ESP_OK)
            return err;
        return nvs_commit(nvs_handle_);
    }

    esp_err_t NvsMemory::setI8(const char *key, int8_t value)
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;
        err = nvs_set_i8(nvs_handle_, key, value);
        if (err != ESP_OK)
            return err;
        return nvs_commit(nvs_handle_);
    }
    esp_err_t NvsMemory::setI16(const char *key, int16_t value)
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;
        err = nvs_set_i16(nvs_handle_, key, value);
        if (err != ESP_OK)
            return err;
        return nvs_commit(nvs_handle_);
    }
    esp_err_t NvsMemory::setU16(const char *key, uint16_t value)
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;
        err = nvs_set_u16(nvs_handle_, key, value);
        if (err != ESP_OK)
            return err;
        return nvs_commit(nvs_handle_);
    }

    esp_err_t NvsMemory::setStr(const char *key, const char *value)
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;
        err = nvs_set_str(nvs_handle_, key, value ? value : "");
        if (err != ESP_OK)
            return err;
        return nvs_commit(nvs_handle_);
    }

    esp_err_t NvsMemory::setBlob(const char *key, const void *data, size_t size)
    {
        esp_err_t err = open();
        if (err != ESP_OK)
            return err;
        err = nvs_set_blob(nvs_handle_, key, data, size);
        if (err != ESP_OK)
            return err;
        return nvs_commit(nvs_handle_);
    }

    // -------- Getters --------
    esp_err_t NvsMemory::getU32(const char *key, uint32_t &out_value) const
    {
        out_value = 0;
        if (!is_open_)
            return ESP_ERR_INVALID_STATE;
        return nvs_get_u32(nvs_handle_, key, &out_value);
    }

    esp_err_t NvsMemory::getI32(const char *key, int32_t &out_value) const
    {
        out_value = 0;
        if (!is_open_)
            return ESP_ERR_INVALID_STATE;
        return nvs_get_i32(nvs_handle_, key, &out_value);
    }

    esp_err_t NvsMemory::getU8(const char *key, uint8_t &out_value) const
    {
        out_value = 0;
        if (!is_open_)
            return ESP_ERR_INVALID_STATE;
        return nvs_get_u8(nvs_handle_, key, &out_value);
    }

    esp_err_t NvsMemory::getI8(const char *key, int8_t &out_value) const
    {
        out_value = 0;
        if (!is_open_)
            return ESP_ERR_INVALID_STATE;
        return nvs_get_i8(nvs_handle_, key, &out_value);
    }
    esp_err_t NvsMemory::getU16(const char *key, uint16_t &out_value) const
    {
        out_value = 0;
        if (!is_open_)
            return ESP_ERR_INVALID_STATE;
        return nvs_get_u16(nvs_handle_, key, &out_value);
    }
    esp_err_t NvsMemory::getI16(const char *key, int16_t &out_value) const
    {
        out_value = 0;
        if (!is_open_)
            return ESP_ERR_INVALID_STATE;
        return nvs_get_i16(nvs_handle_, key, &out_value);
    }
    esp_err_t NvsMemory::getStr(const char *key, std::string &out_value) const
    {
        out_value.clear();
        if (!is_open_)
            return ESP_ERR_INVALID_STATE;

        size_t needed = 0;
        esp_err_t err = nvs_get_str(nvs_handle_, key, nullptr, &needed);
        if (err != ESP_OK)
            return err;
        if (needed == 0)
        {
            out_value.clear();
            return ESP_OK;
        }

        std::vector<char> tmp(needed, 0);
        err = nvs_get_str(nvs_handle_, key, tmp.data(), &needed);
        if (err != ESP_OK)
            return err;

        out_value.assign(tmp.data());
        return ESP_OK;
    }

    esp_err_t NvsMemory::getBlob(const char *key, void *buffer, size_t *inout_size) const
    {
        if (!is_open_)
            return ESP_ERR_INVALID_STATE;
        if (!inout_size)
            return ESP_ERR_INVALID_ARG;

        if (*inout_size == 0)
        {
            size_t need = 0;
            esp_err_t err = nvs_get_blob(nvs_handle_, key, nullptr, &need);
            if (err != ESP_OK)
                return err;
            *inout_size = need;
            return ESP_OK;
        }

        if (buffer == nullptr)
            return ESP_ERR_INVALID_ARG;
        return nvs_get_blob(nvs_handle_, key, buffer, inout_size);
    }

    void NvsMemory::printStats() const
    {
        nvs_stats_t st{};
        // For default 'nvs', label must be nullptr to get global stats? In IDF >=5, label can be "nvs".
        const char *label = using_named_partition_ ? partition_label_ : "nvs";
        esp_err_t err = nvs_get_stats(label, &st);
        if (err == ESP_OK)
        {
            ESP_LOGI(TAG, "[%s] NVS Stats: Used=%d Free=%d Total=%d",
                     label, st.used_entries, st.free_entries, st.total_entries);
        }
        else
        {
            ESP_LOGW(TAG, "nvs_get_stats failed: %s", esp_err_to_name(err));
        }
    }

} // namespace nvswrap

// ============================================================================
// =========================== CONECTOR C EMBUTIDO =============================
// ============================================================================
//
// Implementação direta aqui das funções C declaradas em rw_data.h,
// sem precisar de rw_data.cpp separado. Usa a 'nvs' padrão.

extern "C"
{
#include "rw_data.h"
}

namespace
{
    // Static instance bound to default 'nvs' (fully legacy-compatible)
    nvswrap::NvsMemory &nvsInstance()
    {
        static nvswrap::NvsMemory s_inst(/*partition_label=*/"nvs",
                                         /*storage_name=*/"VAIR",
                                         /*encrypted=*/false);
        (void)s_inst.open(); // best-effort
        return s_inst;
    }
}

extern "C"
{
    // NOTE: Caller must free() the returned pointer.
    char *read_nvs_string_var(char *string_key)
    {
        if (!string_key)
            return nullptr;

        std::string val;
        esp_err_t err = nvsInstance().getStr(string_key, val);
        if (err != ESP_OK)
        {
            char *empty = (char *)malloc(1);
            if (empty)
                empty[0] = '\0';
            return empty;
        }

        char *buf = (char *)malloc(val.size() + 1);
        if (!buf)
            return nullptr;
        memcpy(buf, val.c_str(), val.size() + 1);
        return buf;
    }

    uint32_t read_nvs_u32_var(char *u32_var_key)
    {
        if (!u32_var_key)
            return 0;
        uint32_t out = 0;
        (void)nvsInstance().getU32(u32_var_key, out);
        return out;
    }

    int32_t read_nvs_i32_var(char *i32_var_key)
    {
        if (!i32_var_key)
            return 0;
        int32_t out = 0;
        (void)nvsInstance().getI32(i32_var_key, out);
        return out;
    }

    int8_t read_nvs_i8_var(char *int8_var_key)
    {
        if (!int8_var_key)
            return 0;
        int8_t out = 0;
        (void)nvsInstance().getI8(int8_var_key, out);
        return out;
    }

    uint8_t read_nvs_u8_var(char *u8_var_key)
    {
        if (!u8_var_key)
            return 0;
        uint8_t out = 0;
        (void)nvsInstance().getU8(u8_var_key, out);
        return out;
    }
    uint16_t read_nvs_u16_var(char *u16_var_key)
    {
        if (!u16_var_key)
            return 0;
        uint16_t out = 0;
        (void)nvsInstance().getU16(u16_var_key, out);
        return out;
    }
    uint16_t read_nvs_i16_var(char *i16_var_key)
    {
        if (!i16_var_key)
            return 0;
        int16_t out = 0;
        (void)nvsInstance().getI16(i16_var_key, out);
        return out;
    }

    void save_nvs_string_var(char *string_var_key, char *string_var_value)
    {
        if (!string_var_key)
            return;
        (void)nvsInstance().setStr(string_var_key, string_var_value ? string_var_value : "");
    }

    void save_nvs_u32_var(char *u32_var_key, uint32_t uint_var_value)
    {
        if (!u32_var_key)
            return;
        (void)nvsInstance().setU32(u32_var_key, uint_var_value);
    }

    void save_nvs_i32_var(char *i32_var_key, int32_t int_var_value)
    {
        if (!i32_var_key)
            return;
        (void)nvsInstance().setI32(i32_var_key, int_var_value);
    }

    void save_nvs_i8_var(char *int8_var_key, int8_t int8_var_value)
    {
        if (!int8_var_key)
            return;
        (void)nvsInstance().setI8(int8_var_key, int8_var_value);
    }
    void save_nvs_i16_var(char *int16_var_key, int16_t int16_var_value)
    {
        if (!int16_var_value)
            return;
        (void)nvsInstance().setI16(int16_var_key, int16_var_value);
    }
    void save_nvs_u16_var(char *uint16_var_key, uint16_t uint16_var_value)
    {
        if (!uint16_var_value)
            return;
        (void)nvsInstance().setU16(uint16_var_key, uint16_var_value);
    }

    void save_nvs_u8_var(char *u8_var_key, uint8_t uint_var_value)
    {
        if (!u8_var_key)
            return;
        (void)nvsInstance().setU8(u8_var_key, uint_var_value);
    }

    // ------------------------------ BLOB ----------------------------------

    int read_nvs_blob_var(const char *blob_key, void *buffer, size_t *inout_size)
    {
        if (!blob_key || !inout_size)
            return ESP_ERR_INVALID_ARG;

        return nvsInstance().getBlob(blob_key, buffer, inout_size);
    }

    void *read_nvs_blob_alloc(const char *blob_key, size_t *out_size)
    {
        if (out_size)
            *out_size = 0;
        if (!blob_key)
            return nullptr;

        size_t need = 0;
        esp_err_t err = nvsInstance().getBlob(blob_key, nullptr, &need);
        if (err != ESP_OK || need == 0)
            return nullptr;

        void *buf = malloc(need);
        if (!buf)
            return nullptr;

        size_t sz = need;
        err = nvsInstance().getBlob(blob_key, buf, &sz);
        if (err != ESP_OK || sz != need)
        {
            free(buf);
            return nullptr;
        }

        if (out_size)
            *out_size = need;
        return buf;
    }

    int save_nvs_blob_var(const char *blob_key, const void *data, size_t size)
    {
        if (!blob_key || (!data && size > 0))
            return ESP_ERR_INVALID_ARG;

        return nvsInstance().setBlob(blob_key, data, size);
    }
}
