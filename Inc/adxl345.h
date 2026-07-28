/**
 * @file adxl345.h
 * @brief Bare-metal I2C driver for the ADXL345 accelerometer on STM32F401RE.
 */

#ifndef ADXL345_H
#define ADXL345_H

#include "common-defines.h"
#include "stm32f401xe.h"

/* --- GPIO Configuration Macros --- */
#define GPIO_MODE_AF             2U
#define GPIO_OTYPE_OD            1U
#define GPIO_SPEED_HIGH          2U
#define GPIO_PUPD_PU             1U
#define GPIO_AF_I2C1             4U

/* --- I2C Timing Macros (Assumes 42MHz APB1 Clock) --- */
#define I2C_APB1_FREQ_42MHZ      42U
#define I2C_CCR_100KHZ           210U
#define I2C_TRISE_100KHZ         43U

/* --- Configuration Macros --- */
#define ADXL345_I2C_ADDR         0x53U
#define I2C_TIMEOUT_CYCLES       100000U

/* --- ADXL345 Register Map --- */
#define ADXL345_REG_DEVID        0x00U
#define ADXL345_REG_BW_RATE      0x2CU
#define ADXL345_REG_POWER_CTL    0x2DU
#define ADXL345_REG_DATA_FORMAT  0x31U
#define ADXL345_REG_DATAX0       0x32U

/* --- Global Variables --- */
extern uint8_t adxl345_error_flag;

/* --- Function Prototypes --- */
void adxl345_gpio_init(void);
void adxl345_i2c_init(void);
void adxl345_hardware_reset(void);

void adxl345_init(void);
void adxl345_write(uint8_t reg, uint8_t data);
uint8_t adxl345_read_devid(void);
void adxl345_read_xyz(int16_t* x, int16_t* y, int16_t* z);

#endif /* ADXL345_H */
