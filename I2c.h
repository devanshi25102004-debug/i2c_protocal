#ifndef I2C_H
#define I2C_H

#include "driver/i2c.h"

/* I2C CONFIG */
#define I2C_MASTER_SCL_IO    12
#define I2C_MASTER_SDA_IO    11
#define I2C_MASTER_NUM       I2C_NUM_0
#define I2C_MASTER_FREQ_HZ   100000

/* LIS2HH12 */
#define LIS2HH12_ADDR        0x1D
#define WHO_AM_I             0x0F
#define CTRL1                0x20
#define CTRL4                0x23
#define OUT_X_L              0x28

/* FUNCTIONS */
void i2c_master_init(void);
void lis2hh12_init(void);
void read_accel(void);

#endif