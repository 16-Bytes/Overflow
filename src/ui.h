#pragma once
#include "config.h"
#include "overflow_fonts.h"
#include "overflow_rtc.h"

// ══════════════════════════════════════════════════════════
//  ui.h — Engine de UI do Overflow v0.1
//  Target: TTGO T-Display — ST7789 IPS 135×240 (landscape)
//
//  Inclui: header, footer, widgets, transições,
//  efeitos visuais cyberpunk e helpers de desenho.
// ══════════════════════════════════════════════════════════

// ═══════════════════════════════════════
//  HEADER E CLOCK
// ═══════════════════════════════════════

static void ui_drawClock(const char* secao = nullptr) {
  #if FEATURE_RTC
  if (rtcIsSynced()) {
    char timeStr[10];
    rtcGetTimeString(timeStr, 10);
    
    // Calcular onde o texto da esquerda termina
    int leftBound = 4 + 12; // "> " (2 chars = 12px)
    leftBound += strlen(OS_NAME) * 6;
    if (secao) {
      leftBound += 6; // "/"
      leftBound += strlen(secao) * 6;
    } else {
      leftBound += 6; // " "
      leftBound += strlen(OS_VERSION) * 6;
    }
    
    // Onde a bateria começa
    int rightBound = LARGURA - 36;
    
    // O centro do espaço vazio restante menos metade do tamanho do relógio (48px / 2 = 24px)
    int clockX = leftBound + (rightBound - leftBound) / 2 - 24;
    
    // Apagar área anterior do relógio para não sobrepor caracteres
    // Um pouco mais largo (54px) para garantir limpeza total
    tft.fillRect(clockX - 2, HEADER_TEXT_Y, 52, 8, COR_FUNDO);
    
    tft.setTextColor(COR_BRANCO);
    tft.setCursor(clockX, HEADER_TEXT_Y);
    tft.print(timeStr);
  }
  #endif
}

static void ui_drawHeader(const char* secao = nullptr) {
  tft.fillRect(0, 0, LARGURA, HEADER_H, COR_FUNDO);
  FONT_RESET(tft);

  tft.setTextColor(COR_NEON_PINK);
  tft.setCursor(4, HEADER_TEXT_Y);
  tft.print("> ");
  tft.print(OS_NAME);

  if (secao) {
    tft.setTextColor(COR_CINZA);
    tft.print("/");
    tft.setTextColor(COR_NEON_PINK);
    tft.print(secao);
  } else {
    tft.setTextColor(COR_CINZA);
    tft.print(" ");
    tft.print(OS_VERSION);
  }

  // Bateria (3 blocos)
  for (int i = 0; i < 3; i++) {
    tft.fillRect(LARGURA - 36 + i * 10, HEADER_TEXT_Y, 7, 7, COR_NEON_GREEN);
  }

  // Relógio via NTP
  #if FEATURE_RTC
  ui_drawClock(secao);
  #endif

  // Separador duplo
  tft.drawFastHLine(0, HEADER_H - 2, LARGURA, COR_NEON_PINK);
  tft.drawFastHLine(0, HEADER_H - 1, LARGURA, COR_NEON_BLUE);
}

// ═══════════════════════════════════════
//  FOOTER
// ═══════════════════════════════════════

static void ui_drawFooter(const char* esq, const char* dir) {
  int fy = ALTURA - FOOTER_H;
  tft.fillRect(0, fy, LARGURA, FOOTER_H, COR_FUNDO);

  tft.drawFastHLine(0, fy,     LARGURA, COR_NEON_BLUE);
  tft.drawFastHLine(0, fy + 1, LARGURA, COR_CINZA_DIM);

  FONT_RESET(tft);
  tft.setTextColor(COR_CINZA);

  int textY = fy + (FOOTER_H - 8) / 2 + 1;

  if (esq && esq[0]) {
    tft.setCursor(4, textY);
    tft.print(esq);
  }
  if (dir && dir[0]) {
    int w = strlen(dir) * 6;
    tft.setCursor(LARGURA - w - 4, textY);
    tft.print(dir);
  }
}

// BTN1 = navegar | BTN2 = ação/voltar (TTGO sempre 2 botões)
static void ui_drawNavFooter() {
  ui_drawFooter("BTN1: SCROLL", "BTN2: VOLTAR");
}

static void ui_drawMenuFooter() {
  ui_drawFooter("BTN1: NAVEGAR", "BTN2: ABRIR");
}

// ═══════════════════════════════════════
//  BARRA DE PROGRESSO
// ═══════════════════════════════════════

static void ui_drawProgressBar(int x, int y, int w, int h,
                                int pct, uint16_t cor) {
  tft.drawRect(x, y, w, h, COR_CINZA_DIM);
  int fill = ((w - 2) * constrain(pct, 0, 100)) / 100;
  if (fill > 0) {
    tft.fillRect(x + 1, y + 1, fill, h - 2, cor);
  }
  int rest = (w - 2) - fill;
  if (rest > 0) {
    tft.fillRect(x + 1 + fill, y + 1, rest, h - 2, COR_FUNDO);
  }
}

// ═══════════════════════════════════════
//  BARRA DE PROGRESSO ANIMADA (neon pulse)
// ═══════════════════════════════════════

static void ui_drawProgressBarAnimated(int x, int y, int w, int h,
                                        int pct, uint16_t cor,
                                        unsigned long t) {
  tft.drawRect(x, y, w, h, COR_CINZA_DIM);
  int fill = ((w - 2) * constrain(pct, 0, 100)) / 100;
  if (fill > 0) {
    tft.fillRect(x + 1, y + 1, fill, h - 2, cor);
    int pulseX = x + 1 + fill - 2;
    if (pulseX > x && ((t / 200) % 2)) {
      tft.drawFastVLine(pulseX, y + 1, h - 2, COR_BRANCO);
    }
  }
}

// ═══════════════════════════════════════
//  PAINEL COM BORDA NEON
// ═══════════════════════════════════════

static void ui_drawPanel(int x, int y, int w, int h,
                          uint16_t cor, const char* titulo) {
  tft.drawRect(x, y, w, h, cor);

  int cs = 4;
  tft.drawFastHLine(x - 1, y - 1, cs, cor);
  tft.drawFastVLine(x - 1, y - 1, cs, cor);
  tft.drawFastHLine(x + w - cs + 1, y - 1, cs, cor);
  tft.drawFastVLine(x + w, y - 1, cs, cor);

  FONT_RESET(tft);
  tft.setTextColor(cor);
  tft.setCursor(x + 4, y + 3);
  tft.print(titulo);
}

// ═══════════════════════════════════════
//  BARRAS DE SINAL
// ═══════════════════════════════════════

static void ui_drawSignalBars(int x, int y, int rssi, uint16_t cor) {
  int bars = 0;
  if      (rssi > -50) bars = 4;
  else if (rssi > -60) bars = 3;
  else if (rssi > -70) bars = 2;
  else if (rssi > -80) bars = 1;

  for (int i = 0; i < 4; i++) {
    int bh = (i + 1) * 3;
    uint16_t c = (i < bars) ? cor : COR_CINZA_DIM;
    tft.fillRect(x + i * 5, y + 12 - bh, 3, bh, c);
  }
}

// ═══════════════════════════════════════
//  LINHA DE HEX DUMP (visual hacker)
// ═══════════════════════════════════════

static void ui_drawHexLine(int y, uint16_t cor) {
  FONT_RESET(tft);
  tft.setTextColor(cor);
  tft.setCursor(10, y);

  char buf[6];
  sprintf(buf, "%04X:", (unsigned int)random(0xFFFF));
  tft.print(buf);
  tft.print(" ");

  for (int i = 0; i < 8; i++) {
    sprintf(buf, "%02X ", (unsigned int)random(0x100));
    tft.print(buf);
  }

  tft.setTextColor(COR_CINZA_DIM);
  tft.print(" |");
  for (int i = 0; i < 8; i++) {
    char c = 33 + random(94);
    tft.print(c);
  }
  tft.print("|");
}

// ═══════════════════════════════════════
//  INDICADOR DE SCROLL
// ═══════════════════════════════════════

static void ui_drawScrollIndicator(bool hasUp, bool hasDown) {
  int x = LARGURA - 8;

  if (hasUp) {
    tft.fillTriangle(x, MENU_Y + 4,
                     x - 4, MENU_Y + 10,
                     x + 4, MENU_Y + 10, COR_CINZA);
  }
  if (hasDown) {
    int by = ALTURA - FOOTER_H - 12;
    tft.fillTriangle(x, by + 6,
                     x - 4, by,
                     x + 4, by, COR_CINZA);
  }
}

// ═══════════════════════════════════════
//  EFEITO DE DIGITAÇÃO (typewriter)
// ═══════════════════════════════════════

static void ui_typeText(int x, int y, const char* text,
                         uint16_t cor, int delayMs = TERMINAL_TYPE_MS) {
  FONT_RESET(tft);
  tft.setTextColor(cor);
  tft.setCursor(x, y);

  for (int i = 0; text[i]; i++) {
    tft.print(text[i]);
    if (delayMs > 0) delay(delayMs);
  }
}

// ═══════════════════════════════════════
//  EFEITO SCAN LINE
// ═══════════════════════════════════════

static void ui_drawScanLines(int startY, int endY, uint16_t cor, int spacing = 4) {
  for (int y = startY; y < endY; y += spacing) {
    for (int x = 0; x < LARGURA; x += 2) {
      tft.drawPixel(x, y, cor);
    }
  }
}

// ═══════════════════════════════════════
//  EFEITO GLITCH (estilo cyberpunk)
// ═══════════════════════════════════════

#if FEATURE_GLITCH_FX

static void ui_drawGlitch() {
  for (int i = 0; i < 6; i++) {
    int gy = random(HEADER_H + 2, ALTURA - FOOTER_H - 2);
    int gx = random(0, LARGURA - 50);
    int gw = random(20, 100);
    int gh = random(1, 3);
    uint16_t gc = random(3) == 0 ? COR_GLITCH_1 :
                  random(2) == 0 ? COR_GLITCH_2 : COR_NEON_PINK;
    tft.fillRect(gx, gy, gw, gh, gc);
  }

  for (int i = 0; i < 2; i++) {
    int by = random(HEADER_H + 10, ALTURA - FOOTER_H - 20);
    int bw = random(30, 80);
    int bh = random(3, 8);
    int offset = random(-15, 15);
    tft.fillRect(max(0, offset), by, bw, bh, COR_GLITCH_2);
  }
}

static void ui_drawGlitchHeavy() {
  for (int i = 0; i < 15; i++) {
    int y = random(0, ALTURA);
    int x = random(0, LARGURA - 60);
    int w = random(30, 120);
    int h = random(1, 4);
    uint16_t c = random(2) ? COR_GLITCH_1 : COR_GLITCH_2;
    tft.fillRect(x, y, w, h, c);
  }
}

#else
static void ui_drawGlitch() {}
static void ui_drawGlitchHeavy() {}
#endif

// ═══════════════════════════════════════
//  TRANSIÇÕES DE TELA
// ═══════════════════════════════════════

static void ui_transition() {
  #if FEATURE_GLITCH_FX
  ui_drawGlitchHeavy();
  delay(40);
  for (int y = 0; y < ALTURA; y += 3) {
    tft.drawFastHLine(0, y,     LARGURA, COR_NEON_PINK);
    tft.drawFastHLine(0, y + 1, LARGURA, COR_NEON_BLUE);
    if (y % 12 == 0) delay(1);
  }
  delay(30);
  #endif
  tft.fillScreen(COR_FUNDO);
}

static void ui_transitionSlide() {
  #if FEATURE_GLITCH_FX
  for (int x = 0; x < LARGURA; x += 8) {
    tft.drawFastVLine(x, 0, ALTURA, COR_NEON_PINK);
    if (x % 24 == 0) delay(1);
  }
  delay(20);
  #endif
  tft.fillScreen(COR_FUNDO);
}

static void ui_transitionScanline() {
  for (int y = 0; y < ALTURA; y += 2) {
    tft.drawFastHLine(0, y, LARGURA, COR_NEON_CYAN);
    delay(1);
    tft.drawFastHLine(0, y, LARGURA, COR_FUNDO);
  }
  tft.fillScreen(COR_FUNDO);
}

static void ui_transitionMatrix() {
  FONT_RESET(tft);
  for (int frame = 0; frame < 8; frame++) {
    for (int col = 0; col < LARGURA; col += 8) {
      if (random(3) == 0) {
        int y = random(0, ALTURA - 8);
        char c = '0' + random(10);
        tft.setTextColor(frame < 4 ? COR_NEON_GREEN : COR_FUNDO);
        tft.setCursor(col, y);
        tft.print(c);
      }
    }
    delay(20);
  }
  tft.fillScreen(COR_FUNDO);
}

// ═══════════════════════════════════════
//  TELA BASE (template para ferramentas)
// ═══════════════════════════════════════

static void ui_drawTelaBase(const char* titulo, const char* sub,
                             uint16_t cor) {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader(titulo);

  FONT_SET(tft, FONT_HEADER);
  tft.setTextColor(cor);
  tft.setCursor(10, 22);
  tft.print(titulo);

  FONT_RESET(tft);
  tft.setTextColor(COR_CINZA);
  tft.setCursor(10, 30);
  tft.print(sub);

  tft.drawFastHLine(10, 40, LARGURA - 20, cor);
  tft.drawFastHLine(10, 41, LARGURA - 20, COR_CINZA_DIM);

  ui_drawNavFooter();
}

// ═══════════════════════════════════════
//  TOGGLE SWITCH
// ═══════════════════════════════════════

static void ui_drawToggle(int x, int y, bool on, uint16_t corOn = COR_NEON_GREEN) {
  uint16_t bg   = on ? corOn : COR_CINZA_DIM;
  uint16_t knob = COR_BRANCO;

  tft.fillRect(x, y, 24, 12, bg);
  tft.drawRect(x, y, 24, 12, on ? corOn : COR_CINZA);

  int kx = on ? x + 13 : x + 1;
  tft.fillRect(kx, y + 1, 10, 10, knob);
}

// ═══════════════════════════════════════
//  STATUS BADGE
// ═══════════════════════════════════════

static void ui_drawBadge(int x, int y, const char* text,
                          uint16_t cor, uint16_t bg = COR_FUNDO) {
  int w = strlen(text) * 6 + 6;
  tft.fillRect(x, y, w, 10, bg);
  tft.drawRect(x, y, w, 10, cor);
  FONT_RESET(tft);
  tft.setTextColor(cor);
  tft.setCursor(x + 3, y + 1);
  tft.print(text);
}
