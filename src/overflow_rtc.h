#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  overflow_rtc.h — Relógio em Tempo Real via NTP
//
//  Obtém o fuso horário automaticamente via IP (worldtimeapi)
//  e configura o NTP em background.
// ══════════════════════════════════════════════════════════

#if FEATURE_RTC
#include <time.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WiFi.h>

static bool rtcSynced = false;

// ── Iniciar sincronização NTP baseada em localização ──────
static void rtcInit() {
  if (WiFi.status() != WL_CONNECTED) {
    return;
  }

  Serial.println("> Obtendo timezone via IP...");
  
  HTTPClient http;
  // Endpoint HTTP (sem SSL para maior velocidade e compatibilidade)
  http.begin("http://worldtimeapi.org/api/ip");
  http.setTimeout(3000); // 3 segundos timeout
  
  int httpCode = http.GET();
  if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    
    // Alocar documento JSON
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, payload);
    
    if (!error) {
      long raw_offset = doc["raw_offset"] | 0;
      long dst_offset = doc["dst_offset"] | 0;
      
      // Configurar o cliente NTP do ESP32 (roda no background do RTOS)
      configTime(raw_offset, dst_offset, "pool.ntp.org", "time.nist.gov");
      rtcSynced = true;
      Serial.println("> RTC/NTP Configurado com sucesso!");
    } else {
      Serial.println("> Erro ao parsear JSON. Usando fallback BRT.");
      configTime(-3 * 3600, 0, "pool.ntp.org", "time.nist.gov");
      rtcSynced = true;
    }
  } else {
    Serial.printf("> Erro no HTTP GET do timezone: %d. Usando fallback BRT.\n", httpCode);
    configTime(-3 * 3600, 0, "pool.ntp.org", "time.nist.gov");
    rtcSynced = true;
  }
  
  http.end();
}

// ── Verificar se o tempo local já foi sincronizado ────────
static bool rtcIsSynced() {
  if (!rtcSynced) return false;
  
  struct tm timeinfo;
  // Checagem rápida
  if (!getLocalTime(&timeinfo, 10)) {
    return false;
  }
  // Se o ano for maior que 2020 (tm_year conta a partir de 1900)
  return timeinfo.tm_year > 120;
}

// ── Obter a string de hora formatada HH:MM:SS (com : piscante) ─
static void rtcGetTimeString(char* buf, int maxLen) {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    char sep = (millis() % 1000 > 500) ? ':' : ' ';
    snprintf(buf, maxLen, "%02d%c%02d%c%02d", timeinfo.tm_hour, sep, timeinfo.tm_min, sep, timeinfo.tm_sec);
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
