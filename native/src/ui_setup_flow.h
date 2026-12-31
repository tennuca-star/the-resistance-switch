// ui_setup_flow.h — Fluxo Novo de Início de Partida (v0.18.0):
//  - Passo 1 (Onde vão jogar?): NA TV / PORTÁTIL vs. MODO TABULEIRO
//  - Passo 2 (Quantas pessoas?): 5 a 10 jogadores, mostrando ao vivo
//    Resistência × Espiões + tamanho das 5 missões + aviso 2x na Missão 4.
// Identidade travada Figma (#060B11, #111926, #050910, #737373, #F6D588).
#pragma once
#include "game_core.h"
#include "ui_gfx.h"
#include <string>

// Cabeçalho unificado do assistente de preparação (Passos 1 a 5).
template <typename HitFn>
static inline void drawWizardHeader(const std::string& title, int stepIdx, HitFn onHit) {
    using namespace UiTheme;
    const int hdrH = 84;
    setColor(hex(0x060B11));
    SDL_Rect bar{0, 0, W, hdrH}; SDL_RenderFillRect(g_ren, &bar);
    setColor(hex(0x313842));
    SDL_Rect ln{0, hdrH - 2, W, 2}; SDL_RenderFillRect(g_ren, &ln);

    drawText(g_fontDisp800, title, 40, hex(0xFFFFFF), 42, hdrH / 2 + 1, 0);

    const char* steps[5] = {"1 · MODO", "2 · PESSOAS", "3 · CONTROLES", "4 · AGENTES", "5 · REGRAS"};
    int widths[5] = {112, 134, 148, 128, 118};
    int gap = 8;
    int totalW = 0;
    for (int i = 0; i < 5; i++) totalW += widths[i] + (i < 4 ? gap : 0);
    int tx = W - 40 - totalW;
    for (int i = 0; i < 5; i++) {
        bool act = (i == stepIdx);
        bool done = (i < stepIdx);
        Color bg = act ? hex(0x302816) : (done ? hex(0x16312D) : hex(0x111926));
        Color bd = act ? hex(HEX_ID_SELECIONANDO) : (done ? hex(HEX_ID_APROVADO) : hex(0x313842));
        Color fg = act ? hex(HEX_ID_SELECIONANDO) : (done ? hex(0x86EFAC) : C_TEXT2);
        roundedRect(tx, 23, widths[i], 38, 19, bg, bd, act ? 2 : 1);
        drawText(g_fontDisp800, steps[i], 19, fg, tx + widths[i] / 2, 43, 1);
        onHit(tx, 23, widths[i], 38, 500 + i);
        tx += widths[i] + gap;
    }
}

// Ilustração vetorial nítida: TV na sala
static inline void drawTvIllustration(int cx, int cy) {
    roundedRect(cx - 110, cy - 64, 220, 124, 16, hex(0x060B11), hex(UiTheme::HEX_ID_VOTOU), 3);
    roundedRectGrad(cx - 98, cy - 52, 196, 100, 10, hex(0x133B6B), hex(0x071A30), hex(0x2E9BFF), 1);
    drawSpriteTinted("v16_shield", cx - 32, cy - 34, 64, 64, hex(0x7DD3FC));
    // Pé da TV
    roundedRect(cx - 20, cy + 60, 40, 16, 4, hex(0x475569), hex(0x475569), 0);
    roundedRect(cx - 64, cy + 74, 128, 10, 5, hex(0x94A3B8), hex(0x94A3B8), 0);
}

// Ilustração vetorial nítida: Switch deitado na mesa como tabuleiro
static inline void drawTabletopIllustration(int cx, int cy) {
    // Mesa / aura circular com 6 mini assentos ao redor
    for (int i = 0; i < 6; i++) {
        double a = (i * 60.0 - 90.0) * 3.14159265 / 180.0;
        int sx = cx + int(std::cos(a) * 116);
        int sy = cy + int(std::sin(a) * 74);
        fillCircle(sx, sy, 14, hex(0x111926));
        strokeCircle(sx, sy, 14, 2, hex(UiTheme::HEX_ID_APROVADO));
        fillCircle(sx, sy, 5, hex(0x86EFAC));
    }
    // Corpo do Switch no centro da mesa
    roundedRect(cx - 88, cy - 42, 176, 84, 18, hex(0x060B11), hex(UiTheme::HEX_ID_APROVADO), 3);
    roundedRect(cx - 84, cy - 38, 28, 76, 14, hex(0x0EA5E9), hex(0x0EA5E9), 0); // Joy-Con L
    roundedRect(cx + 56, cy - 38, 28, 76, 14, hex(0xEF4444), hex(0xEF4444), 0); // Joy-Con R
    roundedRectGrad(cx - 50, cy - 34, 100, 68, 8, hex(0x16312D), hex(0x0A1A18), hex(0x2FBF71), 1);
    drawSpriteTinted("v16_users", cx - 22, cy - 22, 44, 44, hex(0x86EFAC));
}

// ============================================================================
// PASSO 1: ONDE VÃO JOGAR? (NA TV / PORTÁTIL vs. MODO TABULEIRO)
// ============================================================================
template <typename HitFn>
static inline void renderStartVenueScreen(int focusIdx, bool currentBoardMode, double t, HitFn onHit) {
    using namespace UiTheme;
    drawWizardHeader("ONDE VÃO JOGAR?", 0, onHit);

    drawText(g_fontDisp700, "Escolha como a mesa vai jogar esta partida", 28, C_TEXT2, W / 2, 118, 1);

    struct VenueCard {
        const char* title;
        const char* badge;
        const char* l1;
        const char* l2;
        Color artTop;
        Color artBot;
        Color accent;
        bool isBoard;
    };
    VenueCard cards[2] = {
        {"JOGAR NA TV", "TELA GRANDE · SALA",
         "Placar estilo transmissão no topo e cards gigantes",
         "1 controle passando, Joy-Con deitado ou até 8 controles",
         hex(0x0B345C), hex(0x07223D), hex(HEX_ID_VOTOU), false},
        {"MODO TABULEIRO", "SWITCH NA MESA · TOQUE",
         "Switch deitado na mesa substituindo o tabuleiro físico",
         "Sem TV e sem papel · toque na tela + controle ao mesmo tempo",
         hex(0x16312D), hex(0x0F2320), hex(HEX_ID_APROVADO), true},
    };

    const int cw = 556, ch = 468, gap = 36;
    const int sx = (W - (2 * cw + gap)) / 2;
    const int baseY = 152;

    for (int i = 0; i < 2; i++) {
        bool f = (focusIdx == i);
        bool active = (currentBoardMode == cards[i].isBoard);
        int bx = sx + i * (cw + gap);
        int by = baseY + (f ? -8 : 0);

        if (f) focusGlow(bx, by, cw, ch, 28, hex(HEX_ID_SELECIONANDO), t);
        else drawCardShadow(bx, by, cw, ch, 28, 140, 10);

        roundedRectGrad(bx, by, cw, ch, 28, hex(0x0D1420), hex(0x060B12),
                        f ? hex(HEX_ID_SELECIONANDO) : hex(HEX_ID_BORDA), f ? 4 : 3);

        // Área de arte grande no topo
        const int pad = 14;
        const int ah = 248;
        roundedRectGrad(bx + pad, by + pad, cw - 2 * pad, ah, 20,
                        cards[i].artTop, cards[i].artBot,
                        f ? hex(HEX_ID_SELECIONANDO, 180) : cards[i].accent, 2);

        if (i == 0) drawTvIllustration(bx + cw / 2, by + pad + ah / 2 + 6);
        else drawTabletopIllustration(bx + cw / 2, by + pad + ah / 2 + 6);

        // Badge no canto superior esquerdo
        int bw = textWidth(g_fontDisp800, cards[i].badge, 20) + 28;
        roundedRect(bx + pad + 14, by + pad + 14, bw, 32, 16, hex(0x060B11, 225), cards[i].accent, 1);
        drawText(g_fontDisp800, cards[i].badge, 20, cards[i].accent, bx + pad + 14 + bw / 2, by + pad + 31, 1);

        if (active) {
            roundedRect(bx + cw - pad - 122, by + pad + 14, 108, 32, 16,
                        hex(HEX_ID_DOURADO), hex(HEX_ID_SELECIONANDO), 1);
            drawText(g_fontDisp800, "ATUAL", 20, hex(0x050910), bx + cw - pad - 68, by + pad + 31, 1);
        }

        // Título gigante + 2 linhas claras
        drawText(g_fontDisp800, cards[i].title, 56, hex(0xFFFFFF), bx + cw / 2, by + pad + ah + 52, 1);
        drawTextFit(g_fontDisp700, cards[i].l1, 25, hex(0xE2E8F0), bx + cw / 2, by + pad + ah + 108, cw - 44, 1, 19);
        drawTextFit(g_fontDisp600, cards[i].l2, 22, C_TEXT2, bx + cw / 2, by + pad + ah + 146, cw - 44, 1, 17);

        onHit(bx, by, cw, ch, 700 + i);
    }

    drawFooter({{"D-Pad", "Escolher"}, {"A", "Avançar"}, {"B", "Voltar à Home"}}, 1, t);
}

// ============================================================================
// PASSO 2: QUANTAS PESSOAS VÃO JOGAR? (5 a 10 com tabela visual ao vivo)
// ============================================================================
template <typename HitFn>
static inline void renderPlayerCountScreen(int playerCount, bool boardMode, double t, HitFn onHit) {
    using namespace UiTheme;
    using namespace game;
    playerCount = std::max(5, std::min(10, playerCount));
    MissionTableRow row{};
    missionTable(playerCount, row);

    drawWizardHeader("QUANTAS PESSOAS?", 1, onHit);

    // 6 cards grandes de seleção (5, 6, 7, 8, 9, 10)
    const int cw = 178, ch = 166, gap = 22;
    const int sx = (W - (6 * cw + 5 * gap)) / 2;
    const int cy = 114;

    for (int n = 5; n <= 10; n++) {
        int i = n - 5;
        bool sel = (playerCount == n);
        MissionTableRow r{}; missionTable(n, r);
        int bx = sx + i * (cw + gap);
        int by = cy + (sel ? -8 : 0);

        if (sel) focusGlow(bx, by, cw, ch, 24, hex(HEX_ID_SELECIONANDO), t);
        else drawCardShadow(bx, by, cw, ch, 24, 120, 8);

        roundedRectGrad(bx, by, cw, ch, 24,
                        sel ? hex(0x0B345C) : hex(0x111926),
                        sel ? hex(0x07203A) : hex(0x050910),
                        sel ? hex(HEX_ID_SELECIONANDO) : hex(HEX_ID_BORDA), sel ? 4 : 2);

        drawText(g_fontDisp800, std::to_string(n), 78,
                 sel ? hex(0xFFFFFF) : hex(0xCBD5E1), bx + cw / 2, by + 62, 1);
        drawText(g_fontDisp700, "JOGADORES", 20,
                 sel ? hex(HEX_ID_SELECIONANDO) : C_TEXT2, bx + cw / 2, by + 114, 1);

        // Mini barra azul × vermelho na base de cada opção
        std::string ratio = std::to_string(r.resistance) + " AZUL  ×  " + std::to_string(r.spies) + " ESPIÕES";
        drawText(g_fontDisp800, ratio, 17, sel ? hex(0xE2E8F0) : C_MUTED, bx + cw / 2, by + 144, 1);

        onHit(bx, by, cw, ch, 100 + n);
    }

    // Painel detalhado abaixo mostrando TUDO que muda nessa quantidade!
    const int px = 56, py = 304, pw = W - 112, ph = 324;
    drawCardShadow(px, py, pw, ph, 26, 145, 10);
    roundedRectGrad(px, py, pw, ph, 26, hex(HEX_ID_FUNDO), hex(HEX_ID_FUNDO_ESCURO), hex(0x313842), 2);

    // Topo do painel: composição dos times (Resistência × Espiões)
    const int bW = 396, bH = 74;
    roundedRectGrad(px + 28, py + 24, bW, bH, 18, hex(0x0B345C), hex(0x07203A), hex(HEX_ID_VOTOU), 2);
    drawSpriteTinted("v16_shield", px + 46, py + 37, 48, 48, hex(0x7DD3FC));
    drawText(g_fontDisp800, std::to_string(row.resistance) + " AGENTES DA RESISTÊNCIA", 34,
             hex(0xFFFFFF), px + 108, py + 52, 0);
    drawText(g_fontDisp600, "Precisam vencer 3 missões", 20, hex(0x93C5FD), px + 108, py + 80, 0);

    roundedRectGrad(px + pw - 28 - bW, py + 24, bW, bH, 18, hex(0x4A121B), hex(0x250A10), hex(HEX_ID_ALVO), 2);
    drawSpriteTinted("v16_mask", px + pw - 28 - bW + 18, py + 37, 48, 48, hex(0xFCA5A5));
    drawText(g_fontDisp800, std::to_string(row.spies) + " ESPIÕES INFILTRADOS", 34,
             hex(0xFFFFFF), px + pw - 28 - bW + 80, py + 52, 0);
    drawText(g_fontDisp600, "Sabotam 3 missões ou 5 rejeições", 20, hex(0xFCA5A5), px + pw - 28 - bW + 80, py + 80, 0);

    // Selo central do modo escolhido
    std::string mTxt = boardMode ? "TABULEIRO" : "MODO TV";
    roundedRect(W / 2 - 96, py + 38, 192, 46, 23, hex(0x060B11), hex(HEX_ID_DOURADO), 2);
    drawText(g_fontDisp800, mTxt, 26, hex(HEX_ID_SELECIONANDO), W / 2, py + 62, 1);

    // Trilha grande das 5 missões (tamanho exato das equipes + badge 2x na Missão 4)
    drawText(g_fontDisp800, "TAMANHO DAS EQUIPES POR RODADA", 24, C_TEXT2, W / 2, py + 128, 1);

    const int stepX = 194;
    const int x0 = W / 2 - 2 * stepX;
    const int my = py + 214;
    for (int m = 0; m < 5; m++) {
        int cx = x0 + m * stepX;
        bool twoFails = (row.failsRequired[m] > 1);
        Color ring = twoFails ? hex(HEX_ID_ALVO) : hex(HEX_ID_VOTOU);
        Color fill = twoFails ? hex(0x361119) : hex(0x0E223A);
        fillCircle(cx, my, 46, ring);
        fillCircle(cx, my, 42, fill);
        drawText(g_fontDisp800, std::to_string(row.missions[m]), 52, hex(0xFFFFFF), cx, my - 4, 1);
        drawText(g_fontDisp700, "AGENTES", 15, twoFails ? hex(0xFCA5A5) : hex(0x93C5FD), cx, my + 24, 1);
        drawText(g_fontDisp800, "MISSÃO " + std::to_string(m + 1), 22, hex(0xFFFFFF), cx, my + 66, 1);

        if (twoFails) {
            roundedRect(cx + 16, my - 56, 48, 26, 13, hex(HEX_ID_ALVO), hex(0xFFFFFF), 2);
            drawText(g_fontDisp800, "2x", 20, hex(0xFFFFFF), cx + 40, my - 42, 1);
        }
    }

    // Nota clara sobre a Missão 4
    bool hasTwoFails = (row.failsRequired[3] > 1);
    std::string note = hasTwoFails
        ? "Atenção: com " + std::to_string(playerCount) + " jogadores, a Missão 4 exige 2 sabotagens para falhar!"
        : "Com " + std::to_string(playerCount) + " jogadores, 1 única sabotagem derruba qualquer missão.";
    drawText(g_fontDisp700, note, 22, hasTwoFails ? hex(0xFCA5A5) : C_TEXT2, W / 2, py + ph - 18, 1);

    drawFooter({{"D-Pad", "Alterar quantidade"}, {"A", "Avançar para Controles"}, {"B", "Voltar"}}, 1, t);
}
