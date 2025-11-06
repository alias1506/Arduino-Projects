#include <WiFi.h>
#include "esp_camera.h"
#include "esp_http_server.h"
#include <vector>

// Camera pins for ESP32-CAM (AI-Thinker model)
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

httpd_handle_t stream_httpd = NULL;
httpd_handle_t log_httpd = NULL;

// MJPEG stream boundary
#define PART_BOUNDARY "123456789000000000000987654321"
static const char* _STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char* _STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char* _STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

// Circular buffer for serial logs
#define MAX_LOG_SIZE 10000
std::vector<String> logBuffer;
String currentLog = "";

void addLog(String msg) {
  currentLog += msg + "\n";
  
  // Keep only last 10000 characters
  if (currentLog.length() > MAX_LOG_SIZE) {
    currentLog = currentLog.substring(currentLog.length() - MAX_LOG_SIZE);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(false);
  
  addLog("ESP32-CAM Starting...");
  Serial.println("ESP32-CAM Starting...");
  
  // Initialize camera
  if (initCamera()) {
    addLog("Camera initialized successfully");
    addLog("Camera: OV3660 - Stable 20-25 FPS Mode");
    Serial.println("Camera initialized successfully");
    Serial.println("Camera: OV3660 - Stable 20-25 FPS Mode");
  } else {
    addLog("ERROR: Camera initialization failed!");
    Serial.println("ERROR: Camera initialization failed!");
    return;
  }
  
  // Set WiFi to AP mode ONLY
  WiFi.mode(WIFI_AP);
  
  // Start Access Point
  WiFi.softAP("ESP32-CAM-Setup", "12345678");
  IPAddress IP = WiFi.softAPIP();
  
  addLog("========================================");
  addLog("AP Mode Started");
  addLog("SSID: ESP32-CAM-Setup");
  addLog("Password: 12345678");
  addLog("AP IP Address: " + IP.toString());
  addLog("========================================");
  
  Serial.println("========================================");
  Serial.println("AP Mode Started");
  Serial.println("SSID: ESP32-CAM-Setup");
  Serial.println("Password: 12345678");
  Serial.print("AP IP Address: ");
  Serial.println(IP);
  Serial.println("========================================");
  
  // Start streaming server on port 81
  startStreamServer();
  
  // Start log server on port 80
  startLogServer();
  
  addLog("Ready! Connect to ESP32-CAM-Setup WiFi");
  addLog("Stream URL: http://192.168.4.1:81/stream");
  addLog("Logs URL: http://192.168.4.1/logs");
  addLog("Target FPS: 20-25");
  addLog("========================================");
  
  Serial.println("Ready! Connect to ESP32-CAM-Setup WiFi");
  Serial.println("Stream URL: http://192.168.4.1:81/stream");
  Serial.println("Logs URL: http://192.168.4.1/logs");
  Serial.println("Target FPS: 20-25");
  Serial.println("========================================");
}

void loop() {
  delay(10000);
  
  // Print connected clients count
  static unsigned long lastPrint = 0;
  if (millis() - lastPrint > 30000) {
    lastPrint = millis();
    String msg = "Connected clients: " + String(WiFi.softAPgetStationNum());
    addLog(msg);
    Serial.println(msg);
  }
}

bool initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  
  // 20MHz for stable 20-25 FPS (reduced from 24MHz)
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  
  // STABLE FPS OPTIMIZATION (20-25 FPS)
  if(psramFound()) {
    config.frame_size = FRAMESIZE_VGA; // 640x480
    config.jpeg_quality = 10; // Better quality for stable stream (was 12)
    config.fb_count = 2; // Double buffering (reduced from 3)
    config.grab_mode = CAMERA_GRAB_LATEST; // Always get latest frame
    config.fb_location = CAMERA_FB_IN_PSRAM;
  } else {
    config.frame_size = FRAMESIZE_CIF; // 400x296
    config.jpeg_quality = 12;
    config.fb_count = 1;
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  }
  
  // Initialize camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    String errMsg = "Camera init failed with error 0x" + String(err, HEX);
    addLog(errMsg);
    Serial.println(errMsg);
    return false;
  }
  
  // Get camera sensor settings
  sensor_t * s = esp_camera_sensor_get();
  
  // STABLE FPS OPTIMIZATIONS for OV3660 (20-25 FPS target)
  s->set_brightness(s, 0);
  s->set_contrast(s, 0);
  s->set_saturation(s, 0);
  s->set_special_effect(s, 0);
  s->set_whitebal(s, 1);
  s->set_awb_gain(s, 1);
  s->set_wb_mode(s, 0);
  s->set_exposure_ctrl(s, 1);
  s->set_aec2(s, 1); // Enable AEC2 for stability
  s->set_ae_level(s, 0);
  s->set_aec_value(s, 400); // Slightly higher for stability
  s->set_gain_ctrl(s, 1);
  s->set_agc_gain(s, 0);
  s->set_gainceiling(s, (gainceiling_t)2); // Limited gain for stability
  s->set_bpc(s, 0);
  s->set_wpc(s, 1);
  s->set_raw_gma(s, 1);
  s->set_lenc(s, 1);
  s->set_hmirror(s, 0);
  s->set_vflip(s, 0);
  s->set_dcw(s, 1);
  s->set_colorbar(s, 0);
  s->set_framesize(s, FRAMESIZE_VGA);
  s->set_quality(s, 10); // Better quality
  s->set_sharpness(s, 0);
  s->set_denoise(s, 0);
  
  return true;
}

// OPTIMIZED Stream handler for stable 20-25 FPS
static esp_err_t stream_handler(httpd_req_t *req) {
  camera_fb_t * fb = NULL;
  esp_err_t res = ESP_OK;
  size_t _jpg_buf_len = 0;
  uint8_t * _jpg_buf = NULL;
  char part_buf[64];
  
  // Frame timing control for 20-25 FPS
  unsigned long lastFrameTime = 0;
  const unsigned long minFrameInterval = 40; // 25 FPS max (1000ms / 25 = 40ms)
  
  // Set response type
  res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
  if(res != ESP_OK) {
    return res;
  }
  
  // Headers
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_set_hdr(req, "X-Framerate", "20-25");
  
  while(true) {
    // Frame rate control
    unsigned long currentTime = millis();
    if (currentTime - lastFrameTime < minFrameInterval) {
      delay(minFrameInterval - (currentTime - lastFrameTime));
    }
    lastFrameTime = millis();
    
    // Get latest frame buffer
    fb = esp_camera_fb_get();
    
    if (!fb) {
      addLog("Camera capture failed");
      Serial.println("Camera capture failed");
      res = ESP_FAIL;
      break;
    }
    
    // Use buffer directly for JPEG format
    if(fb->format != PIXFORMAT_JPEG) {
      bool jpeg_converted = frame2jpg(fb, 80, &_jpg_buf, &_jpg_buf_len);
      esp_camera_fb_return(fb);
      fb = NULL;
      if(!jpeg_converted) {
        addLog("JPEG compression failed");
        Serial.println("JPEG compression failed");
        res = ESP_FAIL;
        break;
      }
    } else {
      _jpg_buf_len = fb->len;
      _jpg_buf = fb->buf;
    }
    
    // Send frame header
    if(res == ESP_OK) {
      res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
    }
    
    if(res == ESP_OK) {
      size_t hlen = snprintf(part_buf, 64, _STREAM_PART, _jpg_buf_len);
      res = httpd_resp_send_chunk(req, part_buf, hlen);
    }
    
    // Send frame data
    if(res == ESP_OK) {
      res = httpd_resp_send_chunk(req, (const char *)_jpg_buf, _jpg_buf_len);
    }
    
    // Return frame buffer IMMEDIATELY
    if(fb) {
      esp_camera_fb_return(fb);
      fb = NULL;
      _jpg_buf = NULL;
    } else if(_jpg_buf) {
      free(_jpg_buf);
      _jpg_buf = NULL;
    }
    
    // Exit on error
    if(res != ESP_OK) {
      break;
    }
  }
  
  // Cleanup on exit
  if(fb) {
    esp_camera_fb_return(fb);
  }
  
  return res;
}

// Log handler - sends serial logs to Android app
static esp_err_t logs_handler(httpd_req_t *req) {
  httpd_resp_set_type(req, "text/plain");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_send(req, currentLog.c_str(), currentLog.length());
  return ESP_OK;
}

// Clear logs handler
static esp_err_t clear_logs_handler(httpd_req_t *req) {
  currentLog = "";
  addLog("Logs cleared by Android app");
  Serial.println("Logs cleared by Android app");
  
  httpd_resp_set_type(req, "text/plain");
  httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
  httpd_resp_send(req, "Logs cleared", 12);
  return ESP_OK;
}

void startStreamServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 81;
  config.ctrl_port = 32768 + 81;
  config.max_uri_handlers = 8;
  config.task_priority = 5; // Slightly lower priority for stability
  config.stack_size = 4096;
  config.core_id = 1;
  config.max_open_sockets = 5; // Reduced for stability
  config.lru_purge_enable = true;
  config.recv_wait_timeout = 5;
  config.send_wait_timeout = 5;
  
  httpd_uri_t stream_uri = {
    .uri       = "/stream",
    .method    = HTTP_GET,
    .handler   = stream_handler,
    .user_ctx  = NULL
  };
  
  if (httpd_start(&stream_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(stream_httpd, &stream_uri);
    addLog("Stream server started on port 81 - STABLE 20-25 FPS MODE");
    addLog("Stream URL: http://192.168.4.1:81/stream");
    Serial.println("Stream server started on port 81 - STABLE 20-25 FPS MODE");
    Serial.println("Stream URL: http://192.168.4.1:81/stream");
  } else {
    addLog("ERROR: Failed to start stream server");
    Serial.println("ERROR: Failed to start stream server");
  }
}

void startLogServer() {
  httpd_config_t config = HTTPD_DEFAULT_CONFIG();
  config.server_port = 80;
  config.ctrl_port = 32768;
  config.max_uri_handlers = 8;
  config.stack_size = 4096;
  
  httpd_uri_t logs_uri = {
    .uri       = "/logs",
    .method    = HTTP_GET,
    .handler   = logs_handler,
    .user_ctx  = NULL
  };
  
  httpd_uri_t clear_uri = {
    .uri       = "/clear",
    .method    = HTTP_POST,
    .handler   = clear_logs_handler,
    .user_ctx  = NULL
  };
  
  if (httpd_start(&log_httpd, &config) == ESP_OK) {
    httpd_register_uri_handler(log_httpd, &logs_uri);
    httpd_register_uri_handler(log_httpd, &clear_uri);
    addLog("Log server started on port 80");
    Serial.println("Log server started on port 80");
  } else {
    addLog("ERROR: Failed to start log server");
    Serial.println("ERROR: Failed to start log server");
  }
}
