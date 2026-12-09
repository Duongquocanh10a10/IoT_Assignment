#pragma once
#include <pgmspace.h>

// Stored in Flash (PROGMEM) — zero heap overhead, responsive desktop & mobile layout
static const char CAMERA_WEB_UI_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="vi">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0" />
  <title>Smart Greenhouse — OV5640 Camera Studio</title>
  <style>
    :root {
      --bg: #0b1120; --panel: #111827; --card: #1e293b; --border: #334155;
      --text: #e2e8f0; --muted: #94a3b8; --accent: #22c55e; --accent2: #38bdf8; --danger: #ef4444;
    }
    * { box-sizing: border-box; }
    body { margin: 0; font-family: system-ui, -apple-system, sans-serif; background: var(--bg); color: var(--text); }
    header {
      display: flex; flex-wrap: wrap; align-items: center; justify-content: space-between;
      gap: 10px; padding: 12px 18px; background: var(--panel); border-bottom: 1px solid var(--border);
    }
    header h1 { margin: 0; font-size: 1.05rem; color: var(--accent); display: flex; align-items: center; gap: 8px; }
    .badge { font-size: 0.75rem; background: #14532d; color: #86efac; padding: 3px 8px; border-radius: 999px; }
    .sysbar { font-size: 0.8rem; color: var(--muted); display: flex; gap: 14px; flex-wrap: wrap; }
    .sysbar b { color: var(--text); }

    .layout {
      display: grid; grid-template-columns: 1fr 340px; gap: 16px;
      max-width: 1380px; margin: 0 auto; padding: 16px;
    }
    @media (max-width: 920px) { .layout { grid-template-columns: 1fr; } }

    .stage-card, .ctrl-card {
      background: var(--panel); border: 1px solid var(--border); border-radius: 12px; padding: 14px;
    }
    .viewport-wrap {
      position: relative; background: #020617; border-radius: 10px; overflow: hidden;
      border: 1px solid var(--border); display: flex; align-items: center; justify-content: center; min-height: 360px;
    }
    .viewport-wrap img { width: 100%; height: auto; max-height: 74vh; object-fit: contain; display: block; }
    .hud {
      position: absolute; top: 10px; left: 10px; background: rgba(2, 6, 23, 0.78);
      backdrop-filter: blur(4px); border: 1px solid rgba(148,163,184,0.25);
      padding: 5px 10px; border-radius: 8px; font-size: 0.78rem; color: #f8fafc; pointer-events: none;
    }
    .hud .dot { display: inline-block; width: 8px; height: 8px; border-radius: 50%; background: var(--muted); margin-right: 6px; }
    .hud .dot.live { background: var(--accent); box-shadow: 0 0 8px var(--accent); }
    .grid-overlay {
      position: absolute; inset: 0; pointer-events: none; display: none;
      background-image:
        linear-gradient(to right, rgba(255,255,255,0.28) 1px, transparent 1px),
        linear-gradient(to bottom, rgba(255,255,255,0.28) 1px, transparent 1px);
      background-size: 33.333% 33.333%;
    }
    .grid-overlay.on { display: block; }

    .toolbar { display: flex; flex-wrap: wrap; gap: 8px; margin-top: 12px; align-items: center; }
    button, select {
      font-family: inherit; font-size: 0.85rem; border-radius: 8px; border: 1px solid var(--border);
      padding: 7px 12px; cursor: pointer; background: var(--card); color: var(--text);
    }
    button:hover { border-color: var(--accent2); }
    button.primary { background: var(--accent); color: #052e16; border-color: var(--accent); font-weight: 700; }
    button.active { background: #0369a1; border-color: var(--accent2); color: #fff; font-weight: 600; }
    button.danger { background: #450a0a; border-color: #991b1b; color: #fecaca; }

    .stats-row {
      display: grid; grid-template-columns: repeat(4, 1fr); gap: 8px; margin-top: 12px;
    }
    @media (max-width: 600px) { .stats-row { grid-template-columns: repeat(2, 1fr); } }
    .stat-box { background: var(--card); border-radius: 8px; padding: 8px 10px; border: 1px solid var(--border); }
    .stat-box .lbl { font-size: 0.72rem; color: var(--muted); }
    .stat-box .val { font-size: 1rem; font-weight: 700; margin-top: 2px; color: #f8fafc; }

    .ctrl-card { max-height: 85vh; overflow-y: auto; }
    .sec-title {
      font-size: 0.78rem; text-transform: uppercase; letter-spacing: 0.06em; color: var(--accent2);
      margin: 14px 0 8px; padding-bottom: 4px; border-bottom: 1px solid var(--border);
    }
    .sec-title:first-child { margin-top: 0; }
    .preset-row { display: grid; grid-template-columns: 1fr 1fr; gap: 6px; }
    .ctrl-group { margin-bottom: 10px; }
    .ctrl-head { display: flex; justify-content: space-between; font-size: 0.82rem; margin-bottom: 4px; }
    .ctrl-head span.v { color: var(--accent); font-weight: 600; font-variant-numeric: tabular-nums; }
    input[type="range"] { width: 100%; accent-color: var(--accent); cursor: pointer; }
    select { width: 100%; }
    .toggle-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
    .toggle-item {
      display: flex; align-items: center; justify-content: space-between; gap: 6px;
      background: var(--card); border: 1px solid var(--border); padding: 7px 10px; border-radius: 8px; font-size: 0.82rem;
    }
    .toggle-item input { transform: scale(1.15); accent-color: var(--accent); cursor: pointer; }
    .toast {
      position: fixed; bottom: 16px; right: 16px; background: #14532d; color: #dcfce7;
      border: 1px solid var(--accent); padding: 8px 14px; border-radius: 8px; font-size: 0.82rem;
      opacity: 0; transition: opacity 0.2s; pointer-events: none;
    }
    .toast.show { opacity: 1; }
  </style>
</head>
<body>
  <header>
    <h1>Smart Greenhouse — Camera Studio <span class="badge" id="sensorBadge">Loading...</span></h1>
    <div class="sysbar">
      <span>MAC: <b id="sysMac">-</b></span>
      <span>IP: <b id="sysIp">-</b></span>
      <span>PSRAM trống: <b id="sysPsram">-</b></span>
      <span>Wi-Fi: <b id="sysWifi">-</b></span>
    </div>
  </header>

  <main class="layout">
    <section class="stage-card">
      <div class="viewport-wrap" id="viewport">
        <div class="hud"><span class="dot" id="liveDot"></span><span id="hudText">Sẵn sàng</span></div>
        <div class="grid-overlay" id="gridOverlay"></div>
        <img id="preview" alt="ESP32-S3 OV5640 Preview" />
      </div>

      <div class="toolbar">
        <button class="primary" id="liveBtn" onclick="toggleLive()">▶ Bắt đầu Live</button>
        <button onclick="captureOnce()">📷 Chụp 1 ảnh</button>
        <button onclick="downloadFrame()">💾 Tải ảnh (.jpg)</button>
        <button id="gridBtn" onclick="toggleGrid()"># Lưới căn góc</button>
        <button onclick="toggleFullscreen()">⛶ Toàn màn hình</button>
        <select id="fpsSelect" style="width:auto;" onchange="onFpsChange()" title="Tốc độ làm mới Live">
          <option value="1000">Live: 1 FPS (nhẹ)</option>
          <option value="500">Live: 2 FPS</option>
          <option value="200" selected>Live: ~5 FPS (mượt)</option>
          <option value="0">Live: Tối đa</option>
        </select>
      </div>

      <div class="stats-row">
        <div class="stat-box"><div class="lbl">Độ phân giải thật</div><div class="val" id="stRes">-</div></div>
        <div class="stat-box"><div class="lbl">Dung lượng JPEG</div><div class="val" id="stSize">-</div></div>
        <div class="stat-box"><div class="lbl">Thời gian chụp (Cam / Tổng)</div><div class="val" id="stMs">-</div></div>
        <div class="stat-box"><div class="lbl">Tốc độ thực tế</div><div class="val" id="stFps">0.0 FPS</div></div>
      </div>
    </section>

    <aside class="ctrl-card">
      <div class="sec-title">Cấu hình nhanh (Presets)</div>
      <div class="preset-row">
        <button class="active" onclick="applyPreset('ai')">🤖 Tối ưu AI (VGA)</button>
        <button onclick="applyPreset('hd')">📺 Sắc nét (HD 720p)</button>
        <button onclick="applyPreset('fhd')">🔬 Siêu nét (FHD 1080p)</button>
        <button class="danger" onclick="resetCamera()">↺ Reset mặc định</button>
      </div>

      <div class="sec-title">Độ phân giải & Nén JPEG</div>
      <div class="ctrl-group">
        <div class="ctrl-head"><span>Độ phân giải</span><span class="v" id="lbl_framesize">VGA</span></div>
        <select id="framesize" onchange="sendCtrl('framesize', this.value)">
          <option value="5">QVGA (320×240)</option>
          <option value="6">CIF (400×296)</option>
          <option value="8" selected>VGA (640×480) — Chuẩn AI</option>
          <option value="9">SVGA (800×600)</option>
          <option value="10">XGA (1024×768)</option>
          <option value="11">HD (1280×720)</option>
          <option value="12">SXGA (1280×1024)</option>
          <option value="13">UXGA (1600×1200)</option>
          <option value="14">FHD (1920×1080)</option>
        </select>
      </div>

      <div class="ctrl-group">
        <div class="ctrl-head"><span>Chất lượng JPEG (thấp = càng nét)</span><span class="v" id="val_quality">12</span></div>
        <input type="range" id="quality" min="4" max="40" value="12" oninput="setVal('quality', this.value)" onchange="sendCtrl('quality', this.value)" />
      </div>

      <div class="sec-title">Hướng hình ảnh</div>
      <div class="toggle-grid">
        <label class="toggle-item"><span>Đảo dọc (V-Flip)</span><input type="checkbox" id="vflip" onchange="sendCtrl('vflip', this.checked?1:0)" /></label>
        <label class="toggle-item"><span>Lật ngang (H-Mirror)</span><input type="checkbox" id="hmirror" onchange="sendCtrl('hmirror', this.checked?1:0)" /></label>
      </div>

      <div class="sec-title">Màu sắc & Quang học (OV5640)</div>
      <div class="ctrl-group">
        <div class="ctrl-head"><span>Độ sáng (Brightness)</span><span class="v" id="val_brightness">0</span></div>
        <input type="range" id="brightness" min="-2" max="2" value="0" oninput="setVal('brightness', this.value)" onchange="sendCtrl('brightness', this.value)" />
      </div>
      <div class="ctrl-group">
        <div class="ctrl-head"><span>Độ tương phản (Contrast)</span><span class="v" id="val_contrast">0</span></div>
        <input type="range" id="contrast" min="-2" max="2" value="0" oninput="setVal('contrast', this.value)" onchange="sendCtrl('contrast', this.value)" />
      </div>
      <div class="ctrl-group">
        <div class="ctrl-head"><span>Độ bão hòa màu (Saturation)</span><span class="v" id="val_saturation">0</span></div>
        <input type="range" id="saturation" min="-2" max="2" value="0" oninput="setVal('saturation', this.value)" onchange="sendCtrl('saturation', this.value)" />
      </div>
      <div class="ctrl-group">
        <div class="ctrl-head"><span>Độ sắc nét (Sharpness)</span><span class="v" id="val_sharpness">0</span></div>
        <input type="range" id="sharpness" min="-2" max="2" value="0" oninput="setVal('sharpness', this.value)" onchange="sendCtrl('sharpness', this.value)" />
      </div>

      <div class="ctrl-group">
        <div class="ctrl-head"><span>Cân bằng trắng (WB Mode)</span></div>
        <select id="wb_mode" onchange="sendCtrl('wb_mode', this.value)">
          <option value="0">Tự động (Auto)</option>
          <option value="1">Nắng ngoài trời (Sunny)</option>
          <option value="2">Nhiều mây (Cloudy)</option>
          <option value="3">Đèn văn phòng (Office)</option>
          <option value="4">Đèn trong nhà (Home)</option>
        </select>
      </div>

      <div class="sec-title">Phơi sáng & Khuếch đại</div>
      <div class="toggle-grid" style="margin-bottom:10px;">
        <label class="toggle-item"><span>Auto Exposure</span><input type="checkbox" id="aec" checked onchange="sendCtrl('aec', this.checked?1:0)" /></label>
        <label class="toggle-item"><span>Auto Gain</span><input type="checkbox" id="agc" checked onchange="sendCtrl('agc', this.checked?1:0)" /></label>
        <label class="toggle-item"><span>Auto WB</span><input type="checkbox" id="awb" checked onchange="sendCtrl('awb', this.checked?1:0)" /></label>
        <label class="toggle-item"><span>Bù tối góc (LENC)</span><input type="checkbox" id="lenc" checked onchange="sendCtrl('lenc', this.checked?1:0)" /></label>
      </div>

      <div class="ctrl-group">
        <div class="ctrl-head"><span>Mức bù phơi sáng (AE Level)</span><span class="v" id="val_ae_level">0</span></div>
        <input type="range" id="ae_level" min="-2" max="2" value="0" oninput="setVal('ae_level', this.value)" onchange="sendCtrl('ae_level', this.value)" />
      </div>
      <div class="ctrl-group">
        <div class="ctrl-head"><span>Phơi sáng thủ công (khi tắt Auto)</span><span class="v" id="val_aec_value">300</span></div>
        <input type="range" id="aec_value" min="0" max="1200" step="20" value="300" oninput="setVal('aec_value', this.value)" onchange="sendCtrl('aec_value', this.value)" />
      </div>

      <div class="sec-title">Hiệu ứng & Xuất cấu hình</div>
      <div class="ctrl-group">
        <select id="special_effect" onchange="sendCtrl('special_effect', this.value)">
          <option value="0">Không hiệu ứng (Màu chuẩn)</option>
          <option value="1">Âm bản (Negative)</option>
          <option value="2">Đen trắng (Grayscale)</option>
          <option value="3">Ám đỏ</option>
          <option value="4">Ám xanh lá</option>
          <option value="5">Ám xanh dương</option>
          <option value="6">Cổ điển (Sepia)</option>
        </select>
      </div>
      <button style="width:100%;" onclick="copyConfig()">📋 Copy cấu hình hiện tại gửi nhóm</button>
    </aside>
  </main>

  <div class="toast" id="toast">Đã cập nhật!</div>

  <script>
    let liveRunning = false, inFlight = false, lastBlobUrl = null, lastBlob = null;
    let frameTimes = [];

    function toast(msg) {
      const el = document.getElementById('toast');
      el.textContent = msg; el.classList.add('show');
      setTimeout(() => el.classList.remove('show'), 1800);
    }
    function setVal(id, val) {
      const el = document.getElementById('val_' + id);
      if (el) el.textContent = val;
    }

    async function loadSystemInfo() {
      try {
        const info = await (await fetch('/info')).json();
        document.getElementById('sensorBadge').textContent = info.sensor + (info.camera_ok ? ' OK' : ' ERR');
        document.getElementById('sysMac').textContent = info.mac;
        document.getElementById('sysIp').textContent = info.ip;
        document.getElementById('sysPsram').textContent = `${info.free_psram_kb}/${info.psram_kb} KB`;
        document.getElementById('sysWifi').textContent = info.mode === 'AP' ? `SoftAP (CH${info.wifi_channel})` : `STA (${info.rssi} dBm)`;
      } catch (e) {}
    }

    async function loadCameraStatus() {
      try {
        const st = await (await fetch('/status')).json();
        const sliders = ['quality', 'brightness', 'contrast', 'saturation', 'sharpness', 'ae_level', 'aec_value'];
        sliders.forEach(k => {
          if (st[k] !== undefined && document.getElementById(k)) {
            document.getElementById(k).value = st[k]; setVal(k, st[k]);
          }
        });
        ['framesize', 'wb_mode', 'special_effect'].forEach(k => {
          if (st[k] !== undefined && document.getElementById(k)) document.getElementById(k).value = st[k];
        });
        ['vflip', 'hmirror', 'aec', 'agc', 'awb', 'lenc'].forEach(k => {
          if (st[k] !== undefined && document.getElementById(k)) document.getElementById(k).checked = !!st[k];
        });
        updateFramesizeLabel();
      } catch (e) {}
    }

    function updateFramesizeLabel() {
      const sel = document.getElementById('framesize');
      document.getElementById('lbl_framesize').textContent = sel.options[sel.selectedIndex]?.text.split(' ')[0] || '-';
    }

    async function sendCtrl(name, val) {
      if (name === 'framesize') updateFramesizeLabel();
      try {
        const res = await fetch(`/control?var=${encodeURIComponent(name)}&val=${encodeURIComponent(val)}`);
        if (res.ok) {
          toast(`Đã chỉnh ${name} = ${val}`);
          if (!liveRunning) captureOnce();
        }
      } catch (e) { toast('Lỗi gửi cấu hình'); }
    }

    async function applyPreset(mode) {
      const map = {
        ai:  [['framesize', 8],  ['quality', 12], ['sharpness', 1]],
        hd:  [['framesize', 11], ['quality', 10], ['sharpness', 1]],
        fhd: [['framesize', 14], ['quality', 10], ['sharpness', 1]],
      };
      for (const [k, v] of (map[mode] || [])) {
        await fetch(`/control?var=${k}&val=${v}`);
      }
      await loadCameraStatus();
      toast('Đã áp dụng preset: ' + mode.toUpperCase());
      if (!liveRunning) captureOnce();
    }

    async function resetCamera() {
      await fetch('/control?var=reset&val=1');
      await loadCameraStatus();
      toast('Đã reset thông số mặc định OV5640');
      if (!liveRunning) captureOnce();
    }

    async function captureOnce() {
      if (inFlight) return;
      inFlight = true;
      const t0 = performance.now();
      try {
        const res = await fetch('/capture?t=' + Date.now(), { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const camMs = res.headers.get('X-Capture-Ms') || '?';
        const blob = await res.blob();
        const totalMs = Math.round(performance.now() - t0);
        const url = URL.createObjectURL(blob);
        const img = document.getElementById('preview');
        img.onload = () => {
          document.getElementById('stRes').textContent = `${img.naturalWidth}×${img.naturalHeight}`;
          document.getElementById('hudText').textContent =
            `${img.naturalWidth}×${img.naturalHeight} | ${(blob.size/1024).toFixed(1)} KB | ${totalMs} ms`;
        };
        img.src = url;
        if (lastBlobUrl) URL.revokeObjectURL(lastBlobUrl);
        lastBlobUrl = url; lastBlob = blob;

        document.getElementById('stSize').textContent = `${(blob.size / 1024).toFixed(1)} KB`;
        document.getElementById('stMs').textContent = `${camMs} / ${totalMs} ms`;

        const now = performance.now();
        frameTimes.push(now);
        frameTimes = frameTimes.filter(ts => now - ts <= 3000);
        const fps = frameTimes.length > 1 ? ((frameTimes.length - 1) / ((now - frameTimes[0]) / 1000)) : 0;
        document.getElementById('stFps').textContent = `${fps.toFixed(1)} FPS`;
      } catch (e) {
        document.getElementById('hudText').textContent = 'Lỗi chụp ảnh: ' + e.message;
      } finally {
        inFlight = false;
      }
    }

    async function liveLoop() {
      while (liveRunning) {
        const delayMs = parseInt(document.getElementById('fpsSelect').value, 10);
        const t0 = performance.now();
        await captureOnce();
        const spent = performance.now() - t0;
        const wait = Math.max(20, delayMs - spent);
        if (liveRunning) await new Promise(r => setTimeout(r, wait));
      }
    }

    function toggleLive() {
      liveRunning = !liveRunning;
      const btn = document.getElementById('liveBtn');
      const dot = document.getElementById('liveDot');
      if (liveRunning) {
        frameTimes = [];
        btn.textContent = '⏸ Dừng Live'; btn.className = 'active';
        dot.classList.add('live');
        liveLoop();
      } else {
        btn.textContent = '▶ Bắt đầu Live'; btn.className = 'primary';
        dot.classList.remove('live');
      }
    }
    function onFpsChange() { frameTimes = []; }

    function downloadFrame() {
      if (!lastBlob) { toast('Chưa có ảnh để tải'); return; }
      const a = document.createElement('a');
      a.href = lastBlobUrl;
      a.download = `greenhouse_ov5640_${new Date().toISOString().replace(/[:.]/g, '-')}.jpg`;
      a.click();
    }

    function toggleGrid() {
      document.getElementById('gridOverlay').classList.toggle('on');
      document.getElementById('gridBtn').classList.toggle('active');
    }

    function toggleFullscreen() {
      const el = document.getElementById('viewport');
      if (!document.fullscreenElement) el.requestFullscreen?.();
      else document.exitFullscreen?.();
    }

    async function copyConfig() {
      const st = await (await fetch('/status')).json();
      const summary = `framesize=${st.framesize}, quality=${st.quality}, vflip=${st.vflip}, hmirror=${st.hmirror}, brightness=${st.brightness}, contrast=${st.contrast}, saturation=${st.saturation}, sharpness=${st.sharpness}, wb_mode=${st.wb_mode}, ae_level=${st.ae_level}`;
      try { await navigator.clipboard.writeText(summary); toast('Đã copy cấu hình!'); }
      catch { prompt('Copy cấu hình này:', summary); }
    }

    (async () => {
      await Promise.all([loadSystemInfo(), loadCameraStatus()]);
      await captureOnce();
      setInterval(loadSystemInfo, 8000);
    })();
  </script>
</body>
</html>
)rawliteral";
