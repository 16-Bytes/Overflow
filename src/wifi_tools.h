#pragma once
#include "config.h"
#include "ui.h"

// ══════════════════════════════════════════════════════════
//  wifi_tools.h — Scanner WiFi real + Monitor visual
//
//  Scanner usa WiFi.scanNetworks() do ESP32.
//  Se nenhuma rede for encontrada, mostra dados demo.
//  Monitor é visual (hex dump animado, estilo hacker).
// ══════════════════════════════════════════════════════════

#if FEATURE_WIFI
#include <WiFi.h>

// ═══════════════════════════════════════
//  DADOS DO SCAN
// ═══════════════════════════════════════

#define WIFI_MAX_RESULTS 10

struct WifiEntry {
  char     ssid[21];
  int      rssi;
  char     enc[5];     // OPEN, WPA, WPA2, ENC
  uint8_t  channel;
  uint8_t  bssid[6];
  bool     selected;
};

static WifiEntry   wifiList[WIFI_MAX_RESULTS];
static int          wifiCount  = 0;
static int          wifiSel    = 0;
static int          wifiScroll = 0;
static bool         wifiIsDemo = false;
static bool         wifiScanning = false;

// ── Demo data (quando scan não retorna redes) ────────────────────
static void wifiLoadDemo() {
  struct { const char* s; int r; const char* e; uint8_t c; } demo[] = {
    { "OVERFLOW_HQ_5G", -42, "WPA2",  6  },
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

// ═══════════════════════════════════════
//  SCAN REAL (seguro)
// ═══════════════════════════════════════

static void wifiDoScan() {
  // Mensagem de scanning
  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
  tft.setTextSize(1);
  tft.setTextColor(COR_NEON_GREEN);
  tft.setCursor(4, CONTENT_Y + 4);
  tft.print("> Escaneando redes...");

  // Configurar WiFi modo estação
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(50);
  yield();

  // Scan síncrono (com watchdog yield)
  int n = WiFi.scanNetworks(false, false, false, 200);  // passive, timeout 200ms/channel

  if (n <= 0) {
    wifiLoadDemo();
  } else {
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
      wifiList[i].selected = false;

      switch (WiFi.encryptionType(i)) {
        case WIFI_AUTH_OPEN:       strcpy(wifiList[i].enc, "OPEN"); break;
        case WIFI_AUTH_WPA_PSK:    strcpy(wifiList[i].enc, "WPA");  break;
        case WIFI_AUTH_WPA2_PSK:   strcpy(wifiList[i].enc, "WPA2"); break;
        case WIFI_AUTH_WPA_WPA2_PSK: strcpy(wifiList[i].enc, "WPA2"); break;
        default:                   strcpy(wifiList[i].enc, "ENC");  break;
      }
      yield();  // alimentar watchdog entre iterações
    }
    WiFi.scanDelete();
  }

  // Desligar WiFi após scan para economizar
  WiFi.mode(WIFI_MODE_NULL);

  wifiSel    = 0;
  wifiScroll = 0;
}

// ═══════════════════════════════════════
//  DESENHAR RESULTADOS (responsivo)
// ═══════════════════════════════════════

static void wifiDrawResults() {
  int startY  = CONTENT_Y;
  int lineH   = LIST_ITEM_H;
  int maxVis  = CONTENT_H / lineH;

  tft.fillRect(0, startY, LARGURA, CONTENT_H, COR_FUNDO);

  // Banner demo (posicao compacta para TTGO 135px)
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

  // Header da lista
  tft.setTextSize(1);
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(4, startY + 2);
  char countBuf[20];
  sprintf(countBuf, "%d redes", wifiCount);
  tft.print(countBuf);
  startY += 12;

  int adjustedMax = (CONTENT_H - 12) / lineH;
  int visCount = min(adjustedMax, wifiCount - wifiScroll);

  for (int i = 0; i < visCount; i++) {
    int idx = wifiScroll + i;
    int y   = startY + i * lineH;
    bool sel = (idx == wifiSel);

    // Fundo selecionado (navegação)
    if (sel) {
      tft.fillRect(0, y, LARGURA, lineH, COR_ITEM_SEL);
      tft.fillRect(0, y, 3, lineH, COR_NEON_GREEN);
    }

    tft.setTextSize(1);

    // SSID (verde/vermelho se marcado para ataque)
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

    // Layout compacto TTGO — RSSI numérico e tipo de encriptação
    tft.setTextColor(COR_CINZA_DIM);
    char infoBuf[16];
    sprintf(infoBuf, "%ddB %s", wifiList[idx].rssi, wifiList[idx].enc);
    int iw = strlen(infoBuf) * 6;
    tft.setCursor(LARGURA - iw - 4, y + 4);
    tft.print(infoBuf);
  }
}

// ═══════════════════════════════════════
//  TELA: WIFI SCANNER
// ═══════════════════════════════════════

void telaWifiScan() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("WIFI");
  ui_drawNavFooter();
  wifiDoScan();
  wifiDrawResults();
}

// Sem auto-rescan no TTGO — evita crashes
void telaWifiScanUpdate() {
  // Estática — scroll manual apenas
}

void wifiScrollNext() {
  if (wifiCount <= 0) return;
  wifiSel = (wifiSel + 1) % wifiCount;

  int maxVis = ((CONTENT_H - 12) / LIST_ITEM_H) - 1;
  if (maxVis < 1) maxVis = 1;
  if (wifiSel < wifiScroll)               wifiScroll = wifiSel;
  if (wifiSel >= wifiScroll + maxVis)     wifiScroll = wifiSel - maxVis + 1;

  wifiDrawResults();
}

void wifiToggleSelect() {
  if (wifiCount <= 0) return;
  wifiList[wifiSel].selected = !wifiList[wifiSel].selected;
  wifiDrawResults();
}

// ═══════════════════════════════════════
//  TELA: WIFI MONITOR (visual demo)
// ═══════════════════════════════════════

static unsigned long _monLastUpdate = 0;
static int           _monPktCount   = 0;

void telaWifiMon() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("WIFI MON");
  ui_drawNavFooter();

  tft.setTextSize(1);
  tft.setTextColor(COR_NEON_BLUE);
  tft.setCursor(4, CONTENT_Y + 2);
  tft.print("> Captura simulada");

  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(4, CONTENT_Y + 12);
  tft.print("CH:6 | [DEMO]");

  // Separador
  tft.drawFastHLine(4, CONTENT_Y + 22, LARGURA - 8, COR_CINZA_DIM);

  _monLastUpdate = 0;
  _monPktCount   = 0;
}

void telaWifiMonUpdate() {
  if (millis() - _monLastUpdate < 200) return;
  _monLastUpdate = millis();
  _monPktCount++;

  int hexY    = CONTENT_Y + 26;
  int hexH    = 10;
  int maxLines = (ALTURA - FOOTER_H - hexY - 14) / hexH;
  if (maxLines < 1) maxLines = 1;

  // Limpar área de hex
  tft.fillRect(0, hexY, LARGURA, maxLines * hexH, COR_FUNDO);

  // Desenhar linhas de hex dump
  for (int i = 0; i < maxLines; i++) {
    uint16_t cor = (i == 0) ? COR_NEON_GREEN : COR_NEON_BLUE;
    if (random(10) < 2) cor = COR_NEON_PINK;
    ui_drawHexLine(hexY + i * hexH, cor);
  }

  // Contador de pacotes
  int statY = ALTURA - FOOTER_H - 12;
  tft.fillRect(0, statY, LARGURA, 10, COR_FUNDO);
  tft.setTextSize(1);
  tft.setTextColor(COR_NEON_GREEN);
  tft.setCursor(4, statY);
  char pBuf[30];
  sprintf(pBuf, "PKT:%d RATE:%dpkt/s", _monPktCount, 3 + (int)random(8));
  tft.print(pBuf);
}

#else
// ── Stubs quando FEATURE_WIFI está desligado ──────────────
void telaWifiScan()        {}
void telaWifiScanUpdate()  {}
void wifiScrollNext()      {}
void telaWifiMon()         {}
void telaWifiMonUpdate()   {}
#endif
