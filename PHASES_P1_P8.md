# Quy trình nghiệm thu P1–P8

Tài liệu này áp dụng chuỗi smoke kế thừa từ `Full_Prompts_P1_P8.md` cho
dự án PlatformIO. Firmware sản phẩm P8 vẫn là môi trường mặc định
`p8_full_integration`; P1–P7 là các firmware chẩn đoán độc lập.

## Nguyên tắc phase-gate

1. Chỉ nạp phase kế tiếp khi phase hiện tại xuất ra
   `SMOKE,Pn,PASS,...`.
2. Build thành công chỉ xác nhận mã nguồn/toolchain; không thay thế kết quả
   thử trên phần cứng.
3. Lưu log Serial của từng phase cùng ngày giờ, phiên bản bo và điều kiện
   thử.
4. Khi một phase FAIL, giữ nguyên wiring và sửa nguyên nhân tại phase đó;
   không dùng firmware P8 để che lỗi subsystem.

## Môi trường PlatformIO

| Phase | Environment | Nội dung kiểm tra | Thời gian tối thiểu |
|---|---|---|---:|
| P1 | `p1_hardware_check` | ESP32, LED GPIO2, I²C scan, GPIO32/33 | 10 giây |
| P2 | `p2_sensor_verification` | WHO_AM_I, register config, 200 mẫu/200 Hz, gravity | 2 giây |
| P3 | `p3_encoder_rpm` | Quadrature x4, CPR, RPM, chiều quay | 60 giây |
| P4 | `p4_dsp_features` | Cửa sổ 200 mẫu, RMS/P2P/RPM, missed sample | 5 phút |
| P5 | `p5_classifier` | State machine, hysteresis, persistence, recovery | 2 giây |
| P6 | `p6_mqtt` | MQTT synthetic telemetry 1 Hz, reconnect, drop | ≥30 giây |
| P7 | `p7_web_dashboard` | HTTP, API, WebSocket, dashboard synthetic realtime | ≥10 giây |
| P8 | `p8_full_integration` | Tích hợp cảm biến→DSP→classifier→MQTT/Web | ≥2 giờ |

## Lệnh chạy từng phase

Thay `<environment>` bằng tên trong bảng:

```powershell
pio run -e <environment>
pio run -e <environment> --target upload
pio device monitor -e <environment>
```

Ví dụ P1:

```powershell
pio run -e p1_hardware_check --target upload
pio device monitor -e p1_hardware_check
```

Sau khi P1–P7 đều có log PASS, nạp P8:

```powershell
pio run -e p8_full_integration --target upload
pio device monitor -e p8_full_integration
```

## Checklist nghiệm thu

### P1 — Hardware

- LED GPIO2 chớp ba lần lúc boot và heartbeat mỗi giây.
- I²C thấy `0x68` hoặc `0x69`.
- GPIO32/33 đọc được mức logic.
- `freeHeap > 200000`.

### P2 — MPU6050

- `WHO_AM_I=0x68`.
- Register xác nhận ±8 g, ±500 dps, DLPF 44 Hz.
- 200/200 mẫu hữu hạn, 0 NaN.
- Bo nằm ngang, Z hướng lên: `meanZ` trong `9.81 ± 0.5 m/s²`.
- `Fs_eff` trong 195–205 Hz.

### P3 — Encoder

- Quay tay 10 vòng cho khoảng `1939 ±5%` count.
- Chạy một chiều đủ 60 giây.
- RPM ổn định trong ±5%, không reset/crash.

### P4 — DSP

- Mỗi cửa sổ có đúng 200 mẫu.
- `Fs_eff` 190–210 Hz và `missedSamples=0`.
- Khi dừng: RPM <10 và RMS tổng ≤0,5 m/s².
- Khi chạy: RMS tăng so với baseline.
- Chạy đủ 5 phút.

### P5 — Classifier

Firmware tự chạy các vector kiểm thử xác định:

- STOPPED và SAFE.
- STRONG sau đúng ba cửa sổ.
- DANGER ngay tại RPM 500.
- DANGER do RMS sau hai cửa sổ.
- Recovery sau đúng năm cửa sổ.

### P6 — MQTT

- Laptop nối Wi-Fi `MOTOR-MONITOR-ESP32`, IP `192.168.4.2`.
- Mosquitto lắng nghe `0.0.0.0:1883`.
- Telemetry synthetic đến topic mỗi giây.
- Tắt broker 30 giây rồi bật lại: reconnect ≤10 giây.
- `droppedFrames=0`; kiểm tra LWT khi ngắt ESP32 đột ngột.

### P7 — Web

- Mở `http://192.168.4.1`.
- WebSocket ONLINE và dữ liệu synthetic đổi mỗi giây.
- `GET /api/status` và `GET /api/config` trả JSON.
- `POST /api/config` hợp lệ trả 200; cấu hình sai trả 422.

### P8 — Full integration

- Wi-Fi, DNS, HTTP, WebSocket và MQTT đều hoạt động.
- Serial có bản ghi `DATA,...` khoảng 1 Hz.
- Node-RED/SQLite tăng số dòng.
- Cấu hình NVS giữ nguyên sau restart.
- Soak test ≥2 giờ: không crash, heap không giảm liên tục,
  `droppedFrames=0`.

## Trạng thái hiện tại

| Phase | Build | Smoke trên bo |
|---|---|---|
| P1–P7 | Có firmware riêng | Chưa xác nhận — cần nạp và lưu log |
| P8 | Build thành công | Chưa xác nhận soak test ≥2 giờ |

Không ghi PASS phần cứng chỉ dựa trên kết quả build.

## An toàn nguồn và cơ khí

- Không cấp đồng thời USB và chân VIN từ module L298N nếu chưa có mạch chống
  back-feed/OR-ing.
- Nguồn 5 V tích hợp trên nhiều module L298N nhiễu và khả năng tải hạn chế.
  Nên dùng buck 5 V riêng đủ dòng cho ESP32, nối chung GND tại một điểm.
- Không chạy motor trong P1/P2. Khi chạy P3/P4/P8, cố định motor và vật lệch
  tâm, dùng tấm chắn, tăng PWM từ thấp lên và chuẩn bị ngắt nguồn độc lập.
- Dashboard là hệ thống giám sát, không phải E-stop.
