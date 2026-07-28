/**
 * @file main.c
 * @brief Entry point for the bare-metal FreeRTOS Event Data Recorder (EDR).
 */

#include "stm32f401xe.h"
#include "common-defines.h"
#include "rcc.h"
#include "adxl345.h"
#include "w25q128.h"
#include "uart.h"
#include "edr_tasks.h"
#include "iwdg.h"

/**
 * @brief Main system initialization and FreeRTOS scheduler launch.
 * @return int Never returns.
 */
int main(void) {
    for (volatile uint32_t i = 0; i < 2000000; i++);

    system_clock_config_84mhz();

    adxl345_gpio_init();
    adxl345_i2c_init();
    w25q128_gpio_init();
    w25q128_spi_init();
    uart_gpio_init();
    uart_setup();

    /* Freeze watchdog counter when core is halted during debugging */
    DBGMCU->APB1FZ |= DBGMCU_APB1_FZ_DBG_IWDG_STOP;

    iwdg_init();

    xSensorQueue = xQueueCreate(50, sizeof(SensorData_t));
    xSpiMutex = xSemaphoreCreateMutex();

    if ((xSensorQueue != NULL) && (xSpiMutex != NULL)) {
        xTaskCreate(vSensorTask, "Sensor", 256, NULL, 3, &xSensorTaskHandle);
        xTaskCreate(vFlashTask, "Flash", 256, NULL, 2, &xFlashTaskHandle);
        xTaskCreate(vCrashTask, "Crash", 512, NULL, 4, &xCrashTaskHandle);

        vTaskStartScheduler();
    }

    while(1);
}
