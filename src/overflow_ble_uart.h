#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  overflow_ble_uart.h — BLE UART (Nordic UART Service)
//
//  Cria um servidor BLE com serviço UART para comunicação
//  serial virtual. Permite enviar/receber comandos via
//  apps como nRF Connect, Serial Bluetooth Terminal, etc.
//
//  HABILITAÇÃO: descomente FEATURE_BLE_UART no setup.h
// ══════════════════════════════════════════════════════════

#ifdef FEATURE_BLE_UART

#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// Nordic UART Service UUIDs
#define NUS_SERVICE_UUID  "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_RX_UUID       "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define NUS_TX_UUID       "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

// Buffer para dados recebidos
#define BLE_RX_BUF_SIZE  128
static char     bleRxBuf[BLE_RX_BUF_SIZE];
static int      bleRxLen     = 0;
static bool     bleRxReady   = false;
static bool     bleConnected = false;

static BLEServer*         pBLEServer = nullptr;
static BLECharacteristic* pTxChar    = nullptr;

// ── Callbacks do servidor ─────────────────────────────────
class BLEServerCB : public BLEServerCallbacks {
  void onConnect(BLEServer* server) override {
    bleConnected = true;
    Serial.println("> BLE: dispositivo conectado");
  }

  void onDisconnect(BLEServer* server) override {
    bleConnected = false;
    Serial.println("> BLE: dispositivo desconectado");
    // Reiniciar advertising para aceitar nova conexão
    server->startAdvertising();
  }
};

// ── Callbacks de recepção (RX) ────────────────────────────
class BLERxCB : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* pChar) override {
    std::string val = pChar->getValue();
    int len = min((int)val.length(), BLE_RX_BUF_SIZE - 1);
    memcpy(bleRxBuf, val.c_str(), len);
    bleRxBuf[len] = '\0';
    bleRxLen   = len;
    bleRxReady = true;
  }
};

// ── Inicializar BLE UART ──────────────────────────────────
static void bleInit() {
  BLEDevice::init("OVERFLOW");

  pBLEServer = BLEDevice::createServer();
  pBLEServer->setCallbacks(new BLEServerCB());

  BLEService* pService = pBLEServer->createService(NUS_SERVICE_UUID);

  // TX characteristic (ESP32 → Phone)
  pTxChar = pService->createCharacteristic(
    NUS_TX_UUID,
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pTxChar->addDescriptor(new BLE2902());

  // RX characteristic (Phone → ESP32)
  BLECharacteristic* pRxChar = pService->createCharacteristic(
    NUS_RX_UUID,
    BLECharacteristic::PROPERTY_WRITE |
    BLECharacteristic::PROPERTY_WRITE_NR
  );
  pRxChar->setCallbacks(new BLERxCB());

  pService->start();

  // Advertising
  BLEAdvertising* pAdv = BLEDevice::getAdvertising();
  pAdv->addServiceUUID(NUS_SERVICE_UUID);
  pAdv->setScanResponse(true);
  pAdv->setMinPreferred(0x06);
  pAdv->start();

  Serial.println("> BLE UART iniciado (OVERFLOW)");
}

// ── Enviar dados via BLE TX ───────────────────────────────
static void bleSend(const char* str) {
  if (bleConnected && pTxChar) {
    pTxChar->setValue((uint8_t*)str, strlen(str));
    pTxChar->notify();
  }
}

// ── Verificar se há dados recebidos ───────────────────────
static bool bleHasData() {
  return bleRxReady;
}

// ── Ler dados recebidos ───────────────────────────────────
static const char* bleGetData() {
  bleRxReady = false;
  return bleRxBuf;
}

// ── Loop BLE (chamar no loop principal) ───────────────────
static void bleLoop() {
  // BLE é event-driven, não precisa de polling
  // Mas podemos processar dados recebidos aqui
}

#else
// ── Stubs ─────────────────────────────────────────────────
static void bleInit()            {}
static void bleSend(const char*) {}
static bool bleHasData()         { return false; }
static const char* bleGetData()  { return ""; }
static void bleLoop()            {}
static bool bleConnected = false;
#endif
