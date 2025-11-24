#pragma once

#include <cstdint>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_err.h"
#include "esp_log.h"

#include "ws2812_strip.hpp"
#include "config.hpp"

namespace net
{
    struct UniverseMapEntry
    {
        uint16_t universe;
        uint8_t strip_index;
        uint16_t first_led;
        uint16_t leds_in_universe;
    };

    class E131Receiver
    {
    public:
        E131Receiver(led::Ws2812Strip *strips[STRIP_COUNT]);

        esp_err_t start();

    private:
        static constexpr const char *kTag = "E131Receiver";
        static constexpr uint16_t kE131Port = 5568;
        static constexpr size_t kE131UniverseOffset = 113;
        static constexpr size_t kE131DmxDataOffset = 126;

        int socket_fd;
        TaskHandle_t task_handle;
        led::Ws2812Strip **strips;

        UniverseMapEntry universe_map[MAX_UNIVERSES_TOTAL];
        uint16_t universe_map_count;

        static void taskEntry(void *arg);

        void taskLoop();

        void handlePacket(uint8_t *buffer, ssize_t length);

        void buildUniverseMap();

        void mapUniverseToLeds(uint16_t universe,
                               const uint8_t *dmx_data,
                               size_t dmx_length);
    };
} // namespace net
