/* ESP32 Radar: Servo + Ultrasonic + WebSocket + Embedded HTML/Tailwind
   - Red dots for object detection with water ripple fade effect
   - No distance labels, clean radar display
   - Author: assistant
*/

#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <ESP32Servo.h>

const char* ssid = "Gourab";
const char* password = "Gourab@15062001";

WebServer server(80);
WebSocketsServer webSocket = WebSocketsServer(81);

Servo myServo;
const int SERVO_PIN = 13;   // change if needed
const int TRIG_PIN  = 26;
const int ECHO_PIN  = 27;

const int MAX_SENSOR_CM = 150; // ultrasonic sensor physical limit
const int RADAR_MAX_CM = 150;  // radar rings 0..150cm
const int MIN_DETECTION_CM = 5;  // minimum valid detection distance
const int MAX_DETECTION_CM = 140; // maximum valid detection distance (ignore sensor limit readings)

// Servo control - NO automatic sweeping
int servoAngle = 90;           // Current servo position (start at center)
unsigned long lastSend = 0;
const unsigned long SEND_INTERVAL_MS = 100; // send every 100ms

String webpage = R"rawliteral(
<!doctype html>
<html>
<head>
  <meta charset="utf-8" />
  <meta name="viewport" content="width=device-width,initial-scale=1" />
  <title>ESP32 Radar</title>
  <script src="https://cdn.tailwindcss.com"></script>
  <style>
    body { 
      -webkit-font-smoothing: antialiased; 
      -moz-osx-font-smoothing: grayscale; 
      background-color: #0f172a;
      margin: 0;
      padding: 0;
      height: 100vh;
      overflow: hidden;
      font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
    }
    
    /* Water ripple animation keyframes */
    @keyframes ripple {
      0% {
        opacity: 1;
        transform: scale(1);
      }
      50% {
        opacity: 0.6;
        transform: scale(2);
      }
      100% {
        opacity: 0;
        transform: scale(3);
      }
    }
    
    @keyframes ripple2 {
      0% {
        opacity: 0.8;
        transform: scale(1);
      }
      50% {
        opacity: 0.4;
        transform: scale(2.5);
      }
      100% {
        opacity: 0;
        transform: scale(4);
      }
    }
    
    @keyframes ripple3 {
      0% {
        opacity: 0.6;
        transform: scale(1);
      }
      50% {
        opacity: 0.3;
        transform: scale(3);
      }
      100% {
        opacity: 0;
        transform: scale(5);
      }
    }
    
    .blip { 
      transition: opacity 0.3s ease-out; 
    }
    
    .ripple-fade .blip-dot {
      animation: none;
    }
    
    .ripple-fade .ripple-ring1 {
      animation: ripple 2s ease-out forwards;
    }
    
    .ripple-fade .ripple-ring2 {
      animation: ripple2 2.2s ease-out 0.1s forwards;
    }
    
    .ripple-fade .ripple-ring3 {
      animation: ripple3 2.4s ease-out 0.2s forwards;
    }
    
    .fixed-layout {
      height: 100vh;
      display: flex;
      padding: 1rem;
      gap: 1rem;
      box-sizing: border-box;
    }
    .radar-container {
      flex: 1;
      display: flex;
      flex-direction: column;
      background: #1e293b;
      border-radius: 1rem;
      padding: 1.5rem;
      box-sizing: border-box;
    }
    .control-container {
      width: 320px;
      display: flex;
      flex-direction: column;
      background: #1e293b;
      border-radius: 1rem;
      padding: 1.5rem;
      box-sizing: border-box;
    }
    .radar-svg-container {
      flex: 1;
      display: flex;
      align-items: center;
      justify-content: center;
      min-height: 0;
      padding: 20px;
    }
    #radar {
      width: 100%;
      height: auto;
      max-height: 100%;
      max-width: 100%;
    }
  </style>
</head>
<body class="bg-slate-900 text-slate-100">
  <div class="fixed-layout">
    <!-- Radar Display -->
    <div class="radar-container">
      <h1 class="text-2xl font-bold mb-4 text-center text-white">ESP32 Radar</h1>
      
      <div class="radar-svg-container">
        <svg id="radar" viewBox="-200 -40 400 240" preserveAspectRatio="xMidYMid meet"></svg>
      </div>
      
      <div class="mt-4 text-center">
        <div class="text-sm text-slate-300 mb-3">
          Range: <strong class="text-green-400">0 — 140 cm</strong> (detecting objects only)
        </div>
        <div class="flex justify-center gap-3">
          <button id="sweepBtn" class="px-6 py-2 bg-blue-600 hover:bg-blue-700 rounded-lg text-sm font-medium transition-colors">
            Start Auto Sweep
          </button>
          <button id="stopBtn" class="px-6 py-2 bg-red-600 hover:bg-red-700 rounded-lg text-sm font-medium transition-colors">
            Stop Sweep
          </button>
        </div>
      </div>
    </div>

    <!-- Control Panel -->
    <div class="control-container">
      <h2 class="text-xl font-semibold mb-4 text-white">Control Panel</h2>
      
      <!-- Servo Control -->
      <div class="mb-6">
        <label class="block text-sm font-medium mb-3 text-slate-200">
          Servo Angle: <span id="angleDisplay" class="text-green-400 font-bold">90</span>°
        </label>
        <input type="range" id="angleSlider" min="0" max="180" value="90" 
               class="w-full h-3 bg-slate-600 rounded-lg cursor-pointer slider">
      </div>
      
      <!-- Status Display -->
      <div class="mb-6 p-4 bg-slate-700 rounded-lg">
        <h3 class="text-sm font-semibold mb-3 text-slate-200">Status</h3>
        <div class="space-y-2 text-sm">
          <div class="flex justify-between">
            <span class="text-slate-400">Current angle:</span>
            <span id="curAngle" class="text-white font-medium">90°</span>
          </div>
          <div class="flex justify-between">
            <span class="text-slate-400">Distance:</span>
            <span id="curDist" class="text-white font-medium">—</span>
          </div>
          <div class="flex justify-between">
            <span class="text-slate-400">Detection:</span>
            <span id="detectionStatus" class="text-slate-400 font-medium">Clear</span>
          </div>
          <div class="flex justify-between">
            <span class="text-slate-400">Mode:</span>
            <span id="sweepStatus" class="text-yellow-400 font-medium">Manual</span>
          </div>
        </div>
      </div>
      
      <!-- Quick Actions -->
      <div class="space-y-3">
        <button id="center" class="w-full px-4 py-2 bg-slate-600 hover:bg-slate-500 rounded-lg text-sm transition-colors">
          Center (90°)
        </button>
        <button id="leftmost" class="w-full px-4 py-2 bg-slate-600 hover:bg-slate-500 rounded-lg text-sm transition-colors">
          Left Edge (0°)
        </button>
        <button id="rightmost" class="w-full px-4 py-2 bg-slate-600 hover:bg-slate-500 rounded-lg text-sm transition-colors">
          Right Edge (180°)
        </button>
      </div>
      
      <div class="mt-6 pt-4 border-t border-slate-600">
        <div class="text-xs text-slate-400 text-center">
          <a id="help" href="#" class="text-indigo-400 hover:text-indigo-300 underline">Refresh Connection</a>
        </div>
      </div>
    </div>
  </div>

<script>
(() => {
  const wsPort = 81;
  const host = location.hostname;
  const wsUrl = (location.protocol === 'https:' ? 'wss' : 'ws') + '://' + host + ':' + wsPort + '/';
  let ws = new WebSocket(wsUrl);

  const RADAR_MAX = 150;
  const SENSOR_MAX = 200;
  const MIN_DETECT = 5;      // Minimum detection distance
  const MAX_DETECT = 140;    // Maximum detection distance (filter out sensor limit readings)

  const svg = document.getElementById('radar');
  const centerX = 0;     // X center of radar
  const centerY = 150;   // Y position of semicircle baseline (bottom of semicircle)
  const radarRadius = 150; // Radius of the radar display

  const radiusScale = (rCm) => (rCm / RADAR_MAX) * radarRadius;

  function buildRadar() {
    while (svg.firstChild) svg.removeChild(svg.firstChild);
    
    // Background semicircle - properly centered
    const bg = document.createElementNS('http://www.w3.org/2000/svg','path');
    bg.setAttribute('d', `M ${-radarRadius} ${centerY} A ${radarRadius} ${radarRadius} 0 0 1 ${radarRadius} ${centerY} Z`);
    bg.setAttribute('fill', '#0f172a');
    bg.setAttribute('stroke', '#1e293b');
    bg.setAttribute('stroke-width', '2');
    svg.appendChild(bg);

    // Range rings (semicircles) - all centered on the same point
    const rings = [30, 60, 90, 120, 150];
    rings.forEach((r, index) => {
      const pxR = radiusScale(r);
      const arc = document.createElementNS('http://www.w3.org/2000/svg','path');
      arc.setAttribute('d', `M ${-pxR} ${centerY} A ${pxR} ${pxR} 0 0 1 ${pxR} ${centerY}`);
      arc.setAttribute('fill', 'none');
      arc.setAttribute('stroke', '#334155');
      arc.setAttribute('stroke-width', '1');
      svg.appendChild(arc);

      // Distance labels - positioned at top of each ring to avoid clustering
      if (index % 2 === 0) { // Only show every other label to reduce clutter
        const label = document.createElementNS('http://www.w3.org/2000/svg','text');
        label.setAttribute('x', 0);
        label.setAttribute('y', centerY - pxR - 8);
        label.setAttribute('fill', '#94a3b8');
        label.setAttribute('font-size', '11');
        label.setAttribute('font-family', 'monospace');
        label.setAttribute('text-anchor', 'middle');
        label.textContent = `${r} cm`;
        svg.appendChild(label);
      }
    });

    // Angle markers and labels
    const angleStep = 30;
    for (let a = 0; a <= 180; a += angleStep) {
      const pxR = radiusScale(150);
      const p = polarToCartesian(centerX, centerY, pxR + 8, a);
      const p2 = polarToCartesian(centerX, centerY, pxR - 8, a);
      
      // Angle lines - all radiating from center
      const line = document.createElementNS('http://www.w3.org/2000/svg','line');
      line.setAttribute('x1', centerX);  // Start from exact center
      line.setAttribute('y1', centerY);  // Start from exact center
      line.setAttribute('x2', p2.x);
      line.setAttribute('y2', p2.y);
      line.setAttribute('stroke', '#475569');
      line.setAttribute('stroke-width', '1');
      svg.appendChild(line);

      // Angle labels - positioned with proper spacing to avoid overlap
      const t = document.createElementNS('http://www.w3.org/2000/svg','text');
      const labelRadius = pxR + 35; // Increased distance from radar edge
      const pLabel = polarToCartesian(centerX, centerY, labelRadius, a);
      
      t.setAttribute('x', pLabel.x);
      t.setAttribute('y', pLabel.y + 5);
      t.setAttribute('fill', '#94a3b8');
      t.setAttribute('font-size', '12');
      t.setAttribute('font-family', 'monospace');
      t.setAttribute('font-weight', 'bold');
      
      // Text anchor based on position to prevent overlap
      if (a === 0) {
        t.setAttribute('text-anchor', 'end');
      } else if (a === 180) {
        t.setAttribute('text-anchor', 'start');
      } else {
        t.setAttribute('text-anchor', 'middle');
      }
      
      t.textContent = a + '°';
      svg.appendChild(t);
    }

    // Center baseline - horizontal line across the diameter
    const baseline = document.createElementNS('http://www.w3.org/2000/svg','line');
    baseline.setAttribute('x1', -radarRadius);
    baseline.setAttribute('y1', centerY);
    baseline.setAttribute('x2', radarRadius);
    baseline.setAttribute('y2', centerY);
    baseline.setAttribute('stroke', '#475569');
    baseline.setAttribute('stroke-width', '2');
    svg.appendChild(baseline);

    // Center point marker for reference
    const centerPoint = document.createElementNS('http://www.w3.org/2000/svg','circle');
    centerPoint.setAttribute('cx', centerX);
    centerPoint.setAttribute('cy', centerY);
    centerPoint.setAttribute('r', '3');
    centerPoint.setAttribute('fill', '#475569');
    svg.appendChild(centerPoint);

    // Sweep line - starts from exact center
    const sweep = document.createElementNS('http://www.w3.org/2000/svg','line');
    sweep.setAttribute('id', 'sweepLine');
    sweep.setAttribute('x1', centerX);     // Exact center X
    sweep.setAttribute('y1', centerY);     // Exact center Y (baseline)
    sweep.setAttribute('x2', centerX);     // Initial position (pointing up)
    sweep.setAttribute('y2', centerY - radarRadius); // Initial position (pointing up)
    sweep.setAttribute('stroke', '#22c55e');
    sweep.setAttribute('stroke-width', '3');
    sweep.setAttribute('stroke-opacity', '0.9');
    svg.appendChild(sweep);

    // Blips container
    const blipGroup = document.createElementNS('http://www.w3.org/2000/svg','g');
    blipGroup.setAttribute('id','blips');
    svg.appendChild(blipGroup);
  }

  function polarToCartesian(cx, cy, r, angleDeg) {
    const rad = (angleDeg) * Math.PI/180.0;
    const x = cx + r * Math.cos(Math.PI - rad);
    const y = cy - r * Math.sin(rad);
    return {x, y};
  }

  buildRadar();

  const sweepLine = document.getElementById('sweepLine');
  const blipGroup = document.getElementById('blips');
  const angleSlider = document.getElementById('angleSlider');
  const angleDisplay = document.getElementById('angleDisplay');

  let blipId = 0;

  function addBlip(angle, distance) {
    // FILTER: Only show blips for actual object detections
    if (distance > MAX_DETECT || distance < MIN_DETECT) return;
    
    const pxR = (distance / RADAR_MAX) * radarRadius;
    const p = polarToCartesian(centerX, centerY, pxR, angle);
    
    const g = document.createElementNS('http://www.w3.org/2000/svg','g');
    const id = 'blip' + (++blipId);
    g.setAttribute('id', id);
    g.setAttribute('class', 'blip');
    
    // Main red dot - solid and bright
    const mainDot = document.createElementNS('http://www.w3.org/2000/svg','circle');
    mainDot.setAttribute('class', 'blip-dot');
    mainDot.setAttribute('cx', p.x);
    mainDot.setAttribute('cy', p.y);
    mainDot.setAttribute('r', 6);
    mainDot.setAttribute('fill', '#ef4444');
    mainDot.setAttribute('stroke', '#fca5a5');
    mainDot.setAttribute('stroke-width', '2');
    g.appendChild(mainDot);
    
    // Ripple rings for water effect - initially invisible
    const ripple1 = document.createElementNS('http://www.w3.org/2000/svg','circle');
    ripple1.setAttribute('class', 'ripple-ring1');
    ripple1.setAttribute('cx', p.x);
    ripple1.setAttribute('cy', p.y);
    ripple1.setAttribute('r', 6);
    ripple1.setAttribute('fill', 'none');
    ripple1.setAttribute('stroke', '#ef4444');
    ripple1.setAttribute('stroke-width', '2');
    ripple1.setAttribute('stroke-opacity', '0.7');
    ripple1.style.transformOrigin = `${p.x}px ${p.y}px`;
    g.appendChild(ripple1);
    
    const ripple2 = document.createElementNS('http://www.w3.org/2000/svg','circle');
    ripple2.setAttribute('class', 'ripple-ring2');
    ripple2.setAttribute('cx', p.x);
    ripple2.setAttribute('cy', p.y);
    ripple2.setAttribute('r', 6);
    ripple2.setAttribute('fill', 'none');
    ripple2.setAttribute('stroke', '#f87171');
    ripple2.setAttribute('stroke-width', '1');
    ripple2.setAttribute('stroke-opacity', '0.5');
    ripple2.style.transformOrigin = `${p.x}px ${p.y}px`;
    g.appendChild(ripple2);
    
    const ripple3 = document.createElementNS('http://www.w3.org/2000/svg','circle');
    ripple3.setAttribute('class', 'ripple-ring3');
    ripple3.setAttribute('cx', p.x);
    ripple3.setAttribute('cy', p.y);
    ripple3.setAttribute('r', 6);
    ripple3.setAttribute('fill', 'none');
    ripple3.setAttribute('stroke', '#fca5a5');
    ripple3.setAttribute('stroke-width', '1');
    ripple3.setAttribute('stroke-opacity', '0.3');
    ripple3.style.transformOrigin = `${p.x}px ${p.y}px`;
    g.appendChild(ripple3);
    
    blipGroup.appendChild(g);

    // Start ripple effect after 2 seconds
    setTimeout(() => {
      g.classList.add('ripple-fade');
    }, 2000);

    // Remove entire blip after ripple animation completes
    setTimeout(() => {
      const el = document.getElementById(id);
      if (el) el.remove();
    }, 6500); // 2s delay + 2.4s animation + 2.1s buffer
  }

  function updateSweepLine(angle) {
    // Calculate sweep line endpoint from exact center
    const pxR = radarRadius;
    const p2 = polarToCartesian(centerX, centerY, pxR, angle);
    sweepLine.setAttribute('x2', p2.x);
    sweepLine.setAttribute('y2', p2.y);
    document.getElementById('curAngle').textContent = angle + '°';
    angleSlider.value = angle;
    angleDisplay.textContent = angle;
  }

  function updateDetectionStatus(distance) {
    const statusEl = document.getElementById('detectionStatus');
    if (distance >= MIN_DETECT && distance <= MAX_DETECT) {
      statusEl.textContent = 'Object Detected';
      statusEl.className = 'text-red-400 font-medium';
    } else {
      statusEl.textContent = 'Clear';
      statusEl.className = 'text-green-400 font-medium';
    }
  }

  // Control handlers
  angleSlider.addEventListener('input', (e) => {
    const angle = parseInt(e.target.value);
    angleDisplay.textContent = angle;
    if (ws.readyState === WebSocket.OPEN) {
      ws.send(`ANGLE:${angle}`);
    }
  });

  document.getElementById('center').addEventListener('click', () => {
    if (ws.readyState === WebSocket.OPEN) {
      ws.send('ANGLE:90');
      angleDisplay.textContent = '90';
      angleSlider.value = 90;
    }
  });

  document.getElementById('leftmost').addEventListener('click', () => {
    if (ws.readyState === WebSocket.OPEN) {
      ws.send('ANGLE:0');
      angleDisplay.textContent = '0';
      angleSlider.value = 0;
    }
  });

  document.getElementById('rightmost').addEventListener('click', () => {
    if (ws.readyState === WebSocket.OPEN) {
      ws.send('ANGLE:180');
      angleDisplay.textContent = '180';
      angleSlider.value = 180;
    }
  });

  document.getElementById('sweepBtn').addEventListener('click', () => {
    if (ws.readyState === WebSocket.OPEN) {
      ws.send('START_SWEEP');
      document.getElementById('sweepStatus').textContent = 'Auto Sweep';
      document.getElementById('sweepStatus').className = 'text-green-400 font-medium';
    }
  });

  document.getElementById('stopBtn').addEventListener('click', () => {
    if (ws.readyState === WebSocket.OPEN) {
      ws.send('STOP_SWEEP');
      document.getElementById('sweepStatus').textContent = 'Manual';
      document.getElementById('sweepStatus').className = 'text-yellow-400 font-medium';
    }
  });

  ws.onmessage = (evt) => {
    try {
      const data = JSON.parse(evt.data);
      const angle = Math.round(data.angle);
      let distance = Math.round(data.distance);
      
      if (distance > SENSOR_MAX) distance = SENSOR_MAX;
      
      updateSweepLine(angle);
      updateDetectionStatus(distance);
      
      // Display distance with clear indication
      if (distance >= SENSOR_MAX || distance >= MAX_DETECT) {
        document.getElementById('curDist').textContent = 'Clear';
      } else {
        document.getElementById('curDist').textContent = distance + ' cm';
      }
      
      // Only add blip if actual object detected (not sensor limit reading)
      if (distance >= MIN_DETECT && distance <= MAX_DETECT) {
        addBlip(angle, distance);
      }
      
    } catch(e) { 
      console.warn('Invalid WebSocket message:', e); 
    }
  };

  ws.onclose = () => {
    document.getElementById('sweepStatus').textContent = 'Disconnected';
    document.getElementById('sweepStatus').className = 'text-red-400 font-medium';
  };

  document.getElementById('help').addEventListener('click', (ev) => {
    ev.preventDefault();
    location.reload();
  });

})();
</script>
</body>
</html>
)rawliteral";

void handleRoot() {
  server.sendHeader("Content-Type", "text/html");
  server.send(200, "text/html", webpage);
}

void onWsEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
  if (type == WStype_CONNECTED) {
    Serial.printf("[WS] Client %u connected\n", num);
  } else if (type == WStype_DISCONNECTED) {
    Serial.printf("[WS] Client %u disconnected\n", num);
  } else if (type == WStype_TEXT) {
    String message = String((char*)payload);
    
    if (message.startsWith("ANGLE:")) {
      int angle = message.substring(6).toInt();
      if (angle >= 0 && angle <= 180) {
        servoAngle = angle;
        myServo.write(servoAngle);
        Serial.printf("Manual angle set to: %d\n", angle);
      }
    } else if (message == "START_SWEEP") {
      Serial.println("Auto sweep started");
    } else if (message == "STOP_SWEEP") {
      Serial.println("Auto sweep stopped");
    }
  }
}

long readUltrasonicCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) return MAX_SENSOR_CM;
  long distCm = (duration / 2) / 29.1;
  if (distCm < 0) distCm = 0;
  if (distCm > MAX_SENSOR_CM) distCm = MAX_SENSOR_CM;
  return distCm;
}

void setup() {
  Serial.begin(115200);
  delay(100);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  myServo.attach(SERVO_PIN);
  myServo.write(servoAngle);
  delay(1000);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting WiFi");
  int wifiAttempts = 0;
  while (WiFi.status() != WL_CONNECTED && wifiAttempts < 60) {
    delay(500);
    Serial.print(".");
    wifiAttempts++;
  }
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.print("Connected! Open in browser: http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println();
    Serial.println("WiFi failed. Starting AP mode...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("ESP32_Radar_AP", "radar1234");
    Serial.print("AP IP: http://");
    Serial.println(WiFi.softAPIP());
  }

  server.on("/", handleRoot);
  server.begin();

  webSocket.begin();
  webSocket.onEvent(onWsEvent);

  Serial.println("Server started!");
  Serial.println("Servo control: Manual mode");
  Serial.printf("Detection range: %d-%d cm\n", MIN_DETECTION_CM, MAX_DETECTION_CM);
}

void loop() {
  server.handleClient();
  webSocket.loop();

  unsigned long now = millis();
  if (now - lastSend >= SEND_INTERVAL_MS) {
    lastSend = now;
    
    long distCm = readUltrasonicCM();
    String payload = "{\"angle\":" + String(servoAngle) + 
                     ",\"distance\":" + String(distCm) + 
                     ",\"ts\":" + String(now) + "}";
    webSocket.broadcastTXT(payload);
  }
  
  delay(10);
}
