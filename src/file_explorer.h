#pragma once
#include "config.h"
#include "ui.h"
#include <FS.h>

// ══════════════════════════════════════════════════════════
//  file_explorer.h — Explorador + Leitor TXT + Menu Contexto
//
//  Ao selecionar um arquivo e pressionar AUX, abre um
//  menu de contexto com: Abrir, Excluir, Info.
// ══════════════════════════════════════════════════════════

#if FEATURE_LITTLEFS || FEATURE_SD

#if FEATURE_LITTLEFS
  #include <LittleFS.h>
#endif

// ═══════════════════════════════════════
//  DADOS — Lista de Arquivos
// ═══════════════════════════════════════

#define FILE_MAX_ENTRIES 20

struct FileEntry {
  char     name[28];
  uint32_t size;
  bool     isDir;
};

static FileEntry fileList[FILE_MAX_ENTRIES];
static int       fileCount  = 0;
static int       fileSel    = 0;
static int       fileScroll = 0;
static bool      lfsReady   = false;

// ═══════════════════════════════════════
//  DADOS — Viewer de Texto
// ═══════════════════════════════════════

#define TXT_MAX_LINES    60
#define TXT_LINE_LEN     38

static bool     txtViewing   = false;
static char     txtLines[TXT_MAX_LINES][TXT_LINE_LEN + 1];
static int      txtLineCount = 0;
static int      txtScroll    = 0;
static char     txtFileName[28] = "";

#define TXT_VISIBLE  ((ALTURA - HEADER_H - FOOTER_H - 4) / 10)

// ═══════════════════════════════════════
//  DADOS — Viewer de Mídia
// ═══════════════════════════════════════

static bool     imgViewing   = false;
static char     imgFileName[28] = "";

// ═══════════════════════════════════════
//  DADOS — Menu de Contexto
// ═══════════════════════════════════════

enum CtxAction {
  CTX_ABRIR = 0,
  CTX_EXCLUIR,
  CTX_INFO,
  CTX_COUNT
};

static const char* ctxLabels[] = { "Abrir", "Excluir", "Info" };

static bool  ctxOpen     = false;   // menu de contexto visível?
static int   ctxSel      = 0;      // item selecionado no contexto

// ═══════════════════════════════════════
//  INICIALIZAÇÃO
// ═══════════════════════════════════════

static void fileInitFS() {
  #if FEATURE_LITTLEFS
  if (!lfsReady) {
    lfsReady = LittleFS.begin(true);
  }
  #endif
}

// ═══════════════════════════════════════
//  LISTAGEM
// ═══════════════════════════════════════

static void fileListDir(fs::FS &fs, const char* path) {
  fileCount = 0;
  File root = fs.open(path);
  if (!root) return;

  File f = root.openNextFile();
  while (f && fileCount < FILE_MAX_ENTRIES) {
    const char* fullName = f.name();
    const char* shortName = strrchr(fullName, '/');
    shortName = shortName ? shortName + 1 : fullName;

    strncpy(fileList[fileCount].name, shortName, 27);
    fileList[fileCount].name[27] = '\0';
    fileList[fileCount].size     = f.size();
    fileList[fileCount].isDir    = f.isDirectory();
    fileCount++;
    f = root.openNextFile();
  }
}

// ═══════════════════════════════════════
//  HELPERS
// ═══════════════════════════════════════

static bool fileIsTxt(const char* name) {
  int len = strlen(name);
  if (len < 5) return false;
  return (name[len-4] == '.' &&
          (name[len-3] == 't' || name[len-3] == 'T') &&
          (name[len-2] == 'x' || name[len-2] == 'X') &&
          (name[len-1] == 't' || name[len-1] == 'T'));
}

static bool fileIsImg(const char* name) {
  int len = strlen(name);
  if (len < 5) return false;
  if (name[len-4] != '.') return false;
  
  char c1 = tolower(name[len-3]);
  char c2 = tolower(name[len-2]);
  char c3 = tolower(name[len-1]);
  
  if (c1 == 'b' && c2 == 'm' && c3 == 'p') return true;
  
  return false;
}

static bool fileLoadTxt(const char* name) {
  txtLineCount = 0;
  txtScroll    = 0;
  strncpy(txtFileName, name, 27);
  txtFileName[27] = '\0';

  #if FEATURE_LITTLEFS
  if (!lfsReady) return false;

  char path[32];
  snprintf(path, sizeof(path), "/%s", name);
  File f = LittleFS.open(path, "r");
  if (!f) return false;

  int col = 0;
  memset(txtLines[0], 0, TXT_LINE_LEN + 1);

  while (f.available() && txtLineCount < TXT_MAX_LINES) {
    char c = f.read();
    if (c == '\n' || c == '\r') {
      if (c == '\r' && f.peek() == '\n') f.read();
      txtLines[txtLineCount][col] = '\0';
      txtLineCount++;
      col = 0;
      if (txtLineCount < TXT_MAX_LINES)
        memset(txtLines[txtLineCount], 0, TXT_LINE_LEN + 1);
    } else if (col < TXT_LINE_LEN) {
      txtLines[txtLineCount][col++] = c;
    } else {
      txtLines[txtLineCount][col] = '\0';
      txtLineCount++;
      col = 0;
      if (txtLineCount < TXT_MAX_LINES) {
        memset(txtLines[txtLineCount], 0, TXT_LINE_LEN + 1);
        txtLines[txtLineCount][col++] = c;
      }
    }
  }
  if (col > 0 && txtLineCount < TXT_MAX_LINES) {
    txtLines[txtLineCount][col] = '\0';
    txtLineCount++;
  }
  f.close();
  return true;
  #else
  return false;
  #endif
}

// ═══════════════════════════════════════
//  VIEWER DE TEXTO
// ═══════════════════════════════════════

static void txtDrawViewer() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader(txtFileName);

  ui_drawFooter("BTN1:SCROLL", "BTN2:VOLTAR");

  int infoY = HEADER_H + 1;
  tft.setTextSize(1);
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(4, infoY);
  char infoBuf[30];
  snprintf(infoBuf, sizeof(infoBuf), "%d linhas", txtLineCount);
  tft.print(infoBuf);

  tft.drawFastHLine(0, infoY + 10, LARGURA, COR_CINZA_DIM);

  int startY = infoY + 13;
  int lineH  = 10;
  int visLines = min((int)TXT_VISIBLE - 2, txtLineCount - txtScroll);

  for (int i = 0; i < visLines; i++) {
    int idx = txtScroll + i;
    if (idx >= txtLineCount) break;
    tft.setTextColor(COR_NEON_GREEN);
    tft.setCursor(4, startY + i * lineH);
    tft.print(txtLines[idx]);
  }

  // Scrollbar
  if (txtLineCount > (int)TXT_VISIBLE - 2) {
    int barH = ALTURA - HEADER_H - FOOTER_H - 14;
    int barY = infoY + 12;
    int maxScroll = max(1, txtLineCount - (int)TXT_VISIBLE + 2);
    int thumbH = max(6, barH / max(1, txtLineCount / max(1, (int)TXT_VISIBLE - 2)));
    int thumbY = barY + (barH - thumbH) * txtScroll / maxScroll;
    tft.drawFastVLine(LARGURA - 3, barY, barH, COR_CINZA_DIM);
    tft.fillRect(LARGURA - 4, thumbY, 3, thumbH, COR_NEON_PINK);
  }
}

// ═══════════════════════════════════════
//  VIEWER DE IMAGEM
// ═══════════════════════════════════════

static void imgDrawViewer() {
  tft.fillScreen(COR_FUNDO);

  #if FEATURE_LITTLEFS
  if (!lfsReady) return;

  char path[32];
  snprintf(path, sizeof(path), "/%s", imgFileName);
  File f = LittleFS.open(path, "r");
  if (!f) {
    tft.setTextColor(COR_DANGER);
    tft.setCursor(4, 4);
    tft.print("Erro ao abrir imagem");
    ui_drawFooter(imgFileName, "BTN2:VOLTAR");
    return;
  }

  int drawH = ALTURA; // Permitir preencher toda a tela
  
  // BMP Parser Robusto (24-bit ou 16-bit RGB565)
  uint8_t header[54];
  if (f.read(header, 54) == 54 && header[0] == 'B' && header[1] == 'M') {
    uint32_t dataOffset = header[10] | (header[11] << 8) | (header[12] << 16) | (header[13] << 24);
    int32_t bmpWidth  = header[18] | (header[19] << 8) | (header[20] << 16) | (header[21] << 24);
    int32_t bmpHeight = header[22] | (header[23] << 8) | (header[24] << 16) | (header[25] << 24);
    uint16_t bpp      = header[28] | (header[29] << 8);
    
    bool flip = true;
    if (bmpHeight < 0) {
      bmpHeight = -bmpHeight;
      flip = false;
    }
    
    if (bpp == 24 || bpp == 16) {
      f.seek(dataOffset);
      
      uint32_t rowSize = (bmpWidth * bpp / 8 + 3) & ~3;
      uint8_t* rowData = (uint8_t*)malloc(rowSize);
      uint16_t* drawRow = (uint16_t*)malloc(bmpWidth * 2);
      
      int offsetX = (bmpWidth < LARGURA) ? (LARGURA - bmpWidth) / 2 : 0;
      int offsetY = (bmpHeight < drawH) ? (drawH - bmpHeight) / 2 : 0;
      int drawWidth = min((int)bmpWidth, (int)LARGURA);

      if (rowData && drawRow) {
        for (int row = 0; row < bmpHeight; row++) {
          f.read(rowData, rowSize);
          
          int yPos = flip ? (bmpHeight - 1 - row) : row;
          yPos += offsetY;

          // Cortar as partes da imagem que passarem do topo ou do fundo da tela
          if (yPos >= drawH || yPos < 0) continue;
          
          for (int col = 0; col < drawWidth; col++) {
            if (bpp == 24) {
              uint8_t b = rowData[col * 3];
              uint8_t g = rowData[col * 3 + 1];
              uint8_t r = rowData[col * 3 + 2];
              drawRow[col] = tft.color565(r, g, b);
            } else if (bpp == 16) {
              drawRow[col] = ((uint16_t*)rowData)[col];
            }
          }
          
          tft.drawRGBBitmap(offsetX, yPos, drawRow, drawWidth, 1);
        }
      }
      if (rowData) free(rowData);
      if (drawRow) free(drawRow);
    } else {
      tft.setTextColor(COR_DANGER);
      tft.setCursor(4, 4);
      tft.print("Erro: Use BMP 24-bit (cores)");
    }
  } else {
    tft.setTextColor(COR_DANGER);
    tft.setCursor(4, 4);
    tft.print("Erro: Header BMP Invalido");
  }
  
  f.close();
  #endif

  // Desenha o footer SOBRE a imagem para o usuário poder sair
  ui_drawFooter(imgFileName, "BTN2:VOLTAR");
}

// ═══════════════════════════════════════
//  MENU DE CONTEXTO
// ═══════════════════════════════════════

static void ctxDraw() {
  // Desenhar o menu popup sobre a lista
  int popW = 120;
  int popH = CTX_COUNT * 18 + 16;
  int popX = (LARGURA - popW) / 2;
  int popY = (ALTURA - popH) / 2;

  // Fundo com borda
  tft.fillRect(popX - 1, popY - 1, popW + 2, popH + 2, COR_NEON_PINK);
  tft.fillRect(popX, popY, popW, popH, COR_FUNDO);

  // Título
  tft.setTextSize(1);
  tft.setTextColor(COR_NEON_PINK);
  tft.setCursor(popX + 4, popY + 4);
  // Truncar nome se necessário
  char shortName[16];
  strncpy(shortName, fileList[fileSel].name, 15);
  shortName[15] = '\0';
  tft.print(shortName);

  tft.drawFastHLine(popX + 2, popY + 14, popW - 4, COR_CINZA_DIM);

  // Opções
  for (int i = 0; i < CTX_COUNT; i++) {
    int y = popY + 18 + i * 18;
    bool sel = (i == ctxSel);

    if (sel) {
      tft.fillRect(popX + 2, y, popW - 4, 16, COR_ITEM_SEL);
      tft.fillRect(popX + 2, y, 3, 16, COR_NEON_PINK);
    }

    tft.setTextSize(1);
    tft.setTextColor(sel ? COR_BRANCO : COR_CINZA);
    tft.setCursor(popX + 10, y + 4);
    tft.print(ctxLabels[i]);

    // Ícone de aviso para Excluir
    if (i == CTX_EXCLUIR) {
      tft.setTextColor(COR_DANGER);
      tft.setCursor(popX + popW - 20, y + 4);
      tft.print("!");
    }
  }
}

// ── Executar ação do contexto ─────────────────────────────
static void ctxExecute();

// ═══════════════════════════════════════
//  LISTA DE ARQUIVOS
// ═══════════════════════════════════════

static void fileDrawList() {
  int startY = CONTENT_Y;
  int lineH  = LIST_ITEM_H;

  tft.fillRect(0, startY, LARGURA, CONTENT_H, COR_FUNDO);

  int statusY = startY + 2;
  tft.setTextSize(1);

  #if FEATURE_LITTLEFS
  tft.setCursor(4, statusY);
  tft.setTextColor(lfsReady ? COR_NEON_GREEN : COR_DANGER);
  tft.print(lfsReady ? "[LFS OK]" : "[LFS ERR]");
  #endif

  startY += 12;
  tft.drawFastHLine(4, startY - 2, LARGURA - 8, COR_CINZA_DIM);

  if (fileCount == 0) {
    tft.setTextColor(COR_CINZA);
    tft.setCursor(4, startY + 6);
    tft.print("(vazio)");
    return;
  }

  int adjustedMaxVis = (CONTENT_H - 14) / lineH;
  int visCount = min(adjustedMaxVis, fileCount - fileScroll);

  for (int i = 0; i < visCount; i++) {
    int idx = fileScroll + i;
    int y   = startY + i * lineH;
    bool sel = (idx == fileSel);

    if (sel) {
      tft.fillRect(0, y, LARGURA, lineH, COR_ITEM_SEL);
      tft.fillRect(0, y, 3, lineH, COR_NEON_YELLOW);
    }

    tft.setTextSize(1);
    tft.setCursor(6, y + 4);

    if (fileList[idx].isDir) {
      tft.setTextColor(COR_NEON_YELLOW);
      tft.print("[D] ");
    } else if (fileIsTxt(fileList[idx].name)) {
      tft.setTextColor(COR_NEON_GREEN);
      tft.print("[T] ");
    } else if (fileIsImg(fileList[idx].name)) {
      tft.setTextColor(COR_NEON_CYAN);
      tft.print("[I] ");
    } else {
      tft.setTextColor(COR_CINZA_DIM);
      tft.print("    ");
    }

    tft.setTextColor(sel ? COR_BRANCO : COR_CINZA);
    tft.print(fileList[idx].name);

    if (!fileList[idx].isDir) {
      char sBuf[10];
      if (fileList[idx].size < 1024)
        sprintf(sBuf, "%luB", (unsigned long)fileList[idx].size);
      else
        sprintf(sBuf, "%luKB", (unsigned long)(fileList[idx].size / 1024));
      int sw = strlen(sBuf) * 6;
      tft.setTextColor(COR_CINZA_DIM);
      tft.setCursor(LARGURA - sw - 6, y + 4);
      tft.print(sBuf);
    }
  }
}

// ═══════════════════════════════════════
//  INFO DE ARQUIVO
// ═══════════════════════════════════════

static void fileShowInfo() {
  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);

  tft.setTextSize(1);
  int y = CONTENT_Y + 4;

  tft.setTextColor(COR_NEON_CYAN);
  tft.setCursor(4, y);
  tft.print("NOME:");
  tft.setTextColor(COR_BRANCO);
  tft.setCursor(40, y);
  tft.print(fileList[fileSel].name);
  y += 14;

  tft.setTextColor(COR_NEON_CYAN);
  tft.setCursor(4, y);
  tft.print("TAM:");
  tft.setTextColor(COR_BRANCO);
  tft.setCursor(40, y);
  char sBuf[20];
  sprintf(sBuf, "%lu bytes", (unsigned long)fileList[fileSel].size);
  tft.print(sBuf);
  y += 14;

  tft.setTextColor(COR_NEON_CYAN);
  tft.setCursor(4, y);
  tft.print("TIPO:");
  tft.setTextColor(COR_BRANCO);
  tft.setCursor(40, y);
  if (fileList[fileSel].isDir)
    tft.print("Diretorio");
  else if (fileIsTxt(fileList[fileSel].name))
    tft.print("Texto (.txt)");
  else if (fileIsImg(fileList[fileSel].name))
    tft.print("Imagem (Media)");
  else
    tft.print("Arquivo");

  delay(3000);
}

// ── Excluir arquivo ───────────────────────────────────────
static void fileDoDelete() {
  #if FEATURE_LITTLEFS
  if (!lfsReady) return;

  char path[32];
  snprintf(path, sizeof(path), "/%s", fileList[fileSel].name);

  tft.fillRect(0, CONTENT_Y, LARGURA, CONTENT_H, COR_FUNDO);
  tft.setTextSize(1);
  tft.setTextColor(COR_DANGER);
  tft.setCursor(4, CONTENT_Y + 4);
  tft.print("> Excluindo...");
  tft.setTextColor(COR_BRANCO);
  tft.setCursor(4, CONTENT_Y + 16);
  tft.print(fileList[fileSel].name);

  if (LittleFS.remove(path)) {
    tft.setTextColor(COR_NEON_GREEN);
    tft.setCursor(4, CONTENT_Y + 30);
    tft.print("OK! Arquivo removido.");
  } else {
    tft.setTextColor(COR_DANGER);
    tft.setCursor(4, CONTENT_Y + 30);
    tft.print("Erro ao excluir!");
  }

  delay(1500);

  // Recarregar lista
  fileSel = 0;
  fileScroll = 0;
  fileListDir(LittleFS, "/");
  #endif
}

// ── Executar ação do contexto (definição) ─────────────────
static void ctxExecute() {
  ctxOpen = false;

  switch (ctxSel) {
    case CTX_ABRIR:
      if (fileIsTxt(fileList[fileSel].name)) {
        if (fileLoadTxt(fileList[fileSel].name)) {
          txtViewing = true;
          txtDrawViewer();
          return;
        }
      } else if (fileIsImg(fileList[fileSel].name)) {
        strncpy(imgFileName, fileList[fileSel].name, 27);
        imgFileName[27] = '\0';
        imgViewing = true;
        imgDrawViewer();
        return;
      }
      // Se não é suportado nativamente, mostrar info
      fileShowInfo();
      break;

    case CTX_EXCLUIR:
      fileDoDelete();
      break;

    case CTX_INFO:
      fileShowInfo();
      break;
  }

  // Voltar para lista
  fileDrawList();
}

// ═══════════════════════════════════════
//  TELA: EXPLORADOR
// ═══════════════════════════════════════

void telaFiles() {
  tft.fillScreen(COR_FUNDO);
  ui_drawHeader("ARQUIVOS");

  ui_drawFooter("BTN1:NAVEGAR", "BTN2:MENU");

  txtViewing = false;
  imgViewing = false;
  ctxOpen    = false;
  fileInitFS();
  fileSel    = 0;
  fileScroll = 0;

  #if FEATURE_LITTLEFS
  if (lfsReady) fileListDir(LittleFS, "/");
  #endif

  fileDrawList();
}

void telaFilesUpdate() {}

void telaFilesScroll(int dir) {
  if (txtViewing) {
    if (txtLineCount <= (int)TXT_VISIBLE - 2) return;
    txtScroll += dir;
    int maxScroll = txtLineCount - (int)TXT_VISIBLE + 2;
    if (txtScroll < 0) txtScroll = maxScroll;
    if (txtScroll > maxScroll) txtScroll = 0;
    txtDrawViewer();
    return;
  }

  if (imgViewing) {
    return; // Nenhuma ação de scroll no visualizador de imagem por enquanto
  }

  if (ctxOpen) {
    // Scroll no menu de contexto
    ctxSel += dir;
    if (ctxSel < 0) ctxSel = CTX_COUNT - 1;
    if (ctxSel >= CTX_COUNT) ctxSel = 0;
    ctxDraw();
    return;
  }

  // Scroll na lista
  if (fileCount <= 0) return;
  fileSel += dir;
  if (fileSel < 0)          fileSel = fileCount - 1;
  if (fileSel >= fileCount)  fileSel = 0;

  int maxVis = (CONTENT_H - 14) / LIST_ITEM_H;
  if (fileSel < fileScroll)             fileScroll = fileSel;
  if (fileSel >= fileScroll + maxVis)   fileScroll = fileSel - maxVis + 1;

  fileDrawList();
}

void telaFilesOpen() {
  if (txtViewing) {
    txtViewing = false;
    telaFiles();
    return;
  }
  if (imgViewing) {
    imgViewing = false;
    telaFiles();
    return;
  }

  if (ctxOpen) {
    // Executar ação selecionada
    ctxExecute();
    return;
  }

  // Abrir menu de contexto
  if (fileCount <= 0 || fileSel >= fileCount) return;
  if (fileList[fileSel].isDir) return;  // Não abre contexto em diretórios

  ctxOpen = true;
  ctxSel  = 0;
  ctxDraw();
}

#else
void telaFiles()              {}
void telaFilesUpdate()        {}
void telaFilesScroll(int)     {}
void telaFilesOpen()          {}
static bool txtViewing = false;
static bool imgViewing = false;
static bool ctxOpen    = false;
#endif
