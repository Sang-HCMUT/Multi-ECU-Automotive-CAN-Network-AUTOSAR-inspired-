# STM32 Multi-ECU CAN Network (Lightweight AUTOSAR)

Bare-metal C11 firmware for **3 STM32F103C8Tx ECUs** communicating over a **500 kbps High-Speed CAN Bus**, structured around a **Lightweight AUTOSAR** layered architecture with a **Custom Bootloader**.

## Overview

- **EPS (`EPS/`, `NODE_ID = 1`)**: Reads steering/throttle potentiometers (ADC DMA) and brake switch (DIO), drives a steering-assist servo (EMA filter + deadband + slew-rate limiter), enters idle mode after 3 s of inactivity, and transmits control commands (`0x100`).
- **ABS (`ABS/`, `NODE_ID = 2`)**: Measures dual-wheel speed via EXTI encoders (`PA4`, `PA5`), drives a 4-channel H-bridge with soft-start ramping, runs 50 Hz ABS stutter braking (`brake > 30%`, speed `> 10 cm/s`), enforces 300 ms CAN timeout & motor stall protection, and publishes wheel speed/state (`0x101`).
- **Airbag (`Airbag/`, `NODE_ID = 3`)**: Samples an MPU6050 3-axis accelerometer over I2C2, detects crashes (`|A| > 1.5g`), triggers a 5 s warning buzzer, and broadcasts emergency status (`0x010`).
- **Bootloader (`common/bootloader/`)**: Resides at `0x08000000` (16 KB), validates `BootMetadata_t` at `0x0800F800`, and jumps to the application at `0x08004000` (46 KB).

---

## System Architecture

```mermaid
graph LR
    subgraph EPS_Node ["EPS ECU (Node 1)"]
        SteerPot["Steering Pot (ADC Ch2)"] --> EPS_App["App_Eps"]
        GasPot["Throttle Pot (ADC Ch0)"] --> EPS_App
        BrakeBtn["Brake Switch (DIO PA4)"] --> EPS_App
        EPS_App --> Servo["Steering Servo (TIM3_CH1)"]
    end

    subgraph ABS_Node ["ABS ECU (Node 2)"]
        Enc["Wheel Encoders (EXTI PA4/PA5)"] --> ABS_App["App_Abs"]
        ABS_App --> Motor["H-Bridge 4x PWM (TIM3_CH1..4)"]
    end

    subgraph Airbag_Node ["Airbag ECU (Node 3)"]
        MPU["MPU6050 (I2C2)"] --> Air_App["App_Airbag"]
        Air_App --> Buzzer["Warning Buzzer (TIM2_CH1)"]
    end

    CAN_BUS(("High-Speed CAN Bus<br/>500 kbps"))

    EPS_Node <==>|"TX: 0x100, 0x211<br/>RX: 0x010"| CAN_BUS
    ABS_Node <==>|"TX: 0x101, 0x212<br/>RX: 0x100, 0x010"| CAN_BUS
    Airbag_Node <==>|"TX: 0x010, 0x213"| CAN_BUS
```

---

## Layered Software Architecture (Lightweight AUTOSAR)

Dependencies flow strictly downward from Application to Hardware:

```mermaid
flowchart TB
    APP["<b>Application Layer</b><br/>App_Eps.c / App_Abs.c / App_Airbag.c"]
    RTE["<b>Node-Specific RTE & Config</b><br/>Rte_Eps.c / Rte_Abs.c / Rte_Airbag.c + Com_Cfg_*.c"]
    BSW["<b>BSW & System Services (common/)</b><br/>EcuM, Com, CanIf, Diagnostic + SchM, Det"]
    MCAL["<b>MCAL (common/mcal/)</b><br/>Can_Drv, Gpt, Pwm, Adc, Dio, I2c, Mpu6050"]
    HAL["<b>STM32F1xx HAL (CubeMX) & Hardware</b><br/>bxCAN, TIM, ADC+DMA, I2C, GPIO"]

    APP --> RTE --> BSW --> MCAL --> HAL
```

### Runtime & Fail-Safe Sequence

```mermaid
sequenceDiagram
    participant Boot as Bootloader (0x08000000)
    participant SchM as SchM Scheduler
    participant EPS as EPS (Node 1)
    participant ABS as ABS (Node 2)
    participant Air as Airbag (Node 3)

    Boot->>EPS: JumpToApplication (0x08004000)
    Boot->>ABS: JumpToApplication (0x08004000)
    Boot->>Air: JumpToApplication (0x08004000)

    loop Cooperative Super-Loop (SchM_MainFunction)
        Note over SchM: CanIf (0 ms), Com (10 ms), App (10-15 ms), Diag (100 ms)
        EPS->>ABS: 0x100 [throttle_adc, brake%, dir, seq] (50 ms / 500 ms)
        ABS-->>EPS: 0x101 [wheel1_cmps, wheel2_cmps, state, seq] (500 ms)
        Air-->>EPS: 0x010 [deploy=0, seq] (500 ms heartbeat)
    end

    Note over Air: Impact detected (|A| > 1.5g)
    Air->>EPS: 0x010 [deploy=1, seq] (every 100 ms)
    Air->>ABS: 0x010 [deploy=1, seq] (every 100 ms)
    EPS->>EPS: Stop Servo PWM + Force Throttle=0, Brake=100%
    ABS->>ABS: Motor_Stop() + Enter BRAKE state
```

---

## CAN Bus Matrix (500 kbps, Standard ID)

| CAN ID | Producer → Consumer | DLC | Period | Payload |
| :--- | :--- | :---: | :--- | :--- |
| `0x010` | Airbag → EPS, ABS | 2 | 500 ms (safe) / 100 ms (crash) | `deploy` (`0`=Safe, `1`=Crash), `Seq` |
| `0x100` | EPS → ABS | 5 | 50 ms (active) / 500 ms (idle) | `throttle_adc` (12-bit), `brake_percent`, `dir`, `Seq` |
| `0x101` | ABS → Bus | 4 | 500 ms | `wheel1_cmps`, `wheel2_cmps`, `motor_state`, `Seq` |
| `0x211` / `0x212` / `0x213` | EPS / ABS / Airbag → Bus | 8 | 100 ms | `CAN_ESR` Diag: `LEC`, `TEC`, `REC`, `EWGF`, `EPVF`, `BOFF` |

## Flash Memory Map

| Address Range | Size | Region |
| :--- | :--- | :--- |
| `0x08000000` – `0x08003FFF` | 16 KB | Custom Bootloader (`common/bootloader/`) |
| `0x08004000` – `0x0800F7FF` | 46 KB | ECU Application (`EPS`, `ABS`, or `Airbag`) |
| `0x0800F800` – `0x0800FFFF` | 2 KB | `BootMetadata_t` (`AppValidFlag`, `CRC32`, `Size`, `NodeId`) |

---

## Build & Flash Tutorial

### Prerequisites
- **CMake** (>= 3.22) & **Ninja**
- **GNU Arm Embedded Toolchain** (`arm-none-eabi-gcc`, `arm-none-eabi-objcopy`)
- **STM32CubeProgrammer** (`STM32_Programmer_CLI.exe`, required for `flash_node.ps1`)

> On Windows, installing **STM32CubeCLT** provides CMake, Ninja, `arm-none-eabi-gcc`, and `STM32_Programmer_CLI` in one bundle.

### 1. Build Firmware

Each target (`common/bootloader`, `EPS`, `ABS`, `Airbag`) has its own `CMakePresets.json` with `Debug` and `Release` presets.

**Build Bootloader:**
```powershell
cd common/bootloader
cmake --preset Debug
cmake --build --preset Debug
```

**Build an ECU Node (`EPS`, `ABS`, or `Airbag`):**
```powershell
cd EPS   # or ABS / Airbag
cmake --preset Debug
cmake --build --preset Debug
```

The build outputs `.elf` (and `.bin` when converted) under `<Node>/build/Debug/`.

### 2. Flash to STM32F103C8Tx

Use [flash_node.ps1](flash_node.ps1) from the repository root. It automatically converts `.elf` to `.bin` if needed, flashes the Bootloader at `0x08000000` and the Application at `0x08004000`, and tries **ST-Link (SWD)** first before falling back to **UART COM ports** (`BOOT0 = 1`).

```powershell
# Flash Bootloader + EPS application
.\flash_node.ps1 -Node EPS

# Flash Bootloader + ABS application
.\flash_node.ps1 -Node ABS

# Flash Bootloader + Airbag application
.\flash_node.ps1 -Node Airbag

# Flash Bootloader only
.\flash_node.ps1 -Node Bootloader
```

### 3. Hardware Wiring Notes
- Connect `CAN_H` and `CAN_L` across all 3 transceivers (SN65HVD230 / TJA1050) using twisted-pair wire with **120 Ω** termination resistors at both ends of the bus.
- Ensure a common `GND` reference between all 3 STM32 boards and the motor/servo power supply.

---

## Verification & Host Testing

Host-based C unit and fail-safe tests live under `tests/` (with HAL/MCAL mocks in `tests/mocks/`) and run automatically via GitHub Actions (`.github/workflows/ci.yml`).

| Test Suite | Target Modules | Verified Scenarios |
| :--- | :--- | :--- |
| [test_bsw_crc.c](tests/test_bsw_crc.c) | `Com.c`, `CanIf.c`, `crc32.c` | TX Sequence Counter increment, 300 ms RX timeout callback, `CanIf` SPSC ring buffer overflow (`16th` frame), Bootloader IEEE 802.3 CRC32 & 1-bit corruption check |
| [test_abs_failsafe.c](tests/test_abs_failsafe.c) | `App_Abs.c`, `Rte_Abs.c`, `Com_Cfg_Abs.c` | 300 ms CAN `0x100` timeout cuts all 4 motor PWM channels, Airbag `0x010[1]` crash forces `Motor_Stop()`, 50 Hz ABS stutter braking (`brake > 30%`, speed `> 10 cm/s`) |
| [test_eps_failsafe.c](tests/test_eps_failsafe.c) | `App_Eps.c`, `Rte_Eps.c`, `Com_Cfg_Eps.c` | Normal `0x100` TX encoding, Airbag `0x010[1]` crash disables Servo PWM and forces `throttle = 0`, `brake = 100%` |
| [test_airbag_failsafe.c](tests/test_airbag_failsafe.c) | `App_Airbag.c`, `Rte_Airbag.c`, `Com_Cfg_Airbag.c` | Normal `1.0g` safe `0x010[0]` heartbeat, `> 1.5g` impact activates buzzer (`5000 ms`) and broadcasts `0x010[1]` every `100 ms` |

Run locally on Linux / WSL / MSYS2 with `gcc`:
```bash
bash tests/run_tests.sh
```

