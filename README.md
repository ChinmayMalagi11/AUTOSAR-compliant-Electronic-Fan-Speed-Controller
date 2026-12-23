# AUTOSAR-compliant Electronic Fan Speed Controller

An ADC MCAL driver for the Infineon AURIX TC397, written from scratch at register level and based on the AUTOSAR Classic Platform R25-11 ADC Driver specification. It is the first part of an electronic fan speed controller that will read a potentiometer through the EVADC and drive a DC fan with PWM.

Senior Design Project 2026-27, Team CIM-A03, KLE Technological University, Hubballi, under the Infineon to KLE Tech Student Project Mentorship Program.

## Status

| Item | State |
|---|---|
| Four ADC APIs (below) and the conversion-complete interrupt path | Implemented |
| Host unit test with simulated registers | 43 of 43 checks pass |
| Run on the TC397 board | Not done yet |
| PWM driver, IoHwAb, application layer and integration | Planned |

The host test checks the driver logic and the values written to each register. It does not show that the driver works on the hardware.

## APIs

| API | Purpose |
|---|---|
| `Adc_Init` | Validates the configuration and initialises the EVADC |
| `Adc_SetupResultBuffer` | Sets the buffer that receives a group's results |
| `Adc_StartGroupConversion` | Starts a software-triggered conversion |
| `Adc_EnableGroupNotification` | Enables the callback made when a conversion finishes |

The supported configuration is one group with one channel: software trigger, one-shot conversion, single access. Development and runtime errors are reported through a minimal DET.

## Repository layout

| Path | Contents |
|---|---|
| `AdcDriver/Adc.c`, `Adc.h` | AUTOSAR API layer, with no register access |
| `AdcDriver/Adc_Arch.c`, `Adc_Arch.h` | TC397 EVADC register layer |
| `AdcDriver/Adc_Reg.h` | Register addresses and bit fields, with manual references |
| `AdcDriver/Adc_Cfg.h`, `Adc_PBcfg.c`, `Adc_PBcfg.h` | Pre-compile and post-build configuration |
| `AdcDriver/Adc_Types.h`, `Adc_Internal.h` | ADC types and internal runtime structures |
| `AdcDriver/Det*`, `Std_Types.h`, `Platform_Types.h` | Minimal DET and base types |
| `AdcDriver/test/` | Host unit test and on-board demo |
| `docs/` | Design documents, report, poster, presentations and web pages |

## Run the host test

You need GCC (on Windows, MSYS2 works).

```sh
cd AdcDriver
gcc -DADC_HOST_SIMULATION -I. test/Adc_HostTest.c Adc.c Adc_Arch.c Adc_PBcfg.c Det.c -o adc_test
./adc_test
```

The last line should be `=== 43 passed, 0 failed ===`.

## Build for the TC397

1. Add the `AdcDriver` files to an AURIX Development Studio project that uses the TASKING compiler.
2. Exclude `test/Adc_HostTest.c` from the build, because it has its own `main()`.
3. Declare `void AdcDemo_Run(void);` in `Cpu0_Main.c` and call it from `core0_main()`, after the template's watchdog and interrupt lines.

Check these before running on a board:

- **Input pin:** group 0, channel 0 in `Adc_PBcfg.c` is a placeholder. Set it to the pin your potentiometer uses.
- **ADC clock:** the clock divider assumes fADC is 160 MHz.

## Team

Chinmay Malagi, Abhinav Kulkarni, Kshama Kundargi and Vishwanath Hiremath

- Faculty guide: Prof. Gireesha H M, KLE Technological University
- Industry mentor: Er. Vinayak Kelasang, Infineon Technologies

## References

These documents are copyrighted and are not included here. Get them from the publishers.

- AUTOSAR Classic Platform R25-11, Specification of ADC Driver ([autosar.org](https://www.autosar.org))
- AURIX TC3xx User Manual, Part 1 and Part 2, V2.0.0 ([infineon.com](https://www.infineon.com))
