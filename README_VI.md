# Hệ thống giám sát rung động motor — ESP32 SoftAP Dashboard

## 1. Chức năng

ESP32 vừa là **sensor node**, vừa là **Wi-Fi Access Point**, **HTTP Web Server** và **WebSocket Server**.

Luồng dữ liệu:

```text
MPU6050 --I2C--+
                +--> ESP32 --> Wi-Fi SoftAP --> HTTP Dashboard
Encoder ---GPIO-+                          \--> WebSocket realtime
```

Dashboard chạy hoàn toàn cục bộ, không cần router, Internet hoặc backend. Phiên bản 3 bổ sung MQTT tới Mosquitto trên laptop để lưu trữ và mở rộng hệ thống; dashboard WebSocket vẫn hoạt động độc lập khi broker chưa kết nối.

Thông tin mặc định:

```text
Wi-Fi SSID : MOTOR-MONITOR-ESP32
Mật khẩu   : giá trị AP_PASSWORD trong include/secrets.h
Dashboard  : http://192.168.4.1
WebSocket  : ws://192.168.4.1:81/
```

Trước lần build đầu tiên sau khi clone repository, sao chép
`include/secrets.example.h` thành `include/secrets.h`, sau đó đặt mật khẩu
SoftAP tối thiểu 8 ký tự. `include/secrets.h` chỉ dùng cục bộ và đã được Git bỏ qua.

Điện thoại có thể báo “Mạng không có Internet”. Đây là bình thường. Hãy giữ kết nối với Wi-Fi của ESP32.

---

## 2. Phần cứng và dây nối

### MPU6050

| MPU6050 | ESP32 |
|---|---|
| VCC | 3.3 V |
| GND | GND |
| SDA | GPIO 21 |
| SCL | GPIO 22 |

Địa chỉ I²C được tự dò tại `0x68`, sau đó thử `0x69`.

### Encoder GA25-370

| Dây encoder | ESP32 |
|---|---|
| Hall GND | GND |
| Hall A | GPIO 32 |
| Hall B | GPIO 33 |
| Hall VCC | 3.3 V |

Hệ số encoder đang dùng:

```cpp
COUNTS_PER_REVOLUTION = 193.9f;
```

Đây là giá trị đã hiệu chuẩn theo giải mã quadrature x4 của bộ motor hiện tại.

### Motor

Motor được điều chỉnh bằng mạch PWM núm xoay độc lập. ESP32 **không điều khiển và không thể tự dừng motor**. Khi dashboard báo nguy hiểm, người vận hành phải giảm núm PWM hoặc ngắt nguồn motor.

---

## 3. Ngưỡng phân loại mặc định

```text
AN TOÀN
RPM < 325 và RMS tổng < 2,6 m/s²

RUNG MẠNH
RPM >= 325 hoặc RMS tổng >= 2,6 m/s²
nhưng chưa đạt mức nguy hiểm

NGUY HIỂM
RPM >= 500 hoặc RMS tổng >= 11,2 m/s²
```

Hysteresis mặc định:

```text
Thoát rung mạnh : RPM < 310 và RMS < 2,3
Thoát nguy hiểm : RPM < 480 và RMS < 10,5
```

Persistence mặc định:

```text
Vào rung mạnh            : 3 cửa sổ liên tiếp
Vào nguy hiểm do RMS     : 2 cửa sổ liên tiếp
Phục hồi xuống mức thấp  : 5 cửa sổ liên tiếp
RPM >= 500               : nguy hiểm ngay
```

Các ngưỡng được lưu trong NVS và có thể chỉnh tại trang **Cấu hình**.

> Các mức trên được hiệu chuẩn theo motor, vật lệch tâm, vị trí MPU6050 và bộ gá hiện tại. Đây là nhãn thực nghiệm, không thay thế tiêu chuẩn an toàn máy công nghiệp.

---

## 4. Cấu trúc PlatformIO

```text
ESP32_Motor_Vibration_Web/
├── platformio.ini
├── include/                  # Header và web_assets.h đã nhúng
├── src/
│   ├── phases/               # Đủ firmware P1 đến P8
│   └── functions/            # Module encoder/sensor/classifier/MQTT/Web dùng chung
├── tools/                    # Script sinh tài nguyên web trước build
└── web_source/               # HTML, CSS và JavaScript nguồn
```

PlatformIO tự cài các thư viện trong `lib_deps` và tự chạy
`tools/pio_prebuild.py` để sinh lại `include/web_assets.h` từ `web_source/`
trước mỗi lần build.

## 5. Build và nạp bằng PlatformIO

Quy trình smoke kế thừa P1–P8 và tên từng môi trường PlatformIO được mô tả
trong [`PHASES_P1_P8.md`](PHASES_P1_P8.md). Firmware tích hợp P8 vẫn là môi
trường mặc định `p8_full_integration`.

### Bước 1 — Mở đúng thư mục dự án

Trong VS Code, chọn **File > Open Folder** và mở thư mục chứa
`platformio.ini`.

### Bước 2 — Kết nối và nạp ESP32

Chọn môi trường `p8_full_integration`, sau đó dùng các nút Build/Upload/Monitor của
PlatformIO hoặc chạy:

```bash
pio run
pio run --target upload
pio device monitor
```

Nếu nạp ở tốc độ `921600` không ổn định, đổi `upload_speed` trong
`platformio.ini` thành `115200`.

HTML/CSS/JavaScript được nhúng trong firmware, vì vậy không cần upload
LittleFS.

### Bước 3 — Mở dashboard

1. Cấp nguồn ESP32.
2. Kết nối laptop/điện thoại vào `MOTOR-MONITOR-ESP32`.
3. Nhập mật khẩu đã cấu hình trong `include/secrets.h`.
4. Mở `http://192.168.4.1`.

ESP32 cũng chạy DNS captive portal. Trong nhiều trường hợp, gõ một địa chỉ bất kỳ khi đang kết nối mạng ESP32 sẽ được chuyển về dashboard.

---

## 6. Các trang của dashboard

- **Tổng quan:** trạng thái, RPM, RMS, sức khỏe, biểu đồ nhanh.
- **Dữ liệu realtime:** biểu đồ lớn, chọn 30 giây/1 phút/5 phút, tạm dừng và bật tắt trục.
- **Lịch sử phiên chạy:** thống kê và xuất CSV từ trình duyệt.
- **Cảnh báo:** Critical/Warning/Info, xác nhận và ghi chú.
- **Giám sát mạng:** Wi-Fi clients, WebSocket clients, RTT, packet loss, throughput, reconnect.
- **Cấu hình:** thay ngưỡng RPM, RMS, hysteresis và persistence.
- **Thông tin đề tài:** kiến trúc, giao thức, phần cứng và giới hạn mô hình.

Trang dài tự cuộn theo chiều dọc. Bảng dữ liệu tự cuộn ngang trên màn hình nhỏ. Sidebar chuyển thành menu trượt trên điện thoại/tablet.

---

## 7. Dữ liệu WebSocket

ESP32 gửi khoảng một JSON mỗi giây:

```json
{
  "type": "telemetry",
  "schemaVersion": "1.0",
  "deviceId": "ESP32-MOTOR-01",
  "sequence": 1254,
  "espMs": 153200,
  "rpm": 452.3,
  "vibration": {
    "rmsX": 5.82,
    "rmsY": 6.14,
    "rmsZ": 4.37,
    "resultantRms": 9.54,
    "p2pX": 25.42,
    "p2pY": 28.31,
    "p2pZ": 19.72,
    "unit": "m/s2"
  },
  "sampling": {
    "sampleCount": 200,
    "effectiveRate": 199.81,
    "windowMs": 1000,
    "missedSamples": 0
  },
  "health": {
    "state": "STRONG",
    "score": 58,
    "reason": "RPM_ABOVE_STRONG_THRESHOLD"
  }
}
```

WebSocket dùng port `81`. HTTP/API dùng port `80`.

---

## 8. API cục bộ

| Method | Endpoint | Chức năng |
|---|---|---|
| GET | `/api/status` | Telemetry mới nhất |
| GET | `/api/network` | Bộ đếm mạng |
| GET | `/api/config` | Đọc cấu hình |
| POST | `/api/config` | Lưu cấu hình vào NVS |
| POST | `/api/reset-counters` | Đặt lại bộ đếm mạng |
| POST | `/api/restart` | Khởi động lại ESP32 |

Lệnh restart chỉ khởi động ESP32, không dừng motor PWM rời.

---

## 9. Chỉnh giao diện web

File dễ chỉnh nằm trong:

```text
web_source/index.html
web_source/styles.css
web_source/app.js
```

Sau khi chỉnh, chạy:

```bash
python tools/embed_web.py
```

Script sẽ sinh lại `include/web_assets.h`. PlatformIO cũng tự chạy thao tác
này trước mỗi lần build. Sau đó nạp firmware lại vào ESP32.

Không sửa trực tiếp `include/web_assets.h` vì file này được tạo tự động.

---

## 10. Lưu dữ liệu

ESP32 không ghi telemetry liên tục vào flash để tránh hao mòn bộ nhớ.

- Dashboard giữ tối đa 3600 mẫu gần nhất trong RAM trình duyệt.
- Có thể xuất CSV từ trang Realtime hoặc Lịch sử.
- Cảnh báo được giữ trong `localStorage` của trình duyệt, tối đa 200 sự kiện.
- Khi đóng/tải lại trang, telemetry của phiên có thể mất; cảnh báo vẫn còn trên cùng trình duyệt.

Muốn lưu dài hạn cần bổ sung microSD hoặc backend/database ở giai đoạn mở rộng.

---

## 11. Xử lý lỗi thường gặp

### Không thấy Wi-Fi

- Kiểm tra nguồn ESP32.
- Mở Serial Monitor 115200.
- Tìm dòng `INFO,SOFT_AP_STARTED`.
- Nhấn nút EN/RESET trên ESP32.

### Vào 192.168.4.1 nhưng trang không mở

- Bảo đảm thiết bị vẫn kết nối `MOTOR-MONITOR-ESP32`.
- Tắt VPN/proxy.
- Thử trình duyệt khác.
- Không dùng `https://`; phải dùng `http://`.

### Dashboard mở nhưng không có dữ liệu

- Kiểm tra MPU6050 tại 0x68/0x69.
- Kiểm tra SDA 21, SCL 22, VCC 3.3 V và GND chung.
- Serial Monitor phải có dòng `DATA,...` mỗi khoảng một giây.
- Nếu WebSocket offline, tải lại trang.

### RPM bằng 0 hoặc sai

- Kiểm tra Hall A/B tại GPIO 32/33.
- Encoder phải cấp 3.3 V và GND chung.
- Kiểm tra lại `COUNTS_PER_REVOLUTION` trong `include/config.h`.

### Compile báo thiếu thư viện

Đối chiếu `libraries.txt`. Đặc biệt cần đúng thư viện `WebSockets` của Markus Sattler, không phải một thư viện tên gần giống.

---

## 12. An toàn

- Cố định chắc vật lệch tâm.
- Không đứng trong mặt phẳng quay.
- Dùng tấm chắn khi chạy tốc độ cao.
- Tăng tốc từ từ.
- Dashboard chỉ cảnh báo; không có relay/E-stop để cắt motor.


## MQTT trong phiên bản 3

- ESP32 vẫn phát Wi-Fi `MOTOR-MONITOR-ESP32` và phục vụ dashboard tại `http://192.168.4.1`.
- Laptop kết nối vào mạng ESP32 và chạy Mosquitto tại `192.168.4.2:1883`.
- Broker được cấu hình trong `include/config.h`.
- MQTT chạy trong một FreeRTOS task riêng để việc broker reconnect không chặn vòng lấy mẫu MPU6050 200 Hz.
- Telemetry được xếp hàng giới hạn; khi hàng đợi đầy, bản cũ nhất bị bỏ để giữ dữ liệu mới nhất.

Các topic:

```text
factory/lab/ESP32-MOTOR-01/telemetry
factory/lab/ESP32-MOTOR-01/status
factory/lab/ESP32-MOTOR-01/event
factory/lab/ESP32-MOTOR-01/command
factory/lab/ESP32-MOTOR-01/response
```

Lệnh kiểm tra subscriber:

```bat
cd /d "C:\Program Files\mosquitto"
mosquitto_sub.exe -h 192.168.4.2 -p 1883 -t "factory/lab/ESP32-MOTOR-01/#" -v
```

`PubSubClient` gửi telemetry/event ở QoS 0. Last Will của topic status được đăng ký QoS 1 và retain để broker có thể báo ESP32 mất kết nối bất thường.
