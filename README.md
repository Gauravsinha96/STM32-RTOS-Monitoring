\# STM32 RTOS Monitoring System



A real-time embedded monitoring firmware developed

for the STM32F103C8T6 using Embedded C, FreeRTOS,

STM32 HAL, timer-triggered ADC and DMA.



The project focuses on deterministic sensor acquisition,

inter-task communication, fault detection, automatic

recovery and firmware reliability testing.



\## Key Features



\- FreeRTOS-based multitasking architecture

\- Dual-channel ADC acquisition using circular DMA

\- Timer-triggered sampling configured at 100 Hz

\- Interrupt-driven sensor acquisition

\- Thread flag-based task synchronization

\- RTOS message queue-based data transfer

\- Mutex-protected UART communication

\- Stale sample detection

\- Missed sample tracking

\- Automatic ADC-DMA recovery

\- Bounded recovery attempts

\- Sensor fault containment

\- Configurable hardware fault injection

\- Host-based unit and integration testing



\## System Architecture



&#x20;   TIM3 Trigger

&#x20;        |

&#x20;        v

&#x20;   Dual-Channel ADC

&#x20;        |

&#x20;        v

&#x20;   Circular DMA

&#x20;        |

&#x20;        v

&#x20;   DMA Completion Interrupt

&#x20;        |

&#x20;        v

&#x20;   Sensor Task

&#x20;        |

&#x20;        v

&#x20;   RTOS Message Queue

&#x20;        |

&#x20;        v

&#x20;   Processing Task

&#x20;        |

&#x20;        v

&#x20;   Communication Task

&#x20;        |

&#x20;        v

&#x20;   UART Telemetry



\## Hardware and Software



| Component | Specification |

|-----------|---------------|

| Microcontroller | STM32F103C8T6 |

| CPU | ARM Cortex-M3 |

| System Clock | 72 MHz |

| RTOS | FreeRTOS |

| Programming Language | C / Embedded C |

| Development IDE | STM32CubeIDE |

| Hardware Abstraction | STM32 HAL |

| Sampling Timer | TIM3 |

| Data Acquisition | ADC1 + DMA |

| Communication | USART1 |

| Debugger | ST-Link V2 |

| Host Testing | GCC and Python |



\## Fault Management



The firmware implements four sensor health states:



\- HEALTHY

\- DEGRADED

\- RECOVERING

\- FAULT



When repeated ADC acquisition timeouts are detected,

the firmware attempts to recover the ADC-DMA pipeline.



Recovery includes peripheral reinitialization, DMA

restart, timer restart and fresh conversion validation.



If the configured recovery attempts are exhausted,

the sensor task enters a fault state without

intentionally suspending the other RTOS tasks.



\## Testing Strategy



The project includes six host-based test suites.



| Test Suite | Previous Passed Assertions |

|------------|---------------------------:|

| Core Logic | 28 |

| Recovery Policy | 20 |

| Sample Freshness | 8 |

| UART Formatting | 11 |

| Recovery Integration | 24 |

| Fault Injection | 70 |

| Total | 161 |



These results represent previously recorded host-based

test assertions, not hardware reliability or code

coverage percentages.



HAL and RTOS mocks are used to exercise recovery

functions extracted directly from production firmware.



\## Repository Structure



&#x20;   Core/           Application firmware

&#x20;   Drivers/        STM32 HAL and CMSIS

&#x20;   Middlewares/    FreeRTOS middleware

&#x20;   tests/          Core unit tests

&#x20;   host\_tests/     Integration and fault injection tests

&#x20;   docs/           Technical documentation



\## Running Host Tests



Requirements:



\- GCC

\- Python 3

\- Bash

\- MSYS2 UCRT64 on Windows



Run from the repository root:



```bash

bash host\_tests/run\_tests.sh

```



The test runner extracts production recovery functions,

compiles the test suites with strict compiler warnings

and executes the resulting host binaries.



\## Building Firmware



1\. Clone or download the repository.

2\. Import the existing project into STM32CubeIDE.

3\. Select the Debug build configuration.

4\. Build the project.

5\. Connect the target using ST-Link.

6\. Flash and debug the firmware.



Hardware fault injection is disabled by default.



\## Current Limitations



\- Host mocks do not reproduce actual RTOS scheduling

&#x20; or electrical peripheral behavior.

\- Hardware timing and recovery benchmarks require

&#x20; separately recorded measurement evidence.

\- Recovery cleanup failures require further validation.

\- CubeMX regeneration may overwrite customized

&#x20; peripheral initialization code.



\## Author



Gaurav Sinha



B.Tech - Electronics and Communication Engineering

Techno India University, Kolkata



Embedded Systems | Embedded C | STM32 | FreeRTOS

