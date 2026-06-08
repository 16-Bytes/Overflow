#pragma once
#include "config.h"
#include "ui.h"

// ══════════════════════════════════════════════════════════
//  menu.h — Menu principal dinâmico do Overflow v0.1
//
//  Itens construídos em runtime baseado nas FEATURE_* flags.
//  Suporta scroll, animações de ícone e novos itens.
// ══════════════════════════════════════════════════════════

// ── Menu items (populado por buildMenu) ───────────────────
static MenuItem itens[MAX_MENU_ITEMS];
static int      nItens = 0;

// ═══════════════════════════════════════
//  CONSTRUÇÃO DINÂMICA DO MENU
// ═══════════════════════════════════════

void buildMenu() {
  nItens = 0;

  #if FEATURE_WIFI
  itens[nItens++] = { "WIFI SCAN",  "varredura de redes",     COR_NEON_GREEN,  ICONE_WIFI,   TELA_WIFI_SCAN };
  itens[nItens++] = { "WIFI MON",   "monitor de pacotes",     COR_NEON_BLUE,   ICONE_RADAR,  TELA_WIFI_MON  };
  itens[nItens++] = { "OFFENSIVE",  "ataques 802.11",         COR_DANGER,      ICONE_RADAR,  TELA_WIFI_HACK };
  #endif

  #if FEATURE_BT
  itens[nItens++] = { "BT SCAN",    "scanner bluetooth",      COR_NEON_PURPLE, ICONE_BT,     TELA_BT_SCAN   };
  #endif

  itens[nItens++] =   { "SIST INFO",  "info do sistema",        COR_NEON_CYAN,   ICONE_CHIP,   TELA_SYS_INFO  };

  #if FEATURE_LITTLEFS || FEATURE_SD
  itens[nItens++] = { "ARQUIVOS",   "explorador de arquivos", COR_NEON_YELLOW, ICONE_FOLDER, TELA_FILES     };
  #endif

  #if FEATURE_TERMINAL
  itens[nItens++] = { "TERMINAL",   "console de comandos",    COR_TERMINAL_TXT, ICONE_TERMINAL, TELA_TERMINAL };
  #endif



  itens[nItens++] =   { "CONFIG",     "config do sistema",      COR_NEON_YELLOW, ICONE_GEAR,   TELA_CONFIG    };

  // ── Suspender (sempre o último item) ────────────────────
  itens[nItens++] =   { "SUSPENDER",  "modo de baixo consumo",  COR_DANGER,      ICONE_POWER,  TELA_SUSPEND   };
}

// ═══════════════════════════════════════
//  ÍCONES (primitivas geométricas)
// ═══════════════════════════════════════

static void icon_wifi(int cx, int cy, uint16_t c) {
  tft.fillRect(cx - 10, cy + 5, 4, 8,  c);
  tft.fillRect(cx - 4,  cy - 1, 4, 14, c);
  tft.fillRect(cx + 2,  cy - 8, 4, 21, c);
  tft.fillCircle(cx + 10, cy - 10, 2, c);
}

static void icon_radar(int cx, int cy, uint16_t c) {
  tft.drawCircle(cx, cy, 13, c);
  tft.drawCircle(cx, cy,  8, c);
  tft.fillCircle(cx, cy,  2, c);
  tft.drawLine(cx, cy, cx + 10, cy - 9, c);
}

static void icon_bt(int cx, int cy, uint16_t c) {
  tft.drawLine(cx, cy - 11, cx, cy + 11, c);
  tft.drawLine(cx, cy - 11, cx + 7, cy - 4, c);
  tft.drawLine(cx + 7, cy - 4, cx - 5, cy + 5, c);
  tft.drawLine(cx, cy + 11, cx + 7, cy + 4, c);
  tft.drawLine(cx + 7, cy + 4, cx - 5, cy - 5, c);
}

static void icon_chip(int cx, int cy, uint16_t c) {
  tft.drawRect(cx - 7, cy - 7, 14, 14, c);
  for (int i = -4; i <= 4; i += 4) {
    tft.drawFastHLine(cx - 12, cy + i, 5, c);
    tft.drawFastHLine(cx +  7, cy + i, 5, c);
    tft.drawFastVLine(cx + i, cy - 12, 5, c);
    tft.drawFastVLine(cx + i, cy +  7, 5, c);
  }
}

static void icon_folder(int cx, int cy, uint16_t c) {
  tft.drawRect(cx - 11, cy - 5, 22, 16, c);
  tft.fillRect(cx - 11, cy - 9, 10, 5, c);
}

static void icon_play(int cx, int cy, uint16_t c) {
  tft.fillTriangle(cx - 8, cy - 10,
                   cx - 8, cy + 10,
                   cx + 10, cy, c);
}

static void icon_gear(int cx, int cy, uint16_t c) {
  tft.drawCircle(cx, cy, 10, c);
  tft.fillCircle(cx, cy,  4, c);
  tft.fillRect(cx - 2, cy - 14, 4, 6, c);
  tft.fillRect(cx - 2, cy +  8, 4, 6, c);
  tft.fillRect(cx - 14, cy - 2, 6, 4, c);
  tft.fillRect(cx +  8, cy - 2, 6, 4, c);
}

// ── Ícone Terminal (>_) ───────────────────────────────────
static void icon_terminal(int cx, int cy, uint16_t c) {
  // Contorno do monitor
  tft.drawRect(cx - 12, cy - 9, 24, 16, c);
  // Barra inferior
  tft.drawFastHLine(cx - 6, cy + 9, 12, c);
  // Prompt ">_"
  tft.setTextSize(1);
  tft.setTextColor(c);
  tft.setCursor(cx - 8, cy - 5);
  tft.print(">_");
}

// ── Ícone Power (círculo com linha) ───────────────────────
static void icon_power(int cx, int cy, uint16_t c) {
  // Arco (círculo sem a parte de cima)
  tft.drawCircle(cx, cy + 1, 11, c);
  // "Cortar" a parte de cima com fundo
  tft.fillRect(cx - 3, cy - 12, 6, 8, COR_FUNDO);
  // Linha vertical (botão power)
  tft.fillRect(cx - 1, cy - 11, 2, 14, c);
}

static void drawIcone(int tipo, int cx, int cy, uint16_t cor) {
  switch (tipo) {
    case ICONE_WIFI:     icon_wifi    (cx, cy, cor); break;
    case ICONE_RADAR:    icon_radar   (cx, cy, cor); break;
    case ICONE_BT:       icon_bt      (cx, cy, cor); break;
    case ICONE_CHIP:     icon_chip    (cx, cy, cor); break;
    case ICONE_FOLDER:   icon_folder  (cx, cy, cor); break;
    case ICONE_PLAY:     icon_play    (cx, cy, cor); break;
    case ICONE_GEAR:     icon_gear    (cx, cy, cor); break;
    case ICONE_TERMINAL: icon_terminal(cx, cy, cor); break;
    case ICONE_POWER:    icon_power   (cx, cy, cor); break;
  }
}

// ═══════════════════════════════════════
//  ITEM DO MENU (com glow no selecionado)
// ═══════════════════════════════════════

static void desenharItem(int visIdx, int dataIdx, bool sel) {
  int      iy     = MENU_Y + visIdx * ITEM_H;
  int      cy     = iy + ITEM_H / 2;
  uint16_t acento = itens[dataIdx].cor;

  // Fundo
  tft.fillRect(0, iy, LARGURA - 12, ITEM_H,
               sel ? COR_ITEM_SEL : COR_FUNDO);

  // Barra lateral de acento (mais grossa quando selecionado)
  if (sel) {
    tft.fillRect(0, iy, 4, ITEM_H, acento);
    // Glow effect: barra semi-transparente
    tft.fillRect(4, iy, 2, ITEM_H, COR_ITEM_SEL);
  } else {
    tft.drawFastVLine(0, iy, ITEM_H, COR_CINZA_DIM);
  }

  // Separador inferior
  tft.drawFastHLine(4, iy + ITEM_H - 1, LARGURA - 16, COR_CINZA_DIM);

  // Ícone (com brilho extra quando selecionado)
  // Ícone compacto — escala menor, posição mais próxima
  drawIcone(itens[dataIdx].icone, 18, cy,
            sel ? acento : COR_CINZA_DIM);

  // Título
  // Layout compacto para TTGO (135px) — apenas título
  tft.setTextSize(1);
  tft.setTextColor(sel ? COR_BRANCO : COR_CINZA);
  tft.setCursor(36, iy + 8);
  tft.print(itens[dataIdx].titulo);

  // Seta direita → (só no selecionado)
  if (sel) {
    int ax = LARGURA - 16;
    tft.fillTriangle(ax, cy - 3, ax, cy + 3, ax + 5, cy, acento);
  }
}

// ═══════════════════════════════════════
//  MENU COMPLETO (com scroll)
// ═══════════════════════════════════════

void desenharMenu(int sel, int scroll) {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader(nullptr);

  int visCount = min((int)MAX_VISIBLE, nItens - scroll);
  for (int v = 0; v < visCount; v++) {
    int dataIdx = scroll + v;
    desenharItem(v, dataIdx, dataIdx == sel);
  }

  // Indicadores de scroll
  ui_drawScrollIndicator(scroll > 0,
                         scroll + (int)MAX_VISIBLE < nItens);

  // Footer
  ui_drawMenuFooter();
}