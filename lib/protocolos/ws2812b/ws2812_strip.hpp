#pragma once

#include <cstdint>
#include <vector>
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "led_strip.h"

namespace led
{
    class Ws2812Strip
    {
    public:
        Ws2812Strip(gpio_num_t gpio_num,
                    uint16_t led_count,
                    uint32_t resolution_hz = kDefaultResolutionHz);

        ~Ws2812Strip();

        bool isInitialized() const;

        void setBrightness(float brightness);

        void setPixel(uint16_t index, uint8_t red, uint8_t green, uint8_t blue);

        void fill(uint8_t red, uint8_t green, uint8_t blue);

        void clear();

        void show();

        uint16_t getLedCount() const { return led_count; }

        gpio_num_t getGpioNum() const { return gpio_num; }

    private:
        static constexpr const char *kTag = "Ws2812Strip";
        static constexpr float kDefaultBrightness;
        static constexpr uint32_t kDefaultResolutionHz = 10 * 1000 * 1000; // 10 MHz

        gpio_num_t gpio_num;
        uint16_t led_count;
        float brightness;
        led_strip_handle_t strip_handle;
        std::vector<uint8_t> pixel_buffer;

        esp_err_t init(uint32_t resolution_hz);

        uint8_t applyBrightness(uint8_t value) const;
    };
} // namespace led
