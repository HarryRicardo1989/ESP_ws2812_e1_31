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
