#pragma once
#include "config.h"
#include "ui.h"

// ══════════════════════════════════════════════════════════
//  menu.h — Menu principal dinâmico do Overflow v0.1
//
//  Ícones: primitivas geométricas otimizadas (16×16 area)
//  Menu dinâmico baseado em FEATURE_* flags
// ══════════════════════════════════════════════════════════

static MenuItem itens[MAX_MENU_ITEMS];
static int      nItens = 0;

// ═══════════════════════════════════════
//  CONSTRUÇÃO DO MENU
// ═══════════════════════════════════════

void buildMenu() {
  nItens = 0;

  #if FEATURE_WIFI
  itens[nItens++] = { "WIFI SCAN",  "varredura de redes",     COR_NEON_GREEN,   ICONE_WIFI,     TELA_WIFI_SCAN };
  itens[nItens++] = { "OFFENSIVE",  "ataques 802.11",         COR_DANGER,       ICONE_RADAR,    TELA_WIFI_HACK };
  #endif

  #ifdef FEATURE_REPEATER
  itens[nItens++] = { "REPEATER",   "repetidor STA/AP",       COR_NEON_CYAN,    ICONE_REPEATER, TELA_REPEATER  };
  #endif

  #if FEATURE_BT
  itens[nItens++] = { "BT SCAN",    "scanner bluetooth",      COR_NEON_PURPLE,  ICONE_BT,       TELA_BT_SCAN   };
  #endif

  itens[nItens++] =   { "SIST INFO", "info do sistema",        COR_NEON_CYAN,    ICONE_CHIP,     TELA_SYS_INFO  };

  #if FEATURE_LITTLEFS || FEATURE_SD || FEATURE_SPIFFS
  itens[nItens++] = { "ARQUIVOS",   "explorador de arquivos", COR_NEON_YELLOW,  ICONE_FOLDER,   TELA_FILES     };
  #endif

  #if FEATURE_TERMINAL
  itens[nItens++] = { "TERMINAL",   "console de comandos",    COR_TERMINAL_TXT, ICONE_TERMINAL, TELA_TERMINAL  };
  #endif

  itens[nItens++] =   { "CONFIG",    "configuracoes",          COR_NEON_YELLOW,  ICONE_GEAR,     TELA_CONFIG    };
  itens[nItens++] =   { "SUSPENDER", "modo de baixo consumo",  COR_DANGER,       ICONE_POWER,    TELA_SUSPEND   };
}

// ═══════════════════════════════════════
//  ÍCONES — Primitivas geométricas 16×16
//  Desenhados em torno de (cx, cy) = centro
// ═══════════════════════════════════════

static void icon_wifi(int cx, int cy, uint16_t c) {
  // Tres semicirculos inferiores (arco grande, medio, pequeno)
  // Desenhados como segmentos de linha aproximando arcos
  cy -= 2;  // centro ligeiramente acima para acomodar os arcos abaixo

  // Arco externo (raio ~9)
  int r = 9;
  tft.drawLine(cx - r,  cy,     cx - 7,  cy - 6, c);
  tft.drawLine(cx - 7,  cy - 6, cx,      cy - 9, c);
  tft.drawLine(cx,      cy - 9, cx + 7,  cy - 6, c);
  tft.drawLine(cx + 7,  cy - 6, cx + r,  cy,     c);

  // Arco medio (raio ~6)
  r = 6;
  tft.drawLine(cx - r,  cy,     cx - 4,  cy - 4, c);
  tft.drawLine(cx - 4,  cy - 4, cx,      cy - 6, c);
  tft.drawLine(cx,      cy - 6, cx + 4,  cy - 4, c);
  tft.drawLine(cx + 4,  cy - 4, cx + r,  cy,     c);

  // Arco interno (raio ~3)
  r = 3;
  tft.drawLine(cx - r,  cy,     cx - 2,  cy - 2, c);
  tft.drawLine(cx - 2,  cy - 2, cx,      cy - 3, c);
  tft.drawLine(cx,      cy - 3, cx + 2,  cy - 2, c);
  tft.drawLine(cx + 2,  cy - 2, cx + r,  cy,     c);

  // Ponto central
  tft.fillCircle(cx, cy + 3, 1, c);
}

static void icon_radar(int cx, int cy, uint16_t c) {
  tft.drawCircle(cx, cy, 8, c);
  tft.drawCircle(cx, cy, 4, c);
  tft.fillCircle(cx, cy, 1, c);
  tft.drawLine(cx, cy, cx + 6, cy - 5, c);
}

static void icon_bt(int cx, int cy, uint16_t c) {
  // Símbolo Bluetooth: linha vertical + dois triângulos
  tft.drawLine(cx, cy - 8, cx, cy + 8, c);
  tft.drawLine(cx, cy - 8, cx + 5, cy - 3, c);
  tft.drawLine(cx + 5, cy - 3, cx - 4, cy + 3, c);
  tft.drawLine(cx, cy + 8, cx + 5, cy + 3, c);
  tft.drawLine(cx + 5, cy + 3, cx - 4, cy - 3, c);
}

static void icon_chip(int cx, int cy, uint16_t c) {
  tft.drawRect(cx - 5, cy - 5, 10, 10, c);
  tft.fillRect(cx - 2, cy - 2, 4, 4, c);
  // Pinos
  for (int i = -3; i <= 3; i += 3) {
    tft.drawFastHLine(cx - 9, cy + i, 4, c);
    tft.drawFastHLine(cx + 5, cy + i, 4, c);
    tft.drawFastVLine(cx + i, cy - 9, 4, c);
    tft.drawFastVLine(cx + i, cy + 5, 4, c);
  }
}

static void icon_folder(int cx, int cy, uint16_t c) {
  tft.drawRect(cx - 8, cy - 3, 16, 10, c);
  tft.fillRect(cx - 8, cy - 7, 7, 5, c);
  tft.drawLine(cx - 1, cy - 7, cx + 1, cy - 3, c);
}

static void icon_gear(int cx, int cy, uint16_t c) {
  tft.drawCircle(cx, cy, 5, c);
  tft.fillCircle(cx, cy, 2, c);
  // 4 dentes cardinais
  tft.fillRect(cx - 1, cy - 9, 2, 4, c);
  tft.fillRect(cx - 1, cy + 5, 2, 4, c);
  tft.fillRect(cx - 9, cy - 1, 4, 2, c);
  tft.fillRect(cx + 5, cy - 1, 4, 2, c);
  // 4 dentes diagonais (menores)
  tft.drawLine(cx + 4, cy - 4, cx + 6, cy - 6, c);
  tft.drawLine(cx - 4, cy - 4, cx - 6, cy - 6, c);
  tft.drawLine(cx + 4, cy + 4, cx + 6, cy + 6, c);
  tft.drawLine(cx - 4, cy + 4, cx - 6, cy + 6, c);
}

static void icon_terminal(int cx, int cy, uint16_t c) {
  tft.drawRect(cx - 9, cy - 7, 18, 12, c);
  tft.setTextSize(1);
  tft.setTextColor(c);
  tft.setCursor(cx - 7, cy - 4);
  tft.print(">_");
}

static void icon_power(int cx, int cy, uint16_t c) {
  // Círculo aberto no topo
  tft.drawCircle(cx, cy + 2, 7, c);
  tft.fillRect(cx - 3, cy - 7, 6, 5, COR_FUNDO);  // abre o topo
  // Linha vertical
  tft.fillRect(cx - 1, cy - 6, 2, 9, c);
}

static void icon_repeater(int cx, int cy, uint16_t c) {
  // Antena central
  tft.drawFastVLine(cx, cy - 8, 14, c);
  tft.drawFastHLine(cx - 6, cy + 5, 12, c);
  // Ondas saindo
  tft.drawLine(cx, cy - 8, cx - 4, cy - 4, c);
  tft.drawLine(cx, cy - 8, cx + 4, cy - 4, c);
  // Seta de retransmissão
  tft.drawLine(cx - 6, cy + 2, cx - 6, cy + 8, c);
  tft.drawLine(cx + 6, cy + 2, cx + 6, cy + 8, c);
}

static void drawIcone(int tipo, int cx, int cy, uint16_t cor) {
  switch (tipo) {
    case ICONE_WIFI:     icon_wifi    (cx, cy, cor); break;
    case ICONE_RADAR:    icon_radar   (cx, cy, cor); break;
    case ICONE_BT:       icon_bt      (cx, cy, cor); break;
    case ICONE_CHIP:     icon_chip    (cx, cy, cor); break;
    case ICONE_FOLDER:   icon_folder  (cx, cy, cor); break;
    case ICONE_PLAY:     icon_gear    (cx, cy, cor); break;  // fallback
    case ICONE_GEAR:     icon_gear    (cx, cy, cor); break;
    case ICONE_TERMINAL: icon_terminal(cx, cy, cor); break;
    case ICONE_POWER:    icon_power   (cx, cy, cor); break;
    case ICONE_REPEATER: icon_repeater(cx, cy, cor); break;
  }
}

// ═══════════════════════════════════════
//  ITEM DO MENU
// ═══════════════════════════════════════

static void desenharItem(int visIdx, int dataIdx, bool sel) {
  int      iy     = MENU_Y + visIdx * ITEM_H;
  int      cy     = iy + ITEM_H / 2;
  uint16_t acento = itens[dataIdx].cor;

  // Limpar área do item
  tft.fillRect(0, iy, LARGURA, ITEM_H, sel ? COR_ITEM_SEL : COR_FUNDO);

  // Barra lateral de acento
  if (sel) {
    tft.fillRect(0, iy, 4, ITEM_H, acento);
  } else {
    tft.drawFastVLine(0, iy, ITEM_H, COR_CINZA_DIM);
  }

  // Separador inferior
  tft.drawFastHLine(4, iy + ITEM_H - 1, LARGURA - 16, COR_CINZA_DIM);

  // Ícone (centralizado verticalmente na área 0-28)
  drawIcone(itens[dataIdx].icone, 16, cy, sel ? acento : COR_CINZA_DIM);

  // Título
  tft.setTextSize(1);
  tft.setTextColor(sel ? COR_BRANCO : COR_CINZA);
  tft.setCursor(32, iy + 8);
  tft.print(itens[dataIdx].titulo);

  // Sub (só quando selecionado e há espaço)
  if (sel) {
    tft.setTextColor(COR_CINZA_DIM);
    tft.setCursor(32, iy + 16);
    tft.print(itens[dataIdx].sub);
  }

  // Seta →
  if (sel) {
    int ax = LARGURA - 14;
    tft.fillTriangle(ax, cy - 3, ax, cy + 3, ax + 5, cy, acento);
  }
}

// ═══════════════════════════════════════
//  MENU COMPLETO
// ═══════════════════════════════════════

void desenharMenu(int sel, int scroll) {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader(nullptr);

  int visCount = min((int)MAX_VISIBLE, nItens - scroll);
  for (int v = 0; v < visCount; v++) {
    desenharItem(v, scroll + v, (scroll + v) == sel);
  }

  ui_drawScrollIndicator(scroll > 0, scroll + (int)MAX_VISIBLE < nItens);
  ui_drawMenuFooter();
}