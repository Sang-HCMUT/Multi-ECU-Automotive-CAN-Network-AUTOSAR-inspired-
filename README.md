# Automotive Multi-ECU STM32 (Lightweight AUTOSAR over CAN Bus)

Repo này chứa mã nguồn firmware C11 bare-metal cho **3 ECU trên mạng High-Speed CAN (500 kbps)** sử dụng vi điều khiển **STM32F103C8Tx**, xây dựng theo kiến trúc **Lightweight AUTOSAR** và đi kèm **Bootloader** (`0x08000000` → App `0x08004000`):

- **EPS** ([EPS/](file:///e:/DATN/ecu_stm32/EPS/Core/Src/App_Eps.c) — `NODE_ID = 1`): Đọc vô lăng & bàn đạp ga (ADC DMA) và phanh (DIO), điều khiển Servo trợ lực lái (EMA + Hysteresis + Slew Rate), chế độ Idle 3 giây, phát lệnh điều khiển `0x100` (50 ms active / 500 ms idle).
- **ABS** ([ABS/](file:///e:/DATN/ecu_stm32/ABS/Core/Src/App_Abs.c) — `NODE_ID = 2`): Đo tốc độ 2 bánh xe (EXTI Encoder `PA4`/`PA5`), điều khiển 4 kênh PWM cầu H với Soft-start, chống bó cứng phanh (ABS stutter 50 Hz), bảo vệ CAN Timeout 300 ms & Motor Stall Fault, phát tốc độ `0x101` (500 ms).
- **Airbag** ([Airbag/](file:///e:/DATN/ecu_stm32/Airbag/Core/Src/App_Airbag.c) — `NODE_ID = 3`): Đọc cảm biến gia tốc 3 trục MPU6050 qua I2C, phát hiện va chạm (`> 1.5g`), kích hoạt còi cảnh báo 5 giây và broadcast trạng thái `0x010` (500 ms safe / 100 ms crash).

## Kiến trúc Phân lớp (Unidirectional Layered AUTOSAR)

Luồng phụ thuộc 1 chiều từ trên xuống dưới:

```text
Application (App_Eps.c / App_Abs.c / App_Airbag.c)
   │
   ▼
Node-Specific RTE (EPS|ABS|Airbag/Core/Src/Rte_*.c) + Com_Cfg_*.c
   │  (Signal APIs; đăng ký callback RX/Timeout xuống Com)
   ▼
BSW ECU-Agnostic (common/bsw/: EcuM, Com, CanIf, Diagnostic) + Services (SchM, Det)
   │  (SPSC Ring Buffer, PDU Seq Counter, Timeout, CAN_ESR Diag, SchM Scheduler)
   ▼
MCAL (common/mcal/: Can_Drv, Gpt, Pwm, Adc, Dio, I2c, Mpu6050)
   │
   ▼
STM32F1xx HAL (CubeMX) & Hardware
```

- **`common/`**: Hoàn toàn độc lập với từng ECU cụ thể.
- **Lập lịch tập trung (`SchM`)**: `main.c` của cả 3 ECU chỉ gọi `SchM_MainFunction()` để điều phối `CanIf_MainFunction` (mỗi vòng), `Com_MainFunction` (10 ms), `App_*_MainFunction` (10 ms EPS/ABS, 15 ms Airbag) và `Diagnostic_MainFunction` (100 ms).
- **Bootloader & Flash Layout**:
  - Bootloader tại [common/bootloader/](file:///e:/DATN/ecu_stm32/common/bootloader/Core/Src/main.c) (`0x08000000`, 16 KB) kiểm tra `BootMetadata_t` (`0x0800F800`, 2 KB) rồi nhảy sang Application tại `0x08004000` (46 KB).
  - Nạp firmware trực tiếp qua ST-Link SWD hoặc UART bằng script [flash_node.ps1](file:///e:/DATN/ecu_stm32/flash_node.ps1).

## Ma trận CAN Bus (500 kbps, Standard ID)

| CAN ID | Node phát → Node nhận | DLC | Chu kỳ | Nội dung |
| :--- | :--- | :---: | :--- | :--- |
| `0x010` | Airbag → EPS, ABS | 2 | 500 ms / 100 ms | `deploy` (`0`=Safe, `1`=Crash) + `Seq` |
| `0x100` | EPS → ABS | 5 | 50 ms / 500 ms | `throttle_adc` (12-bit), `brake_percent`, `dir` + `Seq` |
| `0x101` | ABS → Bus | 4 | 500 ms | `wheel1_cmps`, `wheel2_cmps`, `motor_state` + `Seq` |
| `0x211` / `0x212` / `0x213` | EPS / ABS / Airbag → Bus | 8 | 100 ms | Diagnostic (`LEC`, `TEC`, `REC`, `EWGF`, `EPVF`, `BOFF`) |

## Tài liệu chi tiết
- [Kiến trúc & Luồng hoạt động 3 ECU](file:///e:/DATN/ecu_stm32/docs/ecu_architecture_flows.md)
- [Kiến trúc STM32 Lightweight AUTOSAR](file:///e:/DATN/ecu_stm32/docs/STM32_Lightweight_AUTOSAR.md)
- [Danh sách Vật tư (BOM)](file:///e:/DATN/ecu_stm32/docs/BOM_Hardware_List.md)
- [Sơ đồ Bố trí Sa bàn](file:///e:/DATN/ecu_stm32/docs/diorama_physical_layout.md)
