#pragma once

#include "config.h"
#include "esp_err.h"
#include "esp_http_client.h"
#include "esp_crc.h"
#include <inttypes.h>
#include <string>

class OtaUpdate
{
public:
    static OtaUpdate *instance;

    OtaUpdate();

    esp_err_t start();

private:
    std::string ota_url;
    std::string crc_url;
    uint32_t crc;
    uint32_t expected_crc;

    esp_err_t download_crc_from_url(const char *crc_url);
    static esp_err_t http_event_handler(esp_http_client_event_t *evt);
};
