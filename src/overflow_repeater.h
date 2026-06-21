#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  overflow_repeater.h — Repetidor Wi-Fi STA → AP
//
//  Lê credenciais do upstream de /wifi.txt (linha1=SSID, linha2=pass)
//  Lê credenciais do AP local  de /ap.txt  (linha1=SSID, linha2=pass)
//  Usa WIFI_AP_STA: STA conecta no upstream, AP serve clientes locais.
//  Clientes do AP recebem DHCP (192.168.4.x) e roteiam pelo STA.
// ══════════════════════════════════════════════════════════

#ifdef FEATURE_REPEATER
#if FEATURE_WIFI

#include <WiFi.h>
#include <SPIFFS.h>
#include <esp_wifi.h>
#include <esp_netif.h>
#include <lwip/lwip_napt.h>

// ── Estado do repetidor ───────────────────────────────────
static bool     repActive        = false;  // repetidor rodando?
static bool     repStaConnected  = false;  // STA upstream OK?
static char     repApSSID[33]    = REPEATER_AP_SSID_DEFAULT;
static char     repApPass[65]    = REPEATER_AP_PASS_DEFAULT;
static char     repStaSSID[33]   = "";
static char     repStaPass[65]   = "";
static char     repStaIP[20]     = "";
static uint8_t  repClientsCount  = 0;

// ── Leitura do /ap.txt ────────────────────────────────────
static bool repReadApConfig() {
  #if FEATURE_SPIFFS
  if (!SPIFFS.begin(false)) return false;
  File f = SPIFFS.open("/ap.txt", "r");
  if (!f) return false;

  String ssid = f.readStringUntil('\n'); ssid.trim();
  String pass = f.readStringUntil('\n'); pass.trim();
  f.close();

  if (ssid.length() == 0) return false;
  strncpy(repApSSID, ssid.c_str(), 32); repApSSID[32] = '\0';
  strncpy(repApPass, pass.c_str(), 64); repApPass[64] = '\0';
  return true;
  #else
  return false;
  #endif
}

// ── Leitura do /wifi.txt ──────────────────────────────────
static bool repReadStaConfig() {
  #if FEATURE_SPIFFS
  if (!SPIFFS.begin(false)) return false;
  File f = SPIFFS.open("/wifi.txt", "r");
  if (!f) return false;

  String ssid = "";
  String pass = "";

  while (f.available()) {
    String line = f.readStringUntil('\n');
    line.trim();
    if (line.length() == 0) continue;  // apenas linhas realmente vazias

    if (ssid.length() == 0) {
      ssid = line;   // primeira linha nao-vazia = SSID (qualquer valor)
    } else {
      pass = line;   // segunda linha = senha
      break;
    }
  }
  f.close();

  if (ssid.length() == 0) return false;
  strncpy(repStaSSID, ssid.c_str(), 32); repStaSSID[32] = '\0';
  strncpy(repStaPass, pass.c_str(), 64); repStaPass[64] = '\0';
  return true;
  #else
  return false;
  #endif
}


// ── Iniciar repetidor ─────────────────────────────────────
static bool repStart() {
  if (repActive) return true;

  // Carregar configs
  repReadApConfig();
  if (!repReadStaConfig()) {
    Serial.println("> Repeater: wifi.txt invalido");
    return false;
  }

  Serial.printf("> Repeater: STA -> %s\n", repStaSSID);
  Serial.printf("> Repeater: AP  <- %s\n", repApSSID);

  // Modo AP+STA simultâneo
  WiFi.mode(WIFI_AP_STA);

  // Conectar no upstream (STA) primeiro
  // Isso evita que o rádio mude de canal DEPOIS de criar o AP (o que derruba o AP)
  WiFi.begin(repStaSSID, repStaPass);

  unsigned long start = millis();
  repStaConnected = false;
  while (WiFi.status() != WL_CONNECTED && millis() - start < 12000) {
    delay(200);
    yield();
  }

  uint8_t channel = REPEATER_AP_CHANNEL;
  if (WiFi.status() == WL_CONNECTED) {
    repStaConnected = true;
    channel = WiFi.channel();
    snprintf(repStaIP, 20, "%s", WiFi.localIP().toString().c_str());
    Serial.printf("> Repeater: STA OK — IP %s (Ch: %d)\n", repStaIP, channel);
  } else {
    repStaConnected = false;
    strcpy(repStaIP, "N/A");
    Serial.println("> Repeater: STA falhou (AP subira no canal padrao)");
  }

  // Subir AP local com o canal correto
  bool apOk = WiFi.softAP(repApSSID, repApPass,
                           channel,
                           0,                    // não oculto
                           REPEATER_AP_MAX_CLIENTS);

  if (!apOk) {
    Serial.println("> Repeater: falha ao subir AP");
    WiFi.mode(WIFI_STA);
    return false;
  }
  Serial.printf("> Repeater: AP IP %s\n", WiFi.softAPIP().toString().c_str());


  // Alterar DNS do DHCP da SoftAP para o DNS do Google (8.8.8.8)
  esp_netif_t *ap_netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  if (ap_netif) {
    // Habilitar NAT routing na interface AP
    ip_napt_enable(WiFi.softAPIP(), 1);
    esp_netif_dhcps_stop(ap_netif);
    esp_netif_dns_info_t dns;
    dns.ip.u_addr.ip4.addr = ipaddr_addr("8.8.8.8");
    dns.ip.type = IPADDR_TYPE_V4;
    dhcps_offer_t dhcps_dns_value = 1;
    esp_netif_dhcps_option(ap_netif, ESP_NETIF_OP_SET, ESP_NETIF_DOMAIN_NAME_SERVER, &dhcps_dns_value, sizeof(dhcps_dns_value));
    esp_netif_set_dns_info(ap_netif, ESP_NETIF_DNS_MAIN, &dns);
    esp_netif_dhcps_start(ap_netif);
    Serial.println("> Repeater: DNS Proxy DHCP configurado para 8.8.8.8");
  }

  repActive = true;

  // Iniciar WebServer no AP do repetidor (se habilitado)
  #if defined(FEATURE_WEB_SERVER) && FEATURE_WEB_SERVER
  extern void netInit();
  extern bool webRunning;
  if (!webRunning) netInit();
  #endif

  return true;
}

// ── Parar repetidor ───────────────────────────────────────
static void repStop() {
  if (!repActive) return;
  WiFi.softAPdisconnect(true);
  WiFi.disconnect(true);
  WiFi.mode(WIFI_STA);
  repActive       = false;
  repStaConnected = false;
  strcpy(repStaIP, "");
  repClientsCount = 0;
  Serial.println("> Repeater: parado");
}

// ── Update periódico (checar status) ─────────────────────
static void repUpdate() {
  if (!repActive) return;
  repClientsCount = WiFi.softAPgetStationNum();
  repStaConnected = (WiFi.status() == WL_CONNECTED);
  if (repStaConnected) {
    snprintf(repStaIP, 20, "%s", WiFi.localIP().toString().c_str());
  }
}

// ═══════════════════════════════════════
//  TELA: REPEATER
// ═══════════════════════════════════════

static void repDrawStatus() {
  int y = CONTENT_Y + 2;
  const int lh = 16;

  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
  tft.setTextSize(1);

  // ── Status geral ─────────────────────────────────────────
  tft.setTextColor(repActive ? COR_NEON_GREEN : COR_CINZA);
  tft.setCursor(4, y);
  tft.print(repActive ? "> STATUS: ATIVO" : "> STATUS: INATIVO");
  y += lh;

  tft.drawFastHLine(4, y - 2, LARGURA - 8, COR_CINZA_DIM);

  // ── STA (upstream) ────────────────────────────────────────
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(4, y);
  tft.print("UPSTREAM (STA):");
  y += lh - 4;

  tft.setTextColor(repStaConnected ? COR_NEON_GREEN : COR_DANGER);
  tft.setCursor(8, y);
  if (repActive) {
    char buf[40];
    snprintf(buf, 40, "%s", repStaSSID);
    tft.print(buf);
    y += lh - 4;
    tft.setTextColor(COR_CINZA);
    tft.setCursor(8, y);
    tft.print("IP: "); tft.print(repStaIP);
    tft.print(" RSSI:");
    tft.print(repStaConnected ? WiFi.RSSI() : 0);
    tft.print("dB");
  } else {
    tft.print("desconectado");
  }
  y += lh;

  tft.drawFastHLine(4, y - 2, LARGURA - 8, COR_CINZA_DIM);

  // ── AP (downstream) ───────────────────────────────────────
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(4, y);
  tft.print("AP LOCAL:");
  y += lh - 4;

  tft.setTextColor(COR_NEON_CYAN);
  tft.setCursor(8, y);
  tft.print(repApSSID);
  y += lh - 4;

  tft.setTextColor(COR_CINZA);
  tft.setCursor(8, y);
  tft.print("Clientes: ");
  tft.setTextColor(repClientsCount > 0 ? COR_NEON_GREEN : COR_CINZA);
  tft.print(repClientsCount);
  tft.setTextColor(COR_CINZA);
  tft.print("  IP AP: 192.168.4.1");
}

void telaRepeater() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("REPEATER");
  ui_drawFooter("BTN1:TOGGLE", "BTN2:VOLTAR");

  repUpdate();
  repDrawStatus();
}

void telaRepeaterUpdate() {
  static unsigned long lastRepDraw = 0;
  if (millis() - lastRepDraw < 2000) return;
  lastRepDraw = millis();
  repUpdate();
  repDrawStatus();
}

void telaRepeaterToggle() {
  if (repActive) {
    repStop();
  } else {
    // Mostrar "conectando..."
    tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
    tft.setTextSize(1);
    tft.setTextColor(COR_NEON_GREEN);
    tft.setCursor(4, CONTENT_Y + 10);
    tft.print("> Iniciando repetidor...");
    tft.setTextColor(COR_CINZA);
    tft.setCursor(4, CONTENT_Y + 26);
    tft.print("Conectando upstream...");
    repStart();
  }
  // Redesenhar tela após operação
  telaRepeater();
}

#else  // !FEATURE_WIFI

static bool repActive = false;
void telaRepeater()         {}
void telaRepeaterUpdate()   {}
void telaRepeaterToggle()   {}

#endif  // FEATURE_WIFI
#else   // !FEATURE_REPEATER

static bool repActive = false;
void telaRepeater()         {}
void telaRepeaterUpdate()   {}
void telaRepeaterToggle()   {}

#endif  // FEATURE_REPEATER
