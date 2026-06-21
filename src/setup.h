#pragma once

// ══════════════════════════════════════════════════════════
//  setup.h — Configuração central do Overflow v0.1
//
//  Target: TTGO T-Display (Tenstar ESP32 + ST7789 1.14")
//  CPU  : ESP32 Xtensa Dual-Core LX6 @ 240 MHz
//  Flash: 16 MB | SRAM: 520 KB
//  Tela : ST7789 IPS 135×240 via SPI
//  Botões: GPIO 35 (direito) | GPIO 0 (esquerdo)
// ══════════════════════════════════════════════════════════

// ── RESOLUÇÃO E ROTAÇÃO ───────────────────────────────────
#define DISPLAY_WIDTH       240
#define DISPLAY_HEIGHT      135
#define DISPLAY_ROTATION    3       // landscape invertido (case fisica)

// ── BRILHO DO DISPLAY ─────────────────────────────────────
//    0-255 (PWM no pino BL, GPIO 4)
#define DISPLAY_BRIGHTNESS  255

// ── PINOS — DISPLAY SPI ──────────────────────────────────
//  TTGO T-Display pinout:
//    BL  = GPIO 4   (backlight PWM)
//    CS  = GPIO 5   (chip select)
//    DC  = GPIO 16  (data/command)
//    RST = GPIO 23  (reset)
//    MOSI= GPIO 19  (SPI data)
//    SCLK= GPIO 18  (SPI clock)
#define PIN_TFT_BL          4
#define PIN_TFT_CS          5
#define PIN_TFT_DC          16
#define PIN_TFT_RST         23
#define PIN_TFT_MOSI        19
#define PIN_TFT_SCLK        18

// ── PINOS — BOTÕES ────────────────────────────────────────
//  TTGO T-Display:
//    GPIO 35 = Botão direito  (BTN_MAIN  → navegar)
//    GPIO 0  = Botão esquerdo (BTN_AUX   → ação/voltar)
#define PIN_BTN_MAIN        0
#define PIN_BTN_AUX         35

// ── PINOS — CARTÃO SD ────────────────────────────────────
//    -1 = sem cartão SD conectado
#define PIN_SD_CS           -1

// ══════════════════════════════════════════════════════════
//  FEATURES — LIGAR / DESLIGAR
//  0 = desligado   |   1 = ligado
// ══════════════════════════════════════════════════════════

// ── Features Básicas ──────────────────────────────────────
#define FEATURE_WIFI        1       // scanner + monitor wifi
#define FEATURE_BT          1       // scanner bluetooth (BLE)
#define FEATURE_SD          0       // explorador de SD card
#define FEATURE_SPIFFS    1       // filesystem interno (SPIFFS)
#define FEATURE_GLITCH_FX   1       // efeitos visuais glitch
#define FEATURE_TERMINAL    1       // terminal de comandos hacker
#define FEATURE_RTC         1       // Relogio via NTP + IP GeoLocation

// ── Animação de Boot ──────────────────────────────────────
//    Animação procedural (sem uso extra de flash)
#define FEATURE_BOOT_ANIM   1

// ── Features Avançadas (descomente para habilitar) ────────
//    Cada feature adiciona ~50-200KB ao firmware.
#define FEATURE_REPEATER     1   // repetidor WiFi STA→AP (lê wifi.txt + ap.txt)
#define FEATURE_OTA          1   // atualização Over-The-Air (standalone, sem web)
#define FEATURE_WEB_SERVER   1   // servidor web + dashboard
#define FEATURE_BLE_UART     1   // porta serial BLE (Nordic UART)

// ══════════════════════════════════════════════════════════
//  CONFIGURAÇÃO WiFi
// ══════════════════════════════════════════════════════════

// ── Repetidor AP — credenciais padrão (lidas de /ap.txt se existir) ──
#define REPEATER_AP_SSID_DEFAULT   "Intranet-Personal"
#define REPEATER_AP_PASS_DEFAULT   "#personalnetwork!123"
#define REPEATER_AP_CHANNEL        6
#define REPEATER_AP_MAX_CLIENTS    4

// ── Access Point legado (FEATURE_WEB_SERVER) ──────────────
#define WIFI_AP_SSID        "OVERFLOW"
#define WIFI_AP_PASS        ""          // vazio = rede aberta
#define WIFI_AP_CHANNEL     6

// ── OTA (Over-The-Air Update) ─────────────────────────────
#define OTA_PASSWORD        "212608"
#define OTA_HOSTNAME        "overflow"

// ══════════════════════════════════════════════════════════
//  SISTEMA
// ══════════════════════════════════════════════════════════

#define OS_NAME             "OVERFLOW"
#define OS_VERSION          "v0.1"
#define BOOT_ANIM_LOOPS     2       // repetições da animação de boot
#define BTN_LONG_PRESS_MS   600     // ms para detectar hold
#define BTN_DEBOUNCE_MS     20      // ms de debounce

// ── INTERVALOS DE ATUALIZAÇÃO ─────────────────────────────
#define WIFI_SCAN_INTERVAL  15000   // ms entre re-scans wifi
#define SYSINFO_INTERVAL    1000    // ms entre updates de sysinfo
#define GLITCH_MIN_INTERVAL 4000    // ms mínimo entre glitches
#define GLITCH_MAX_INTERVAL 10000   // ms máximo entre glitches
#define CURSOR_BLINK_MS     500     // ms para piscar cursor
#define TERMINAL_TYPE_MS    30      // ms entre chars no terminal

// ── GESTÃO DE ENERGIA — Inatividade ──────────────────────
#define INACTIVITY_DIM_MS   30000   // 30s → reduz brilho
#define INACTIVITY_SLEEP_MS 120000  // 120s → deep sleep
#define BRIGHTNESS_DIM      60      // brilho reduzido (0-255)
#define BRIGHTNESS_FULL     255     // brilho máximo

// ══════════════════════════════════════════════════════════
//  DEEP SLEEP / SUSPENDER
// ══════════════════════════════════════════════════════════
//  Qualquer botão acorda o ESP32 do deep sleep.
#define SLEEP_WAKE_PIN      PIN_BTN_MAIN
#define SLEEP_WAKE_AUX_PIN  PIN_BTN_AUX
