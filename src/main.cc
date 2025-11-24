
#include "version.h"
#include "init.hpp"
#include "version.h"

extern "C"
{
    void app_main(void);
}

void app_main()
{

    init();
    initWifi();

    while (true)
    {

        vTaskDelay(0.5 * PORT_TICK_PERIOD_SECONDS);
    }
}
