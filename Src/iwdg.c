/**
 * @file iwdg.c
 * @brief Implementation of the IWDG configuration and feed mechanisms.
 */

#include "iwdg.h"

void iwdg_init(void) {
    RCC->CSR |= RCC_CSR_LSION;

    while (!(RCC->CSR & RCC_CSR_LSIRDY));

    /* IWDG must be started before registers can be updated */
    IWDG->KR = 0xCCCC;

    /* Remove write protection */
    IWDG->KR = 0x5555;

    /* Prescaler: LSI / 32 = 1kHz watchdog clock */
    IWDG->PR = 3;

    /* Reload Value: 1000 ticks = 1000ms timeout */
    IWDG->RLR = 1000;

    while (IWDG->SR != 0);

    /* Lock registers and apply reload value */
    IWDG->KR = 0xAAAA;
}

void watchdog_feed(void) {
    IWDG->KR = 0xAAAA;
}
