/**
 * @file tasks_common.h
 * @author Ricardo da Costa Paschoali (ricardo.paschoali@assaabloy.com)
 * @brief ALL of tasks things and commom defines
 * @date 2024-09-08
 *
 * @copyright Copyright (c) 2024
 *
 */
#pragma once

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// #define VERBOSE_DEBUG_AUTO_REBOOT

#define PORT_TICK_PERIOD_SECONDS (1000 / portTICK_PERIOD_MS)
#define SECONDS 1000000
// Tasks
#define WIFI_APP_TASK_STACK_SIZE 4096
#define WIFI_APP_TASK_PRIORITY 5
#define WIFI_APP_TASK_CORE_ID 0

#define HTTP_SERVER_TASK_STACK_SIZE 8192
#define HTTP_SERVER_TASK_PRIORITY 4
#define HTTP_SERVER_TASK_CORE_ID 0

#define HTTP_SERVER_MONITOR_STACK_SIZE 4096
#define HTTP_SERVER_MONITOR_PRIORITY 3
#define HTTP_SERVER_MONITOR_CORE_ID 0

#define VTASK_CORE_ID_BATTERY_VOLTAGE 1
#define VTASK_PRIORITY_BATTERY_VOLTAGE 5
#define VTASK_STACK_SIZE_BATTERY_VOLTAGE configMINIMAL_STACK_SIZE + 2048
#define VTASK_PRIORITY_SLEEP_TIMER 1
#define VTASK_STACK_SIZE_SLEEP_TIMER configMINIMAL_STACK_SIZE + 1024

#define VTASK_CORE_ID_DEEP_SLEEP 1
#define VTASK_PRIORITY_DEEP_SLEEP 2
#define VTASK_STACK_SIZE_DEEP_SLEEP configMINIMAL_STACK_SIZE + 4096

#define VTASK_PRIORITY_BLINK_COLOR 1
#define VTASK_STACK_SIZE_BLINK_COLOR configMINIMAL_STACK_SIZE + 2048

#define VTASK_PRIORITY_CHARGING_STATUS 5
#define VTASK_STACK_SIZE_CHARGING_STATUS configMINIMAL_STACK_SIZE + 2048

#define VTASK_PRIORITY_TEST 6
#define VTASK_STACK_SIZE_TEST configMINIMAL_STACK_SIZE + 2048

#define UPDATE_STATUS (char *)"updateStatus"

#define WIFISSID (char *)"wifiSSID"
#define WIFI_IP (char *)"wifiIP"
#define WIFI_SSID (char *)"wifiSSIDAP"
#define WIFI_PASS (char *)"wifiPassAP"

// Total number of independent strips (up to 8)
#define STRIP_COUNT 8

// Max LEDs per strip (hardware limite / segurança)
#define MAX_LEDS_PER_STRIP 610

// DMX / E1.31 constants
#define DMX_CHANNELS_PER_UNIVERSE 512
#define DMX_CHANNELS_PER_LED 3
#define MAX_UNIVERSES_PER_STRIP 4
#define MAX_UNIVERSES_TOTAL (STRIP_COUNT * MAX_UNIVERSES_PER_STRIP)

// --------- CONFIGURAR AQUI: GPIO de cada strip ----------
// Use 0 LEDs para desabilitar um strip

#define STRIP0_GPIO GPIO_NUM_13
#define STRIP1_GPIO GPIO_NUM_12
#define STRIP2_GPIO GPIO_NUM_14
#define STRIP3_GPIO GPIO_NUM_27
#define STRIP4_GPIO GPIO_NUM_26
#define STRIP5_GPIO GPIO_NUM_25
#define STRIP6_GPIO GPIO_NUM_33
#define STRIP7_GPIO GPIO_NUM_32

// --------- CONFIGURAR AQUI: LEDs por strip (máx 610) ----

#define STRIP0_LED_COUNT 610
#define STRIP1_LED_COUNT 610
#define STRIP2_LED_COUNT 0
#define STRIP3_LED_COUNT 0
#define STRIP4_LED_COUNT 0
#define STRIP5_LED_COUNT 0
#define STRIP6_LED_COUNT 0
#define STRIP7_LED_COUNT 0

// --------- CONFIGURAR AQUI: Universo inicial de cada strip ----
// A quantidade de universos por strip é calculada automaticamente
// com base em: ceil(LED_COUNT * 3 / 512)

#define STRIP0_UNIVERSE_START 1
#define STRIP1_UNIVERSE_START 5
#define STRIP2_UNIVERSE_START 9
#define STRIP3_UNIVERSE_START 13
#define STRIP4_UNIVERSE_START 17
#define STRIP5_UNIVERSE_START 21
#define STRIP6_UNIVERSE_START 25
#define STRIP7_UNIVERSE_START 29

/****************** Wi-Fi CONFIG ************************/

#define SSID_WIFI (char *)"Natal2023"
#define PASS_WIFI (char *)"12345678"

static constexpr uint8_t kWifiIp[4] = {192, 168, 2, 23};
static constexpr uint8_t kWifiGateway[4] = {192, 168, 2, 1};
static constexpr uint8_t kWifiSubnet[4] = {255, 255, 255, 0};