#pragma once
#include "config.h"
#include "ui.h"

// ══════════════════════════════════════════════════════════
//  terminal.h — Terminal de comandos estilo hacker
//
//  Funcionalidades:
//    • Prompt estilo "overflow@cyberdeck:~$"
//    • Histórico de comandos scrollável
//    • Comandos built-in: help, sysinfo, scan, reboot, etc
//    • Input via Serial (ou BLE UART quando habilitado)
//    • Efeito de digitação para output
//    • Cores por tipo: comando=verde, resultado=ciano, erro=red
// ══════════════════════════════════════════════════════════

#if FEATURE_TERMINAL

// ── Configuração do terminal ──────────────────────────────
#define TERM_MAX_LINES    50        // máximo de linhas no histórico
#define TERM_LINE_LEN     45        // caracteres por linha
#define TERM_VISIBLE_LINES ((ALTURA - HEADER_H - FOOTER_H - 4) / 10)
#define TERM_PROMPT       "> "

// ── Tipos de linha ────────────────────────────────────────
enum TermLineType : uint8_t {
  TERM_CMD    = 0,    // comando digitado (verde)
  TERM_OUTPUT = 1,    // resultado (ciano)
  TERM_ERROR  = 2,    // erro (vermelho)
  TERM_SYSTEM = 3,    // sistema (rosa)
  TERM_INFO   = 4     // info (cinza)
};

struct TermLine {
  char     text[TERM_LINE_LEN + 1];
  uint8_t  type;
};

// ── Estado do terminal ────────────────────────────────────
static TermLine  termLines[TERM_MAX_LINES];
static int       termCount  = 0;
static int       termScroll = 0;
static char      termInput[TERM_LINE_LEN + 1] = "";
static int       termInputLen = 0;
static bool      termCursorOn = false;
static unsigned long termCursorTimer = 0;

// ── Adicionar linha ao terminal ───────────────────────────
static void termAddLine(const char* text, TermLineType type) {
  if (termCount >= TERM_MAX_LINES) {
    // Shift tudo para cima (remove a linha mais antiga)
    memmove(&termLines[0], &termLines[1],
            sizeof(TermLine) * (TERM_MAX_LINES - 1));
    termCount = TERM_MAX_LINES - 1;
  }

  strncpy(termLines[termCount].text, text, TERM_LINE_LEN);
  termLines[termCount].text[TERM_LINE_LEN] = '\0';
  termLines[termCount].type = type;
  termCount++;

  // Auto-scroll para o final
  if (termCount > TERM_VISIBLE_LINES) {
    termScroll = termCount - TERM_VISIBLE_LINES;
  }
}

// ── Cor por tipo de linha ─────────────────────────────────
static uint16_t termGetColor(uint8_t type) {
  switch (type) {
    case TERM_CMD:    return COR_NEON_GREEN;
    case TERM_OUTPUT: return COR_NEON_CYAN;
    case TERM_ERROR:  return COR_DANGER;
    case TERM_SYSTEM: return COR_NEON_PINK;
    case TERM_INFO:   return COR_CINZA;
    default:          return COR_BRANCO;
  }
}

// ═══════════════════════════════════════
//  PROCESSAR COMANDO
// ═══════════════════════════════════════

static void termProcessCmd(const char* cmd) {
  // Registrar comando no histórico
  char cmdLine[TERM_LINE_LEN + 3];
  snprintf(cmdLine, sizeof(cmdLine), "%s%s", TERM_PROMPT, cmd);
  termAddLine(cmdLine, TERM_CMD);

  // ── Comando: help ───────────────────────────────────────
  if (strcmp(cmd, "help") == 0 || strcmp(cmd, "?") == 0) {
    termAddLine("== COMANDOS DISPONIVEIS ==", TERM_SYSTEM);
    termAddLine("help      - mostra esta ajuda", TERM_OUTPUT);
    termAddLine("sysinfo   - info do sistema", TERM_OUTPUT);
    termAddLine("scan wifi - escanear redes WiFi", TERM_OUTPUT);
    termAddLine("scan bt   - escanear Bluetooth", TERM_OUTPUT);
    termAddLine("ls        - listar arquivos", TERM_OUTPUT);
    termAddLine("uptime    - tempo ligado", TERM_OUTPUT);
    termAddLine("heap      - memoria disponivel", TERM_OUTPUT);
    termAddLine("clear     - limpar tela", TERM_OUTPUT);
    termAddLine("reboot    - reiniciar sistema", TERM_OUTPUT);
    termAddLine("whoami    - quem sou eu?", TERM_OUTPUT);
    termAddLine("suspend   - modo de baixo consumo", TERM_OUTPUT);
  }

  // ── Comando: sysinfo ────────────────────────────────────
  else if (strcmp(cmd, "sysinfo") == 0) {
    char buf[TERM_LINE_LEN];
    termAddLine("== SYSTEM INFO ==", TERM_SYSTEM);
    snprintf(buf, sizeof(buf), "CPU: %lu MHz", (unsigned long)ESP.getCpuFreqMHz());
    termAddLine(buf, TERM_OUTPUT);
    snprintf(buf, sizeof(buf), "HEAP: %lu KB livres",
             (unsigned long)(ESP.getFreeHeap() / 1024));
    termAddLine(buf, TERM_OUTPUT);
    snprintf(buf, sizeof(buf), "FLASH: %lu MB",
             (unsigned long)(ESP.getFlashChipSize() / (1024 * 1024)));
    termAddLine(buf, TERM_OUTPUT);
    snprintf(buf, sizeof(buf), "FW: %s %s", OS_NAME, OS_VERSION);
    termAddLine(buf, TERM_OUTPUT);
  }

  // ── Comando: uptime ─────────────────────────────────────
  else if (strcmp(cmd, "uptime") == 0) {
    unsigned long s = millis() / 1000;
    char buf[TERM_LINE_LEN];
    snprintf(buf, sizeof(buf), "uptime: %02lu:%02lu:%02lu",
             s / 3600, (s / 60) % 60, s % 60);
    termAddLine(buf, TERM_OUTPUT);
  }

  // ── Comando: heap ───────────────────────────────────────
  else if (strcmp(cmd, "heap") == 0) {
    char buf[TERM_LINE_LEN];
    snprintf(buf, sizeof(buf), "free heap: %lu bytes",
             (unsigned long)ESP.getFreeHeap());
    termAddLine(buf, TERM_OUTPUT);
    snprintf(buf, sizeof(buf), "min heap: %lu bytes",
             (unsigned long)ESP.getMinFreeHeap());
    termAddLine(buf, TERM_OUTPUT);
  }

  // ── Comando: clear ──────────────────────────────────────
  else if (strcmp(cmd, "clear") == 0) {
    termCount  = 0;
    termScroll = 0;
  }

  // ── Comando: reboot ─────────────────────────────────────
  else if (strcmp(cmd, "reboot") == 0) {
    termAddLine("reiniciando em 2s...", TERM_SYSTEM);
    // O reboot real é feito após o draw
  }

  // ── Comando: whoami ─────────────────────────────────────
  else if (strcmp(cmd, "whoami") == 0) {
    termAddLine("OVERFLOW // System Ready", TERM_SYSTEM);
    termAddLine("\"Break the limits.\"", TERM_INFO);
  }

  // ── Comando: ls ─────────────────────────────────────────
  else if (strcmp(cmd, "ls") == 0) {
    #if FEATURE_LITTLEFS
    if (LittleFS.begin(false)) {
      File root = LittleFS.open("/");
      if (root) {
        File f = root.openNextFile();
        int count = 0;
        while (f) {
          char buf[TERM_LINE_LEN];
          snprintf(buf, sizeof(buf), "%s%s  %lu bytes",
                   f.isDirectory() ? "[DIR] " : "      ",
                   f.name(),
                   (unsigned long)f.size());
          termAddLine(buf, TERM_OUTPUT);
          count++;
          f = root.openNextFile();
        }
        if (count == 0) {
          termAddLine("(vazio)", TERM_INFO);
        }
      } else {
        termAddLine("erro ao abrir /", TERM_ERROR);
      }
    } else {
      termAddLine("LittleFS nao montado", TERM_ERROR);
    }
    #else
    termAddLine("filesystem desabilitado", TERM_ERROR);
    #endif
  }

  // ── Comando: scan wifi ──────────────────────────────────
  else if (strcmp(cmd, "scan wifi") == 0) {
    #if FEATURE_WIFI
    termAddLine("escaneando WiFi...", TERM_SYSTEM);
    // O scan real é feito externamente; aqui mostramos o que temos
    WiFi.mode(WIFI_STA);
    WiFi.disconnect();
    int n = WiFi.scanNetworks();
    if (n <= 0) {
      termAddLine("nenhuma rede encontrada", TERM_INFO);
    } else {
      char buf[TERM_LINE_LEN];
      snprintf(buf, sizeof(buf), "%d redes encontradas:", n);
      termAddLine(buf, TERM_OUTPUT);
      for (int i = 0; i < min(n, 8); i++) {
        snprintf(buf, sizeof(buf), "  %s (%ddBm)",
                 WiFi.SSID(i).c_str(), WiFi.RSSI(i));
        termAddLine(buf, TERM_OUTPUT);
      }
      WiFi.scanDelete();
    }
    #else
    termAddLine("WiFi desabilitado", TERM_ERROR);
    #endif
  }

  // ── Comando: scan bt ────────────────────────────────────
  else if (strcmp(cmd, "scan bt") == 0) {
    #if FEATURE_BT
    termAddLine("BT scan nao implementado no terminal", TERM_INFO);
    termAddLine("use o app BT SCAN no menu", TERM_INFO);
    #else
    termAddLine("Bluetooth desabilitado", TERM_ERROR);
    #endif
  }

  // ── Comando: suspend ────────────────────────────────────
  else if (strcmp(cmd, "suspend") == 0) {
    termAddLine("entrando em deep sleep...", TERM_SYSTEM);
    // O suspend real é feito externamente
  }

  // ── Comando desconhecido ────────────────────────────────
  else if (strlen(cmd) > 0) {
    char buf[TERM_LINE_LEN];
    snprintf(buf, sizeof(buf), "cmd nao encontrado: %s", cmd);
    termAddLine(buf, TERM_ERROR);
    termAddLine("digite 'help' para ajuda", TERM_INFO);
  }
}

// ═══════════════════════════════════════
//  DESENHAR TERMINAL
// ═══════════════════════════════════════

static void termDraw() {
  int startY = HEADER_H + 2;
  int lineH  = 10;

  // Fundo do terminal
  tft.fillRect(0, startY, LARGURA, ALTURA - HEADER_H - FOOTER_H, COR_TERMINAL_BG);

  tft.setTextSize(1);

  // Desenhar linhas visíveis
  int visLines = TERM_VISIBLE_LINES;
  for (int i = 0; i < visLines && (termScroll + i) < termCount; i++) {
    int idx = termScroll + i;
    int y = startY + 2 + i * lineH;

    tft.setTextColor(termGetColor(termLines[idx].type));
    tft.setCursor(4, y);
    tft.print(termLines[idx].text);
  }

  // Linha de input (na parte inferior da área do terminal)
  int inputY = ALTURA - FOOTER_H - lineH - 2;
  tft.fillRect(0, inputY, LARGURA, lineH + 2, COR_FUNDO);
  tft.drawFastHLine(0, inputY, LARGURA, COR_NEON_GREEN);

  tft.setTextColor(COR_NEON_GREEN);
  tft.setCursor(4, inputY + 2);
  tft.print(TERM_PROMPT);
  tft.print(termInput);

  // Cursor piscante
  if (termCursorOn) {
    int cx = 4 + (strlen(TERM_PROMPT) + termInputLen) * 6;
    tft.fillRect(cx, inputY + 2, 6, 8, COR_NEON_GREEN);
  }
}

// ═══════════════════════════════════════
//  TELA: TERMINAL
// ═══════════════════════════════════════

void telaTerminal() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("TERMINAL");
  ui_drawNavFooter();

  // Mensagem de boas-vindas
  termAddLine("================================", TERM_SYSTEM);
  termAddLine(" " OS_NAME " " OS_VERSION " // Terminal", TERM_SYSTEM);
  termAddLine("================================", TERM_SYSTEM);
  termAddLine("digite 'help' para comandos", TERM_INFO);
  termAddLine("", TERM_INFO);

  termDraw();
}

// ── Update do terminal (cursor + input serial) ────────────
static unsigned long _termLastUpdate = 0;

void telaTerminalUpdate() {
  bool needRedraw = false;

  // Cursor blink
  if (millis() - termCursorTimer > CURSOR_BLINK_MS) {
    termCursorOn = !termCursorOn;
    termCursorTimer = millis();
    needRedraw = true;
  }

  // Ler input da Serial
  while (Serial.available()) {
    char c = Serial.read();

    if (c == '\n' || c == '\r') {
      if (termInputLen > 0) {
        termInput[termInputLen] = '\0';
        termProcessCmd(termInput);
        termInputLen = 0;
        termInput[0] = '\0';
        needRedraw = true;

        // Comandos especiais que precisam de ação pós-draw
        // (reboot e suspend são tratados no loop principal)
      }
    } else if (c == '\b' || c == 127) {
      // Backspace
      if (termInputLen > 0) {
        termInputLen--;
        termInput[termInputLen] = '\0';
        needRedraw = true;
      }
    } else if (c >= 32 && c < 127 && termInputLen < TERM_LINE_LEN - 1) {
      termInput[termInputLen++] = c;
      termInput[termInputLen] = '\0';
      needRedraw = true;
    }
  }

  if (needRedraw) {
    termDraw();
  }
}

void termScrollNext() {
  if (termCount > TERM_VISIBLE_LINES) {
    termScroll++;
    if (termScroll > termCount - TERM_VISIBLE_LINES) {
      termScroll = 0;  // wrap around
    }
    termDraw();
  }
}

#else
// ── Stubs ─────────────────────────────────────────────────
void telaTerminal()        {}
void telaTerminalUpdate()  {}
void termScrollNext()      {}
#endif
