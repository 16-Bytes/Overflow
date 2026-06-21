#pragma once
#include "config.h"
#include "ui.h"

// ══════════════════════════════════════════════════════════
//  bt_tools.h — Scanner Bluetooth BLE (FreeRTOS Core 0)
//
//  Usa BLEAdvertisedDeviceCallbacks para captura nao-bloqueante.
//  O scan roda no Core 0 sem bloquear o display.
//
//  Integracao com BLE UART:
//    BLEDevice::init("OVERFLOW") e chamado UMA VEZ aqui.
//    overflow_ble_uart.h usa bleUartStart() sem re-init.
// ══════════════════════════════════════════════════════════

#if FEATURE_BT

#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEScan.h>
#include <BLEAdvertisedDevice.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

// ═══════════════════════════════════════
//  DADOS
// ═══════════════════════════════════════

#define BT_MAX_RESULTS 12

struct BTDevice {
  char name[20];
  char addr[18];
  char manuf[12];    // manufacturer data (4 hex bytes)
  int  rssi;
  bool hasName;
};

static BTDevice       btDevices[BT_MAX_RESULTS];
static int            btCount    = 0;
static int            btSel      = 0;
static int            btScroll   = 0;
static bool           btIsDemo   = false;
static bool           btInited   = false;
static volatile bool  btScanning = false;
static volatile bool  btScanDone = false;

// Semaforo para proteger btDevices[] entre Core 0 e Core 1
static SemaphoreHandle_t btMutex = nullptr;

// ── Demo data ─────────────────────────────────────────────
static void btLoadDemo() {
  struct { const char* n; int r; const char* a; bool hn; } demo[] = {
    { "Galaxy Buds2",    -42, "E4:B0:21:A1:B2:C3", true  },
    { "Mi Band 7",       -55, "C8:F0:9E:D2:E3:F4", true  },
    { "JBL Flip 6",      -61, "AA:BB:CC:DD:EE:05", true  },
    { "<D8:F0:12:AB>",   -70, "D8:F0:12:AB:CD:EF", false },
  };
  if (xSemaphoreTake(btMutex, pdMS_TO_TICKS(50)) == pdTRUE) {
    btCount  = 4;
    btIsDemo = true;
    for (int i = 0; i < btCount; i++) {
      strncpy(btDevices[i].name, demo[i].n, 19);
      btDevices[i].name[19] = '\0';
      btDevices[i].rssi     = demo[i].r;
      btDevices[i].hasName  = demo[i].hn;
      strncpy(btDevices[i].addr, demo[i].a, 17);
      btDevices[i].addr[17] = '\0';
      btDevices[i].manuf[0] = '\0';
    }
    xSemaphoreGive(btMutex);
  }
}

// ═══════════════════════════════════════
//  CALLBACK DE SCAN (Core 0)
// ═══════════════════════════════════════

class BLEScanCB : public BLEAdvertisedDeviceCallbacks {
  void onResult(BLEAdvertisedDevice dev) override {
    if (xSemaphoreTake(btMutex, pdMS_TO_TICKS(20)) != pdTRUE) return;
    if (btCount >= BT_MAX_RESULTS) {
      xSemaphoreGive(btMutex);
      return;
    }

    BTDevice& d = btDevices[btCount];
    d.rssi = dev.getRSSI();
    strncpy(d.addr, dev.getAddress().toString().c_str(), 17);
    d.addr[17] = '\0';

    // Nome real (completo) — prioridade para nome longo
    if (dev.haveName() && dev.getName().length() > 0) {
      String nm = dev.getName().c_str();
      if (nm.length() > 19) nm = nm.substring(0, 19);
      strncpy(d.name, nm.c_str(), 19);
      d.name[19] = '\0';
      d.hasName  = true;
    } else {
      // Sem nome: mostrar primeiros 11 chars do MAC entre angulares
      snprintf(d.name, 20, "<%s>", d.addr);
      d.hasName = false;
    }

    // Manufacturer data (primeiros 4 bytes em hex, ex: "Apple")
    if (dev.haveManufacturerData()) {
      std::string md = dev.getManufacturerData();
      if (md.length() >= 2) {
        snprintf(d.manuf, 12, "%02X%02X",
                 (uint8_t)md[0], (uint8_t)md[1]);
      } else {
        d.manuf[0] = '\0';
      }
    } else {
      d.manuf[0] = '\0';
    }

    btCount++;
    xSemaphoreGive(btMutex);
  }
};

static BLEScan*    pBLEScan   = nullptr;
static BLEScanCB*  pBLEScanCB = nullptr;

// ═══════════════════════════════════════
//  TASK — BT SCAN (Core 0)
// ═══════════════════════════════════════

static void TaskBtScan(void* pvParam) {
  // Configurar scan
  pBLEScan->clearResults();
  pBLEScan->setAdvertisedDeviceCallbacks(pBLEScanCB, true);
  pBLEScan->setActiveScan(true);   // pede scan responses (nomes completos)
  pBLEScan->setInterval(100);
  pBLEScan->setWindow(99);

  // Scan por 4 segundos (nao-bloqueante para o display)
  pBLEScan->start(4, false);
  pBLEScan->stop();

  btScanDone = true;
  btScanning = false;
  vTaskDelete(nullptr);
}

// ── Inicializar BLE stack (chamado uma vez) ───────────────
static void btInit() {
  if (btInited) return;

  // Criar mutex para proteger btDevices[]
  btMutex = xSemaphoreCreateMutex();

  // BLEDevice::init UMA VEZ (compartilhado com BLE UART)
  if (!BLEDevice::getInitialized()) {
    BLEDevice::init("OVERFLOW");
    Serial.println(F("> BLE: stack inicializado"));
  }

  pBLEScan   = BLEDevice::getScan();
  pBLEScanCB = new BLEScanCB();
  btInited   = true;
}

// ── Iniciar scan nao-bloqueante ───────────────────────────
static void btStartScan() {
  if (btScanning) return;
  if (!btInited) btInit();

  // Resetar dados anteriores
  if (xSemaphoreTake(btMutex, pdMS_TO_TICKS(100)) == pdTRUE) {
    btCount    = 0;
    btIsDemo   = false;
    btScanDone = false;
    xSemaphoreGive(btMutex);
  }

  btScanning = true;
  // Task no Core 0, stack 4KB
  xTaskCreatePinnedToCore(
    TaskBtScan, "BTScan", 4096, nullptr, 1, nullptr, 0
  );
}

// ═══════════════════════════════════════
//  DESENHAR RESULTADOS
// ═══════════════════════════════════════

static void btDrawResults() {
  int startY = CONTENT_Y;
  int lineH  = 20;  // altura por item (nome + addr = 2 linhas)

  tft.fillRect(0, startY, LARGURA, CONTENT_H, COR_FUNDO);

  // Banner de status
  tft.setTextSize(1);
  if (btScanning) {
    tft.setTextColor(COR_NEON_CYAN);
    tft.setCursor(4, startY + 2);
    tft.print("> Escaneando BLE...");
    // Indicador animado
    static int dots = 0;
    dots = (dots + 1) % 4;
    for (int i = 0; i < dots; i++) tft.print(".");
  } else {
    tft.setTextColor(btIsDemo ? COR_NEON_YELLOW : COR_NEON_PURPLE);
    tft.setCursor(4, startY + 2);
    char buf[30];
    snprintf(buf, 30, "%d dispositivos  %s",
             btCount, btIsDemo ? "[DEMO]" : "[REAL]");
    tft.print(buf);
  }
  startY += 13;
  tft.drawFastHLine(0, startY, LARGURA, COR_CINZA_DIM);
  startY += 2;

  if (btScanning) return;

  int adjustedMax = (CONTENT_H - 18) / lineH;

  // Protege leitura com mutex
  if (xSemaphoreTake(btMutex, pdMS_TO_TICKS(10)) != pdTRUE) return;
  int count = btCount;
  int visCount = min(adjustedMax, count - btScroll);

  for (int i = 0; i < visCount; i++) {
    int idx = btScroll + i;
    int y   = startY + i * lineH;
    bool sel = (idx == btSel);

    if (sel) {
      tft.fillRect(0, y, LARGURA, lineH - 1, COR_ITEM_SEL);
      tft.fillRect(0, y, 3, lineH - 1, COR_NEON_PURPLE);
    }

    tft.setTextSize(1);

    // Linha 1: nome (verde se tem nome real, cinza se e MAC)
    tft.setTextColor(sel ? COR_BRANCO :
                    (btDevices[idx].hasName ? COR_NEON_GREEN : COR_CINZA));
    tft.setCursor(8, y + 2);
    tft.print(btDevices[idx].name);

    // Linha 2: MAC + RSSI
    tft.setTextColor(COR_CINZA_DIM);
    tft.setCursor(8, y + 11);
    tft.print(btDevices[idx].addr);

    // RSSI (canto direito, linha 1)
    char rssiStr[8];
    snprintf(rssiStr, 8, "%ddB", btDevices[idx].rssi);
    int rw = strlen(rssiStr) * 6;
    tft.setTextColor(sel ? COR_NEON_PURPLE : COR_CINZA_DIM);
    tft.setCursor(LARGURA - rw - 3, y + 2);
    tft.print(rssiStr);

    // Manufacturer (canto direito, linha 2)
    if (btDevices[idx].manuf[0] != '\0') {
      int mw = strlen(btDevices[idx].manuf) * 6;
      tft.setTextColor(COR_CINZA_DIM);
      tft.setCursor(LARGURA - mw - 3, y + 11);
      tft.print(btDevices[idx].manuf);
    }

    tft.drawFastHLine(4, y + lineH - 1, LARGURA - 8, COR_CINZA_DIM);
  }
  xSemaphoreGive(btMutex);
}

// ═══════════════════════════════════════
//  TELA: BT SCANNER
// ═══════════════════════════════════════

void telaBtScan() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("BT SCAN");
  ui_drawNavFooter();

  // Inicializar BLE se necessario (primeira vez)
  if (!btInited) btInit();

  // Inicia scan nao-bloqueante no Core 0
  btStartScan();
  btDrawResults();
}

void telaBtScanUpdate() {
  // Atualiza enquanto escaneando
  if (btScanning) {
    btDrawResults();
    return;
  }
  // Scan terminou: verifica se encontrou dispositivos
  if (btScanDone) {
    btScanDone = false;
    if (btCount == 0) btLoadDemo();
    btDrawResults();
  }
}

void btScrollNext() {
  if (btCount <= 0 || btScanning) return;
  btSel = (btSel + 1) % btCount;

  int maxVis = (CONTENT_H - 18) / 20;
  if (maxVis < 1) maxVis = 1;
  if (btSel < btScroll)            btScroll = btSel;
  if (btSel >= btScroll + maxVis)  btScroll = btSel - maxVis + 1;

  btDrawResults();
}

#else
// ── Stubs ─────────────────────────────────────────────────
void telaBtScan()        {}
void telaBtScanUpdate()  {}
void btScrollNext()      {}
static void btInit()     {}
#endif  // FEATURE_BT
