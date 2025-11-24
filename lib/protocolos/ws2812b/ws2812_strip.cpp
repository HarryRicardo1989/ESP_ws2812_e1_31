#include "ws2812_strip.hpp"

namespace led
{
    constexpr float Ws2812Strip::kDefaultBrightness = 1.0f;

    Ws2812Strip::Ws2812Strip(gpio_num_t gpio_num,
                             uint16_t led_count,
                             uint32_t resolution_hz)
        : gpio_num(gpio_num),
          led_count(led_count),
          brightness(kDefaultBrightness),
          strip_handle(nullptr),
          pixel_buffer(led_count * 3, 0)
    {
        if (led_count == 0)
        {
            ESP_LOGW(kTag, "Strip on GPIO %d disabled (0 LEDs)", gpio_num);
            return;
        }

        esp_err_t err = init(resolution_hz);
        if (err != ESP_OK)
        {
            ESP_LOGE(kTag, "Failed to init strip on GPIO %d, err=0x%x", gpio_num, err);
        }
    }

    Ws2812Strip::~Ws2812Strip()
    {
        if (strip_handle != nullptr)
        {
            esp_err_t err = led_strip_del(strip_handle);
            if (err != ESP_OK)
            {
                ESP_LOGE(kTag, "Failed to delete led_strip handle, err=0x%x", err);
            }
            strip_handle = nullptr;
        }
    }

    esp_err_t Ws2812Strip::init(uint32_t resolution_hz)
    {
        led_strip_config_t strip_config = {};
        strip_config.strip_gpio_num = static_cast<int>(gpio_num);
        strip_config.max_leds = led_count;
        strip_config.led_pixel_format = LED_PIXEL_FORMAT_GRB;
        strip_config.led_model = LED_MODEL_WS2812;
        strip_config.flags.invert_out = false;

        led_strip_rmt_config_t rmt_config = {};
        rmt_config.clk_src = RMT_CLK_SRC_DEFAULT;
        rmt_config.resolution_hz = resolution_hz;
        rmt_config.mem_block_symbols = 64;
        rmt_config.flags.with_dma = false;

        esp_err_t err = led_strip_new_rmt_ws2812(&strip_config, &rmt_config, &strip_handle);
        if (err != ESP_OK)
        {
            ESP_LOGE(kTag, "led_strip_new_rmt_ws2812 failed, err=0x%x", err);
            strip_handle = nullptr;
            return err;
        }

        err = led_strip_clear(strip_handle);
        if (err != ESP_OK)
        {
            ESP_LOGE(kTag, "led_strip_clear failed, err=0x%x", err);
            return err;
        }

        ESP_LOGI(kTag, "WS2812 strip initialized on GPIO %d with %u LEDs",
                 gpio_num, static_cast<unsigned>(led_count));

        return ESP_OK;
    }

    bool Ws2812Strip::isInitialized() const
    {
        return (strip_handle != nullptr) && (led_count > 0);
    }

    void Ws2812Strip::setBrightness(float new_brightness)
    {
        if (new_brightness < 0.0f)
        {
            new_brightness = 0.0f;
        }
        else if (new_brightness > 1.0f)
        {
            new_brightness = 1.0f;
        }
        brightness = new_brightness;
    }

    uint8_t Ws2812Strip::applyBrightness(uint8_t value) const
    {
        float scaled = static_cast<float>(value) * brightness;
        if (scaled > 255.0f)
        {
            scaled = 255.0f;
        }
        if (scaled < 0.0f)
        {
            scaled = 0.0f;
        }
        return static_cast<uint8_t>(scaled);
    }

    void Ws2812Strip::setPixel(uint16_t index, uint8_t red, uint8_t green, uint8_t blue)
    {
        if (!isInitialized())
        {
            return;
        }

        if (index >= led_count)
        {
            return;
        }

        size_t base = static_cast<size_t>(index) * 3;
        pixel_buffer[base + 0] = red;
        pixel_buffer[base + 1] = green;
        pixel_buffer[base + 2] = blue;
    }

    void Ws2812Strip::fill(uint8_t red, uint8_t green, uint8_t blue)
    {
        if (!isInitialized())
        {
            return;
        }

        for (uint16_t i = 0; i < led_count; ++i)
        {
            setPixel(i, red, green, blue);
        }
    }

    void Ws2812Strip::clear()
    {
        if (!isInitialized())
        {
            return;
        }

        std::fill(pixel_buffer.begin(), pixel_buffer.end(), 0);

        esp_err_t err = led_strip_clear(strip_handle);
        if (err != ESP_OK)
        {
            ESP_LOGE(kTag, "led_strip_clear failed, err=0x%x", err);
        }
    }

    void Ws2812Strip::show()
    {
        if (!isInitialized())
        {
            return;
        }

        for (uint16_t i = 0; i < led_count; ++i)
        {
            size_t base = static_cast<size_t>(i) * 3;
            uint8_t red = applyBrightness(pixel_buffer[base + 0]);
            uint8_t green = applyBrightness(pixel_buffer[base + 1]);
            uint8_t blue = applyBrightness(pixel_buffer[base + 2]);

            esp_err_t err = led_strip_set_pixel(strip_handle, i, red, green, blue);
            if (err != ESP_OK)
            {
                ESP_LOGE(kTag, "led_strip_set_pixel failed at index %u, err=0x%x",
                         static_cast<unsigned>(i), err);
                return;
            }
        }

        esp_err_t err = led_strip_refresh(strip_handle);
        if (err != ESP_OK)
        {
            ESP_LOGE(kTag, "led_strip_refresh failed, err=0x%x", err);
        }
    }

} // namespace led
