#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  overflow_ble_uart.h — BLE UART (Nordic UART Service)
//
//  Nordic UART Service (NUS) UUIDs:
//    Service: 6E400001-B5A3-F393-E0A9-E50E24DCCA9E
//    RX char: 6E400002  (Phone -> ESP32)
//    TX char: 6E400003  (ESP32 -> Phone)
//
//  Apps compativeis:
//    - "Serial Bluetooth Terminal" (Android/iOS)
//    - "nRF Connect" (Android/iOS)
//    - "LightBlue" (iOS)
//
//  BLE init unificado: BLEDevice::init() chamado UMA VEZ
//  (BT Scan e BLE UART compartilham o mesmo stack BLE)
//
//  FreeRTOS: BLE UART roda no Core 0 (event-driven via callbacks)
// ══════════════════════════════════════════════════════════

#ifdef FEATURE_BLE_UART
#if FEATURE_BT

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// Nordic UART Service UUIDs
#define NUS_SERVICE_UUID  "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX_UUID       "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_TX_UUID       "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

// Buffers thread-safe
#define BLE_RX_BUF_SIZE  256
static char     bleRxBuf[BLE_RX_BUF_SIZE];
static volatile int      bleRxLen     = 0;
static volatile bool     bleRxReady   = false;
static volatile bool     bleConnected = false;

static BLEServer*         pBLEServer  = nullptr;
static BLECharacteristic* pTxChar     = nullptr;

// ── Callbacks do servidor ─────────────────────────────────
class BLEServerCB : public BLEServerCallbacks {
  void onConnect(BLEServer* server) override {
    bleConnected = true;
    Serial.println("> BLE UART: conectado");
    // Envia prompt de boas-vindas
    delay(100);
    if (pTxChar) {
      const char* welcome = "\r\n[OVERFLOW BLE UART]\r\n> ";
      pTxChar->setValue((uint8_t*)welcome, strlen(welcome));
      pTxChar->notify();
    }
  }
  void onDisconnect(BLEServer* server) override {
    bleConnected = false;
    Serial.println("> BLE UART: desconectado");
    // Reiniciar advertising
    server->startAdvertising();
  }
};

// ── Callback de recepcao (Phone -> ESP32) ─────────────────
class BLERxCB : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) override {
    std::string val = pChar->getValue();
    int len = min((int)val.length(), BLE_RX_BUF_SIZE - 1);
    memcpy(bleRxBuf, val.c_str(), len);
    bleRxBuf[len] = '\0';
    bleRxLen      = len;
    bleRxReady    = true;
  }
};

// ── Inicializar BLE UART ──────────────────────────────────
// DEVE ser chamado APOS BLEDevice::init() (feito no bt_tools.h)
static void bleUartStart() {
  // BLEDevice::init() ja foi chamado em btInit() / bt_tools.h
  // Apenas criar o servidor NUS

  pBLEServer = BLEDevice::createServer();
  pBLEServer->setCallbacks(new BLEServerCB());

  BLEService* pService = pBLEServer->createService(NUS_SERVICE_UUID);

  // TX: ESP32 -> Phone (NOTIFY)
  pTxChar = pService->createCharacteristic(
    NUS_TX_UUID,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxChar->addDescriptor(new BLE2902());

  // RX: Phone -> ESP32 (WRITE)
  BLECharacteristic* pRxChar = pService->createCharacteristic(
    NUS_RX_UUID,
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_WRITE_NR
  );
  pRxChar->setCallbacks(new BLERxCB());

  pService->start();

  // Advertising com nome + UUID do NUS
  BLEAdvertising* pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(NUS_SERVICE_UUID);
  pAdv->setScanResponse(true);
  pAdv->setMinPreferred(0x06);
  pAdv->start();

  Serial.println("> BLE UART: NUS ativo (OVERFLOW)");
}

// ── Inicializacao completa (BLE device + UART) ────────────
// Chamada uma vez no setup() — gerencia o BLEDevice::init()
static void bleInit() {
  // Inicializa o stack BLE (compartilhado com bt_tools.h)
  if (!BLEDevice::getInitialized()) {
    BLEDevice::init("OVERFLOW");
    Serial.println("> BLE: stack inicializado (OVERFLOW)");
  }
  bleUartStart();
}

// ── Enviar string via TX ──────────────────────────────────
static void bleSend(const char* str) {
  if (!bleConnected || !pTxChar) return;
  // Enviar em chunks de 20 bytes (BLE MTU padrao)
  int len = strlen(str);
  int sent = 0;
  while (sent < len) {
    int chunk = min(len - sent, 20);
    pTxChar->setValue((uint8_t*)(str + sent), chunk);
    pTxChar->notify();
    sent += chunk;
    delay(10);  // evitar overflow do buffer BLE
  }
}

// ── Enviar linha com CRLF ─────────────────────────────────
static void bleSendLine(const char* str) {
  bleSend(str);
  bleSend("\r\n");
}

// ── Verificar/Ler dados recebidos ─────────────────────────
static bool bleHasData() { return bleRxReady; }

static const char* bleGetData() {
  bleRxReady = false;
  return bleRxBuf;
}

// ── Loop (event-driven, nada a fazer aqui) ────────────────
static void bleLoop() {}

#else  // FEATURE_BT desligado mas FEATURE_BLE_UART ligado
static void bleInit()            {}
static void bleSend(const char*) {}
static void bleSendLine(const char*) {}
static bool bleHasData()         { return false; }
static const char* bleGetData()  { return ""; }
static void bleLoop()            {}
static volatile bool bleConnected = false;
#endif  // FEATURE_BT

#else   // FEATURE_BLE_UART desligado
static void bleInit()            {}
static void bleSend(const char*) {}
static void bleSendLine(const char*) {}
static bool bleHasData()         { return false; }
static const char* bleGetData()  { return ""; }
static void bleLoop()            {}
static volatile bool bleConnected = false;
#endif  // FEATURE_BLE_UART
