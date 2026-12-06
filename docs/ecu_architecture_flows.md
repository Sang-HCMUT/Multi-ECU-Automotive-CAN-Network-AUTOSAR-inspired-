# Kiến trúc và Luồng dữ liệu Hệ thống (3-ECU CAN Network)

Tài liệu này đặc tả kiến trúc và luồng hoạt động (Data Flow) từ phần cứng đến phần mềm cho mạng **3 ECU STM32F103C8Tx** giao tiếp trực tiếp với nhau qua **High-Speed CAN Bus (500 kbps)**. Hệ thống không sử dụng Gateway/OTA ngoài mà tập trung vào tương tác thời gian thực giữa 3 ECU và Bootloader nội bộ.

---

## 1. Sơ đồ Kiến trúc Tổng quát (3-ECU CAN Bus)

```mermaid
graph LR
    subgraph EPS_Node ["EPS ECU (Node 1)"]
        SteerPot["Biến trở Vô lăng (ADC Ch2)"] --> EPS_App["App_Eps"]
        GasPot["Biến trở Ga (ADC Ch0)"] --> EPS_App
        BrakeBtn["Công tắc Phanh (DIO PA4)"] --> EPS_App
        EPS_App --> Servo["Servo Trợ lực lái (TIM3_CH1)"]
    end

    subgraph ABS_Node ["ABS ECU (Node 2)"]
        Enc["Encoder 2 Bánh (EXTI PA4/PA5)"] --> ABS_App["App_Abs"]
        ABS_App --> Motor["Cầu H 4 kênh PWM (TIM3_CH1..4)"]
    end

    subgraph Airbag_Node ["Airbag ECU (Node 3)"]
        MPU["MPU6050 (I2C2)"] --> Air_App["App_Airbag"]
        Air_App --> Buzzer["Còi cảnh báo (TIM2_CH1)"]
    end

    CAN_BUS(("High-Speed CAN Bus<br/>500 kbps"))

    EPS_Node <==>|"TX: 0x100, 0x211<br/>RX: 0x010"| CAN_BUS
    ABS_Node <==>|"TX: 0x101, 0x212<br/>RX: 0x100, 0x010"| CAN_BUS
    Airbag_Node <==>|"TX: 0x010, 0x213"| CAN_BUS
```

---

## 2. Giao thức & Ma trận Bản tin CAN (500 kbps, Standard ID)

Cấu hình vật lý bxCAN trên cả 3 node: **500 kbps** (`APB1 = 36 MHz`), nhận Standard ID qua `Can_Drv_Init()` và đẩy vào SPSC Ring Buffer (16 phần tử) ở `CanIf`.

| CAN ID | Node gửi | Node nhận | DLC | Chu kỳ | Cấu trúc Payload |
| :--- | :--- | :--- | :---: | :--- | :--- |
| **`0x010`** | Airbag | EPS, ABS | 2 | 500 ms (Safe)<br/>100 ms (Crash) | `Byte 0`: `deploy` (`0`=An toàn, `1`=Va chạm)<br/>`Byte 1`: `Seq Counter` |
| **`0x100`** | EPS | ABS | 5 | 50 ms (Active)<br/>500 ms (Idle) | `Byte 0..1`: `throttle_adc` (12-bit, LSB first)<br/>`Byte 2`: `brake_percent` (`0..100%`)<br/>`Byte 3`: `dir` (`0`=Tiến)<br/>`Byte 4`: `Seq Counter` |
| **`0x101`** | ABS | Bus | 4 | 500 ms | `Byte 0`: `wheel1_speed_cmps` (`0..255 cm/s`)<br/>`Byte 1`: `wheel2_speed_cmps` (`0..255 cm/s`)<br/>`Byte 2`: `motor_state` (`0`=STOP, `1`=FWD, `2`=REV, `3`=BRAKE, `4`=FAULT)<br/>`Byte 3`: `Seq Counter` |
| **`0x211`** | EPS | Bus | 8 | 100 ms | Diagnostic `CAN_ESR`: `[LEC, TEC, REC, EWGF, EPVF, BOFF, err_state, 1]` |
| **`0x212`** | ABS | Bus | 8 | 100 ms | Diagnostic `CAN_ESR`: `[LEC, TEC, REC, EWGF, EPVF, BOFF, err_state, 1]` |
| **`0x213`** | Airbag | Bus | 8 | 100 ms | Diagnostic `CAN_ESR`: `[LEC, TEC, REC, EWGF, EPVF, BOFF, err_state, 1]` |

> [!NOTE]
> `Com` tự động gắn `Seq Counter` ở byte cuối cùng của mỗi PDU TX (`append_seq = true`) và kiểm tra thứ tự `Seq Counter` ở phía RX (`check_seq = true`) để đếm số frame bị mất.

---

## 3. Luồng xử lý Chi tiết từng ECU

### 3.1. Node EPS (`NODE_ID = 1`, chu kỳ `App_Eps_MainFunction`: 10 ms)
- **Đọc cảm biến qua RTE/MCAL**: Vô lăng (`Adc_ReadChannel(2)`), Ga (`Adc_ReadChannel(0)`), Phanh (`Dio_ReadChannel(DIO_CH_BRAKE_BTN)`).
- **Quản lý Idle (3 giây)**: Nếu vô lăng và phanh thay đổi không vượt `ADC_NOISE_THRESHOLD (20)` trong `3000 ms`, chuyển sang Idle, gọi `Pwm_DeInit(PWM_CH_EPS_SERVO)` để ngắt xung Servo và giảm tần suất phát `0x100` xuống `500 ms`.
- **Điều khiển Servo (20 ms)**: Lọc EMA (`0.15 * raw + 0.85 * smoothed`), map sang xung `1000..2000 µs`, áp dụng deadband `±5 µs` và slew rate `±30 µs / 20 ms`.
- **Phản ứng khi có va chạm (`0x010[0] != 0`)**: Ngắt PWM Servo (`Pwm_DeInit`) và cưỡng ép phát `0x100` với `throttle = 0`, `brake_percent = 100%`.

### 3.2. Node ABS (`NODE_ID = 2`, chu kỳ `App_Abs_MainFunction`: 10 ms)
- **Đo tốc độ bánh xe (50 ms)**: Đếm xung Encoder qua EXTI (`PA4`, `PA5`), lấy snapshot nguyên tử (`__disable_irq()` / `__enable_irq()`) và tính vận tốc theo `dt_ms` thực tế (`COUNTS_PER_WHEEL_REV = 937.2`, đường kính bánh `65 mm`).
- **Bảo vệ an toàn**:
  - **CAN Timeout (`300 ms`)**: Nếu quá `300 ms` không nhận được `0x100` (hoặc `Rte_OnComTimeout` kích hoạt), lập tức `Motor_Stop()`, reset `soft_start_duty = 0` và chuyển `motor_state = 4 (FAULT)`. Tự phục hồi khi `0x100` hợp lệ trở lại.
  - **Motor Stall Monitor (`100 ms`)**: Nếu đang chạy tiến/lùi với `adc_val > 100` nhưng cả 2 bánh `<= 2 cm/s` liên tiếp 5 lần (`500 ms`) → khóa `motor_state = 4 (FAULT)`.
- **Điều khiển Động cơ & ABS**:
  - Nếu `Rte_Get_EmergencyState() != 0` (từ Airbag `0x010`): `Motor_Stop()`, giữ `motor_state = 3 (BRAKE)`.
  - Nếu `brake_percent > 30%`: xuất PWM hãm 30%; nếu tốc độ trung bình `> 10 cm/s`, kích hoạt **ABS stutter 50 Hz** (nhấp nhả 50 ms / chu kỳ 100 ms).
  - Ngược lại: map `adc_val` sang dải `50%..80%` PWM kết hợp `soft_start_duty` tăng dần.

### 3.3. Node Airbag (`NODE_ID = 3`, chu kỳ `App_Airbag_MainFunction`: 15 ms)
- **Đọc cảm biến**: Lấy `Ax, Ay, Az` (đơn vị `g`) từ MPU6050 qua I2C2 (`Mpu6050_ReadAccel`).
- **Phát hiện va chạm**: Tính độ lớn vector gia tốc $A = \sqrt{A_x^2 + A_y^2 + A_z^2}$. Nếu $A > 1.5\text{g}$:
  - Khóa cờ `is_crashed = 1`, bật còi cảnh báo (TIM2_CH1 active-low `CCR = 0`) trong `5000 ms`, sau đó tắt còi (`CCR = 65535`).
  - Phát `0x010 [1]` mỗi `100 ms` để giữ EPS và ABS ở trạng thái dừng khẩn cấp.
- **Trạng thái bình thường**: Phát heartbeat `0x010 [0]` mỗi `500 ms`.

---

## 4. Kiến trúc Bootloader & Vòng đời Khởi động

Hệ thống giữ lại **Custom CAN Bootloader** tại [common/bootloader/](file:///e:/DATN/ecu_stm32/common/bootloader/Core/Src/main.c) để phân vùng Flash chuẩn và hỗ trợ nạp ứng dụng tại địa chỉ offset:

```text
0x08000000 - 0x08003FFF (16 KB) : Bootloader (chờ 2000 ms khi boot)
0x08004000 - 0x0800F7FF (46 KB) : Application (EPS / ABS / Airbag)
0x0800F800 - 0x0800FFFF ( 2 KB) : BootMetadata_t (ValidFlag, CRC32, Size, NodeId)
```

1. Khi cấp nguồn, Bootloader khởi động, kiểm tra `BootMetadata_t` và chờ `2000 ms`.
2. Hết thời gian chờ, Bootloader de-init ngoại vi và gọi `JumpToApplication()` nhảy sang `0x08004000`.
3. Application khởi tạo `HAL` → `EcuM_Init()` → `Rte_Init()` → `App_*_Init()` → `SchM_AddTask(App_*_MainFunction, ...)` và chạy vòng lặp vô tận `SchM_MainFunction()`.
