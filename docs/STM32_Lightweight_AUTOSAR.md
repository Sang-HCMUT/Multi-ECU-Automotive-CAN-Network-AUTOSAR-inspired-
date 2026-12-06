# STM32 Lightweight AUTOSAR Architecture

Tài liệu này mô tả cấu trúc phần mềm được áp dụng cho các node ECU dựa trên vi điều khiển STM32 (ABS, Airbag, v.v.). Kiến trúc được thiết kế theo hướng AUTOSAR phân lớp thu gọn.

## Triết lý Đồ án & Giá trị học thuật cốt lõi (Core Philosophy)

Đồ án này không tập trung vào việc sử dụng các công cụ sinh code (Code Generation Tools) đắt đỏ để tạo ra một hệ thống hoành tráng bề ngoài. Thay vào đó, mục tiêu tối thượng của phần thiết kế phần mềm ECU là **"Hiểu sâu, Code thật, và Nắm bắt tư duy hệ thống"**. 

Thông qua việc tự tay lập trình kiến trúc **Lightweight AUTOSAR**, chúng ta đạt được những giá trị cốt lõi sau:
1. **Thấu hiểu bản chất Middleware:** Nắm rõ cách dòng dữ liệu đi từ phần cứng (ADC/I2C) -> MCAL -> RTE -> App, và từ App -> RTE -> COM -> CanIf -> Can_Drv -> Mạng CAN.
2. **Giải mã câu hỏi "Tại sao Công nghiệp lại dùng AUTOSAR?":** Trực tiếp trải nghiệm sức mạnh của việc **cách ly phần cứng (Hardware Abstraction)**. Thấy được rằng nhờ có RTE và MCAL, code thuật toán (Application) có thể tái sử dụng 100% dù sau này dự án có đổi từ chip STM32 sang NXP hay Infineon.
3. **Kỹ năng thực chiến cho kỹ sư Automotive:** Mài giũa kỹ năng lập trình C chuẩn nhúng, thiết kế phần mềm phân lớp (Layered Architecture), định tuyến tín hiệu (Signal Routing), và quản lý bản tin (PDU). Đây là bệ phóng hoàn hảo để gia nhập các tập đoàn công nghệ ô tô thực tế (như Bosch, VinFast, FPT Automotive).

---

## Cấu trúc thư mục `common/`

Mọi ECU trong mạng đều sử dụng chung một khối lõi (Core) nằm ở thư mục `common/`. Khối lõi này bao gồm các tầng MCAL, BSW và RTE. Các ứng dụng (Application Layer) của từng ECU sẽ giao tiếp thông qua khối lõi này.

### Sơ đồ Kiến trúc Phân lớp (Mô phỏng theo chuẩn AUTOSAR Official)
Sơ đồ dưới đây được vẽ lại theo cấu trúc khối xếp chồng (Stack) của tài liệu AUTOSAR chính thống, minh họa chính xác cách hệ thống Lightweight của chúng ta ánh xạ vào tiêu chuẩn công nghiệp. Đặc biệt chú ý khối **Complex Drivers** nằm dọc bên phải đâm xuyên qua các tầng để tối ưu thời gian thực.

<table style="width: 100%; text-align: center; font-family: sans-serif; font-weight: bold; border-collapse: separate; border-spacing: 4px;">
  <!-- Application Layer -->
  <tr>
    <td style="vertical-align: middle; writing-mode: vertical-rl; transform: rotate(180deg); border: none; width: 40px; color: #333;">SW<br/>Components</td>
    <td colspan="3" style="background-color: #555555; color: white; padding: 15px; border-radius: 4px; border: 1px solid #333;">
      Application Layer<br/>
      <span style="font-weight: normal; font-size: 0.9em; display: inline-block; margin-top: 5px;"><em>(Chứa thuật toán logic điều khiển cốt lõi của xe)</em><br/>App_Eps.c, App_Abs.c, App_Airbag.c</span>
    </td>
    <td style="border: none; width: 130px;"></td>
  </tr>
  
  <!-- RTE -->
  <tr>
    <td style="border: none;"></td>
    <td colspan="3" style="background-color: #ff6600; color: white; padding: 10px; border-radius: 4px; border: 1px solid #cc5200;">
      AUTOSAR Runtime Environment (RTE)<br/>
      <span style="font-weight: normal; font-size: 0.9em; display: inline-block; margin-top: 5px;"><em>(Phễu ảo hóa định tuyến dữ liệu, cô lập App khỏi phần cứng bên dưới)</em><br/>Rte.c, Rte.h</span>
    </td>
    <td style="vertical-align: bottom; border: none; font-size: 1.1em; color: #000; text-align: left; padding-left: 10px;">BSW-Layers</td>
  </tr>
  
  <!-- BSW & Complex Drivers -->
  <tr>
    <td rowspan="2" style="vertical-align: middle; border: none; color: #333; white-space: nowrap; width: 60px; text-align: right;">
      <span style="display: inline-block; writing-mode: vertical-rl; transform: rotate(180deg); vertical-align: middle;">Basic<br/>Software</span>
      <span style="display: inline-block; transform: scale(1, 6); font-size: 24px; font-weight: 100; vertical-align: middle; margin-left: 5px;">{</span>
    </td>
    <td style="background-color: #9999ff; color: black; padding: 20px 10px; border-radius: 4px; border: 1px solid #7a7acc; width: 28%;">
      System Services<br/>
      <span style="font-weight: normal; font-size: 0.9em; display: inline-block; margin-top: 5px;"><em>(Quản lý vòng đời khởi động EcuM<br/>và thu thập lỗi Diagnostic)</em><br/>EcuM.c, Diagnostic.c</span>
    </td>
    <td style="background-color: #9999ff; color: black; padding: 20px 10px; border-radius: 4px; border: 1px solid #7a7acc; width: 28%;">
      Communication Services<br/>
      <span style="font-weight: normal; font-size: 0.9em; display: inline-block; margin-top: 5px;"><em>(Đóng gói Signal thành PDU,<br/>kiểm tra Timeout & định tuyến mạng)</em><br/>Com.c, CanIf.c</span>
    </td>
    <td rowspan="2" style="background-color: #00cc99; color: black; padding: 20px 10px; border-radius: 4px; border: 1px solid #00a37a; vertical-align: middle; width: 24%;">
      Complex Drivers<br/>
      <span style="font-weight: normal; font-size: 0.9em; display: inline-block; margin-top: 5px;">
        <em>(Bypass RTE & BSW để đọc<br/>cảm biến và băm xung Motor<br/>với độ trễ siêu nhỏ)</em><br/><br/>
        Adc.c (Analog)<br/>
        Pwm.c (Motor)<br/>
        I2c.c (MPU)
      </span>
    </td>
    <td style="background-color: #9999ff; color: black; padding: 10px; border-radius: 4px; border: 1px solid #7a7acc; vertical-align: middle;">Services</td>
  </tr>
  
  <!-- MCAL -->
  <tr>
    <td colspan="2" style="background-color: #ff6666; color: black; padding: 20px 10px; border-radius: 4px; border: 1px solid #cc5252;">
      Microcontroller Drivers (MCAL)<br/>
      <span style="font-weight: normal; font-size: 0.9em; display: inline-block; margin-top: 5px;"><em>(Cung cấp API độc lập phần cứng như Can_Write, Gpt_StartTimer)</em><br/>Can_Drv.c, Gpt.c</span>
    </td>
    <td style="background-color: #ff6666; color: black; padding: 10px; border-radius: 4px; border: 1px solid #cc5252; vertical-align: middle;">Microcontroller<br/>Abstraction</td>
  </tr>
  
  <!-- Microcontroller -->
  <tr>
    <td style="vertical-align: middle; writing-mode: vertical-rl; transform: rotate(180deg); border: none; color: #333;">ECU<br/>Resources</td>
    <td colspan="3" style="background-color: #000000; color: white; padding: 15px; border-radius: 4px; border: 1px solid #000;">
      Microcontroller (Hardware & HAL)<br/>
      <span style="font-weight: normal; font-size: 0.9em; display: inline-block; margin-top: 5px;"><em>(Chứa lõi Silicon STM32 vật lý và thư viện HAL/CubeMX bắt ngắt)</em><br/>bxCAN, ADC, TIM & `stm32f1xx_hal.c`</span>
    </td>
    <td style="border: none;"></td>
  </tr>
</table>

### 0. Tầng Hardware Abstraction (STM32 HAL & CubeMX)
- **Mục tiêu:** Cung cấp lớp giao tiếp phần cứng mức thấp (Low-level Hardware Init) và xử lý ngắt (Interrupts).
- **Vai trò trong luồng hoạt động:**
  - **Khởi tạo cơ sở (Boot-up Phase):** Các hàm `MX_..._Init()` do CubeMX sinh ra (như `MX_GPIO_Init`, `MX_CAN_Init`) nằm ở tầng này. Chúng đóng vai trò bật điện, cấu hình xung nhịp và gán chức năng cho các chân vi điều khiển trước khi hệ thống AUTOSAR khởi động.
  - **Trợ thủ cho MCAL (Execution Phase):** Thay vì phải chọc trực tiếp vào từng thanh ghi phức tạp, tầng MCAL của chúng ta sẽ mượn các hàm của thư viện HAL (ví dụ: `HAL_CAN_AddTxMessage()`) để thực thi lệnh nhanh chóng và an toàn.
  - **Đón lõng ngắt (Interrupt Handling):** CubeMX sinh ra các hàm bắt ngắt phần cứng (nằm trong `stm32f1xx_it.c`). Khi có tín hiệu điện đi vào (VD: gói tin CAN), HAL sẽ bắt ngắt, xóa cờ, và gọi một hàm Callback. Tầng MCAL sẽ "đứng đợi" ở hàm Callback này để tóm lấy dữ liệu và đẩy lên BSW.
- **Sự cách ly:** Tầng Application ở trên cùng **TUYỆT ĐỐI KHÔNG BAO GIỜ** được phép gọi trực tiếp xuống thư viện HAL này.

### 1. Tầng MCAL (Microcontroller Abstraction Layer)
- Thư mục: `common/mcal/`
- **Mục tiêu:** Chứa các Driver giao tiếp trực tiếp với thanh ghi phần cứng (Registers) của STM32, giúp các tầng trên không phụ thuộc vào họ chip.
- **Thành phần chính:**
  - `Can_Drv`: Cấu hình bộ điều khiển bxCAN (baudrate, filters, ngắt Tx/Rx), cung cấp hàm đọc trạng thái thanh ghi `CAN_ESR` (TEC, REC, LEC) để phục vụ lớp Diagnostic.
  - `Gpio_Drv`: Điều khiển chân I/O.
  - `Timer_Drv`: Điều khiển PWM, ngắt định kỳ, Encoder mode.
  - `Adc_Drv`: Đọc ADC.

### 2. Tầng BSW (Basic Software)
- Thư mục: `common/bsw/`
- **Mục tiêu:** Cung cấp các dịch vụ hệ thống chung (truyền thông, chẩn đoán lỗi).
- **Thành phần chính:**
  - `CanIf (CAN Interface)`: Định tuyến các frame CAN từ phần cứng (MCAL) lên tầng trên (COM) và ngược lại.
  - `Com (Communication)`: Thực hiện đóng gói tín hiệu (Signal) thành dữ liệu PDU (Frame payload) và ngược lại. Lớp này tự động tính toán và kiểm tra **Sequence Counter**, phát hiện Timeout của các luồng tín hiệu (theo cơ chế CAN timeout detection).
  - `Diagnostic`: Định kỳ thu thập các thông số lỗi phần cứng từ `Can_Drv` (LEC, TEC, REC...) và đóng gói gửi lên CAN Bus (thông qua `Com`) dưới dạng các Frame 0x21x (Diagnostic Frame).

### 3. Tầng RTE (Runtime Environment)
- Thư mục: `common/rte/`
- **Mục tiêu:** Trừu tượng hóa việc truyền thông, cung cấp API giao diện cấp cao cho Application Layer.
- **Cơ chế:** Ứng dụng thay vì gọi trực tiếp `Com_Send()`, sẽ gọi `Rte_Write_<Signal>()`. RTE sẽ định tuyến tín hiệu này xuống COM. Khi nhận được dữ liệu, RTE sẽ lưu vào buffer để Application có thể gọi `Rte_Read_<Signal>()`.

### 4. Tầng Application (App Layer)
- Thư mục: Nằm trực tiếp trong `Core/Src/` của mỗi node (`EPS/Core/Src/App_Eps.c`, `ABS/Core/Src/App_Abs.c`, `Airbag/Core/Src/App_Airbag.c`).
- **Mục tiêu:** Thực hiện thuần túy logic tính toán và nghiệp vụ.
- **Ví dụ ABS ECU:**
  - Đọc lệnh điều khiển qua `Rte_Read_AbsCtrl()` và trạng thái khẩn cấp qua `Rte_Get_EmergencyState()`.
  - Đo tốc độ bánh xe qua EXTI Encoder và kiểm tra CAN Timeout (`300 ms`).
  - Xử lý thuật toán Soft-start, ABS stutter 50 Hz và điều khiển PWM cầu H qua MCAL `Pwm`.
  - Gửi tốc độ & trạng thái motor lên mạng CAN thông qua `Rte_Write_AbsSpeed()`.

## Quy trình làm việc (Code Execution Flow)

Để dễ hình dung, quá trình hoạt động của code được mô tả qua 2 sơ đồ dưới đây: Sơ đồ thuật toán (Flowchart) mô tả luồng chạy tổng quát dễ hiểu, và Sơ đồ tuần tự (Sequence Diagram) mô tả chi tiết sự tương tác giữa các tầng.

### 1. Sơ đồ Thuật toán Tổng quát (Flowchart)
Sơ đồ này chỉ ra các bước thực thi từ trên xuống dưới của hàm `main()`, cách nó đi vào vòng lặp vô tận và xử lý ngắt song song.

```mermaid
flowchart TD
    Start(["Cấp nguồn ECU"]) --> Init_HAL["Khởi tạo Phần cứng cơ sở\nHAL_Init, SystemClock, GPIO, CAN"]
    Init_HAL --> Init_EcuM["Khởi tạo Khối lõi AUTOSAR\nEcuM_Init đánh thức BSW, MCAL, RTE"]
    Init_EcuM --> Init_App["Khởi tạo Ứng dụng\nApp_Init"]
    
    Init_App --> Loop_Start(["Vòng lặp chính"])
    
    Loop_Start --> Read_Sensors["1. Đọc dữ liệu Cảm biến\n(Qua MCAL hoặc RTE)"]
    
    Read_Sensors --> Compute["2. Tính toán Thuật toán Logic\n(Lọc nhiễu, PID, Trạng thái)"]
    
    Compute --> Actuate["3. Ra lệnh Cơ cấu chấp hành\n(Qua MCAL xuất PWM chạy Motor)"]
    
    Actuate --> Send_CAN["4. Gửi báo cáo lên mạng CAN\n(Qua RTE -> COM -> CAN)"]
    
    Send_CAN --> Delay["5. Chờ chu kỳ tiếp theo\n(VD: Chạy lặp mỗi 10ms)"]
    
    Delay --> Loop_Start
    
    %% Luồng ngắt
    Interrupt(["Ngắt Phần cứng\n(Hardware Interrupt)"]) -.-> |"Bất ngờ có gói tin CAN bay tới"| RX_Handler["Nhận & Giải mã gói tin\nLưu vào Buffer RTE để App đọc sau"]
    RX_Handler -.-> |"Xong ngắt, trả lại CPU"| Loop_Start
```

### 2. Sơ đồ Giao tiếp các Tầng (Sequence Diagram)
Dành cho ai muốn tìm hiểu sâu xem ở bước 1, 2, 3, 4 ở trên, các file `.c` đã "nói chuyện" với nhau như thế nào. Sơ đồ này làm nổi bật sự **cách ly hoàn hảo** giữa code phần cứng (CubeMX) và code thuật toán (App Layer).

```mermaid
sequenceDiagram
    participant HW as Hardware (STM32)
    participant main as main()
    participant CubeMX as HAL / CubeMX
    participant EcuM as EcuM (BSW)
    participant MCAL as MCAL (Adc/I2c/Can)
    participant BSW as BSW (Com/CanIf)
    participant RTE as RTE
    participant App as App Layer (SWC)

    Note over HW, App: 1. Giai đoạn Khởi động (Boot-up & Init)
    HW->>main: Cấp nguồn (Power On)
    main->>CubeMX: HAL_Init(), SystemClock_Config()
    main->>CubeMX: MX_GPIO_Init(), MX_CAN_Init()... (Khởi tạo chân & Clock)
    
    main->>EcuM: EcuM_Init() (Khởi động AUTOSAR Stack)
    EcuM->>BSW: Com_Init(), CanIf_Init()
    EcuM->>MCAL: Can_Init(), Adc_Init(), I2c_Init()
    EcuM->>RTE: Rte_Init()
    
    main->>App: App_..._Init() (Khởi tạo logic ứng dụng)
    
    Note over HW, App: 2. Vòng lặp Chính (Cooperative Scheduler - SchM)
    loop while(1)
        main->>BSW: SchM_MainFunction()
        BSW->>BSW: CanIf_MainFunction() (rút RX Ring Buffer)
        BSW->>BSW: Com_MainFunction() (10ms - check Timeout)
        BSW->>App: App_*_MainFunction() (10ms EPS/ABS, 15ms Airbag)
        BSW->>BSW: Diagnostic_MainFunction() (100ms - CAN_ESR Diag)
        
        App->>MCAL: Đọc Cảm biến / Điều khiển PWM
        App->>RTE: Gửi dữ liệu mạng (Rte_Write_*)
        RTE->>BSW: Đưa xuống Com đóng gói PDU + Seq Counter
    end

    Note over HW, App: 3. Giai đoạn Ngắt (Interrupt & CAN Tx/Rx)
    HW-->>MCAL: Ngắt CAN_RX (Có Frame tới)
    MCAL->>BSW: CanIf_RxIndication()
    BSW->>BSW: Com_RxIndication() (Unpack PDU thành Data)
    BSW->>RTE: Lưu Data vào Buffer an toàn
    
    Note right of App: Ở vòng lặp tiếp theo, App gọi Rte_Read()<br/>để lấy dữ liệu mạng mới nhất.
    
    BSW-->>MCAL: Tx Task: CanIf đẩy PDU xuống Can_Drv
    MCAL->>HW: Phát tín hiệu ra mạng (HAL_CAN_AddTxMessage)
```

## Phụ lục: Sơ đồ Phân phối Nguồn điện (Power Distribution)

Sơ đồ dưới đây minh họa kiến trúc cấp nguồn tối ưu chi phí cho sa bàn, sử dụng **Nguồn Tổ Ong 12V - 5A (60W)** kết hợp với **Pin 18650 1S**. Kiến trúc này đảm bảo tính ổn định cao và cách ly nhiễu triệt để giữa khu vực tải nặng cơ khí và khu vực xử lý logic số.

```mermaid
graph TD
    %% Định dạng style (Màu sắc)
    classDef power12V fill:#ffebee,stroke:#c62828,stroke-width:2px,color:#b71c1c;
    classDef power5V fill:#fff3e0,stroke:#ef6c00,stroke-width:2px,color:#e65100;
    classDef powerLiPo fill:#e3f2fd,stroke:#1565c0,stroke-width:2px,color:#0d47a1;
    classDef gnd fill:#f5f5f5,stroke:#424242,stroke-width:2px,color:#212121;
    classDef component fill:#e8f5e9,stroke:#2e7d32,stroke-width:1px,color:#1b5e20;
    classDef highlight fill:#fff9c4,stroke:#fbc02d,stroke-width:2px,color:#f57f17;

    %% Nguồn điện & Trục chính
    ADAPTER[(Nguồn Tổ Ong 12V - 5A<br/>60W)]:::power12V
    DOMINO{Đầu chuyển<br/>Domino DC}:::highlight
    LIPO[(Pin 18650 1S<br/>3.7V - 4.2V)]:::powerLiPo
    
    RAIL_12V((Trục 12V<br/>Dương)):::power12V
    RAIL_5V((Trục 5V<br/>Dương)):::power5V
    RAIL_LIPO((Trục 3.7V<br/>Dương)):::powerLiPo
    RAIL_GND((Trục GND<br/>Âm Hệ Thống)):::gnd

    %% Kết nối nguồn đầu vào
    ADAPTER == "+12V" ==> DOMINO
    ADAPTER -. "GND" .-> DOMINO
    
    DOMINO == "+12V" ==> RAIL_12V
    DOMINO -. "GND" .-> RAIL_GND
    
    LIPO == "+3.7V" ==> RAIL_LIPO
    LIPO -. "GND (Cực kỳ quan trọng)" .-> RAIL_GND
    
    %% Vùng 1: Các Nút ECU STM32
    subgraph ZONE_1 ["Vùng 1: Vi điều khiển (3 ECU Nodes)"]
        direction TB
        BUCK["Mạch giảm áp XL4015<br/>Hạ 12V xuống 5V (Max 5A)"]:::component
        
        RAIL_12V == "12V" ==> BUCK
        BUCK == "5V" ==> RAIL_5V
        
        RAIL_5V == "5V" ==> EPS[Node EPS STM32]:::component
        RAIL_5V == "5V" ==> ABS[Node ABS STM32]:::component
        RAIL_5V == "5V" ==> AIRBAG[Node Airbag STM32]:::component
    end

    %% Vùng 2: Cơ cấu chấp hành
    subgraph ZONE_2 ["Vùng 2: Cơ cấu chấp hành (Tải nặng / Nhiễu)"]
        direction TB
        MOTOR[Cầu H + Động cơ DC<br/>ABS]:::component
        SERVO[Servo SG90<br/>Vô lăng EPS]:::component
        
        RAIL_LIPO == "3.7V - 4.2V" ==> MOTOR
        RAIL_LIPO == "3.7V - 4.2V" ==> SERVO
    end
    
    %% Kết nối GND cho tất cả các thiết bị (Đường đứt nét)
    RAIL_GND -. "GND" .-> BUCK
    RAIL_GND -. "GND" .-> EPS
    RAIL_GND -. "GND" .-> ABS
    RAIL_GND -. "GND" .-> AIRBAG
    RAIL_GND -. "GND" .-> MOTOR
    RAIL_GND -. "GND" .-> SERVO
```
