#pragma once

#include "stdio.h"
#include <stdlib.h>
#include <string.h>
#include "nvs_flash.h"
#include "config.h"
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_event.h"
#include "esp_log.h"

#include "WIFI/wifi_manager.hpp"

void init(void);

void tryConnectToWiFi(void);
bool waitForWiFiConnection(WiFiManager *wifi, int timeoutSeconds);
void otaInit(void);
