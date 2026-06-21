#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  overflow_fs.h — Gerenciador de Filesystem (SPIFFS)
//
//  Gerencia o filesystem interno do ESP32, substituindo
//  SPIFFS por SPIFFS (mais rápido e confiável).
//  Funções para listar, ler e obter informações.
// ══════════════════════════════════════════════════════════

#if FEATURE_SPIFFS

#include <FS.h>
#include <SPIFFS.h>

static bool spiffsOK = false;

// ── Inicializar SPIFFS ──────────────────────────────────
static bool fsInit() {
  if (!spiffsOK) {
    spiffsOK = SPIFFS.begin(true);  // true = format on fail
    if (spiffsOK) {
      Serial.println("> SPIFFS montado com sucesso");
    } else {
      Serial.println("> ERRO: falha ao montar SPIFFS");
    }
  }
  return spiffsOK;
}

// ── Informações de uso ────────────────────────────────────
static size_t fsGetTotalBytes() {
  return spiffsOK ? SPIFFS.totalBytes() : 0;
}

static size_t fsGetUsedBytes() {
  return spiffsOK ? SPIFFS.usedBytes() : 0;
}

static size_t fsGetFreeBytes() {
  return fsGetTotalBytes() - fsGetUsedBytes();
}

// ── Verificar se arquivo existe ───────────────────────────
static bool fsExists(const char* path) {
  return spiffsOK && SPIFFS.exists(path);
}

// ── Ler arquivo como String ───────────────────────────────
static String fsReadFile(const char* path) {
  if (!spiffsOK) return "";
  File f = SPIFFS.open(path, "r");
  if (!f) return "";
  String content = f.readString();
  f.close();
  return content;
}

// ── Escrever arquivo ──────────────────────────────────────
static bool fsWriteFile(const char* path, const char* content) {
  if (!spiffsOK) return false;
  File f = SPIFFS.open(path, "w");
  if (!f) return false;
  f.print(content);
  f.close();
  return true;
}

// ── Deletar arquivo ───────────────────────────────────────
static bool fsDeleteFile(const char* path) {
  return spiffsOK && SPIFFS.remove(path);
}

// ── Obter referência ao FS (para File Explorer) ───────────
static fs::FS& fsGetFS() {
  return SPIFFS;
}

#else
// ── Stubs quando SPIFFS está desligado ──────────────────
static bool   fsInit()                              { return false; }
static size_t fsGetTotalBytes()                     { return 0; }
static size_t fsGetUsedBytes()                      { return 0; }
static size_t fsGetFreeBytes()                      { return 0; }
static bool   fsExists(const char*)                 { return false; }
static String fsReadFile(const char*)               { return ""; }
static bool   fsWriteFile(const char*, const char*) { return false; }
static bool   fsDeleteFile(const char*)             { return false; }
#endif

// ══════════════════════════════════════════════════════════
//  SD CARD (opcional, legado)
// ══════════════════════════════════════════════════════════

#if FEATURE_SD && (PIN_SD_CS >= 0)
#include <SD.h>
static bool sdOK = false;

static bool sdInit() {
  if (!sdOK) {
    sdOK = SD.begin(PIN_SD_CS);
  }
  return sdOK;
}
#else
static bool sdOK = false;
static bool sdInit() { return false; }
#endif
