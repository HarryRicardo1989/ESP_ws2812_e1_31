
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
#define STRIP_COUNT 8
#define MAX_LEDS_PER_STRIP 610
#define DMX_CHANNELS_PER_UNIVERSE 512
#define DMX_CHANNELS_PER_LED 3

// ------- GPIOs (configure aqui) -------
#define STRIP0_GPIO GPIO_NUM_13
#define STRIP1_GPIO GPIO_NUM_12
#define STRIP2_GPIO GPIO_NUM_14
#define STRIP3_GPIO GPIO_NUM_27
#define STRIP4_GPIO GPIO_NUM_26
#define STRIP5_GPIO GPIO_NUM_25
#define STRIP6_GPIO GPIO_NUM_33
#define STRIP7_GPIO GPIO_NUM_32

// ------- LED count (configure aqui) -------
#define STRIP0_LED_COUNT 610
#define STRIP1_LED_COUNT 610
#define STRIP2_LED_COUNT 0
#define STRIP3_LED_COUNT 0
#define STRIP4_LED_COUNT 0
#define STRIP5_LED_COUNT 0
#define STRIP6_LED_COUNT 0
#define STRIP7_LED_COUNT 0

// ------- Universe base por strip -------
#define STRIP0_UNIVERSE_START 1
#define STRIP1_UNIVERSE_START 5
#define STRIP2_UNIVERSE_START 9
#define STRIP3_UNIVERSE_START 13
#define STRIP4_UNIVERSE_START 17
#define STRIP5_UNIVERSE_START 21
#define STRIP6_UNIVERSE_START 25
#define STRIP7_UNIVERSE_START 29

// ------- WIFI -------
static constexpr const char *kWifiSsid = "Natal2023";
static constexpr const char *kWifiPassphrase = "12345678";

// static constexpr const char *kWifiSsid = "Automacao";
// static constexpr const char *kWifiPassphrase = "Meunomeinteirotudojunto";

// ------- IP FIXO -------
static constexpr uint8_t kWifiIp[4] = {192, 168, 2, 23};
static constexpr uint8_t kWifiGateway[4] = {192, 168, 2, 1};
static constexpr uint8_t kWifiSubnet[4] = {255, 255, 255, 0};
static constexpr uint8_t kWifiDns1[4] = {8, 8, 8, 8};
static constexpr uint8_t kWifiDns2[4] = {1, 1, 1, 1};