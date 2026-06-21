#pragma once
#include "setup.h"

// ══════════════════════════════════════════════════════════
//  config.h — Cores, layout e tipos do Overflow v0.1
//  Target: TTGO T-Display — ST7789 IPS 135×240
// ══════════════════════════════════════════════════════════

// ── Driver de display — ST7789 (TTGO T-Display) ───────────
#include "SPI.h"
#include "Adafruit_GFX.h"
#include "Adafruit_ST7789.h"

typedef Adafruit_ST7789 OverflowDisplay;
extern OverflowDisplay tft;

// ── Aliases de conveniência ───────────────────────────────
#define LARGURA   DISPLAY_WIDTH
#define ALTURA    DISPLAY_HEIGHT

// ══════════════════════════════════════════════════════════
//  CORES RGB565 — Paleta Overflow
//  Conversor: r>>3, g>>2, b>>3 → (r<<11)|(g<<5)|b
// ══════════════════════════════════════════════════════════

#define COR_FUNDO             0x0000    // preto-abismo
#define COR_NEON_PINK         0xE89E    // #EF13F2 — rosa neon
#define COR_NEON_BLUE         0x009E    // #0511F2 — azul neon
#define COR_NEON_GREEN        0x07CB    // #05F258 — verde neon
#define COR_NEON_YELLOW       0xF701    // #F2E30F — amarelo neon
#define COR_NEON_PURPLE       0xA01F    // #A000FF — roxo neon
#define COR_NEON_CYAN         0x07FF    // #00FFFF — ciano neon
#define COR_OVERFLOW_PURPLE   0x9B5F    // #9B59BF — roxo principal
#define COR_BRANCO            0xFFFF    // branco puro
#define COR_CINZA             0x4208    // texto secundário
#define COR_CINZA_DIM         0x2104    // separadores / inativo
#define COR_ITEM_SEL          0x1082    // fundo do item selecionado
#define COR_DANGER            0xF800    // vermelho (alertas)
#define COR_GLITCH_1          0xF81F    // magenta (efeito glitch)
#define COR_GLITCH_2          0x07FF    // ciano   (efeito glitch)
#define COR_TERMINAL_BG       0x0841    // fundo do terminal
#define COR_TERMINAL_TXT      0x07CB    // texto do terminal (verde)

// ══════════════════════════════════════════════════════════
//  LAYOUT — Fixo para TTGO T-Display 135×240 (landscape)
//  LARGURA = 240px  |  ALTURA = 135px
// ══════════════════════════════════════════════════════════

#define HEADER_H          16    // altura do header
#define FOOTER_H          14    // altura do footer

#define MENU_Y            HEADER_H
#define MENU_H            (ALTURA - HEADER_H - FOOTER_H)

#define ITEM_H            24    // altura de cada item do menu (compacto 135px)
#define MAX_VISIBLE       (MENU_H / ITEM_H)
#define MAX_MENU_ITEMS    12

// ── Conteúdo de sub-telas ─────────────────────────────────
#define CONTENT_Y         32    // compacto para TTGO 135px
#define CONTENT_H         (ALTURA - FOOTER_H - CONTENT_Y)
#define LIST_ITEM_H       16

// ── Posição da bateria (relativo à borda direita) ─────────
#define BAT_X             (LARGURA - 38)

// ── Posição Y do texto no header ─────────────────────────
#define HEADER_TEXT_Y     4

// ══════════════════════════════════════════════════════════
//  IDs DE TELA
// ══════════════════════════════════════════════════════════

enum TelaID {
  TELA_MENU = 0,
  TELA_WIFI_SCAN,
  // TELA_WIFI_MON removido — era captura simulada falsa
  TELA_WIFI_HACK,
  TELA_REPEATER,    // Repetidor STA→AP
  TELA_BT_SCAN,
  TELA_SYS_INFO,
  TELA_FILES,
  TELA_ANIM,
  TELA_CONFIG,
  TELA_TERMINAL,
  TELA_SUSPEND,
  TELA_COUNT
};

// ══════════════════════════════════════════════════════════
//  IDs DE ÍCONE
// ══════════════════════════════════════════════════════════

enum IconeID {
  ICONE_WIFI = 0,
  ICONE_RADAR,
  ICONE_BT,
  ICONE_CHIP,
  ICONE_FOLDER,
  ICONE_PLAY,
  ICONE_GEAR,
  ICONE_TERMINAL,
  ICONE_POWER,
  ICONE_REPEATER,   // antena AP
  ICONE_COUNT
};

// ══════════════════════════════════════════════════════════
//  EVENTOS DE INPUT
// ══════════════════════════════════════════════════════════

enum InputEvent : uint8_t {
  EVT_NONE = 0,
  EVT_BTN1_SHORT,
  EVT_BTN1_LONG,
  EVT_BTN2_SHORT,
  EVT_BTN2_LONG
};

// ══════════════════════════════════════════════════════════
//  ESTRUTURA DE ITEM DO MENU
// ══════════════════════════════════════════════════════════

struct MenuItem {
  const char* titulo;
  const char* sub;
  uint16_t    cor;
  uint8_t     icone;
  uint8_t     tela;
};

// ══════════════════════════════════════════════════════════
//  FLAGS DE RUNTIME
// ══════════════════════════════════════════════════════════

struct RuntimeFlags {
  bool wifiEnabled;
  bool btEnabled;
  bool glitchEnabled;
  bool soundEnabled;
};

extern RuntimeFlags rtFlags;