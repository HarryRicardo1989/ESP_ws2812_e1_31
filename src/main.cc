#include "config.h"
#include "init.hpp"

extern "C"
{
    void app_main(void);
}

void app_main()
{
    init();
    initWifi();
    // initE131();
    // startLedFrameTask();

    while (true)
    {
        vTaskDelay(5 * PORT_TICK_PERIOD_SECONDS);
    }
}
