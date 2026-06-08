// ══════════════════════════════════════════════════════════
//  Overflow v0.1 — Cyberdeck ESP32
//
//  Firmware principal do cyberdeck Overflow.
//  Target: TTGO T-Display (Tenstar ESP32 + ST7789 1.14")
//
//  Navegação:
//    BTN1 (GPIO 35) = navegar / scroll
//    BTN2 (GPIO 0)  = abrir / voltar
//
//  Toda configuração está em setup.h
// ══════════════════════════════════════════════════════════

// ── Módulos do Overflow ──────────────────────────────────
#include "setup.h"
#include "config.h"
#include "overflow_fonts.h"
#include "ui.h"
#include "animacao.h"
#include "menu.h"
#include "telas.h"
#include "telas_hack.h"
#include "wifi_tools.h"
#include "bt_tools.h"
#include "sys_info.h"
#include "file_explorer.h"
#include "terminal.h"
#include "power.h"
#include "overflow_fs.h"
#include "serial_fs.h"
#include "overflow_net.h"
#include "overflow_ble_uart.h"

// ── Display — TTGO T-Display (ST7789, SPI não-padrão) ────
OverflowDisplay tft(&SPI, PIN_TFT_CS, PIN_TFT_DC, PIN_TFT_RST);

// ── Runtime Flags ─────────────────────────────────────────
RuntimeFlags rtFlags = {
  .wifiEnabled   = (bool)FEATURE_WIFI,
  .btEnabled     = (bool)FEATURE_BT,
  .glitchEnabled = (bool)FEATURE_GLITCH_FX,
  .soundEnabled  = false
};

// ═══════════════════════════════════════
//  ESTADO GLOBAL
// ═══════════════════════════════════════

int telaAtual  = TELA_MENU;
int menuSel    = 0;
int menuScroll = 0;

// ── Botão principal (GPIO 35 — direito) ───────────────────
bool          btn1Prev      = HIGH;
unsigned long btn1Time      = 0;
bool          btn1Held      = false;
bool          btn1LongFired = false;

// ── Botão auxiliar (GPIO 0 — esquerdo) ───────────────────
bool          btn2Prev      = HIGH;
unsigned long btn2Time      = 0;
bool          btn2Held      = false;
bool          btn2LongFired = false;

// ── Glitch timer ──────────────────────────────────────────
#if FEATURE_GLITCH_FX
unsigned long glitchNextTime = 0;
#endif

// ── Cursor piscante (header) ──────────────────────────────
bool          cursorVisible = false;
unsigned long cursorTimer   = 0;

// ── Flag de reboot/suspend (para comandos do terminal) ────
static bool pendingReboot  = false;
static bool pendingSuspend = false;

// ═══════════════════════════════════════
//  NAVEGAÇÃO
// ═══════════════════════════════════════

void abrirTela(int menuIdx) {
  uint8_t tela = itens[menuIdx].tela;
  telaAtual = tela;

  switch (tela) {
    case TELA_TERMINAL:
      ui_transitionScanline();
      break;
    case TELA_ANIM:
      ui_transitionMatrix();
      break;
    case TELA_SUSPEND:
      break;
    default:
      ui_transition();
      break;
  }

  switch (tela) {
    case TELA_WIFI_SCAN:  telaWifiScan();     break;
    case TELA_WIFI_MON:   telaWifiMon();      break;
    case TELA_WIFI_HACK:  telaWifiHackMenu(); break;
    case TELA_BT_SCAN:    telaBtScan();       break;
    case TELA_SYS_INFO:   telaSysInfo();      break;
    case TELA_FILES:      telaFiles();        break;
    case TELA_CONFIG:     telaConfig();       break;
    #if FEATURE_TERMINAL
    case TELA_TERMINAL:   telaTerminal();     break;
    #endif
    case TELA_SUSPEND:    powerSuspend();     break; // não retorna
  }
}

void voltarMenu() {
  anim_reset();
  telaAtual = TELA_MENU;
  ui_transition();
  desenharMenu(menuSel, menuScroll);
}

void menuNext() {
  menuSel = (menuSel + 1) % nItens;

  if (menuSel == 0) menuScroll = 0;
  if (menuSel < menuScroll)
    menuScroll = menuSel;
  if (menuSel >= menuScroll + (int)MAX_VISIBLE)
    menuScroll = menuSel - (int)MAX_VISIBLE + 1;

  desenharMenu(menuSel, menuScroll);
}

void menuSelect() {
  abrirTela(menuSel);
}

// ═══════════════════════════════════════
//  HANDLERS DE BOTÃO
// ═══════════════════════════════════════

// BTN1 (GPIO 35) — navegar / scroll
void onBtn1Short() {
  switch (telaAtual) {
    case TELA_MENU:      menuNext();          break;
    case TELA_WIFI_SCAN: wifiScrollNext();    break;
    case TELA_WIFI_HACK: wifiHackScrollNext();break;
    case TELA_BT_SCAN:   btScrollNext();      break;
    case TELA_FILES:     telaFilesScroll(1);  break;
    #if FEATURE_TERMINAL
    case TELA_TERMINAL:  termScrollNext();    break;
    #endif
    case TELA_SYS_INFO:  sysScrollNext();     break;
    case TELA_CONFIG:    cfgScrollNext();     break;
    default: break;
  }
}

void onBtn1Long() {
  if (telaAtual != TELA_MENU) {
    voltarMenu();
  }
}

// BTN2 (GPIO 0) — abrir / ação
void onBtn2Short() {
  if (telaAtual == TELA_MENU) {
    menuSelect();
  } else if (telaAtual == TELA_WIFI_SCAN) {
    wifiToggleSelect();
  } else if (telaAtual == TELA_WIFI_HACK) {
    wifiHackExecute();
  } else if (telaAtual == TELA_FILES) {
    telaFilesOpen();
  } else if (telaAtual == TELA_CONFIG) {
    cfgToggle();
  }
}

void onBtn2Long() {
  if (telaAtual == TELA_FILES && txtViewing) {
    txtViewing = false;
    voltarMenu();
  } else if (telaAtual != TELA_MENU) {
    voltarMenu();
  }
}

// ═══════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════

void setup() {
  // Garantir CPU a 240 MHz
  setCpuFrequencyMhz(240);

  Serial.setRxBufferSize(4096); // Evitar overflow durante uploads binários pesados
  Serial.begin(115200);
  Serial.println();
  Serial.println("══════════════════════════════════");
  Serial.println(" " OS_NAME " " OS_VERSION);
  Serial.println(" Cyberdeck ESP32 @ 240MHz");
  Serial.print(" Flash: ");
  Serial.print(ESP.getFlashChipSize() / (1024 * 1024));
  Serial.println(" MB");
  Serial.println("══════════════════════════════════");

  if (powerWasSleeping()) {
    Serial.println("> Wake-up de deep sleep detectado!");
  }

  // Pinos de botão
  pinMode(PIN_BTN_MAIN, INPUT_PULLUP);
  pinMode(PIN_BTN_AUX,  INPUT_PULLUP);

  // Display ST7789 — TTGO T-Display
  SPI.begin(PIN_TFT_SCLK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
  tft.init(135, 240);
  tft.setRotation(DISPLAY_ROTATION);
  tft.fillScreen(COR_FUNDO);

  // Backlight (PWM)
  powerInitBacklight();

  // Filesystem
  #if FEATURE_LITTLEFS
  fsInit();
  Serial.println("> LittleFS inicializado");
  #endif

  // Fast boot WiFi connect para pegar hora via NTP
  #if FEATURE_WIFI
  wifiBootConnect();
  #endif

  // Construir menu dinâmico
  buildMenu();
  Serial.print("> Menu: ");
  Serial.print(nItens);
  Serial.println(" itens");

  // Animação de boot
  #if FEATURE_BOOT_ANIM
  anim_playBoot(BOOT_ANIM_LOOPS);
  #endif

  // Network (se habilitado)
  #ifdef FEATURE_WEB_SERVER
  netInit();
  #endif

  // BLE UART (se habilitado)
  #ifdef FEATURE_BLE_UART
  bleInit();
  #endif

  // Exibir menu
  desenharMenu(menuSel, menuScroll);

  // Inicializar timers
  #if FEATURE_GLITCH_FX
  glitchNextTime = millis() + random(GLITCH_MIN_INTERVAL, GLITCH_MAX_INTERVAL);
  #endif
  cursorTimer = millis();

  Serial.println("> Boot completo!");
  Serial.print("> CPU: ");
  Serial.print(getCpuFrequencyMhz());
  Serial.println(" MHz");
  Serial.print("> Free heap: ");
  Serial.print(ESP.getFreeHeap() / 1024);
  Serial.println(" KB");
}

// ═══════════════════════════════════════
//  LOOP
// ═══════════════════════════════════════

void loop() {
  // ── Botão principal (GPIO 35) ────────────────────────────
  bool b1 = digitalRead(PIN_BTN_MAIN);

  if (b1 == LOW && btn1Prev == HIGH) {
    btn1Time      = millis();
    btn1Held      = true;
    btn1LongFired = false;
  }
  if (b1 == LOW && btn1Held) {
    if (!btn1LongFired && (millis() - btn1Time > BTN_LONG_PRESS_MS)) {
      btn1LongFired = true;
      onBtn1Long();
    }
  }
  if (b1 == HIGH && btn1Prev == LOW) {
    btn1Held = false;
    if (!btn1LongFired && (millis() - btn1Time > BTN_DEBOUNCE_MS)) {
      onBtn1Short();
    }
  }
  btn1Prev = b1;

  // ── Botão auxiliar (GPIO 0) ──────────────────────────────
  bool b2 = digitalRead(PIN_BTN_AUX);

  if (b2 == LOW && btn2Prev == HIGH) {
    btn2Time      = millis();
    btn2Held      = true;
    btn2LongFired = false;
  }
  if (b2 == LOW && btn2Held) {
    if (!btn2LongFired && (millis() - btn2Time > BTN_LONG_PRESS_MS)) {
      btn2LongFired = true;
      onBtn2Long();
    }
  }
  if (b2 == HIGH && btn2Prev == LOW) {
    btn2Held = false;
    if (!btn2LongFired && (millis() - btn2Time > BTN_DEBOUNCE_MS)) {
      onBtn2Short();
    }
  }
  btn2Prev = b2;

  // ── Atualizações de tela ─────────────────────────────────
  switch (telaAtual) {
    #if FEATURE_BOOT_ANIM
    case TELA_ANIM:      anim_step();            break;
    #endif
    case TELA_WIFI_SCAN: telaWifiScanUpdate();   break;
    case TELA_WIFI_MON:  telaWifiMonUpdate();    break;
    case TELA_WIFI_HACK: wifiHackLoop();         break;
    case TELA_BT_SCAN:   telaBtScanUpdate();     break;
    case TELA_SYS_INFO:  telaSysInfoUpdate();    break;
    #if FEATURE_TERMINAL
    case TELA_TERMINAL:  telaTerminalUpdate();   break;
    #endif
    default: break;
  }

  // ── Cursor piscante no menu ──────────────────────────────
  if (telaAtual == TELA_MENU) {
    if (millis() - cursorTimer > CURSOR_BLINK_MS) {
      cursorVisible = !cursorVisible;
      cursorTimer   = millis();

      int cX = 4 + (strlen("> " OS_NAME " " OS_VERSION)) * 6 + 4;
      tft.setTextSize(1);
      tft.setTextColor(cursorVisible ? COR_NEON_PINK : COR_FUNDO);
      tft.setCursor(cX, HEADER_TEXT_Y);
      tft.print("_");
    }
  }

  // ── Atualização do Relógio (NTP) ─────────────────────────
  #if FEATURE_RTC
  if (rtcIsSynced()) {
    static unsigned long lastClockDraw = 0;
    // Redesenhar a cada 500ms para fazer os dois pontos (:) piscarem
    if (millis() - lastClockDraw > 500) {
      lastClockDraw = millis();
      // Encontrar a seção atual para passar ao ui_drawClock
      const char* secaoAtual = nullptr;
      if (telaAtual == TELA_WIFI_SCAN) secaoAtual = "WIFI";
      else if (telaAtual == TELA_WIFI_MON) secaoAtual = "WIFI MON";
      else if (telaAtual == TELA_BT_SCAN) secaoAtual = "BLUETOOTH";
      else if (telaAtual == TELA_SYS_INFO) secaoAtual = "SYS INFO";
      else if (telaAtual == TELA_FILES) secaoAtual = "ARQUIVOS";
      else if (telaAtual == TELA_CONFIG) secaoAtual = "CONFIG";
      #if FEATURE_TERMINAL
      else if (telaAtual == TELA_TERMINAL) secaoAtual = "TERMINAL";
      #endif
      
      ui_drawClock(secaoAtual);
    }
  }
  #endif

  // ── Network loop ─────────────────────────────────────────
  #ifdef FEATURE_WEB_SERVER
  netLoop();
  #endif

  // ── BLE loop ─────────────────────────────────────────────
  #ifdef FEATURE_BLE_UART
  bleLoop();
  #if FEATURE_TERMINAL
  if (bleHasData() && telaAtual == TELA_TERMINAL) {
    const char* bleCmd = bleGetData();
    for (int i = 0; bleCmd[i]; i++) {
      if (bleCmd[i] == '\n' || bleCmd[i] == '\r') {
        if (termInputLen > 0) {
          termInput[termInputLen] = '\0';
          termProcessCmd(termInput);
          termInputLen = 0;
          termInput[0] = '\0';
        }
      } else if (termInputLen < TERM_LINE_LEN - 1) {
        termInput[termInputLen++] = bleCmd[i];
        termInput[termInputLen] = '\0';
      }
    }
    termDraw();
  }
  #endif
  #endif

  // ── Serial File Transfer ─────────────────────────────────
  if (Serial.available()) {
    static char _serialBuf[64];
    static int  _serialLen = 0;

    while (Serial.available()) {
      char c = Serial.read();
      if (c == '\n' || c == '\r') {
        if (_serialLen > 0) {
          _serialBuf[_serialLen] = '\0';
          sfsProcessLine(_serialBuf);
          _serialLen = 0;
        }
      } else if (_serialLen < 63) {
        _serialBuf[_serialLen++] = c;
      }
    }
  }

  // ── Yield para watchdog ───────────────────────────────────
  delay(2);
}