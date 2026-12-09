**# Firmware Architecture**



\## 1. System Overview



The STM32 RTOS Monitoring System implements

interrupt-driven sensor acquisition, real-time task

communication and automatic peripheral recovery.



\## 2. Data Acquisition Pipeline



```mermaid

flowchart TD

&#x20;   A\[TIM3 - 100 Hz Trigger] --> B\[ADC1 Dual Channel]

&#x20;   B --> C\[Circular DMA]

&#x20;   C --> D\[DMA Completion Callback]

&#x20;   D --> E\[ADC Snapshot]

&#x20;   D --> F\[RTOS Thread Flag]

&#x20;   E --> G\[Sensor Task]

&#x20;   F --> G

&#x20;   G --> H\[RTOS Message Queue]

&#x20;   H --> I\[Processing Task]

&#x20;   I --> J\[Communication Task]

&#x20;   J --> K\[UART Telemetry]

```



\## 3. RTOS Task Responsibilities



| Task | Responsibility |

|------|----------------|

| Default Task | Background execution and optional fault injection |

| Sensor Task | ADC acquisition and recovery |

| Processing Task | Sensor data processing |

| Communication Task | UART telemetry transmission |



\## 4. Synchronization Mechanisms



\- Thread flags for interrupt-to-task synchronization.

\- Message queues for inter-task data transfer.

\- Mutex protection for UART communication.

\- Critical sections for shared acquisition snapshots.



\## 5. Sensor Health State Machine



```mermaid

stateDiagram-v2

&#x20;   \[\*] --> HEALTHY

&#x20;   HEALTHY --> DEGRADED: Acquisition timeout

&#x20;   DEGRADED --> HEALTHY: Acquisition restored

&#x20;   DEGRADED --> RECOVERING: Timeout threshold reached

&#x20;   RECOVERING --> HEALTHY: Recovery successful

&#x20;   RECOVERING --> RECOVERING: Retry available

&#x20;   RECOVERING --> FAULT: Recovery attempts exhausted

```



\## 6. Recovery Strategy



1\. Stop the acquisition timer.

2\. Disable the DMA interrupt.

3\. Stop ADC-DMA acquisition.

4\. Reinitialize the ADC and DMA peripherals.

5\. Restore ADC channel configuration.

6\. Perform ADC calibration.

7\. Clear pending interrupt and thread flags.

8\. Restart DMA acquisition.

9\. Restart the hardware timer.

10\. Validate a fresh DMA completion.



Recovery attempts are bounded to prevent

unlimited retry loops.



\## 7. Configuration Parameters



| Parameter | Configured Value |

|-----------|------------------|

| ADC sampling frequency | 100 Hz |

| ADC channels | 2 |

| Recovery timeout threshold | 3 |

| Maximum recovery attempts | 3 |

| Maximum sample age | 100 RTOS ticks |

| Fault injection delay | 5000 ms |

| Fault injection enabled | No |



\## 8. Design Limitations



Host testing validates selected firmware logic using

mock HAL and RTOS interfaces.



Actual interrupt timing, electrical behavior and

hardware recovery latency require target measurements.



Peripheral shutdown failures may prevent complete

hardware isolation and require further validation.



