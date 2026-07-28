/**
 * @file edr_tasks.c
 * @brief FreeRTOS task implementations for the Event Data Recorder.
 */

#include "edr_tasks.h"
#include "adxl345.h"
#include "w25q128.h"
#include "uart.h"
#include "iwdg.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

SemaphoreHandle_t xSpiMutex;
QueueHandle_t xSensorQueue;
TaskHandle_t xSensorTaskHandle = NULL;
TaskHandle_t xFlashTaskHandle = NULL;
TaskHandle_t xCrashTaskHandle = NULL;

SensorData_t g_pre_crash_ring[PRE_CRASH_SAMPLES];
uint8_t g_ring_index = 0;
SensorData_t g_post_crash_buffer[POST_CRASH_SAMPLES];

void vSensorTask(void *pvParameters){
    SensorData_t reading;
    int16_t window_x[WINDOW_SIZE] = {0};
    int16_t window_y[WINDOW_SIZE] = {0};
    int32_t sum_x = 0, sum_y = 0;
    uint8_t win_idx = 0;
    uint8_t crash_detected = 0;
    uint8_t post_crash_count = 0;

    adxl345_init();
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(10);

    while(1){
        adxl345_read_xyz(&reading.x, &reading.y, &reading.z);

        if(adxl345_error_flag != 0){
            adxl345_hardware_reset();
        } else {
            xQueueSendToBack(xSensorQueue, &reading, 0);

            if (crash_detected == 0) {
                g_pre_crash_ring[g_ring_index] = reading;
                g_ring_index = (g_ring_index + 1) % PRE_CRASH_SAMPLES;

                sum_x -= window_x[win_idx];
                sum_y -= window_y[win_idx];
                window_x[win_idx] = reading.x;
                window_y[win_idx] = reading.y;
                sum_x += reading.x;
                sum_y += reading.y;
                win_idx = (win_idx + 1) % WINDOW_SIZE;

                if ((abs(sum_x) > DELTA_V_THRESHOLD) || (abs(sum_y) > DELTA_V_THRESHOLD)) {
                    crash_detected = 1;
                    if (xFlashTaskHandle != NULL) vTaskSuspend(xFlashTaskHandle);
                }
            } else {
                g_post_crash_buffer[post_crash_count] = reading;
                post_crash_count++;

                if (post_crash_count == POST_CRASH_SAMPLES) {
                    if (xCrashTaskHandle != NULL) xTaskNotifyGive(xCrashTaskHandle);
                    vTaskSuspend(NULL);
                }
            }
        }
        watchdog_feed();
        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}

void vFlashTask(void *pvParameters) {
    SensorData_t page_buffer[SAMPLES_PER_PAGE];
    uint8_t sample_count = 0;
    uint32_t flash_address = 0x000000;

    while(1) {
        if (xQueueReceive(xSensorQueue, &page_buffer[sample_count], portMAX_DELAY) == pdPASS) {
            sample_count++;
            if (sample_count >= SAMPLES_PER_PAGE) {
                if (xSemaphoreTake(xSpiMutex, portMAX_DELAY) == pdPASS) {
                    w25q128_page_program_dma(flash_address, (uint8_t*)page_buffer, (SAMPLES_PER_PAGE * sizeof(SensorData_t)));
                    xSemaphoreGive(xSpiMutex);
                    flash_address += 256;
                    sample_count = 0;
                }
            }
        }
    }
}

void vCrashTask(void *pvParameters){
    while(1){
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        w25q128_spi_init();
        uint32_t emergency_flash_address = 0x010000;
        watchdog_feed();
        w25q128_erase_sector(emergency_flash_address);
        watchdog_feed();

        SensorData_t final_timeline[TOTAL_CRASH_SAMPLES];
        uint8_t write_idx = 0;

        for (uint8_t i = 0; i < PRE_CRASH_SAMPLES; i++) {
            final_timeline[write_idx++] = g_pre_crash_ring[(g_ring_index + i) % PRE_CRASH_SAMPLES];
        }

        for (uint8_t i = 0; i < POST_CRASH_SAMPLES; i++) {
            final_timeline[write_idx++] = g_post_crash_buffer[i];
        }

        w25q128_page_program_dma(emergency_flash_address,
                            (uint8_t*)&final_timeline[0],
                            (SAMPLES_PER_PAGE * sizeof(SensorData_t)));

        w25q128_page_program_dma(emergency_flash_address + 256,
                            (uint8_t*)&final_timeline[SAMPLES_PER_PAGE],
                            ((TOTAL_CRASH_SAMPLES - SAMPLES_PER_PAGE) * sizeof(SensorData_t)));

        SensorData_t verification_buffer[TOTAL_CRASH_SAMPLES] = {0};

        w25q128_read_data(0x010000,
                         (uint8_t*)&verification_buffer[0],
                         (SAMPLES_PER_PAGE * sizeof(SensorData_t)));

        w25q128_read_data(0x010100,
                         (uint8_t*)&verification_buffer[SAMPLES_PER_PAGE],
                         ((TOTAL_CRASH_SAMPLES - SAMPLES_PER_PAGE) * sizeof(SensorData_t)));

        volatile uint8_t data_is_perfect = 1;
        volatile uint8_t failed_index = 0xFF;

        for (uint8_t i = 0; i < TOTAL_CRASH_SAMPLES; i++) {
            if ((final_timeline[i].x != verification_buffer[i].x) ||
                (final_timeline[i].y != verification_buffer[i].y) ||
                (final_timeline[i].z != verification_buffer[i].z)) {
                data_is_perfect = 0;
                failed_index = i;
                break;
            }
        }

        char csv_buffer[64];

        while(1) {
            watchdog_feed();
            if (uart_data_available()) {
                if (uart_read_byte() == 'D') {
                    char *header = "X,Y,Z\r\n";
                    uart_write((uint8_t*)header, strlen(header));

                    for (uint8_t i = 0; i < TOTAL_CRASH_SAMPLES; i++) {
                        sprintf(csv_buffer, "%d,%d,%d\r\n",
                                verification_buffer[i].x,
                                verification_buffer[i].y,
                                verification_buffer[i].z);
                        uart_write((uint8_t*)csv_buffer, strlen(csv_buffer));
                        watchdog_feed();
                    }
                }
            }
        }
    }
}
