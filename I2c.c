#include <stdio.h>
#include <math.h>
#include "i2c.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "mqtt_client.h"
#include "driver/gpio.h"
#include "cJSON.h"
#include "wifi.h"                                                                                                                                                                                                                                                                                                                                                                                                     
#include "freertos/semphr.h"
#include "mqtt.h"


static const char *TAG = "LIS2HH12";

/* ================= I2C INIT ================= */
void i2c_master_init()
{
    i2c_config_t conf = {
        .mode = I2C_MODE_MASTER,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_pullup_en = GPIO_PULLUP_ENABLE,
        .scl_pullup_en = GPIO_PULLUP_ENABLE,
        .master.clk_speed = I2C_MASTER_FREQ_HZ
    };
    i2c_param_config(I2C_MASTER_NUM, &conf);
    i2c_driver_install(I2C_MASTER_NUM, conf.mode, 0, 0, 0);
}

/* ================= WRITE ================= */
static esp_err_t write_reg(uint8_t reg, uint8_t data)
{
    uint8_t buf[2] = {reg, data};
    return i2c_master_write_to_device(I2C_MASTER_NUM, LIS2HH12_ADDR, buf, 2, 1000 / portTICK_PERIOD_MS);
}

/* ================= READ ================= */
static esp_err_t read_reg(uint8_t reg, uint8_t *data, size_t len)
{
    return i2c_master_write_read_device(I2C_MASTER_NUM, LIS2HH12_ADDR, &reg, 1, data, len, 1000 / portTICK_PERIOD_MS);
}

/* ================= INIT ================= */
void lis2hh12_init()
{
    uint8_t id;
    read_reg(WHO_AM_I, &id, 1);
    ESP_LOGI(TAG, "WHO_AM_I = 0x%02X (expect 0x41)", id);

    write_reg(CTRL1, 0x57);  // 100Hz, XYZ enable
    write_reg(CTRL4, 0x00);  // ±2g
}

/* ================= READ DATA ================= */
void read_accel()
{
    uint8_t data[6];

    uint8_t reg = OUT_X_L | 0x80;  // auto increment
    i2c_master_write_read_device(I2C_MASTER_NUM, LIS2HH12_ADDR, &reg, 1, data, 6, 1000 / portTICK_PERIOD_MS);

    int16_t x = (data[1] << 8) | data[0];
    int16_t y = (data[3] << 8) | data[2];
    int16_t z = (data[5] << 8) | data[4];

    float xf = x * 0.000061;
    float yf = y * 0.000061;
    float zf = z * 0.000061;

    float roll  = atan2(yf, zf) * 57.3;
    float pitch = atan2(-xf, sqrt(yf*yf + zf*zf)) * 57.3;

    ESP_LOGI(TAG, "X: %.2f  Y: %.2f  Z: %.2f", xf, yf, zf);
    ESP_LOGI(TAG, "Roll: %.2f  Pitch: %.2f", roll, pitch);
    ESP_LOGI(TAG, "---------------------------");
}