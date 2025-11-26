#pragma once

#include <cstdint>
#include <cstddef>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/sockets.h"
#include "config.h"
#include "led_strip/led_strip.hpp" // <-- caminho corrigido

namespace net
{
    static constexpr uint16_t kE131Port = 5568;
    static constexpr size_t kE131UniverseOffset = 113;
    static constexpr size_t kE131DmxDataOffset = 126;
    static constexpr const char *kTag = "E131";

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
        explicit E131Receiver(leds::LedStrip *strips[STRIP_COUNT])
            : socket_fd(-1), task_handle(nullptr), universe_map_count(0)
        {
            for (int i = 0; i < STRIP_COUNT; ++i)
                this->strips[i] = strips[i];
        }

        esp_err_t start();

    private:
        static void taskEntry(void *arg);
        void taskLoop();
        void handlePacket(uint8_t *buffer, ssize_t length);
        void mapUniverseToLeds(uint16_t universe, const uint8_t *dmx_data, size_t dmx_length);
        void buildUniverseMap();

        int socket_fd;
        TaskHandle_t task_handle;
        leds::LedStrip *strips[STRIP_COUNT];

        static constexpr uint16_t MAX_UNIVERSES_PER_STRIP = (MAX_LEDS_PER_STRIP + 169) / 170;
        static constexpr uint16_t MAX_UNIVERSES_TOTAL = STRIP_COUNT * MAX_UNIVERSES_PER_STRIP;

        UniverseMapEntry universe_map[MAX_UNIVERSES_TOTAL];
        uint16_t universe_map_count;
    };

} // namespace net
