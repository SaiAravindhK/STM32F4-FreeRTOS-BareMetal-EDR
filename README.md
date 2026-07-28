# Bare-Metal STM32 Event Data Recorder (EDR) with FreeRTOS

A bare-metal Event Data Recorder (EDR) implementation for the STM32F401RE using FreeRTOS.

This project demonstrates an embedded data logging architecture that continuously samples 3-axis acceleration data, estimates longitudinal vehicle Delta-V using numerical integration, and records pre-crash and post-crash telemetry to external SPI flash memory when a crash event is detected. The system is implemented using direct register-level programming without the STM32 HAL and uses FreeRTOS for task scheduling and synchronization.

## Execution Proof

![Crash Pulse](docs/matplotlib_crash_pulse.png)

*Host-side visualization generated from the extracted crash data, showing the pre-crash buffer, detected impact, and post-crash telemetry.*

![UART Extraction](docs/terminal_extraction_logs.png)

*Terminal output showing UART-based telemetry extraction and CSV transfer from the target.*

---

## Hardware & Toolchain

* **Target MCU:** STM32F401RE (ARM Cortex-M4)
* **Sensor:** ADXL345 3-Axis Accelerometer (I2C)
* **External Storage:** W25Q128 16 MB SPI NOR Flash
* **Clock Speed:** 84 MHz (PLL)
* **RTOS:** FreeRTOS v10+
* **Toolchain:** arm-none-eabi-gcc / STM32CubeIDE
* **Languages:** Bare-metal C (Device), Python 3.x (Host)

---

## Implemented From Scratch

* Register-level I2C driver with recovery handling
* SPI driver with DMA support
* Independent Watchdog (IWDG) integration
* RCC clock configuration (84 MHz)
* UART telemetry interface
* Delta-V based crash detection algorithm
* Python extraction and visualization utility

---

## Repository Structure

```text
Vehicle_Blackbox_RTOS/
├── Inc/                     # Driver headers and RTOS task interfaces
├── Src/                     # Driver implementations and application logic
├── RTOS/                    # FreeRTOS kernel and Cortex-M4 port
├── Startup/                 # Cortex-M4 startup assembly
├── blackbox_reader.py       # Host extraction and visualization tool
└── STM32F401RETX_FLASH.ld   # Linker script
```

---

## Core Engineering Implementations

| Subsystem | Implementation Details |
| :--- | :--- |
| **Delta-V Estimation** | Estimates vehicle Delta-V using integer-based numerical integration over a rolling 150 ms sampling window. For demonstration purposes, the trigger threshold is derived from the 49 CFR Part 563 Event Data Recorder specification (8 km/h Delta-V within 150 ms). |
| **Pre/Post Crash Buffering** | Maintains a circular SRAM buffer containing pre-crash samples. Once a crash is detected, additional post-crash samples are collected before both datasets are committed to external flash memory. |
| **SPI DMA Transfers** | Uses the STM32 DMA controller to transfer buffered data to the SPI peripheral, reducing CPU involvement during flash programming. |
| **Independent Watchdog** | Integrates the STM32 Independent Watchdog (IWDG) to recover from unexpected software stalls during operation. |
| **FreeRTOS Synchronization** | Uses FreeRTOS queues for sensor data transfer, mutexes to protect the SPI peripheral, and direct-to-task notifications to signal crash events between tasks. |

---

## System Architecture & Operational Flow

The application operates in three phases managed by the FreeRTOS scheduler.

### Phase 1: Continuous Monitoring

The sensor task executes at 100 Hz, samples acceleration data, updates the rolling Delta-V estimate, stores recent samples in a circular buffer, and forwards measurements to the flash logging task.

```text
[vSensorTask (100 Hz)]
       │
       ├──► Update Pre-Crash Ring Buffer
       │
       ├──► Update Delta-V Estimate
       │
       └──► Queue Sensor Sample
                     │
                     ▼
              [vFlashTask]
                     │
                     └──► Store Full Pages to SPI Flash using DMA
```

---

### Phase 2: Crash Recording

When the Delta-V threshold is exceeded, background logging is suspended. The remaining post-crash samples are collected, combined with the stored pre-crash samples, and written to a dedicated flash region.

```text
Delta-V Threshold Reached
            │
            ▼
Suspend Background Logging
            │
            ▼
Collect Post-Crash Samples
            │
            ▼
Notify Crash Task
            │
            ▼
Combine Pre + Post Crash Data
            │
            ▼
Write Crash Record to SPI Flash
```

---

### Phase 3: Data Extraction

A host Python utility requests the recorded crash data over UART. The stored samples are read from external flash and transmitted as CSV for visualization.

```text
      Host PC                       STM32

Request Crash Log  ───────────────►

                    Read SPI Flash

                    Convert to CSV

CSV Stream        ◄───────────────

Generate Plot
```

---

## Production Considerations

This project demonstrates the software architecture behind an embedded Event Data Recorder. A production implementation would typically include:

* Automotive-qualified microcontrollers and sensors
* CAN/CAN-FD integration for vehicle telemetry
* Sensor calibration and digital filtering
* Multi-axis crash validation
* Redundant storage and power-fail protection
* Cryptographic protection of stored event data

---

## References & Acknowledgments

* **STMicroelectronics STM32F401RE Datasheet** — Device specifications and memory map.
* **STMicroelectronics RM0368 Reference Manual** — Register-level peripheral documentation.
* **Analog Devices ADXL345 Datasheet** — Accelerometer interface and measurement characteristics.
* **Winbond W25Q128JV Datasheet** — SPI NOR Flash programming and timing.
* **49 CFR Part 563** — Event Data Recorder regulations used as the basis for the demonstration Delta-V trigger threshold.