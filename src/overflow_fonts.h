#pragma once

// ══════════════════════════════════════════════════════════
//  overflow_fonts.h — Fontes cyberpunk + Suporte UTF-8 PT-BR
//
//  SUPORTE A ACENTOS / PT-BR:
//  A fonte padrão Adafruit GFX usa CP437 (Code Page 437).
//  Strings em UTF-8 do código-fonte (ã, ç, é, etc.) são
//  convertidas on-the-fly para CP437 pelo helper abaixo.
//
//  Uso:
//    tft.print(F("texto acentuado"));  // ERRADO — glifo errado
//    tft_print(tft, "texto acentuado"); // CERTO — converte UTF-8→CP437
//
//  Ou use a macro:
//    TFT_PRINT(tft, "Configuração OK!");
//    TFT_PRINTLN(tft, "Pressione qualquer botão...");
//
//  Fontes disponíveis (Adafruit GFX):
//    FONT_DEFAULT  = 8px  (built-in 6×8, suporte CP437 completo)
//    FONT_SMALL    = 6px  (Org_01, pixel art — apenas ASCII)
//    FONT_BODY     = 9px  (FreeMono)
//    FONT_HEADER   = 13px (FreeSansBold)
//    FONT_TITLE    = 18px (FreeMonoBold)
// ══════════════════════════════════════════════════════════

#include <Fonts/Org_01.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeMonoBold9pt7b.h>
#include <Fonts/FreeMono9pt7b.h>

// ── Atalhos de fonte ──────────────────────────────────────
#define FONT_DEFAULT    NULL
#define FONT_SMALL      (&Org_01)
#define FONT_BODY       (&FreeMono9pt7b)
#define FONT_HEADER     (&FreeSansBold9pt7b)
#define FONT_TITLE      (&FreeMonoBold9pt7b)
#define FONT_TERMINAL   (&FreeMono9pt7b)

// ── Helper: resetar para fonte padrão ─────────────────────
#define FONT_RESET(d) do { (d).setFont(FONT_DEFAULT); (d).setTextSize(1); } while(0)
#define FONT_SET(d, f) (d).setFont(f)

// ══════════════════════════════════════════════════════════
//  CONVERSOR UTF-8 → CP437
//
//  Tabela de mapeamento para caracteres PT-BR mais comuns.
//  CP437 inclui os glifos necessários para PT-BR.
//
//  Modo de uso:
//    tft.cp437(true);  // habilitar no setup()
//    tft_print(tft, "São Paulo — Configuração");
// ══════════════════════════════════════════════════════════

// Tabela: UTF-8 codepoint → byte CP437
struct Utf8ToCp437Entry {
  uint16_t  codepoint;  // codepoint Unicode (U+00xx)
  uint8_t   cp437;      // byte correspondente em CP437
};

// CP437: tabela de caracteres acentuados PT-BR
// Referência: https://en.wikipedia.org/wiki/Code_page_437
static const Utf8ToCp437Entry _cp437Table[] PROGMEM = {
  { 0x00E0, 0x85 }, // à
  { 0x00E1, 0xA0 }, // á
  { 0x00E2, 0x83 }, // â
  { 0x00E3, 0xC6 }, // ã (glifo parecido em CP437: Ã=0xC6... ver nota)
  { 0x00E4, 0x84 }, // ä
  { 0x00C0, 0xB7 }, // À
  { 0x00C1, 0xB5 }, // Á
  { 0x00C2, 0xB6 }, // Â
  { 0x00C3, 0xC7 }, // Ã
  { 0x00E7, 0x87 }, // ç
  { 0x00C7, 0x80 }, // Ç
  { 0x00E9, 0x82 }, // é
  { 0x00E8, 0x8A }, // è
  { 0x00EA, 0x88 }, // ê
  { 0x00EB, 0x89 }, // ë
  { 0x00C9, 0x90 }, // É
  { 0x00C8, 0xD4 }, // È
  { 0x00CA, 0xD2 }, // Ê
  { 0x00ED, 0xA1 }, // í
  { 0x00EC, 0x8D }, // ì
  { 0x00EE, 0x8C }, // î
  { 0x00EF, 0x8B }, // ï
  { 0x00CD, 0xD6 }, // Í
  { 0x00F3, 0xA2 }, // ó
  { 0x00F2, 0x95 }, // ò
  { 0x00F4, 0x93 }, // ô
  { 0x00F5, 0xE4 }, // õ
  { 0x00F6, 0x94 }, // ö
  { 0x00D3, 0xE0 }, // Ó
  { 0x00D5, 0xE5 }, // Õ
  { 0x00FA, 0xA3 }, // ú
  { 0x00F9, 0x97 }, // ù
  { 0x00FB, 0x96 }, // û
  { 0x00FC, 0x81 }, // ü
  { 0x00DA, 0xE9 }, // Ú
  { 0x00F1, 0xA4 }, // ñ
  { 0x00D1, 0xA5 }, // Ñ
  { 0x00BF, 0xA8 }, // ¿
  { 0x00A1, 0xAD }, // ¡
  { 0x00B0, 0xF8 }, // °
  { 0x00B5, 0xE6 }, // µ
  { 0x2192, '>' }, // → (substituto ASCII)
  { 0x2190, '<' }, // ←
  { 0,      0   }  // fim da tabela
};

// Converte um codepoint para byte CP437
// Retorna '?' se não encontrar na tabela
static uint8_t _utf8_to_cp437(uint16_t cp) {
  for (int i = 0; pgm_read_word(&_cp437Table[i].codepoint) != 0; i++) {
    if (pgm_read_word(&_cp437Table[i].codepoint) == cp) {
      return pgm_read_byte(&_cp437Table[i].cp437);
    }
  }
  return '?';  // fallback
}

// Imprime uma string UTF-8 no display, convertendo para CP437
// Suporta: ASCII (passthrough) + multibyte UTF-8 (2-byte sequences)
template<typename Display>
static void tft_print(Display& d, const char* utf8str) {
  const uint8_t* p = (const uint8_t*)utf8str;
  while (*p) {
    if (*p < 0x80) {
      // ASCII direto
      d.write(*p++);
    } else if ((*p & 0xE0) == 0xC0) {
      // Sequência UTF-8 de 2 bytes (U+0080 a U+07FF)
      uint16_t cp = (*p & 0x1F) << 6;
      p++;
      if (*p && (*p & 0xC0) == 0x80) {
        cp |= (*p & 0x3F);
        p++;
      }
      d.write(_utf8_to_cp437(cp));
    } else if ((*p & 0xF0) == 0xE0) {
      // Sequência de 3 bytes — raramente PT-BR, pula
      p++;
      if (*p && (*p & 0xC0) == 0x80) p++;
      if (*p && (*p & 0xC0) == 0x80) p++;
      d.write('?');
    } else {
      // Invalido — pula
      p++;
    }
  }
}

// Versão com newline
template<typename Display>
static void tft_println(Display& d, const char* utf8str) {
  tft_print(d, utf8str);
  d.println();
}

// Macros de conveniência
#define TFT_PRINT(d, s)   tft_print((d), (s))
#define TFT_PRINTLN(d, s) tft_println((d), (s))
