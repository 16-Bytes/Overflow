#pragma once
#include "config.h"
#include "ui.h"
#include "overflow_rtc.h"

// ══════════════════════════════════════════════════════════
//  wifi_tools.h — Scanner WiFi real (scan assíncrono)
//
//  Scanner usa WiFi.scanNetworks(true) = não-bloqueante.
//  O display continua animado enquanto o scan roda no rádio.
//  WIFI MON removido (era captura falsa/simulada).
// ══════════════════════════════════════════════════════════

#if FEATURE_WIFI
#include <WiFi.h>
#if FEATURE_LITTLEFS
#include <LittleFS.h>
#endif

// ═══════════════════════════════════════
//  DADOS DO SCAN
// ═══════════════════════════════════════

#define WIFI_MAX_RESULTS 10

struct WifiEntry {
  char    ssid[21];
  int     rssi;
  char    enc[5];     // OPEN, WPA, WPA2, ENC
  uint8_t channel;
  uint8_t bssid[6];
  bool    selected;
};

// Declarações externas (usadas pelo attack engine)
WifiEntry wifiList[WIFI_MAX_RESULTS];
int       wifiCount  = 0;

static int   wifiSel     = 0;
static int   wifiScroll  = 0;
static bool  wifiIsDemo  = false;

// ── Estado da máquina de scan assíncrono ─────────────────
enum WifiScanState { WSCAN_IDLE, WSCAN_RUNNING, WSCAN_DONE };
static WifiScanState wifiScanState  = WSCAN_IDLE;
static unsigned long wifiScanStart  = 0;
static uint8_t       wifiAnimFrame  = 0;
static unsigned long wifiAnimTimer  = 0;

// ── Demo data (quando scan não retorna redes) ─────────────
static void wifiLoadDemo() {
  struct { const char* s; int r; const char* e; uint8_t c; } demo[] = {
    { "OVERFLOW_HQ",    -42, "WPA2",  6  },
    { "Vizinho_Net",    -65, "WPA2",  1  },
    { "CAFE_LIVRE",     -71, "OPEN", 11  },
    { "DIRECT-TV",      -78, "WPA",   3  },
    { "ESP32_ROGUE_AP", -55, "WPA2",  6  },
  };
  wifiCount  = 5;
  wifiIsDemo = true;
  for (int i = 0; i < wifiCount; i++) {
    strncpy(wifiList[i].ssid, demo[i].s, 20);
    wifiList[i].ssid[20] = '\0';
    wifiList[i].rssi     = demo[i].r;
    strncpy(wifiList[i].enc, demo[i].e, 4);
    wifiList[i].enc[4]   = '\0';
    wifiList[i].channel  = demo[i].c;
    memset(wifiList[i].bssid, 0, 6);
    wifiList[i].selected = false;
  }
}

// ── Aplicar resultados do scan ────────────────────────────
static void wifiApplyScanResults(int n) {
  if (n <= 0) {
    wifiLoadDemo();
    return;
  }
  wifiCount  = min(n, (int)WIFI_MAX_RESULTS);
  wifiIsDemo = false;

  for (int i = 0; i < wifiCount; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.length() > 20) ssid = ssid.substring(0, 20);
    strncpy(wifiList[i].ssid, ssid.c_str(), 20);
    wifiList[i].ssid[20] = '\0';
    wifiList[i].rssi     = WiFi.RSSI(i);
    wifiList[i].channel  = WiFi.channel(i);

    uint8_t* mac = WiFi.BSSID(i);
    if (mac) memcpy(wifiList[i].bssid, mac, 6);
    else     memset(wifiList[i].bssid, 0, 6);
    wifiList[i].selected = false;

    switch (WiFi.encryptionType(i)) {
      case WIFI_AUTH_OPEN:           strcpy(wifiList[i].enc, "OPEN"); break;
      case WIFI_AUTH_WPA_PSK:        strcpy(wifiList[i].enc, "WPA");  break;
      case WIFI_AUTH_WPA2_PSK:       strcpy(wifiList[i].enc, "WPA2"); break;
      case WIFI_AUTH_WPA_WPA2_PSK:   strcpy(wifiList[i].enc, "WPA2"); break;
      default:                       strcpy(wifiList[i].enc, "ENC");  break;
    }
    yield();
  }
  WiFi.scanDelete();
}

// ═══════════════════════════════════════
//  DESENHAR RESULTADOS
// ═══════════════════════════════════════

static void wifiDrawResults() {
  int startY   = CONTENT_Y;
  int lineH    = LIST_ITEM_H;

  tft.fillRect(0, startY, LARGURA, CONTENT_H, COR_FUNDO);

  if (wifiIsDemo) {
    tft.setTextSize(1);
    tft.setTextColor(COR_NEON_YELLOW);
    tft.setCursor(LARGURA - 42, HEADER_H + 2);
    tft.print("[DEMO]");
  }

  if (wifiCount == 0) {
    tft.setTextSize(1);
    tft.setTextColor(COR_CINZA);
    tft.setCursor(4, startY + 10);
    tft.print("Nenhuma rede encontrada");
    return;
  }

  // Header
  tft.setTextSize(1);
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(4, startY + 2);
  char countBuf[24];
  sprintf(countBuf, "%d redes  BTN2:sel", wifiCount);
  tft.print(countBuf);
  startY += 12;

  int adjustedMax = (CONTENT_H - 12) / lineH;
  int visCount    = min(adjustedMax, wifiCount - wifiScroll);

  for (int i = 0; i < visCount; i++) {
    int idx  = wifiScroll + i;
    int y    = startY + i * lineH;
    bool sel = (idx == wifiSel);

    if (sel) {
      tft.fillRect(0, y, LARGURA, lineH, COR_ITEM_SEL);
      tft.fillRect(0, y, 3, lineH, COR_NEON_GREEN);
    }

    tft.setTextSize(1);

    // SSID
    if (wifiList[idx].selected) {
      tft.setTextColor(COR_DANGER);
      tft.setCursor(6, y + 4);
      tft.print("* ");
      tft.print(wifiList[idx].ssid);
    } else {
      tft.setTextColor(sel ? COR_BRANCO : COR_CINZA);
      tft.setCursor(6, y + 4);
      tft.print(wifiList[idx].ssid);
    }

    // Info direita: RSSI + enc
    tft.setTextColor(COR_CINZA_DIM);
    char infoBuf[16];
    sprintf(infoBuf, "%ddB %s", wifiList[idx].rssi, wifiList[idx].enc);
    int iw = strlen(infoBuf) * 6;
    tft.setCursor(LARGURA - iw - 4, y + 4);
    tft.print(infoBuf);
  }
}

// ── Animação de "radar" durante scan ─────────────────────
static const char* scanFrames[] = { "|", "/", "-", "\\" };

static void wifiDrawScanning() {
  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
  tft.setTextSize(1);
  tft.setTextColor(COR_NEON_GREEN);
  tft.setCursor(4, CONTENT_Y + 6);
  tft.print("> Escaneando... ");
  tft.print(scanFrames[wifiAnimFrame % 4]);

  // Barra de progresso animada
  unsigned long elapsed = millis() - wifiScanStart;
  int barW = (int)((elapsed / 3000.0f) * (LARGURA - 12));
  if (barW > LARGURA - 12) barW = LARGURA - 12;
  tft.fillRect(6, CONTENT_Y + 22, barW, 4, COR_NEON_GREEN);
  tft.drawRect(5, CONTENT_Y + 21, LARGURA - 12, 6, COR_CINZA_DIM);
}

// ═══════════════════════════════════════
//  TELA: WIFI SCANNER
// ═══════════════════════════════════════

void telaWifiScan() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("WIFI");
  ui_drawNavFooter();

  // Lança scan assíncrono — não bloqueia!
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(30);
  WiFi.scanNetworks(true /*async*/, true /*show hidden*/);

  wifiScanState = WSCAN_RUNNING;
  wifiScanStart = millis();
  wifiAnimFrame = 0;
  wifiAnimTimer = millis();
  wifiSel       = 0;
  wifiScroll    = 0;

  wifiDrawScanning();
}

void telaWifiScanUpdate() {
  if (wifiScanState == WSCAN_RUNNING) {
    // Animar frame a cada 200ms
    if (millis() - wifiAnimTimer > 200) {
      wifiAnimFrame++;
      wifiAnimTimer = millis();
      wifiDrawScanning();
    }

    // Checar se o scan terminou
    int n = WiFi.scanComplete();
    if (n >= 0) {
      wifiApplyScanResults(n);
      wifiScanState = WSCAN_DONE;
      wifiDrawResults();
    }
    // Timeout após 8s
    else if (millis() - wifiScanStart > 8000) {
      WiFi.scanDelete();
      wifiLoadDemo();
      wifiScanState = WSCAN_DONE;
      wifiDrawResults();
    }
  }
}

void wifiScrollNext() {
  if (wifiScanState != WSCAN_DONE || wifiCount <= 0) return;
  wifiSel = (wifiSel + 1) % wifiCount;

  int maxVis = ((CONTENT_H - 12) / LIST_ITEM_H) - 1;
  if (maxVis < 1) maxVis = 1;
  if (wifiSel < wifiScroll)              wifiScroll = wifiSel;
  if (wifiSel >= wifiScroll + maxVis)    wifiScroll = wifiSel - maxVis + 1;

  wifiDrawResults();
}

void wifiToggleSelect() {
  if (wifiScanState != WSCAN_DONE || wifiCount <= 0) return;
  wifiList[wifiSel].selected = !wifiList[wifiSel].selected;
  wifiDrawResults();
}

// ── Boot connect (lê wifi.txt e conecta para NTP) ─────────
// Declarado aqui pois é chamado pelo Overflow.ino antes do repeater
// (o repeater faz a mesma coisa mas de forma mais completa)
static char wifiSSID[33] = "";
static char wifiPass[65] = "";
static char wifiIP[20]   = "";
static bool wifiConnected = false;

static bool wifiReadConfig() {
  #if FEATURE_LITTLEFS
  if (!LittleFS.begin(false)) return false;
  File f = LittleFS.open("/wifi.txt", "r");
  if (!f) return false;

  // Lê todas as linhas até encontrar SSID válido
  // Skipa: linhas vazias, "Buscando...", "MEU_SSID"
  String ssid = "";
  String pass = "";

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;
    if (line == "Buscando..." || line == "MEU_SSID" || line == "---") continue;

    if (ssid.length() == 0) {
      ssid = line;  // primeira linha válida = SSID
    } else {
      pass = line;  // segunda linha válida = senha
      break;
    }
  }
  f.close();

  if (ssid.length() == 0) return false;
  strncpy(wifiSSID, ssid.c_str(), 32); wifiSSID[32] = '\0';
  strncpy(wifiPass, pass.c_str(), 64); wifiPass[64] = '\0';
  return true;
  #else
  return false;
  #endif
}

static void wifiBootConnect() {
  if (!wifiReadConfig()) return;

  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSSID, wifiPass);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 4000) {
    delay(50); yield();
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    snprintf(wifiIP, 20, "%s", WiFi.localIP().toString().c_str());
    rtcInit();
  } else {
    WiFi.disconnect(true);
  }
}

#else
// ── Stubs quando FEATURE_WIFI está desligado ──────────────
struct WifiEntry { char ssid[21]; int rssi; char enc[5]; uint8_t channel; uint8_t bssid[6]; bool selected; };
WifiEntry wifiList[1];
int       wifiCount   = 0;
static bool wifiConnected = false;
static char wifiSSID[33]  = "";
static char wifiPass[65]  = "";
static char wifiIP[20]    = "";
static bool wifiReadConfig()     { return false; }
static void wifiBootConnect()    {}
void telaWifiScan()       {}
void telaWifiScanUpdate() {}
void wifiScrollNext()     {}
void wifiToggleSelect()   {}
#endif
