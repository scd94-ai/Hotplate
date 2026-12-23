# SMD hotplate · STM32F042C6T6

**Disconnect power before removing the heater. Leave J5 empty for every test, including flashing and reset.** This is bench firmware for the controller PCB. Both images command PC13 low. A low output cannot isolate the heater on this board.

## Why the heater is disconnected

- **Q3:** The PCB routes pads 1–3 to J5.2 and 5–8 to ground. The [Infineon BSC014N04LSI datasheet, p. 1](https://www.infineon.com/assets/row/public/documents/24/49/infineon-bsc014n04lsi-datasheet-en.pdf) identifies 1–3 as source and 5–8 as drain. The body diode can complete a circuit through a connected heater even during reset. Confirm the fitted part and net continuity with power disconnected. This requires hardware correction.
- **Drive:** PC13 reaches the gate through R23 (47 ohms). [STM32F042 datasheet, Table 13](https://www.st.com/resource/en/datasheet/stm32f042c6.pdf) restricts PC13 source current and capacitive load. A revised design needs a suitable gate driver, a guaranteed off state through reset and brownout, and an independent thermal cutoff.
- **Temperature:** J2.1, R7 and C13 go to PA13 (IC1 pin 34, SWDIO). This pin has no ADC channel. Selecting analog GPIO mode only disables the digital input. PA0 (pin 10, ADC_IN0) is unused on the supplied layout.
- **Inputs:** KiCad reported unconnected pad 1 on S2 and S3. Check PB4 and PB3 to their respective switch contacts and ground with an unpowered continuity test. A switch can internally join two pads. The DRC result alone does not establish a failed button.

## Bench images

| Release HEX | Intended hardware | Temperature |
| --- | --- | --- |
| Hotplate-as-built-J5-DISCONNECT.hex | Original board | PA13 NO ADC |
| Hotplate-pa0-rework-J5-DISCONNECT.hex | Divider isolated from PA13 and routed to PA0, verified by continuity | Diagnostic reading only |

Neither image contains a heater-on command. Never use the PA0 variant on the stock board. A floating input can give a plausible reading. Review power routing, shorts, actual assembly and supply limits before powering the isolated controller.

## Build

Use Arm GNU GCC with newlib-nano, CMake 3.21+ and Ninja. The repository includes HAL and CMSIS. The stock image is the default.

```sh
make -C tests test
cmake --preset Release -B build/stock -DPA0_PROBE=OFF
cmake --build build/stock
# Separate directory for a physically corrected sensor input only
cmake --preset Release -B build/probe -DPA0_PROBE=ON
cmake --build build/probe
```

Use the matching Hotplate.hex in that build directory. CI builds both Debug and Release and packages the labeled Release images with this guide.

## First bench session

1. Completely remove power, disconnect the heater from J5 and verify that the two heater terminals remain empty. Identify the Q3 top marking and pin 1. Check source, drain and ground against the package drawing. Inspect the power stage before applying any supply. The top-level schematic refers to MCU_POWER_SUPPLY.kicad_sch and POWER_SUPPLY.kicad_sch, which were unavailable for this review. The PCB provided the power-stage connections. No power rating or PD contract is assumed.
2. For UART programming, connect J3.1 to ground, J3.2 (PA10) to adapter TX and J3.3 (PA9) to adapter RX. Use a 3.3 V logic adapter and leave its power lead disconnected. Use a separately verified, current-limited supply for the unloaded controller. Avoid back-powering the MCU through serial pins. No heater is needed.
3. With option bytes configured for pin-selected boot (nBOOT0_SW and nBOOT1 set), select BOOT0 high on SW1 and reset with S1. Use STM32CubeProgrammer in UART mode with even parity and program/verify the **as-built** Intel HEX image. Save the old image first if needed. Return BOOT0 low and reset. See [ST AN2606, pattern 6 and STM32F04xxx](https://www.st.com/resource/en/application_note/an2606-.pdf). If boot fails, verify the boot straps and option bytes before changing anything. The application repurposes PA13/PA14, so normal SWD access is affected.
4. Close the programmer and open J3 at **38400 baud, 8N1**, no flow control. D1 toggles every half second. Expect two lines per second. The first PD status can precede the first probe. Read the status after at least one second. USB-C does not provide an application serial console.
5. Put the [Seengreat 128×64 SSD1309](https://seengreat.com/wiki/158/2-42inch-oled-display) in four-wire SPI mode. Verify J1 signal order with power off. Confirm the screen displays the J5 warning. SPI OK only confirms the MCU transfer. The write-only display cannot acknowledge it.
6. Turn the encoder slowly in both directions. ENC counts complete quadrature cycles. AB shows the live lines. Press each control and verify its own counter increments once per press. KEYS is a held-state bitmask with S2 = 1, S3 = 2 and encoder push = 4. A press must be stable for 20 ms. A prolonged SPI transfer error stops display updates until reset. UART remains available.

| PCB signal | MCU | Test |
| --- | --- | --- |
| J1 pins 1 through 7 | PA2, PA3, PA4, PA5, PA7, GND, 3V3 | RESET, DC, CS, CLK, MOSI, ground, supply |
| MT1 A, B and push | PA15, PA14, PB5 | External A/B pull-ups and filters, internal pull-up for the push switch |
| S2, S3, D1 | PB4, PB3, PA8 | Active-low switches and heartbeat |
| U2 SDA, SCL, RESET | PF0, PF1, PA1 | I²C address ACK at 0x28 with R14/R15 populated and R12/R13 omitted. RESET held low. No configuration writes. |
| J2.1, J2.2 | PA13, GND | Stock board always reports ADC=-1 and PA13 NO ADC |
| R23 to Q3 gate | PC13 | Software command low only. Verify isolation separately. |

PD ACK means a device responded at the expected address. It does not confirm the negotiated voltage, available current or power safety. The STUSB4500 can negotiate autonomously. See [ST UM2398, table 1](https://www.st.com/resource/en/user_manual/um2398-getting-started-with-the-stevalisc005v1-evaluation-board-for-stusb4500-stmicroelectronics.pdf).

## Sensor verification after hardware correction

The [TDK B57550G1103F000](https://www.tdk-electronics.tdk.com/inf/50/db/ntc_09/Glass_enc_Sensors__B57550__G550__G1550.pdf) is a 10 kΩ NTC. The optional PA0 build uses characteristic 8307 (pages 3, 7–8) and a 10 kΩ pull-up to the ADC reference supply. It averages eight readings, interpolates between nominal 5 °C points from 0 to 250 °C and rejects readings outside the table. ADC=-2 denotes a conversion or initialization failure. Neither a plausible reading nor the displayed decimal guarantees accuracy.

With J5 empty, use known resistors on J2 to check the corrected circuit. Change connections only with power removed.

| Resistance to ground | Nominal 12-bit code | Approximate indication |
| --- | --- | --- |
| 10 kΩ | 2048 | 25 °C |
| 950 Ω | 355 | 100 °C |
| 120 Ω | 49 | 200 °C |
| 64.8 Ω | 26 | 240 °C |
| Open or short | 4095 or 0 | Out of range |

At 240 °C one ADC count is roughly 2.6 °C. A design intended for reflow needs an error budget, suitable analog conditioning and comparison against an independent calibrated reference. An open or short check cannot detect a detached sensor reading room temperature.

## Control development and tests

[model/control.c](model/control.c) runs only on the host. It implements a bounded PI controller with idle, ramp, timed hold, cooling and latched fault states for a **virtual** plate. The 60 °C simulation setpoint, gains and cutoffs are illustrative. There is no physical actuator binding. Both firmware builds exclude the model. A real controller needs a corrected switch and driver, verified sensor wiring and calibration, independent thermal protection, power and current limits, and characterization of the heater and plate.

Run `make -C tests test` to exercise all 4096 ADC codes, encoder direction, simultaneous inputs, tick rollover, a virtual thermal cycle, stop and fault handling. The fake HAL also exercises the as-built polling loop, gate command, display transactions, UART reports, I²C presence and SPI failure. Hardware measurements are still required.
