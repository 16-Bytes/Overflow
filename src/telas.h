#pragma once
#include "config.h"
#include "ui.h"
#include "overflow_rtc.h"

#if FEATURE_WIFI
  #include <WiFi.h>
#endif

#if FEATURE_BT
  #include <BLEDevice.h>
#endif

#if FEATURE_LITTLEFS
  #include <LittleFS.h>
#endif

// ══════════════════════════════════════════════════════════
//  telas.h — Telas de CONFIG, BT toggle e WiFi connect
//
//  NOTA: wifiSSID, wifiPass, wifiIP, wifiConnected,
//        wifiBootConnect() e wifiReadConfig() estão em
//        wifi_tools.h (incluído antes deste arquivo).
// ══════════════════════════════════════════════════════════

extern RuntimeFlags rtFlags;

// ── wifiConnected / wifiIP / wifiSSID vêm de wifi_tools.h ─

// ── Conectar via wifi.txt (chamado pelo CONFIG) ───────────
static void wifiDoConnect() {
  #if FEATURE_WIFI
  if (!wifiReadConfig()) {
    tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
    tft.setTextSize(1);
    tft.setTextColor(COR_DANGER);
    tft.setCursor(4, CONTENT_Y + 4);
    tft.print("> Edite /wifi.txt");
    tft.setTextColor(COR_CINZA);
    tft.setCursor(4, CONTENT_Y + 16);
    tft.print("Linha 1: SSID");
    tft.setCursor(4, CONTENT_Y + 28);
    tft.print("Linha 2: Senha");
    delay(2000);
    return;
  }

  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
  tft.setTextSize(1);
  tft.setTextColor(COR_NEON_GREEN);
  tft.setCursor(4, CONTENT_Y + 4);
  tft.print("> Conectando...");
  tft.setTextColor(COR_CINZA);
  tft.setCursor(4, CONTENT_Y + 16);
  tft.print("SSID: ");
  tft.setTextColor(COR_BRANCO);
  tft.print(wifiSSID);

  rtFlags.wifiEnabled = true;
  WiFi.mode(WIFI_STA);
  WiFi.begin(wifiSSID, wifiPass);

  int dots = 0;
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(500); yield();
    tft.setTextColor(COR_NEON_GREEN);
    tft.setCursor(4 + 15 * 6 + dots * 6, CONTENT_Y + 4);
    tft.print(".");
    dots++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    wifiConnected = true;
    snprintf(wifiIP, 20, "%s", WiFi.localIP().toString().c_str());

    tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
    tft.setTextColor(COR_NEON_GREEN);
    tft.setCursor(4, CONTENT_Y + 4);
    tft.print("> Conectado!");
    tft.setTextColor(COR_BRANCO);
    tft.setCursor(4, CONTENT_Y + 16);
    tft.print("IP: "); tft.print(wifiIP);

    if (!rtcIsSynced()) {
      tft.setTextColor(COR_CINZA);
      tft.setCursor(4, CONTENT_Y + 28);
      tft.print("Sincronizando relogio...");
      rtcInit();
    }
    delay(2000);
  } else {
    wifiConnected = false;
    strcpy(wifiIP, "");
    tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
    tft.setTextColor(COR_DANGER);
    tft.setCursor(4, CONTENT_Y + 4);
    tft.print("> Falha na conexao");
    tft.setTextColor(COR_CINZA);
    tft.setCursor(4, CONTENT_Y + 16);
    tft.print("Verifique /wifi.txt");
    WiFi.disconnect(true);
    delay(2000);
  }
  #endif
}

static void wifiDoDisconnect() {
  #if FEATURE_WIFI
  WiFi.disconnect(true);
  WiFi.mode(WIFI_MODE_NULL);
  wifiConnected = false;
  strcpy(wifiIP, "");
  rtFlags.wifiEnabled = false;
  #endif
}

// ═══════════════════════════════════════
//  BT — Toggle real
// ═══════════════════════════════════════

static bool btHwEnabled = true;

static void btDoEnable() {
  #if FEATURE_BT
  if (!btHwEnabled) {
    BLEDevice::init("");
    btHwEnabled = true;
    rtFlags.btEnabled = true;
  }
  #endif
}

static void btDoDisable() {
  #if FEATURE_BT
  if (btHwEnabled) {
    BLEDevice::deinit(true);
    btHwEnabled = false;
    rtFlags.btEnabled = false;
  }
  #endif
}

// ═══════════════════════════════════════
//  CONFIG — Itens e desenho
// ═══════════════════════════════════════

#define CFG_MAX_ITEMS 6

enum CfgAction {
  CFG_TOGGLE_WIFI,
  CFG_TOGGLE_BT,
  CFG_CONNECT_WIFI,
  CFG_INFO_IP,
  CFG_INFO_HEAP,
  CFG_NONE
};

struct CfgItem {
  char      label[16];
  CfgAction action;
  uint16_t  cor;
};

static CfgItem cfgItems[CFG_MAX_ITEMS];
static int     cfgCount  = 0;
static int     cfgSel    = 0;
static int     cfgScroll = 0;

static void cfgBuildItems() {
  cfgCount = 0;

  #if FEATURE_WIFI
  strncpy(cfgItems[cfgCount].label, "WiFi", 15);
  cfgItems[cfgCount].action = CFG_TOGGLE_WIFI;
  cfgItems[cfgCount].cor    = COR_NEON_GREEN;
  cfgCount++;

  strncpy(cfgItems[cfgCount].label, "Conectar WiFi", 15);
  cfgItems[cfgCount].action = CFG_CONNECT_WIFI;
  cfgItems[cfgCount].cor    = COR_NEON_CYAN;
  cfgCount++;

  strncpy(cfgItems[cfgCount].label, "IP", 15);
  cfgItems[cfgCount].action = CFG_INFO_IP;
  cfgItems[cfgCount].cor    = COR_NEON_BLUE;
  cfgCount++;
  #endif

  #if FEATURE_BT
  strncpy(cfgItems[cfgCount].label, "Bluetooth", 15);
  cfgItems[cfgCount].action = CFG_TOGGLE_BT;
  cfgItems[cfgCount].cor    = COR_NEON_PURPLE;
  cfgCount++;
  #endif

  strncpy(cfgItems[cfgCount].label, "RAM Livre", 15);
  cfgItems[cfgCount].action = CFG_INFO_HEAP;
  cfgItems[cfgCount].cor    = COR_NEON_YELLOW;
  cfgCount++;
}

static void cfgGetStatus(int idx, char* buf, int bufLen) {
  switch (cfgItems[idx].action) {
    case CFG_TOGGLE_WIFI:
      snprintf(buf, bufLen, "%s", rtFlags.wifiEnabled ? "ON" : "OFF");
      break;
    case CFG_TOGGLE_BT:
      snprintf(buf, bufLen, "%s", rtFlags.btEnabled ? "ON" : "OFF");
      break;
    case CFG_CONNECT_WIFI:
      snprintf(buf, bufLen, "%s", wifiConnected ? "OK" : "---");
      break;
    case CFG_INFO_IP:
      snprintf(buf, bufLen, "%s", (wifiConnected && strlen(wifiIP) > 0) ? wifiIP : "N/A");
      break;
    case CFG_INFO_HEAP:
      snprintf(buf, bufLen, "%luKB", (unsigned long)(ESP.getFreeHeap() / 1024));
      break;
    default:
      snprintf(buf, bufLen, "---");
      break;
  }
}

static void cfgDrawList() {
  int startY = CONTENT_Y + 2;
  int lineH  = LIST_ITEM_H + 4;

  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);

  tft.setTextSize(1);
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(4, startY);
  tft.print(OS_NAME " " OS_VERSION);
  startY += 11;
  tft.drawFastHLine(4, startY - 1, LARGURA - 8, COR_CINZA_DIM);

  int adjustedMax = (CONTENT_H - 14) / lineH;
  int visCount = min(adjustedMax, cfgCount - cfgScroll);

  for (int i = 0; i < visCount; i++) {
    int idx = cfgScroll + i;
    int y   = startY + i * lineH;
    bool sel = (idx == cfgSel);

    if (sel) {
      tft.fillRect(0, y, LARGURA, lineH - 1, COR_ITEM_SEL);
      tft.fillRect(0, y, 3, lineH - 1, cfgItems[idx].cor);
    }

    tft.setTextSize(1);
    tft.setTextColor(sel ? COR_BRANCO : COR_CINZA);
    tft.setCursor(8, y + 5);
    tft.print(cfgItems[idx].label);

    char statusBuf[20];
    cfgGetStatus(idx, statusBuf, 20);

    bool isToggle = (cfgItems[idx].action == CFG_TOGGLE_WIFI ||
                     cfgItems[idx].action == CFG_TOGGLE_BT);
    bool isOn = (strcmp(statusBuf, "ON") == 0 || strcmp(statusBuf, "OK") == 0);

    if (isToggle && sel) {
      int tw = 28, th = 12;
      int togX = LARGURA - tw - 22;
      int togY = y + 4;
      tft.drawRoundRect(togX, togY, tw, th, 6, cfgItems[idx].cor);
      if (isOn) {
        tft.fillCircle(togX + tw - 7, togY + th / 2, 4, cfgItems[idx].cor);
      } else {
        tft.fillCircle(togX + 7, togY + th / 2, 4, COR_CINZA_DIM);
      }
      tft.setTextColor(isOn ? cfgItems[idx].cor : COR_CINZA_DIM);
      tft.setCursor(LARGURA - 18, y + 5);
      tft.print(isOn ? "ON" : "OF");
    } else {
      int sw = strlen(statusBuf) * 6;
      tft.setTextColor(isOn ? cfgItems[idx].cor : COR_CINZA);
      tft.setCursor(LARGURA - sw - 6, y + 5);
      tft.print(statusBuf);
    }

    tft.drawFastHLine(4, y + lineH - 2, LARGURA - 8, COR_CINZA_DIM);
  }
}

// ═══════════════════════════════════════
//  API Pública
// ═══════════════════════════════════════

void telaConfig() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("CONFIG");
  ui_drawFooter("BTN1:NAVEGAR", "BTN2:ACAO");
  cfgSel    = 0;
  cfgScroll = 0;
  cfgBuildItems();
  cfgDrawList();
}

void cfgScrollNext() {
  if (cfgCount <= 0) return;
  cfgSel++;
  if (cfgSel >= cfgCount) cfgSel = 0;

  int maxVis = (CONTENT_H - 14) / (LIST_ITEM_H + 4);
  if (cfgSel < cfgScroll) cfgScroll = cfgSel;
  if (cfgSel >= cfgScroll + maxVis) cfgScroll = cfgSel - maxVis + 1;

  cfgDrawList();
}

void cfgToggle() {
  if (cfgSel >= cfgCount) return;

  switch (cfgItems[cfgSel].action) {
    case CFG_TOGGLE_WIFI:
      if (rtFlags.wifiEnabled) {
        wifiDoDisconnect();
      } else {
        rtFlags.wifiEnabled = true;
        #if FEATURE_WIFI
        WiFi.mode(WIFI_STA);
        #endif
      }
      break;

    case CFG_TOGGLE_BT:
      if (rtFlags.btEnabled) btDoDisable();
      else                   btDoEnable();
      break;

    case CFG_CONNECT_WIFI:
      wifiDoConnect();
      telaConfig();
      return;

    default:
      return;
  }

  cfgDrawList();
}