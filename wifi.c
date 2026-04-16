#include <stdio.h>
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/timers.h"
#include "esp_log.h"

#include "wifi.h"
#include "mqtt.h"

static const char *TAG = "WIFI";

static TimerHandle_t retry_timer = NULL;

/* WiFi Credentials */
#define WIFI_SSID "Vivo T3"
#define WIFI_PASS "devanshi2004"

/* Retry */
static int retry_count = 0;
#define MAX_RETRY 5

/* Retry callback */
static void retry_timer_cb(TimerHandle_t xTimer)
{
    ESP_LOGI(TAG, "Retrying WiFi...");
    esp_wifi_connect();
}

/* Event handler */
static void wifi_event_handler(void *arg,
                               esp_event_base_t event_base,
                               int32_t event_id,
                               void *event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        ESP_LOGI(TAG, "Connecting...");
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        ESP_LOGI(TAG, "Disconnected");

        if (retry_count < MAX_RETRY)
        {
            retry_count++;

            if (retry_timer == NULL)
            {
                retry_timer = xTimerCreate("retry",
                    pdMS_TO_TICKS(2000), pdFALSE,
                    NULL, retry_timer_cb);
            }

            xTimerStart(retry_timer, 0);
        }
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        ESP_LOGI(TAG, "Got IP ✅");

        retry_count = 0;

        mqtt_app_start();   // Start MQTT after WiFi
    }
}

/* Init */
void wifi_init(void)
{
    esp_netif_init();
    esp_event_loop_create_default();
    esp_netif_create_default_wifi_sta();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&cfg);

    esp_event_handler_instance_register(WIFI_EVENT,
        ESP_EVENT_ANY_ID,
        &wifi_event_handler,
        NULL,
        NULL);

    esp_event_handler_instance_register(IP_EVENT,
        IP_EVENT_STA_GOT_IP,
        &wifi_event_handler,
        NULL,
        NULL);

    wifi_config_t wifi_config = {
        .sta = {
            .ssid = WIFI_SSID,
            .password = WIFI_PASS,
        },
    };

    esp_wifi_set_mode(WIFI_MODE_STA);
    esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    esp_wifi_start();
}