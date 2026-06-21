#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  overflow_net.h — Network Manager + Web Server
//
//  Funcionalidades:
//    • Modo AP para configuração inicial
//    • Dashboard web cyberpunk
//    • API REST para status e controle
//    • OTA (Over-The-Air update)
//
//  HABILITAÇÃO: descomente FEATURE_WEB_SERVER no setup.h
// ══════════════════════════════════════════════════════════

#ifdef FEATURE_WEB_SERVER

#include <WiFi.h>
#include <WebServer.h>

#ifdef FEATURE_OTA
  #include <ArduinoOTA.h>
#endif

static WebServer overflowWeb(80);
static bool webRunning = false;

// ── HTML do Dashboard (embutido no firmware) ──────────────
static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>OVERFLOW // Dashboard</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{background:#0a0a0a;color:#fff;font-family:'Courier New',monospace;overflow-x:hidden}
.container{max-width:800px;margin:0 auto;padding:20px}
.header{text-align:center;padding:30px 0;border-bottom:2px solid #ef13f2}
.header h1{color:#ef13f2;font-size:2em;letter-spacing:4px;text-shadow:0 0 20px #ef13f280}
.header .ver{color:#00ffff;font-size:0.8em;margin-top:5px}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:15px;margin:20px 0}
.card{background:#111;border:1px solid #333;border-radius:8px;padding:15px;transition:border-color .3s}
.card:hover{border-color:#ef13f2;box-shadow:0 0 15px #ef13f230}
.card h3{color:#00ffff;font-size:0.9em;margin-bottom:10px;text-transform:uppercase;letter-spacing:2px}
.card .value{color:#fff;font-size:1.4em;font-weight:bold}
.card .sub{color:#666;font-size:0.75em;margin-top:5px}
.bar{background:#222;border-radius:4px;height:8px;margin-top:8px;overflow:hidden}
.bar-fill{height:100%;border-radius:4px;transition:width .5s}
.bar-green{background:linear-gradient(90deg,#05f258,#07ff87)}
.bar-pink{background:linear-gradient(90deg,#ef13f2,#ff69b4)}
.btn{background:transparent;border:1px solid #ef13f2;color:#ef13f2;padding:10px 20px;
font-family:'Courier New';cursor:pointer;text-transform:uppercase;letter-spacing:2px;
transition:all .3s;width:100%;margin:5px 0;font-size:0.85em}
.btn:hover{background:#ef13f2;color:#000}
.footer{text-align:center;padding:20px;color:#333;font-size:0.7em;border-top:1px solid #222;margin-top:30px}
.scan-line{position:fixed;top:0;left:0;width:100%;height:2px;background:#ef13f220;
animation:scan 4s linear infinite;pointer-events:none;z-index:999}
@keyframes scan{0%{top:0}100%{top:100vh}}
@media(max-width:600px){.grid{grid-template-columns:1fr}.header h1{font-size:1.5em}}
</style>
</head>
<body>
<div class="scan-line"></div>
<div class="container">
<div class="header">
<h1>&gt; OVERFLOW</h1>
<div class="ver">v0.1 // CYBERDECK DASHBOARD</div>
</div>
<div class="grid">
<div class="card">
<h3>CPU</h3>
<div class="value" id="cpu">-- MHz</div>
<div class="sub">ESP32-D0WD</div>
</div>
<div class="card">
<h3>Heap (RAM)</h3>
<div class="value" id="heap">--</div>
<div class="bar"><div class="bar-fill bar-green" id="heapBar" style="width:0%"></div></div>
</div>
<div class="card">
<h3>Uptime</h3>
<div class="value" id="uptime">00:00:00</div>
</div>
<div class="card">
<h3>Flash</h3>
<div class="value" id="flash">-- MB</div>
</div>
</div>
<div class="grid">
<div class="card">
<h3>Acoes</h3>
<button class="btn" onclick="doAction('reboot')">REBOOT</button>
<button class="btn" onclick="doAction('suspend')">SUSPEND</button>
</div>
<div class="card">
<h3>WiFi Scan</h3>
<button class="btn" onclick="doAction('scan')">ESCANEAR</button>
<div id="scanResult" class="sub" style="margin-top:10px"></div>
</div>
</div>
<div class="footer">
OVERFLOW v0.1 // Break the limits<br>
&copy; 2024 Cyberdeck Project
</div>
</div>
<script>
function fetchStatus(){
fetch('/api/status').then(r=>r.json()).then(d=>{
document.getElementById('cpu').textContent=d.cpu+' MHz';
document.getElementById('heap').textContent=Math.round(d.freeHeap/1024)+'KB / '+Math.round(d.totalHeap/1024)+'KB';
document.getElementById('uptime').textContent=d.uptime;
document.getElementById('flash').textContent=d.flash+' MB';
var pct=100-Math.round(d.freeHeap*100/d.totalHeap);
document.getElementById('heapBar').style.width=pct+'%';
}).catch(e=>console.log(e));
}
function doAction(a){
fetch('/api/action?cmd='+a).then(r=>r.json()).then(d=>{
if(d.result)document.getElementById('scanResult').textContent=d.result;
}).catch(e=>console.log(e));
}
fetchStatus();
setInterval(fetchStatus,3000);
</script>
</body>
</html>
)rawliteral";

// ── Handlers da API ───────────────────────────────────────
static void netHandleRoot() {
  overflowWeb.send_P(200, "text/html", DASHBOARD_HTML);
}

static void netHandleStatus() {
  unsigned long s = millis() / 1000;
  char json[256];
  snprintf(json, sizeof(json),
    "{\"cpu\":%lu,\"freeHeap\":%lu,\"totalHeap\":%lu,"
    "\"flash\":%lu,\"uptime\":\"%02lu:%02lu:%02lu\"}",
    (unsigned long)ESP.getCpuFreqMHz(),
    (unsigned long)ESP.getFreeHeap(),
    (unsigned long)ESP.getHeapSize(),
    (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)),
    s / 3600, (s / 60) % 60, s % 60
  );
  overflowWeb.send(200, "application/json", json);
}

static void netHandleAction() {
  String cmd = overflowWeb.arg("cmd");
  if (cmd == "reboot") {
    overflowWeb.send(200, "application/json", "{\"ok\":true}");
    delay(500);
    ESP.restart();
  } else if (cmd == "suspend") {
    overflowWeb.send(200, "application/json", "{\"ok\":true}");
    // Suspend será tratado no loop
  } else if (cmd == "scan") {
    WiFi.mode(WIFI_AP_STA);
    int n = WiFi.scanNetworks();
    String result = String(n) + " redes encontradas";
    overflowWeb.send(200, "application/json",
                   "{\"result\":\"" + result + "\"}");
  } else {
    overflowWeb.send(400, "application/json", "{\"error\":\"cmd desconhecido\"}");
  }
}

// ── Inicializar rede ──────────────────────────────────────
static void netInit() {
  // Modo AP para configuração
  WiFi.mode(WIFI_AP);
  WiFi.softAP(WIFI_AP_SSID, strlen(WIFI_AP_PASS) > 0 ? WIFI_AP_PASS : NULL,
              WIFI_AP_CHANNEL);

  Serial.print("> AP iniciado: ");
  Serial.println(WIFI_AP_SSID);
  Serial.print("> IP: ");
  Serial.println(WiFi.softAPIP());

  // Rotas do web server
  overflowWeb.on("/", netHandleRoot);
  overflowWeb.on("/api/status", netHandleStatus);
  overflowWeb.on("/api/action", netHandleAction);

  overflowWeb.begin();
  webRunning = true;
  Serial.println("> Web server iniciado na porta 80");

  // OTA
  #ifdef FEATURE_OTA
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    Serial.println("> OTA: iniciando update...");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("> OTA: update completo!");
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("> OTA ERRO[%u]\n", error);
  });
  ArduinoOTA.begin();
  Serial.println("> OTA habilitado");
  #endif
}

// ── Loop de rede (chamar no loop principal) ───────────────
static void netLoop() {
  if (webRunning) {
    overflowWeb.handleClient();
  }
  #ifdef FEATURE_OTA
  ArduinoOTA.handle();
  #endif
}

#else
// ── Stubs (FEATURE_WEB_SERVER desligado) ─────────────────────────
#ifdef FEATURE_OTA
// OTA Standalone — sem WebServer, via Wi-Fi direto
#include <WiFi.h>
#include <ArduinoOTA.h>

static bool otaStarted = false;

static void netInit() {
  // OTA standalone: só inicia quando STA estiver conectado
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("> OTA: aguardando WiFi...");
    return;
  }
  if (otaStarted) return;

  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);

  ArduinoOTA.onStart([]() {
    String t = (ArduinoOTA.getCommand() == U_FLASH) ? "firmware" : "filesystem";
    Serial.println("> OTA: Iniciando update de " + t);
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\n> OTA: Completo! Reiniciando...");
  });
  ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
    Serial.printf("> OTA: %u%%\r", (progress * 100) / total);
  });
  ArduinoOTA.onError([](ota_error_t err) {
    Serial.printf("> OTA ERRO [%u]\n", err);
  });

  ArduinoOTA.begin();
  otaStarted = true;
  Serial.printf("> OTA: pronto em %s.local\n", OTA_HOSTNAME);
}

static void netLoop() {
  if (otaStarted) ArduinoOTA.handle();
  // Tenta iniciar OTA se WiFi ficou disponível após o boot
  else if (WiFi.status() == WL_CONNECTED) netInit();
}

#else  // sem OTA e sem WebServer
static void netInit() {}
static void netLoop() {}
#endif  // FEATURE_OTA

#endif  // FEATURE_WEB_SERVER
