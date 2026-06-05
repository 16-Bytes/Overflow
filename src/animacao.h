#pragma once
#include "config.h"
#include "ui.h"

// ══════════════════════════════════════════════════════════
//  animacao.h — Motor de animação de boot do Overflow v0.1
//  Target: TTGO T-Display — ST7789 135×240
//
//  Animação procedural (sem uso extra de flash).
// ══════════════════════════════════════════════════════════

extern OverflowDisplay tft;

#if FEATURE_BOOT_ANIM

// Estado interno
static int           _anim_phase  = 0;
static int           _anim_step_n = 0;
static unsigned long _anim_timer  = 0;
static bool          _anim_done   = false;

// ── Animação de boot procedural (bloqueante) ──────────────
void anim_playBoot(int vezes) {
  tft.fillScreen(COR_FUNDO);
  tft.setTextSize(1);

  int cx = LARGURA / 2;
  int cy = ALTURA / 2;

  // ═══ FASE 1: Caixa decorativa + logo ════════════════════
  int boxW = 160;
  tft.drawFastHLine(cx - boxW/2, cy - 25, boxW, COR_NEON_PINK);
  tft.drawFastHLine(cx - boxW/2, cy + 18, boxW, COR_NEON_PINK);

  // Cantos decorativos
  int cs = 6;
  int bL = cx - boxW/2 - 3;
  int bR = cx + boxW/2 - 3;
  tft.drawFastHLine(bL, cy - 28, cs, COR_NEON_CYAN);
  tft.drawFastVLine(bL, cy - 28, cs, COR_NEON_CYAN);
  tft.drawFastHLine(bR + 3, cy - 28, cs, COR_NEON_CYAN);
  tft.drawFastVLine(bR + cs + 2, cy - 28, cs, COR_NEON_CYAN);
  tft.drawFastHLine(bL, cy + 21, cs, COR_NEON_CYAN);
  tft.drawFastVLine(bL, cy + 16, cs, COR_NEON_CYAN);
  tft.drawFastHLine(bR + 3, cy + 21, cs, COR_NEON_CYAN);
  tft.drawFastVLine(bR + cs + 2, cy + 16, cs, COR_NEON_CYAN);

  // "OVERFLOW" com efeito de digitação
  const char* logoText = OS_NAME;
  tft.setTextSize(3);
  tft.setTextColor(COR_NEON_PINK);
  int tw = strlen(logoText) * 18;  // 6px × 3 = 18px por char
  int tx = cx - tw / 2;
  tft.setCursor(tx, cy - 14);

  for (int i = 0; logoText[i]; i++) {
    tft.print(logoText[i]);
    delay(80);
    if (random(3) == 0) {
      int gy = random(cy - 20, cy + 15);
      tft.drawFastHLine(random(0, LARGURA - 40), gy,
                        random(20, 60), COR_GLITCH_2);
      delay(20);
    }
  }
  delay(200);

  // ═══ FASE 2: Glitch no logo ══════════════════════════════
  for (int g = 0; g < 3; g++) {
    for (int i = 0; i < 4; i++) {
      int gy = random(cy - 20, cy + 20);
      tft.drawFastHLine(0, gy, LARGURA, COR_GLITCH_1);
    }
    delay(40);
    tft.fillRect(0, cy - 25, LARGURA, 45, COR_FUNDO);
    tft.drawFastHLine(cx - boxW/2, cy - 25, boxW, COR_NEON_PINK);
    tft.drawFastHLine(cx - boxW/2, cy + 18, boxW, COR_NEON_PINK);
    tft.setTextSize(3);
    tft.setTextColor(COR_NEON_PINK);
    tft.setCursor(tx, cy - 14);
    tft.print(logoText);
    delay(60);
  }

  // ═══ FASE 3: Versão + subtítulo ══════════════════════════
  tft.setTextSize(1);
  tft.setTextColor(COR_NEON_CYAN);
  const char* verText = OS_VERSION " // CYBERDECK";
  int vw = strlen(verText) * 6;
  tft.setCursor(cx - vw / 2, cy + 25);
  for (int i = 0; verText[i]; i++) {
    tft.print(verText[i]);
    delay(25);
  }
  delay(400);

  // ═══ FASE 4: Barra de loading ════════════════════════════
  int barX = cx - 80;
  int barY = cy + 42;
  int barW = 160;
  int barH = 7;

  tft.drawRect(barX, barY, barW, barH, COR_CINZA_DIM);

  const char* subsystems[] = {
    "> init display...",
    "> init filesystem...",
    "> init input...",
    "> loading modules...",
    "> init network...",
    "> system ready!"
  };
  int nSub = 6;

  for (int i = 0; i < nSub; i++) {
    tft.fillRect(barX, barY + 10, barW, 10, COR_FUNDO);
    tft.setTextSize(1);
    tft.setTextColor(i == nSub - 1 ? COR_NEON_GREEN : COR_CINZA);
    tft.setCursor(barX, barY + 11);
    tft.print(subsystems[i]);

    int fill = ((barW - 2) * (i + 1)) / nSub;
    tft.fillRect(barX + 1, barY + 1, fill, barH - 2, COR_NEON_PINK);

    delay(150 + random(100));
  }
  delay(500);

  // ═══ FASE 5: Transição final ══════════════════════════════
  for (int i = 0; i < 10; i++) {
    int y = random(0, ALTURA);
    tft.drawFastHLine(0, y, LARGURA, random(2) ? COR_GLITCH_1 : COR_GLITCH_2);
  }
  delay(50);

  for (int y = 0; y < ALTURA; y += 4) {
    tft.drawFastHLine(0, y,     LARGURA, COR_FUNDO);
    tft.drawFastHLine(0, y + 1, LARGURA, COR_FUNDO);
    tft.drawFastHLine(0, y + 2, LARGURA, COR_FUNDO);
    tft.drawFastHLine(0, y + 3, LARGURA, COR_FUNDO);
    delay(3);
  }

  tft.fillScreen(COR_FUNDO);
}

void anim_step() {
  // Modo procedural: sem step loop (viewer usa anim_playBoot)
}

void anim_reset() {
  _anim_phase  = 0;
  _anim_step_n = 0;
  _anim_timer  = 0;
  _anim_done   = false;
}

#else
// ── Sem animação de boot ──────────────────────────────────
void anim_playBoot(int vezes) { (void)vezes; }
void anim_step()  {}
void anim_reset() {}
#endif