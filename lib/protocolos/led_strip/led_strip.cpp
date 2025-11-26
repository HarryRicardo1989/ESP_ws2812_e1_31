#include "led_strip.hpp"
#include "esp_log.h"
#include <cstring> // memset

namespace leds
{

    static const char *TAG = "LedStrip";

    LedStrip::LedStrip(int strip_index,
                       gpio_num_t gpio_num,
                       int led_count)
        : strip_index_(strip_index),
          gpio_num_(gpio_num),
          led_count_(led_count),
          valid_(false),
          tx_channel_(nullptr),
          copy_encoder_(nullptr),
          pixel_buffer_(led_count > 0 ? static_cast<size_t>(led_count) : 0),
          symbol_buffer_()
    {
        if (led_count_ <= 0)
        {
            ESP_LOGW(TAG, "Strip %d ignored (LED_COUNT=0)", strip_index_);
            return;
        }

        // ---- Precompute timing ticks ----
        t0h_ticks_ = nsToTicks(kT0hNs, kResolutionHz);
        t0l_ticks_ = nsToTicks(kT0lNs, kResolutionHz);
        t1h_ticks_ = nsToTicks(kT1hNs, kResolutionHz);
        t1l_ticks_ = nsToTicks(kT1lNs, kResolutionHz);
        reset_ticks_ = static_cast<uint16_t>((kResolutionHz / 1000000U) * kResetUs); // ticks for reset microseconds

        // ---- Create TX channel (new RMT API) ----
        rmt_tx_channel_config_t tx_cfg = {};
        tx_cfg.gpio_num = gpio_num_;
        tx_cfg.clk_src = RMT_CLK_SRC_DEFAULT;
        tx_cfg.resolution_hz = kResolutionHz;
        tx_cfg.mem_block_symbols = 64; // symbols per memory block
        tx_cfg.trans_queue_depth = 1;  // one in-flight transaction is enough here
        tx_cfg.flags.invert_out = false;
        tx_cfg.flags.with_dma = false;

        esp_err_t err = rmt_new_tx_channel(&tx_cfg, &tx_channel_);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "rmt_new_tx_channel failed: 0x%x", err);
            return;
        }

        err = rmt_enable(tx_channel_);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "rmt_enable failed: 0x%x", err);
            return;
        }

        // ---- Create a copy encoder (we provide raw symbol buffer) ----
        rmt_copy_encoder_config_t enc_cfg = {};
        err = rmt_new_copy_encoder(&enc_cfg, &copy_encoder_);
        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "rmt_new_copy_encoder failed: 0x%x", err);
            return;
        }

        // Clear pixel buffer
        for (int i = 0; i < led_count_; ++i)
        {
            pixel_buffer_[static_cast<size_t>(i)] = {0, 0, 0};
        }

        // Pre-allocate symbol buffer: 24 bits per LED + 1 symbol for reset
        symbol_buffer_.resize(static_cast<size_t>(led_count_) * 24U + 1U);

        valid_ = true;

        ESP_LOGI(TAG, "LedStrip[%d] initialized on GPIO %d with %d LEDs (RMT new API @ %u Hz)",
                 strip_index_, static_cast<int>(gpio_num_), led_count_,
                 static_cast<unsigned>(kResolutionHz));
    }

    LedStrip::~LedStrip()
    {
        if (copy_encoder_)
        {
            rmt_del_encoder(copy_encoder_);
            copy_encoder_ = nullptr;
        }
        if (tx_channel_)
        {
            rmt_disable(tx_channel_);
            rmt_del_channel(tx_channel_);
            tx_channel_ = nullptr;
        }
    }

    bool LedStrip::isValid()
    {
        return valid_;
    }

    void LedStrip::setPixelRGB(int index, uint8_t r, uint8_t g, uint8_t b)
    {
        if (!valid_ || index < 0 || index >= led_count_)
            return;

        pixel_buffer_[static_cast<size_t>(index)] = {r, g, b};
    }

    void LedStrip::fill(uint8_t r, uint8_t g, uint8_t b)
    {
        if (!valid_)
            return;

        for (int i = 0; i < led_count_; i++)
            pixel_buffer_[static_cast<size_t>(i)] = {r, g, b};
    }

    void LedStrip::clear()
    {
        if (!valid_)
            return;

        for (int i = 0; i < led_count_; ++i)
            pixel_buffer_[static_cast<size_t>(i)] = {0, 0, 0};
    }

    void LedStrip::convertToSymbols()
    {
        // Build RMT symbols in GRB order for each LED, MSB first
        size_t pos = 0;

        for (int i = 0; i < led_count_; ++i)
        {
            const RgbColor &px = pixel_buffer_[static_cast<size_t>(i)];
            // GRB order
            uint8_t colors[3] = {px.g, px.r, px.b};

            for (int c = 0; c < 3; ++c)
            {
                for (int bit = 7; bit >= 0; --bit)
                {
                    bool one = ((colors[c] >> bit) & 0x01) != 0;

                    rmt_symbol_word_t sym{};
                    if (one)
                    {
                        // '1' bit: high T1H, low T1L
                        sym.level0 = 1;
                        sym.duration0 = t1h_ticks_;
                        sym.level1 = 0;
                        sym.duration1 = t1l_ticks_;
                    }
                    else
                    {
                        // '0' bit: high T0H, low T0L
                        sym.level0 = 1;
                        sym.duration0 = t0h_ticks_;
                        sym.level1 = 0;
                        sym.duration1 = t0l_ticks_;
                    }

                    symbol_buffer_[pos++] = sym;
                }
            }
        }

        // Append reset/latch: keep low for >50us
        rmt_symbol_word_t reset_sym{};
        reset_sym.level0 = 0;
        reset_sym.duration0 = reset_ticks_;
        reset_sym.level1 = 0;
        reset_sym.duration1 = 0; // no second phase
        symbol_buffer_[pos++] = reset_sym;

        if (pos != symbol_buffer_.size())
        {
            symbol_buffer_.resize(pos);
        }
    }

    void LedStrip::show()
    {
        if (!valid_)
            return;

        convertToSymbols();

        rmt_transmit_config_t tx_cfg{};
        tx_cfg.loop_count = 0; // no loop

        esp_err_t err = rmt_transmit(
            tx_channel_,
            copy_encoder_,
            symbol_buffer_.data(),
            symbol_buffer_.size() * sizeof(rmt_symbol_word_t),
            &tx_cfg);

        if (err != ESP_OK)
        {
            ESP_LOGE(TAG, "rmt_transmit failed: 0x%x", err);
            return;
        }

        (void)rmt_tx_wait_all_done(tx_channel_, -1);
    }

} // namespace leds
