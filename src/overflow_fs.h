#pragma once
#include "config.h"

// ══════════════════════════════════════════════════════════
//  overflow_fs.h — Gerenciador de Filesystem (LittleFS)
//
//  Gerencia o filesystem interno do ESP32, substituindo
//  SPIFFS por LittleFS (mais rápido e confiável).
//  Funções para listar, ler e obter informações.
// ══════════════════════════════════════════════════════════

#if FEATURE_LITTLEFS

#include <FS.h>
#include <LittleFS.h>

static bool lfsOK = false;

// ── Inicializar LittleFS ──────────────────────────────────
static bool fsInit() {
  if (!lfsOK) {
    lfsOK = LittleFS.begin(true);  // true = format on fail
    if (lfsOK) {
      Serial.println("> LittleFS montado com sucesso");
    } else {
      Serial.println("> ERRO: falha ao montar LittleFS");
    }
  }
  return lfsOK;
}

// ── Informações de uso ────────────────────────────────────
static size_t fsGetTotalBytes() {
  return lfsOK ? LittleFS.totalBytes() : 0;
}

static size_t fsGetUsedBytes() {
  return lfsOK ? LittleFS.usedBytes() : 0;
}

static size_t fsGetFreeBytes() {
  return fsGetTotalBytes() - fsGetUsedBytes();
}

// ── Verificar se arquivo existe ───────────────────────────
static bool fsExists(const char* path) {
  return lfsOK && LittleFS.exists(path);
}

// ── Ler arquivo como String ───────────────────────────────
static String fsReadFile(const char* path) {
  if (!lfsOK) return "";
  File f = LittleFS.open(path, "r");
  if (!f) return "";
  String content = f.readString();
  f.close();
  return content;
}

// ── Escrever arquivo ──────────────────────────────────────
static bool fsWriteFile(const char* path, const char* content) {
  if (!lfsOK) return false;
  File f = LittleFS.open(path, "w");
  if (!f) return false;
  f.print(content);
  f.close();
  return true;
}

// ── Deletar arquivo ───────────────────────────────────────
static bool fsDeleteFile(const char* path) {
  return lfsOK && LittleFS.remove(path);
}

// ── Obter referência ao FS (para File Explorer) ───────────
static fs::FS& fsGetFS() {
  return LittleFS;
}

#else
// ── Stubs quando LittleFS está desligado ──────────────────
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
