// ui_pad_center.h — CENTRAL DE CONTROLES (v0.18.0)
// Acessível na preparação da partida (Passo 3), direto da Home e do Menu de
// Pausa (sem perder o jogo em andamento!).
// Mostra:
//  - Os 3 modos de controle com diagramas visuais claros (1 controle passando,
//    2 pessoas por par de Joy-Con deitado com trilho/SL+SR/analógico/botões,
//    ou até 8 controles independentes).
//  - Os 8 assentos ao vivo (P1..P8) ligados ao retrato/nome do agente, tipo de
//    controle detectado e flash colorido da ação traduzida (APROVAR, REJEITAR,
//    DOSSIÊ, VOLTAR, PAUSA, PÁGINA) ao apertar qualquer botão.
//  - Legenda clara: "Posição manda, não a letra" + "Toque funciona em paralelo".
#pragma once
#include "ui_gfx.h"
#include <string>
#include <vector>

struct PadSlotVisual {
    bool connected = false;
    int kind = 0;            // 0=None, 1=Full, 2=JoyLeft, 3=JoyRight
    std::string agentName;
    int avatarIdx = 0;
    std::string lastAction;  // "APROVAR", "REJEITAR", "DOSSIÊ", "VOLTAR", "PAUSA", "PÁGINA"
    Color actionColor = C_TEXT2;
    double flashAge = 99.0;  // < 1.2s acende o card!
};

struct PadCenterData {
    int controlMode = 0;     // 0=1 controle passando, 1=até 8, 2=Joy-Con deitado
    int focusCard = 0;       // 0..2 (ordem visual: 0=passa, 1=Joy-Con deitado, 2=até 8)
    bool inWizard = false;   // true = Passo 3 da preparação; false = Home/Pausa
    bool fromMatch = false;  // true = aberto durante partida (pausa)
    PadSlotVisual slots[8];
};

// Diagrama vetorial: 1 controle completo (Pro / portátil)
static inline void drawGripFull(int cx, int cy, Color acc) {
    roundedRect(cx - 56, cy - 28, 112, 56, 22, hex(0x0A111D), acc, 2);
    // D-Pad esquerda
    fillCircle(cx - 32, cy, 10, hex(0x1E293B));
    fillCircle(cx - 32, cy - 5, 3, hex(0xF0F6FC));
    fillCircle(cx - 32, cy + 5, 3, hex(0xF0F6FC));
    fillCircle(cx - 37, cy, 3, hex(0xF0F6FC));
    fillCircle(cx - 27, cy, 3, hex(0xF0F6FC));
    // Losango ABXY colorido direita
    fillCircle(cx + 24, cy, 5, hex(UiTheme::HEX_ID_DOURADO));   // Y esq
    fillCircle(cx + 40, cy, 5, hex(UiTheme::HEX_ID_APROVADO));  // A dir
    fillCircle(cx + 32, cy - 8, 4, hex(UiTheme::HEX_ID_VOTOU)); // X cima
    fillCircle(cx + 32, cy + 8, 4, hex(UiTheme::HEX_ID_ALVO));  // B baixo
}

// Diagrama vetorial: 2 Joy-Cons DEITADOS (trilho em cima com SL/SR,
// analógico à esquerda, 4 botões por posição à direita!)
static inline void drawGripSideways(int cx, int cy, Color acc) {
    auto drawOne = [&](int ox, int oy, Color bodyBd) {
        // Trilho superior com SL e SR
        roundedRect(ox - 40, oy - 22, 24, 7, 3, hex(0xF0F6FC), hex(0xF0F6FC), 0);
        roundedRect(ox + 16, oy - 22, 24, 7, 3, hex(0xF0F6FC), hex(0xF0F6FC), 0);
        // Corpo deitado do Joy-Con
        roundedRect(ox - 50, oy - 16, 100, 36, 16, hex(0x0A111D), bodyBd, 2);
        // Analógico à esquerda
        fillCircle(ox - 26, oy + 2, 10, hex(0x334155));
        fillCircle(ox - 26, oy + 2, 6, hex(0xCBD5E1));
        // 4 botões à direita coloridos por POSIÇÃO (não letra!)
        fillCircle(ox + 16, oy + 2, 5, hex(UiTheme::HEX_ID_DOURADO));   // esquerda = APROVAR
        fillCircle(ox + 34, oy + 2, 5, hex(UiTheme::HEX_ID_APROVADO));  // direita = REJEITAR
        fillCircle(ox + 25, oy - 7, 4, hex(UiTheme::HEX_ID_VOTOU));     // cima = DOSSIÊ
        fillCircle(ox + 25, oy + 11, 4, hex(UiTheme::HEX_ID_ALVO));     // baixo = VOLTAR
    };
    drawOne(cx - 58, cy + 4, hex(0x38BDF8)); // Joy-Con L deitado
    drawOne(cx + 58, cy + 4, hex(0xFB7185)); // Joy-Con R deitado
    (void)acc;
    drawText(g_fontDisp800, "SL · SR EM CIMA", 15, hex(0xCBD5E1), cx - 42, cy - 33, 1);
}

// Diagrama vetorial: vários controles (até 8 simultâneos)
static inline void drawGripMulti(int cx, int cy, Color acc) {
    int offs[4][2] = {{-56, -16}, {56, -16}, {-56, 22}, {56, 22}};
    Color cols[4] = {hex(0x2E9BFF), hex(0x2FBF71), hex(0xE8B33C), hex(0xFF5A63)};
    for (int i = 0; i < 4; i++) {
        int gx = cx + offs[i][0], gy = cy + offs[i][1];
        roundedRect(gx - 38, gy - 14, 76, 28, 12, hex(0x0A111D), cols[i], 2);
        fillCircle(gx - 18, gy, 5, hex(0x94A3B8));
        fillCircle(gx + 12, gy, 4, hex(UiTheme::HEX_ID_DOURADO));
        fillCircle(gx + 24, gy, 4, hex(UiTheme::HEX_ID_APROVADO));
    }
    roundedRect(cx - 22, cy - 11, 44, 24, 12, hex(0x060B11), acc, 2);
    drawText(g_fontDisp800, "×8", 20, acc, cx, cy + 2, 1);
}

template <typename HitFn>
static inline void renderPadCenter(const PadCenterData& d, double t, HitFn onHit) {
    using namespace UiTheme;

    if (d.inWizard) {
        drawWizardHeader("CENTRAL DE CONTROLES", 2, onHit);
    } else {
        const int hdrH = 84;
        setColor(hex(0x060B11));
        SDL_Rect bar{0, 0, W, hdrH}; SDL_RenderFillRect(g_ren, &bar);
        setColor(hex(0x313842));
        SDL_Rect ln{0, hdrH - 2, W, 2}; SDL_RenderFillRect(g_ren, &ln);
        drawText(g_fontDisp800, "CENTRAL DE CONTROLES", 44, hex(0xFFFFFF), 42, hdrH / 2 + 1, 0);
        std::string badge = d.fromMatch ? "PARTIDA PAUSADA · SEM PERDER O JOGO" : "CONECTE, ESCOLHA E TESTE AO VIVO";
        int bw = textWidth(g_fontDisp800, badge, 20) + 32;
        roundedRect(W - 42 - bw, 24, bw, 36, 18, hex(0x302816), hex(HEX_ID_DOURADO), 2);
        drawText(g_fontDisp800, badge, 20, hex(HEX_ID_SELECIONANDO), W - 42 - bw / 2, 43, 1);
    }

    // 1. Três cards de modo de controle com diagramas de pegada (y = 98..326)
    // Ordem visual intuitiva: [0]=1 controle (mode 0), [1]=Joy-Con deitado (mode 2), [2]=Até 8 (mode 1)
    const int visualToMode[3] = {0, 2, 1};
    struct ModeSpec {
        const char* title;
        const char* line1;
        const char* line2;
        Color artTop;
        Color artBot;
        Color accent;
    };
    ModeSpec specs[3] = {
        {"1 CONTROLE PASSANDO",
         "Um único controle vai de mão em mão na sala",
         "Funciona no portátil, Pro Controller ou par acoplado",
         hex(0x0B345C), hex(0x07223D), hex(HEX_ID_VOTOU)},
        {"2 PESSOAS · JOY-CON DEITADO",
         "Cada Joy-Con solto vira 1 controle (aperte SL + SR)",
         "Trilho em cima · Analógico à esq. · Botões à dir.",
         hex(0x16312D), hex(0x0F2320), hex(HEX_ID_APROVADO)},
        {"ATÉ 8 CONTROLES JUNTOS",
         "Cada pessoa com seu controle (Pro ou Joy-Con)",
         "Todos votam e enviam cartas ao mesmo tempo!",
         hex(0x302816), hex(0x241D0F), hex(HEX_ID_DOURADO)},
    };

    const int gap = 20;
    const int cw = (W - 84 - 2 * gap) / 3;
    const int ch = 224;
    const int cy = 98;

    for (int i = 0; i < 3; i++) {
        int m = visualToMode[i];
        bool active = (d.controlMode == m);
        bool focused = (d.focusCard == i);
        int bx = 42 + i * (cw + gap);
        int by = cy + (focused ? -5 : 0);

        if (focused) focusGlow(bx, by, cw, ch, 22, hex(HEX_ID_SELECIONANDO), t);
        else drawCardShadow(bx, by, cw, ch, 22, 120, 6);

        roundedRectGrad(bx, by, cw, ch, 22, hex(0x0D1420), hex(0x060B12),
                        focused ? hex(HEX_ID_SELECIONANDO) : (active ? specs[i].accent : hex(HEX_ID_BORDA)),
                        (focused || active) ? 4 : 2);

        // Arte do diagrama no topo
        roundedRectGrad(bx + 10, by + 10, cw - 20, 108, 14, specs[i].artTop, specs[i].artBot,
                        hex(0x6B7280, 150), 1);
        if (i == 0) drawGripFull(bx + cw / 2, by + 64, specs[i].accent);
        else if (i == 1) drawGripSideways(bx + cw / 2, by + 66, specs[i].accent);
        else drawGripMulti(bx + cw / 2, by + 64, specs[i].accent);

        if (active) {
            roundedRect(bx + cw - 116, by + 18, 98, 26, 13, hex(HEX_ID_APROVADO), hex(0x86EFAC), 1);
            drawText(g_fontDisp800, "ATIVO", 18, hex(0x050910), bx + cw - 67, by + 32, 1);
        }

        drawTextFit(g_fontDisp800, specs[i].title, 28, hex(0xFFFFFF), bx + cw / 2, by + 144, cw - 24, 1, 20);
        drawTextFit(g_fontDisp600, specs[i].line1, 19, hex(0xE2E8F0), bx + cw / 2, by + 176, cw - 24, 1, 15);
        drawTextFit(g_fontDisp600, specs[i].line2, 17, specs[i].accent, bx + cw / 2, by + 202, cw - 24, 1, 14);

        onHit(bx, by, cw, ch, 200 + m);
    }

    // 2. Faixa de regra de ouro: POSIÇÃO MANDA + TOQUE PARALELO (y = 336..378)
    roundedRect(42, 334, W - 84, 42, 14, hex(0x0A1220), hex(0x313842), 1);
    drawText(g_fontDisp800, "POSIÇÃO MANDA, NÃO A LETRA:", 21, hex(HEX_ID_DOURADO), 60, 356, 0);
    drawText(g_fontDisp700, "Esquerda = APROVAR   ·   Direita = REJEITAR / CONFIRMAR   ·   Cima = DOSSIÊ   ·   Baixo = VOLTAR   ·   Toque sempre ativo",
             19, hex(0xE2E8F0), 282, 356, 0);

    // 3. Grade ao vivo dos 8 controles conectados + teste de botões (y = 388..636)
    int connCount = 0;
    for (int i = 0; i < 8; i++) if (d.slots[i].connected) connCount++;
    drawText(g_fontDisp800, "CONTROLES DETECTADOS AGORA (" + std::to_string(connCount) + " DE 8) — APERTE QUALQUER BOTÃO PARA TESTAR",
             22, hex(0xCBD5E1), 44, 404, 0);

    const int sCols = 4, sGapX = 14, sGapY = 12;
    const int sw = (W - 84 - 3 * sGapX) / sCols;
    const int sh = 100;
    const int sy0 = 424;

    for (int i = 0; i < 8; i++) {
        int col = i % sCols, row = i / sCols;
        int sx = 42 + col * (sw + sGapX);
        int sy = sy0 + row * (sh + sGapY);
        const auto& sl = d.slots[i];
        bool flashing = sl.connected && !sl.lastAction.empty() && sl.flashAge < 1.3;

        Color bd = flashing ? sl.actionColor
                 : (sl.connected ? hex(HEX_ID_APROVADO) : hex(0x313842));
        Color topC = flashing ? hex(0x16263A) : (sl.connected ? hex(0x111926) : hex(0x0A0F18));
        roundedRectGrad(sx, sy, sw, sh, 16, topC, hex(0x050910), bd, flashing ? 4 : (sl.connected ? 2 : 1));

        // Mini retrato limpo do agente pareado ao assento
        int avSz = 74;
        if (!sl.agentName.empty()) {
            drawAgentAvatarV16(sx + 10, sy + 13, avSz, avSz, sl.agentName, 0,
                               sl.connected ? 255 : 105, false, sl.avatarIdx, {0, 0, 0, 0}, 12);
        } else {
            roundedRect(sx + 10, sy + 13, avSz, avSz, 12, hex(0x0D1420), hex(0x313842), 1);
            drawText(g_fontDisp800, "P" + std::to_string(i + 1), 30, C_MUTED, sx + 10 + avSz / 2, sy + 50, 1);
        }

        // Tag P# + ponto verde conectado
        int tx = sx + 96;
        int tw = sw - 108;
        fillCircle(tx + 7, sy + 24, 6, sl.connected ? hex(HEX_ID_APROVADO) : hex(0x475569));
        std::string head = "P" + std::to_string(i + 1) + (sl.agentName.empty() ? "" : (" · " + sl.agentName));
        drawTextFit(g_fontDisp800, head, 24, sl.connected ? hex(0xFFFFFF) : C_MUTED, tx + 20, sy + 25, tw - 20, 0, 17);

        const char* kindTxt = sl.kind == 1 ? "Controle Completo"
                            : sl.kind == 2 ? "Joy-Con Esq. Deitado"
                            : sl.kind == 3 ? "Joy-Con Dir. Deitado" : "Aguardando conexão";
        drawTextFit(g_fontDisp600, kindTxt, 18, sl.connected ? hex(0x94A3B8) : hex(0x475569),
                    tx, sy + 52, tw, 0, 14);

        if (flashing) {
            roundedRect(tx, sy + 66, tw, 24, 12, sl.actionColor, hex(0xFFFFFF), 1);
            drawTextFit(g_fontDisp800, sl.lastAction, 17, hex(0x050910), tx + tw / 2, sy + 79, tw - 12, 1, 13);
        } else {
            drawText(g_fontDisp600, sl.connected ? "Pronto · aperte um botão" : "Conecte no menu do Switch",
                     16, sl.connected ? hex(0x64748B) : hex(0x334155), tx, sy + 78, 0);
        }
    }

    if (d.inWizard) {
        drawFooter({{"D-Pad", "Escolher modo"}, {"A", "Avançar para Agentes"}, {"X", "Vibrar teste"}, {"B", "Voltar"}}, 1, t);
    } else {
        drawFooter({{"D-Pad", "Escolher modo"}, {"A", "Aplicar modo"}, {"X", "Vibrar teste"},
                    {"B", d.fromMatch ? "Voltar à pausa" : "Voltar à Home"}}, 1, t);
    }
}
