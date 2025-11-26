#pragma once

#include <vector>
#include "driver/gpio.h"
#include "led_strip.hpp" // use LedStrip (legacy RMT), not Ws2812Strip

namespace leds
{

    class LedManager
    {
    public:
        static LedManager &getInstance();

        void initStrips();
        LedStrip *getStrip(int index);

        void showAll();
        void clearAll();
        void fillAll(uint8_t r, uint8_t g, uint8_t b);

        void runStartupAnimation();

    private:
        LedManager() = default;
        void delayMs(int ms);

        std::vector<LedStrip *> strips;
    };

} // namespace leds
