#pragma once
#include "config.h"

#if FEATURE_SPIFFS
#include <SPIFFS.h>
#include <WiFi.h>

// ══════════════════════════════════════════════════════════
//  serial_fs.h — Transferência de arquivos via Serial
//
//  Protocolo simples para upload/download de arquivos
//  sem reflashar o SPIFFS inteiro.
//
//  Comandos (enviados pelo PC):
//    >>UPLOAD filename size   — envia arquivo para ESP32
//    >>DOWNLOAD filename      — baixa arquivo do ESP32
//    >>LIST                   — lista arquivos
//    >>DELETE filename        — exclui arquivo
//    >>FREE                   — espaço livre
// ══════════════════════════════════════════════════════════

static bool _sfsInitialized = false;

static void sfsInit() {
  if (!_sfsInitialized) {
    SPIFFS.begin(true);
    _sfsInitialized = true;
  }
}

// ── Upload: PC → ESP32 ───────────────────────────────────
static void sfsHandleUpload(const char* filename, uint32_t fileSize) {
  sfsInit();

  char path[40];
  snprintf(path, sizeof(path), "/%s", filename);

  File f = SPIFFS.open(path, "w");
  if (!f) {
    Serial.println(">>ERR Falha ao abrir arquivo");
    // Consumir bytes que viriam
    unsigned long t = millis();
    while (millis() - t < 5000) {
      if (Serial.available()) Serial.read();
      yield();
    }
    return;
  }

  Serial.println(">>READY");
  Serial.flush();

  // Receber dados
  uint32_t received = 0;
  unsigned long lastByte = millis();
  uint8_t buf[128];

  while (received < fileSize) {
    if (Serial.available()) {
      int toRead = min((int)sizeof(buf), (int)(fileSize - received));
      int got = Serial.readBytes(buf, toRead);
      if (got > 0) {
        f.write(buf, got);
        received += got;
        lastByte = millis();
      }
    }

    // Timeout de 10 segundos
    if (millis() - lastByte > 10000) {
      f.close();
      Serial.print(">>ERR Timeout. Recebidos: ");
      Serial.println(received);
      return;
    }
    yield();
  }

  f.close();

  Serial.print(">>OK ");
  Serial.println(received);
}

// ── Download: ESP32 → PC ─────────────────────────────────
static void sfsHandleDownload(const char* filename) {
  sfsInit();

  char path[40];
  snprintf(path, sizeof(path), "/%s", filename);

  File f = SPIFFS.open(path, "r");
  if (!f) {
    Serial.println(">>ERR Arquivo nao encontrado");
    return;
  }

  uint32_t fSize = f.size();
  Serial.print(">>FILE ");
  Serial.print(filename);
  Serial.print(" ");
  Serial.println(fSize);
  Serial.flush();
  delay(50);

  // Enviar dados
  uint8_t buf[128];
  while (f.available()) {
    int got = f.read(buf, sizeof(buf));
    Serial.write(buf, got);
    yield();
  }
  f.close();

  Serial.flush();
  delay(10);
  Serial.println("\n>>END");
}

// ── Listar arquivos ───────────────────────────────────────
static void sfsHandleList() {
  sfsInit();

  File root = SPIFFS.open("/");
  if (!root) {
    Serial.println(">>ERR Falha ao abrir /");
    return;
  }

  Serial.println(">>LIST");
  File f = root.openNextFile();
  while (f) {
    const char* name = f.name();
    const char* shortName = strrchr(name, '/');
    shortName = shortName ? shortName + 1 : name;

    Serial.print(f.isDirectory() ? "D " : "F ");
    Serial.print(shortName);
    Serial.print(" ");
    Serial.println(f.size());
    f = root.openNextFile();
  }
  Serial.println(">>END");
}

// ── Excluir arquivo ───────────────────────────────────────
static void sfsHandleDelete(const char* filename) {
  sfsInit();

  char path[40];
  snprintf(path, sizeof(path), "/%s", filename);

  if (SPIFFS.remove(path)) {
    Serial.println(">>OK Removido");
  } else {
    Serial.println(">>ERR Falha ao remover");
  }
}

// ── Espaço livre ──────────────────────────────────────────
static void sfsHandleFree() {
  sfsInit();

  Serial.print(">>FREE ");
  Serial.print(SPIFFS.totalBytes() - SPIFFS.usedBytes());
  Serial.print(" / ");
  Serial.print(SPIFFS.totalBytes());
}

// ── Informações do Sistema (SYSINFO) ──────────────────────
static void sfsHandleSysInfo() {
  sfsInit();
  uint32_t freeHeap = ESP.getFreeHeap();
  uint32_t uptime = millis() / 1000;
  int wifiStatus = (WiFi.status() == WL_CONNECTED) ? 1 : 0;
  uint32_t freeFs = SPIFFS.totalBytes() - SPIFFS.usedBytes();
  uint32_t totalFs = SPIFFS.totalBytes();

  Serial.printf(">>SYSINFO %lu %lu %d %lu %lu\n", (unsigned long)freeHeap, (unsigned long)uptime, wifiStatus, (unsigned long)freeFs, (unsigned long)totalFs);
}

// ═══════════════════════════════════════
//  PROCESSAR COMANDO SERIAL
// ═══════════════════════════════════════

// Chamada do loop principal quando há dados Serial
// Retorna true se consumiu o comando (era um comando FS)
static bool sfsProcessLine(const char* line) {
  // Só processa comandos que começam com >>
  if (line[0] != '>' || line[1] != '>') return false;

  const char* cmd = line + 2;

  if (strncmp(cmd, "UPLOAD ", 7) == 0) {
    // Parse: UPLOAD filename size
    char filename[30];
    unsigned long fsize = 0;
    if (sscanf(cmd + 7, "%29s %lu", filename, &fsize) == 2) {
      sfsHandleUpload(filename, fsize);
    } else {
      Serial.println(">>ERR Uso: >>UPLOAD filename tamanho");
    }
    return true;
  }

  if (strncmp(cmd, "DOWNLOAD ", 9) == 0) {
    char filename[30];
    sscanf(cmd + 9, "%29s", filename);
    sfsHandleDownload(filename);
    return true;
  }

  if (strcmp(cmd, "LIST") == 0) {
    sfsHandleList();
    return true;
  }

  if (strncmp(cmd, "DELETE ", 7) == 0) {
    char filename[30];
    sscanf(cmd + 7, "%29s", filename);
    sfsHandleDelete(filename);
    return true;
  }

  if (strcmp(cmd, "FREE") == 0) {
    sfsHandleFree();
    return true;
  }

  if (strcmp(cmd, "SYSINFO") == 0) {
    sfsHandleSysInfo();
    return true;
  }

  return false;
}

#else
static bool sfsProcessLine(const char*) { return false; }
#endif
