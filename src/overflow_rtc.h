#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  overflow_rtc.h — Relógio em Tempo Real via NTP (puro)
//
//  Usa configTime() diretamente com fuso BRT (UTC-3).
//  Sem HTTPClient, sem ArduinoJson, sem dependência externa.
//  Sincroniza direto com pool.ntp.org em background (RTOS).
// ══════════════════════════════════════════════════════════

#if FEATURE_RTC
#include <time.h>
#include <WiFi.h>

static bool rtcSynced = false;

// ── Iniciar sincronização NTP (puro, sem GeoIP) ───────────
static void rtcInit() {
  if (WiFi.status() != WL_CONNECTED) return;

  // UTC-3 (BRT) fixo — sem requisição HTTP extra
  // pool.ntp.org → time.google.com → time.cloudflare.com
  configTime(-3 * 3600, 0,
             "pool.ntp.org",
             "time.google.com",
             "time.cloudflare.com");

  rtcSynced = true;
  Serial.println("> RTC: NTP configurado (BRT UTC-3)");
}

// ── Verificar se o tempo local já foi sincronizado ────────
static bool rtcIsSynced() {
  if (!rtcSynced) return false;
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10)) return false;
  return timeinfo.tm_year > 120;  // > 2020
}

// ── Obter string de hora "HH:MM" ou "HH MM" (: pisca) ────
static void rtcGetTimeString(char* buf, int maxLen) {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    char sep = (millis() % 1000 > 500) ? ':' : ' ';
    snprintf(buf, maxLen, "%02d%c%02d%c%02d",
             timeinfo.tm_hour, sep,
             timeinfo.tm_min,  sep,
             timeinfo.tm_sec);
  } else {
    snprintf(buf, maxLen, "--:--:--");
  }
}

#else
// Stubs
static void rtcInit() {}
static bool rtcIsSynced() { return false; }
static void rtcGetTimeString(char* buf, int maxLen) {
  if (maxLen > 8) snprintf(buf, maxLen, "--:--:--");
}
#endif
