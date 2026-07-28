/**
 * @file iwdg.h
 * @brief Independent Watchdog (IWDG) hardware fail-safe for STM32F401RE.
 */

#ifndef IWDG_H
#define IWDG_H

#include "stm32f401xe.h"

/**
 * @brief Initializes the Independent Watchdog with a 1-second timeout (1000ms).
 * @note Relies on the 32kHz Low-Speed Internal (LSI) oscillator.
 */
void iwdg_init(void);

/**
 * @brief Refreshes the watchdog timer to prevent a hardware reset.
 */
void watchdog_feed(void);

#endif /* IWDG_H */
