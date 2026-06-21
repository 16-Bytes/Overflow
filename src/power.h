#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  power.h — Gerenciador de energia do Overflow v0.1
//  Target: TTGO T-Display (ST7789 + backlight GPIO 4)
//
//  Funções:
//    powerSuspend()        — entra em deep sleep
//    powerInitBacklight()  — configura PWM do backlight
//    powerSetBrightness()  — ajusta brilho (0-255)
//    powerWasSleeping()    — verifica wake-up de deep sleep
//
//  Wake-up: qualquer botão (GPIO 35 ou GPIO 0)
// ══════════════════════════════════════════════════════════

#include <esp_sleep.h>

// ── Tela de suspensão ─────────────────────────────────────
static void powerDrawSuspendScreen() {
  tft.fillScreen(COR_FUNDO);

  // Efeito de "desligando"
  for (int y = 0; y < ALTURA; y += 4) {
    tft.drawFastHLine(0, y, LARGURA, COR_NEON_PINK);
    delay(5);
    tft.drawFastHLine(0, y, LARGURA, COR_FUNDO);
  }

  tft.fillScreen(COR_FUNDO);

  // Linhas decorativas convergindo
  for (int i = 0; i < 5; i++) {
    int w = LARGURA - i * 40;
    if (w < 20) w = 20;
    int x = (LARGURA - w) / 2;
    tft.drawFastHLine(x, ALTURA/2 - 28 + i*3, w, COR_CINZA_DIM);
    tft.drawFastHLine(x, ALTURA/2 + 12 + i*3, w, COR_CINZA_DIM);
  }

  // "SUSPENDER" — centralizado
  tft.setTextSize(2);
  tft.setTextColor(COR_NEON_PINK);
  const char* titulo = "SUSPENDER";
  int tw = strlen(titulo) * 12;  // textSize(2) = 12px por char
  tft.setCursor((LARGURA - tw) / 2, ALTURA/2 - 14);
  tft.print(titulo);

  // Subtítulo — centralizado, com suporte UTF-8 via TFT_PRINT
  tft.setTextSize(1);
  tft.setTextColor(COR_CINZA);
  const char* sub = "pressione qualquer bot\xC3\xA3o...";  // botão UTF-8
  // Calcula largura em chars ASCII (botão = 5 chars visíveis)
  int sw = 27 * 6;  // 27 chars visíveis × 6px
  tft.setCursor((LARGURA - sw) / 2, ALTURA/2 + 6);
  TFT_PRINT(tft, "pressione qualquer bot\xC3\xA3o...");

  delay(1500);

  // Fade-out horizontal
  for (int i = 0; i < ALTURA / 2; i += 2) {
    tft.drawFastHLine(0, i,              LARGURA, COR_FUNDO);
    tft.drawFastHLine(0, ALTURA - 1 - i, LARGURA, COR_FUNDO);
    delay(3);
  }

  tft.fillScreen(COR_FUNDO);
}

// ── Configurar wake-up sources ────────────────────────────
static void powerConfigWake() {
  // ext0: acorda com LOW no botão principal (GPIO 35)
  esp_sleep_enable_ext0_wakeup((gpio_num_t)SLEEP_WAKE_PIN, 0);
}

// ── Entrar em deep sleep ──────────────────────────────────
static void powerSuspend() {
  Serial.println("> Entrando em deep sleep...");

  powerDrawSuspendScreen();

  // Apagar backlight
  digitalWrite(PIN_TFT_BL, LOW);

  // Desligar WiFi e BT
  #if FEATURE_WIFI
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  #endif

  powerConfigWake();

  // Configurar periféricos para sleep
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH,   ESP_PD_OPTION_ON);
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_SLOW_MEM, ESP_PD_OPTION_OFF);
  esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_FAST_MEM, ESP_PD_OPTION_OFF);

  Serial.println("> Boa noite!");
  Serial.flush();

  esp_deep_sleep_start();
}

// ── Verificar se acordou de deep sleep ────────────────────
static bool powerWasSleeping() {
  esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
  return (cause == ESP_SLEEP_WAKEUP_EXT0 ||
          cause == ESP_SLEEP_WAKEUP_EXT1 ||
          cause == ESP_SLEEP_WAKEUP_TIMER);
}

// ── Backlight PWM (GPIO 4) ────────────────────────────────
static void powerSetBrightness(uint8_t level) {
  ledcWrite(0, level);
}

static void powerInitBacklight() {
  ledcSetup(0, 5000, 8);          // canal 0, 5kHz, 8-bit
  ledcAttachPin(PIN_TFT_BL, 0);
  ledcWrite(0, DISPLAY_BRIGHTNESS);
}

// ══════════════════════════════════════════════════════════
//  GESTÃO DE INATIVIDADE
//  30s → reduz brilho (BRIGHTNESS_DIM)
//  60s → deep sleep automático
// ══════════════════════════════════════════════════════════

unsigned long _lastActivityMs = 0;
static bool          _isDimmed        = false;

// Chamar em qualquer pressão de botão para resetar o timer
static void powerUpdateActivity() {
  _lastActivityMs = millis();
  if (_isDimmed) {
    _isDimmed = false;
    ledcWrite(0, BRIGHTNESS_FULL);  // restaura brilho total
  }
}

// Chamar no loop() — gerência automática de inatividade
static void powerCheckInactivity() {
  if (_lastActivityMs == 0) {
    _lastActivityMs = millis();
    return;
  }

  unsigned long idle = millis() - _lastActivityMs;

  // The busy logic was moved to Overflow.ino loop
  if (idle >= INACTIVITY_SLEEP_MS) {
    // Flag to check if we can sleep will be evaluated in the main loop instead
  }
  else if (idle >= INACTIVITY_DIM_MS && !_isDimmed) {
    // 30s sem input → reduz brilho
    _isDimmed = true;
    ledcWrite(0, BRIGHTNESS_DIM);
  }
}
