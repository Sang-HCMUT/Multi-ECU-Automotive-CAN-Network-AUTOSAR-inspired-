# Sơ đồ Bố trí Sa bàn Thực tế (Physical Layout Map)

Sơ đồ dưới đây ánh xạ cấu trúc phần cứng của **3 ECU STM32** trên sa bàn thực tế, giao tiếp trực tiếp qua mạng **High-Speed CAN Bus (500 kbps)**.

## Sơ đồ Bố trí 3 ECU trên Sa bàn

```mermaid
graph TD
    subgraph DIORAMA ["MẶT TRÊN SA BÀN (3 ECU STM32)"]
        direction TB

        subgraph ZONE_LEFT ["Vùng Hệ thống Lái (EPS - Node 1)"]
            EPS_ECU["⚙️ EPS ECU (STM32F103)"]
            VOLANG(("Biến trở Vô lăng (PA2)"))
            GA(("Biến trở Ga (PA0)"))
            PHANH(("Nút nhấn Phanh (PA4)"))
            SERVO(("Servo Lái (TIM3_CH1)"))
        end

        subgraph ZONE_RIGHT ["Vùng Truyền động & Phanh (ABS - Node 2)"]
            ABS_ECU["🛑 ABS ECU (STM32F103)"]
            ENCODER(("Encoder 2 Bánh (PA4/PA5)"))
            MOTOR(("Cầu H + 2 Motor DC (TIM3)"))
        end

        subgraph ZONE_SAFETY ["Vùng An toàn (Airbag - Node 3)"]
            AIRBAG_ECU["🎈 Airbag ECU (STM32F103)"]
            MPU(("MPU6050 (I2C2)"))
            BUZZER(("Còi Cảnh báo (TIM2_CH1)"))
        end
    end

    CAN_BUS(("CAN Bus 500 kbps<br/>(Twisted Pair + 120Ω)"))
    EPS_ECU <==>|"0x100 / 0x010"| CAN_BUS
    ABS_ECU <==>|"0x100 / 0x101 / 0x010"| CAN_BUS
    AIRBAG_ECU <==>|"0x010"| CAN_BUS

    subgraph UNDERGROUND ["NGUỒN CẤP (MẶT DƯỚI)"]
        direction LR
        PSU["🔌 Nguồn 12V - 5A"]
        BUCK["⚡ Buck 5V (Logic 3 STM32)"]
        BATTERY["🔋 Pin 18650 / Nguồn Động lực"]
    end
```

## Kết nối Nạp & Debug
- Mỗi ECU có cổng **SWD (ST-Link)** và **USART1** riêng, hỗ trợ nạp cả Bootloader (`0x08000000`) và Application (`0x08004000`) bằng script [flash_node.ps1](file:///e:/DATN/ecu_stm32/flash_node.ps1).
