#include "nvs_flash.h"
#include "wifi.h"
#include "I2c.h"

void app_main()
{
    nvs_flash_init();

    i2c_master_init();
    lis2hh12_init();

    wifi_init();   // WiFi start (MQTT inside)
}