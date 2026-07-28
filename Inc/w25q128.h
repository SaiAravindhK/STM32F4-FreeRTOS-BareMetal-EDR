/**
 * @file w25q128.h
 * @brief Bare-metal SPI and DMA driver for the W25Q128 16MB NOR Flash.
 */

#ifndef W25Q128_H
#define W25Q128_H

#include "common-defines.h"
#include "stm32f401xe.h"

/* --- GPIO & SPI Configuration Macros --- */
#define GPIO_MODE_OUTPUT           1U
#define GPIO_MODE_AF               2U
#define GPIO_SPEED_HIGH            2U
#define GPIO_AF_SPI2               5U
#define SPI_BAUD_DIV_256           7U

/* --- Configuration Macros --- */
#define W25Q128_HW_TIMEOUT             100000U
#define W25Q128_TRANSACTION_TIMEOUT    500U

/* --- W25Q128 Command Set --- */
#define CMD_WRITE_EN               0x06U
#define CMD_READ_STATUS_REG1       0x05U
#define CMD_SECTOR_ERASE           0x20U
#define CMD_PAGE_PROGRAM           0x02U
#define CMD_READ_DATA              0x03U
#define CMD_JEDEC_ID               0x9FU

/* --- Hardware Macros --- */
#define W25Q128_CS_ENABLE()  (GPIOB->BSRR = GPIO_BSRR_BR12)
#define W25Q128_CS_DISABLE() (GPIOB->BSRR = GPIO_BSRR_BS12)

/* --- Global Variables --- */
extern uint8_t w25q128_error_flag;

/* --- Function Prototypes --- */

/**
 * @brief Configures GPIO pins for SPI2 and Chip Select (PB12, PB13, PB14, PB15).
 */
void w25q128_gpio_init(void);

/**
 * @brief Initializes SPI2 peripheral and configures DMA1 Stream 4 for TX.
 */
void w25q128_spi_init(void);

/**
 * @brief Transmits and receives a single byte over SPI2.
 * @param tx_data Byte to transmit.
 * @return Received byte.
 */
uint8_t w25q128_spi_transfer(uint8_t tx_data);

/**
 * @brief Sends the Write Enable (WREN) command to the flash chip.
 */
void w25q128_write_enable(void);

/**
 * @brief Reads the JEDEC ID (Manufacturer, Memory Type, Capacity).
 * @return 24-bit JEDEC ID.
 */
uint32_t w25q128_read_jedec_id(void);

/**
 * @brief Erases a 4KB sector at the specified address.
 * @param address 24-bit flash address.
 */
void w25q128_erase_sector(uint32_t address);

/**
 * @brief Programs up to 256 bytes to a page using CPU blocking transfers.
 * @param address 24-bit flash address.
 * @param data Pointer to the payload buffer.
 * @param length Number of bytes to write (max 256).
 */
void w25q128_page_program(uint32_t address, uint8_t *data, uint16_t length);

/**
 * @brief Programs up to 256 bytes to a page asynchronously via DMA.
 * @param address 24-bit flash address.
 * @param data Pointer to the payload buffer.
 * @param length Number of bytes to write (max 256).
 */
void w25q128_page_program_dma(uint32_t address, uint8_t *data, uint16_t length);

/**
 * @brief Reads sequential data from the flash chip.
 * @param address 24-bit flash address.
 * @param buffer Pointer to the destination buffer.
 * @param length Number of bytes to read.
 */
void w25q128_read_data(uint32_t address, uint8_t *buffer, uint16_t length);

#endif /* W25Q128_H */
