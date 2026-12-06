# Vai Trò của UDS (Unified Diagnostic Services - ISO 14229) Trong Phạm Vi Dự Án

Trong phạm vi dự án phát triển ECU theo chuẩn AUTOSAR (giản lược), giao thức **UDS (Unified Diagnostic Services)** đóng vai trò là xương sống trong việc chẩn đoán lỗi, quản lý trạng thái, và hỗ trợ cập nhật phần mềm từ xa (FOTA). Dưới đây là các vai trò cụ thể của UDS được áp dụng:

## 1. Quản Lý Mã Lỗi (Diagnostic Trouble Codes - DTCs)
UDS cung cấp các dịch vụ tiêu chuẩn để khối Tracker (Gateway) có thể giám sát tình trạng sức khỏe của các ECU con (EPS, ABS, Airbag).
- **Service 0x19 (Read DTC Information):** Cho phép Tracker đọc các mã lỗi hiện tại từ ECU. Ví dụ: Nếu cảm biến góc lái của EPS bị hỏng, ECU EPS sẽ lưu mã lỗi, và Tracker dùng Service 0x19 để đọc và gửi cảnh báo lên Dashboard.
- **Service 0x14 (Clear Diagnostic Information):** Cho phép xóa các mã lỗi sau khi xe đã được sửa chữa hoặc reset trạng thái lỗi hệ thống.

## 2. Giám Sát Dữ Liệu Thời Gian Thực (Read Data By Identifier)
- **Service 0x22 (Read Data By Identifier):** Được sử dụng để đọc các thông số hoạt động chi tiết bên trong ECU (mà không nhất thiết phải gửi liên tục qua các bản tin CAN định kỳ).
- Trong dự án, Tracker có thể gọi Service 0x22 để truy vấn tốc độ bánh xe (từ ABS) hoặc góc xoay vô lăng (từ EPS) khi cần thiết phục vụ cho việc chẩn đoán chuyên sâu.

## 3. Điều Khiển Trạng Thái và Cập Nhật FOTA (Firmware Over-The-Air)
Mặc dù kiến trúc đã đơn giản hóa việc viết một Bootloader UDS hoàn chỉnh, nhưng tư duy của UDS vẫn được áp dụng làm nền tảng cho quá trình cập nhật phần mềm (FOTA):
- **Service 0x10 (Diagnostic Session Control):** Chuyển ECU từ chế độ hoạt động bình thường (Default Session) sang chế độ lập trình (Programming Session) để chuẩn bị nhận code mới.
- **Service 0x11 (ECU Reset):** Khởi động lại ECU. Lệnh này được gửi sau khi quá trình nạp FOTA hoàn tất, giúp ECU khởi động lại và chuyển quyền điều khiển từ Bootloader sang Application mới.
- **Service 0x34 (Request Download) & 0x36 (Transfer Data):** Logic chia nhỏ file Firmware thành các gói tin (chunks) và gửi qua CAN/Wi-Fi dựa trên tư duy luồng dữ liệu của UDS.

## 4. Kiểm Tra Actuator (Routine Control - Tùy chọn)
- **Service 0x31 (Routine Control):** Hỗ trợ kích hoạt các kịch bản test phần cứng. Ví dụ: Kích hoạt bơm ABS chạy thử trong 2 giây hoặc yêu cầu module Airbag chạy self-test.

## 5. Cấu Trúc Liên Kết Giữa UDS và CAN (Trong Kiến Trúc Dự Án)
Sự tách biệt giữa giao thức UDS (Lớp ứng dụng) và giao thức truyền tải bên dưới được thể hiện rõ qua biểu đồ luồng dữ liệu (Data Flow). Trong dự án này, hệ thống áp dụng tiêu chuẩn xe hơi hiện đại bằng cách tích hợp **DoIP (Diagnostics over Internet Protocol - Automotive Ethernet)** thông qua Central Gateway (Orange Pi 3B).

```mermaid
flowchart TD
    subgraph Tester ["Máy Tính Chẩn Đoán (PC Tester)"]
        PC_Tool["Phần mềm Test (Python udsoncan/CANoe)"]
        DoIP_PC["Giao thức DoIP (TCP/IP)"]
        PC_Tool <-->|"Lệnh UDS"| DoIP_PC
    end

    subgraph Gateway ["Central Gateway (Orange Pi 3B)"]
        DoIP_Edge["DoIP Edge Node (Python/C++)\n Nhận TCP Port 13400"]
        CAN_Route["Router (Đóng gói/Bóc tách CAN-TP)"]
        DoIP_Edge <-->|"Lệnh UDS nguyên bản"| CAN_Route
    end

    subgraph ECU ["Actuator Node (STM32 - EPS/ABS)"]
        App["App (Khối Logic)"]
        DCM["DCM (Diagnostic Communication Manager)\n Trái tim xử lý UDS"]
        PduR["PduR (PDU Router)"]
        CanTp["CanTp (CAN Transport Layer)"]
        CanIf_Drv["CanIf + CanDrv (STM32 CAN HW)"]
        
        App <-->|"Cung cấp dữ liệu"| DCM
        DCM <-->|"Gói tin UDS lớn"| PduR
        PduR <--> CanTp
        CanTp <-->|"Băm nhỏ thành Frame 8 bytes"| CanIf_Drv
    end

    Tester <==>|"Cáp Ethernet LAN\n(Gói tin DoIP)"| Gateway
    Gateway <==>|"Mạng CAN Bus\n(Các CAN Frame nhỏ)"| CanIf_Drv
```

*Giải thích luồng dữ liệu (Theo chuẩn Automotive Ethernet DoIP):*
1. **Trên máy tính (Tester):** Thay vì dùng thiết bị đọc lỗi CAN đắt tiền, người kỹ sư chỉ cần cắm cáp cáp LAN RJ45 vào Gateway, mở Tool và gửi lệnh UDS thông qua giao thức TCP/IP (chuẩn ISO 13400 DoIP).
2. **Tại Central Gateway (Orange Pi):** Đóng vai trò là cầu nối (Edge Node). Nó mở một TCP socket (cổng 13400). Khi nhận được gói tin DoIP từ PC, nó bóc tách lấy cái "ruột" UDS bên trong, sau đó chia nhỏ thành các Frame 8 bytes (chuẩn CAN-TP) rồi bắn vào mạng CAN nội bộ của xe.
3. **Tại các ECU (STM32):** Các bộ điều khiển hoàn toàn không hay biết về sự tồn tại của cáp Ethernet hay máy tính. Lớp `CanTp` trên STM32 hứng các Frame CAN nhỏ này, gom lại thành gói lệnh UDS gốc và đẩy lên cho `DCM` xử lý. Quá trình trả lời lỗi (Response) đi ngược lại với luồng tương tự.

## Kết Luận
Trong kiến trúc tổng thể, module phần mềm **DCM (Diagnostic Communication Manager)** bên trong các ECU sẽ chịu trách nhiệm phân tích và xử lý các Request UDS này. Nhờ có UDS, hệ thống ECU có khả năng tự báo lỗi, dễ dàng được bảo trì, và đáp ứng đúng tiêu chuẩn của ngành công nghiệp ô tô hiện đại thay vì chỉ trao đổi dữ liệu CAN thô (Raw CAN Data) một cách tự do.
