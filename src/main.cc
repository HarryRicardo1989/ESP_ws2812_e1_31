
#include "version.h"
#include "esp_init.hpp"
#include "version.h"

extern "C"
{
    void app_main(void);
}

void app_main()
{

    while (true)
    {

        vTaskDelay(0.5 * PORT_TICK_PERIOD_SECONDS);
    }
}
