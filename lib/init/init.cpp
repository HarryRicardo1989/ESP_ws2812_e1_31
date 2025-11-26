#include "init.hpp"
#include "led_strip/led_manager.hpp"
#include "e1_31/e131_receiver.hpp"
#include "esp_log.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "config.h"
#include "WIFI/wifi_manager.hpp"

static const char *TAG = "INIT";

void init()
{
    ESP_LOGI(TAG, "Inicializando NVS...");
    nvs_flash_init();

    ESP_LOGI(TAG, "Inicializando strips (RMT legacy)...");
    leds::LedManager::getInstance().initStrips();
}

void initWifi()
{
    ESP_LOGI(TAG, "Iniciando WiFi Manager...");

    static WiFiManager wifi_manager;                  // tipo agora visível
    wifi_manager.connect(kWifiSsid, kWifiPassphrase); // credenciais em config.h

    while (!wifi_manager.isConnected())
    {
        ESP_LOGI(TAG, "Aguardando conexão Wi-Fi...");
        vTaskDelay(pdMS_TO_TICKS(500));
    }

    ESP_LOGI(TAG, "Wi-Fi conectado com sucesso!");

    // Animação de startup (verde->vermelho->azul->branco->apaga)
    leds::LedManager::getInstance().runStartupAnimation();
}

void startE131()
{
    // Pega ponteiros das tiras gerenciadas pelo LedManager (RMT legacy)
    static leds::LedStrip *strips[STRIP_COUNT];
    for (int i = 0; i < STRIP_COUNT; ++i)
        strips[i] = leds::LedManager::getInstance().getStrip(i);

    static net::E131Receiver receiver(strips);
    ESP_LOGI(TAG, "Inicializando E1.31 (UDP 5568)...");
    receiver.start();
}