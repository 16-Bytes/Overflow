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
//
//  Arquitetura (FSM + FreeRTOS Dual-Core):
//  ┌─────────────────────────────────────────┐
//  │  Core 1 (loop Arduino)                  │
//  │  UI · Botões · Display · NTP · OTA      │
//  ├─────────────────────────────────────────┤
//  │  Core 0 (FreeRTOS Tasks)                │
//  │  TaskAttack : ataques 802.11 @ 100Hz    │
//  │  TaskScan   : WiFi scan assíncrono      │
//  └─────────────────────────────────────────┘
//
//  Estado do firmware (FSM):
//  TELA_MENU → TELA_WIFI_SCAN
//            → TELA_WIFI_HACK
//            → TELA_REPEATER
//            → TELA_BT_SCAN
//            → TELA_SYS_INFO
//            → TELA_FILES
//            → TELA_TERMINAL
//            → TELA_CONFIG
//            → TELA_SUSPEND
// ══════════════════════════════════════════════════════════

// ── Módulos do Overflow ──────────────────────────────────
#include "setup.h"
#include "config.h"
#include "overflow_fonts.h"
#include "ui.h"
#include "animacao.h"
#include "overflow_rtc.h"
#include "overflow_fs.h"
#include "wifi_tools.h"        // define WifiEntry, wifiList, wifiCount
#include "overflow_attack_wifi.h" // usa extern WifiEntry (deve vir depois)
#include "overflow_repeater.h"

#ifndef CONFIG_BLUEDROID_ENABLED
#warning "CONFIG_BLUEDROID_ENABLED IS NOT DEFINED"
#endif

#ifndef CONFIG_BT_ENABLED
#warning "CONFIG_BT_ENABLED IS NOT DEFINED"
#endif

#include "menu.h"
#include "telas.h"
#include "telas_hack.h"        // inclui wifi_tools + attack (já via pragma once)
#include "bt_tools.h"
#include "sys_info.h"
#include "file_explorer.h"
#include "terminal.h"
#include "power.h"
#include "serial_fs.h"
#include "overflow_net.h"
#include "overflow_ble_uart.h"

// ── Botões — OneButton (debounce + long-press + callbacks) ─
#include <OneButton.h>
static OneButton btn1(PIN_BTN_MAIN, true, true);  // GPIO 35, active LOW, pullup
static OneButton btn2(PIN_BTN_AUX,  true, true);  // GPIO 0,  active LOW, pullup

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
//  ESTADO GLOBAL (FSM)
// ═══════════════════════════════════════

int telaAtual  = TELA_MENU;
int menuSel    = 0;
int menuScroll = 0;

// ── Glitch timer ──────────────────────────────────────────
#if FEATURE_GLITCH_FX
unsigned long glitchNextTime = 0;
#endif

// ── Cursor piscante (header) ──────────────────────────────
bool          cursorVisible = false;
unsigned long cursorTimer   = 0;

// ═══════════════════════════════════════
//  FreeRTOS — Tasks do Core 0
// ═══════════════════════════════════════

static TaskHandle_t hTaskAttack = NULL;
static TaskHandle_t hTaskScan   = NULL;

// Task de ataque WiFi — roda no Core 0 @ 100Hz
// Envia pacotes beacon/deauth sem bloquear o display
static void taskAttackFunc(void* param) {
  const TickType_t xDelay = pdMS_TO_TICKS(10);  // 100Hz
  for (;;) {
    if (currentAttack != ATTACK_NONE) {
      attackTick();
    }
    vTaskDelay(xDelay);
  }
}

// Task de scan WiFi — roda no Core 0 quando necessário
// (O scan assíncrono já não bloqueia, mas esta task
//  isola qualquer overhead da pilha de rádio do Core 1)
static void taskScanFunc(void* param) {
  const TickType_t xDelay = pdMS_TO_TICKS(50);
  for (;;) {
    // Task idle — o scan real é gerenciado por telaWifiScanUpdate()
    // Esta task existe para ter um contexto de stack dedicado no Core 0
    // para futuras operações pesadas (BLE scan, filesystem heavy ops)
    vTaskDelay(xDelay);
  }
}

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
    case TELA_WIFI_HACK:  telaWifiHackMenu(); break;
    case TELA_REPEATER:   telaRepeater();     break;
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
  // Se havia ataque rodando, para ao sair do modo ofensivo
  if (telaAtual == TELA_WIFI_HACK && currentAttack != ATTACK_NONE) {
    stopWiFiAttack();
  }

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
//  CALLBACKS DE BOTÃO (via OneButton)
// ═══════════════════════════════════════

// BTN1 (GPIO 35) — navegar / scroll
static void onBtn1Click() {
  powerUpdateActivity();  // reset timer de inatividade

  switch (telaAtual) {
    case TELA_MENU:      menuNext();           break;
    case TELA_WIFI_SCAN: wifiScrollNext();     break;
    case TELA_WIFI_HACK: wifiHackScrollNext(); break;
    case TELA_REPEATER:  telaRepeaterToggle(); break;
    case TELA_BT_SCAN:   btScrollNext();       break;
    case TELA_FILES:     telaFilesScroll(1);   break;
    #if FEATURE_TERMINAL
    case TELA_TERMINAL:  termScrollNext();     break;
    #endif
    case TELA_SYS_INFO:  sysScrollNext();      break;
    case TELA_CONFIG:    cfgScrollNext();      break;
    default: break;
  }
}

static void onBtn1LongPress() {
  powerUpdateActivity();
  if (telaAtual != TELA_MENU) {
    voltarMenu();
  }
}

// BTN2 (GPIO 0) — abrir / ação
static void onBtn2Click() {
  powerUpdateActivity();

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

static void onBtn2LongPress() {
  powerUpdateActivity();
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
  // Garantir CPU a 240 MHz (máximo dos dois cores)
  setCpuFrequencyMhz(240);

  Serial.setRxBufferSize(4096);
  Serial.begin(115200);
  Serial.println();
  Serial.println("══════════════════════════════════");
  Serial.println(" " OS_NAME " " OS_VERSION);
  Serial.println(" Cyberdeck ESP32 @ 240MHz (Dual-Core)");
  Serial.print(" Flash: ");
  Serial.print(ESP.getFlashChipSize() / (1024 * 1024));
  Serial.println(" MB");
  Serial.println("══════════════════════════════════");

  if (powerWasSleeping()) {
    Serial.println("> Wake-up de deep sleep detectado!");
  }

  // Display ST7789 — TTGO T-Display
  SPI.begin(PIN_TFT_SCLK, -1, PIN_TFT_MOSI, PIN_TFT_CS);
  tft.init(135, 240);
  tft.setRotation(DISPLAY_ROTATION);
  tft.fillScreen(COR_FUNDO);
  tft.cp437(true);   // Habilita mapeamento CP437 para suporte a PT-BR (ã, ç, é...)
  powerInitBacklight();


  // Filesystem
  #if FEATURE_SPIFFS
  fsInit();
  Serial.println("> SPIFFS inicializado");
  #endif

  // Configurar callbacks do OneButton
  btn1.attachClick(onBtn1Click);
  btn1.attachLongPressStart(onBtn1LongPress);
  btn1.setPressMs(BTN_LONG_PRESS_MS);
  btn1.setDebounceMs(BTN_DEBOUNCE_MS);

  btn2.attachClick(onBtn2Click);
  btn2.attachLongPressStart(onBtn2LongPress);
  btn2.setPressMs(BTN_LONG_PRESS_MS);
  btn2.setDebounceMs(BTN_DEBOUNCE_MS);

  // Fast boot WiFi connect (para NTP)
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

  // Network / OTA
  netInit();

  // BLE: inicializar stack UMA VEZ (compartilhado entre BT scan e BLE UART)
  #if FEATURE_BT
  btInit();   // BLEDevice::init("OVERFLOW") aqui
  #endif

  // BLE UART (NUS) sobre o mesmo stack
  #ifdef FEATURE_BLE_UART
  bleInit();  // bleUartStart() sem re-init do BLEDevice
  #endif

  // ── FreeRTOS Tasks no Core 0 ──────────────────────────
  // Task de ataque WiFi (prioridade alta, 4KB stack)
  xTaskCreatePinnedToCore(
    taskAttackFunc,   // função
    "WiFiAttack",     // nome (debug)
    4096,             // stack em bytes
    NULL,             // parâmetro
    5,                // prioridade (5 = alta)
    &hTaskAttack,     // handle
    0                 // Core 0
  );
  Serial.println("> FreeRTOS: TaskAttack criada no Core 0");

  // Task de background (scan/fs)
  xTaskCreatePinnedToCore(
    taskScanFunc,
    "BgTask",
    2048,
    NULL,
    1,
    &hTaskScan,
    0
  );
  Serial.println("> FreeRTOS: TaskBg criada no Core 0");

  // Exibir menu
  desenharMenu(menuSel, menuScroll);

  // Inicializar timers
  #if FEATURE_GLITCH_FX
  glitchNextTime = millis() + random(GLITCH_MIN_INTERVAL, GLITCH_MAX_INTERVAL);
  #endif
  cursorTimer = millis();
  powerUpdateActivity();  // inicializar timer de inatividade

  Serial.println("> Boot completo!");
  Serial.printf("> Core 0: %d MHz  Core 1: %d MHz\n",
                getCpuFrequencyMhz(), getCpuFrequencyMhz());
  Serial.printf("> Free heap: %d KB\n", (int)(ESP.getFreeHeap() / 1024));
}

// ═══════════════════════════════════════
//  LOOP PRINCIPAL (Core 1)
//  FSM — switch(telaAtual) limpo
// ═══════════════════════════════════════

void loop() {
  // ── OneButton tick (substitui todo o código manual de botão) ──
  btn1.tick();
  btn2.tick();

  // ── Atualizações de tela (FSM) ────────────────────────────
  switch (telaAtual) {
    #if FEATURE_BOOT_ANIM
    case TELA_ANIM:      anim_step();            break;
    #endif
    case TELA_WIFI_SCAN: telaWifiScanUpdate();   break;
    case TELA_WIFI_HACK: wifiHackLoop();         break;
    case TELA_REPEATER:  telaRepeaterUpdate();   break;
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

  // ── Relógio NTP ──────────────────────────────────────────
  #if FEATURE_RTC
  if (rtcIsSynced()) {
    static unsigned long lastClockDraw = 0;
    if (millis() - lastClockDraw > 500) {
      lastClockDraw = millis();

      const char* secaoAtual = nullptr;
      if      (telaAtual == TELA_WIFI_SCAN) secaoAtual = "WIFI";
      else if (telaAtual == TELA_WIFI_HACK) secaoAtual = "OFFENSIVE";
      else if (telaAtual == TELA_REPEATER)  secaoAtual = "REPEATER";
      else if (telaAtual == TELA_BT_SCAN)   secaoAtual = "BLUETOOTH";
      else if (telaAtual == TELA_SYS_INFO)  secaoAtual = "SYS INFO";
      else if (telaAtual == TELA_FILES)     secaoAtual = "ARQUIVOS";
      else if (telaAtual == TELA_CONFIG)    secaoAtual = "CONFIG";
      #if FEATURE_TERMINAL
      else if (telaAtual == TELA_TERMINAL)  secaoAtual = "TERMINAL";
      #endif

      ui_drawClock(secaoAtual);
    }
  }
  #endif

  // ── Network / OTA loop ────────────────────────────────────
  netLoop();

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

  // ── Serial File Transfer ──────────────────────────────────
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

  // ── Gestão de inatividade (dim + sleep automático) ────────
  bool isBusy = false;
  if (telaAtual == TELA_WIFI_HACK && currentAttack != ATTACK_NONE) isBusy = true;
  #if FEATURE_WIFI
  if (telaAtual == TELA_WIFI_SCAN && wifiScanState != WSCAN_IDLE) isBusy = true;
  if (telaAtual == TELA_REPEATER && repActive) isBusy = true;
  #endif
  #if FEATURE_BT
  if (telaAtual == TELA_BT_SCAN && btScanning) isBusy = true;
  #endif
  #if FEATURE_TERMINAL
  if (telaAtual == TELA_TERMINAL) isBusy = true;
  #endif

  // If we are idle long enough AND not busy doing something important, we suspend.
  // We use the millis diff instead of powerCheckInactivity for the deep sleep so we avoid circular includes.
  extern unsigned long _lastActivityMs;
  if (_lastActivityMs > 0) {
    unsigned long idle = millis() - _lastActivityMs;
    if (idle >= INACTIVITY_SLEEP_MS && !isBusy) {
      powerSuspend(); // não retorna
    }
  }

  powerCheckInactivity(); // Only handles DIM now
  // ── Yield para watchdog ───────────────────────────────────
  delay(2);
}