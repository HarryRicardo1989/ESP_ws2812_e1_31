#include "led_manager.hpp"
#include "config.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

using namespace leds;

static const char *TAG = "LedManager";

LedManager &LedManager::getInstance()
{
    static LedManager instance;
    return instance;
}

void LedManager::delayMs(int ms)
{
    vTaskDelay(ms / portTICK_PERIOD_MS);
}

void LedManager::initStrips()
{
    strips.clear();
    strips.reserve(STRIP_COUNT);

    gpio_num_t gpios[STRIP_COUNT] = {
        STRIP0_GPIO, STRIP1_GPIO, STRIP2_GPIO, STRIP3_GPIO,
        STRIP4_GPIO, STRIP5_GPIO, STRIP6_GPIO, STRIP7_GPIO};

    int led_counts[STRIP_COUNT] = {
        STRIP0_LED_COUNT, STRIP1_LED_COUNT, STRIP2_LED_COUNT, STRIP3_LED_COUNT,
        STRIP4_LED_COUNT, STRIP5_LED_COUNT, STRIP6_LED_COUNT, STRIP7_LED_COUNT};

    for (int i = 0; i < STRIP_COUNT; i++)
    {
        LedStrip *s = new LedStrip(
            i,
            gpios[i],
            led_counts[i]); // removed (rmt_channel_t)i

        if (!s->isValid())
        {
            delete s;
            strips.push_back(nullptr);
        }
        else
        {
            strips.push_back(s);
        }
    }
}

LedStrip *LedManager::getStrip(int index)
{
    if (index < 0 || index >= (int)strips.size())
        return nullptr;
    return strips[index];
}

void LedManager::showAll()
{
    for (auto s : strips)
        if (s)
            s->show();
}

void LedManager::clearAll()
{
    for (auto s : strips)
        if (s)
            s->clear();
    showAll();
}

void LedManager::fillAll(uint8_t r, uint8_t g, uint8_t b)
{
    for (auto s : strips)
        if (s)
            s->fill(r, g, b);
    showAll();
}

void LedManager::runStartupAnimation()
{
    ESP_LOGI(TAG, "Running startup animation...");

    fillAll(0, 255, 0); // Green
    delayMs(400);

    fillAll(255, 0, 0); // Red
    delayMs(400);

    fillAll(0, 0, 255); // Blue
    delayMs(400);

    fillAll(255, 255, 255); // White
    delayMs(400);

    clearAll();
}
