#ifndef WEB_ASSETS_H
#define WEB_ASSETS_H

#include <Arduino.h>

const char index_html[] PROGMEM = R"html(
<!DOCTYPE HTML><html>
<head>
  <meta charset="UTF-8">
  <title>Chromance Control</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <link rel="stylesheet" type="text/css" href="style.css">
</head>
<body>
  <div class="card">
    <div class="header-container">
        <h1>Chromance</h1>
        <button class="icon-btn" aria-label="Global settings" onclick="openGlobalSettings()">⚙️</button>
    </div>

    <div class="toggle-container">
      <span>Auto Switching</span>
      <label class="switch">
        <input type="checkbox" aria-label="Auto Switching" id="autoSwitch" onchange="toggleAutoSwitch()">
        <span class="slider"></span>
      </label>
    </div>

    <div class="toggle-container">
      <label for="eventSwitch">Event Mode</label>
      <label class="switch">
        <input type="checkbox" id="eventSwitch" disabled onchange="toggleEventMode(this)">
        <span class="slider"></span>
      </label>
    </div>

    <div class="section">
        <div id="playbackStatus" role="status">Connecting…</div>
        <label for="playlist">Browse playlist</label>
        <select id="playlist" disabled aria-describedby="browseHint"></select>
        <div class="playlist-heading"><h3 id="playlistTitle">Animations</h3><span id="playlistCount"></span></div>
        <p id="playlistSummary"></p>
        <div id="animationsList">Loading…</div>
        <p id="browseHint">Changing this list only changes what you see. You can play any effect manually all year.</p>
    </div>

    <!-- Global Settings Modal -->
    <div id="globalSettingsModal" style="display:none;" class="modal">
        <div class="modal-content">
            <h3>Global Settings</h3>
            
            <div class="toggle-container">
              <span>Allow Deep Sleep</span>
              <label class="switch">
                <input type="checkbox" id="global_sleepToggle">
                <span class="slider"></span>
              </label>
            </div>

            <div class="toggle-container">
              <span>Show Emulator</span>
              <label class="switch">
                <input type="checkbox" id="global_emulatorToggle">
                <span class="slider"></span>
              </label>
            </div>

            <div class="config-field">
                <label>Rainbow Brightness (0-255)</label>
                <input type="number" id="global_rainbowBrightness" min="0" max="255">
            </div>
            
            <div class="config-field">
                <label for="global_eventLeadDays">Event Mode lead time</label>
                <select id="global_eventLeadDays">
                    <option value="7">7 days before</option>
                    <option value="8">8 days before</option>
                    <option value="9">9 days before</option>
                    <option value="10">10 days before</option>
                    <option value="11">11 days before</option>
                    <option value="12">12 days before</option>
                    <option value="13">13 days before</option>
                    <option value="14">14 days before</option>
                </select>
                <p>With Event Mode and Auto Switching on, holiday effects play in 9 of every 10 slots until seven days before the holiday. Then only that holiday’s effects play through the day itself. Christmas takes priority through Dec 25.</p>
            </div>
            <div class="config-field">
                <label for="global_autoResumeMinutes">Resume Auto Switching After (minutes)</label>
                <input type="number" id="global_autoResumeMinutes" min="0" max="1440" step="1">
                <small>After Play or turning Auto Switching off. 0 keeps manual mode until you turn it on. Saving a changed timeout starts a fresh countdown.</small>
            </div>

            <h4>Enabled Animations</h4>
            <div id="global_animationsList" style="max-height: 200px; overflow-y: auto; border: 1px solid #555; padding: 5px; margin-bottom: 10px;">
                Loading...
            </div>

            <div style="display:flex; gap:10px; margin-top:15px;">
                <button onclick="saveGlobalConfig()">Save</button>
                <button onclick="closeGlobalSettings()" style="background-color:#666">Cancel</button>
            </div>
        </div>
    </div>

    <!-- Animation Config Modal -->
    <div id="animConfigSection" style="display:none;" class="modal">
        <div class="modal-content">
            <h3 id="animConfigTitle">Config</h3>
            <div id="animConfigFields"></div>
            <div style="display:flex; gap:10px; margin-top:15px;">
                <button onclick="saveAnimConfig()">Save</button>
                <button onclick="closeAnimConfig()" style="background-color:#666">Cancel</button>
            </div>
        </div>
    </div>

    <section id="emulator" class="section" aria-label="Live emulator">
      <div class="preview-header">
        <strong>Live emulator</strong>
        <select id="colorView" aria-label="Color view" onchange="toggleEmulator()">
          <option value="expected">Expected</option>
          <option value="output">LED output</option>
          <option value="compare">Compare</option>
        </select>
      </div>
      <p>Expected shows the animation’s RGB. LED output includes green calibration and power limiting. The wall can look different through the diffuser or a camera.</p>
      <label id="matchRow" hidden><input id="match" type="checkbox"> Match preview brightness to compare hues. RGB values stay exact.</label>
      <div id="previews">
        <figure id="expectedPane">
          <figcaption>Expected <code id="expectedRGB"></code></figcaption>
          <canvas id="emulatorCanvas" width="800" height="260" aria-label="Expected animation"></canvas>
        </figure>
        <figure id="outputPane" hidden>
          <figcaption>LED output <code id="outputRGB"></code></figcaption>
          <canvas id="outputCanvas" width="800" height="260" aria-label="Calibrated LED output"></canvas>
        </figure>
      </div>
      <div class="preview-header">
        <label for="pixel">LED <span id="pixelNumber">1</span></label>
        <input type="range" id="pixel" min="1" max="560" value="1">
        <button id="freeze" class="btn-small" disabled>Freeze preview</button>
      </div>
      <p id="previewHint">Waiting for a frame…</p>
      <details><summary>Why greens look different</summary>
        <p>The strips lean teal, so the controller shifts some green and blue into red. On an earlier green test pattern the camera measured bright green near 147° hue after calibration, down from 168°. These historical readings vary with exposure.</p>
      </details>
    </section>

    <div id="status" style="margin-top: 20px; font-size: 12px; color: #888;"></div>
  </div>

<script src="script.js"></script>
</body>
</html>
)html";

const char style_css[] PROGMEM = R"css(
body { font-family: Arial, sans-serif; text-align: center; margin: 0; padding: 20px; background-color: #222; color: #fff; }
h1 { color: #00bcd4; margin: 0; }
.card { background-color: #333; max-width: 800px; margin: 0 auto; padding: 20px; border-radius: 10px; box-shadow: 0 4px 8px rgba(0,0,0,0.2); }
.header-container { display: flex; justify-content: space-between; align-items: center; margin-bottom: 20px; }
.icon-btn { background: none; border: none; font-size: 24px; cursor: pointer; padding: 5px; margin: 0; width: auto; }
.icon-btn:hover { background: none; opacity: 0.8; }
select, button, input[type=text], input[type=number] { padding: 10px; margin: 5px 0; width: 100%; font-size: 16px; border-radius: 5px; border: none; box-sizing: border-box; }
select, input[type=text], input[type=number] { background-color: #444; color: #fff; }
button { background-color: #00bcd4; color: white; cursor: pointer; font-weight: bold; margin-top: 10px; }
button:hover { background-color: #008ba3; }
.toggle-container { display: flex; align-items: center; justify-content: space-between; margin: 15px 0; }
.switch { position: relative; display: inline-block; width: 60px; height: 34px; }
.switch input { opacity: 0; width: 0; height: 0; }
.slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #ccc; -webkit-transition: .4s; transition: .4s; border-radius: 34px; }
.slider:before { position: absolute; content: ""; height: 26px; width: 26px; left: 4px; bottom: 4px; background-color: white; -webkit-transition: .4s; transition: .4s; border-radius: 50%; }
input:checked + .slider { background-color: #2196F3; }
input:focus + .slider { box-shadow: 0 0 1px #2196F3; }
input:checked + .slider:before { -webkit-transform: translateX(26px); -ms-transform: translateX(26px); transform: translateX(26px); }
.section { border-top: 1px solid #555; margin-top: 20px; padding-top: 10px; text-align: left; }
.config-field { margin: 10px 0; text-align: left; }
.config-field label { display: block; margin-bottom: 5px; color: #aaa; }
#emulator { max-width: 720px; margin: 20px auto 0; }
.preview-header, #previews, figcaption { display: flex; align-items: center; gap: 10px; justify-content: space-between; }
.preview-header select, .preview-header button { width: auto; margin: 0; font-size: 14px; }
#pixel { flex: 1; min-width: 0; accent-color: #00bcd4; }
#previews { margin: 14px 0; }
#previews figure { flex: 1; min-width: 0; margin: 0; width: 100%; }
figcaption { font-size: 14px; font-weight: bold; margin-bottom: 6px; }
figcaption code { color: #c4e3e7; font-size: 13px; }
figcaption code::before { content: ""; display: inline-block; vertical-align: middle; margin-right: 6px; width: 13px; height: 13px; border: 1px solid #777; border-radius: 50%; background: var(--sample,transparent); }
canvas { display: block; background: #000; border-radius: 5px; width: 100%; cursor: crosshair; }
#emulator summary { color: #80deea; font-size: 14px; cursor: pointer; }
@media (max-width: 620px) { #previews { flex-direction: column; } }

.section { line-height: 1.4; }
#playbackStatus { color: #c4e3e7; margin: 2px 0 18px; font-size: 14px; }
#playbackStatus::before { content: ""; display: inline-block; width: 8px; height: 8px; background: #28cde2; box-shadow: 0 0 9px #28cde275; border-radius: 50%; margin-right: 8px; }
.section label, .section p, .playlist-heading span { color: #c6cbce; font-size: 14px; }
.playlist-heading { display: flex; align-items: baseline; justify-content: space-between; gap: 8px; margin-top: 12px; }
.playlist-heading h3 { margin: 0; }
#playlistSummary { margin: 6px 0 12px; }
#browseHint { margin-bottom: 0; }
.anim-row { display: flex; align-items: center; gap: 10px; padding: 10px; background: #3a3d3e; margin-bottom: 5px; border: 1px solid transparent; border-radius: 8px; }
.anim-row.live { background: #203e41; border-color: #468088; }
.anim-name { flex: 1; min-width: 0; text-align: left; font-weight: bold; overflow-wrap: anywhere; }
.anim-name small { display: block; color: #c6cbce; font-weight: normal; }
.anim-controls { display: flex; align-items: center; gap: 6px; }
.btn-small { padding: 7px 10px; font-size: 14px; margin: 0; width: auto; color: #05252a; background: #22c6db; }
.btn-small:hover { background: #69deea; }
.live .play { color: #7ceaf4; background: transparent; padding-inline: 0; cursor: default; }
.badge { font-size: 12px; font-weight: bold; border-radius: 5px; color: #89e4f1; background: #184750; padding: 3px 7px; }
.badge.exclusive { color: #ffda91; background: #51422b; }
@media (max-width: 540px) {
  body { padding: 8px; }
  .card { padding: 12px; }
  .anim-row { padding: 8px; gap: 6px; font-size: 14px; }
  .btn-small { padding: 8px; }
  .badge { display: table; margin-top: 3px; font-size: 11px; }
  .playlist-heading h3 { font-size: 16px; }
}
@media (min-width: 541px) {
  .anim-name { display: flex; align-items: center; gap: 10px; justify-content: space-between; }
}

.modal { position: fixed; z-index: 100; left: 0; top: 0; width: 100%; height: 100%; overflow: auto; background-color: rgba(0,0,0,0.7); display: flex; align-items: center; justify-content: center; }
.modal-content { background-color: #333; margin: auto; padding: 20px; border: 1px solid #888; width: 90%; max-width: 500px; border-radius: 10px; }
)css";

const char script_js[] PROGMEM = R"js(
  let nodePositions = [];
  let segmentConnections = [];
  let LEDS_PER_SEGMENT = 14;
  const SCALE_X = 10;
  const SCALE_Y = 10;

  let currentAnimConfig = {};
  let currentAnimId = -1;

  const gateway = new URL("/ws", window.location.href);
  gateway.protocol = window.location.protocol === "https:" ? "wss:" : "ws:";
  var websocket;
  const canvas = document.getElementById('emulatorCanvas');
  const outputCanvas = document.getElementById('outputCanvas');
  const colorView = document.getElementById('colorView');
  const pixel = document.getElementById('pixel');
  const freeze = document.getElementById('freeze');
  const hint = document.getElementById('previewHint');
  const matchBrightness = document.getElementById('match');
  let outputState, points = [], frozen = false;
  let emulatorEnabled = true;
  let TOTAL_LEDS = 40 * 14;
  let LED_BUFFER_SIZE = TOTAL_LEDS * 3;
  let ledState = new Uint8Array(LED_BUFFER_SIZE);

  let heartbeatInterval;
  let connectionTimeout;

  window.addEventListener('load', onLoad);

  function onLoad(event) {
    initWebSocket();
    // Default emulator state until loaded from config/socket
    emulatorEnabled = true; 
    toggleEmulator();
    // Pre-load global config so it's ready when the cog is clicked
    fetchGlobalConfig();
    fetchStatus();
  }

  function initWebSocket() {
    console.log('Trying to open a WebSocket connection...');
    websocket = new WebSocket(gateway);
    websocket.binaryType = "arraybuffer";
    websocket.onopen    = onOpen;
    websocket.onclose   = onClose;
    websocket.onmessage = onMessage;
  }

  function onOpen(event) {
    console.log('Connection opened');
    startHeartbeat();
    toggleEmulator();
  }

  function onClose(event) {
    console.log('Connection closed');
    stopHeartbeat();
    resetPreview();
    setTimeout(initWebSocket, 2000);
  }

  function onMessage(event) {
    resetConnectionTimeout();
    if (event.data instanceof ArrayBuffer) {
        if (emulatorEnabled) {
            handleBinaryData(new Uint8Array(event.data));
        }
    } else {
        var data = JSON.parse(event.data);
        if (data.type === 'config') {
            nodePositions = data.nodePositions;
            segmentConnections = data.segmentConnections;
            LEDS_PER_SEGMENT = data.ledsPerSegment;
            TOTAL_LEDS = segmentConnections.length * LEDS_PER_SEGMENT;
            LED_BUFFER_SIZE = TOTAL_LEDS * 3;
            pixel.max = TOTAL_LEDS;
            points = segmentConnections.flatMap(([top, bottom]) => {
                const a = nodePositions[bottom], b = nodePositions[top];
                return Array.from({length: LEDS_PER_SEGMENT}, (_, i) => {
                    const t = i / (LEDS_PER_SEGMENT - 1);
                    return [canvas.width - (a.x + (b.x - a.x) * t) * SCALE_X,
                            (a.y + (b.y - a.y) * t) * SCALE_Y];
                });
            });
            resetPreview();
        } else if (data.type === 'status' || !data.type) {
            updateUI(data);
        }
    }
  }

  function handleBinaryData(data) {
      if (data.length === 0) return;
      const type = data[0];
      if (colorView.value !== 'expected') {
          if (type !== 2 || data.length !== 1 + 2 * LED_BUFFER_SIZE) return;
          ledState = data.subarray(1, 1 + LED_BUFFER_SIZE);
          outputState = data.subarray(1 + LED_BUFFER_SIZE);
      } else if (type === 0 && data.length === 1 + LED_BUFFER_SIZE) {
          ledState = data.slice(1);
      } else if (type === 1) { // Diff
          if (data.length < 3) return;
          const count = (data[1] << 8) | data[2];
          let ptr = 3;
          for (let i = 0; i < count; i++) {
              if (ptr + 4 >= data.length) break;
              const idx = (data[ptr] << 8) | data[ptr+1];
              const r = data[ptr+2];
              const g = data[ptr+3];
              const b = data[ptr+4];
              const byteIdx = idx * 3;
              if (byteIdx + 2 < LED_BUFFER_SIZE) {
                  ledState[byteIdx] = r;
                  ledState[byteIdx+1] = g;
                  ledState[byteIdx+2] = b;
              }
              ptr += 5;
          }
      } else return;
      if (!frozen) {
          freeze.disabled = false;
          hint.textContent = 'Select an LED in the preview or use the slider.';
          renderPreview();
      }
  }

  function resetPreview() {
      frozen = false;
      freeze.disabled = true;
      freeze.textContent = 'Freeze preview';
      hint.textContent = 'Waiting for a frame…';
      ledState = new Uint8Array(LED_BUFFER_SIZE);
      outputState = null;
      document.getElementById('matchRow').hidden = colorView.value !== 'compare';
      document.getElementById('expectedPane').hidden = colorView.value === 'output';
      document.getElementById('outputPane').hidden = colorView.value === 'expected';
      renderPreview();
  }

  function toggleEmulator() {
      // emulatorEnabled is set by checkbox in global settings or load
      if (websocket && websocket.readyState === WebSocket.OPEN) {
          websocket.send(JSON.stringify({emulator: emulatorEnabled, paired: colorView.value !== 'expected'}));
      }
      document.getElementById('emulator').hidden = !emulatorEnabled;
      resetPreview();
  }

  function drawGrid(ctx) {
      if (!nodePositions.length || !segmentConnections.length) return;
      ctx.fillStyle = '#000';
      ctx.fillRect(0, 0, canvas.width, canvas.height);
      ctx.strokeStyle = '#222';
      ctx.lineWidth = 2;
      segmentConnections.forEach(seg => {
          if (seg[0] < nodePositions.length && seg[1] < nodePositions.length) {
              const p1 = nodePositions[seg[0]];
              const p2 = nodePositions[seg[1]];
              ctx.beginPath();
              ctx.moveTo(canvas.width - (p1.x * SCALE_X), p1.y * SCALE_Y);
              ctx.lineTo(canvas.width - (p2.x * SCALE_X), p2.y * SCALE_Y);
              ctx.stroke();
          }
      });
  }

  let heldExpected, heldOutput;
  freeze.onclick = () => {
      frozen = !frozen;
      if (frozen) {
          heldExpected = ledState.slice();
          heldOutput = outputState;
      }
      freeze.textContent = frozen ? 'Resume preview' : 'Freeze preview';
      hint.textContent = frozen ? 'Preview frozen. Playback continues on the wall.' : 'Select an LED in the preview or use the slider.';
      renderPreview();
  };
  pixel.oninput = renderPreview;
  matchBrightness.onchange = renderPreview;
  for (const surface of [canvas, outputCanvas]) {
      surface.onclick = event => {
          const rect = surface.getBoundingClientRect();
          const x = (event.clientX - rect.left) * surface.width / rect.width;
          const y = (event.clientY - rect.top) * surface.height / rect.height;
          let nearest = Infinity;
          points.forEach(([px, py], i) => {
              const distance = (x - px) ** 2 + (y - py) ** 2;
              if (distance < nearest) { nearest = distance; pixel.value = i + 1; }
          });
          renderPreview();
      };
  }

  function renderPreview() {
      document.getElementById('pixelNumber').textContent = pixel.value;
      if (colorView.value !== 'output')
          drawLeds(canvas, frozen ? heldExpected : ledState, 'expectedRGB');
      if (colorView.value !== 'expected')
          drawLeds(outputCanvas, frozen ? heldOutput : outputState, 'outputRGB');
  }

  function drawLeds(surface, data, label) {
      const ctx = surface.getContext('2d');
      drawGrid(ctx);
      const readout = document.getElementById(label);
      if (freeze.disabled || !data || !points.length) {
          readout.textContent = '—';
          readout.style.removeProperty('--sample');
          return;
      }
      const match = surface === outputCanvas && colorView.value === 'compare' && matchBrightness.checked;
      const reference = frozen ? heldExpected : ledState;
      points.forEach(([x, y], i) => {
          const k = 3 * i;
          const r = data[k], g = data[k+1], b = data[k+2];
          const peak = Math.max(r, g, b);
          const gain = match && peak ? Math.max(reference[k], reference[k+1], reference[k+2]) / peak : 1;
          ctx.fillStyle = peak ? 'rgb(' + [r * gain, g * gain, b * gain] + ')' : '#111';
          ctx.beginPath();
          ctx.arc(x, y, peak ? 4 : 1, 0, 2 * Math.PI);
          ctx.fill();
      });
      const selected = Number(pixel.value) - 1;
      const rgb = data.subarray(3 * selected, 3 * selected + 3);
      readout.textContent = 'RGB ' + rgb.join(', ');
      readout.style.setProperty('--sample', 'rgb(' + rgb.join(',') + ')');
      ctx.beginPath();
      ctx.arc(...points[selected], 8, 0, 2 * Math.PI);
      ctx.strokeStyle = '#fff';
      ctx.stroke();
  }

  function animationsByName(animations) {
      return animations.slice().sort((a, b) =>
          a.name.localeCompare(b.name, undefined, {sensitivity: 'base'}) || a.id - b.id);
  }

  function updateUI(data) {
    if (data.autoSwitching !== undefined) {
        document.getElementById('autoSwitch').checked = data.autoSwitching;
    }
    const eventSwitch = document.getElementById('eventSwitch');
    if (typeof data.eventMode === 'boolean' && !eventSwitch.dataset.saving) {
        eventSwitch.checked = data.eventMode;
        eventSwitch.disabled = false;
    }

    if (!data.animations) return;
    latestStatus = data;
    const current = data.animations.find(a => a.id === data.currentAnimation);
    const event = data.activeHoliday;
    const scheduled = event ? event + (data.holidayExclusive ? ' only' : ' · 9 of 10 slots') : 'Year-round rotation';
    document.getElementById('playbackStatus').textContent =
        (data.autoSwitching ? scheduled : 'Manual') + ' · ' + (current?.name || 'Idle');

    if (!playlist.options.length) {
        const holidays = [...new Set(data.animations.flatMap(holidaysFor))].sort();
        playlist.add(new Option('Year-round', ''));
        for (const name of holidays) playlist.add(new Option(name, name));
        playlist.disabled = false;
    }
    // Follow the schedule until the user explicitly browses another list.
    if (!browsing) playlist.value = event || '';
    renderPlaylist();
  }

  const playlist = document.getElementById('playlist');
  let latestStatus, browsing = false;
  playlist.onchange = () => {
      browsing = true;
      renderPlaylist();
  };

  function holidaysFor(anim) {
      return anim.holiday ? anim.holiday.split(' / ') : [];
  }

  function renderPlaylist() {
      const event = playlist.value;
      const visible = animationsByName(latestStatus.animations.filter(a =>
          event ? holidaysFor(a).includes(event) : a.yearRound));
      const shared = visible.filter(a => a.yearRound && a.holiday).length;
      document.getElementById('playlistTitle').textContent = (event || 'Year-round') + ' playlist';
      document.getElementById('playlistCount').textContent = visible.length + ' effects';
      document.getElementById('playlistSummary').textContent = event
          ? shared + ' year-round · ' + (visible.length - shared) + ' holiday only'
          : shared + ' also appear in holiday playlists.';

      const list = document.getElementById('animationsList');
      const rows = visible.map(anim => {
          const live = anim.id === latestStatus.currentAnimation;
          const row = document.createElement('div');
          row.className = 'anim-row' + (live ? ' live' : '');
          const name = document.createElement('div');
          name.className = 'anim-name';
          name.textContent = anim.name;
          if (anim.holiday) {
              const badge = document.createElement('span');
              badge.className = anim.yearRound ? 'badge' : 'badge exclusive';
              badge.textContent = !event ? 'Also in ' + anim.holiday :
                  (anim.yearRound ? 'Also year-round' : 'Holiday only');
              name.append(badge);
          }
          if (!anim.enabled) {
              const disabled = document.createElement('small');
              disabled.textContent = 'Manual only';
              name.append(disabled);
          }
          const controls = document.createElement('div');
          controls.className = 'anim-controls';
          const play = document.createElement('button');
          play.className = 'btn-small play';
          play.textContent = live ? 'Playing' : 'Play';
          play.setAttribute('aria-label', play.textContent + ' ' + anim.name);
          play.disabled = live;
          play.onclick = () => playAnimation(anim.id);
          controls.append(play);
          if (anim.hasConfig) {
              const config = document.createElement('button');
              config.className = 'btn-small';
              config.textContent = '⚙';
              config.setAttribute('aria-label', 'Configure ' + anim.name);
              config.onclick = () => openAnimConfig(anim.id, anim.name);
              controls.append(config);
          }
          row.append(name, controls);
          return row;
      });
      list.replaceChildren(...rows);
  }

  async function toggleEventMode(input) {
    const enabled = input.checked;
    input.disabled = true;
    input.dataset.saving = 'true';
    try {
      const response = await fetch('/api/config/global', {
        method: 'POST',
        headers: {'Content-Type': 'application/json'},
        body: JSON.stringify({eventMode: enabled})
      });
      if (!response.ok) throw new Error();
    } catch {
      input.checked = !enabled;
      alert('Could not save Event Mode');
    } finally {
      delete input.dataset.saving;
      input.disabled = false;
    }
  }

  function toggleAutoSwitch() {
    fetch('/api/autoswitch', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ enabled: document.getElementById('autoSwitch').checked })
    });
  }

  function playAnimation(id) {
    fetch('/api/animation', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ id: id })
    });
  }

  function fetchGlobalConfig() {
      fetch('/api/config/global')
      .then(res => res.json())
      .then(data => {
          if (data.rainbowBrightness !== undefined) {
              document.getElementById('global_rainbowBrightness').value = data.rainbowBrightness;
          }
          document.getElementById('global_eventLeadDays').value = data.eventLeadDays || 14;
          if (data.autoResumeMinutes !== undefined) {
              document.getElementById('global_autoResumeMinutes').value = data.autoResumeMinutes;
          }
          if (data.sleepEnabled !== undefined) {
              document.getElementById('global_sleepToggle').checked = data.sleepEnabled;
          }
          // Emulator state is local but we can reflect current state in modal
          document.getElementById('global_emulatorToggle').checked = emulatorEnabled;

          if (data.animations) {
              const container = document.getElementById('global_animationsList');
              container.innerHTML = '';
              animationsByName(data.animations).forEach(anim => {
                  const div = document.createElement('div');
                  div.style.display = 'flex';
                  div.style.alignItems = 'center';
                  div.style.marginBottom = '5px';
                  
                  const check = document.createElement('input');
                  check.type = 'checkbox';
                  check.id = 'global_anim_' + anim.id;
                  check.defaultChecked = check.checked = anim.enabled;
                  check.style.width = 'auto';
                  check.style.marginRight = '10px';
                  
                  const label = document.createElement('label');
                  label.htmlFor = 'global_anim_' + anim.id;
                  label.textContent = anim.name + (anim.holiday ?
                      (anim.yearRound ? ' · Year-round + ' : ' · Holiday only · ') + anim.holiday : '');
                  label.style.cursor = 'pointer';
                  label.style.marginBottom = '0';
                  
                  div.appendChild(check);
                  div.appendChild(label);
                  container.appendChild(div);
              });
          }
      });
  }

  function fetchStatus() {
      fetch('/api/status')
      .then(res => res.json())
      .then(data => updateUI(data))
      .catch(e => console.log(e));
  }

  function openGlobalSettings() {
      fetchGlobalConfig();
      document.getElementById('globalSettingsModal').style.display = 'flex';
  }

  function closeGlobalSettings() {
      document.getElementById('globalSettingsModal').style.display = 'none';
  }

  function saveGlobalConfig() {
      const autoResumeMinutes = Number(document.getElementById('global_autoResumeMinutes').value);
      if (!Number.isInteger(autoResumeMinutes) || autoResumeMinutes < 0 || autoResumeMinutes > 1440) {
          alert('Resume timeout must be a whole number from 0 to 1440 minutes.');
          return;
      }
      const config = {
          eventMode: document.getElementById('eventSwitch').checked,
          eventLeadDays: Number(document.getElementById('global_eventLeadDays').value),
          autoResumeMinutes: autoResumeMinutes,
          rainbowBrightness: parseInt(document.getElementById('global_rainbowBrightness').value),
          sleepEnabled: document.getElementById('global_sleepToggle').checked,
          animations: []
      };
      
      // Update local emulator state immediately
      const newEmulatorState = document.getElementById('global_emulatorToggle').checked;
      if (emulatorEnabled !== newEmulatorState) {
          emulatorEnabled = newEmulatorState;
          toggleEmulator();
      }

      const container = document.getElementById('global_animationsList');
      const inputs = container.querySelectorAll('input[type=checkbox]');
      inputs.forEach(input => {
          if (input.checked === input.defaultChecked) return;
          const id = parseInt(input.id.replace('global_anim_', ''));
          config.animations.push({
              id: id,
              enabled: input.checked
          });
      });

      fetch('/api/config/global', {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(config)
      }).then(res => {
          if (res.ok) {
            closeGlobalSettings();
            // alert('Saved Global Settings'); // Optional: remove alert for smoother UX
          }
          else alert('Error saving global settings');
      });
  }

  function openAnimConfig(id, name) {
      currentAnimId = id;
      document.getElementById('animConfigTitle').innerText = 'Config: ' + name;
      document.getElementById('animConfigSection').style.display = 'flex';
      document.getElementById('animConfigFields').innerHTML = 'Loading...';

      fetch('/api/config?id=' + id)
      .then(res => res.json())
      .then(data => {
          currentAnimConfig = data;
          const container = document.getElementById('animConfigFields');
          container.innerHTML = '';
          const keys = Object.keys(data);
          const relevantKeys = keys.filter(k => k !== 'enabled');
          
          if (relevantKeys.length === 0) {
              container.innerHTML = 'No configuration available for this animation.';
          } else {
              relevantKeys.forEach(key => {
                  const val = data[key];
                  const div = document.createElement('div');
                  div.className = 'config-field';
                  const label = document.createElement('label');
                  label.innerText = key === 'scale' ? (name === 'Snowfall' ? 'Trail length' : 'Pattern scale (lower = broader colors)') : key;
                  div.appendChild(label);
                  const input = document.createElement(key === 'palette' ? 'select' : 'input');
                  input.id = 'cfg_' + key;
                  if (key === 'palette') {
                      ['Aurora', 'Ocean', 'Rainbow', 'Sunset', 'Lava', 'Rose', 'Liberty', 'Spooky', 'Holly', 'Champagne', 'Sunlight'].forEach((name, id) => {
                          const option = document.createElement('option');
                          option.value = id;
                          option.textContent = name;
                          input.appendChild(option);
                      });
                      input.value = val;
                  } else if (typeof val === 'number') {
                      input.type = 'number';
                      input.step = 'any';
                      if (keys.includes('brightness')) {
                          const limits = {speed: [0, 3, 0.05], scale: [0.25, 3, 0.05], brightness: [0, 255, 1]};
                          if (limits[key]) [input.min, input.max, input.step] = limits[key];
                      }
                      input.value = val;
                  } else if (typeof val === 'boolean') {
                      input.type = 'checkbox';
                      input.checked = val;
                  } else {
                      input.type = 'text';
                      input.value = val;
                  }
                  div.appendChild(input);
                  container.appendChild(div);
              });
          }
      });
  }

  function saveAnimConfig() {
      if (currentAnimId === -1) return;
      const newConfig = { ...currentAnimConfig };
      Object.keys(currentAnimConfig).forEach(key => {
          if (key === 'enabled') return; // Don't overwrite enabled from here
          const input = document.getElementById('cfg_' + key);
          if (input) {
            if (key === 'palette') {
                newConfig[key] = parseInt(input.value, 10);
            } else if (input.type === 'checkbox') {
                newConfig[key] = input.checked;
            } else if (input.type === 'number') {
                newConfig[key] = parseFloat(input.value);
            } else {
                newConfig[key] = input.value;
            }
          }
      });

      fetch('/api/config?id=' + currentAnimId, {
          method: 'POST',
          headers: { 'Content-Type': 'application/json' },
          body: JSON.stringify(newConfig)
      }).then(res => {
          if (res.ok) {
              closeAnimConfig();
          } else {
              alert('Error saving');
          }
      });
  }

  function closeAnimConfig() {
      document.getElementById('animConfigSection').style.display = 'none';
  }

  function startHeartbeat() {
      stopHeartbeat();
      heartbeatInterval = setInterval(() => {
          if (websocket && websocket.readyState === WebSocket.OPEN) {
              websocket.send(JSON.stringify({type: 'ping'}));
          }
      }, 5000);
  }

  function stopHeartbeat() {
      if (heartbeatInterval) clearInterval(heartbeatInterval);
      if (connectionTimeout) clearTimeout(connectionTimeout);
  }

  function resetConnectionTimeout() {
      if (connectionTimeout) clearTimeout(connectionTimeout);
      connectionTimeout = setTimeout(() => {
          console.log('Timeout');
          if (websocket) websocket.close();
      }, 10000);
  }
)js";

#endif
