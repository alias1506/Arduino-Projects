/*
  ESP32-CAM Dashboard v6 — Instant Flash & Stop Response + Smooth Stream
  Author: GPT-5
*/

#include "esp_camera.h"
#include <WiFi.h>
#include "esp_http_server.h"

// ==== CAMERA PINS (AI Thinker / OV3660) ====
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#define FLASH_LED_PIN      4

// ==== WIFI CONFIG ====
const char* ssid = "Gourab";
const char* password = "Gourab@15062001";

// ==== GLOBALS ====
httpd_handle_t camera_httpd = NULL;
volatile bool stream_active = false;
volatile bool stop_stream_flag = false;
volatile bool flashEnabled = false;

unsigned long last_frame_time = 0;
int frame_count = 0;
float current_fps = 0.0;

#define LOG_BUFFER_SIZE 8192
String logBuffer;

void addLog(const String &msg) {
  String entry = "[" + String(millis()) + "] " + msg;
  logBuffer += entry + "\n";
  if (logBuffer.length() > LOG_BUFFER_SIZE)
    logBuffer.remove(0, logBuffer.length() - LOG_BUFFER_SIZE);
  Serial.println(entry);
}

// ==== STREAM HANDLER ====
static esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t *fb = NULL;
  const char* BOUNDARY = "\r\n--frame\r\n";
  const char* HEADER = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

  httpd_resp_set_type(req, "multipart/x-mixed-replace;boundary=frame");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");

  addLog("Stream started");
  stream_active = true;
  stop_stream_flag = false;

  while (!stop_stream_flag) {
    fb = esp_camera_fb_get();
    if (!fb) { vTaskDelay(1); continue; }

    char buf[64];
    size_t len = snprintf(buf, sizeof(buf), HEADER, fb->len);

    if (httpd_resp_send_chunk(req, BOUNDARY, strlen(BOUNDARY)) != ESP_OK) break;
    if (httpd_resp_send_chunk(req, buf, len) != ESP_OK) break;
    if (httpd_resp_send_chunk(req, (const char*)fb->buf, fb->len) != ESP_OK) break;

    esp_camera_fb_return(fb);

    frame_count++;
    unsigned long now = millis();
    if (now - last_frame_time >= 1000) {
      current_fps = frame_count * 1000.0 / (now - last_frame_time);
      frame_count = 0;
      last_frame_time = now;
    }

    vTaskDelay(1); // allow other requests like /stop or /flash to respond instantly
  }

  httpd_resp_send_chunk(req, "\r\n--frame--\r\n", strlen("\r\n--frame--\r\n"));
  addLog("Stream stopped");
  stream_active = false;
  stop_stream_flag = false;
  return ESP_OK;
}

// ==== CONTROL HANDLERS ====
static void setCORS(httpd_req_t *req) {
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
}

static esp_err_t start_handler(httpd_req_t *req) {
  setCORS(req);
  stream_active = true;
  stop_stream_flag = false;
  addLog("Stream start requested");
  httpd_resp_sendstr(req, "OK");
  return ESP_OK;
}

static esp_err_t stop_handler(httpd_req_t *req) {
  setCORS(req);
  stop_stream_flag = true; // ends stream quickly
  addLog("Stream stop requested");
  httpd_resp_sendstr(req, "OK");
  return ESP_OK;
}

static esp_err_t flash_handler(httpd_req_t *req) {
  setCORS(req);
  flashEnabled = !flashEnabled;
  digitalWrite(FLASH_LED_PIN, flashEnabled ? HIGH : LOW);
  addLog(flashEnabled ? "Flash ON" : "Flash OFF");
  httpd_resp_sendstr(req, flashEnabled ? "ON" : "OFF");
  return ESP_OK;
}

static esp_err_t fps_handler(httpd_req_t *req) {
  setCORS(req);
  char buf[16];
  snprintf(buf, sizeof(buf), "%.1f", current_fps);
  httpd_resp_sendstr(req, buf);
  return ESP_OK;
}

static esp_err_t logs_handler(httpd_req_t *req) {
  setCORS(req);
  httpd_resp_set_type(req, "text/plain");
  return httpd_resp_send(req, logBuffer.c_str(), logBuffer.length());
}

static esp_err_t status_handler(httpd_req_t *req) {
  setCORS(req);
  char buf[128];
  snprintf(buf, sizeof(buf),
    "{\"ip\":\"%s\",\"stream\":%s,\"flash\":%s}",
    WiFi.localIP().toString().c_str(),
    stream_active ? "true" : "false",
    flashEnabled ? "true" : "false");
  httpd_resp_sendstr(req, buf);
  return ESP_OK;
}

// ==== WEB DASHBOARD ====
static esp_err_t index_handler(httpd_req_t *req) {
  setCORS(req);
  const char* page = R"rawliteral(
<!DOCTYPE html>
<html class="h-full">
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<script src="https://cdn.tailwindcss.com"></script>
<title>ESP32-CAM Dashboard</title>
<style>
html,body{height:100%;overflow:hidden;margin:0;}
pre#logs{font-size:10px;white-space:pre-wrap;word-break:break-word;overflow-x:hidden;}
</style>
</head>
<body class="bg-slate-900 text-slate-100 flex h-full">
<aside class="w-72 bg-slate-800 p-4 flex flex-col gap-3">
<div class="flex items-center gap-2">
<svg xmlns="http://www.w3.org/2000/svg" class="w-8 h-8 text-emerald-400" fill="none" viewBox="0 0 24 24" stroke="currentColor">
<path stroke-linecap="round" stroke-linejoin="round" stroke-width="1.5" d="M12 6v6l4 2"/>
</svg>
<div>
<div class="text-lg font-bold">ESP32-CAM</div>
<div id="ip" class="text-xs text-slate-400">Connecting...</div>
</div>
</div>

<button id="startBtn" class="px-3 py-2 bg-emerald-600 hover:bg-emerald-700 rounded font-medium">Start Stream</button>
<button id="stopBtn" disabled class="px-3 py-2 bg-gray-600 rounded font-medium cursor-not-allowed">Stop Stream</button>
<button id="flashBtn" class="px-3 py-2 bg-amber-400 text-slate-900 rounded hover:bg-amber-500 font-medium">Toggle Flash</button>

<div class="text-xs text-slate-400">Frame Rate</div>
<div id="fps" class="text-xl font-bold">0.0 FPS</div>

<div class="text-xs text-slate-400">Serial Monitor</div>
<pre id="logs" class="bg-black/60 text-green-400 p-2 rounded flex-1 overflow-y-auto"></pre>
</aside>

<main class="flex-1 flex items-center justify-center bg-black">
<img id="stream" class="max-w-full max-h-full object-contain" src="" alt="camera">
</main>

<script>
const startBtn=document.getElementById('startBtn');
const stopBtn=document.getElementById('stopBtn');
const flashBtn=document.getElementById('flashBtn');
const streamImg=document.getElementById('stream');
const logs=document.getElementById('logs');
const fpsEl=document.getElementById('fps');
const ipEl=document.getElementById('ip');

async function get(u){try{return await fetch(u,{cache:"no-store"});}catch(e){return null;}}
function log(m){logs.textContent+=m+"\\n";logs.scrollTop=logs.scrollHeight;}

async function updateStatus(){
  let s=await get('/status');
  if(s){let j=await s.json();
    ipEl.textContent=j.ip;
    stopBtn.disabled=!j.stream;
    stopBtn.className=j.stream?'px-3 py-2 bg-rose-600 hover:bg-rose-700 rounded font-medium':'px-3 py-2 bg-gray-600 rounded font-medium cursor-not-allowed';
  }
}

startBtn.onclick=async()=>{
  await get('/start');
  streamImg.src='/stream';
  log('Stream started');
  updateStatus();
};
stopBtn.onclick=async()=>{
  await get('/stop');
  streamImg.src='';
  log('Stream stopped');
  updateStatus();
};
flashBtn.onclick=async()=>{
  let r=await get('/flash');
  if(r){let t=await r.text();log('Flash: '+t);}
};

async function poll(){
  let f=await get('/fps');
  if(f){let txt=await f.text();fpsEl.textContent=parseFloat(txt||0).toFixed(1)+' FPS';}
  let l=await get('/logs');
  if(l){logs.textContent=await l.text();logs.scrollTop=logs.scrollHeight;}
  updateStatus();
}
setInterval(poll,2000);
window.onload=updateStatus;
</script>
</body>
</html>
)rawliteral";

  httpd_resp_set_type(req, "text/html");
  return httpd_resp_send(req, page, strlen(page));
}

// ==== SERVER INIT ====
void startCameraServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  config.lru_purge_enable = true;

  if (httpd_start(&camera_httpd, &config) == ESP_OK) {
    static httpd_uri_t index_uri  = { "/", HTTP_GET, index_handler, NULL };
    static httpd_uri_t stream_uri = { "/stream", HTTP_GET, stream_handler, NULL };
    static httpd_uri_t start_uri  = { "/start", HTTP_GET, start_handler, NULL };
    static httpd_uri_t stop_uri   = { "/stop", HTTP_GET, stop_handler, NULL };
    static httpd_uri_t fps_uri    = { "/fps", HTTP_GET, fps_handler, NULL };
    static httpd_uri_t flash_uri  = { "/flash", HTTP_GET, flash_handler, NULL };
    static httpd_uri_t logs_uri   = { "/logs", HTTP_GET, logs_handler, NULL };
    static httpd_uri_t status_uri = { "/status", HTTP_GET, status_handler, NULL };

    httpd_register_uri_handler(camera_httpd, &index_uri);
    httpd_register_uri_handler(camera_httpd, &stream_uri);
    httpd_register_uri_handler(camera_httpd, &start_uri);
    httpd_register_uri_handler(camera_httpd, &stop_uri);
    httpd_register_uri_handler(camera_httpd, &fps_uri);
    httpd_register_uri_handler(camera_httpd, &flash_uri);
    httpd_register_uri_handler(camera_httpd, &logs_uri);
    httpd_register_uri_handler(camera_httpd, &status_uri);
  }
}

// ==== SETUP ====
void setup() {
  Serial.begin(115200);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, LOW);

  WiFi.begin(ssid, password);
  addLog("Connecting to WiFi...");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  addLog("Connected! IP: " + WiFi.localIP().toString());

  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM; config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM; config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM; config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM; config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 16000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.frame_size = FRAMESIZE_VGA;
  config.jpeg_quality = 15;
  config.fb_count = 2;
  config.grab_mode = CAMERA_GRAB_LATEST;

  if (esp_camera_init(&config) != ESP_OK) {
    addLog("Camera init failed!");
    while (true) delay(1000);
  }

  addLog("Camera initialized");
  startCameraServer();
  addLog("Server started: open http://" + WiFi.localIP().toString());
}

// ==== LOOP ====
void loop() { delay(50); }
