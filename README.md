# BL49

Wideband Lambda Controller with Bosch CJ125 and LSU 4.9 with 0-5V output and CAN-Bus Interface

## Feature list

- CAN output: AEMnet (X-Series UEGO), ID selectable from 0x180 to 0x18F
- Optional CAN debug message (Ur, Ur reference, heater duty, CJ125 diagnostics)
- Works without CAN (activation by IN1, analog output only)
- Analog output:
  - linear (0.25 V to 4.8 V for lambda 0.65 to 1.30)
  - narrowband sensor emulation
- Compile-time configuration in `config.h`
- Activation by IN1, by engine speed on CAN (default: BMW E46 DME1, 0x316), or both
- Fast: 10ms refresh rate (reading the probe, calculation lambda and O2, sending CAN message and setting analog output)
- Bosch recommended heating strategy
- Sensor and heater diagnostics with status and fault reporting on CAN
- Watchdog (250 ms)

## 31.12.2026 - Current status of firmware development

**Fixed:**

- MCU did not start without a connected debugger (floating SPI SS pin PD3)
- Heater voltage is now calculated as RMS value (duty = (Veff / Vbat)²); the sensor was heated too fast before
- Heater is limited to 12 V effective and is switched off on any fault, with automatic restart after 5 s without fault
- Closed-loop control starts only when the sensor is hot (measured via Ur), no longer after a fixed time
- Pump current is enabled only when the sensor is hot; the 20 µA reference current required by the LSU 4.9 is now active
- CJ125 calibration uses the same amplification (V = 8) as the measurement, and the reference values are checked for plausibility
- Heating stops if the sensor does not get hot within 30 s, or if Ur is out of range for 10 s
- Lambda is only reported as valid when the sensor is hot, stable and free of faults
- A blocked CAN bus no longer stalls the firmware (3 ms transmit timeout)

## 04.01.2023 - old

- analog output for lambda 0.65 to 1.3 (0.25v to 4.8V): done
- CAN output (AEM X-Series UEGO protocol): done
- debug messages over CAN: done
- Bosch recommended heating strategy: done
- PID controller for heating the probe: done
- activation per GPIO (pull **IN1** to GND): done
- <del>activation per CAN: open</del>

## 29.04.2020 - Version 0.0.1 - only hardware released / no software available at the moment  

Interactive BOM for easier hand-soldering you can download from the github (BL49/hardware/V0.0.1/bom)  
or access online here: <https://oelprinz.000webhostapp.com/BL49/V0.0.1/iBOM/ibom.html>  
Quick link to schematic: <https://github.com/oelprinz-org/BL49/blob/master/hardware/V0.0.1/schematics.pdf>  

## Bosch CJ125 (LQFP32 package) part numbers

|Bosch part number|
|:----------------|
|30615|
|40103|
|30522|

### Suitable Bosch lambda probes

Basically, the Bosch probes whose numbers start with **0 258 017** will fit, also Bosch **0 281 004**.  
Bosch numbers beginning with **0 258 007** are *LSU 4.2* probes and will not fit.

|Bosch number  |Length overall|Comment|
|--------------|--------------|-------|
|0 258 017 012 |1060mm||
|0 258 017 025 |1000mm|Bosch motorsport part, **tested during development**|
|0 281 004 028 |540mm|common probe for diesel engines, **Used during development**|
|0 258 017 029 |620mm|grey, used by BMW after 09/2006 (1178 7539124)|
|0 258 017 038 |340mm|grey, used by BMW (11787537984)|
|0 258 017 092 |950mm|black, used by BMW (1178 7540167)|
|0 258 017 126 |680mm|black, used by BMW after 09/2006 (1178 7561410)|
|0 281 004 150 |1215mm||
|0 281 004 184 |1000mm||
|...|||

### LSU4.9 probe pinout

|Pin#|Color|Description|Symbol|
|----|-----|--------|-----------|
|1|red|Pump current APE|IP|
|2|yellow|Virtual ground IPN|VM|
|3|white|Heater voltage H-|Uh-|
|4|grey|Heater voltage H+|Uh+|
|5|green|Trim Resistor RT|IA|
|6|black|Nernst voltage UN|RE|

### Hardware

![Hardware](./hardware/Datasheet/bl49_01.jpg)

### MCU Fuses

![Fuses](./hardware/Datasheet/fuses.jpg)

### AEM X-Series CAN layout

![AEM X-Series CAN layout](./hardware/Datasheet/can_layout.png)

### Assembled Prototype

![Assembled Prototype](./hardware/V0.0.1/V0.0.0_assembled.jpeg)

### PCB Layout

![Top Side](./hardware/V0.0.1/top.png)
![Bottom](./hardware/V0.0.1/bottom.png)
![Top Layer](./hardware/V0.0.1/top_layer.png)
![Bottom Layer](./hardware/V0.0.1/bottom_layer.png)
