# AUDIT CHƯƠNG 3 – THIẾT KẾ, THI CÔNG VÀ XÂY DỰNG HỆ THỐNG

Ngày kiểm tra: 29/07/2026  
Trạng thái nộp chính thức: **NOT READY**

Lý do: tài liệu đã hoàn chỉnh về cấu trúc và phần mềm, nhưng còn thiếu ảnh phần cứng thực tế, kích thước gá, khoảng cách cảm biến–ổ bi, bằng chứng hiệu chuẩn gia tốc, smoke test P3 theo CPR và soak test tối thiểu 2 giờ. Không được đổi trạng thái thành READY trước khi các mục này có bằng chứng.

## 1. Tệp bàn giao

| Tệp | Kích thước | SHA-256 |
|---|---:|---|
| `CHUONG_3_THIET_KE_THI_CONG_VA_XAY_DUNG_HE_THONG.docx` | 3.257.660 byte | `5172DA640F9ABAF983454B6E81139C2F846B6F0A6F9559347D38ECB3F639ABE8` |
| `CHUONG_3_THIET_KE_THI_CONG_VA_XAY_DUNG_HE_THONG.pdf` | 2.289.830 byte | `D11A8ABB54731F520A2FA5AE39DDB492E7526E399EA171B489701C65144F61DB` |
| `CHUONG_3_AUDIT.md` | Tệp kiểm toán này | Tính lại sau mỗi lần sửa |

Kết quả xuất bản:

- PDF: 39 trang A4.
- 32 bảng đánh số nội dung.
- 25 hình/khung chờ đánh số: 8 sơ đồ kỹ thuật tự dựng từ source, 13 ảnh hệ thống do người dùng cung cấp và 4 khung ảnh phần cứng/kích thước.
- Không có trang trắng.
- Đã kiểm tra trực quan toàn bộ 39 trang qua 5 contact sheet và từng trang liên quan đến danh sách/khung chờ.
- Không phát hiện mật khẩu SoftAP thật trong DOCX hoặc PDF.

## 2. Nguồn được sử dụng

### 2.1. Yêu cầu và tài liệu nền

- `D:\file moi\MANGMAYTINH V2\promtchuong3.txt`: nguồn yêu cầu cấu trúc 3.1–3.15, quy tắc trung thực, định dạng, audit và các placeholder bắt buộc.
- `D:\file moi\MANGMAYTINH V2\Chuong_2_Co_so_ly_thuyet_trinh_bay_chuan_in_font13_hinh_can_doi.docx`: đối chiếu cơ sở lý thuyết, mục tiêu thiết kế và định dạng Chương 2.
- `D:\file moi\MANGMAYTINH V2\HUONG_DAN_KHOI_DONG_HE_THONG_GIAM_SAT_MOTOR.txt`: quy trình vận hành; được hiệu chỉnh để PWM luôn bằng 0 trước khi cấp nguồn motor.

### 2.2. Firmware và cấu hình triển khai

- `ESP32_Motor_Vibration_SQL_v4\ESP32_Motor_Vibration_Web\platformio.ini`
- `ESP32_Motor_Vibration_SQL_v4\ESP32_Motor_Vibration_Web\include\config.h`
- Toàn bộ header manager trong `include\`.
- `src\functions\encoder_manager.cpp`
- `src\functions\sensor_manager.cpp`
- `src\functions\vibration_classifier.cpp`
- `src\functions\mqtt_manager.cpp`
- `src\functions\web_server_manager.cpp`
- Các entry point `src\phases\p1` đến `src\phases\p8`.
- `HARDWARE_SMOKE_RESULTS.md` và các log build/serial liên quan trong dự án.

Kết quả build được dùng: 8/8 môi trường P1–P8 SUCCESS. P8 dùng 48.320/327.680 byte RAM (14,7%) và 946.625/1.310.720 byte flash (72,2%).

### 2.3. Hạ tầng máy tính biên

- `D:\file moi\MANGMAYTINH V2\mosquitto_lab.conf`
- `C:\Users\ACER\.node-red\flows.json`
- `C:\Users\ACER\.node-red\package.json`
- `C:\Users\ACER\.node-red\motor_monitor.db`, chỉ truy vấn read-only.
- 13 ảnh PNG trong `D:\file moi\MANGMAYTINH V2\ảnh hệ thống`.

Ảnh DB Browser hiển thị `motor_monitor_view.db`, được diễn giải là bản sao dùng để xem nhằm tránh khóa cơ sở dữ liệu live.

## 3. Cấu hình cuối đã chốt

| Hạng mục | Giá trị |
|---|---|
| Board/framework | `esp32dev` / Arduino |
| Firmware | `4.0.0-softap-mqtt-sql` |
| I²C | SDA GPIO21, SCL GPIO22, 400 kHz |
| MPU6050 | 0x68 thực tế; ±8 g; ±500 °/s; DLPF 44 Hz |
| Encoder | GPIO32/33, INPUT_PULLUP, interrupt CHANGE, quadrature x4 |
| CPR | 193,9 count/vòng |
| Lấy mẫu | 200 Hz danh định; chu kỳ 5.000 µs |
| Cửa sổ | 200 mẫu; xấp xỉ 1 giây |
| Feature | RMS X/Y/Z, RMS tổng, P2P X/Y/Z, P2P max, RPM |
| Trạng thái | STOPPED, SAFE, STRONG, DANGER |
| SoftAP | `MOTOR-MONITOR-ESP32`; gateway 192.168.4.1; mật khẩu được ẩn |
| Web | HTTP 80; WebSocket 81 |
| MQTT broker | 192.168.4.2:1883 |
| Telemetry | `factory/lab/ESP32-MOTOR-01/telemetry`, QoS 0, không retain |
| Status | `factory/lab/ESP32-MOTOR-01/status`, retained + LWT |
| Node-RED | 127.0.0.1:1880; MQTT 127.0.0.1:1883 |
| SQLite live | `C:\Users\ACER\.node-red\motor_monitor.db` |
| REST API | `GET /api/telemetry/latest`, mặc định 100, tối đa 1.000 |

## 4. Bằng chứng và mức kết luận

| Pha | Kết luận audit | Bằng chứng |
|---|---|---|
| P1 | Đã triển khai và kiểm thử | ESP32 boot; I²C 0x68; GPIO32/33; marker PASS. |
| P2 | Đã triển khai, bằng chứng chưa đủ | WHO 0x68; 200/200 mẫu hữu hạn; 200 Hz; jitter RMS 8,6 µs; gravity gate lệch 13,31% nên kết luận tự động FAIL. |
| P3 | Đã triển khai, bằng chứng chưa đủ | Có chẩn đoán xung và P8 đo RPM thực; smoke 60 s chính thức không PASS do trục không quay. |
| P4 | Đã triển khai và quan sát vận hành | RMS/P2P/RPM trên cửa sổ 200 mẫu, dashboard hiển thị. |
| P5 | Đã triển khai và quan sát vận hành | Máy trạng thái, history/alert và trang cấu hình ngưỡng. Cần unit test biên đầy đủ hơn. |
| P6 | Đã triển khai và kiểm thử | Mosquitto nhận/chuyển tiếp telemetry; Node-RED connected. |
| P7 | Đã triển khai và kiểm thử | HTTP/WebSocket online; dashboard realtime/history/network/config hoạt động. |
| P8 | End-to-end đạt; độ bền chưa xác minh | Chuỗi ESP32–MQTT–Node-RED–SQLite–dashboard hoạt động; chưa có soak ≥ 2 giờ. |

Snapshot SQLite read-only tại thời điểm audit:

- 42 cột.
- 3.621 hàng.
- ID 1–3.999.
- Khoảng thời gian bản ghi: 22/07/2026 đến 29/07/2026.
- Không dùng chênh lệch ID để tự kết luận mất gói; phải phân tích sequence theo từng phiên khởi động.

## 5. Thông tin chưa xác minh

- Ảnh tổng thể phần cứng, nhãn model motor, bộ PWM/driver và nguồn.
- Điện áp nguồn động cơ và sơ đồ nguồn thực tế.
- Giá mua/BOM và nguồn cung.
- Kích thước tấm gá, vật liệu, phương pháp cố định, mô-men siết.
- Khoảng cách từ tâm cảm biến đến ổ bi/gối đỡ.
- Hệ trục X/Y/Z trên ảnh bộ gá thực tế.
- Hiệu chuẩn độ nhạy/offset MPU6050 bằng thiết bị tham chiếu.
- Dạng sóng SDA/SCL, rise time, mức logic và nhiễu bằng oscilloscope.
- Sai số RPM so với tachometer hoặc thiết bị chuẩn.
- Soak test ≥ 2 giờ với log reset, heap, nhiệt độ, missed, reconnect và drop.
- Bộ dữ liệu S0–S3 có run_id, tải/PWM, ảnh gá và phiên bản firmware.
- Git hash/commit ID của bộ source dùng để lập báo cáo.

## 6. Placeholder còn trong tài liệu

- `[CẦN CHÈN ẢNH PHẦN CỨNG THỰC TẾ]`
- `[CẦN CHÈN ẢNH GÁ CẢM BIẾN THỰC TẾ]`
- `[CẦN CHÈN KÍCH THƯỚC ĐO THỰC TẾ]`
- `[CẦN CHÈN KHOẢNG CÁCH CẢM BIẾN ĐẾN Ổ BI]`
- `[CẦN ĐO]`
- `[CẦN XÁC MINH]`
- `[CẦN ẢNH ĐÁNH DẤU]`
- `[CHƯA ĐO]`
- `[CẦN BỔ SUNG GIT HASH/COMMIT ID]`

Theo yêu cầu người dùng, các khung ảnh phần cứng thực tế được giữ trống để chèn ảnh sau.

## 7. Chức năng chưa triển khai

- FFT và lưu waveform thô.
- Cửa sổ Hann, overlap/hop.
- Crest Factor và Kurtosis.
- Phân tích 1×/2×, order tracking hoặc đồng bộ pha encoder–rung.
- TinyML, phân loại học máy.
- RUL/dự đoán tuổi thọ.
- Chẩn đoán nguyên nhân hỏng.
- Điều khiển PWM/cắt nguồn motor bằng ESP32.
- Modbus TCP và OPC UA.
- TLS, tài khoản MQTT và ACL.
- Cấu trúc CSDL nhiều bảng runs/features/events/raw_chunks/health/config.
- Enum chất lượng GOOD/MISSING/CLIPPED/RATE_FAULT/DATA_FAULT.

## 8. Khác biệt với Chương 2

| Hạng mục | Chương 2 | Triển khai cuối |
|---|---|---|
| Thu nhận/DSP | 800 Hz, FFT 1.024, hop 512, Hann | 200 Hz, cửa sổ 200 mẫu, không FFT/Hann |
| Encoder | GPIO34/35, kéo ngoài | GPIO32/33, INPUT_PULLUP |
| Điều khiển motor | ESP32 + L298N trên GPIO25/26/27 | PWM/nguồn độc lập; ESP32 chỉ giám sát |
| Topic | `cm/v1/{device}/...` | `factory/lab/ESP32-MOTOR-01/...` |
| Trạng thái | NORMAL/WARNING/ALARM/DATA_FAULT/OFFLINE | STOPPED/SAFE/STRONG/DANGER; offline là sự kiện giao diện |
| Feature | RMS, P2P, crest, kurtosis, FFT, 1×/2× | RMS, P2P, RPM |
| CSDL | Nhiều bảng chuyên biệt | Một bảng telemetry 42 cột |
| Quality | Enum chất lượng chi tiết | Counters và trường chất lượng số; chưa có enum |

## 9. Kiểm tra định dạng và tính trung thực

- Đủ mục 3.1 đến 3.15; tiêu đề 3.12 đúng yêu cầu.
- A4, lề trái 3 cm, phải/trên/dưới 2 cm.
- Times New Roman 13 cho thân bài; heading 14/13; căn đều; thụt đầu dòng; giãn dòng 1,35.
- Có mục lục tự động, header và số trang.
- Bảng có header tô nhạt và lặp lại khi qua trang.
- Hình có caption và nguồn.
- Mật khẩu Wi-Fi thật không xuất hiện trong DOCX/PDF; dùng `[MẬT KHẨU ĐƯỢC ẨN]`.
- Không mô tả SPI.
- Không khẳng định FFT, Hann, Crest, Kurtosis, TinyML, RUL hoặc chẩn đoán nguyên nhân đã hoạt động.
- Không đổi P2 thành PASS; giữ kết quả gravity gate FAIL.
- Không đổi P3 smoke chính thức thành PASS.
- Không tuyên bố soak ≥ 2 giờ đã hoàn tất.

## 10. Điều kiện chuyển sang READY

Chỉ chuyển audit sang **READY** sau khi:

1. Chèn ảnh phần cứng và ba nhóm thông tin cơ khí vào các khung chờ.
2. Điền model/điện áp/driver/BOM từ bằng chứng thực tế.
3. Hoàn thành và lưu phép hiệu chuẩn MPU6050 hoặc giải trình metrology được phê duyệt.
4. Hoàn thành P3 với trục quay, CPR/RPM đối chiếu bằng chuẩn độc lập.
5. Hoàn thành soak test tối thiểu 2 giờ và kèm log.
6. Khóa phiên bản source/flow/config bằng Git commit hoặc gói checksum.
7. Xuất lại DOCX/PDF, cập nhật mục lục, kiểm tra toàn bộ trang và tính lại SHA-256.
