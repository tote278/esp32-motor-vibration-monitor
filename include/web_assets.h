#pragma once
#include <Arduino.h>

// File tự sinh bởi tools/embed_web.py. Không sửa trực tiếp.

const char INDEX_HTML[] PROGMEM = R"WEB_INDEX_7F3A(<!doctype html>
<html lang="vi" data-theme="dark">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">
  <meta name="theme-color" content="#07111f">
  <title>Giám sát rung động motor</title>
  <link rel="stylesheet" href="/styles.css">
</head>
<body>
  <div class="app-shell">
    <aside class="sidebar" id="sidebar" aria-label="Điều hướng chính">
      <div class="brand">
        <div class="brand-mark" aria-hidden="true">
          <svg viewBox="0 0 48 48"><path d="M8 17h6l3-7h14l3 7h6v22H8z"/><circle cx="24" cy="28" r="8"/><path d="M4 24h4M40 24h4M24 4v6"/></svg>
        </div>
        <div class="brand-copy">
          <strong>Motor Insight</strong>
          <span>ESP32 · I²C Monitoring</span>
        </div>
        <button class="icon-button sidebar-close" id="sidebarClose" aria-label="Đóng menu">×</button>
      </div>

      <nav class="nav-list">
        <button class="nav-item active" data-page="overview">
          <span class="nav-icon">◫</span><span>Tổng quan</span>
        </button>
        <button class="nav-item" data-page="realtime">
          <span class="nav-icon">⌁</span><span>Dữ liệu realtime</span>
        </button>
        <button class="nav-item" data-page="history">
          <span class="nav-icon">◷</span><span>Lịch sử dữ liệu</span>
        </button>
        <button class="nav-item" data-page="alerts">
          <span class="nav-icon">△</span><span>Cảnh báo</span><span class="nav-badge hidden" id="alertBadge">0</span>
        </button>
        <button class="nav-item" data-page="network">
          <span class="nav-icon">⌘</span><span>Giám sát mạng</span>
        </button>
        <button class="nav-item" data-page="config">
          <span class="nav-icon">⚙</span><span>Cấu hình</span>
        </button>
        <button class="nav-item" data-page="about">
          <span class="nav-icon">i</span><span>Thông tin đề tài</span>
        </button>
      </nav>

      <div class="sidebar-footer">
        <div class="mini-status">
          <span class="status-dot offline" id="sideStatusDot"></span>
          <div>
            <strong id="sideStatusText">Đang kết nối</strong>
            <span id="sideStatusDetail">WebSocket chưa sẵn sàng</span>
          </div>
        </div>
        <span class="firmware-label" id="firmwareLabel">Firmware --</span>
      </div>
    </aside>

    <div class="sidebar-backdrop" id="sidebarBackdrop"></div>

    <div class="workspace">
      <header class="topbar">
        <div class="topbar-left">
          <button class="icon-button menu-button" id="menuButton" aria-label="Mở menu">☰</button>
          <div class="page-heading">
            <h1 id="pageTitle">Tổng quan hệ thống</h1>
            <p>Hệ thống giám sát rung động motor sử dụng ESP32 và giao tiếp I²C</p>
          </div>
        </div>

        <div class="topbar-actions">
          <div class="connection-pill" id="espPill"><span class="status-dot offline"></span><span>ESP32</span><strong id="espPillText">OFFLINE</strong></div>
          <div class="connection-pill optional-pill" id="wsPill"><span class="status-dot offline"></span><span>WebSocket</span><strong id="wsPillText">OFFLINE</strong></div>
          <button class="icon-button" id="themeToggle" aria-label="Đổi giao diện sáng tối" title="Đổi giao diện sáng/tối">☾</button>
        </div>
      </header>

      <main class="content-scroll" id="contentScroll">
        <section class="page active" id="page-overview" data-title="Tổng quan hệ thống">
          <div class="status-hero state-offline" id="statusHero">
            <div class="status-hero-main">
              <div class="eyebrow">TRẠNG THÁI MOTOR</div>
              <div class="hero-state-row">
                <span class="hero-state-icon" id="heroStateIcon">×</span>
                <div>
                  <h2 id="heroState">MẤT KẾT NỐI</h2>
                  <p id="heroReason">Đang chờ dữ liệu từ ESP32.</p>
                </div>
              </div>
            </div>
            <div class="hero-recommendation">
              <span class="recommendation-label">Khuyến nghị vận hành</span>
              <strong id="heroRecommendation">Kiểm tra kết nối Wi-Fi và mở lại dashboard.</strong>
              <span id="lastUpdateText">Chưa có dữ liệu</span>
            </div>
          </div>

          <div class="metric-grid metric-grid-primary">
            <article class="metric-card accent-blue">
              <div class="metric-head"><span>RPM hiện tại</span><span class="metric-icon">↻</span></div>
              <div class="metric-value"><strong id="rpmValue">--</strong><span>RPM</span></div>
              <div class="metric-foot"><span>Ngưỡng nguy hiểm</span><strong id="rpmDangerHint">500 RPM</strong></div>
            </article>
            <article class="metric-card accent-violet">
              <div class="metric-head"><span>RMS tổng</span><span class="metric-icon">∿</span></div>
              <div class="metric-value"><strong id="rmsTotalValue">--</strong><span>m/s²</span></div>
              <div class="metric-foot"><span>Ngưỡng nguy hiểm</span><strong id="rmsDangerHint">11,2 m/s²</strong></div>
            </article>
            <article class="metric-card accent-cyan">
              <div class="metric-head"><span>Sức khỏe mô hình</span><span class="metric-icon">♥</span></div>
              <div class="health-ring-wrap">
                <div class="health-ring" id="healthRing"><span id="healthScore">--</span><small>%</small></div>
                <div class="health-copy"><strong id="healthLabel">Chưa có dữ liệu</strong><span>Điểm tham khảo theo ngưỡng đã hiệu chuẩn</span></div>
              </div>
            </article>
            <article class="metric-card accent-green">
              <div class="metric-head"><span>Kết nối cục bộ</span><span class="metric-icon">⌁</span></div>
              <div class="network-summary"><strong id="wifiClientValue">--</strong><span>thiết bị Wi-Fi</span></div>
              <div class="metric-foot"><span>WebSocket</span><strong id="wsClientValue">-- client</strong></div>
            </article>
          </div>

          <div class="metric-grid metric-grid-secondary">
            <article class="compact-card"><span>RMS X</span><strong id="rmsXValue">--</strong><small>m/s²</small></article>
            <article class="compact-card"><span>RMS Y</span><strong id="rmsYValue">--</strong><small>m/s²</small></article>
            <article class="compact-card"><span>RMS Z</span><strong id="rmsZValue">--</strong><small>m/s²</small></article>
            <article class="compact-card"><span>P2P cực đại</span><strong id="p2pMaxValue">--</strong><small>m/s²</small></article>
            <article class="compact-card"><span>Tần số lấy mẫu</span><strong id="sampleRateValue">--</strong><small>Hz</small></article>
            <article class="compact-card"><span>Nhiệt độ MPU6050</span><strong id="mpuTempValue">--</strong><small>°C</small></article>
          </div>

          <div class="chart-grid two-columns">
            <article class="panel chart-panel">
              <div class="panel-head">
                <div><span class="eyebrow">REALTIME</span><h3>RPM theo thời gian</h3></div>
                <div class="panel-actions"><span class="live-chip"><span></span>LIVE</span></div>
              </div>
              <div class="chart-wrap"><canvas id="rpmChart"></canvas><div class="chart-tooltip" id="rpmTooltip"></div></div>
              <div class="chart-legend"><span><i class="legend-line blue"></i>RPM</span><span><i class="legend-dash orange"></i>325</span><span><i class="legend-dash red"></i>500</span></div>
            </article>

            <article class="panel chart-panel">
              <div class="panel-head">
                <div><span class="eyebrow">REALTIME</span><h3>RMS tổng theo thời gian</h3></div>
                <div class="panel-actions"><span class="live-chip"><span></span>LIVE</span></div>
              </div>
              <div class="chart-wrap"><canvas id="rmsChart"></canvas><div class="chart-tooltip" id="rmsTooltip"></div></div>
              <div class="chart-legend"><span><i class="legend-line violet"></i>RMS tổng</span><span><i class="legend-dash orange"></i>2,6</span><span><i class="legend-dash red"></i>11,2</span></div>
            </article>
          </div>

          <article class="panel system-strip">
            <div><span>Device ID</span><strong id="deviceIdValue">ESP32-MOTOR-01</strong></div>
            <div><span>Địa chỉ dashboard</span><strong>192.168.4.1</strong></div>
            <div><span>Uptime</span><strong id="uptimeValue">--</strong></div>
            <div><span>Free Heap</span><strong id="heapValue">--</strong></div>
            <div><span>Sequence</span><strong id="sequenceValue">--</strong></div>
          </article>
        </section>

        <section class="page" id="page-realtime" data-title="Dữ liệu realtime">
          <div class="page-toolbar">
            <div>
              <span class="eyebrow">PHÂN TÍCH TÍN HIỆU</span>
              <h2>Dữ liệu realtime</h2>
              <p>Theo dõi đồng thời RPM, RMS tổng và ba trục cảm biến.</p>
            </div>
            <div class="toolbar-controls">
              <label>Khoảng hiển thị
                <select id="rangeSelect"><option value="30">30 giây</option><option value="60" selected>1 phút</option><option value="300">5 phút</option></select>
              </label>
              <button class="button secondary" id="pauseCharts">Ⅱ Tạm dừng biểu đồ</button>
              <button class="button" id="exportRealtime">Xuất CSV</button>
            </div>
          </div>

          <div class="chart-grid one-column">
            <article class="panel chart-panel large-chart">
              <div class="panel-head"><div><span class="eyebrow">TỐC ĐỘ</span><h3>RPM và vùng ngưỡng</h3></div><span class="panel-note">Cập nhật mỗi cửa sổ ~1 giây</span></div>
              <div class="chart-wrap"><canvas id="rpmLargeChart"></canvas><div class="chart-tooltip" id="rpmLargeTooltip"></div></div>
            </article>
            <article class="panel chart-panel large-chart">
              <div class="panel-head"><div><span class="eyebrow">ĐỘ RUNG</span><h3>RMS tổng</h3></div><span class="panel-note">Loại bỏ thành phần DC/gravity theo từng cửa sổ</span></div>
              <div class="chart-wrap"><canvas id="rmsLargeChart"></canvas><div class="chart-tooltip" id="rmsLargeTooltip"></div></div>
            </article>
            <article class="panel chart-panel large-chart">
              <div class="panel-head">
                <div><span class="eyebrow">TRỤC CẢM BIẾN</span><h3>RMS X / Y / Z</h3></div>
                <div class="signal-toggles">
                  <label><input type="checkbox" data-series="x" checked><span class="toggle-dot x"></span>X</label>
                  <label><input type="checkbox" data-series="y" checked><span class="toggle-dot y"></span>Y</label>
                  <label><input type="checkbox" data-series="z" checked><span class="toggle-dot z"></span>Z</label>
                </div>
              </div>
              <div class="chart-wrap"><canvas id="axisChart"></canvas><div class="chart-tooltip" id="axisTooltip"></div></div>
            </article>
          </div>

          <div class="metric-grid metric-grid-secondary realtime-details">
            <article class="compact-card"><span>P2P X</span><strong id="detailP2pX">--</strong><small>m/s²</small></article>
            <article class="compact-card"><span>P2P Y</span><strong id="detailP2pY">--</strong><small>m/s²</small></article>
            <article class="compact-card"><span>P2P Z</span><strong id="detailP2pZ">--</strong><small>m/s²</small></article>
            <article class="compact-card"><span>Chiều encoder</span><strong id="detailDirection">--</strong><small>-1 / 0 / +1</small></article>
            <article class="compact-card"><span>Số mẫu cửa sổ</span><strong id="detailSampleCount">--</strong><small>mẫu</small></article>
            <article class="compact-card"><span>Mẫu trễ/bỏ lỡ</span><strong id="detailMissed">--</strong><small>mẫu</small></article>
            <article class="compact-card"><span>Độ dài cửa sổ</span><strong id="detailWindowMs">--</strong><small>ms</small></article>
            <article class="compact-card"><span>Địa chỉ cảm biến</span><strong id="detailSensorAddress">--</strong><small>I²C</small></article>
          </div>

          <article class="panel fft-placeholder">
            <div class="fft-icon">FFT</div>
            <div><h3>Phổ tần số chưa được bật</h3><p>Firmware hiện gửi các đặc trưng RMS và P2P theo cửa sổ, không gửi waveform thô hoặc FFT bins. Vì vậy dashboard không tạo phổ giả. Có thể bổ sung chế độ raw/FFT ở giai đoạn mở rộng.</p></div>
          </article>
        </section>

        <section class="page" id="page-history" data-title="Lịch sử dữ liệu SQL">
          <div class="page-toolbar">
            <div>
              <div class="history-title-row"><span class="eyebrow">SQL HISTORY</span><span class="history-source-badge session" id="historySourceBadge">SESSION</span></div>
              <h2>Lịch sử dữ liệu motor</h2>
              <p id="historySourceDescription">Đang dùng lịch sử phiên trong trình duyệt. Nhấn “Đồng bộ SQL” để tải tối đa 1.000 bản ghi từ Node-RED.</p>
            </div>
            <div class="toolbar-controls">
              <button class="button secondary" id="useSessionHistory">Dữ liệu phiên</button>
              <button class="button secondary" id="refreshSqlHistory">Đồng bộ SQL</button>
              <button class="button" id="exportHistory">Xuất CSV</button>
            </div>
          </div>

          <div class="history-sync-line">
            <span class="status-dot warning" id="historyApiDot"></span>
            <strong id="historyApiStatus">Chưa đồng bộ SQL</strong>
            <span id="historySyncText">API: 192.168.4.2:1880 · Giới hạn 1.000 bản ghi</span>
          </div>

          <div class="summary-grid">
            <article><span>Số mẫu</span><strong id="historyCount">0</strong></article>
            <article><span>RPM trung bình</span><strong id="historyRpmMean">--</strong></article>
            <article><span>RMS trung bình</span><strong id="historyRmsMean">--</strong></article>
            <article><span>RMS lớn nhất</span><strong id="historyRmsMax">--</strong></article>
            <article><span>Độ lệch chuẩn RMS</span><strong id="historyRmsStd">--</strong></article>
          </div>

          <article class="panel table-panel">
            <div class="panel-head">
              <div><h3>Dữ liệu gần nhất</h3><p>Hiển thị tối đa 1.000 bản ghi. Dữ liệu SQL được tải từ laptop; nếu API offline hệ thống tự dùng lịch sử phiên.</p></div>
              <label class="filter-control">Lọc trạng thái
                <select id="historyStateFilter"><option value="ALL">Tất cả</option><option value="STOPPED">Dừng</option><option value="SAFE">An toàn</option><option value="STRONG">Rung mạnh</option><option value="DANGER">Nguy hiểm</option></select>
              </label>
            </div>
            <div class="table-scroll history-table-scroll">
              <table>
                <thead><tr><th>Thời gian</th><th>Sequence</th><th>RPM</th><th>RMS X</th><th>RMS Y</th><th>RMS Z</th><th>RMS tổng</th><th>P2P max</th><th>Trạng thái</th></tr></thead>
                <tbody id="historyTableBody"><tr class="empty-row"><td colspan="9">Chưa có dữ liệu lịch sử.</td></tr></tbody>
              </table>
            </div>
          </article>
        </section>

        <section class="page" id="page-alerts" data-title="Cảnh báo và sự kiện">
          <div class="page-toolbar">
            <div><span class="eyebrow">ALARM MANAGEMENT</span><h2>Cảnh báo và sự kiện</h2><p>Cảnh báo được tạo khi chuyển trạng thái, mất kết nối hoặc phục hồi kết nối.</p></div>
            <div class="toolbar-controls"><button class="button secondary" id="clearAlerts">Xóa cảnh báo</button></div>
          </div>
          <div class="summary-grid alerts-summary">
            <article><span>Chưa xác nhận</span><strong id="unackedCount">0</strong></article>
            <article><span>Critical</span><strong id="criticalCount">0</strong></article>
            <article><span>Warning</span><strong id="warningCount">0</strong></article>
            <article><span>Sự kiện kết nối</span><strong id="connectionEventCount">0</strong></article>
          </div>
          <article class="panel table-panel">
            <div class="panel-head"><div><h3>Nhật ký cảnh báo</h3><p>Tối đa 200 sự kiện gần nhất được giữ trong trình duyệt.</p></div></div>
            <div class="table-scroll">
              <table>
                <thead><tr><th>ID</th><th>Thời điểm</th><th>Mức độ</th><th>Sự kiện</th><th>RPM</th><th>RMS tổng</th><th>Trạng thái</th><th>Ghi chú</th><th>Thao tác</th></tr></thead>
                <tbody id="alertsTableBody"><tr class="empty-row"><td colspan="9">Chưa có cảnh báo.</td></tr></tbody>
              </table>
            </div>
          </article>
        </section>

        <section class="page" id="page-network" data-title="Giám sát mạng công nghiệp">
          <div class="page-toolbar">
            <div><span class="eyebrow">INDUSTRIAL NETWORK</span><h2>Giám sát mạng công nghiệp</h2><p>ESP32 hoạt động ở chế độ SoftAP, cung cấp HTTP/WebSocket và gửi telemetry tới Mosquitto bằng MQTT.</p></div>
            <div class="toolbar-controls"><button class="button secondary" id="resetNetworkCounters">Đặt lại bộ đếm</button></div>
          </div>

          <article class="panel network-flow-panel">
            <div class="panel-head"><div><h3>Luồng dữ liệu hệ thống</h3><p>Kiến trúc mạng cục bộ không phụ thuộc Internet.</p></div></div>
            <div class="network-flow">
              <div class="flow-node online" id="flowSensor"><span class="flow-icon">≋</span><strong>MPU6050 + Encoder</strong><small>I²C / GPIO</small></div>
              <div class="flow-link"><span></span><small>200 Hz</small></div>
              <div class="flow-node online" id="flowEsp"><span class="flow-icon">▣</span><strong>ESP32 Sensor Node</strong><small>Edge processing</small></div>
              <div class="flow-link"><span></span><small>Wi-Fi 2.4 GHz</small></div>
              <div class="flow-node online" id="flowAp"><span class="flow-icon">⌁</span><strong>SoftAP + Web Server</strong><small>192.168.4.1</small></div>
              <div class="flow-link"><span></span><small>WebSocket</small></div>
              <div class="flow-node warning" id="flowDashboard"><span class="flow-icon">▤</span><strong>Dashboard</strong><small>Đang kết nối</small></div>
            </div>
          </article>

          <div class="network-card-grid">
            <article class="panel info-card"><span>SSID</span><strong id="networkSsid">MOTOR-MONITOR-ESP32</strong><small>ESP32 SoftAP</small></article>
            <article class="panel info-card"><span>IP Gateway</span><strong id="networkIp">192.168.4.1</strong><small>HTTP port 80</small></article>
            <article class="panel info-card"><span>Wi-Fi clients</span><strong id="networkWifiClients">--</strong><small>Tối đa 4 thiết bị</small></article>
            <article class="panel info-card"><span>WebSocket clients</span><strong id="networkWsClients">--</strong><small>Port 81</small></article>
            <article class="panel info-card"><span>MQTT Broker</span><strong id="networkMqttBroker">192.168.4.2:1883</strong><small>Mosquitto trên laptop</small></article>
            <article class="panel info-card"><span>MQTT packets</span><strong id="networkMqttPackets">--</strong><small>Telemetry/status/event đã publish</small></article>
            <article class="panel info-card"><span>Độ trễ RTT</span><strong id="networkLatency">--</strong><small>Ping qua WebSocket</small></article>
            <article class="panel info-card"><span>Packet loss</span><strong id="networkPacketLoss">--</strong><small>Dựa trên sequence</small></article>
            <article class="panel info-card"><span>Throughput</span><strong id="networkThroughput">--</strong><small>Ước tính dữ liệu JSON</small></article>
            <article class="panel info-card"><span>Reconnect</span><strong id="networkReconnects">--</strong><small>Kết nối WebSocket</small></article>
          </div>

          <div class="chart-grid two-columns">
            <article class="panel chart-panel"><div class="panel-head"><div><h3>RTT WebSocket</h3><p>Độ trễ khứ hồi gần nhất.</p></div></div><div class="chart-wrap"><canvas id="latencyChart"></canvas><div class="chart-tooltip" id="latencyTooltip"></div></div></article>
            <article class="panel diagnostics-panel">
              <div class="panel-head"><div><h3>Chẩn đoán giao thức</h3><p>Trạng thái các tầng đang sử dụng.</p></div></div>
              <div class="diagnostic-row"><span>Wi-Fi SoftAP</span><strong class="status-text online">ONLINE</strong></div>
              <div class="diagnostic-row"><span>HTTP Web Server</span><strong class="status-text online">ONLINE</strong></div>
              <div class="diagnostic-row"><span>WebSocket realtime</span><strong class="status-text" id="diagWs">OFFLINE</strong></div>
              <div class="diagnostic-row"><span>MQTT Broker</span><strong class="status-text" id="diagMqtt">OFFLINE</strong></div>
              <div class="diagnostic-row"><span>Modbus TCP</span><strong class="status-text neutral">CHƯA TÍCH HỢP</strong></div>
              <div class="diagnostic-row"><span>OPC UA</span><strong class="status-text neutral">CHƯA TÍCH HỢP</strong></div>
            </article>
          </div>
        </section>

        <section class="page" id="page-config" data-title="Cấu hình hệ thống">
          <div class="page-toolbar"><div><span class="eyebrow">SYSTEM SETTINGS</span><h2>Cấu hình ngưỡng và persistence</h2><p>Cấu hình được lưu trong NVS của ESP32 và giữ lại sau khi mất nguồn.</p></div></div>
          <form id="configForm" class="config-layout">
            <article class="panel config-section">
              <div class="panel-head"><div><h3>Ngưỡng RPM</h3><p>Mốc vào và thoát khác nhau để tạo hysteresis.</p></div></div>
              <div class="form-grid">
                <label>Vào mức rung mạnh (RPM)<input id="cfgRpmStrongEnter" type="number" min="0" max="1000" step="1" required></label>
                <label>Thoát mức rung mạnh (RPM)<input id="cfgRpmStrongExit" type="number" min="0" max="1000" step="1" required></label>
                <label>Vào mức nguy hiểm (RPM)<input id="cfgRpmDangerEnter" type="number" min="0" max="1000" step="1" required></label>
                <label>Thoát mức nguy hiểm (RPM)<input id="cfgRpmDangerExit" type="number" min="0" max="1000" step="1" required></label>
                <label>Motor được xem là dừng (RPM)<input id="cfgStoppedRpm" type="number" min="0" max="100" step="1" required></label>
              </div>
            </article>
            <article class="panel config-section">
              <div class="panel-head"><div><h3>Ngưỡng RMS tổng</h3><p>Đơn vị m/s², hiệu chuẩn theo bộ gá hiện tại.</p></div></div>
              <div class="form-grid">
                <label>Vào mức rung mạnh<input id="cfgRmsStrongEnter" type="number" min="0" max="100" step="0.1" required></label>
                <label>Thoát mức rung mạnh<input id="cfgRmsStrongExit" type="number" min="0" max="100" step="0.1" required></label>
                <label>Vào mức nguy hiểm<input id="cfgRmsDangerEnter" type="number" min="0" max="100" step="0.1" required></label>
                <label>Thoát mức nguy hiểm<input id="cfgRmsDangerExit" type="number" min="0" max="100" step="0.1" required></label>
              </div>
            </article>
            <article class="panel config-section">
              <div class="panel-head"><div><h3>Persistence</h3><p>Số cửa sổ liên tiếp trước khi xác nhận chuyển trạng thái.</p></div></div>
              <div class="form-grid">
                <label>Xác nhận rung mạnh<input id="cfgStrongConfirm" type="number" min="1" max="20" step="1" required></label>
                <label>Xác nhận nguy hiểm do RMS<input id="cfgDangerConfirm" type="number" min="1" max="20" step="1" required></label>
                <label>Xác nhận phục hồi<input id="cfgRecoveryConfirm" type="number" min="1" max="30" step="1" required></label>
              </div>
              <div class="callout info"><strong>Lưu ý:</strong> RPM đạt ngưỡng nguy hiểm sẽ chuyển trạng thái ngay theo yêu cầu của đề tài.</div>
            </article>
            <article class="panel config-section readonly-section">
              <div class="panel-head"><div><h3>Cấu hình phần cứng</h3><p>Các giá trị này được cố định trong firmware.</p></div></div>
              <div class="readonly-grid">
                <div><span>Sampling rate</span><strong id="cfgSampleRate">200 Hz</strong></div>
                <div><span>Window size</span><strong id="cfgWindowSize">200 mẫu</strong></div>
                <div><span>MPU6050</span><strong>I²C 400 kHz</strong></div>
                <div><span>Encoder CPR</span><strong>193,9 count/vòng</strong></div>
              </div>
            </article>
            <div class="config-actions">
              <button type="button" class="button secondary" id="reloadConfig">Tải lại</button>
              <button type="submit" class="button">Lưu cấu hình</button>
              <button type="button" class="button danger" id="restartEsp">Khởi động lại ESP32</button>
            </div>
          </form>
        </section>

        <section class="page" id="page-about" data-title="Thông tin đề tài">
          <div class="about-hero">
            <span class="eyebrow">ĐỒ ÁN MÔN MẠNG MÁY TÍNH TRONG CÔNG NGHIỆP</span>
            <h2>Hệ thống giám sát rung động motor sử dụng ESP32 và giao tiếp I²C</h2>
            <p>ESP32 thu thập dữ liệu tại edge, tự phát Wi-Fi SoftAP, cung cấp dashboard HTTP và truyền dữ liệu realtime bằng WebSocket.</p>
          </div>
          <div class="about-grid">
            <article class="panel"><h3>Phần cứng</h3><ul><li>ESP32 DevKit / WROOM-32</li><li>MPU6050 qua I²C: SDA 21, SCL 22</li><li>Encoder GA25-370: GPIO 32 và 33</li><li>Motor điều khiển bằng PWM núm xoay độc lập</li></ul></article>
            <article class="panel"><h3>Giao thức</h3><ul><li>Wi-Fi IEEE 802.11 b/g/n, chế độ SoftAP</li><li>DHCP nội bộ từ ESP32</li><li>HTTP phục vụ giao diện web</li><li>WebSocket truyền telemetry realtime</li></ul></article>
            <article class="panel"><h3>Xử lý tín hiệu</h3><ul><li>Lấy mẫu gia tốc 200 Hz</li><li>Cửa sổ 200 mẫu, xấp xỉ 1 giây</li><li>RMS sau khi loại thành phần trung bình</li><li>P2P theo ba trục và RPM từ encoder</li></ul></article>
            <article class="panel"><h3>Ngưỡng đã hiệu chuẩn</h3><ul><li>An toàn: RPM &lt; 325 và RMS &lt; 2,6</li><li>Rung mạnh: vượt một trong hai ngưỡng trên</li><li>Nguy hiểm: RPM ≥ 500 hoặc RMS ≥ 11,2</li><li>Có hysteresis và persistence chống nhảy trạng thái</li></ul></article>
          </div>
          <article class="panel limitation-panel"><h3>Giới hạn của mô hình</h3><p>Các ngưỡng được xây dựng từ dữ liệu của motor, vật lệch tâm, vị trí cảm biến và bộ gá hiện tại. Khi thay đổi cơ khí, cảm biến hoặc vị trí lắp đặt, cần hiệu chuẩn lại. Nhãn “nguy hiểm” phục vụ mô hình thực nghiệm, không thay thế tiêu chuẩn an toàn máy công nghiệp.</p></article>
        </section>
      </main>
    </div>
  </div>

  <div class="toast-region" id="toastRegion" aria-live="polite"></div>

  <div class="modal-backdrop hidden" id="modalBackdrop">
    <div class="modal" role="dialog" aria-modal="true" aria-labelledby="modalTitle">
      <div class="modal-head"><h3 id="modalTitle">Xác nhận</h3><button class="icon-button" id="modalClose" aria-label="Đóng">×</button></div>
      <div class="modal-body" id="modalBody"></div>
      <div class="modal-actions"><button class="button secondary" id="modalCancel">Hủy</button><button class="button" id="modalConfirm">Xác nhận</button></div>
    </div>
  </div>

  <script src="/app.js"></script>
</body>
</html>
)WEB_INDEX_7F3A";

const char STYLES_CSS[] PROGMEM = R"WEB_STYLE_8B2C(:root {
  --bg: #07111f;
  --bg-elevated: #0b1728;
  --panel: rgba(15, 29, 48, 0.93);
  --panel-strong: #11223a;
  --panel-soft: #0c1a2d;
  --border: rgba(148, 163, 184, 0.16);
  --border-strong: rgba(148, 163, 184, 0.28);
  --text: #edf4ff;
  --text-muted: #91a3ba;
  --text-dim: #667992;
  --blue: #4ea5ff;
  --cyan: #34d4df;
  --green: #35d07f;
  --yellow: #f4c452;
  --orange: #ff9a45;
  --red: #ff5d6c;
  --violet: #9b7cff;
  --sidebar-width: 270px;
  --topbar-height: 82px;
  --radius-lg: 18px;
  --radius-md: 13px;
  --shadow: 0 18px 60px rgba(0, 0, 0, 0.28);
  color-scheme: dark;
}

html[data-theme="light"] {
  --bg: #eef3f8;
  --bg-elevated: #f7f9fc;
  --panel: rgba(255, 255, 255, 0.96);
  --panel-strong: #ffffff;
  --panel-soft: #f4f7fb;
  --border: rgba(30, 41, 59, 0.12);
  --border-strong: rgba(30, 41, 59, 0.22);
  --text: #142033;
  --text-muted: #5d6b7e;
  --text-dim: #7f8b9d;
  --shadow: 0 16px 45px rgba(50, 65, 90, 0.12);
  color-scheme: light;
}

* { box-sizing: border-box; }
html, body { width: 100%; min-height: 100%; margin: 0; overflow-x: hidden; }
body {
  font-family: Inter, ui-sans-serif, system-ui, -apple-system, BlinkMacSystemFont, "Segoe UI", sans-serif;
  background:
    radial-gradient(circle at 12% 0%, rgba(78, 165, 255, 0.11), transparent 33%),
    radial-gradient(circle at 90% 8%, rgba(155, 124, 255, 0.08), transparent 28%),
    var(--bg);
  color: var(--text);
  line-height: 1.5;
  -webkit-font-smoothing: antialiased;
}
button, input, select, textarea { font: inherit; }
button { cursor: pointer; }
button:focus-visible, input:focus-visible, select:focus-visible, textarea:focus-visible {
  outline: 3px solid rgba(78, 165, 255, 0.32);
  outline-offset: 2px;
}
.hidden { display: none !important; }

.app-shell { display: flex; min-height: 100vh; }
.sidebar {
  position: fixed;
  inset: 0 auto 0 0;
  width: var(--sidebar-width);
  z-index: 40;
  display: flex;
  flex-direction: column;
  background: linear-gradient(180deg, rgba(9, 22, 38, 0.98), rgba(7, 17, 31, 0.98));
  border-right: 1px solid var(--border);
  backdrop-filter: blur(18px);
}
html[data-theme="light"] .sidebar { background: rgba(255, 255, 255, 0.97); }
.brand { min-height: var(--topbar-height); padding: 18px; display: flex; align-items: center; gap: 12px; border-bottom: 1px solid var(--border); }
.brand-mark { width: 42px; height: 42px; border-radius: 13px; display: grid; place-items: center; background: linear-gradient(145deg, rgba(78,165,255,.25), rgba(52,212,223,.11)); border: 1px solid rgba(78,165,255,.28); flex: 0 0 auto; }
.brand-mark svg { width: 27px; fill: none; stroke: var(--blue); stroke-width: 2.3; stroke-linecap: round; stroke-linejoin: round; }
.brand-copy { min-width: 0; display: flex; flex-direction: column; }
.brand-copy strong { font-size: 1rem; letter-spacing: .01em; white-space: nowrap; }
.brand-copy span { color: var(--text-muted); font-size: .75rem; white-space: nowrap; }
.sidebar-close { display: none; margin-left: auto; }
.nav-list { display: flex; flex-direction: column; gap: 5px; padding: 18px 12px; overflow-y: auto; }
.nav-item {
  width: 100%; min-height: 47px; border: 0; border-radius: 12px; background: transparent; color: var(--text-muted);
  display: grid; grid-template-columns: 30px 1fr auto; align-items: center; gap: 8px; padding: 0 13px; text-align: left; transition: .18s ease;
}
.nav-item:hover { color: var(--text); background: rgba(78,165,255,.08); }
.nav-item.active { color: #fff; background: linear-gradient(100deg, rgba(52,126,255,.25), rgba(52,212,223,.09)); box-shadow: inset 3px 0 0 var(--blue); }
html[data-theme="light"] .nav-item.active { color: #173c69; }
.nav-icon { width: 27px; font-weight: 800; font-size: 1.05rem; text-align: center; }
.nav-badge { min-width: 22px; height: 22px; border-radius: 50px; display: grid; place-items: center; background: var(--red); color: #fff; font-size: .7rem; font-weight: 800; }
.sidebar-footer { margin-top: auto; padding: 14px; border-top: 1px solid var(--border); }
.mini-status { display: flex; align-items: center; gap: 10px; padding: 12px; background: var(--panel-soft); border: 1px solid var(--border); border-radius: 13px; }
.mini-status > div { min-width: 0; display: flex; flex-direction: column; }
.mini-status strong { font-size: .84rem; }
.mini-status span:not(.status-dot) { color: var(--text-muted); font-size: .7rem; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
.firmware-label { display: block; color: var(--text-dim); font-size: .68rem; padding: 10px 4px 0; }
.status-dot { width: 8px; height: 8px; border-radius: 50%; flex: 0 0 auto; background: var(--text-dim); box-shadow: 0 0 0 4px rgba(148,163,184,.09); }
.status-dot.online { background: var(--green); box-shadow: 0 0 0 4px rgba(53,208,127,.12), 0 0 12px rgba(53,208,127,.5); }
.status-dot.warning { background: var(--orange); box-shadow: 0 0 0 4px rgba(255,154,69,.12); }
.status-dot.offline { background: var(--red); box-shadow: 0 0 0 4px rgba(255,93,108,.11); }
.sidebar-backdrop { display: none; position: fixed; inset: 0; z-index: 35; background: rgba(0,0,0,.55); }

.workspace { width: calc(100% - var(--sidebar-width)); min-width: 0; margin-left: var(--sidebar-width); }
.topbar {
  height: var(--topbar-height); position: sticky; top: 0; z-index: 30; display: flex; align-items: center; justify-content: space-between; gap: 16px;
  padding: 0 28px; background: rgba(7,17,31,.82); border-bottom: 1px solid var(--border); backdrop-filter: blur(18px);
}
html[data-theme="light"] .topbar { background: rgba(247,249,252,.88); }
.topbar-left, .topbar-actions { display: flex; align-items: center; gap: 11px; min-width: 0; }
.page-heading { min-width: 0; }
.page-heading h1 { margin: 0; font-size: 1.14rem; font-weight: 800; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.page-heading p { margin: 2px 0 0; color: var(--text-muted); font-size: .75rem; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; }
.icon-button { width: 39px; height: 39px; border-radius: 11px; border: 1px solid var(--border); background: var(--panel-soft); color: var(--text); display: grid; place-items: center; font-size: 1.05rem; transition: .18s ease; }
.icon-button:hover { border-color: var(--border-strong); transform: translateY(-1px); }
.menu-button { display: none; }
.connection-pill { min-height: 39px; display: flex; align-items: center; gap: 7px; padding: 0 11px; border-radius: 11px; background: var(--panel-soft); border: 1px solid var(--border); color: var(--text-muted); font-size: .72rem; }
.connection-pill strong { color: var(--text); font-size: .67rem; letter-spacing: .04em; }

.content-scroll { min-height: calc(100vh - var(--topbar-height)); overflow-x: hidden; padding: 24px 28px 36px; }
.page { display: none; min-width: 0; animation: page-in .2s ease; }
.page.active { display: block; }
@keyframes page-in { from { opacity: 0; transform: translateY(5px); } to { opacity: 1; transform: none; } }

.status-hero { position: relative; overflow: hidden; display: grid; grid-template-columns: 1.55fr 1fr; gap: 24px; padding: 24px; border: 1px solid var(--border); border-radius: var(--radius-lg); box-shadow: var(--shadow); background: linear-gradient(115deg, rgba(65,85,115,.21), rgba(10,24,42,.94)); }
.status-hero::after { content: ""; position: absolute; width: 340px; height: 340px; right: -120px; top: -180px; border-radius: 50%; background: radial-gradient(circle, rgba(255,255,255,.11), transparent 67%); pointer-events: none; }
.status-hero.state-safe { border-color: rgba(53,208,127,.32); background: linear-gradient(115deg, rgba(16,86,63,.62), rgba(10,24,42,.95)); }
.status-hero.state-strong { border-color: rgba(255,154,69,.38); background: linear-gradient(115deg, rgba(114,60,22,.66), rgba(10,24,42,.95)); }
.status-hero.state-danger { border-color: rgba(255,93,108,.42); background: linear-gradient(115deg, rgba(113,30,42,.72), rgba(10,24,42,.96)); animation: danger-pulse 2.6s ease-in-out infinite; }
.status-hero.state-stopped { border-color: rgba(78,165,255,.28); background: linear-gradient(115deg, rgba(25,62,101,.62), rgba(10,24,42,.95)); }
.status-hero.state-offline { border-color: rgba(148,163,184,.22); }
@keyframes danger-pulse { 0%,100% { box-shadow: var(--shadow); } 50% { box-shadow: 0 0 0 1px rgba(255,93,108,.25), 0 20px 65px rgba(255,36,68,.15); } }
.eyebrow { color: var(--blue); font-size: .66rem; font-weight: 900; letter-spacing: .14em; }
.status-hero .eyebrow { color: rgba(255,255,255,.67); }
.hero-state-row { display: flex; align-items: center; gap: 17px; margin-top: 8px; }
.hero-state-icon { width: 53px; height: 53px; border-radius: 16px; display: grid; place-items: center; background: rgba(255,255,255,.09); border: 1px solid rgba(255,255,255,.13); font-size: 1.5rem; font-weight: 900; }
.hero-state-row h2 { margin: 0; font-size: clamp(1.5rem, 3vw, 2.35rem); line-height: 1.1; letter-spacing: -.02em; }
.hero-state-row p { margin: 7px 0 0; color: rgba(235,244,255,.72); max-width: 700px; }
.hero-recommendation { align-self: stretch; display: flex; flex-direction: column; justify-content: center; gap: 5px; padding: 18px; border-radius: 14px; background: rgba(2,8,16,.23); border: 1px solid rgba(255,255,255,.09); min-width: 0; }
.recommendation-label { color: rgba(255,255,255,.57); font-size: .7rem; text-transform: uppercase; letter-spacing: .08em; }
.hero-recommendation strong { font-size: .95rem; overflow-wrap: anywhere; }
.hero-recommendation > span:last-child { color: rgba(255,255,255,.55); font-size: .72rem; margin-top: 7px; }

.metric-grid { display: grid; gap: 14px; margin-top: 16px; }
.metric-grid-primary { grid-template-columns: repeat(4, minmax(0, 1fr)); }
.metric-grid-secondary { grid-template-columns: repeat(6, minmax(0, 1fr)); }
.metric-card, .compact-card, .panel { background: var(--panel); border: 1px solid var(--border); box-shadow: 0 9px 30px rgba(0,0,0,.11); }
.metric-card { min-height: 155px; border-radius: var(--radius-lg); padding: 18px; position: relative; overflow: hidden; }
.metric-card::before { content: ""; position: absolute; inset: 0 auto 0 0; width: 3px; background: var(--blue); }
.metric-card.accent-violet::before { background: var(--violet); }
.metric-card.accent-cyan::before { background: var(--cyan); }
.metric-card.accent-green::before { background: var(--green); }
.metric-head { display: flex; align-items: center; justify-content: space-between; gap: 8px; color: var(--text-muted); font-size: .78rem; font-weight: 700; }
.metric-icon { color: var(--blue); font-size: 1.1rem; }
.metric-value { display: flex; align-items: baseline; gap: 7px; margin-top: 13px; }
.metric-value strong { font-size: clamp(1.7rem, 2.5vw, 2.35rem); line-height: 1; }
.metric-value span { color: var(--text-muted); font-size: .76rem; }
.metric-foot { display: flex; justify-content: space-between; gap: 8px; margin-top: 20px; padding-top: 10px; border-top: 1px solid var(--border); font-size: .68rem; color: var(--text-muted); }
.metric-foot strong { color: var(--text); white-space: nowrap; }
.health-ring-wrap { display: flex; align-items: center; gap: 13px; margin-top: 12px; }
.health-ring { --score: 0%; width: 69px; height: 69px; flex: 0 0 auto; border-radius: 50%; display: grid; place-items: center; position: relative; background: conic-gradient(var(--cyan) var(--score), rgba(148,163,184,.13) 0); }
.health-ring::before { content: ""; position: absolute; inset: 7px; border-radius: 50%; background: var(--panel-strong); }
.health-ring span, .health-ring small { position: relative; z-index: 1; }
.health-ring span { font-size: 1.2rem; font-weight: 900; transform: translateX(-3px); }
.health-ring small { position: absolute; left: 43px; top: 28px; font-size: .62rem; color: var(--text-muted); }
.health-copy { display: flex; min-width: 0; flex-direction: column; }
.health-copy strong { font-size: .82rem; }
.health-copy span { color: var(--text-muted); font-size: .67rem; margin-top: 4px; }
.network-summary { display: flex; align-items: baseline; gap: 8px; margin-top: 17px; }
.network-summary strong { font-size: 2rem; }
.network-summary span { color: var(--text-muted); font-size: .72rem; }
.compact-card { min-width: 0; border-radius: 14px; padding: 14px; display: grid; grid-template-columns: 1fr auto; align-items: end; gap: 4px 8px; }
.compact-card > span { grid-column: 1 / -1; color: var(--text-muted); font-size: .7rem; }
.compact-card strong { font-size: 1.12rem; overflow: hidden; text-overflow: ellipsis; }
.compact-card small { color: var(--text-dim); font-size: .62rem; white-space: nowrap; }

.chart-grid { display: grid; gap: 16px; margin-top: 16px; }
.chart-grid.two-columns { grid-template-columns: repeat(2, minmax(0, 1fr)); }
.chart-grid.one-column { grid-template-columns: 1fr; }
.panel { border-radius: var(--radius-lg); min-width: 0; }
.chart-panel { padding: 18px; }
.panel-head { display: flex; justify-content: space-between; align-items: flex-start; gap: 14px; margin-bottom: 12px; }
.panel-head h3 { margin: 2px 0 0; font-size: .98rem; }
.panel-head p { margin: 4px 0 0; color: var(--text-muted); font-size: .72rem; }
.panel-actions { display: flex; gap: 8px; }
.panel-note { color: var(--text-muted); font-size: .68rem; }
.live-chip { display: flex; align-items: center; gap: 6px; border: 1px solid rgba(53,208,127,.24); color: var(--green); background: rgba(53,208,127,.08); border-radius: 999px; padding: 4px 8px; font-size: .6rem; font-weight: 900; }
.live-chip span { width: 6px; height: 6px; border-radius: 50%; background: var(--green); animation: live-blink 1.4s infinite; }
@keyframes live-blink { 50% { opacity: .35; } }
.chart-wrap { position: relative; width: 100%; height: 235px; min-width: 0; }
.large-chart .chart-wrap { height: 315px; }
.chart-wrap canvas { display: block; width: 100%; height: 100%; }
.chart-tooltip { position: absolute; pointer-events: none; z-index: 5; opacity: 0; transform: translate(-50%, calc(-100% - 12px)); padding: 7px 9px; border-radius: 9px; color: #eef5ff; background: rgba(5,12,22,.94); border: 1px solid rgba(255,255,255,.12); box-shadow: 0 10px 25px rgba(0,0,0,.26); font-size: .65rem; white-space: nowrap; transition: opacity .08s; }
.chart-tooltip.visible { opacity: 1; }
.chart-legend { display: flex; gap: 14px; flex-wrap: wrap; margin-top: 7px; color: var(--text-muted); font-size: .65rem; }
.chart-legend span { display: flex; align-items: center; gap: 6px; }
.legend-line, .legend-dash { width: 18px; height: 2px; display: inline-block; background: var(--blue); }
.legend-line.violet { background: var(--violet); }
.legend-dash { background: repeating-linear-gradient(90deg, var(--orange) 0 4px, transparent 4px 7px); }
.legend-dash.red { background: repeating-linear-gradient(90deg, var(--red) 0 4px, transparent 4px 7px); }
.system-strip { display: grid; grid-template-columns: repeat(5, minmax(0, 1fr)); gap: 0; margin-top: 16px; overflow: hidden; }
.system-strip > div { padding: 14px 16px; border-right: 1px solid var(--border); min-width: 0; }
.system-strip > div:last-child { border-right: 0; }
.system-strip span { display: block; color: var(--text-muted); font-size: .65rem; }
.system-strip strong { display: block; margin-top: 3px; font-size: .78rem; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }

.page-toolbar { display: flex; align-items: flex-end; justify-content: space-between; gap: 20px; margin-bottom: 18px; }
.page-toolbar h2 { margin: 4px 0; font-size: 1.45rem; }
.page-toolbar p { margin: 0; color: var(--text-muted); font-size: .8rem; }
.toolbar-controls { display: flex; align-items: flex-end; gap: 9px; flex-wrap: wrap; justify-content: flex-end; }
.toolbar-controls label, .filter-control { color: var(--text-muted); font-size: .66rem; display: flex; flex-direction: column; gap: 4px; }
select, input, textarea { color: var(--text); background: var(--panel-soft); border: 1px solid var(--border-strong); border-radius: 10px; padding: 10px 11px; min-width: 0; }
select { min-width: 130px; }
.button { min-height: 39px; border: 1px solid rgba(78,165,255,.38); border-radius: 10px; padding: 0 14px; color: #fff; background: linear-gradient(135deg, #2f83e9, #3567d9); font-size: .74rem; font-weight: 800; box-shadow: 0 7px 18px rgba(47,131,233,.17); }
.button:hover { filter: brightness(1.08); }
.button.secondary { color: var(--text); background: var(--panel-soft); border-color: var(--border-strong); box-shadow: none; }
.button.danger { background: rgba(255,93,108,.12); color: var(--red); border-color: rgba(255,93,108,.28); box-shadow: none; }
.signal-toggles { display: flex; gap: 11px; flex-wrap: wrap; }
.signal-toggles label { display: flex; align-items: center; gap: 5px; color: var(--text-muted); font-size: .68rem; }
.signal-toggles input { min-width: auto; accent-color: var(--blue); }
.toggle-dot { width: 8px; height: 8px; border-radius: 50%; background: var(--blue); }
.toggle-dot.y { background: var(--cyan); }
.toggle-dot.z { background: var(--violet); }


.history-title-row { display: flex; align-items: center; gap: 9px; flex-wrap: wrap; }
.history-source-badge { display: inline-flex; align-items: center; min-height: 24px; padding: 0 9px; border-radius: 999px; border: 1px solid var(--border); font-size: .63rem; font-weight: 900; letter-spacing: .08em; }
.history-source-badge.sql { color: var(--green); background: rgba(53,208,127,.1); border-color: rgba(53,208,127,.28); }
.history-source-badge.session { color: var(--orange); background: rgba(255,154,69,.1); border-color: rgba(255,154,69,.28); }
.history-sync-line { display: flex; align-items: center; gap: 8px; flex-wrap: wrap; margin: -4px 0 16px; padding: 10px 13px; border: 1px solid var(--border); border-radius: 12px; background: var(--panel-soft); color: var(--text-muted); font-size: .7rem; }
.history-sync-line strong { color: var(--text); }
.history-table-scroll { max-height: 620px; overflow: auto; }
.history-table-scroll thead th { position: sticky; top: 0; z-index: 2; background: var(--panel-strong); }

.summary-grid { display: grid; grid-template-columns: repeat(5, minmax(0,1fr)); gap: 13px; margin-bottom: 16px; }
.summary-grid article { padding: 16px; border: 1px solid var(--border); border-radius: 14px; background: var(--panel); }
.summary-grid span { display: block; color: var(--text-muted); font-size: .7rem; }
.summary-grid strong { display: block; font-size: 1.35rem; margin-top: 5px; }
.table-panel { overflow: hidden; }
.table-panel .panel-head { padding: 17px 18px 4px; }
.table-scroll { overflow: auto; max-width: 100%; }
table { width: 100%; border-collapse: collapse; min-width: 930px; }
th, td { padding: 12px 14px; border-top: 1px solid var(--border); text-align: left; font-size: .71rem; vertical-align: middle; }
th { position: sticky; top: 0; z-index: 1; background: var(--panel-strong); color: var(--text-muted); font-weight: 800; white-space: nowrap; }
td { color: var(--text); }
tbody tr:hover { background: rgba(78,165,255,.045); }
.empty-row td { text-align: center; color: var(--text-muted); padding: 35px; }
.state-tag, .severity-tag { display: inline-flex; align-items: center; gap: 5px; padding: 4px 8px; border-radius: 999px; font-size: .62rem; font-weight: 900; white-space: nowrap; }
.state-tag.safe { background: rgba(53,208,127,.11); color: var(--green); }
.state-tag.strong { background: rgba(255,154,69,.11); color: var(--orange); }
.state-tag.danger { background: rgba(255,93,108,.12); color: var(--red); }
.state-tag.stopped { background: rgba(78,165,255,.11); color: var(--blue); }
.state-tag.offline { background: rgba(148,163,184,.12); color: var(--text-muted); }
.severity-tag.critical { background: rgba(255,93,108,.12); color: var(--red); }
.severity-tag.warning { background: rgba(255,154,69,.11); color: var(--orange); }
.severity-tag.info { background: rgba(78,165,255,.11); color: var(--blue); }
.table-button { border: 1px solid var(--border-strong); background: var(--panel-soft); color: var(--text); border-radius: 8px; padding: 5px 8px; font-size: .64rem; }
.table-button:disabled { opacity: .5; cursor: default; }

.network-flow-panel { padding: 18px; }
.network-flow { display: grid; grid-template-columns: minmax(120px,1fr) 90px minmax(120px,1fr) 90px minmax(120px,1fr) 90px minmax(120px,1fr); align-items: center; gap: 8px; padding: 18px 2px 5px; }
.flow-node { min-height: 118px; border: 1px solid var(--border); border-radius: 14px; background: var(--panel-soft); display: flex; align-items: center; justify-content: center; flex-direction: column; gap: 4px; text-align: center; padding: 13px; position: relative; }
.flow-node::after { content: ""; position: absolute; right: 9px; top: 9px; width: 7px; height: 7px; border-radius: 50%; background: var(--text-dim); }
.flow-node.online::after { background: var(--green); box-shadow: 0 0 10px var(--green); }
.flow-node.warning::after { background: var(--orange); }
.flow-node.offline::after { background: var(--red); }
.flow-icon { font-size: 1.45rem; color: var(--blue); }
.flow-node strong { font-size: .75rem; }
.flow-node small { color: var(--text-muted); font-size: .63rem; }
.flow-link { display: flex; flex-direction: column; align-items: center; gap: 4px; color: var(--text-muted); font-size: .58rem; text-align: center; }
.flow-link span { width: 100%; height: 2px; background: linear-gradient(90deg, rgba(78,165,255,.15), var(--blue), rgba(78,165,255,.15)); position: relative; overflow: hidden; }
.flow-link span::after { content: ""; position: absolute; top: -2px; width: 6px; height: 6px; border-radius: 50%; background: var(--cyan); animation: packet 1.6s linear infinite; }
@keyframes packet { from { left: -6px; } to { left: 100%; } }
.network-card-grid { display: grid; grid-template-columns: repeat(4, minmax(0,1fr)); gap: 13px; margin-top: 16px; }
.info-card { padding: 16px; }
.info-card > span { color: var(--text-muted); font-size: .68rem; }
.info-card > strong { display: block; font-size: 1.2rem; margin-top: 5px; overflow: hidden; text-overflow: ellipsis; white-space: nowrap; }
.info-card > small { color: var(--text-dim); font-size: .62rem; }
.diagnostics-panel { padding: 18px; }
.diagnostic-row { display: flex; justify-content: space-between; align-items: center; gap: 14px; padding: 11px 0; border-top: 1px solid var(--border); font-size: .74rem; }
.status-text { font-size: .63rem; color: var(--red); }
.status-text.online { color: var(--green); }
.status-text.warning { color: var(--orange); }
.status-text.neutral { color: var(--text-dim); }

.config-layout { display: grid; grid-template-columns: repeat(2, minmax(0,1fr)); gap: 15px; }
.config-section { padding: 18px; }
.form-grid { display: grid; grid-template-columns: repeat(2, minmax(0,1fr)); gap: 13px; }
.form-grid label { min-width: 0; color: var(--text-muted); font-size: .69rem; display: flex; flex-direction: column; gap: 5px; }
.form-grid input { width: 100%; }
.callout { margin-top: 14px; padding: 11px 12px; border-radius: 10px; font-size: .69rem; }
.callout.info { color: #b9d9ff; background: rgba(78,165,255,.09); border: 1px solid rgba(78,165,255,.2); }
.readonly-grid { display: grid; grid-template-columns: repeat(2,minmax(0,1fr)); gap: 10px; }
.readonly-grid > div { padding: 11px; border: 1px solid var(--border); border-radius: 10px; background: var(--panel-soft); }
.readonly-grid span { display: block; color: var(--text-muted); font-size: .64rem; }
.readonly-grid strong { display: block; font-size: .75rem; margin-top: 3px; }
.config-actions { grid-column: 1 / -1; display: flex; justify-content: flex-end; gap: 9px; flex-wrap: wrap; }

.about-hero { padding: 29px; border-radius: var(--radius-lg); border: 1px solid rgba(78,165,255,.21); background: linear-gradient(125deg, rgba(36,91,151,.31), rgba(14,28,47,.75)); }
.about-hero h2 { max-width: 900px; margin: 7px 0 10px; font-size: clamp(1.45rem,3vw,2.2rem); line-height: 1.2; }
.about-hero p { max-width: 850px; color: var(--text-muted); margin: 0; }
.about-grid { display: grid; grid-template-columns: repeat(2,minmax(0,1fr)); gap: 15px; margin-top: 16px; }
.about-grid .panel, .limitation-panel { padding: 20px; }
.about-grid h3, .limitation-panel h3 { margin: 0 0 10px; font-size: .95rem; }
.about-grid ul { margin: 0; padding-left: 18px; color: var(--text-muted); font-size: .78rem; }
.about-grid li { margin: 6px 0; }
.limitation-panel { margin-top: 16px; border-color: rgba(244,196,82,.23); }
.limitation-panel p { margin: 0; color: var(--text-muted); font-size: .78rem; }

.toast-region { position: fixed; top: 94px; right: 18px; z-index: 100; display: flex; flex-direction: column; gap: 9px; width: min(360px, calc(100vw - 36px)); }
.toast { padding: 13px 14px; border-radius: 12px; background: rgba(13,26,44,.97); border: 1px solid var(--border-strong); box-shadow: var(--shadow); display: flex; gap: 10px; animation: toast-in .22s ease; }
.toast::before { content: ""; width: 4px; border-radius: 4px; background: var(--blue); }
.toast.warning::before { background: var(--orange); }
.toast.danger::before { background: var(--red); }
.toast.success::before { background: var(--green); }
.toast > div { min-width: 0; }
.toast strong { display: block; font-size: .78rem; }
.toast span { display: block; color: var(--text-muted); font-size: .68rem; margin-top: 2px; overflow-wrap: anywhere; }
@keyframes toast-in { from { opacity: 0; transform: translateX(12px); } to { opacity: 1; transform: none; } }
.modal-backdrop { position: fixed; inset: 0; z-index: 110; display: grid; place-items: center; padding: 18px; background: rgba(0,0,0,.62); backdrop-filter: blur(5px); }
.modal { width: min(480px,100%); max-height: calc(100vh - 36px); overflow: auto; border: 1px solid var(--border-strong); border-radius: 16px; background: var(--panel-strong); box-shadow: var(--shadow); }
.modal-head { display: flex; justify-content: space-between; align-items: center; padding: 16px 17px; border-bottom: 1px solid var(--border); }
.modal-head h3 { margin: 0; font-size: .95rem; }
.modal-body { padding: 17px; color: var(--text-muted); font-size: .78rem; }
.modal-body textarea { width: 100%; min-height: 100px; margin-top: 10px; resize: vertical; }
.modal-actions { display: flex; justify-content: flex-end; gap: 9px; padding: 0 17px 17px; }

@media (max-width: 1260px) {
  .metric-grid-primary { grid-template-columns: repeat(2,minmax(0,1fr)); }
  .metric-grid-secondary { grid-template-columns: repeat(3,minmax(0,1fr)); }
  .network-card-grid { grid-template-columns: repeat(2,minmax(0,1fr)); }
  .network-flow { grid-template-columns: repeat(4,minmax(135px,1fr)); overflow-x: auto; padding-bottom: 12px; }
  .flow-link { min-width: 80px; }
}

@media (max-width: 980px) {
  :root { --topbar-height: 72px; }
  .sidebar { transform: translateX(-102%); transition: transform .22s ease; box-shadow: var(--shadow); }
  .sidebar.open { transform: translateX(0); }
  .sidebar-backdrop.open { display: block; }
  .sidebar-close, .menu-button { display: grid; }
  .workspace { width: 100%; margin-left: 0; }
  .topbar { padding: 0 18px; }
  .content-scroll { padding: 20px 18px 30px; }
  .status-hero { grid-template-columns: 1fr; }
  .chart-grid.two-columns { grid-template-columns: 1fr; }
  .system-strip { grid-template-columns: repeat(3,minmax(0,1fr)); }
  .system-strip > div { border-bottom: 1px solid var(--border); }
  .config-layout { grid-template-columns: 1fr; }
  .page-toolbar { align-items: flex-start; flex-direction: column; }
  .toolbar-controls { justify-content: flex-start; }
}

@media (max-width: 700px) {
  .optional-pill { display: none; }
  .page-heading p { display: none; }
  .topbar-actions .connection-pill span:not(.status-dot), .topbar-actions .connection-pill strong { font-size: .6rem; }
  .content-scroll { padding: 14px 12px 26px; }
  .status-hero { padding: 18px; gap: 15px; }
  .hero-state-row { align-items: flex-start; }
  .hero-state-icon { width: 45px; height: 45px; border-radius: 13px; }
  .hero-state-row h2 { font-size: 1.45rem; overflow-wrap: anywhere; }
  .metric-grid-primary, .metric-grid-secondary, .summary-grid, .network-card-grid { grid-template-columns: repeat(2,minmax(0,1fr)); }
  .metric-card { min-height: 145px; }
  .system-strip { grid-template-columns: repeat(2,minmax(0,1fr)); }
  .about-grid { grid-template-columns: 1fr; }
  .form-grid, .readonly-grid { grid-template-columns: 1fr; }
  .chart-wrap { height: 215px; }
  .large-chart .chart-wrap { height: 260px; }
  .panel-head { flex-direction: column; }
  .signal-toggles { width: 100%; }
}

@media (max-width: 440px) {
  .metric-grid-primary, .metric-grid-secondary, .summary-grid, .network-card-grid { grid-template-columns: 1fr; }
  .system-strip { grid-template-columns: 1fr; }
  .system-strip > div { border-right: 0; }
  .topbar { padding: 0 10px; }
  .page-heading h1 { font-size: .95rem; }
  .connection-pill { padding: 0 8px; }
  .toolbar-controls { width: 100%; }
  .toolbar-controls > * { flex: 1 1 auto; }
  .toolbar-controls label select { width: 100%; }
  .config-actions { justify-content: stretch; }
  .config-actions .button { flex: 1 1 100%; }
}

@media (prefers-reduced-motion: reduce) {
  *, *::before, *::after { animation-duration: .01ms !important; animation-iteration-count: 1 !important; transition-duration: .01ms !important; }
}
.realtime-details { margin-top: 16px; grid-template-columns: repeat(4, minmax(0, 1fr)); }
.fft-placeholder { margin-top: 16px; padding: 18px; display: flex; align-items: center; gap: 15px; border-style: dashed; }
.fft-placeholder h3 { margin: 0 0 4px; font-size: .9rem; }
.fft-placeholder p { margin: 0; color: var(--text-muted); font-size: .73rem; }
.fft-icon { width: 50px; height: 50px; flex: 0 0 auto; border-radius: 13px; display: grid; place-items: center; color: var(--violet); background: rgba(155,124,255,.1); border: 1px solid rgba(155,124,255,.22); font-size: .75rem; font-weight: 900; letter-spacing: .08em; }
@media (max-width: 980px) { .realtime-details { grid-template-columns: repeat(2, minmax(0,1fr)); } }
@media (max-width: 440px) { .realtime-details { grid-template-columns: 1fr; } .fft-placeholder { align-items: flex-start; } }
)WEB_STYLE_8B2C";

const char APP_JS[] PROGMEM = R"WEB_SCRIPT_9D4E((() => {
  'use strict';

  const $ = (selector, root = document) => root.querySelector(selector);
  const $$ = (selector, root = document) => [...root.querySelectorAll(selector)];
  const byId = (id) => document.getElementById(id);

  const COLORS = {
    blue: '#4ea5ff', cyan: '#34d4df', green: '#35d07f',
    orange: '#ff9a45', red: '#ff5d6c', violet: '#9b7cff', grid: 'rgba(145,163,186,.14)'
  };

  const STATE_META = {
    STOPPED: { label: 'MOTOR ĐANG DỪNG', short: 'Dừng', icon: '■', css: 'stopped' },
    SAFE: { label: 'AN TOÀN', short: 'An toàn', icon: '✓', css: 'safe' },
    STRONG: { label: 'RUNG MẠNH', short: 'Rung mạnh', icon: '!', css: 'strong' },
    DANGER: { label: 'NGUY HIỂM', short: 'Nguy hiểm', icon: '⚠', css: 'danger' },
    OFFLINE: { label: 'MẤT KẾT NỐI', short: 'Offline', icon: '×', css: 'offline' }
  };

  const DEFAULT_CONFIG = {
    rpmStrongEnter: 325, rpmStrongExit: 310, rpmDangerEnter: 500, rpmDangerExit: 480,
    rmsStrongEnter: 2.6, rmsStrongExit: 2.3, rmsDangerEnter: 11.2, rmsDangerExit: 10.5,
    stoppedRpm: 10, strongConfirmWindows: 3, dangerConfirmWindows: 2, recoveryConfirmWindows: 5
  };

  const SQL_HISTORY_API = 'http://192.168.4.2:1880/api/telemetry/latest?limit=1000';

  const app = {
    ws: null,
    wsState: 'OFFLINE',
    reconnectAttempt: 0,
    reconnectTimer: null,
    heartbeatTimer: null,
    lastTelemetryAt: 0,
    everReceived: false,
    offlineAlertRaised: false,
    telemetry: null,
    currentState: 'OFFLINE',
    previousMotorState: null,
    history: [],
    sqlHistory: [],
    historySource: 'SESSION',
    sqlHistoryLoading: false,
    sqlHistoryLastSync: null,
    maxHistory: 3600,
    chartPaused: false,
    chartSnapshot: null,
    displayPoints: 60,
    alerts: loadAlerts(),
    config: { ...DEFAULT_CONFIG },
    lastSequence: null,
    receivedPackets: 0,
    lostPackets: 0,
    receivedBytes: 0,
    startedAt: Date.now(),
    rtt: null,
    latencyHistory: [],
    activePage: 'overview',
    charts: []
  };

  function safeNumber(value, fallback = null) {
    if (value === null || value === undefined || value === '') return fallback;
    const number = Number(value);
    return Number.isFinite(number) ? number : fallback;
  }

  function formatNumber(value, digits = 2) {
    const number = safeNumber(value);
    if (number === null) return '--';
    return number.toLocaleString('vi-VN', { minimumFractionDigits: digits, maximumFractionDigits: digits });
  }

  function formatInteger(value) {
    const number = safeNumber(value);
    return number === null ? '--' : Math.round(number).toLocaleString('vi-VN');
  }

  function formatBytes(bytes) {
    const n = safeNumber(bytes);
    if (n === null) return '--';
    if (n < 1024) return `${n.toFixed(0)} B`;
    if (n < 1024 * 1024) return `${(n / 1024).toFixed(1)} KB`;
    return `${(n / 1024 / 1024).toFixed(2)} MB`;
  }

  function formatDuration(seconds) {
    const total = Math.max(0, Math.floor(safeNumber(seconds, 0)));
    const days = Math.floor(total / 86400);
    const hours = Math.floor((total % 86400) / 3600);
    const minutes = Math.floor((total % 3600) / 60);
    const secs = total % 60;
    if (days) return `${days} ngày ${hours} giờ`;
    if (hours) return `${hours} giờ ${minutes} phút`;
    if (minutes) return `${minutes} phút ${secs} giây`;
    return `${secs} giây`;
  }

  function formatTime(timestamp) {
    return new Date(timestamp).toLocaleTimeString('vi-VN', { hour12: false });
  }

  function formatDateTime(timestamp) {
    return new Date(timestamp).toLocaleString('vi-VN', { hour12: false });
  }

  function escapeHtml(value) {
    return String(value ?? '')
      .replaceAll('&', '&amp;').replaceAll('<', '&lt;').replaceAll('>', '&gt;')
      .replaceAll('"', '&quot;').replaceAll("'", '&#039;');
  }

  function setText(id, value) {
    const node = byId(id);
    if (node && node.textContent !== String(value)) node.textContent = value;
  }

  function validateTelemetry(data) {
    if (!data || data.type !== 'telemetry') return false;
    const required = [data.rpm, data.sequence, data.espMs, data.vibration?.rmsX,
      data.vibration?.rmsY, data.vibration?.rmsZ, data.vibration?.resultantRms];
    return required.every((value) => Number.isFinite(Number(value))) &&
      typeof data.health?.state === 'string';
  }

  class LineChart {
    constructor(canvasId, tooltipId, options) {
      this.canvas = byId(canvasId);
      this.tooltip = byId(tooltipId);
      this.options = options;
      this.visible = new Set(options.series.map((series) => series.key));
      this.ctx = this.canvas.getContext('2d');
      this.lastGeometry = null;
      this.resizeObserver = new ResizeObserver(() => this.draw());
      this.resizeObserver.observe(this.canvas.parentElement);
      this.canvas.addEventListener('mousemove', (event) => this.handlePointer(event));
      this.canvas.addEventListener('mouseleave', () => this.tooltip?.classList.remove('visible'));
    }

    setVisible(key, isVisible) {
      isVisible ? this.visible.add(key) : this.visible.delete(key);
      this.draw();
    }

    getData() {
      const source = app.chartPaused && app.chartSnapshot ? app.chartSnapshot : app.history;
      return source.slice(-app.displayPoints);
    }

    resize() {
      const rect = this.canvas.getBoundingClientRect();
      const dpr = Math.min(window.devicePixelRatio || 1, 2);
      const width = Math.max(260, Math.floor(rect.width));
      const height = Math.max(180, Math.floor(rect.height));
      if (this.canvas.width !== width * dpr || this.canvas.height !== height * dpr) {
        this.canvas.width = width * dpr;
        this.canvas.height = height * dpr;
      }
      this.ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      return { width, height };
    }

    draw() {
      if (!this.canvas.isConnected) return;
      const { width, height } = this.resize();
      const ctx = this.ctx;
      ctx.clearRect(0, 0, width, height);

      const styles = getComputedStyle(document.documentElement);
      const textColor = styles.getPropertyValue('--text-muted').trim() || '#91a3ba';
      const data = this.options.dataProvider ? this.options.dataProvider() : this.getData();
      const margin = { left: 47, right: 14, top: 14, bottom: 28 };
      const plotWidth = width - margin.left - margin.right;
      const plotHeight = height - margin.top - margin.bottom;

      const activeSeries = this.options.series.filter((series) => this.visible.has(series.key));
      const values = [];
      data.forEach((point) => activeSeries.forEach((series) => {
        const value = safeNumber(point[series.key]);
        if (value !== null) values.push(value);
      }));
      (this.options.thresholds || []).forEach((threshold) => values.push(threshold.value));

      let yMin = this.options.yMin ?? 0;
      let yMax = this.options.yMax ?? Math.max(...values, 1);
      if (this.options.dynamicMax !== false) yMax = Math.max(yMax * 1.12, 1);
      if (yMax <= yMin) yMax = yMin + 1;

      const xAt = (index) => margin.left + (data.length <= 1 ? plotWidth : index * plotWidth / (data.length - 1));
      const yAt = (value) => margin.top + plotHeight - ((value - yMin) / (yMax - yMin)) * plotHeight;

      ctx.font = '10px system-ui, sans-serif';
      ctx.textBaseline = 'middle';
      for (let i = 0; i <= 4; i += 1) {
        const y = margin.top + i * plotHeight / 4;
        const value = yMax - i * (yMax - yMin) / 4;
        ctx.strokeStyle = COLORS.grid;
        ctx.lineWidth = 1;
        ctx.beginPath(); ctx.moveTo(margin.left, y); ctx.lineTo(width - margin.right, y); ctx.stroke();
        ctx.fillStyle = textColor;
        ctx.textAlign = 'right';
        ctx.fillText(value.toFixed(value < 10 ? 1 : 0), margin.left - 7, y);
      }

      if (data.length > 0) {
        const labelIndexes = [...new Set([0, Math.floor((data.length - 1) / 2), data.length - 1])];
        ctx.fillStyle = textColor;
        ctx.textAlign = 'center';
        ctx.textBaseline = 'top';
        labelIndexes.forEach((index) => ctx.fillText(formatTime(data[index].receivedAt), xAt(index), height - margin.bottom + 8));
      }

      (this.options.bands || []).forEach((band) => {
        const top = yAt(Math.min(band.to, yMax));
        const bottom = yAt(Math.max(band.from, yMin));
        ctx.fillStyle = band.color;
        ctx.fillRect(margin.left, top, plotWidth, bottom - top);
      });

      (this.options.thresholds || []).forEach((threshold) => {
        if (threshold.value < yMin || threshold.value > yMax) return;
        const y = yAt(threshold.value);
        ctx.save();
        ctx.strokeStyle = threshold.color;
        ctx.setLineDash([5, 5]);
        ctx.beginPath(); ctx.moveTo(margin.left, y); ctx.lineTo(width - margin.right, y); ctx.stroke();
        ctx.restore();
      });

      activeSeries.forEach((series) => {
        ctx.strokeStyle = series.color;
        ctx.lineWidth = series.width || 2;
        ctx.lineJoin = 'round';
        ctx.lineCap = 'round';
        ctx.beginPath();
        let started = false;
        data.forEach((point, index) => {
          const value = safeNumber(point[series.key]);
          if (value === null) return;
          const x = xAt(index); const y = yAt(value);
          if (!started) { ctx.moveTo(x, y); started = true; } else ctx.lineTo(x, y);
        });
        ctx.stroke();

        if (data.length === 1) {
          const value = safeNumber(data[0][series.key]);
          if (value !== null) {
            ctx.fillStyle = series.color;
            ctx.beginPath(); ctx.arc(xAt(0), yAt(value), 3, 0, Math.PI * 2); ctx.fill();
          }
        }
      });

      if (!data.length) {
        ctx.fillStyle = textColor;
        ctx.font = '12px system-ui, sans-serif';
        ctx.textAlign = 'center'; ctx.textBaseline = 'middle';
        ctx.fillText('Đang chờ dữ liệu realtime…', margin.left + plotWidth / 2, margin.top + plotHeight / 2);
      }

      this.lastGeometry = { data, activeSeries, margin, plotWidth, plotHeight, xAt, yAt, width, height };
    }

    handlePointer(event) {
      const geometry = this.lastGeometry;
      if (!geometry || !geometry.data.length || !this.tooltip) return;
      const rect = this.canvas.getBoundingClientRect();
      const mouseX = event.clientX - rect.left;
      const ratio = (mouseX - geometry.margin.left) / geometry.plotWidth;
      const index = Math.max(0, Math.min(geometry.data.length - 1, Math.round(ratio * (geometry.data.length - 1))));
      const point = geometry.data[index];
      const lines = geometry.activeSeries.map((series) => `${series.label}: ${formatNumber(point[series.key], series.digits ?? 2)}`);
      this.tooltip.innerHTML = `<strong>${formatTime(point.receivedAt)}</strong><br>${lines.join('<br>')}`;
      this.tooltip.style.left = `${geometry.xAt(index)}px`;
      const firstValue = safeNumber(point[geometry.activeSeries[0]?.key], 0);
      this.tooltip.style.top = `${Math.max(48, geometry.yAt(firstValue))}px`;
      this.tooltip.classList.add('visible');
    }
  }

  function createCharts() {
    const rpmThresholds = [
      { value: app.config.rpmStrongEnter, color: COLORS.orange },
      { value: app.config.rpmDangerEnter, color: COLORS.red }
    ];
    const rmsThresholds = [
      { value: app.config.rmsStrongEnter, color: COLORS.orange },
      { value: app.config.rmsDangerEnter, color: COLORS.red }
    ];

    app.charts = [
      new LineChart('rpmChart', 'rpmTooltip', { series: [{ key: 'rpm', label: 'RPM', color: COLORS.blue }], thresholds: rpmThresholds }),
      new LineChart('rmsChart', 'rmsTooltip', { series: [{ key: 'rmsTotal', label: 'RMS tổng', color: COLORS.violet }], thresholds: rmsThresholds }),
      new LineChart('rpmLargeChart', 'rpmLargeTooltip', { series: [{ key: 'rpm', label: 'RPM', color: COLORS.blue, width: 2.4 }], thresholds: rpmThresholds }),
      new LineChart('rmsLargeChart', 'rmsLargeTooltip', { series: [{ key: 'rmsTotal', label: 'RMS tổng', color: COLORS.violet, width: 2.4 }], thresholds: rmsThresholds }),
      new LineChart('axisChart', 'axisTooltip', { series: [
        { key: 'rmsX', label: 'RMS X', color: COLORS.blue },
        { key: 'rmsY', label: 'RMS Y', color: COLORS.cyan },
        { key: 'rmsZ', label: 'RMS Z', color: COLORS.violet }
      ]}),
      new LineChart('latencyChart', 'latencyTooltip', {
        series: [{ key: 'rtt', label: 'RTT', color: COLORS.cyan, digits: 0 }],
        dataProvider: () => app.latencyHistory.slice(-60)
      })
    ];
  }

  function refreshCharts() {
    requestAnimationFrame(() => app.charts.forEach((chart) => chart.draw()));
  }

  function connectWebSocket() {
    clearTimeout(app.reconnectTimer);
    if (app.ws && [WebSocket.OPEN, WebSocket.CONNECTING].includes(app.ws.readyState)) return;

    setWsState('CONNECTING');
    const hostname = location.hostname || '192.168.4.1';
    const url = `ws://${hostname}:81/`;

    try {
      app.ws = new WebSocket(url);
    } catch (error) {
      scheduleReconnect();
      return;
    }

    app.ws.onopen = () => {
      app.reconnectAttempt = 0;
      setWsState('ONLINE');
      startHeartbeat();
      showToast('Kết nối thành công', 'WebSocket đã kết nối với ESP32.', 'success');
    };

    app.ws.onmessage = (event) => {
      app.receivedBytes += typeof event.data === 'string' ? event.data.length : 0;
      let data;
      try { data = JSON.parse(event.data); } catch { return; }
      if (data.type === 'telemetry' && validateTelemetry(data)) handleTelemetry(data);
      else if (data.type === 'pong') handlePong(data);
      else if (data.type === 'hello') {
        setText('firmwareLabel', `Firmware ${data.firmware || '--'}`);
        setText('deviceIdValue', data.deviceId || 'ESP32-MOTOR-01');
      } else if (data.type === 'config' && data.config) applyConfig(data.config);
    };

    app.ws.onerror = () => setWsState('DEGRADED');
    app.ws.onclose = () => {
      stopHeartbeat();
      setWsState('OFFLINE');
      scheduleReconnect();
    };
  }

  function scheduleReconnect() {
    clearTimeout(app.reconnectTimer);
    const delay = Math.min(10000, 750 * 2 ** Math.min(app.reconnectAttempt, 4));
    app.reconnectAttempt += 1;
    app.reconnectTimer = setTimeout(connectWebSocket, delay);
  }

  function startHeartbeat() {
    stopHeartbeat();
    app.heartbeatTimer = setInterval(() => {
      if (app.ws?.readyState === WebSocket.OPEN) {
        app.ws.send(JSON.stringify({ type: 'ping', clientTs: Date.now() }));
      }
    }, 5000);
  }

  function stopHeartbeat() {
    clearInterval(app.heartbeatTimer);
    app.heartbeatTimer = null;
  }

  function handlePong(data) {
    const clientTs = safeNumber(data.clientTs);
    if (clientTs === null) return;
    app.rtt = Math.max(0, Date.now() - clientTs);
    app.latencyHistory.push({ receivedAt: Date.now(), rtt: app.rtt });
    if (app.latencyHistory.length > 120) app.latencyHistory.shift();
    setText('networkLatency', `${formatInteger(app.rtt)} ms`);
    refreshCharts();
  }

  function setWsState(state) {
    app.wsState = state;
    const online = state === 'ONLINE';
    const degraded = state === 'DEGRADED' || state === 'CONNECTING';
    setText('wsPillText', state);
    const pillDot = $('#wsPill .status-dot');
    pillDot?.classList.toggle('online', online);
    pillDot?.classList.toggle('warning', degraded);
    pillDot?.classList.toggle('offline', !online && !degraded);
    setText('diagWs', state);
    const diag = byId('diagWs');
    diag?.classList.toggle('online', online);
    diag?.classList.toggle('warning', degraded);
    byId('flowDashboard')?.classList.toggle('online', online);
    byId('flowDashboard')?.classList.toggle('warning', degraded);
    byId('flowDashboard')?.classList.toggle('offline', !online && !degraded);
    const flowSmall = $('#flowDashboard small');
    if (flowSmall) flowSmall.textContent = online ? 'WebSocket online' : degraded ? 'Đang kết nối' : 'Mất kết nối';
  }

  function handleTelemetry(data) {
    const receivedAt = Date.now();
    const wasOffline = app.currentState === 'OFFLINE';
    app.lastTelemetryAt = receivedAt;
    app.everReceived = true;
    app.telemetry = data;
    app.receivedPackets += 1;

    const sequence = Number(data.sequence);
    if (app.lastSequence !== null && sequence > app.lastSequence + 1) {
      app.lostPackets += sequence - app.lastSequence - 1;
    }
    app.lastSequence = sequence;

    const p2pMax = Math.max(Number(data.vibration.p2pX), Number(data.vibration.p2pY), Number(data.vibration.p2pZ));
    const point = {
      receivedAt,
      sequence,
      rpm: Number(data.rpm),
      rmsX: Number(data.vibration.rmsX),
      rmsY: Number(data.vibration.rmsY),
      rmsZ: Number(data.vibration.rmsZ),
      rmsTotal: Number(data.vibration.resultantRms),
      p2pMax,
      state: data.health.state,
      sampleRate: Number(data.sampling?.effectiveRate),
      sampleCount: Number(data.sampling?.sampleCount),
      mpuTemperatureC: safeNumber(data.sensor?.temperatureC)
    };
    app.history.push(point);
    if (app.history.length > app.maxHistory) app.history.shift();

    updateLiveUI(data, point);
    setMotorState(data.health.state, data.health.message, data.health.recommendation, false);

    if (wasOffline && app.offlineAlertRaised) {
      addAlert('INFO', 'Kết nối ESP32 đã phục hồi', point, 'ONLINE');
      app.offlineAlertRaised = false;
    }

    if (app.previousMotorState && app.previousMotorState !== data.health.state) {
      if (data.health.state === 'DANGER') addAlert('CRITICAL', data.health.message, point, 'ACTIVE');
      else if (data.health.state === 'STRONG') addAlert('WARNING', data.health.message, point, 'ACTIVE');
      else if (['SAFE', 'STOPPED'].includes(data.health.state) && ['STRONG', 'DANGER'].includes(app.previousMotorState)) {
        addAlert('INFO', `Trạng thái đã phục hồi về ${STATE_META[data.health.state].short}`, point, 'RECOVERED');
      }
    }
    app.previousMotorState = data.health.state;

    updateHistorySummary();
    if (app.activePage === 'history') renderHistoryTable();
    updateNetworkUI(data);
    refreshCharts();
  }

  function updateLiveUI(data, point) {
    setText('rpmValue', formatNumber(point.rpm, 1));
    setText('rmsTotalValue', formatNumber(point.rmsTotal, 2));
    setText('rmsXValue', formatNumber(point.rmsX, 3));
    setText('rmsYValue', formatNumber(point.rmsY, 3));
    setText('rmsZValue', formatNumber(point.rmsZ, 3));
    setText('p2pMaxValue', formatNumber(point.p2pMax, 2));
    setText('sampleRateValue', formatNumber(point.sampleRate, 1));
    setText('mpuTempValue', point.mpuTemperatureC === null ? 'Không có dữ liệu' : formatNumber(point.mpuTemperatureC, 1));
    setText('detailP2pX', formatNumber(data.vibration?.p2pX, 3));
    setText('detailP2pY', formatNumber(data.vibration?.p2pY, 3));
    setText('detailP2pZ', formatNumber(data.vibration?.p2pZ, 3));
    setText('detailDirection', data.direction > 0 ? '+1' : data.direction < 0 ? '-1' : '0');
    setText('detailSampleCount', formatInteger(data.sampling?.sampleCount));
    setText('detailMissed', formatInteger(data.sampling?.missedSamples));
    setText('detailWindowMs', formatInteger(data.sampling?.windowMs));
    setText('detailSensorAddress', data.sensor?.address || '--');

    const score = safeNumber(data.health?.score, 0);
    setText('healthScore', formatInteger(score));
    byId('healthRing')?.style.setProperty('--score', `${Math.max(0, Math.min(100, score))}%`);
    setText('healthLabel', score >= 76 ? 'Tốt' : score >= 35 ? 'Cần kiểm tra' : 'Rủi ro cao');

    setText('wifiClientValue', formatInteger(data.network?.wifiClients));
    setText('wsClientValue', `${formatInteger(data.network?.webSocketClients)} client`);
    setText('uptimeValue', formatDuration(data.system?.uptimeSeconds));
    setText('heapValue', formatBytes(data.system?.freeHeap));
    setText('sequenceValue', formatInteger(data.sequence));
    setText('deviceIdValue', data.deviceId || 'ESP32-MOTOR-01');
    setText('firmwareLabel', `Firmware ${data.system?.firmware || '--'}`);
    setText('lastUpdateText', `Cập nhật lúc ${formatTime(point.receivedAt)} · cửa sổ ${data.sampling?.windowMs || '--'} ms`);
  }

  function setMotorState(state, reason, recommendation, force = false) {
    if (!force && app.currentState === state) {
      setText('heroReason', reason || STATE_META[state]?.short || '');
      setText('heroRecommendation', recommendation || '');
      return;
    }
    app.currentState = state;
    const meta = STATE_META[state] || STATE_META.OFFLINE;
    const hero = byId('statusHero');
    hero.className = `status-hero state-${meta.css}`;
    setText('heroState', meta.label);
    setText('heroStateIcon', meta.icon);
    setText('heroReason', reason || 'Không có dữ liệu trạng thái.');
    setText('heroRecommendation', recommendation || 'Kiểm tra kết nối và phần cứng.');

    const espOnline = state !== 'OFFLINE';
    setText('espPillText', espOnline ? 'ONLINE' : 'OFFLINE');
    const espDot = $('#espPill .status-dot');
    espDot?.classList.toggle('online', espOnline);
    espDot?.classList.toggle('offline', !espOnline);
    byId('sideStatusDot')?.classList.toggle('online', espOnline);
    byId('sideStatusDot')?.classList.toggle('offline', !espOnline);
    setText('sideStatusText', espOnline ? 'ESP32 đang truyền dữ liệu' : 'ESP32 offline');
    setText('sideStatusDetail', espOnline ? `Trạng thái: ${meta.short}` : 'Không có telemetry mới');
  }

  function checkStaleConnection() {
    if (!app.everReceived) return;
    const age = Date.now() - app.lastTelemetryAt;
    if (age > 5000 && app.currentState !== 'OFFLINE') {
      setMotorState('OFFLINE', 'Không nhận được dữ liệu mới trong hơn 5 giây.', 'Kiểm tra Wi-Fi MOTOR-MONITOR-ESP32 và nguồn cấp ESP32.', true);
      setText('lastUpdateText', `Dữ liệu cuối cách đây ${Math.floor(age / 1000)} giây`);
      if (!app.offlineAlertRaised) {
        const lastPoint = app.history.at(-1);
        addAlert('CRITICAL', 'Mất kết nối ESP32', lastPoint ? { ...lastPoint, state: 'OFFLINE' } : { state: 'OFFLINE' }, 'ACTIVE');
        app.offlineAlertRaised = true;
      }
    } else if (app.currentState === 'OFFLINE') {
      setText('lastUpdateText', `Dữ liệu cuối cách đây ${Math.floor(age / 1000)} giây`);
    }
  }

  function updateNetworkUI(data) {
    setText('networkSsid', data.network?.ssid || 'MOTOR-MONITOR-ESP32');
    setText('networkIp', data.network?.ip || '192.168.4.1');
    setText('networkWifiClients', formatInteger(data.network?.wifiClients));
    setText('networkWsClients', formatInteger(data.network?.webSocketClients));
    setText('networkReconnects', formatInteger(data.network?.reconnectCount));

    const mqttBroker = data.network?.mqttBroker || '192.168.4.2';
    const mqttConnected = Boolean(data.network?.mqttConnected);
    setText('networkMqttBroker', `${mqttBroker}:1883`);
    setText('networkMqttPackets', `${formatInteger(data.network?.mqttPublishedPackets)} gói`);
    const diagMqtt = byId('diagMqtt');
    if (diagMqtt) {
      diagMqtt.textContent = mqttConnected ? 'ONLINE' : 'OFFLINE';
      diagMqtt.className = `status-text ${mqttConnected ? 'online' : 'offline'}`;
      diagMqtt.title = mqttConnected
        ? `Đã kết nối broker ${mqttBroker}:1883`
        : `Chưa kết nối broker, mã trạng thái ${data.network?.mqttState ?? '--'}`;
    }

    const totalExpected = app.receivedPackets + app.lostPackets;
    const packetLoss = totalExpected ? app.lostPackets / totalExpected * 100 : 0;
    setText('networkPacketLoss', `${formatNumber(packetLoss, 2)}%`);

    const elapsedSeconds = Math.max(1, (Date.now() - app.startedAt) / 1000);
    const throughput = app.receivedBytes / elapsedSeconds;
    setText('networkThroughput', `${formatNumber(throughput, 1)} B/s`);
    setText('networkLatency', app.rtt === null ? '--' : `${formatInteger(app.rtt)} ms`);
  }

  function calculateStats(values) {
    const valid = values.filter(Number.isFinite);
    if (!valid.length) return { mean: null, max: null, min: null, std: null };
    const mean = valid.reduce((sum, value) => sum + value, 0) / valid.length;
    const variance = valid.reduce((sum, value) => sum + (value - mean) ** 2, 0) / valid.length;
    return { mean, max: Math.max(...valid), min: Math.min(...valid), std: Math.sqrt(variance) };
  }

  function activeHistoryRows() {
    return app.historySource === 'SQL' && app.sqlHistory.length ? app.sqlHistory : app.history;
  }

  function updateHistorySourceUI() {
    const sqlActive = app.historySource === 'SQL' && app.sqlHistory.length > 0;
    const badge = byId('historySourceBadge');
    if (badge) {
      badge.textContent = sqlActive ? 'SQL DATABASE' : 'SESSION';
      badge.classList.toggle('sql', sqlActive);
      badge.classList.toggle('session', !sqlActive);
    }
    setText('historySourceDescription', sqlActive
      ? 'Đang hiển thị dữ liệu SQLite được đồng bộ qua Node-RED API. Dashboard realtime và WebSocket vẫn hoạt động độc lập.'
      : 'Đang dùng lịch sử phiên trong trình duyệt. Nhấn “Đồng bộ SQL” để tải tối đa 1.000 bản ghi từ Node-RED.');

    const dot = byId('historyApiDot');
    dot?.classList.toggle('online', sqlActive);
    dot?.classList.toggle('warning', !sqlActive);
    dot?.classList.remove('offline');
    setText('historyApiStatus', sqlActive ? 'SQL API ONLINE' : 'DỮ LIỆU PHIÊN');
    setText('historySyncText', app.sqlHistoryLastSync
      ? `Đồng bộ lúc ${formatDateTime(app.sqlHistoryLastSync)} · ${formatInteger(app.sqlHistory.length)} bản ghi · giới hạn 1.000`
      : 'API: 192.168.4.2:1880 · Giới hạn 1.000 bản ghi');
  }

  function updateHistorySummary() {
    const rows = activeHistoryRows();
    const rpm = calculateStats(rows.map((row) => row.rpm));
    const rms = calculateStats(rows.map((row) => row.rmsTotal));
    setText('historyCount', formatInteger(rows.length));
    setText('historyRpmMean', rpm.mean === null ? '--' : `${formatNumber(rpm.mean, 1)} RPM`);
    setText('historyRmsMean', rms.mean === null ? '--' : `${formatNumber(rms.mean, 2)} m/s²`);
    setText('historyRmsMax', rms.max === null ? '--' : `${formatNumber(rms.max, 2)} m/s²`);
    setText('historyRmsStd', rms.std === null ? '--' : formatNumber(rms.std, 3));
    updateHistorySourceUI();
  }

  function mapSqlHistoryRow(row) {
    const receivedAt = Date.parse(row.received_at);
    const rpm = safeNumber(row.rpm_abs, Math.abs(safeNumber(row.rpm_signed, 0)));
    const p2pMax = Math.max(
      safeNumber(row.p2p_x, 0),
      safeNumber(row.p2p_y, 0),
      safeNumber(row.p2p_z, 0)
    );
    return {
      sqlId: safeNumber(row.id),
      receivedAt: Number.isFinite(receivedAt) ? receivedAt : Date.now(),
      sequence: safeNumber(row.sequence, 0),
      rpm,
      rmsX: safeNumber(row.rms_x, 0),
      rmsY: safeNumber(row.rms_y, 0),
      rmsZ: safeNumber(row.rms_z, 0),
      rmsTotal: safeNumber(row.rms_total, 0),
      p2pMax,
      state: row.health_state || 'STOPPED',
      sampleRate: safeNumber(row.effective_rate),
      sampleCount: safeNumber(row.sample_count),
      mpuTemperatureC: safeNumber(row.sensor_temperature_c)
    };
  }

  async function loadSqlHistory(showSuccessToast = true) {
    if (app.sqlHistoryLoading) return;
    app.sqlHistoryLoading = true;
    const button = byId('refreshSqlHistory');
    if (button) { button.disabled = true; button.textContent = 'Đang đồng bộ…'; }

    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), 6500);
    try {
      const response = await fetch(SQL_HISTORY_API, { cache: 'no-store', signal: controller.signal });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      const result = await response.json();
      if (!result?.success || !Array.isArray(result.data)) throw new Error('Phản hồi API không hợp lệ');

      app.sqlHistory = result.data.slice(-1000).map(mapSqlHistoryRow);
      app.historySource = 'SQL';
      app.sqlHistoryLastSync = Date.now();
      updateHistorySummary();
      renderHistoryTable();
      if (showSuccessToast) showToast('Đồng bộ SQL thành công', `Đã tải ${app.sqlHistory.length.toLocaleString('vi-VN')} bản ghi từ Node-RED.`, 'success');
    } catch (error) {
      app.historySource = 'SESSION';
      updateHistorySummary();
      renderHistoryTable();
      showToast('Không kết nối được SQL API', `${error.name === 'AbortError' ? 'Yêu cầu hết thời gian chờ' : error.message}. Đang dùng dữ liệu phiên.`, 'warning');
    } finally {
      clearTimeout(timeout);
      app.sqlHistoryLoading = false;
      if (button) { button.disabled = false; button.textContent = 'Đồng bộ SQL'; }
    }
  }

  function stateTag(state) {
    const meta = STATE_META[state] || { short: state, css: 'stopped' };
    return `<span class="state-tag ${meta.css}">${escapeHtml(meta.short)}</span>`;
  }

  function renderHistoryTable() {
    const body = byId('historyTableBody');
    if (!body) return;
    const filter = byId('historyStateFilter')?.value || 'ALL';
    const rows = activeHistoryRows().filter((row) => filter === 'ALL' || row.state === filter).slice(-1000).reverse();
    if (!rows.length) {
      body.innerHTML = '<tr class="empty-row"><td colspan="9">Không có dữ liệu phù hợp.</td></tr>';
      return;
    }
    body.innerHTML = rows.map((row) => `<tr>
      <td>${escapeHtml(formatDateTime(row.receivedAt))}</td><td>${row.sequence}</td>
      <td>${formatNumber(row.rpm, 1)}</td><td>${formatNumber(row.rmsX, 3)}</td>
      <td>${formatNumber(row.rmsY, 3)}</td><td>${formatNumber(row.rmsZ, 3)}</td>
      <td>${formatNumber(row.rmsTotal, 3)}</td><td>${formatNumber(row.p2pMax, 3)}</td>
      <td>${stateTag(row.state)}</td></tr>`).join('');
  }

  function loadAlerts() {
    try {
      const parsed = JSON.parse(localStorage.getItem('motorAlerts') || '[]');
      return Array.isArray(parsed) ? parsed.slice(0, 200) : [];
    } catch { return []; }
  }

  function saveAlerts() {
    try { localStorage.setItem('motorAlerts', JSON.stringify(app.alerts.slice(0, 200))); } catch { /* storage unavailable */ }
  }

  function addAlert(severity, message, point, status) {
    const alert = {
      id: `A-${Date.now().toString(36).toUpperCase()}`,
      timestamp: Date.now(), severity, message,
      rpm: point?.rpm ?? null, rms: point?.rmsTotal ?? null,
      state: point?.state || (severity === 'CRITICAL' ? 'OFFLINE' : 'SAFE'),
      status, acknowledged: false, note: ''
    };
    app.alerts.unshift(alert);
    app.alerts = app.alerts.slice(0, 200);
    saveAlerts();
    renderAlerts();
    showToast(severity === 'CRITICAL' ? 'Cảnh báo nghiêm trọng' : severity === 'WARNING' ? 'Cảnh báo rung' : 'Sự kiện hệ thống', message, severity === 'CRITICAL' ? 'danger' : severity === 'WARNING' ? 'warning' : 'success');
  }

  function renderAlerts() {
    const body = byId('alertsTableBody');
    if (!body) return;
    if (!app.alerts.length) {
      body.innerHTML = '<tr class="empty-row"><td colspan="9">Chưa có cảnh báo.</td></tr>';
    } else {
      body.innerHTML = app.alerts.map((alert) => `<tr>
        <td>${escapeHtml(alert.id)}</td><td>${escapeHtml(formatDateTime(alert.timestamp))}</td>
        <td><span class="severity-tag ${alert.severity.toLowerCase()}">${escapeHtml(alert.severity)}</span></td>
        <td>${escapeHtml(alert.message)}</td><td>${alert.rpm === null ? '--' : formatNumber(alert.rpm, 1)}</td>
        <td>${alert.rms === null ? '--' : formatNumber(alert.rms, 2)}</td><td>${stateTag(alert.state)}</td>
        <td>${escapeHtml(alert.note || '—')}</td>
        <td><button class="table-button acknowledge-alert" data-id="${escapeHtml(alert.id)}" ${alert.acknowledged ? 'disabled' : ''}>${alert.acknowledged ? 'Đã xác nhận' : 'Xác nhận'}</button></td>
      </tr>`).join('');
    }

    const unacked = app.alerts.filter((alert) => !alert.acknowledged && ['CRITICAL', 'WARNING'].includes(alert.severity)).length;
    setText('unackedCount', formatInteger(unacked));
    setText('criticalCount', formatInteger(app.alerts.filter((a) => a.severity === 'CRITICAL').length));
    setText('warningCount', formatInteger(app.alerts.filter((a) => a.severity === 'WARNING').length));
    setText('connectionEventCount', formatInteger(app.alerts.filter((a) => /kết nối/i.test(a.message)).length));
    setText('alertBadge', unacked);
    byId('alertBadge')?.classList.toggle('hidden', unacked === 0);
  }

  function acknowledgeAlert(id) {
    const alert = app.alerts.find((item) => item.id === id);
    if (!alert) return;
    showModal('Xác nhận cảnh báo', `<p>Thêm ghi chú xử lý cho cảnh báo <strong>${escapeHtml(id)}</strong>.</p><textarea id="ackNote" placeholder="Ví dụ: Đã giảm PWM và kiểm tra bộ gá"></textarea>`, () => {
      alert.acknowledged = true;
      alert.status = 'ACKNOWLEDGED';
      alert.note = byId('ackNote')?.value.trim() || 'Đã xác nhận';
      saveAlerts(); renderAlerts();
      showToast('Đã xác nhận', `Cảnh báo ${id} đã được cập nhật.`, 'success');
    });
  }

  function showToast(title, message, type = 'info') {
    const region = byId('toastRegion');
    if (!region) return;
    const toast = document.createElement('div');
    toast.className = `toast ${type}`;
    toast.innerHTML = `<div><strong>${escapeHtml(title)}</strong><span>${escapeHtml(message)}</span></div>`;
    region.appendChild(toast);
    setTimeout(() => toast.remove(), 4500);
  }

  let modalConfirmAction = null;
  function showModal(title, bodyHtml, onConfirm, confirmLabel = 'Xác nhận') {
    setText('modalTitle', title);
    byId('modalBody').innerHTML = bodyHtml;
    setText('modalConfirm', confirmLabel);
    modalConfirmAction = onConfirm;
    byId('modalBackdrop').classList.remove('hidden');
  }

  function closeModal() {
    byId('modalBackdrop').classList.add('hidden');
    modalConfirmAction = null;
  }

  function downloadCsv(rows, filename) {
    if (!rows.length) {
      showToast('Không có dữ liệu', 'Chưa có mẫu để xuất CSV.', 'warning');
      return;
    }
    const headers = ['timestamp_local', 'sequence', 'rpm', 'rms_x', 'rms_y', 'rms_z', 'rms_total', 'p2p_max', 'sample_rate_hz', 'sample_count', 'state'];
    const lines = [headers.join(';')];
    rows.forEach((row) => lines.push([
      new Date(row.receivedAt).toISOString(), row.sequence, row.rpm, row.rmsX, row.rmsY,
      row.rmsZ, row.rmsTotal, row.p2pMax, row.sampleRate, row.sampleCount, row.state
    ].join(';')));
    const blob = new Blob(['\ufeff' + lines.join('\r\n')], { type: 'text/csv;charset=utf-8' });
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    link.href = url; link.download = filename; document.body.appendChild(link); link.click(); link.remove();
    URL.revokeObjectURL(url);
  }

  function navigate(pageName) {
    app.activePage = pageName;
    $$('.page').forEach((page) => page.classList.toggle('active', page.id === `page-${pageName}`));
    $$('.nav-item').forEach((item) => item.classList.toggle('active', item.dataset.page === pageName));
    const page = byId(`page-${pageName}`);
    setText('pageTitle', page?.dataset.title || 'Motor Insight');
    closeSidebar();
    byId('contentScroll')?.scrollTo({ top: 0, behavior: 'smooth' });
    if (pageName === 'history') { renderHistoryTable(); loadSqlHistory(false); }
    if (pageName === 'alerts') renderAlerts();
    if (pageName === 'config') loadConfig();
    refreshCharts();
  }

  function openSidebar() {
    byId('sidebar')?.classList.add('open');
    byId('sidebarBackdrop')?.classList.add('open');
  }

  function closeSidebar() {
    byId('sidebar')?.classList.remove('open');
    byId('sidebarBackdrop')?.classList.remove('open');
  }

  function applyConfig(config) {
    app.config = { ...app.config, ...config };
    const fields = {
      cfgRpmStrongEnter: 'rpmStrongEnter', cfgRpmStrongExit: 'rpmStrongExit',
      cfgRpmDangerEnter: 'rpmDangerEnter', cfgRpmDangerExit: 'rpmDangerExit', cfgStoppedRpm: 'stoppedRpm',
      cfgRmsStrongEnter: 'rmsStrongEnter', cfgRmsStrongExit: 'rmsStrongExit',
      cfgRmsDangerEnter: 'rmsDangerEnter', cfgRmsDangerExit: 'rmsDangerExit',
      cfgStrongConfirm: 'strongConfirmWindows', cfgDangerConfirm: 'dangerConfirmWindows', cfgRecoveryConfirm: 'recoveryConfirmWindows'
    };
    Object.entries(fields).forEach(([id, key]) => { if (byId(id)) byId(id).value = app.config[key]; });
    setText('rpmDangerHint', `${formatNumber(app.config.rpmDangerEnter, 0)} RPM`);
    setText('rmsDangerHint', `${formatNumber(app.config.rmsDangerEnter, 1)} m/s²`);
    app.charts.forEach((chart) => {
      if (chart.options.series.some((series) => series.key === 'rpm')) chart.options.thresholds = [
        { value: app.config.rpmStrongEnter, color: COLORS.orange }, { value: app.config.rpmDangerEnter, color: COLORS.red }
      ];
      if (chart.options.series.some((series) => series.key === 'rmsTotal')) chart.options.thresholds = [
        { value: app.config.rmsStrongEnter, color: COLORS.orange }, { value: app.config.rmsDangerEnter, color: COLORS.red }
      ];
    });
    refreshCharts();
  }

  async function loadConfig() {
    try {
      const response = await fetch('/api/config', { cache: 'no-store' });
      if (!response.ok) throw new Error(`HTTP ${response.status}`);
      const data = await response.json();
      if (data.thresholds) applyConfig({ ...data.thresholds, ...data.persistence });
      if (data.sampling) {
        setText('cfgSampleRate', `${data.sampling.sampleRateHz} Hz`);
        setText('cfgWindowSize', `${data.sampling.windowSamples} mẫu`);
      }
    } catch (error) {
      showToast('Không tải được cấu hình', 'ESP32 chưa phản hồi API cấu hình.', 'warning');
    }
  }

  async function saveConfig(event) {
    event.preventDefault();
    const payload = {
      thresholds: {
        rpmStrongEnter: Number(byId('cfgRpmStrongEnter').value), rpmStrongExit: Number(byId('cfgRpmStrongExit').value),
        rpmDangerEnter: Number(byId('cfgRpmDangerEnter').value), rpmDangerExit: Number(byId('cfgRpmDangerExit').value),
        rmsStrongEnter: Number(byId('cfgRmsStrongEnter').value), rmsStrongExit: Number(byId('cfgRmsStrongExit').value),
        rmsDangerEnter: Number(byId('cfgRmsDangerEnter').value), rmsDangerExit: Number(byId('cfgRmsDangerExit').value),
        stoppedRpm: Number(byId('cfgStoppedRpm').value)
      },
      persistence: {
        strongConfirmWindows: Number(byId('cfgStrongConfirm').value),
        dangerConfirmWindows: Number(byId('cfgDangerConfirm').value),
        recoveryConfirmWindows: Number(byId('cfgRecoveryConfirm').value)
      }
    };
    try {
      const response = await fetch('/api/config', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(payload) });
      const data = await response.json();
      if (!response.ok) throw new Error(data.error || `HTTP ${response.status}`);
      applyConfig({ ...data.thresholds, ...data.persistence });
      showToast('Đã lưu cấu hình', 'Ngưỡng mới đã được lưu vào NVS của ESP32.', 'success');
    } catch (error) {
      showToast('Không thể lưu cấu hình', error.message, 'danger');
    }
  }

  function bindEvents() {
    $$('.nav-item').forEach((item) => item.addEventListener('click', () => navigate(item.dataset.page)));
    byId('menuButton')?.addEventListener('click', openSidebar);
    byId('sidebarClose')?.addEventListener('click', closeSidebar);
    byId('sidebarBackdrop')?.addEventListener('click', closeSidebar);

    byId('themeToggle')?.addEventListener('click', () => {
      const next = document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark';
      document.documentElement.dataset.theme = next;
      localStorage.setItem('motorTheme', next);
      setText('themeToggle', next === 'dark' ? '☾' : '☀');
      refreshCharts();
    });

    byId('rangeSelect')?.addEventListener('change', (event) => {
      app.displayPoints = Number(event.target.value);
      refreshCharts();
    });

    byId('pauseCharts')?.addEventListener('click', () => {
      app.chartPaused = !app.chartPaused;
      app.chartSnapshot = app.chartPaused ? app.history.slice() : null;
      setText('pauseCharts', app.chartPaused ? '▶ Tiếp tục biểu đồ' : 'Ⅱ Tạm dừng biểu đồ');
      showToast(app.chartPaused ? 'Đã tạm dừng biểu đồ' : 'Đã tiếp tục biểu đồ', 'Dữ liệu telemetry vẫn được tiếp nhận và lưu trong phiên.', 'info');
      refreshCharts();
    });

    $$('.signal-toggles input').forEach((input) => input.addEventListener('change', () => {
      const axisChart = app.charts.find((chart) => chart.canvas.id === 'axisChart');
      axisChart?.setVisible(`rms${input.dataset.series.toUpperCase()}`, input.checked);
    }));

    byId('historyStateFilter')?.addEventListener('change', renderHistoryTable);
    byId('refreshSqlHistory')?.addEventListener('click', () => loadSqlHistory(true));
    byId('useSessionHistory')?.addEventListener('click', () => {
      app.historySource = 'SESSION';
      updateHistorySummary();
      renderHistoryTable();
      showToast('Đã chuyển nguồn dữ liệu', 'Đang hiển thị lịch sử phiên nhận trực tiếp từ WebSocket.', 'info');
    });
    byId('exportHistory')?.addEventListener('click', () => {
      const source = app.historySource === 'SQL' ? 'sql' : 'session';
      downloadCsv(activeHistoryRows(), `motor_history_${source}_${Date.now()}.csv`);
    });
    byId('exportRealtime')?.addEventListener('click', () => downloadCsv(app.history, `motor_realtime_${Date.now()}.csv`));

    byId('alertsTableBody')?.addEventListener('click', (event) => {
      const button = event.target.closest('.acknowledge-alert');
      if (button) acknowledgeAlert(button.dataset.id);
    });
    byId('clearAlerts')?.addEventListener('click', () => showModal('Xóa nhật ký cảnh báo', '<p>Xóa toàn bộ cảnh báo đã lưu trong trình duyệt?</p>', () => {
      app.alerts = []; saveAlerts(); renderAlerts(); closeModal();
    }, 'Xóa cảnh báo'));

    byId('configForm')?.addEventListener('submit', saveConfig);
    byId('reloadConfig')?.addEventListener('click', loadConfig);
    byId('restartEsp')?.addEventListener('click', () => showModal('Khởi động lại ESP32', '<p>Dashboard sẽ mất kết nối trong vài giây. Motor dùng PWM rời nên thao tác này <strong>không tự dừng motor</strong>.</p>', async () => {
      closeModal();
      try { await fetch('/api/restart', { method: 'POST' }); showToast('Đang khởi động lại', 'Chờ ESP32 phát Wi-Fi trở lại.', 'warning'); }
      catch { showToast('Lệnh không thành công', 'Không nhận được phản hồi từ ESP32.', 'danger'); }
    }, 'Khởi động lại'));

    byId('resetNetworkCounters')?.addEventListener('click', async () => {
      try {
        await fetch('/api/reset-counters', { method: 'POST' });
        app.receivedPackets = 0; app.lostPackets = 0; app.receivedBytes = 0; app.startedAt = Date.now(); app.lastSequence = null;
        showToast('Đã đặt lại bộ đếm', 'Bộ đếm mạng bắt đầu lại từ 0.', 'success');
      } catch { showToast('Không thể đặt lại', 'ESP32 không phản hồi.', 'danger'); }
    });

    byId('modalClose')?.addEventListener('click', closeModal);
    byId('modalCancel')?.addEventListener('click', closeModal);
    byId('modalBackdrop')?.addEventListener('click', (event) => { if (event.target === byId('modalBackdrop')) closeModal(); });
    byId('modalConfirm')?.addEventListener('click', () => { const action = modalConfirmAction; if (action) { closeModal(); action(); } });
    window.addEventListener('online', connectWebSocket);
    window.addEventListener('resize', refreshCharts);
  }

  function init() {
    const savedTheme = localStorage.getItem('motorTheme');
    if (savedTheme === 'light' || savedTheme === 'dark') document.documentElement.dataset.theme = savedTheme;
    setText('themeToggle', document.documentElement.dataset.theme === 'dark' ? '☾' : '☀');
    createCharts();
    bindEvents();
    renderAlerts();
    updateHistorySummary();
    applyConfig(DEFAULT_CONFIG);
    connectWebSocket();
    loadConfig();
    setInterval(checkStaleConnection, 1000);
    setInterval(() => { if (app.telemetry) updateNetworkUI(app.telemetry); }, 1000);
    refreshCharts();
  }

  document.addEventListener('DOMContentLoaded', init);
})();
)WEB_SCRIPT_9D4E";

