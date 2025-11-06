/*
  ESP32 LOLIN D32 + MPU6050 - Full Featured Dashboard
  ----------------------------------------------------
  Wiring: MPU6050 VCC->3.3V, GND->GND, SDA->GPIO23, SCL->GPIO22
*/


#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Wire.h>
#include <MPU6050_light.h>
#include <esp_wifi.h>


const char* ssid = "Gourab";
const char* password = "Gourab@15062001";


#define I2C_SDA 23
#define I2C_SCL 22
#define I2C_FREQ 100000
#define CONSOLE_BUFFER_SIZE 10000


AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
AsyncWebSocket consoleWS("/console");
MPU6050 mpu(Wire);


bool mpuConnected = false;
unsigned long lastPing = 0;
unsigned long bootTime = 0;


String consoleBuffer = "";
bool consoleBufferFull = false;


struct SensorData {
  float ax, ay, az, gx, gy, gz, temp;
  bool sensorOk;
} latestData;


void addToConsoleBuffer(const String &text) {
  consoleBuffer += text;
  
  if(consoleBuffer.length() > CONSOLE_BUFFER_SIZE) {
    int removeSize = CONSOLE_BUFFER_SIZE / 5;
    consoleBuffer = consoleBuffer.substring(removeSize);
    consoleBufferFull = true;
  }
  
  if(consoleWS.count() > 0) {
    consoleWS.textAll(text);
  }
}


void scanI2C() {
  Serial.println("\n=== I2C Scanner ===");
  int found = 0;
  for(byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Device at 0x");
      if (addr < 16) Serial.print("0");
      Serial.println(addr, HEX);
      found++;
    }
  }
  Serial.print("Found ");
  Serial.print(found);
  Serial.println(" device(s)\n");
}


class WebSocketSerial : public Print {
public:
  size_t write(uint8_t c) override {
    buffer += (char)c;
    if (c == '\n') {
      flush();
    } else if (buffer.length() > 100) {
      flush();
    }
    return Serial.write(c);
  }
  
  size_t write(const uint8_t *buf, size_t size) override {
    Serial.write(buf, size);
    for(size_t i = 0; i < size; i++) {
      buffer += (char)buf[i];
      if(buf[i] == '\n' || buffer.length() > 100) {
        flush();
      }
    }
    return size;
  }
  
  void flush() {
    if(buffer.length() > 0) {
      addToConsoleBuffer(buffer);
      buffer = "";
    }
  }
  
private:
  String buffer;
};


WebSocketSerial WSSerial;


const char index_html[] PROGMEM = R"HTMLEOF(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>MPU6050 Dashboard</title>
<script src="https://cdn.tailwindcss.com"></script>
<style>
@keyframes f{0%,100%{transform:translateY(0)}50%{transform:translateY(-20px)}}
.af{animation:f 6s ease-in-out infinite}
.s{display:none}.s.a{display:block}
.vc{transition:all .3s}.vc:hover{transform:translateY(-8px) scale(1.02)}
.console{font-family:monospace;font-size:12px;line-height:1.4;white-space:pre-wrap;word-wrap:break-word}
</style>
</head>
<body class="min-h-screen bg-gradient-to-br from-indigo-900 via-purple-900 to-pink-900">


<div class="fixed inset-0 overflow-hidden pointer-events-none opacity-40">
  <div class="absolute top-1/4 left-1/4 w-96 h-96 bg-blue-500 rounded-full blur-3xl af"></div>
  <div class="absolute bottom-1/4 right-1/4 w-96 h-96 bg-purple-500 rounded-full blur-3xl af" style="animation-delay:2s"></div>
</div>


<div class="flex min-h-screen relative z-10">
  
  <aside class="w-80 backdrop-blur-3xl bg-black/30 border-r border-white/10 flex flex-col">
    
    <div class="p-6 border-b border-white/10">
      <div class="flex items-center gap-3">
        <div class="w-12 h-12 rounded-2xl bg-gradient-to-br from-blue-400 to-purple-600 flex items-center justify-center shadow-lg pointer-events-none select-none">
          <span class="text-2xl">📡</span>
        </div>
        <div>
          <h1 class="text-2xl font-black text-white">MPU6050</h1>
          <p class="text-white/50 text-xs">Motion Sensor</p>
        </div>
      </div>
    </div>


    <div class="px-6 py-4 border-b border-white/10">
      <div class="flex items-center gap-3 px-4 py-3 rounded-2xl bg-white/10 border border-white/20 shadow-lg">
        <span id="d" class="w-3 h-3 rounded-full bg-yellow-400 animate-pulse"></span>
        <div class="flex-1">
          <span id="st" class="text-white font-semibold text-sm">Connecting</span>
          <p id="su" class="text-white/40 text-xs">Init</p>
        </div>
      </div>
    </div>


    <div class="px-6 py-4 border-b border-white/10">
      <div class="flex items-center gap-3 px-4 py-2 rounded-xl bg-white/5">
        <span id="sd" class="w-2 h-2 rounded-full bg-gray-500"></span>
        <span id="ss" class="text-white/60 text-xs">Sensor: Checking</span>
      </div>
    </div>


    <nav class="flex-1 p-4 space-y-2">
      <button type="button" onclick="nav('dash')" class="nb w-full flex items-center gap-3 px-4 py-3 rounded-xl transition-all bg-gradient-to-r from-purple-600 to-blue-600 text-white shadow-lg pointer-events-auto cursor-pointer">
        <span class="text-xl pointer-events-none">📊</span>
        <span class="font-bold text-sm pointer-events-none">Dashboard</span>
      </button>
      <button type="button" onclick="nav('api')" class="nb w-full flex items-center gap-3 px-4 py-3 rounded-xl text-white/60 hover:bg-white/10 transition-all pointer-events-auto cursor-pointer">
        <span class="text-xl pointer-events-none">🔌</span>
        <span class="font-semibold text-sm pointer-events-none">API Docs</span>
      </button>
      <button type="button" onclick="nav('sys')" class="nb w-full flex items-center gap-3 px-4 py-3 rounded-xl text-white/60 hover:bg-white/10 transition-all pointer-events-auto cursor-pointer">
        <span class="text-xl pointer-events-none">⚙️</span>
        <span class="font-semibold text-sm pointer-events-none">System Info</span>
      </button>
      <button type="button" onclick="nav('console')" class="nb w-full flex items-center gap-3 px-4 py-3 rounded-xl text-white/60 hover:bg-white/10 transition-all pointer-events-auto cursor-pointer">
        <span class="text-xl pointer-events-none">🖥️</span>
        <span class="font-semibold text-sm pointer-events-none">Console</span>
      </button>
    </nav>


  </aside>


  <main class="flex-1 p-8 overflow-y-auto">
    
    <div id="dash" class="s a">
      <h2 class="text-4xl font-black text-white mb-2">Live Sensor Data</h2>
      <p class="text-white/60 text-sm mb-6">Real-time at 10Hz</p>
      
      <div class="grid grid-cols-1 md:grid-cols-2 lg:grid-cols-3 gap-6">
        
        <div class="vc backdrop-blur-2xl bg-cyan-500/20 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-2 mb-4">
            <div class="w-10 h-10 rounded-xl bg-blue-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-xl">⬆️</span>
            </div>
            <h3 class="text-white/80 text-xs uppercase font-bold">Accel X</h3>
          </div>
          <div class="flex items-baseline gap-2">
            <span id="ax" class="text-5xl font-black text-white">0.0000</span>
            <span class="text-white/60 text-lg font-semibold">g</span>
          </div>
        </div>


        <div class="vc backdrop-blur-2xl bg-cyan-500/20 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-2 mb-4">
            <div class="w-10 h-10 rounded-xl bg-blue-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-xl">⬆️</span>
            </div>
            <h3 class="text-white/80 text-xs uppercase font-bold">Accel Y</h3>
          </div>
          <div class="flex items-baseline gap-2">
            <span id="ay" class="text-5xl font-black text-white">0.0000</span>
            <span class="text-white/60 text-lg font-semibold">g</span>
          </div>
        </div>


        <div class="vc backdrop-blur-2xl bg-cyan-500/20 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-2 mb-4">
            <div class="w-10 h-10 rounded-xl bg-blue-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-xl">⬆️</span>
            </div>
            <h3 class="text-white/80 text-xs uppercase font-bold">Accel Z</h3>
          </div>
          <div class="flex items-baseline gap-2">
            <span id="az" class="text-5xl font-black text-white">0.0000</span>
            <span class="text-white/60 text-lg font-semibold">g</span>
          </div>
        </div>


        <div class="vc backdrop-blur-2xl bg-purple-500/20 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-2 mb-4">
            <div class="w-10 h-10 rounded-xl bg-purple-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-xl">🔄</span>
            </div>
            <h3 class="text-white/80 text-xs uppercase font-bold">Gyro X</h3>
          </div>
          <div class="flex items-baseline gap-2">
            <span id="gx" class="text-5xl font-black text-white">0.00</span>
            <span class="text-white/60 text-lg font-semibold">°/s</span>
          </div>
        </div>


        <div class="vc backdrop-blur-2xl bg-purple-500/20 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-2 mb-4">
            <div class="w-10 h-10 rounded-xl bg-purple-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-xl">🔄</span>
            </div>
            <h3 class="text-white/80 text-xs uppercase font-bold">Gyro Y</h3>
          </div>
          <div class="flex items-baseline gap-2">
            <span id="gy" class="text-5xl font-black text-white">0.00</span>
            <span class="text-white/60 text-lg font-semibold">°/s</span>
          </div>
        </div>


        <div class="vc backdrop-blur-2xl bg-purple-500/20 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-2 mb-4">
            <div class="w-10 h-10 rounded-xl bg-purple-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-xl">🔄</span>
            </div>
            <h3 class="text-white/80 text-xs uppercase font-bold">Gyro Z</h3>
          </div>
          <div class="flex items-baseline gap-2">
            <span id="gz" class="text-5xl font-black text-white">0.00</span>
            <span class="text-white/60 text-lg font-semibold">°/s</span>
          </div>
        </div>


        <div class="md:col-span-2 lg:col-span-3 vc backdrop-blur-2xl bg-orange-500/20 border border-white/20 rounded-3xl p-8 shadow-2xl">
          <div class="flex items-center justify-between">
            <div class="flex items-center gap-4">
              <div class="w-16 h-16 rounded-2xl bg-orange-500/30 flex items-center justify-center pointer-events-none select-none">
                <span class="text-4xl">🌡️</span>
              </div>
              <h3 class="text-white/80 text-sm uppercase font-bold">Temperature</h3>
            </div>
            <div class="flex items-baseline gap-3">
              <span id="temp" class="text-7xl font-black text-orange-400">0.00</span>
              <span class="text-white/60 text-3xl font-bold">°C</span>
            </div>
          </div>
        </div>


      </div>
    </div>


    <div id="api" class="s">
      <h2 class="text-4xl font-black text-white mb-2">API Documentation</h2>
      <p class="text-white/60 text-sm mb-6">RESTful and WebSocket endpoints</p>
      
      <div class="space-y-6">
        <div class="backdrop-blur-2xl bg-gradient-to-br from-green-500/20 to-emerald-500/10 border border-white/20 rounded-3xl p-8 shadow-2xl">
          <div class="flex items-center gap-3 mb-6">
            <div class="w-12 h-12 rounded-xl bg-green-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-2xl">🔗</span>
            </div>
            <div>
              <h3 class="text-white font-bold text-xl">REST API</h3>
              <p class="text-white/60 text-sm">HTTP GET sensor data</p>
            </div>
          </div>
          <code class="block bg-black/60 text-green-400 p-5 rounded-2xl text-sm font-mono">GET http://<span id="aip">...</span>/api/sensor</code>
        </div>


        <div class="backdrop-blur-2xl bg-gradient-to-br from-blue-500/20 to-cyan-500/10 border border-white/20 rounded-3xl p-8 shadow-2xl">
          <div class="flex items-center gap-3 mb-6">
            <div class="w-12 h-12 rounded-xl bg-blue-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-2xl">⚡</span>
            </div>
            <div>
              <h3 class="text-white font-bold text-xl">WebSocket</h3>
              <p class="text-white/60 text-sm">Real-time stream</p>
            </div>
          </div>
          <code class="block bg-black/60 text-blue-400 p-5 rounded-2xl text-sm font-mono">ws://<span id="wip">...</span>/ws</code>
        </div>
      </div>
    </div>


    <div id="sys" class="s">
      <h2 class="text-4xl font-black text-white mb-2">System Information</h2>
      <p class="text-white/60 text-sm mb-6">Live system metrics</p>
      
      <div class="grid grid-cols-1 lg:grid-cols-2 gap-6">
        
        <div class="backdrop-blur-2xl bg-gradient-to-br from-blue-500/20 to-cyan-500/10 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-3 mb-6">
            <div class="w-12 h-12 rounded-xl bg-blue-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-2xl">📡</span>
            </div>
            <h3 class="text-white font-bold text-lg">Network</h3>
          </div>
          <div class="space-y-3" id="netInfo">
            <div class="flex justify-between p-3 bg-white/5 rounded-xl">
              <span class="text-white/60 text-sm">Loading...</span>
            </div>
          </div>
        </div>


        <div class="backdrop-blur-2xl bg-gradient-to-br from-purple-500/20 to-pink-500/10 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-3 mb-6">
            <div class="w-12 h-12 rounded-xl bg-purple-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-2xl">🔧</span>
            </div>
            <h3 class="text-white font-bold text-lg">Sensor</h3>
          </div>
          <div class="space-y-3" id="sensorInfo">
            <div class="flex justify-between p-3 bg-white/5 rounded-xl">
              <span class="text-white/60 text-sm">Loading...</span>
            </div>
          </div>
        </div>


        <div class="lg:col-span-2 backdrop-blur-2xl bg-gradient-to-br from-green-500/20 to-emerald-500/10 border border-white/20 rounded-3xl p-6 shadow-2xl">
          <div class="flex items-center gap-3 mb-6">
            <div class="w-12 h-12 rounded-xl bg-green-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-2xl">📊</span>
            </div>
            <h3 class="text-white font-bold text-lg">Performance</h3>
          </div>
          <div class="grid grid-cols-2 gap-3" id="perfInfo">
            <div class="flex justify-between p-3 bg-white/5 rounded-xl">
              <span class="text-white/60 text-sm">Loading...</span>
            </div>
          </div>
        </div>


      </div>
    </div>


    <div id="console" class="s">
      <div class="backdrop-blur-2xl bg-black/40 border border-white/20 rounded-3xl shadow-2xl overflow-hidden" style="height:90vh">
        <div class="bg-gradient-to-r from-gray-800 to-gray-900 px-6 py-4 border-b border-white/10 flex justify-between items-center">
          <div class="flex items-center gap-3">
            <div class="w-10 h-10 rounded-xl bg-green-500/30 flex items-center justify-center pointer-events-none select-none">
              <span class="text-xl">🖥️</span>
            </div>
            <div>
              <h2 class="text-xl font-bold text-white">Serial Console</h2>
              <p class="text-white/50 text-xs">Live ESP32 output</p>
            </div>
          </div>
          <button type="button" onclick="clr()" class="px-4 py-2 bg-red-500/20 hover:bg-red-500/40 text-red-300 rounded-lg text-sm font-semibold transition-all cursor-pointer">
            Clear
          </button>
        </div>
        <div id="co" class="console p-6 overflow-y-auto bg-black/60 text-green-400" style="height:calc(90vh - 80px)"></div>
      </div>
    </div>


  </main>
</div>


<script>
var w,cw,lm=0,t0=Date.now(),mc=0,trying=0,historyLoaded=false,wasCleared=false;
var e={ax:document.getElementById('ax'),ay:document.getElementById('ay'),az:document.getElementById('az'),
gx:document.getElementById('gx'),gy:document.getElementById('gy'),gz:document.getElementById('gz'),
temp:document.getElementById('temp')};
var h=location.hostname;
document.getElementById('aip').textContent=h;
document.getElementById('wip').textContent=h;


window.addEventListener('load',function(){
  var clearFlag=localStorage.getItem('consoleCleared');
  if(clearFlag==='true'){
    wasCleared=true;
    document.getElementById('co').innerHTML='';
  }else{
    var saved=localStorage.getItem('consoleData');
    if(saved){
      document.getElementById('co').innerHTML=saved;
      var co=document.getElementById('co');
      co.scrollTop=co.scrollHeight;
    }
  }
});


setInterval(function(){
  var co=document.getElementById('co');
  if(co.innerHTML.length>0 && !wasCleared){
    localStorage.setItem('consoleData',co.innerHTML);
  }
},2000);


window.nav=function(n){
  document.querySelectorAll('.s').forEach(function(x){x.classList.remove('a')});
  document.querySelectorAll('.nb').forEach(function(btn){
    btn.className='nb w-full flex items-center gap-3 px-4 py-3 rounded-xl text-white/60 hover:bg-white/10 transition-all pointer-events-auto cursor-pointer';
  });
  document.getElementById(n).classList.add('a');
  event.target.className='nb w-full flex items-center gap-3 px-4 py-3 rounded-xl transition-all bg-gradient-to-r from-purple-600 to-blue-600 text-white shadow-lg pointer-events-auto cursor-pointer';
};


var upd=function(m,c,s){
  document.getElementById('st').textContent=m;
  document.getElementById('su').textContent=s||'';
  document.getElementById('d').className='w-3 h-3 rounded-full '+(c=='g'?'bg-green-400':c=='r'?'bg-red-500 animate-pulse':'bg-yellow-400 animate-pulse');
};


var updSys=function(data){
  if(data.network){
    var html='';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">IP</span><span class="text-white font-semibold text-sm">'+data.network.ip+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Hostname</span><span class="text-white font-semibold text-sm">'+data.network.hostname+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">MAC</span><span class="text-white font-semibold text-sm">'+data.network.mac+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Gateway</span><span class="text-white font-semibold text-sm">'+data.network.gateway+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Channel</span><span class="text-white font-semibold text-sm">'+data.network.channel+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">WS Clients</span><span class="text-white font-semibold text-sm">'+data.network.clients+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">RSSI</span><span class="text-white font-semibold text-sm">'+data.network.rssi+' dBm</span></div>';
    document.getElementById('netInfo').innerHTML=html;
  }
  if(data.sensor){
    var html='';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Model</span><span class="text-white font-semibold text-sm">'+data.sensor.model+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Address</span><span class="text-white font-semibold text-sm">'+data.sensor.addr+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">SDA</span><span class="text-white font-semibold text-sm">GPIO '+data.sensor.sda+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">SCL</span><span class="text-white font-semibold text-sm">GPIO '+data.sensor.scl+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Clock</span><span class="text-white font-semibold text-sm">'+data.sensor.clock+' kHz</span></div>';
    document.getElementById('sensorInfo').innerHTML=html;
  }
  if(data.perf){
    var html='';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Uptime</span><span class="text-white font-semibold text-sm">'+data.perf.uptime+'</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Free Heap</span><span class="text-white font-semibold text-sm">'+data.perf.heap+' KB</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Rate</span><span class="text-white font-semibold text-sm">'+data.perf.rate+' Hz</span></div>';
    html+='<div class="flex justify-between p-3 bg-white/5 rounded-xl"><span class="text-white/60 text-sm">Messages</span><span class="text-white font-semibold text-sm">'+data.perf.msgs+'</span></div>';
    document.getElementById('perfInfo').innerHTML=html;
  }
};


var con=function(){
  if(trying||w&&w.readyState===1)return;
  trying=1;
  upd('Connecting','y','Init');
  
  w=new WebSocket('ws://'+h+'/ws');
  var to=setTimeout(function(){if(w.readyState!==1){w.close();trying=0;setTimeout(con,1000)}},5000);
  
  w.onopen=function(){
    clearTimeout(to);
    trying=0;
    lm=Date.now();
    upd('Connected','g','Stable');
  };
  
  w.onclose=function(){
    clearTimeout(to);
    trying=0;
    upd('Reconnecting','r','...');
    setTimeout(con,1000);
  };
  
  w.onerror=function(){
    clearTimeout(to);
    trying=0;
    setTimeout(con,1000);
  };
  
  w.onmessage=function(m){
    lm=Date.now();
    if(m.data==='pong')return;
    try{
      var d=JSON.parse(m.data);
      mc++;
      if(d.sysinfo)updSys(d.sysinfo);
      if(d.sensorOk!==undefined){
        document.getElementById('ss').textContent=d.sensorOk?'Sensor: Online':'Sensor: Error';
        document.getElementById('sd').className='w-2 h-2 rounded-full '+(d.sensorOk?'bg-green-400':'bg-red-500');
      }
      for(var k in e)if(d[k]!==undefined)e[k].textContent=d[k];
    }catch(x){}
  };
};


var conCon=function(){
  if(cw&&cw.readyState===1)return;
  cw=new WebSocket('ws://'+h+'/console');
  
  cw.onopen=function(){
    console.log('Console WebSocket connected');
    if(!historyLoaded&&!wasCleared){
      cw.send('GET_HISTORY');
      historyLoaded=true;
    }
    if(wasCleared){
      localStorage.setItem('consoleCleared','false');
      wasCleared=false;
    }
  };
  
  cw.onmessage=function(ev){
    var co=document.getElementById('co');
    var txt=ev.data.replace(/</g,'&lt;').replace(/>/g,'&gt;');
    co.innerHTML+=txt;
    co.scrollTop=co.scrollHeight;
    if(!wasCleared){
      localStorage.setItem('consoleData',co.innerHTML);
    }
  };
  
  cw.onclose=function(){
    console.log('Console disconnected, reconnecting...');
    setTimeout(conCon,1000);
  };
  
  cw.onerror=function(){
    setTimeout(conCon,1000);
  };
};


window.clr=function(){
  document.getElementById('co').innerHTML='';
  localStorage.removeItem('consoleData');
  localStorage.setItem('consoleCleared','true');
  wasCleared=true;
};


setInterval(function(){
  if(lm>0&&Date.now()-lm>5000&&w&&w.readyState===1){w.close();con();}
},1000);


addEventListener('online',function(){setTimeout(con,500)});
addEventListener('focus',function(){if(!w||w.readyState!==1)setTimeout(con,500)});


con();
conCon();
</script>
</body>
</html>
)HTMLEOF";


void broadcastJSON(const String &json) {
  if(ws.count() > 0) {
    ws.textAll(json);
  }
}


void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    WSSerial.println("✓ WebSocket client connected");
  } 
  else if (type == WS_EVT_DISCONNECT) {
    WSSerial.println("✗ WebSocket client disconnected");
  } 
  else if (type == WS_EVT_DATA) {
    AwsFrameInfo *info = (AwsFrameInfo*)arg;
    if (info->opcode == WS_TEXT) {
      data[len] = 0;
      if (strcmp((char*)data, "ping") == 0) {
        client->text("pong");
      }
    }
  }
}


void onConsoleWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    WSSerial.println("✓ Console client connected");
    
    if(consoleBuffer.length() > 0) {
      client->text(consoleBuffer);
    }
  }
  else if (type == WS_EVT_DATA) {
    AwsFrameInfo *info = (AwsFrameInfo*)arg;
    if (info->opcode == WS_TEXT) {
      data[len] = 0;
      String msg = (char*)data;
      
      if(msg == "GET_HISTORY") {
        if(consoleBuffer.length() > 0) {
          client->text(consoleBuffer);
        }
      }
    }
  }
}


String getSystemInfo() {
  wifi_config_t conf;
  esp_wifi_get_config(WIFI_IF_STA, &conf);
  
  // Get useful network info
  String macAddr = WiFi.macAddress();
  String gateway = WiFi.gatewayIP().toString();
  uint8_t channel = WiFi.channel();
  int clientCount = ws.count();  // Number of connected WebSocket clients
  
  int rssi = WiFi.RSSI();
  
  unsigned long upSec = (millis() - bootTime) / 1000;
  int hours = upSec / 3600;
  int mins = (upSec % 3600) / 60;
  int secs = upSec % 60;
  char uptimeStr[32];
  sprintf(uptimeStr, "%02d:%02d:%02d", hours, mins, secs);
  
  float heapKB = ESP.getFreeHeap() / 1024.0;
  
  static unsigned long msgCount = 0;
  msgCount++;
  
  String json = "{\"sysinfo\":{";
  json += "\"network\":{";
  json += "\"ip\":\"" + WiFi.localIP().toString() + "\",";
  json += "\"hostname\":\"" + String(WiFi.getHostname()) + "\",";
  json += "\"mac\":\"" + macAddr + "\",";
  json += "\"gateway\":\"" + gateway + "\",";
  json += "\"channel\":" + String(channel) + ",";
  json += "\"clients\":" + String(clientCount) + ",";
  json += "\"rssi\":" + String(rssi);
  json += "},";
  json += "\"sensor\":{";
  json += "\"model\":\"MPU6050\",";
  json += "\"addr\":\"0x68\",";
  json += "\"sda\":" + String(I2C_SDA) + ",";
  json += "\"scl\":" + String(I2C_SCL) + ",";
  json += "\"clock\":" + String(I2C_FREQ/1000);
  json += "},";
  json += "\"perf\":{";
  json += "\"uptime\":\"" + String(uptimeStr) + "\",";
  json += "\"heap\":\"" + String(heapKB, 1) + "\",";
  json += "\"rate\":\"10\",";
  json += "\"msgs\":\"" + String(msgCount) + "\"";
  json += "}";
  json += "}}";
  
  return json;
}


void setup() {
  Serial.begin(115200);
  bootTime = millis();
  delay(1000);
  
  WSSerial.println("\n=== ESP32 MPU6050 Dashboard ===");
  WSSerial.print("Boot time: ");
  WSSerial.println(millis());
  
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(I2C_FREQ);
  
  WSSerial.print("I2C initialized: SDA=GPIO");
  WSSerial.print(I2C_SDA);
  WSSerial.print(", SCL=GPIO");
  WSSerial.println(I2C_SCL);
  
  delay(500);
  scanI2C();
  
  WSSerial.println("Initializing MPU6050...");
  byte status = mpu.begin();
  
  if (status == 0) {
    WSSerial.println("✓ MPU6050 initialized successfully!");
    WSSerial.println("Calibrating gyroscope offsets...");
    mpu.calcGyroOffsets();
    WSSerial.println("✓ Calibration complete!");
    mpuConnected = true;
    latestData.sensorOk = true;
  } else {
    WSSerial.print("✗ MPU6050 initialization FAILED! Error code: ");
    WSSerial.println(status);
    mpuConnected = false;
    latestData.sensorOk = false;
  }
  
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("ESP32-MPU6050");
  WiFi.begin(ssid, password);
  WiFi.setAutoReconnect(true);
  
  WSSerial.println("\nConnecting to WiFi network...");
  WSSerial.print("SSID: ");
  WSSerial.println(ssid);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 50) {
    delay(200);
    WSSerial.print(".");
    attempts++;
  }
  
  if(WiFi.status() == WL_CONNECTED) {
    WSSerial.println();
    WSSerial.println("✓ WiFi connected successfully!");
    WSSerial.print("IP Address: ");
    WSSerial.println(WiFi.localIP());
    WSSerial.print("Hostname: ");
    WSSerial.println(WiFi.getHostname());
    WSSerial.print("Signal Strength: ");
    WSSerial.print(WiFi.RSSI());
    WSSerial.println(" dBm");
  } else {
    WSSerial.println();
    WSSerial.println("✗ WiFi connection failed!");
  }


  server.on("/", HTTP_GET, [](AsyncWebServerRequest *req) {
    req->send_P(200, "text/html", index_html);
  });


  server.on("/api/sensor", HTTP_GET, [](AsyncWebServerRequest *req){
    String json = "{";
    json += "\"ax\":" + String(latestData.ax, 4) + ",";
    json += "\"ay\":" + String(latestData.ay, 4) + ",";
    json += "\"az\":" + String(latestData.az, 4) + ",";
    json += "\"gx\":" + String(latestData.gx, 2) + ",";
    json += "\"gy\":" + String(latestData.gy, 2) + ",";
    json += "\"gz\":" + String(latestData.gz, 2) + ",";
    json += "\"temp\":" + String(latestData.temp, 2) + ",";
    json += "\"sensorOk\":" + String(latestData.sensorOk ? "true" : "false");
    json += "}";
    req->send(200, "application/json", json);
  });


  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  
  consoleWS.onEvent(onConsoleWsEvent);
  server.addHandler(&consoleWS);
  
  server.begin();
  WSSerial.println("\n✓ Web server started!");
  WSSerial.print("Dashboard URL: http://");
  WSSerial.println(WiFi.localIP());
  WSSerial.println("================================\n");
}


unsigned long lastRead = 0;
unsigned long lastSysInfo = 0;


void loop() {
  unsigned long now = millis();


  if (now - lastPing > 2000) {
    lastPing = now;
    if(ws.count() > 0) {
      ws.textAll("pong");
    }
  }


  if (mpuConnected && (now - lastRead > 100)) {
    lastRead = now;
    mpu.update();


    latestData.ax = mpu.getAccX();
    latestData.ay = mpu.getAccY();
    latestData.az = mpu.getAccZ();
    latestData.gx = mpu.getGyroX();
    latestData.gy = mpu.getGyroY();
    latestData.gz = mpu.getGyroZ();
    latestData.temp = mpu.getTemp();


    String json = "{";
    json += "\"ax\":" + String(latestData.ax, 4) + ",";
    json += "\"ay\":" + String(latestData.ay, 4) + ",";
    json += "\"az\":" + String(latestData.az, 4) + ",";
    json += "\"gx\":" + String(latestData.gx, 2) + ",";
    json += "\"gy\":" + String(latestData.gy, 2) + ",";
    json += "\"gz\":" + String(latestData.gz, 2) + ",";
    json += "\"temp\":" + String(latestData.temp, 2) + ",";
    json += "\"sensorOk\":true}";


    broadcastJSON(json);
  }


  if(now - lastSysInfo > 2000) {
    lastSysInfo = now;
    String sysInfo = getSystemInfo();
    broadcastJSON(sysInfo);
  }


  ws.cleanupClients();
  consoleWS.cleanupClients();
  
  WSSerial.flush();
}
