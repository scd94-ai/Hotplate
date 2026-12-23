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
