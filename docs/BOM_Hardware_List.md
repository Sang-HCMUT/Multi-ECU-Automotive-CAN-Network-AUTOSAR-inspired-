# Danh sách Vật tư & Phần cứng (Bill of Materials - BOM)

Tài liệu này tổng hợp các linh kiện và vật tư phần cứng cho mô hình sa bàn **3 ECU STM32 giao tiếp qua mạng High-Speed CAN Bus (500 kbps)**.

## 1. Hệ thống Cấp nguồn & Phân phối (Power Supply)
- **Nguồn cấp chính:** Nguồn Tổ Ong 12V - 5A (60W) hoặc Adapter 12V.
- **Nguồn động lực (Motor / Servo):** Pin 18650 1S (3.7V - 4.2V) hoặc nguồn Buck riêng, tách biệt với mạch Logic.
- **Mạch hạ áp (Buck Converter):** Module LM2596 / XL4015 hạ từ 12V xuống 5V cấp cho 3 board STM32.
- **Đồng bộ mass:** Nối chung cực Âm (`GND`) giữa nguồn động lực và nguồn Logic 3 ECU.

## 2. Các Nút mạng Điều khiển (3 ECU Nodes)
- **Vi điều khiển chính:** 03 board **STM32F103C8T6** (Bluepill) đóng vai trò 3 ECU độc lập:
  1. **EPS (`NODE_ID = 1`)**: Trợ lực lái & đầu vào người lái.
  2. **ABS (`NODE_ID = 2`)**: Truyền động & chống bó cứng phanh.
  3. **Airbag (`NODE_ID = 3`)**: Cảm biến va chạm & cảnh báo khẩn cấp.
- **Bộ thu phát CAN (Transceiver):** 03 Module **SN65HVD230** (3.3V) hoặc MCP2551/TJA1050.
- **Cáp mạng CAN:** Dây xoắn đôi (Twisted Pair) nối `CAN_H` – `CAN_L`, kèm điện trở đầu cuối **120 Ω** ở 2 đầu bus.

## 3. Ngoại vi & Cơ cấu chấp hành (Sensors & Actuators)
- **Node EPS (`NODE_ID = 1`)**:
  - 02 Biến trở (Potentiometer) giả lập góc **Vô lăng** (`PA2`) và bàn đạp **Ga** (`PA0`).
  - 01 Nút nhấn (Push Button) giả lập bàn đạp **Phanh** (`PA4`).
  - 01 Động cơ **RC Servo SG90** (`TIM3_CH1`) mô phỏng trợ lực lái.
- **Node ABS (`NODE_ID = 2`)**:
  - 02 Động cơ DC giảm tốc kèm **Encoder** đọc qua ngắt ngoài (`PA4`, `PA5`).
  - 01 Mạch cầu H 4 kênh PWM (`TIM3_CH1..4`) điều khiển 2 bánh xe.
- **Node Airbag (`NODE_ID = 3`)**:
  - 01 Module gia tốc **MPU6050** giao tiếp **I2C2** (`0x68`).
  - 01 Còi chíp **Buzzer** điều khiển qua PWM (`TIM2_CH1`, active-low).
