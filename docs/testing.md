\# Firmware Testing and Validation



\## Testing Approach



The project uses host-based unit testing,

production-function integration testing and

controlled fault injection.



\## Previously Recorded Results



| Test Suite | Passed Assertions |

|------------|------------------:|

| Core Logic | 28 |

| Recovery Policy | 20 |

| Sample Freshness | 8 |

| UART Formatting | 11 |

| Recovery Integration | 24 |

| Fault Injection | 70 |

| Total | 161 |



\## Fault Injection Scenarios



\- ADC initialization and deinitialization failures

\- MSP initialization and deinitialization failures

\- ADC channel configuration failures

\- ADC calibration failure

\- DMA startup failure

\- Incorrect DMA state

\- Missing DMA enable bit

\- Timer startup and shutdown failures

\- RTOS thread flag failures

\- Stale DMA completion

\- ADC error detection

\- Recovery cleanup failures



\## Reproducing Host Tests



Run from the repository root:



```bash

bash host\_tests/run\_tests.sh

```



\## Compiler Configuration



\- C11 standard

\- Wall

\- Wextra

\- Werror

\- pedantic



\## Hardware Validation



Hardware fault injection and automatic recovery

instrumentation are implemented in the firmware.



Quantitative hardware benchmark results are not

included until supported by recorded measurements.



\## Limitations



Passing host assertions does not establish

complete firmware reliability or code coverage.



Mock interfaces do not reproduce actual hardware

timing, interrupt latency or RTOS scheduling.



