#include <stdio.h>
#include <string.h>
#include <math.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_log.h"
#include "mqtt_client.h"

#include "I2c.h"

static const char *TAG = "LIS2HH12";

/* Global MQTT client */
esp_mqtt_client_handle_t mqtt_client;

/* ---------------- SENSOR TASK ---------------- */
void sensor_task(void *pvParameters)
{
    uint8_t raw[6];

    while (1)
    {
        uint8_t reg = OUT_X_L | 0x80;

        i2c_master_write_read_device(I2C_MASTER_NUM, LIS2HH12_ADDR,
            &reg, 1, raw, 6, 1000 / portTICK_PERIOD_MS);

        int16_t x = (raw[1] << 8) | raw[0];
        int16_t y = (raw[3] << 8) | raw[2];
        int16_t z = (raw[5] << 8) | raw[4];

        float xf = x * 0.000061;
        float yf = y * 0.000061;
        float zf = z * 0.000061;

        float roll  = atan2(yf, zf) * 57.3;
        float pitch = atan2(-xf, sqrt(yf*yf + zf*zf)) * 57.3;

        /* Convert to string */
        char x_str[20], y_str[20], z_str[20];
        char roll_str[20], pitch_str[20];

        sprintf(x_str, "%.2f", xf);
        sprintf(y_str, "%.2f", yf);
        sprintf(z_str, "%.2f", zf);
        sprintf(roll_str, "%.2f", roll);
        sprintf(pitch_str, "%.2f", pitch);

        /* Publish */
        esp_mqtt_client_publish(mqtt_client, "devanshi/esp32/x", x_str, 0, 1, 0);
        esp_mqtt_client_publish(mqtt_client, "devanshi/esp32/y", y_str, 0, 1, 0);
        esp_mqtt_client_publish(mqtt_client, "devanshi/esp32/z", z_str, 0, 1, 0);
        esp_mqtt_client_publish(mqtt_client, "devanshi/esp32/roll", roll_str, 0, 1, 0);
        esp_mqtt_client_publish(mqtt_client, "devanshi/esp32/pitch", pitch_str, 0, 1, 0);

        /* Serial print */
        ESP_LOGI(TAG, "X=%.2f | Y=%.2f | Z=%.2f", xf, yf, zf);
        ESP_LOGI(TAG, "ROLL=%.2f | PITCH=%.2f", roll, pitch);
        ESP_LOGI(TAG, "---------------------------");

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

/* ---------------- MQTT EVENT ---------------- */
static void mqtt_event_handler(void *handler_args,
                               esp_event_base_t base,
                               int32_t event_id,
                               void *event_data)
{
    esp_mqtt_event_handle_t event = event_data;

    switch (event_id)
    {
    case MQTT_EVENT_CONNECTED:

        ESP_LOGI(TAG, "MQTT Connected ✅");

        /* Subscribe */
        esp_mqtt_client_subscribe(mqtt_client,
            "devanshi/esp32/control", 0);

        ESP_LOGI(TAG, "Subscribed to control topic");

        /* Start sensor task */
        xTaskCreate(sensor_task, "sensor_task",
            4096, NULL, 5, NULL);

        break;

    case MQTT_EVENT_DATA:
    {
        char *msg = strndup(event->data, event->data_len);

        ESP_LOGI(TAG, "RECEIVED: %s", msg);

        free(msg);
        break;
    }

    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT Disconnected ❌");
        break;

    default:
        break;
    }
}

/* ---------------- MQTT START ---------------- */
void mqtt_app_start(void)
{
    ESP_LOGI(TAG, "MQTT STARTING...");

    esp_mqtt_client_config_t mqtt_cfg = {
        .broker.address.uri = "mqtt://broker.hivemq.com"
    };

    mqtt_client = esp_mqtt_client_init(&mqtt_cfg);

    esp_mqtt_client_register_event(mqtt_client,
        ESP_EVENT_ANY_ID,
        mqtt_event_handler,
        NULL);

    esp_mqtt_client_start(mqtt_client);
}