/**
 * @file adxl345.c
 * @brief Implementation of bare-metal I2C communication for ADXL345.
 */

#include "adxl345.h"

uint8_t adxl345_error_flag = 0;

/**
 * @brief Configures PB8 (SCL) and PB9 (SDA) for I2C1 alternate function.
 */
void adxl345_gpio_init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    GPIOB->MODER &= ~((3U << GPIO_MODER_MODER8_Pos) | (3U << GPIO_MODER_MODER9_Pos));
    GPIOB->MODER |= ((GPIO_MODE_AF << GPIO_MODER_MODER8_Pos) | (GPIO_MODE_AF << GPIO_MODER_MODER9_Pos));

    GPIOB->OTYPER |= ((GPIO_OTYPE_OD << GPIO_OTYPER_OT8_Pos) | (GPIO_OTYPE_OD << GPIO_OTYPER_OT9_Pos));

    GPIOB->OSPEEDR &= ~((3U << GPIO_OSPEEDR_OSPEED8_Pos) | (3U << GPIO_OSPEEDR_OSPEED9_Pos));
    GPIOB->OSPEEDR |= ((GPIO_SPEED_HIGH << GPIO_OSPEEDR_OSPEED8_Pos) | (GPIO_SPEED_HIGH << GPIO_OSPEEDR_OSPEED9_Pos));

    GPIOB->PUPDR &= ~((3U << GPIO_PUPDR_PUPD8_Pos) | (3U << GPIO_PUPDR_PUPD9_Pos));
    GPIOB->PUPDR |= ((GPIO_PUPD_PU << GPIO_PUPDR_PUPD8_Pos) | (GPIO_PUPD_PU << GPIO_PUPDR_PUPD9_Pos));

    GPIOB->AFR[1] &= ~((0xFU << GPIO_AFRH_AFSEL8_Pos) | (0xFU << GPIO_AFRH_AFSEL9_Pos));
    GPIOB->AFR[1] |= ((GPIO_AF_I2C1 << GPIO_AFRH_AFSEL8_Pos) | (GPIO_AF_I2C1 << GPIO_AFRH_AFSEL9_Pos));
}

/**
 * @brief Initializes I2C1 peripheral in Standard Mode (100kHz).
 */
void adxl345_i2c_init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    I2C1->CR1 |= I2C_CR1_SWRST;
    I2C1->CR1 &= ~I2C_CR1_SWRST;

    I2C1->CR2 &= ~I2C_CR2_FREQ;
    I2C1->CR2 |= (I2C_APB1_FREQ_42MHZ << I2C_CR2_FREQ_Pos);

    I2C1->CCR &= ~I2C_CCR_CCR;
    I2C1->CCR |= (I2C_CCR_100KHZ << I2C_CCR_CCR_Pos);

    I2C1->TRISE &= ~I2C_TRISE_TRISE;
    I2C1->TRISE |= (I2C_TRISE_100KHZ << I2C_TRISE_TRISE_Pos);

    I2C1->CR1 |= I2C_CR1_PE;
}

/**
 * @brief Forces a software reset of the I2C peripheral to recover from bus lockups.
 */
void adxl345_hardware_reset(void) {
    I2C1->CR1 |= I2C_CR1_SWRST;
    for(volatile uint32_t i = 0; i < 1000; i++);
    I2C1->CR1 &= ~I2C_CR1_SWRST;

    adxl345_i2c_init();
    adxl345_init();
}

/**
 * @brief Writes a single byte to a specific ADXL345 register.
 *
 * @param reg Target register address.
 * @param data Data byte to write.
 */
void adxl345_write(uint8_t reg, uint8_t data) {
    volatile uint32_t dummy = 0;
    uint32_t timeout;

    adxl345_error_flag = 0;

    I2C1->CR1 |= I2C_CR1_START;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_SB)) { if(--timeout == 0) { adxl345_error_flag = 10; return; } }

    I2C1->DR = (ADXL345_I2C_ADDR << 1U);
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_ADDR)) { if(--timeout == 0) { adxl345_error_flag = 11; return; } }

    dummy = I2C1->SR1;
    dummy = I2C1->SR2;

    I2C1->DR = reg;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_TXE)) { if(--timeout == 0) { adxl345_error_flag = 12; return; } }

    I2C1->DR = data;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_TXE)) { if(--timeout == 0) { adxl345_error_flag = 13; return; } }

    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_BTF)) { if(--timeout == 0) { adxl345_error_flag = 14; return; } }

    I2C1->CR1 |= I2C_CR1_STOP;
}

/**
 * @brief Configures the ADXL345 to +/- 16g range, 100Hz ODR, and Measurement Mode.
 */
void adxl345_init(void) {
    adxl345_write(ADXL345_REG_DATA_FORMAT, 0x0BU);
    adxl345_write(ADXL345_REG_BW_RATE, 0x0AU);
    adxl345_write(ADXL345_REG_POWER_CTL, 0x08U);
}

/**
 * @brief Reads the Device ID of the ADXL345.
 *
 * @return Device ID byte, or 0xFF if an I2C error occurs.
 */
uint8_t adxl345_read_devid(void) {
    volatile uint32_t dummy = 0;
    uint32_t timeout;
    uint8_t devid = 0;

    adxl345_error_flag = 0;

    I2C1->CR1 |= I2C_CR1_START;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_SB)) { if(--timeout == 0) { adxl345_error_flag = 1; return 0xFF; } }

    I2C1->DR = (ADXL345_I2C_ADDR << 1U);
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_ADDR)) { if(--timeout == 0) { adxl345_error_flag = 2; return 0xFF; } }

    dummy = I2C1->SR1;
    dummy = I2C1->SR2;

    I2C1->DR = ADXL345_REG_DEVID;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_TXE)) { if(--timeout == 0) { adxl345_error_flag = 3; return 0xFF; } }

    I2C1->CR1 |= I2C_CR1_START;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_SB)) { if(--timeout == 0) { adxl345_error_flag = 4; return 0xFF; } }

    I2C1->DR = ((ADXL345_I2C_ADDR << 1U) | 1U);
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_ADDR)) { if(--timeout == 0) { adxl345_error_flag = 5; return 0xFF; } }

    I2C1->CR1 &= ~(I2C_CR1_ACK);

    dummy = I2C1->SR1;
    dummy = I2C1->SR2;

    I2C1->CR1 |= I2C_CR1_STOP;

    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_RXNE)) { if(--timeout == 0) { adxl345_error_flag = 6; return 0xFF; } }

    devid = I2C1->DR;
    return devid;
}

/**
 * @brief Performs a multi-byte read of the X, Y, and Z acceleration registers.
 *
 * @param x Pointer to store the 16-bit X-axis value.
 * @param y Pointer to store the 16-bit Y-axis value.
 * @param z Pointer to store the 16-bit Z-axis value.
 */
void adxl345_read_xyz(int16_t* x, int16_t* y, int16_t* z) {
    volatile uint32_t dummy = 0;
    uint32_t timeout;
    uint8_t raw_data[6] = {0};

    adxl345_error_flag = 0;

    I2C1->CR1 |= I2C_CR1_ACK;

    I2C1->CR1 |= I2C_CR1_START;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_SB)) { if(--timeout == 0) { adxl345_error_flag = 1; return; } }

    I2C1->DR = (ADXL345_I2C_ADDR << 1U);
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_ADDR)) { if(--timeout == 0) { adxl345_error_flag = 2; return; } }

    dummy = I2C1->SR1;
    dummy = I2C1->SR2;

    I2C1->DR = ADXL345_REG_DATAX0;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_TXE)) { if(--timeout == 0) { adxl345_error_flag = 3; return; } }

    I2C1->CR1 |= I2C_CR1_START;
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_SB)) { if(--timeout == 0) { adxl345_error_flag = 4; return; } }

    I2C1->DR = ((ADXL345_I2C_ADDR << 1U) | 1U);
    timeout = I2C_TIMEOUT_CYCLES;
    while(!(I2C1->SR1 & I2C_SR1_ADDR)) { if(--timeout == 0) { adxl345_error_flag = 5; return; } }

    dummy = I2C1->SR1;
    dummy = I2C1->SR2;

    for(uint32_t i = 0; i < 6; i++) {
        if(i == 5) {
            I2C1->CR1 &= ~(I2C_CR1_ACK);
            I2C1->CR1 |= I2C_CR1_STOP;
        }

        timeout = I2C_TIMEOUT_CYCLES;
        while(!(I2C1->SR1 & I2C_SR1_RXNE)) { if(--timeout == 0) { adxl345_error_flag = 6; return; } }

        raw_data[i] = I2C1->DR;
    }

    *x = (int16_t)((raw_data[1] << 8) | raw_data[0]);
    *y = (int16_t)((raw_data[3] << 8) | raw_data[2]);
    *z = (int16_t)((raw_data[5] << 8) | raw_data[4]);
}
