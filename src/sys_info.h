#pragma once
#include "config.h"
#include "ui.h"

#if FEATURE_WIFI
  #include <WiFi.h>
#endif

// ══════════════════════════════════════════════════════════
//  sys_info.h — Info do sistema em lista vertical scrollável
//
//  Funciona em qualquer tamanho de tela.
//  Botão scroll para navegar entre os itens.
// ══════════════════════════════════════════════════════════

#define SYS_MAX_ITEMS 10

struct SysItem {
  char label[12];
  char value[28];
  uint16_t cor;
};

static SysItem sysItems[SYS_MAX_ITEMS];
static int     sysCount  = 0;
static int     sysScroll = 0;

// ── Coletar info ──────────────────────────────────────────
static void sysCollectInfo() {
  sysCount = 0;

  // CPU
  snprintf(sysItems[sysCount].label, 12, "CPU");
  snprintf(sysItems[sysCount].value, 28, "%lu MHz | Dual Core",
           (unsigned long)ESP.getCpuFreqMHz());
  sysItems[sysCount].cor = COR_NEON_CYAN;
  sysCount++;

  // HEAP
  unsigned long freeK  = ESP.getFreeHeap() / 1024;
  unsigned long totalK = ESP.getHeapSize() / 1024;
  snprintf(sysItems[sysCount].label, 12, "RAM");
  snprintf(sysItems[sysCount].value, 28, "%luKB / %luKB livres", freeK, totalK);
  sysItems[sysCount].cor = COR_NEON_GREEN;
  sysCount++;

  // FLASH
  snprintf(sysItems[sysCount].label, 12, "FLASH");
  snprintf(sysItems[sysCount].value, 28, "%lu MB | %lu MHz",
           (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)),
           (unsigned long)(ESP.getFlashChipSpeed() / 1000000));
  sysItems[sysCount].cor = COR_NEON_YELLOW;
  sysCount++;

  // UPTIME
  unsigned long s = millis() / 1000;
  snprintf(sysItems[sysCount].label, 12, "UPTIME");
  snprintf(sysItems[sysCount].value, 28, "%02lu:%02lu:%02lu",
           s / 3600, (s / 60) % 60, s % 60);
  sysItems[sysCount].cor = COR_NEON_BLUE;
  sysCount++;

  // FIRMWARE
  snprintf(sysItems[sysCount].label, 12, "FW");
  snprintf(sysItems[sysCount].value, 28, "%s %s", OS_NAME, OS_VERSION);
  sysItems[sysCount].cor = COR_NEON_PINK;
  sysCount++;

  // DISPLAY
  snprintf(sysItems[sysCount].label, 12, "DISPLAY");
  snprintf(sysItems[sysCount].value, 28, "%dx%d ST7789",
           DISPLAY_WIDTH, DISPLAY_HEIGHT);
  sysItems[sysCount].cor = COR_NEON_CYAN;
  sysCount++;

  // WIFI MAC
  #if FEATURE_WIFI
  snprintf(sysItems[sysCount].label, 12, "WIFI MAC");
  WiFi.mode(WIFI_STA);
  String mac = WiFi.macAddress();
  snprintf(sysItems[sysCount].value, 28, "%s", mac.c_str());
  WiFi.mode(WIFI_MODE_NULL);
  sysItems[sysCount].cor = COR_NEON_PINK;
  sysCount++;
  #endif

  // LITTLEFS
  #if FEATURE_LITTLEFS
  snprintf(sysItems[sysCount].label, 12, "STORAGE");
  if (LittleFS.begin(false)) {
    snprintf(sysItems[sysCount].value, 28, "%luKB / %luKB",
             (unsigned long)(LittleFS.usedBytes() / 1024),
             (unsigned long)(LittleFS.totalBytes() / 1024));
  } else {
    snprintf(sysItems[sysCount].value, 28, "N/A");
  }
  sysItems[sysCount].cor = COR_NEON_YELLOW;
  sysCount++;
  #endif
}

// ── Desenhar lista ────────────────────────────────────────
static void sysDrawList() {
  int startY = CONTENT_Y + 2;
  int lineH  = LIST_ITEM_H + 2;
  int maxVis = CONTENT_H / lineH;

  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);

  int visCount = min(maxVis, sysCount - sysScroll);
  for (int i = 0; i < visCount; i++) {
    int idx = sysScroll + i;
    int y   = startY + i * lineH;

    // Label (cor do item)
    tft.setTextSize(1);
    tft.setTextColor(sysItems[idx].cor);
    tft.setCursor(4, y);
    tft.print(sysItems[idx].label);
    tft.print(":");

    // Valor (branco)
    tft.setTextColor(COR_BRANCO);
    int labelW = (strlen(sysItems[idx].label) + 1) * 6 + 6;
    tft.setCursor(labelW + 2, y);
    tft.print(sysItems[idx].value);

    // Separador
    tft.drawFastHLine(4, y + lineH - 2, LARGURA - 8, COR_CINZA_DIM);
  }

  // Indicador de scroll
  tft.setTextSize(1);
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(LARGURA - 30, ALTURA - FOOTER_H - 10);
  char sBuf[8];
  snprintf(sBuf, 8, "%d/%d", sysScroll + 1, sysCount);
  tft.print(sBuf);
}

// ═══════════════════════════════════════
//  TELA: SYSTEM INFO
// ═══════════════════════════════════════

void telaSysInfo() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("SYS INFO");
  ui_drawNavFooter();

  sysScroll = 0;
  sysCollectInfo();
  sysDrawList();
}

static unsigned long _sysLastUpdate = 0;

void telaSysInfoUpdate() {
  if (millis() - _sysLastUpdate < SYSINFO_INTERVAL) return;
  _sysLastUpdate = millis();

  // Atualizar uptime e heap em tempo real
  unsigned long s = millis() / 1000;
  snprintf(sysItems[3].value, 28, "%02lu:%02lu:%02lu",
           s / 3600, (s / 60) % 60, s % 60);

  unsigned long freeK = ESP.getFreeHeap() / 1024;
  unsigned long totalK = ESP.getHeapSize() / 1024;
  snprintf(sysItems[1].value, 28, "%luKB / %luKB livres", freeK, totalK);

  sysDrawList();
}

void sysScrollNext() {
  sysScroll++;
  if (sysScroll >= sysCount) sysScroll = 0;
  sysDrawList();
}
