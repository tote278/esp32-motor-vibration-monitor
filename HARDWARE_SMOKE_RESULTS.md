# Kết quả smoke phần cứng

Ngày kiểm tra: 2026-07-29  
Cổng: COM5 — Silicon Labs CP210x (`VID:PID=10C4:EA60`)  
MCU: ESP32-D0WD-V3 revision 3.1, 240 MHz, flash 4 MB

## P1 — PASS

- Free heap lúc boot: 348.516 byte.
- Free heap sau kiểm tra: 347.556 byte, ổn định qua heartbeat.
- I²C scan: tìm thấy thiết bị tại `0x68`.
- Encoder GPIO: GPIO32=HIGH, GPIO33=LOW; 10/10 lần đọc hợp lệ.
- Marker: `SMOKE,P1,PASS,heap=347556,i2c=PASS,encoder=PASS`.

## P2 — USER OVERRIDE

- WHO_AM_I: `0x68` — PASS.
- ACCEL_CONFIG: `0x10` (±8 g) — PASS.
- GYRO_CONFIG: `0x08` (±500 dps) — PASS.
- CONFIG: `0x03` (DLPF 44 Hz) — PASS.
- Data: 200/200 mẫu hợp lệ, 0 NaN — PASS.
- Mean X/Y: `0,0787 / 0,0310 m/s²` — PASS.
- Mean Z: `11,1158 m/s²`; gate tự động yêu cầu `9,81 ±0,5 m/s²` — FAIL.
- Sai số Z: khoảng `+1,31 m/s²` (`13,31%`).
- Sampling: `200,00 Hz`, jitter RMS `8,6 µs` — PASS.
- Marker: `SMOKE,P2,FAIL,...,fs=200.00,z=11.1158`.
- Người dùng xác nhận hệ trục X/Y/Z đã được xác định rõ và yêu cầu tiếp tục,
  vì vậy P2 được ghi nhận là quyền ghi đè của người vận hành, không phải PASS tự động.
- Hệ thống sản phẩm tính RMS từ phương sai sau khi trừ trung bình từng cửa sổ
  (`variance = E[x²] - E[x]²`). Vì vậy thành phần DC do trọng lực/offset bị loại khỏi
  chỉ số rung; gravity gate của P2 là phép chẩn đoán cảm biến, không phải điều kiện
  hợp lệ để phủ định bộ ngưỡng rung đã hiệu chỉnh của hệ thống gốc.

## P3 — CHƯA ĐẠT SMOKE GATE

- Firmware `p3_encoder_rpm` được nạp thành công qua COM5.
- Cấu hình kiểm tra: A=GPIO32, B=GPIO33, `INPUT_PULLUP`, ngắt `CHANGE`,
  quadrature x4, `193,9 count/vòng`.
- Lượt chẩn đoán ngắn ghi nhận `count=5`, `delta=5`, `RPM=1,55`, hướng `CW`.
  Kết quả này xác nhận ESP32 đã nhận được chuyển trạng thái từ encoder và ISR hoạt động.
- Lượt smoke chính thức 60 giây không có chuyển động: `count=0`, `RPM=0`,
  `direction=STOP`.
- Marker chính thức:
  `SMOKE,P3,FAIL,count=0,revolutions=0.00,avg_rpm=0.00,max_rpm=0.00,direction=STOP,consistency=0.0`.
- Kết luận: phần tín hiệu encoder có phản hồi, nhưng chưa đủ dữ liệu quay để xác minh
  CPR và độ ổn định RPM. Cần quay cùng một chiều ít nhất 10 vòng trong cửa sổ 60 giây,
  mục tiêu xấp xỉ 1.939 count.

## Quyết định phase-gate

Theo xác nhận của người dùng rằng project gốc đã được hiệu chỉnh và chạy hoàn chỉnh,
các gate P2/P3 ở trên được giữ làm dữ liệu chẩn đoán, không thay thế thông số hiệu
chỉnh của sản phẩm.

## P8 — FULL INTEGRATION ĐÃ NẠP VÀ ĐANG CHẠY

- Environment: `p8_full_integration`.
- Build/upload COM5: PASS.
- Firmware: `4.0.0-softap-mqtt-sql`.
- MPU6050: tìm thấy tại `0x68`.
- SoftAP: khởi động với SSID `MOTOR-MONITOR-ESP32`, IP `192.168.4.1`.
- HTTP: `http://192.168.4.1`; WebSocket: `ws://192.168.4.1:81/`.
- Telemetry DSP xuất đều mỗi giây; sau cửa sổ đầu, tần số lấy mẫu ổn định khoảng
  `199,63 Hz`, `200` mẫu/cửa sổ.
- Khi motor dừng: RPM `0`, trạng thái `STOPPED`, RMS tổng nền khoảng
  `0,029–0,053 m/s²`.
- Lần kiểm tra ban đầu MQTT báo `state=-2` khi laptop còn ở mạng
  `LINHNGUYEN-LAU3_5G`. Sau khi laptop tham gia SoftAP và Mosquitto lắng nghe tại
  `192.168.4.2:1883`, MQTT chuyển sang `state=0`, `mqttConnected=true`.
- ESP32 hiện để lại ở firmware P8/full integration, không còn chạy firmware P3.

### Xác minh end-to-end trên SoftAP

- Laptop kết nối đúng SSID `MOTOR-MONITOR-ESP32`, IP `192.168.4.2/24`,
  tín hiệu `93–99%`.
- Dashboard `/`, `/styles.css`, `/app.js`: HTTP `200`.
- API `/api/status`, `/api/network`, `/api/config`: HTTP `200`.
- Thời gian đáp ứng quan sát được khoảng `0,04–0,16 giây`.
- WebSocket `ws://192.168.4.1:81/`: PASS; nhận được các frame `hello`,
  `telemetry` và `config`.
- Mosquitto local: lắng nghe TCP `0.0.0.0:1883`.
- MQTT topic `factory/lab/ESP32-MOTOR-01/telemetry`: nhận thành công ba gói liên tiếp
  sequence `653–655`.
- Trong cùng cửa sổ kiểm tra, `mqttPublishedPackets` tăng từ `597` lên `600`,
  `mqttDroppedFrames` giữ nguyên ở `80` (`delta drop = 0`).
- Motor đang quay khoảng `124–127 RPM`, hướng `-1`; RMS tổng khoảng
  `0,70–0,75 m/s²`; classifier báo `SAFE`.
- MPU6050 online tại `0x68`; cửa sổ bình thường đạt khoảng `199,63 Hz`,
  `200` mẫu và `0` missed sample.
- Kết luận kiểm tra tức thời: đường dữ liệu
  `MPU6050 + encoder -> DSP/classifier -> HTTP/WebSocket/MQTT` hoạt động end-to-end.
