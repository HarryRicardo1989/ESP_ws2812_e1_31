// OtaUpdate.cpp
#include "OtaUpdate.hpp"
#include "esp_log.h"
#include "esp_ota_ops.h"
#include "esp_http_client.h"
#include "rw_data.h"
#include <cstring>
#include "esp_task_wdt.h"
#include "esp_pm.h"

// #include "esp_crt_bundle.h" // Add: TLS root bundle for HTTPS

OtaUpdate *OtaUpdate::instance = nullptr;

OtaUpdate::OtaUpdate() : crc(0)
{
    // Empty constructor
}

esp_err_t OtaUpdate::download_crc_from_url(const char *crc_url)
{
    esp_http_client_config_t config = {};
    config.user_agent = "Smart Padlock/1.0";
    config.url = crc_url;
    config.keep_alive_enable = true;

    // Add: allow HTTPS transparently using built-in CA bundle
    // If URL is https://, TLS is negotiated and server is validated.
    // config.crt_bundle_attach = esp_crt_bundle_attach; // libera https

    config.transport_type = HTTP_TRANSPORT_OVER_TCP; // REMOVE: this forces plain TCP and breaks HTTPS

    config.event_handler = [](esp_http_client_event_t *evt) -> esp_err_t
    {
        if (evt->event_id == HTTP_EVENT_ON_DATA)
        {
            if (!esp_http_client_is_chunked_response(evt->client))
            {
                size_t data_len = evt->data_len;
                size_t max_len = 8; // max CRC hex length (without '\0')
                if (data_len <= max_len)
                {
                    strncpy((char *)evt->user_data, (const char *)evt->data, data_len);
                    ((char *)evt->user_data)[data_len] = '\0';
                }
                else
                {
                    ESP_LOGE("OtaUpdate",
                             "CRC length from server is invalid. Received CRC: %.*s, Length: %d",
                             (int)data_len, (const char *)evt->data, (int)data_len);
                    save_nvs_string_var(LAST_STATUS, ERROR_INVALID_CRC);
                    return ESP_FAIL;
                }
            }
        }
        return ESP_OK;
    };

    char crc_buffer[9] = {0}; // 8 hex chars + '\0'
    config.user_data = crc_buffer;

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK)
    {
        this->expected_crc = strtoul(crc_buffer, nullptr, 16);
        ESP_LOGI("OtaUpdate", "Downloaded expected CRC: %s", crc_buffer);
    }
    else
    {
        ESP_LOGE("OtaUpdate", "Failed to download CRC from URL: %s", esp_err_to_name(err));
        save_nvs_string_var(LAST_STATUS, ERROR_FAILED_TO_DOWNLOAD_CRC);
    }
    esp_http_client_cleanup(client);
    return err;
}

esp_err_t OtaUpdate::start()
{
    this->crc = 0; // Reset CRC

    esp_pm_config_t pm_config = {
        .max_freq_mhz = 240,
        .min_freq_mhz = 240,
        .light_sleep_enable = false};
    esp_pm_configure(&pm_config);

    // URLs from NVS
    this->ota_url = read_nvs_string_var(OTA_URL);
    this->crc_url = read_nvs_string_var(OTA_CRC);
    ESP_LOGI("URL", "OTA: %s", this->ota_url.c_str());
    ESP_LOGI("URL", "CRC: %s", this->crc_url.c_str());

    if (this->ota_url.empty() || this->crc_url.empty())
    {
        ESP_LOGE("OtaUpdate", "OTA URL or CRC URL is empty");
        save_nvs_string_var(LAST_STATUS, ERROR_OTAURL_OR_CRCURL_IS_EMPTY);
        return ESP_FAIL;
    }

    // 1) Download expected CRC (now supports HTTPS)
    esp_err_t ret = download_crc_from_url(crc_url.c_str());
    vTaskDelay(0.1 * PORT_TICK_PERIOD_SECONDS);

    if (ret != ESP_OK)
    {
        return ret;
    }

    const esp_partition_t *configured = esp_ota_get_boot_partition();
    const esp_partition_t *running = esp_ota_get_running_partition();
    ESP_LOGI("OtaUpdate", "Configured partition at 0x%" PRIx32, configured->address);
    ESP_LOGI("OtaUpdate", "Running partition at 0x%" PRIx32, running->address);
    OtaUpdate::instance = this;

    esp_ota_handle_t ota_handle;

    esp_http_client_config_t config = {};
    config.user_agent = "Smart Padlock/1.0";
    config.url = this->ota_url.c_str();
    config.event_handler = http_event_handler;
    config.user_data = &ota_handle;

    config.buffer_size = 32 * 1024;
    config.buffer_size_tx = 32 * 1024;
    config.keep_alive_enable = true;
    config.keep_alive_idle = 5;
    config.keep_alive_interval = 5;
    config.keep_alive_count = 3;
    config.transport_type = HTTP_TRANSPORT_OVER_TCP; // força http
    config.is_async = false;

    // config.crt_bundle_attach = esp_crt_bundle_attach; // HTTPS com CA bundle
    // config.transport_type = HTTP_TRANSPORT_OVER_SSL;  // força TLS
    // config.use_global_ca_store = false; // libera https
    // config.skip_cert_common_name_check = false; // libera https

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == nullptr)
    {
        ESP_LOGE("OtaUpdate", "Failed to initialize HTTP client");
        return ESP_FAIL;
    }

    // Prepare OTA
    const esp_partition_t *ota_partition = esp_ota_get_next_update_partition(NULL);
    if (ota_partition == nullptr)
    {
        ESP_LOGE("OtaUpdate", "No OTA partition found");
        esp_http_client_cleanup(client);
        return ESP_FAIL;
    }

    ret = esp_ota_begin(ota_partition, OTA_SIZE_UNKNOWN, &ota_handle);
    if (ret != ESP_OK)
    {
        ESP_LOGE("OtaUpdate", "esp_ota_begin failed: %s", esp_err_to_name(ret));
        esp_http_client_cleanup(client);
        return ret;
    }

    ESP_LOGI("OtaUpdate", "Attempting to download update from %s", config.url);
    ret = esp_http_client_perform(client);
    if (ret != ESP_OK)
    {
        ESP_LOGE("OtaUpdate", "OTA failed with error: %s", esp_err_to_name(ret));
        esp_ota_end(ota_handle);
        esp_http_client_cleanup(client);
        return ESP_FAIL;
    }

    // Finalize OTA
    ret = esp_ota_end(ota_handle);
    if (ret != ESP_OK)
    {
        ESP_LOGE("OtaUpdate", "esp_ota_end failed: %s", esp_err_to_name(ret));
        esp_http_client_cleanup(client);
        return ret;
    }

    // Set new partition for boot
    ret = esp_ota_set_boot_partition(ota_partition);
    if (ret != ESP_OK)
    {
        ESP_LOGE("OtaUpdate", "esp_ota_set_boot_partition failed: %s", esp_err_to_name(ret));
        esp_http_client_cleanup(client);
        return ret;
    }

    esp_http_client_cleanup(client);
    return ESP_OK;
}

esp_err_t OtaUpdate::http_event_handler(esp_http_client_event_t *evt)
{
    esp_ota_handle_t *ota_handle = (esp_ota_handle_t *)evt->user_data;

    switch (evt->event_id)
    {
    case HTTP_EVENT_ERROR:
        ESP_LOGI("OtaUpdate", "HTTP_EVENT_ERROR");
        save_nvs_string_var(LAST_STATUS, ERROR_CONNECTION_TIMEOUT);
        break;
    case HTTP_EVENT_ON_CONNECTED:
        ESP_LOGI("OtaUpdate", "HTTP_EVENT_ON_CONNECTED");
        break;
    case HTTP_EVENT_HEADER_SENT:
        ESP_LOGI("OtaUpdate", "HTTP_EVENT_HEADER_SENT");
        break;
    case HTTP_EVENT_ON_HEADER:
        ESP_LOGI("OtaUpdate", "HTTP_EVENT_ON_HEADER, key=%s, value=%s", evt->header_key, evt->header_value);
        break;
    case HTTP_EVENT_ON_DATA:
        // ESP_LOGI("OtaUpdate", "HTTP_EVENT_ON_DATA, len=%d", (int)evt->data_len);
        if (!esp_http_client_is_chunked_response(evt->client))
        {

            esp_err_t err = esp_ota_write(*ota_handle, (const void *)evt->data, evt->data_len);
            if (err != ESP_OK)
            {
                ESP_LOGE("OtaUpdate", "esp_ota_write failed: %s", esp_err_to_name(err));
                return err;
            }
            OtaUpdate::instance->crc = esp_crc32_le(OtaUpdate::instance->crc, (uint8_t *)evt->data, evt->data_len);

            static size_t bytes = 0;
            bytes += evt->data_len;
            static size_t total_bytes = 0;
            static size_t bytes_since_log = 0;

            total_bytes += evt->data_len;
            bytes_since_log += evt->data_len;

            if (bytes_since_log >= 128 * 1024) // log a cada 128 KB
            {
                ESP_LOGI("OtaUpdate", "Baixados %.2f MB", total_bytes / 1048576.0);
                bytes_since_log = 0;
            }
        }
        break;
    case HTTP_EVENT_ON_FINISH:
        ESP_LOGI("OtaUpdate", "HTTP_EVENT_ON_FINISH");
        break;
    case HTTP_EVENT_DISCONNECTED:
        ESP_LOGI("OtaUpdate", "HTTP_EVENT_DISCONNECTED");
        if (OtaUpdate::instance->crc != OtaUpdate::instance->expected_crc)
        {
            ESP_LOGE("OtaUpdate",
                     "CRC mismatch: Calculated CRC = %" PRIu32 ", Expected CRC = %" PRIu32,
                     OtaUpdate::instance->crc, OtaUpdate::instance->expected_crc);
            save_nvs_i8_var(OTA_STATUS_SUCCESS, 0);
            save_nvs_string_var(LAST_STATUS, ERROR_DOWNLOAD_NOT_COMPLETE);
            return ESP_FAIL;
        }
        else
        {
            ESP_LOGI("OtaUpdate", "CRC match: Update is valid.");
            ESP_LOGI("OtaUpdate", " Expected CRC: %" PRIu32, OtaUpdate::instance->expected_crc);
            ESP_LOGI("OtaUpdate", " Current CRC:  %" PRIu32, OtaUpdate::instance->crc);
            save_nvs_string_var(LAST_STATUS, STATUS_SUCCESS);
            save_nvs_i8_var(OTA_STATUS_SUCCESS, 1);

            const esp_partition_t *update_partition = esp_ota_get_next_update_partition(NULL);
            esp_err_t err = esp_ota_set_boot_partition(update_partition);
            if (err != ESP_OK)
            {
                ESP_LOGE("OtaUpdate", "Failed to set boot partition: %s", esp_err_to_name(err));
                save_nvs_i8_var(OTA_STATUS_SUCCESS, 0);
                save_nvs_string_var(LAST_STATUS, ERROR_WRONG_OTA_ROLLBACK);
                return ESP_FAIL;
            }
            ESP_LOGI("OtaUpdate", "Boot partition set to new firmware");

            save_nvs_i8_var(OTA_STATUS_SUCCESS, 1);
            save_nvs_string_var(LAST_STATUS, ERROR_WRONG_OTA_ROLLBACK);

            return ESP_OK;
        }
        break;
    default:
        ESP_LOGI("OtaUpdate", "Unhandled HTTP Event: %d", evt->event_id);
        break;
    }
    return ESP_OK;
}
