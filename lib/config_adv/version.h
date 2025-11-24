#pragma once
#include "esp_app_format.h"
#include "esp_ota_ops.h"

#define MANUFACTORY (char *)"ASSA ABLOY"

#define FIRMWARE_VERSION_MAJOR 1    // 0 = DEV, 1+ = PROD
#define FIRMWARE_VERSION_MINOR 8    // MINOR version when you add functionality in a backwards compatible manner
#define FIRMWARE_VERSION_PATCH 2    // PATCH MAINTENANCE release number (bugfixes only)
#define FIRMWARE_VERSION_SUFFIX rc2 // BUILD SUFIX (Release Candidate)

#define STRINGIFY_HELPER(x) #x
#define STRINGIFY(x) STRINGIFY_HELPER(x)

#ifdef FIRMWARE_VERSION_SUFFIX
#define FIRMWARE_VERSION_STRING       \
    STRINGIFY(FIRMWARE_VERSION_MAJOR) \
    "." STRINGIFY(FIRMWARE_VERSION_MINOR) "." STRINGIFY(FIRMWARE_VERSION_PATCH) STRINGIFY(FIRMWARE_VERSION_SUFFIX)
#else
#define FIRMWARE_VERSION_STRING       \
    STRINGIFY(FIRMWARE_VERSION_MAJOR) \
    "." STRINGIFY(FIRMWARE_VERSION_MINOR) "." STRINGIFY(FIRMWARE_VERSION_PATCH)
#endif

#if FIRMWARE_VERSION_MAJOR == 0 || FIRMWARE_VERSION_MAJOR == 99
#define DEV_MODE_FW
#else
#define PROD_MODE_FW
#endif

#ifdef PROD_MODE_FW
#undef ESP_LOGI
#undef ESP_LOGW
#undef ESP_LOGE
#undef ESP_LOGD
#undef ESP_LOGV

#define ESP_LOGI(tag, fmt, ...) \
    do                          \
    {                           \
    } while (0)
#define ESP_LOGW(tag, fmt, ...) \
    do                          \
    {                           \
    } while (0)
#define ESP_LOGE(tag, fmt, ...) \
    do                          \
    {                           \
    } while (0)
#define ESP_LOGD(tag, fmt, ...) \
    do                          \
    {                           \
    } while (0)
#define ESP_LOGV(tag, fmt, ...) \
    do                          \
    {                           \
    } while (0)
#endif