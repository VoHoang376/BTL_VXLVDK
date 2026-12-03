# Hệ thống đèn giao thông 2 tuyến đường trên mạch XNUCLEO-F103RB

Báo cáo bài tập lớn môn Vi Xử Lý – Vi Điều Khiển (CO3009).
Học kỳ 1, năm học 2026–2027.
Trường Đại học Bách khoa – Đại học Quốc gia TP. Hồ Chí Minh.
# BTL Vi Xử Lý - Vi Điều Khiển (CO3009)
**Đề tài:** Hệ thống đèn giao thông 2 tuyến đường trên mạch XNUCLEO-F103RB

## Thành viên nhóm
- Thành viên 1: Võ Khắc Minh Hoàng - 2411133
- Thành viên 2: Tôn Thất Bửu Lân - 2411856

---

## 1. Mô tả dự án

Dự án xây dựng hệ thống điều khiển đèn giao thông cho ngã tư 2 tuyến đường trên bộ kit XNUCLEO-F103RB (vi điều khiển STM32F103RB), tích hợp cảm biến nhiệt độ – độ ẩm DHT20 và màn hình LCD 16x2.

### Tính năng chính
- Bộ lập lịch O(1) (Cooperative Scheduler): Toàn bộ tác vụ hệ thống vận hành trên bộ lập lịch với các hàm `SCH_Init`, `SCH_Add_Task`, `SCH_Delete_Task`, `SCH_Update` (đạt độ phức tạp O(1)), `SCH_Dispatch_Tasks` và hỗ trợ one-shot task.
- Chế độ tự động (`MODE_NORMAL`): Hai tuyến đèn Đỏ – Xanh – Vàng hoạt động luân phiên qua 4 pha theo thời gian cài đặt, đảm bảo không xảy ra xung đột hai tuyến cùng bật đèn Xanh.
- Chế độ bằng tay (`MODE_MANUAL`): Cho phép người dùng chủ động chuyển đổi lần lượt giữa 4 trạng thái đèn của 2 tuyến thông qua nút nhấn.
- Chế độ chỉnh thời gian (`MODE_TUNING`): Cho phép điều chỉnh thời gian đèn Xanh và đèn Vàng trực tiếp bằng nút nhấn, hiển thị thông số trên LCD và tự động đảm bảo ràng buộc `Đỏ = Xanh + Vàng`.
- Giám sát môi trường: Đọc giá trị nhiệt độ và độ ẩm từ cảm biến DHT20 qua giao tiếp I2C và hiển thị định kỳ lên màn hình LCD 16x2.
- Kiến trúc phần mềm tách lớp: Tách biệt hoàn toàn lớp truy xuất phần cứng/driver (`HAL_*`) với lớp máy trạng thái (`fsm_*.c`), giao tiếp thông qua các biến dùng chung tại `global.h/.c`.

---

## 2. Kết nối phần cứng

Hệ thống sử dụng mạch XNUCLEO-F103RB kết hợp bo mở rộng chuẩn GROVE:

| Thiết bị | Vị trí kết nối | Chân STM32 / Ngoại vi | Ghi chú |
| :--- | :--- | :--- | :--- |
| Module đèn giao thông 1 | `D3 – D4` (`PB3`, `PB5`) | GPIO Output Push-Pull | 2 chân tín hiệu – 4 trạng thái (Đỏ, Vàng, Xanh, Tắt) |
| Module đèn giao thông 2 | `D5 – D6` (`PB4`, `PB10`) | GPIO Output Push-Pull | 2 chân tín hiệu – 4 trạng thái (Đỏ, Vàng, Xanh, Tắt) |
| Module nút nhấn 1 | `D7 – D8` (`PA8`, `PA9`) | GPIO Input | 2 nút nhấn độc lập (chống dội 10ms) |
| Module nút nhấn 2 | `D9 – D10` (`PC7`, `PB6`) | GPIO Input | 2 nút nhấn độc lập (chống dội 10ms) |
| Cảm biến DHT20 & LCD 16x2 | Khe `I2C` | `I2C1` (`PB8` – SCL, `PB9` – SDA) | Giao tiếp chuẩn I2C (`0x38` và `0x21`) |
| LED / Nút USER trên board | Có sẵn trên mạch | `PA5` / `PC13` | LED báo trạng thái LD2 và nút nhấn USER B1 |
| Timer hệ thống | Nội vi | `TIM2` | Tạo ngắt định thời chu kỳ `10ms` cho Scheduler |

---

## 3. Cấu trúc thư mục

```text
BTL_VXLVDK/
├── README.md
└── TraficLight/
    ├── Core/
    │   ├── Inc/
    │   ├── Src/
    │   └── Startup/
    ├── Drivers/
    │   ├── CMSIS/
    │   └── STM32F1xx_HAL_Driver/
    ├── Debug/
    ├── STM32F103RBTX_FLASH.ld
    ├── Traffic Light Control State Machine-2026-11-20-075802.png
    ├── TrafficLight.cfg
    ├── TrafficLight.ioc
    └── TrafficLight.launch
```

### Các module mã nguồn chính trong `Core/Inc/` và `Core/Src/`
- `scheduler.h/.c`: Bộ lập lịch hợp tác O(1) điều phối các tác vụ định kỳ và one-shot.
- `software_timer.h/.c`: Các bộ định thời mềm phục vụ chuyển pha đèn và nhấp nháy LED.
- `button.h/.c`: Đọc trạng thái 4 nút nhấn mỗi `10ms`, xử lý chống dội phím và phát hiện nhấn nút (`isButtonPressed`).
- `traffic_light.h/.c`: Điều khiển trạng thái Đỏ, Vàng, Xanh cho từng tuyến đèn.
- `dht20.h/.c`: Giao tiếp I2C đọc và chuyển đổi dữ liệu nhiệt độ, độ ẩm từ cảm biến DHT20.
- `lcd.h/.c`: Giao tiếp I2C khởi tạo và hiển thị thông tin lên màn hình LCD 16x2.
- `global.h/.c`: Khai báo các biến toàn cục dùng chung giữa các máy trạng thái.
- `fsm_automatic.h/.c`: Máy trạng thái điều khiển chế độ tự động.
- `fsm_manual.h/.c`: Máy trạng thái điều khiển chế độ bằng tay.
- `fsm_tuning.h/.c`: Máy trạng thái chuyển đổi chế độ và tinh chỉnh thời gian đèn.

---

## 4. Hướng dẫn Build và Nạp chương trình

1. Mở STM32CubeIDE.
2. Chọn File → Open Projects from File System..., trỏ đường dẫn đến thư mục `TraficLight/` và nhấn Finish.
3. Kiểm tra cấu hình trong `TrafficLight.ioc`:
   - Board/Chip mục tiêu là NUCLEO-F103RB (`STM32F103RBTx`).
   - Vào Pinout & Configuration → System Core → SYS, đảm bảo mục Debug đang chọn Serial Wire.
4. Nhấn Project → Build Project để biên dịch mã nguồn.
5. Kết nối mạch XNUCLEO-F103RB với máy tính qua cổng USB ST-Link và nhấn Run để nạp chương trình xuống vi điều khiển.

---

## 5. Hướng dẫn vận hành

- Khởi động hệ thống (`MODE_NORMAL`): Sau khi cấp nguồn hoặc nhấn nút Reset, hệ thống mặc định chạy ở chế độ Tự động với thời gian ban đầu (`Đỏ = 5s`, `Xanh = 3s`, `Vàng = 2s`). Màn hình LCD hiển thị trạng thái pha đèn, thời gian đếm ngược và thông số nhiệt độ, độ ẩm từ DHT20.
- Chuyển đổi chế độ (Nút 0): Nhấn Nút 0 để chuyển tuần tự giữa các chế độ:
  `MODE_NORMAL` → `MODE_MANUAL` → `MODE_TUNE_GREEN` → `MODE_TUNE_YELLOW` → `MODE_NORMAL`.
- Vận hành chế độ bằng tay (`MODE_MANUAL`): Nhấn Nút 1 để chuyển đổi lần lượt qua 4 trạng thái đèn cố định của 2 tuyến (`Đỏ 1 – Xanh 2` → `Đỏ 1 – Vàng 2` → `Xanh 1 – Đỏ 2` → `Vàng 1 – Đỏ 2`).
- Vận hành chế độ chỉnh thời gian (`MODE_TUNE_GREEN` / `MODE_TUNE_YELLOW`):
  - Đèn Xanh hoặc đèn Vàng ở cả 2 tuyến nhấp nháy với tần số `2Hz` để báo hiệu thông số đang chỉnh.
  - Nhấn Nút 2 để giảm giá trị thời gian (`-1s`), nhấn Nút 3 để tăng giá trị thời gian (`+1s`) trong phạm vi `1 – 99s`.
  - Nhấn Nút 1 để xác nhận lưu giá trị mới; hệ thống tự động tính lại thời gian đèn Đỏ theo công thức `time_red = time_green + time_yellow`.
## Hướng dẫn cài đặt và Build
1. Clone nhánh `dev` về máy cục bộ.
2. Mở STM32CubeIDE, chọn File > Import > General > Existing Projects into Workspace.
3. Chọn thư mục chứa repository.
4. Build project và đảm bảo mạch NUCLEO-F103RB đã được cấu hình Debug Serial Wire.
