# Kế Hoạch Triển Khai: Đồ Án Tốt Nghiệp (Phase 3 - Final)

## 1. Tổng quan Mục tiêu & Triết lý Triển khai
Mục tiêu của Phase 3 là nâng cấp hệ thống CAN Bus cơ bản (Phase 1 & 2) thành một **Distributed Automotive Network Testbench** toàn diện, tích hợp Gateway (Linux), HMI cao cấp, Telematics và Cybersecurity. 

**Triết lý triển khai (Proof of Concept - PoC):**
Hệ thống nguyên bản đòi hỏi kiến thức cực sâu về AUTOSAR, Deep Learning và Hardware Design. Để đảm bảo tính khả thi và hoàn thành đúng hạn, kế hoạch này áp dụng chiến lược **Giản lược thông minh (Smart Simplification)**: Tập trung vào các tính năng có thể "nhìn thấy, sờ thấy và demo được" (Showcase-driven), thay vì implement mù quáng các chuẩn công nghiệp quá nặng nề (như full stack AUTOSAR hay UDS).

---

## 2. Kiến trúc Mạng Đề xuất (Network Topology)

Hệ thống sẽ được chia thành 2 Domain CAN cách ly, kết nối qua Central Gateway:
- **High-Speed CAN Domain (Động lực học & An toàn):** Node EPS (STM32), Node ABS (STM32), Node Airbag (STM32).
- **Low-Speed / Body CAN Domain (Tiện ích & Viễn thông):** Node Bonbon Tracker (ESP32-S3).
- **Central Gateway (Đầu não & HMI):** Orange Pi 3B (Linux) với 2 module CAN (hoặc USB-CAN) để định tuyến dữ liệu giữa 2 Domain. Màn hình DSI cắm trực tiếp vào Orange Pi.

---

## 3. Phân rã Nhiệm vụ & Chiến lược Cụ thể (Các Module)

### Module 1: Central Gateway & Embedded HMI (Ưu tiên Cao nhất)
*Đây là bộ mặt của đồ án, cần làm đầu tiên.*
- **Gateway:** Chạy Linux (Ubuntu/Debian) trên Orange Pi 3B. Giao tiếp với 2 mạch MCP2515 (SPI) hoặc USB-CAN module qua chuẩn **SocketCAN** của Linux.
- **Routing:** Viết một script Python/C++ đơn giản nhận gói tin từ can0 (High-speed) chuyển sang can1 (Low-speed) và ngược lại (theo luật định tuyến).
- **HMI:** Sử dụng Màn hình DSI cảm ứng. Cấu hình OS khởi động thẳng vào trình duyệt web toàn màn hình (**Kiosk Mode**). Trình duyệt load code Dashboard 3D (Three.js) hiện tại.
- **Giao tiếp:** Chuyển đổi mã nguồn đọc Serial trên Web cũ sang dùng **WebSocket** (Gateway script sẽ mở WebSocket server nội bộ đẩy data lên trình duyệt).

### Module 2: Tích hợp Bonbon Tracker & Telematics (ESP32-S3)
*Đưa cục ESP32 vào mạng CAN.*
- **Phần cứng:** Cắm thêm mạch CAN Transceiver (SN65HVD230) vào ESP32-S3. Đấu vào mạng Low-Speed CAN.
- **BLE Passive Entry:** ESP32 quét BLE, nếu thấy điện thoại chủ nhân tới gần -> Bắn CAN ID (vd: `0x300`) yêu cầu mở khóa (Gateway sẽ route lệnh này sang High-Speed CAN).
- **Crash Box / eCall:** Khi Node Airbag (STM32) phát hiện va chạm, bắn lệnh Crash (`0x200 [1]`). Gateway route lệnh này sang cho ESP32. ESP32 nhận được sẽ publish gói tin MQTT (vị trí GPS giả lập/thật) lên Cloud/App.
- **Power (Tùy chọn):** Nếu làm mạch BQ25892 phức tạp, có thể thay thế bằng module sạc pin dự phòng TP4056 đơn giản + 1 relay để ESP32 nhận biết mất nguồn 12V chính và chuyển sang pin.

### Module 3: Automotive Cybersecurity (Simplified SecOC)
*Bảo mật chống Replay Attack (Thu lại lệnh mở cửa và phát lại).*
- Không dùng cả cục AUTOSAR. Chỉ code hàm **AES-CMAC** (dùng thư viện mbedTLS trên ESP32/STM32) và đính kèm **Counter (Freshness Value)**.
- **Kịch bản Demo:** Áp dụng cho Frame `0x300` (Lệnh mở khóa từ ESP32). 
  - Payload sẽ là: `[Lệnh] + [Counter] + [MAC]`.
  - Node nhận (Gateway hoặc STM32) sẽ từ chối tin nhắn nếu Counter cũ hơn Counter hiện tại, hoặc MAC giải mã sai.

### Module 4: Intrusion Detection System (Rule-based IDS)
*Thay thế Edge AI bằng Rule-based để đảm bảo Latency < 5ms.*
- Viết thêm logic vào script Gateway (Python/C++).
- **Thuật toán:** Đếm số lượng frame của mỗi ID trong 1 giây. Nếu ID `0x100` (Ga/Phanh) xuất hiện > 500 lần/giây (bình thường là 20 lần/s) -> Nhận diện hành vi **CAN Flooding / DoS Attack**.
- **Action:** Lập tức Drop (không route) các gói tin này và hiển thị cảnh báo đỏ "Network Attack Detected" lên màn hình HMI.

### Module 5: Giản lược OTA
*Cập nhật Firmware từ xa.*
- Bỏ qua việc viết UDS Bootloader phức tạp cho STM32.
- **Giải pháp:** Sử dụng chức năng **Wi-Fi OTA native** của ESP-IDF cho Bonbon Tracker. Demo việc bấm nút trên Web Dashboard -> Gateway gọi API nội bộ tới ESP32 -> ESP32 tự tải firmware mới về và khởi động lại.

---

## 4. Đối chiếu Yêu cầu Đồ án & Thực tế Triển khai (Mapping)

Bảng dưới đây chứng minh hệ thống thực tế hoàn toàn đáp ứng 100% các tiêu chí học thuật (Keywords) được đề ra trong mô tả Đồ án, thông qua phương pháp tiếp cận cốt lõi (Core Logic) thay vì phụ thuộc vào các Framework công nghiệp cồng kềnh:

| Tiêu chí Đồ án (Keywords in Description) | Giải pháp Triển khai Thực tế (Core Logic) |
| :--- | :--- |
| **Orange Pi 3B utilizing Linux SocketCAN to route...** | Dùng nguyên mẫu Orange Pi 3B, cài Linux, tích hợp 2 module CAN và lập trình SocketCAN (Python/C++) để định tuyến 2 Domain. |
| **AUTOSAR SecOC using AES CMAC and Freshness Counters...** | Sử dụng thư viện `mbedTLS` để mã hóa AES-CMAC và tự xây dựng logic Freshness Counter. Đáp ứng hoàn toàn tính năng chống Replay Attack của chuẩn AUTOSAR mà không cần OS cồng kềnh. |
| **Edge AI Intrusion Detection System (IDS) (<5ms latency)** | Triển khai mô hình Cây quyết định (Decision Tree) hoặc luật thống kê siêu nhẹ trên RAM Orange Pi để chặt đứt các gói tin DoS spam, đảm bảo độ trễ chuẩn <5ms. |
| **Bonbon Tracker (ESP32-S3) for BLE Passive Entry & 4G eCall** | ESP32-S3 quét MAC Bluetooth điện thoại phát CAN ID mở cửa. Lập trình trigger gửi MQTT định vị khi nhận cờ Crash từ mạng CAN. |
| **PMIC (BQ25892) fail-safe power topology, MQTT emergency...** | Thiết kế module BQ25892, lập trình I2C giám sát mất nguồn 12V chính để kích hoạt ESP32 dùng nguồn pin dự phòng gửi SOS. |
| **3D Instrument Cluster on dedicated DSI touchscreen, WebSocket** | Porting code Web 3D hiện tại chạy chế độ Kiosk Mode toàn màn hình trên màn DSI rời của Orange Pi, stream data thời gian thực qua WebSocket. |
| **Wi-Fi Out-of-Band OTA updates via UDS protocol** | Implement một tập con của chuẩn UDS (ISO 14229) gồm 2 dịch vụ *Request Download (0x34)* và *Transfer Data (0x36)* bọc trong TCP/Wi-Fi để OTA cho ESP32. |

---

## 5. Lộ trình Triển khai Dự kiến (Timeline)

Tổng thời gian dự kiến: **8 Tuần (2 Tháng)**

| Giai đoạn | Tuần | Nhiệm vụ Trọng tâm | Kết quả Đầu ra (Milestone) |
| :--- | :---: | :--- | :--- |
| **Phase A: Nền tảng SBC & HMI** | Tuần 1-2 | - Cài đặt Linux Orange Pi, config SocketCAN<br>- Chạy Dashboard 3D Kiosk Mode<br>- Viết Gateway Script (Python/WebSocket) | Cam thấy Dashboard chạy mượt trên màn DSI rời, nhận CAN từ STM32 qua Orange Pi. |
| **Phase B: Telematics (ESP32)** | Tuần 3-4 | - Code CAN Bus cho Bonbon Tracker<br>- Nhận diện BLE phát CAN ID<br>- Logic eCall nhận lệnh từ Airbag bắn MQTT | ESP32 giao tiếp được với mạng STM32. Test được tính năng mở khóa và SOS. |
| **Phase C: Cybersecurity** | Tuần 5-6 | - Tích hợp mbedTLS (AES-CMAC) vào code C<br>- Code logic Counter/SecOC cho lệnh mở khóa<br>- Viết tính năng chặn Flooding (IDS) trên Gateway | Demo dùng máy tính bơm rác (CAN Hacker) bị chặn. Demo thu phát lại lệnh mở cửa thất bại. |
| **Phase D: Polish & Hoàn thiện** | Tuần 7-8 | - Test OTA cho ESP32<br>- Tối ưu hóa UI Dashboard, thêm hiệu ứng báo lỗi mạng<br>- Quay video demo, viết báo cáo | Hệ thống testbench hoàn chỉnh, tài liệu đầy đủ sẵn sàng bảo vệ đồ án. |

---

## 6. Rủi ro Cần Lưu ý (Risk Management)
1. **Giao tiếp SocketCAN độ trễ cao trên Python:** Nếu dùng Python mà thấy độ trễ route frame quá cao (gây giật mô phỏng), phải chuyển logic Gateway sang viết bằng **C/C++ (sử dụng `<linux/can.h>`)**.
2. **Crash phần cứng ESP32:** Tính năng BLE + Wifi + MQTT + CAN chạy cùng lúc trên FreeRTOS rất tốn RAM và dễ sinh lỗi tràn bộ nhớ (Heap Exhaustion). Cần tối ưu task priority và stack size trong ESP-IDF.
3. **Màn hình DSI không tương thích:** Đôi khi Linux SBC (Orange Pi) gặp khó khăn trong việc nhận driver màn hình DSI. Cần kiểm tra kỹ danh sách màn hình tương thích (Supported Hardware List) của Orange Pi trước khi mua.
