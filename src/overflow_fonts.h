#pragma once

// ══════════════════════════════════════════════════════════
//  overflow_fonts.h — Fontes cyberpunk do Overflow
//
//  Usa fontes incluídas na Adafruit GFX Library.
//  Para mudar a fonte, altere o #define correspondente.
//
//  Guia de tamanho (altura aprox. em pixels):
//    FONT_DEFAULT  = 8px  (built-in 6×8, sem setFont)
//    FONT_SMALL    = 6px  (Org_01, pixel art)
//    FONT_BODY     = 9px  (FreeMono, monospace)
//    FONT_HEADER   = 13px (FreeSansBold, títulos)
//    FONT_TITLE    = 18px (FreeMonoBold, grande)
//
//  Dica: ao trocar de fonte customizada para default,
//  chame tft.setFont(NULL) ou tft.setFont(FONT_DEFAULT).
// ══════════════════════════════════════════════════════════

// Fontes incluídas na Adafruit GFX
#include <Fonts/Org_01.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMono9pt7b.h>

// ── Atalhos de fonte ──────────────────────────────────────
//    NULL = fonte built-in 6×8 (compacta, rápida)
#define FONT_DEFAULT    NULL
#define FONT_SMALL      (&Org_01)
#define FONT_BODY       (&FreeMono9pt7b)
#define FONT_HEADER     (&FreeSansBold9pt7b)
#define FONT_TITLE      (&FreeMonoBold9pt7b)
#define FONT_TERMINAL   (&FreeMono9pt7b)

// ── Helper: resetar para fonte padrão ─────────────────────
//    Uso: FONT_RESET(tft);
#define FONT_RESET(d) do { (d).setFont(FONT_DEFAULT); (d).setTextSize(1); } while(0)

// ── Helper: aplicar fonte customizada ─────────────────────
//    Uso: FONT_SET(tft, FONT_HEADER);
#define FONT_SET(d, f) (d).setFont(f)
