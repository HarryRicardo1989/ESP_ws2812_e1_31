#include "esp_init.hpp"
#include "esp_sleep.h"
#include "esp_task_wdt.h"

WiFiManager *wifi = nullptr;

void init(void)
{

    esp_err_t ret = nvs_flash_init();
    ESP_LOGI("NVS", "INIT");
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
}

void tryConnectToWiFi()
{
    if (wifi == nullptr)
    {
        wifi = new WiFiManager();
    }

    if (!wifi->isConnected())
    {
        char *ssid = read_nvs_string_var(WIFI_SSID);
        char *password = read_nvs_string_var(WIFI_PASS);
        wifi->connect(ssid, password);

        if (!waitForWiFiConnection(wifi, 30))
        {
            save_nvs_string_var(WIFI_IP, (char *)"Unconnected");
            save_nvs_string_var(WIFISSID, (char *)"Unconnected");
            esp_restart();
            return;
        }

        char buffer[20];
        esp_ip4_addr_t ip = wifi->getIP();
        ESP_LOGI("WIFI-STATUS", "Successfully connected to %s with IP: " IPSTR, wifi->getSSID(), IP2STR(&ip));

        sprintf(buffer, "IP:%d.%d.%d.%d", IP2STR(&ip));

        save_nvs_string_var(WIFISSID, wifi->getSSID());
        save_nvs_string_var(WIFI_IP, buffer);
    }
    else
    {
        ESP_LOGI("WIFI-STATUS", "Already connected.");
    }
}

bool waitForWiFiConnection(WiFiManager *wifi, int timeoutSeconds)
{
    int waitedSeconds = 0;
    ESP_LOGW("WDT", "TASK wait for wifi connection");

    while (!wifi->isConnected() || wifi->getIP().addr == 0)
    {
        if (waitedSeconds >= timeoutSeconds)
        {
            ESP_LOGE("WIFI-STATUS", "Timeout waiting for connection.");
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
        waitedSeconds++;
        ESP_LOGI("WIFI-STATUS", "Waiting for WiFi connection and valid IP...");
    }
    return true;
}

extern "C"
{
    void cleanup()
    {
        if (wifi != nullptr)
        {

            esp_wifi_stop(); // se estiver usando Wi-Fi
            delete wifi;
            wifi = nullptr;
        }
    }
}
