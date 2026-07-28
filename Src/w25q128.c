/**
 * @file w25q128.c
 * @brief Implementation of the W25Q128 NOR Flash driver using SPI and DMA.
 */

#include "w25q128.h"
#include "FreeRTOS.h"
#include "task.h"

#define DMA1_STREAM4_CH0      (0U << 25)
#define DMA_DIR_MEM_TO_PERIPH (1U << 6)
#define DMA_MINC_ENABLE       (1U << 10)
#define DMA_EN                (1U << 0)
#define DMA_HISR_TCIF4        (1U << 5)
#define SPI_TXDMA_EN          (1U << 1)

uint8_t w25q128_error_flag = 0;

/**
 * @brief Configures DMA1 Stream 4 for SPI2 TX.
 */
static void w25q128_dma_init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;

    DMA1_Stream4->CR &= ~DMA_EN;
    while(DMA1_Stream4->CR & DMA_EN);

    DMA1_Stream4->CR = DMA1_STREAM4_CH0 | DMA_DIR_MEM_TO_PERIPH | DMA_MINC_ENABLE;
    DMA1_Stream4->PAR = (uint32_t)&(SPI2->DR);

    SPI2->CR2 |= SPI_TXDMA_EN;
}

void w25q128_gpio_init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    uint32_t tempreg = 0;

    GPIOB->MODER &= ~((3U << GPIO_MODER_MODER13_Pos) | (3U << GPIO_MODER_MODER14_Pos) | (3U << GPIO_MODER_MODER15_Pos));
    tempreg =  (GPIO_MODE_AF << GPIO_MODER_MODER13_Pos);
    tempreg |= (GPIO_MODE_AF << GPIO_MODER_MODER14_Pos);
    tempreg |= (GPIO_MODE_AF << GPIO_MODER_MODER15_Pos);
    GPIOB->MODER |= tempreg;

    GPIOB->OSPEEDR &= ~((3U << GPIO_OSPEEDR_OSPEED13_Pos) | (3U << GPIO_OSPEEDR_OSPEED14_Pos) | (3U << GPIO_OSPEEDR_OSPEED15_Pos));
    tempreg =  (GPIO_SPEED_HIGH << GPIO_OSPEEDR_OSPEED13_Pos);
    tempreg |= (GPIO_SPEED_HIGH << GPIO_OSPEEDR_OSPEED14_Pos);
    tempreg |= (GPIO_SPEED_HIGH << GPIO_OSPEEDR_OSPEED15_Pos);
    GPIOB->OSPEEDR |= tempreg;

    GPIOB->AFR[1] &= ~((15U << GPIO_AFRH_AFSEL13_Pos) | (15U << GPIO_AFRH_AFSEL14_Pos) | (15U << GPIO_AFRH_AFSEL15_Pos));
    tempreg =  (GPIO_AF_SPI2 << GPIO_AFRH_AFSEL13_Pos);
    tempreg |= (GPIO_AF_SPI2 << GPIO_AFRH_AFSEL14_Pos);
    tempreg |= (GPIO_AF_SPI2 << GPIO_AFRH_AFSEL15_Pos);
    GPIOB->AFR[1] |= tempreg;

    GPIOB->MODER &= ~(3U << GPIO_MODER_MODER12_Pos);
    GPIOB->MODER |= (GPIO_MODE_OUTPUT << GPIO_MODER_MODER12_Pos);

    GPIOB->BSRR = GPIO_BSRR_BS12;
}

void w25q128_spi_init(void) {
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;

    uint32_t tempreg = 0;
    tempreg |= (1U << SPI_CR1_MSTR_Pos);
    tempreg |= (0U << SPI_CR1_BIDIMODE_Pos);
    tempreg |= (0U << SPI_CR1_CPHA_Pos);
    tempreg |= (0U << SPI_CR1_CPOL_Pos);
    tempreg |= (SPI_BAUD_DIV_256 << SPI_CR1_BR_Pos);
    tempreg |= (0U << SPI_CR1_DFF_Pos);
    tempreg |= (1U << SPI_CR1_SSM_Pos);
    tempreg |= (1U << SPI_CR1_SSI_Pos);
    tempreg |= (1U << SPI_CR1_SPE_Pos);

    SPI2->CR1 = tempreg;

    w25q128_dma_init();
}

uint8_t w25q128_spi_transfer(uint8_t tx_data) {
    uint32_t timeout = W25Q128_HW_TIMEOUT;
    w25q128_error_flag = 0;

    while (!(SPI2->SR & SPI_SR_TXE)) {
        if (--timeout == 0) {
            w25q128_error_flag = 1;
            return 0xFF;
        }
    }

    SPI2->DR = tx_data;
    timeout = W25Q128_HW_TIMEOUT;

    while (!(SPI2->SR & SPI_SR_RXNE)) {
        if (--timeout == 0) {
            w25q128_error_flag = 2;
            return 0xFF;
        }
    }

    return (uint8_t)SPI2->DR;
}

void w25q128_write_enable(void) {
    W25Q128_CS_ENABLE();
    w25q128_spi_transfer(CMD_WRITE_EN);
    W25Q128_CS_DISABLE();
}

uint32_t w25q128_read_jedec_id(void) {
    uint32_t id = 0;
    W25Q128_CS_ENABLE();
    w25q128_spi_transfer(CMD_JEDEC_ID);
    id = (id << 8) | w25q128_spi_transfer(0xFFU);
    id = (id << 8) | w25q128_spi_transfer(0xFFU);
    id = (id << 8) | w25q128_spi_transfer(0xFFU);
    W25Q128_CS_DISABLE();
    return id;
}

/**
 * @brief Polls the flash chip's Status Register 1 until the BUSY bit clears.
 */
static void w25q128_wait_until_ready(void) {
    uint32_t timeout = W25Q128_TRANSACTION_TIMEOUT;

    W25Q128_CS_ENABLE();
    w25q128_spi_transfer(CMD_READ_STATUS_REG1);

    while (1) {
        uint8_t val = w25q128_spi_transfer(0xFFU);

        if (!(val & 0x01U)) {
            break;
        }

        vTaskDelay(pdMS_TO_TICKS(1));

        if (--timeout == 0) {
            w25q128_error_flag = 3;
            break;
        }
    }
    W25Q128_CS_DISABLE();
}

void w25q128_page_program(uint32_t address, uint8_t *data, uint16_t length) {
    w25q128_write_enable();

    W25Q128_CS_ENABLE();
    w25q128_spi_transfer(CMD_PAGE_PROGRAM);
    w25q128_spi_transfer((address >> 16) & 0xFF);
    w25q128_spi_transfer((address >> 8) & 0xFF);
    w25q128_spi_transfer(address & 0xFF);

    for (uint32_t i = 0; i < length; i++) {
        w25q128_spi_transfer(data[i]);
    }

    W25Q128_CS_DISABLE();
    w25q128_wait_until_ready();
}

void w25q128_page_program_dma(uint32_t address, uint8_t *data, uint16_t length) {
    w25q128_write_enable();

    W25Q128_CS_ENABLE();

    w25q128_spi_transfer(CMD_PAGE_PROGRAM);
    w25q128_spi_transfer((address >> 16) & 0xFF);
    w25q128_spi_transfer((address >> 8) & 0xFF);
    w25q128_spi_transfer(address & 0xFF);

    /* Reset DMA hardware state to ensure M0AR and NDTR updates are accepted */
    DMA1_Stream4->CR &= ~DMA_EN;
    while(DMA1_Stream4->CR & DMA_EN);

    /* Clear lingering Stream 4 flags (TC, HT, TE, DME, FE) */
    DMA1->HIFCR = (1U << 5) | (1U << 4) | (1U << 3) | (1U << 2) | (1U << 0);

    DMA1_Stream4->M0AR = (uint32_t)data;
    DMA1_Stream4->NDTR = length;
    DMA1_Stream4->CR |= DMA_EN;

    while(!(DMA1->HISR & DMA_HISR_TCIF4));

    while(SPI2->SR & SPI_SR_BSY);

    /* Safely clear the SPI Overrun (OVR) flag */
    volatile uint32_t clear_ovr = SPI2->DR;
    clear_ovr = SPI2->SR;
    (void)clear_ovr;

    W25Q128_CS_DISABLE();

    w25q128_wait_until_ready();
}

void w25q128_erase_sector(uint32_t address) {
    w25q128_write_enable();

    W25Q128_CS_ENABLE();
    w25q128_spi_transfer(CMD_SECTOR_ERASE);
    w25q128_spi_transfer((address >> 16) & 0xFF);
    w25q128_spi_transfer((address >> 8) & 0xFF);
    w25q128_spi_transfer(address & 0xFF);
    W25Q128_CS_DISABLE();

    w25q128_wait_until_ready();
}

void w25q128_read_data(uint32_t address, uint8_t *buffer, uint16_t length) {
    W25Q128_CS_ENABLE();

    w25q128_spi_transfer(CMD_READ_DATA);
    w25q128_spi_transfer((address >> 16) & 0xFF);
    w25q128_spi_transfer((address >> 8) & 0xFF);
    w25q128_spi_transfer(address & 0xFF);

    for (uint32_t i = 0; i < length; i++) {
        buffer[i] = w25q128_spi_transfer(0xFFU);
    }

    W25Q128_CS_DISABLE();
}
