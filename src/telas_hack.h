#pragma once
#include "config.h"
#include "ui.h"
// wifi_tools.h e overflow_attack_wifi.h são incluídos pelo Overflow.ino
// antes deste arquivo, na ordem correta. Não reincluir aqui.

// ══════════════════════════════════════════════════════════
//  telas_hack.h — Interface de Ataques 802.11
//
//  Layout da tela (135×240 TTGO T-Display):
//  ┌──────────────────────────────┐
//  │ HEADER "OFFENSIVE"           │ 16px
//  ├──────────────────────────────┤
//  │ STATUS BAR (IDLE/ATIVO)      │ 14px
//  ├──────────────────────────────┤
//  │ ITEM 1  [BEACON SPAM]        │ 22px
//  │ ITEM 2  [RICK ROLL  ]        │ 22px
//  │ ITEM 3  [DEAUTH     ]        │ 22px
//  │ ITEM 4  [PARAR      ]        │ 22px
//  ├──────────────────────────────┤
//  │ FOOTER  BTN1:NAV BTN2:EXEC   │ ~8px
//  └──────────────────────────────┘
// ══════════════════════════════════════════════════════════

static int hackSel = 0;

struct HackOption {
  const char* nome;
  const char* descricao;
  AttackType  tipo;
  uint16_t    cor;
};

static const HackOption hackOpts[] = {
  { "BEACON SPAM",  "SSIDs aleatorios ch1/6/11",  ATTACK_BEACON_RANDOM,   COR_DANGER       },
  { "RICK ROLL",    "8 APs da letra da musica",    ATTACK_BEACON_RICKROLL, COR_NEON_YELLOW  },
  { "DEAUTH FLOOD", "desautentica alvos do scan",  ATTACK_DEAUTH_FLOOD,    COR_NEON_PINK    },
  { "PARAR",        "encerra ataque ativo",        ATTACK_NONE,            COR_NEON_GREEN   },
};
static const int HACK_N = 4;

// ── Constantes de layout ──────────────────────────────────
#define HACK_STATUS_Y   (HEADER_H + 1)
#define HACK_STATUS_H   14
#define HACK_ITEMS_Y    (HACK_STATUS_Y + HACK_STATUS_H + 2)
#define HACK_ITEM_H     22
#define HACK_FOOTER_Y   (ALTURA - 10)

// ── Desenha a status bar ──────────────────────────────────
static void hackDrawStatus() {
  tft.fillRect(0, HACK_STATUS_Y, LARGURA, HACK_STATUS_H, COR_FUNDO);

  if (currentAttack != ATTACK_NONE) {
    // Indicador verde pulsante + nome do ataque + contador
    tft.fillCircle(7, HACK_STATUS_Y + HACK_STATUS_H / 2, 3, COR_NEON_GREEN);
    tft.setTextSize(1);
    tft.setTextColor(COR_NEON_GREEN);
    tft.setCursor(14, HACK_STATUS_Y + 3);

    // Nome do ataque ativo
    int idx = (int)currentAttack - 1;
    if (idx >= 0 && idx < HACK_N - 1) {
      tft.print(hackOpts[idx].nome);
    }

    // Contador de pacotes (alinhado à direita)
    char pkts[14];
    snprintf(pkts, 14, "%d pkt", (int)attackCount);
    int pw = strlen(pkts) * 6;
    tft.setTextColor(COR_NEON_YELLOW);
    tft.setCursor(LARGURA - pw - 3, HACK_STATUS_Y + 3);
    tft.print(pkts);
  } else {
    tft.fillCircle(7, HACK_STATUS_Y + HACK_STATUS_H / 2, 3, COR_CINZA_DIM);
    tft.setTextSize(1);
    tft.setTextColor(COR_CINZA_DIM);
    tft.setCursor(14, HACK_STATUS_Y + 3);
    tft.print("INATIVO");
  }

  // Linha divisória
  tft.drawFastHLine(0, HACK_STATUS_Y + HACK_STATUS_H, LARGURA, COR_CINZA_DIM);
}

// ── Desenha UM item do menu de hack ──────────────────────
static void hackDrawItem(int i, bool sel) {
  int y = HACK_ITEMS_Y + i * HACK_ITEM_H;
  const HackOption& opt = hackOpts[i];

  // Fundo
  bool isActive = (currentAttack != ATTACK_NONE && currentAttack == opt.tipo);
  uint16_t bg = sel ? COR_ITEM_SEL : COR_FUNDO;
  tft.fillRect(0, y, LARGURA, HACK_ITEM_H - 1, bg);

  // Barra lateral
  if (sel) {
    tft.fillRect(0, y, 4, HACK_ITEM_H - 1, opt.cor);
  } else if (isActive) {
    // Item ativo tem barra verde pulsante
    tft.fillRect(0, y, 2, HACK_ITEM_H - 1, COR_NEON_GREEN);
  }

  // Ícone — quadrado colorido 8×8 ou indicador de ativo
  int iconX = 8, iconY = y + 7;
  if (isActive) {
    tft.fillRect(iconX, iconY, 8, 8, COR_NEON_GREEN);
  } else if (sel) {
    tft.drawRect(iconX, iconY, 8, 8, opt.cor);
    tft.fillRect(iconX + 2, iconY + 2, 4, 4, opt.cor);
  } else {
    tft.drawRect(iconX, iconY, 8, 8, COR_CINZA_DIM);
  }

  // Nome do ataque
  tft.setTextSize(1);
  tft.setTextColor(sel ? COR_BRANCO : (isActive ? COR_NEON_GREEN : COR_CINZA));
  tft.setCursor(22, y + 4);
  tft.print(opt.nome);

  // Descrição (linha 2, fonte menor, cinza)
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(22, y + 13);
  tft.print(opt.descricao);

  // Separador
  tft.drawFastHLine(4, y + HACK_ITEM_H - 1, LARGURA - 8, COR_CINZA_DIM);
}

// ── Desenha todos os items ────────────────────────────────
static void hackDrawItems() {
  // Limpa área dos items
  tft.fillRect(0, HACK_ITEMS_Y, LARGURA,
               HACK_N * HACK_ITEM_H + 2, COR_FUNDO);

  for (int i = 0; i < HACK_N; i++) {
    hackDrawItem(i, i == hackSel);
  }
}

// ── Tela completa ─────────────────────────────────────────
static void telaWifiHackMenu() {
  tft.fillScreen(COR_FUNDO);

  // Header com cor de perigo
  tft.fillRect(0, 0, LARGURA, HEADER_H, COR_DANGER);
  tft.setTextSize(1);
  tft.setTextColor(COR_FUNDO);
  tft.setCursor(4, HEADER_TEXT_Y);
  tft.print("> OFFENSIVE");

  hackDrawStatus();
  hackDrawItems();

  // Footer
  tft.drawFastHLine(0, HACK_FOOTER_Y - 1, LARGURA, COR_CINZA_DIM);
  tft.setTextSize(1);
  tft.setTextColor(COR_CINZA_DIM);
  tft.setCursor(2, HACK_FOOTER_Y);
  tft.print("BTN1:NAV");
  int bw = 8 * 6;
  tft.setCursor(LARGURA - bw - 2, HACK_FOOTER_Y);
  tft.print("BTN2:EXEC");
}

// ── Scroll ────────────────────────────────────────────────
static void wifiHackScrollNext() {
  hackSel = (hackSel + 1) % HACK_N;
  hackDrawItems();
}

// ── Executar item selecionado ─────────────────────────────
static void wifiHackExecute() {
  const HackOption& opt = hackOpts[hackSel];

  if (opt.tipo == ATTACK_NONE) {
    // PARAR
    stopWiFiAttack();
    hackDrawStatus();
    hackDrawItems();
    return;
  }

  if (opt.tipo == ATTACK_DEAUTH_FLOOD) {
    // Verificar se há alvos marcados no WiFi Scan
    bool hasTarget = false;
    for (int i = 0; i < wifiCount; i++) {
      if (wifiList[i].selected) { hasTarget = true; break; }
    }
    if (!hasTarget) {
      // Mostrar aviso na área de status
      tft.fillRect(0, HACK_STATUS_Y, LARGURA, HACK_STATUS_H + 2, COR_FUNDO);
      tft.setTextSize(1);
      tft.setTextColor(COR_DANGER);
      tft.setCursor(4, HACK_STATUS_Y + 3);
      tft.print("! Va ao WIFI SCAN e marque alvos");
      delay(2500);
      hackDrawStatus();
      return;
    }
  }

  // Iniciar ataque
  startWiFiAttack(opt.tipo);

  // Flash visual de confirmação
  tft.fillRect(0, HACK_STATUS_Y, LARGURA, HACK_STATUS_H, opt.cor);
  tft.setTextSize(1);
  tft.setTextColor(COR_FUNDO);
  tft.setCursor(4, HACK_STATUS_Y + 3);
  tft.print("[ INICIADO ] Core0@240MHz");
  delay(800);

  hackDrawStatus();
  hackDrawItems();
}

// ── Update loop (atualiza contador de pkts) ───────────────
static unsigned long _lastHackDraw = 0;

static void wifiHackLoop() {
  if (currentAttack == ATTACK_NONE) return;
  if (millis() - _lastHackDraw < 300) return;
  _lastHackDraw = millis();
  hackDrawStatus();
}
