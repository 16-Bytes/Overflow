#pragma once
#include "config.h"
#include "ui.h"

// ══════════════════════════════════════════════════════════
//  bt_tools.h — Scanner Bluetooth BLE REAL
//
//  Usa BLEDevice para scan real de dispositivos BLE.
//  Se não encontrar nada, carrega dados demo.
// ══════════════════════════════════════════════════════════

#if FEATURE_BT

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>

// ═══════════════════════════════════════
//  DADOS
// ═══════════════════════════════════════

#define BT_MAX_RESULTS 10

struct BTDevice {
  char name[18];
  int  rssi;
  char addr[18];
};

static BTDevice btDevices[BT_MAX_RESULTS];
static int      btCount  = 0;
static int      btSel    = 0;
static int      btScroll = 0;
static bool     btIsDemo = false;

static BLEScan* pBLEScan   = nullptr;
static bool     btInited   = false;

// ── Demo data (fallback) ──────────────────────────────────
static void btLoadDemo() {
  struct { const char* n; int r; const char* a; } demo[] = {
    { "OVERFLOW-HQ",   -42, "AA:BB:CC:DD:EE:01" },
    { "MI BAND 7",     -62, "11:22:33:44:55:02" },
    { "JBL FLIP 5",    -53, "AA:BB:CC:DD:EE:03" },
    { "FONE TWS",      -49, "11:22:33:44:55:07" },
  };

  btCount  = 4;
  btIsDemo = true;

  for (int i = 0; i < btCount; i++) {
    strncpy(btDevices[i].name, demo[i].n, 17);
    btDevices[i].name[17] = '\0';
    btDevices[i].rssi = demo[i].r;
    strncpy(btDevices[i].addr, demo[i].a, 17);
    btDevices[i].addr[17] = '\0';
  }
}

// ── Scan BLE real ─────────────────────────────────────────
static void btDoScan() {
  // Mensagem
  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
  tft.setTextSize(1);
  tft.setTextColor(COR_NEON_PURPLE);
  tft.setCursor(4, CONTENT_Y + 4);
  tft.print("> Escaneando BLE...");

  // Inicializar BLE se necessário
  if (!btInited) {
    BLEDevice::init("");
    pBLEScan = BLEDevice::getScan();
    pBLEScan->setActiveScan(true);
    pBLEScan->setInterval(100);
    pBLEScan->setWindow(99);
    btInited = true;
  }

  // Scan por 3 segundos
  btCount = 0;
  yield();
  BLEScanResults foundDevices = pBLEScan->start(3, false);
  int n = foundDevices.getCount();

  for (int i = 0; i < n && btCount < BT_MAX_RESULTS; i++) {
    BLEAdvertisedDevice dev = foundDevices.getDevice(i);

    if (dev.haveName()) {
      String name = dev.getName().c_str();
      if (name.length() > 17) name = name.substring(0, 17);
      strncpy(btDevices[btCount].name, name.c_str(), 17);
    } else {
      // Sem nome — mostrar últimos octetos do MAC
      String addr = dev.getAddress().toString().c_str();
      String shortMac = addr.substring(addr.length() - 8);  // "DD:EE:FF"
      snprintf(btDevices[btCount].name, 17, "[%s]", shortMac.c_str());
    }
    btDevices[btCount].name[17] = '\0';
    btDevices[btCount].rssi = dev.getRSSI();
    strncpy(btDevices[btCount].addr,
            dev.getAddress().toString().c_str(), 17);
    btDevices[btCount].addr[17] = '\0';
    btCount++;
    yield();
  }

  pBLEScan->clearResults();

  // Se não encontrou nada, carrega demo
  if (btCount == 0) {
    btLoadDemo();
  } else {
    btIsDemo = false;
  }

  btSel    = 0;
  btScroll = 0;
}

// ═══════════════════════════════════════
//  DESENHAR RESULTADOS (responsivo)
// ═══════════════════════════════════════

static void btDrawResults() {
  int startY = CONTENT_Y;
  int lineH  = LIST_ITEM_H;

  tft.fillRect(0, startY, LARGURA, CONTENT_H, COR_FUNDO);

  // Banner
  tft.setTextSize(1);
  tft.setTextColor(btIsDemo ? COR_NEON_YELLOW : COR_NEON_PURPLE);
  tft.setCursor(4, startY + 2);
  char cBuf[25];
  sprintf(cBuf, "%d disp. %s", btCount, btIsDemo ? "[DEMO]" : "[REAL]");
  tft.print(cBuf);
  startY += 12;

  int adjustedMax = (CONTENT_H - 12) / lineH;
  int visCount = min(adjustedMax, btCount - btScroll);

  for (int i = 0; i < visCount; i++) {
    int idx = btScroll + i;
    int y   = startY + i * lineH;
    bool sel = (idx == btSel);

    if (sel) {
      tft.fillRect(0, y, LARGURA, lineH, COR_ITEM_SEL);
      tft.fillRect(0, y, 3, lineH, COR_NEON_PURPLE);
    }

    tft.setTextSize(1);

    // Nome
    tft.setTextColor(sel ? COR_BRANCO : COR_CINZA);
    tft.setCursor(6, y + 4);
    tft.print(btDevices[idx].name);

    // RSSI + MAC no lado direito
    tft.setTextColor(COR_CINZA_DIM);
    char infoBuf[16];
    sprintf(infoBuf, "%ddB", btDevices[idx].rssi);
    int iw = strlen(infoBuf) * 6;
    tft.setCursor(LARGURA - iw - 4, y + 4);
    tft.print(infoBuf);
  }
}

// ═══════════════════════════════════════
//  TELA: BT SCANNER
// ═══════════════════════════════════════

void telaBtScan() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("BT SCAN");
  ui_drawNavFooter();
  btDoScan();
  btDrawResults();
}

void telaBtScanUpdate() {
  // Estática — sem auto-rescan
}

void btScrollNext() {
  if (btCount <= 0) return;
  btSel = (btSel + 1) % btCount;

  int maxVis = ((CONTENT_H - 12) / LIST_ITEM_H) - 1;
  if (maxVis < 1) maxVis = 1;
  if (btSel < btScroll)             btScroll = btSel;
  if (btSel >= btScroll + maxVis)   btScroll = btSel - maxVis + 1;

  btDrawResults();
}

#else
// ── Stubs ─────────────────────────────────────────────────
void telaBtScan()        {}
void telaBtScanUpdate()  {}
void btScrollNext()      {}
#endif
