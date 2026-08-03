(() => {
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
