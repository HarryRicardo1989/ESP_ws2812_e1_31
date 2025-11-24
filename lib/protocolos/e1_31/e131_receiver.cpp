#include "e131_receiver.hpp"

#include <cstring>
#include "lwip/sockets.h"
#include "lwip/inet.h"
#include "lwip/netdb.h"

static constexpr gpio_num_t kStripGpioArray[STRIP_COUNT] = {
    STRIP0_GPIO,
    STRIP1_GPIO,
    STRIP2_GPIO,
    STRIP3_GPIO,
    STRIP4_GPIO,
    STRIP5_GPIO,
    STRIP6_GPIO,
    STRIP7_GPIO,
};

static constexpr uint16_t kStripLedCountArray[STRIP_COUNT] = {
    STRIP0_LED_COUNT,
    STRIP1_LED_COUNT,
    STRIP2_LED_COUNT,
    STRIP3_LED_COUNT,
    STRIP4_LED_COUNT,
    STRIP5_LED_COUNT,
    STRIP6_LED_COUNT,
    STRIP7_LED_COUNT,
};

static constexpr uint16_t kStripUniverseStartArray[STRIP_COUNT] = {
    STRIP0_UNIVERSE_START,
    STRIP1_UNIVERSE_START,
    STRIP2_UNIVERSE_START,
    STRIP3_UNIVERSE_START,
    STRIP4_UNIVERSE_START,
    STRIP5_UNIVERSE_START,
    STRIP6_UNIVERSE_START,
    STRIP7_UNIVERSE_START,
};

namespace net
{
    E131Receiver::E131Receiver(led::Ws2812Strip *strips[STRIP_COUNT])
        : socket_fd(-1),
          task_handle(nullptr),
          strips(strips),
          universe_map_count(0)
    {
        buildUniverseMap();
    }

    void E131Receiver::buildUniverseMap()
    {
        universe_map_count = 0;

        const uint16_t leds_per_full_universe =
            static_cast<uint16_t>(DMX_CHANNELS_PER_UNIVERSE / DMX_CHANNELS_PER_LED); // 170

        for (uint8_t strip_index = 0; strip_index < STRIP_COUNT; ++strip_index)
        {
            uint16_t led_count = kStripLedCountArray[strip_index];
            if (led_count == 0)
            {
                continue;
            }

            uint16_t base_universe = kStripUniverseStartArray[strip_index];
            uint16_t remaining_leds = led_count;
            uint16_t led_offset = 0;
            uint8_t universe_idx = 0;

            while (remaining_leds > 0 && universe_idx < MAX_UNIVERSES_PER_STRIP)
            {
                uint16_t leds_in_this_universe =
                    (remaining_leds > leds_per_full_universe) ? leds_per_full_universe : remaining_leds;

                if (universe_map_count >= MAX_UNIVERSES_TOTAL)
                {
                    break;
                }

                UniverseMapEntry &entry = universe_map[universe_map_count++];
                entry.universe = static_cast<uint16_t>(base_universe + universe_idx);
                entry.strip_index = strip_index;
                entry.first_led = led_offset;
                entry.leds_in_universe = leds_in_this_universe;

                remaining_leds =
                    static_cast<uint16_t>(remaining_leds - leds_in_this_universe);
                led_offset =
                    static_cast<uint16_t>(led_offset + leds_in_this_universe);
                universe_idx++;
            }
        }

        ESP_LOGI(kTag, "Universe map built with %u entries",
                 static_cast<unsigned>(universe_map_count));
    }

    esp_err_t E131Receiver::start()
    {
        if (socket_fd != -1)
        {
            return ESP_OK;
        }

        socket_fd = ::socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
        if (socket_fd < 0)
        {
            ESP_LOGE(kTag, "Failed to create socket");
            return ESP_FAIL;
        }

        int reuse = 1;
        if (setsockopt(socket_fd, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse)) < 0)
        {
            ESP_LOGW(kTag, "setsockopt(SO_REUSEADDR) failed");
        }

        sockaddr_in addr = {};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(kE131Port);
        addr.sin_addr.s_addr = htonl(INADDR_ANY);

        if (bind(socket_fd, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) < 0)
        {
            ESP_LOGE(kTag, "bind failed");
            ::close(socket_fd);
            socket_fd = -1;
            return ESP_FAIL;
        }

        BaseType_t res = xTaskCreate(
            &E131Receiver::taskEntry,
            "e131_task",
            4096,
            this,
            6,
            &task_handle);

        if (res != pdPASS)
        {
            ESP_LOGE(kTag, "Failed to create E1.31 task");
            ::close(socket_fd);
            socket_fd = -1;
            return ESP_FAIL;
        }

        ESP_LOGI(kTag, "E1.31 receiver started on UDP port %u", kE131Port);
        return ESP_OK;
    }

    void E131Receiver::taskEntry(void *arg)
    {
        auto *instance = static_cast<E131Receiver *>(arg);
        instance->taskLoop();
    }

    void E131Receiver::taskLoop()
    {
        uint8_t buffer[700];

        while (true)
        {
            sockaddr_in source_addr = {};
            socklen_t addr_len = sizeof(source_addr);

            ssize_t length = recvfrom(
                socket_fd,
                buffer,
                sizeof(buffer),
                0,
                reinterpret_cast<sockaddr *>(&source_addr),
                &addr_len);

            if (length < 0)
            {
                vTaskDelay(pdMS_TO_TICKS(2));
                continue;
            }

            handlePacket(buffer, length);
        }
    }

    void E131Receiver::handlePacket(uint8_t *buffer, ssize_t length)
    {
        if (length <= static_cast<ssize_t>(kE131DmxDataOffset))
        {
            return;
        }

        if (length <= static_cast<ssize_t>(kE131UniverseOffset + 1))
        {
            return;
        }

        uint16_t universe = static_cast<uint16_t>(buffer[kE131UniverseOffset] << 8 |
                                                  buffer[kE131UniverseOffset + 1]);

        const uint8_t *dmx_data = buffer + kE131DmxDataOffset;
        size_t dmx_length = static_cast<size_t>(length) - kE131DmxDataOffset;

        mapUniverseToLeds(universe, dmx_data, dmx_length);
    }

    void E131Receiver::mapUniverseToLeds(uint16_t universe,
                                         const uint8_t *dmx_data,
                                         size_t dmx_length)
    {
        for (uint16_t i = 0; i < universe_map_count; ++i)
        {
            const UniverseMapEntry &entry = universe_map[i];
            if (entry.universe != universe)
            {
                continue;
            }

            if (entry.strip_index >= STRIP_COUNT)
            {
                return;
            }

            led::Ws2812Strip *strip = strips[entry.strip_index];
            if (strip == nullptr || !strip->isInitialized())
            {
                return;
            }

            uint16_t leds_to_write = entry.leds_in_universe;
            for (uint16_t led_idx = 0; led_idx < leds_to_write; ++led_idx)
            {
                size_t channel_index = static_cast<size_t>(led_idx) * DMX_CHANNELS_PER_LED;
                if (channel_index + 2 >= dmx_length)
                {
                    break;
                }

                uint8_t red = dmx_data[channel_index + 0];
                uint8_t green = dmx_data[channel_index + 1];
                uint8_t blue = dmx_data[channel_index + 2];

                uint16_t global_led_index =
                    static_cast<uint16_t>(entry.first_led + led_idx);

                strip->setPixel(global_led_index, red, green, blue);
            }

            return;
        }
    }

} // namespace net
