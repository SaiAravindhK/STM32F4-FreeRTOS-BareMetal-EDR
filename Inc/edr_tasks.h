/**
 * @file edr_tasks.h
 * @brief FreeRTOS task definitions and constants for the Event Data Recorder.
 */

#ifndef EDR_TASKS_H
#define EDR_TASKS_H

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "common-defines.h"

// --- Constants ---
#define SAMPLES_PER_PAGE 42
#define WINDOW_SIZE 15

/*
 * Delta-V Trigger
 *
 * The crash detection algorithm estimates vehicle Delta-V by numerically
 * integrating acceleration over a fixed sampling interval.
 *
 *      ΔV ≈ Σ(a[i] · Δt)
 *
 * where:
 *      a[i] = sampled acceleration
 *      Δt   = sampling period (10 ms @ 100 Hz)
 *
 * Assumption:
 * For demonstration purposes, this implementation derives its
 * Delta-V trigger threshold from the Event Data Recorder (EDR)
 * trigger specified in 49 CFR Part 563.
 * event when the vehicle experiences a longitudinal Delta-V of at least:
 *
 *      ΔV = 8 km/h within 150 ms
 *
 * The equivalent threshold in raw ADXL345 sensor counts is derived as:
 *
 *   1. Convert Delta-V to SI units:
 *          8 km/h = 2.22 m/s
 *
 *   2. Compute the average acceleration required over 150 ms:
 *          a = ΔV / Δt
 *            = 2.22 / 0.15
 *            ≈ 14.8 m/s²
 *
 *   3. Convert acceleration to g:
 *          14.8 / 9.81 ≈ 1.51 g
 *
 *   4. Convert g to ADXL345 raw counts
 *      (±16 g range, 4 mg/LSB):
 *
 *          1 LSB = 0.004 g
 *
 *          1.51 / 0.004 ≈ 378 LSB
 *
 *   5. Integrate over the 150 ms window:
 *
 *          100 Hz sampling → 15 samples
 *
 *          Threshold = 378 × 15
 *                    ≈ 5670 accumulated counts
 *
 * Therefore, DELTA_V_THRESHOLD is set to approximately 5670, allowing
 * the rolling sum of raw acceleration samples to approximate the
 * required Delta-V trigger without performing floating-point integration
 * during runtime.
 *
 * This implementation demonstrates the numerical integration principle
 * used for Delta-V estimation. Production automotive EDRs typically
 * include calibrated sensors, digital filtering, bias compensation,
 * multi-axis validation, and additional crash discrimination logic
 * before declaring a crash event.
 */

/*
 * A reduced threshold is used during testing so crash events
 * can be reproduced by hand. When using the Delta-V assumption derived
 * from 49 CFR Part 563 (8 km/h over 150 ms), this value should be
 * approximately 5670 accumulated ADXL345 counts.
 */
#define DELTA_V_THRESHOLD    4000


#define PRE_CRASH_SAMPLES 25
#define POST_CRASH_SAMPLES 25
#define TOTAL_CRASH_SAMPLES (PRE_CRASH_SAMPLES + POST_CRASH_SAMPLES)

/**
 * @brief Structure to hold raw 3-axis accelerometer data.
 */
typedef struct{
    int16_t x;
    int16_t y;
    int16_t z;
} SensorData_t;

// --- Extern Global Handles ---
extern SemaphoreHandle_t xSpiMutex;
extern QueueHandle_t xSensorQueue;
extern TaskHandle_t xSensorTaskHandle;
extern TaskHandle_t xFlashTaskHandle;
extern TaskHandle_t xCrashTaskHandle;

// --- Task Prototypes ---

/**
 * @brief 100Hz high-priority task for sampling sensors and computing Delta-V.
 * @param pvParameters FreeRTOS task parameters (unused).
 */
void vSensorTask(void *pvParameters);

/**
 * @brief Background task for batching and writing normal flight/drive data to flash via DMA.
 * @param pvParameters FreeRTOS task parameters (unused).
 */
void vFlashTask(void *pvParameters);

/**
 * @brief Emergency task triggered upon crash detection to stitch and save physical timeline.
 * @param pvParameters FreeRTOS task parameters (unused).
 */
void vCrashTask(void *pvParameters);

#endif /* EDR_TASKS_H */
