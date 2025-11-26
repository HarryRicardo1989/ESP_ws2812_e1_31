#pragma once

// Comments in English
#include <vector>
#include <cstdint>
#include "esp_err.h"
#include "driver/gpio.h"
#include "driver/rmt_tx.h" // New RMT TX API (no deprecated headers)

namespace leds
{

    struct RgbColor
    {
        uint8_t r;
        uint8_t g;
        uint8_t b;
    };

    class LedStrip
    {
    public:
        // Removed legacy rmt_channel_t param (not present in new API)
        LedStrip(int strip_index,
                 gpio_num_t gpio_num,
                 int led_count);

        ~LedStrip();

        bool isValid();

        void setPixelRGB(int index, uint8_t r, uint8_t g, uint8_t b);
        void fill(uint8_t r, uint8_t g, uint8_t b);
        void clear();
        void show();

    private:
        void convertToSymbols(); // Convert pixel buffer (GRB) to RMT symbols

        // Timing helpers
        static inline uint16_t nsToTicks(uint32_t ns, uint32_t res_hz)
        {
            // ticks = (resolution_hz * ns) / 1e9
            return static_cast<uint16_t>((static_cast<uint64_t>(res_hz) * ns) / 1000000000ULL);
        }

    private:
        // Config / state
        int strip_index_;
        gpio_num_t gpio_num_;
        int led_count_;
        bool valid_;

        // RMT handles
        rmt_channel_handle_t tx_channel_;
        rmt_encoder_handle_t copy_encoder_;

        // Pixel buffer (RGB stored, we will send in GRB)
        std::vector<RgbColor> pixel_buffer_;

        // Prepared RMT symbols
        std::vector<rmt_symbol_word_t> symbol_buffer_;

        // RMT resolution (Hz)
        static constexpr uint32_t kResolutionHz = 20'000'000; // 20 MHz (50 ns / tick)

        // WS2812 timings (ns)
        static constexpr uint32_t kT0hNs = 350;  // '0' high
        static constexpr uint32_t kT0lNs = 800;  // '0' low
        static constexpr uint32_t kT1hNs = 700;  // '1' high
        static constexpr uint32_t kT1lNs = 600;  // '1' low
        static constexpr uint32_t kResetUs = 80; // >50us reset/latch time

        // Derived ticks (computed once in ctor)
        uint16_t t0h_ticks_;
        uint16_t t0l_ticks_;
        uint16_t t1h_ticks_;
        uint16_t t1l_ticks_;
        uint16_t reset_ticks_;
    };

} // namespace leds
