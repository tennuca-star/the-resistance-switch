// ui_convoke.h — Tela 4: CONVOCAÇÃO v1.6 (cards horizontais 5–10, LÍDER,
// PRÓXIMO LÍDER por extenso, selo NA BATALHA, pílulas ovais R1–R5 visíveis)
#pragma once
#include "game_core.h"
#include "ui_gfx.h"
#include <string>
#include <vector>

struct ConvokePlayerV16 {
    std::string name;
    int seatNum = 1;
    int avatarIdx = 0;
    bool isLeader = false;
    bool isNextLeader = false;
    bool inTeam = false;
    int roundHist[5] = {}; // 0=não foi/futuro, 1=foi+ok, 2=foi+fail, 3=na batalha agora, 4=fora na rodada atual
};

struct ConvokeViewData {
    int teamSize = 3;
    int selectedCount = 0;
    int focus = 0;
    bool leaderIsBot = false;
    std::string leaderName;
    int timerSec = 0;       // >0 se cronômetro de debate ativo
    bool timerPaused = false;
    int consecutiveRejections = 0; // 4 = esta é a 5ª proposta (última chance)
    std::vector<ConvokePlayerV16> players;
};

template <typename HitFn>
static inline void renderConvokeV16(const ConvokeViewData& d, double t, HitFn onHit) {
    using namespace UiTheme;
    int n = int(d.players.size());
    if (n <= 0) return;
    bool lastChance = (d.consecutiveRejections >= 4);

    // S1: guia da rodada — quem faz o quê agora, em uma frase.
    int hdrY = 126;
    if (d.leaderIsBot) {
        drawTextFit(g_fontDisp800, d.leaderName + " (ROBÔ) está escolhendo a equipe...", 30,
                    C_TEXT2, MARGIN_X, hdrY, W - 2 * MARGIN_X - 330, 0, 22);
    } else {
        std::string guide = d.leaderName + ", escolha " + std::to_string(d.teamSize) +
                            (d.teamSize == 1 ? " pessoa" : " pessoas") + " para a missão";
        drawTextFit(g_fontDisp800, guide, 32, C_TEXT, MARGIN_X, hdrY, W - 2 * MARGIN_X - 330, 0, 22);
    }

    // Contador à direita (ícone + texto, S6)
    bool ready = (d.selectedCount == d.teamSize);
    std::string cntTxt = std::to_string(d.selectedCount) + " DE " + std::to_string(d.teamSize) + " NA BATALHA";
    int cntW = textWidth(g_fontUi800, cntTxt, FONT_CONV_COUNT) + 54;
    int cntX = W - MARGIN_X - cntW;
    roundedRect(cntX, hdrY - 19, cntW, 38, 19, ready ? hex(HEX_GREEN_DEEP) : hex(UiTheme::HEX_AZUL_FUNDO_162235),
                ready ? C_GREEN : C_ACCENT, 2);
    drawSpriteTinted("v16_swords", cntX + 13, hdrY - 9, 18, 18, ready ? hex(HEX_GREEN_ICON) : C_ACCENT);
    drawText(g_fontUi800, cntTxt, FONT_CONV_COUNT, ready ? hex(HEX_GREEN_TEXT) : C_CMD, cntX + 39, hdrY, 0);

    if (d.timerSec > 0) {
        int mm = d.timerSec / 60, ss = d.timerSec % 60;
        char tbuf[16]; snprintf(tbuf, sizeof(tbuf), "%02d:%02d", mm, ss);
        std::string tStr = std::string(tbuf) + (d.timerPaused ? " PAUSADO" : "");
        int tw = textWidth(g_fontUi800, tStr, FONT_CONV_COUNT) + 48;
        int tx = cntX - 12 - tw;
        bool low = (d.timerSec <= 15);
        roundedRect(tx, hdrY - 19, tw, 38, 19, low ? hex(HEX_SPY_CHIP_BG) : hex(UiTheme::HEX_AZUL_FUNDO_131D2D), low ? C_SPY : C_BORDER, 1);
        drawSpriteTinted("v16_clock", tx + 12, hdrY - 9, 18, 18, low ? hex(HEX_SPY_TEXT) : C_TEXT2);
        drawText(g_fontUi800, tStr, FONT_CONV_COUNT, low ? hex(HEX_SPY_TEXT) : C_TEXT, tx + 38, hdrY, 0);
    }

    // L3: 5ª proposta — aviso por extenso, impossível de ignorar.
    int topY = 156;
    int h = 238;
    if (lastChance) {
        drawSpriteTinted("v16_warning", MARGIN_X, 146, 24, 24, C_SPY);
        drawTextFit(g_fontUi800, "ÚLTIMA CHANCE: se rejeitar, os Espiões vencem",
                    FONT_INSTRUCTION, hex(HEX_SPY_TEXT), MARGIN_X + 32, 159, W - 2 * MARGIN_X - 32, 0, 18);
        topY = 184;
        h = 224;
    }

    // Grade horizontal em todos os tamanhos: 9–10 = 5+5 (nunca vertical).
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = (cols == 5) ? 14 : 18;
    int gapY = 14;
    int w = (W - 2 * MARGIN_X - (cols - 1) * gapX) / cols;

    for (int i = 0; i < n; i++) {
        const auto& p = d.players[i];
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int startX = (W - rowW) / 2;
        int x = startX + col * (w + gapX);
        bool f = (d.focus == i);
        int y = topY + r * (h + gapY) + (f ? -5 : 0);
        Uint8 alpha = (f || p.inTeam) ? 255 : 215;

        if (f) focusGlow(x, y, w, h, RADIUS_PLAYER_CARD, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, w, h, RADIUS_PLAYER_CARD, {0, 0, 0, 125}, {0, 0, 0, 0}, 0);

        Color bdCol = f ? C_FOCUS : (p.inTeam ? C_GREEN : (p.isLeader ? C_AMBER : C_BORDER));
        roundedRectGrad(x, y, w, h, RADIUS_PLAYER_CARD,
                        p.inTeam ? hex(HEX_TEAM_TOP) : hex(HEX_CARD_TOP),
                        p.inTeam ? hex(HEX_TEAM_BOT) : hex(HEX_CARD_BOT),
                        bdCol, (f || p.inTeam || p.isLeader) ? 3 : 1, alpha);

        // Foto colorida preenchendo o banner do card (enquadramento pelo rosto,
        // sem tingir pela cor do time/selo — só borda + selo indicam estado).
        int pad = (cols == 5) ? 8 : 10;
        int avW = (cols == 3) ? 148 : (cols == 4 ? 106 : 84);
        int avH = h - 54;
        drawAgentAvatarV16(x + pad, y + pad, avW, avH, p.name, 0, alpha, false, p.avatarIdx);

        int ix = x + pad + avW + 12;
        int iw = w - (pad + avW + 12) - 10;

        int nameY = y + 56;
        if (p.isLeader || p.isNextLeader) {
            const char* cTxt = p.isLeader ? "LÍDER" : "PRÓXIMO LÍDER";
            Color cBg = p.isLeader ? hex(UiTheme::HEX_LARANJA_FUNDO_45300A, 248) : hex(UiTheme::HEX_AZUL_ESCURO_0E2E52, 248);
            Color cBd = p.isLeader ? C_AMBER : C_ACCENT;
            Color cFg = p.isLeader ? hex(HEX_AMBER_TEXT) : C_ACCENT;
            int chipPx = fitFontPx(g_fontUi800, cTxt, FONT_CONV_CHIP, iw - 30, 12);
            int cw = std::min(iw, textWidth(g_fontUi800, cTxt, chipPx) + 32);
            roundedRect(ix, y + 12, cw, 28, 8, cBg, cBd, 2);
            drawSpriteTinted("v16_crown", ix + 6, y + 18, 16, 16, cFg);
            drawText(g_fontUi800, cTxt, chipPx, cFg, ix + 26, y + 27, 0);
            nameY = y + 74;
        }

        // NOME gigante, protagonista; longo encolhe, nunca corta.
        int namePx = (cols == 3) ? 52 : (cols == 4 ? 42 : 36);
        drawPlayerName(p.name, namePx, hex(HEX_TEXT, alpha), ix, nameY, iw, 0);

        // Selo NA BATALHA verde com ícone + texto (visível em 5–10).
        if (p.inTeam) {
            int sealPx = fitFontPx(g_fontUi800, "NA BATALHA", FONT_CONV_BATTLE, iw - 30, 12);
            int sw = std::min(iw, textWidth(g_fontUi800, "NA BATALHA", sealPx) + 34);
            roundedRect(ix, y + h - 88, sw, 32, 8, hex(UiTheme::HEX_VERDE_ESCURO_0C4A28, 248), C_GREEN, 2);
            drawSpriteTinted("v16_swords", ix + 8, y + h - 80, 17, 17, hex(HEX_GREEN_ICON));
            drawText(g_fontUi800, "NA BATALHA", sealPx, hex(HEX_GREEN_TEXT), ix + 30, y + h - 71, 0);
        }

        // Faixa inferior com as 5 pílulas ovais R1–R5 (mantidas, legíveis).
        setColor(hex(HEX_HEADER, 244));
        SDL_Rect rBar{x + 3, y + h - 42, w - 6, 39}; SDL_RenderFillRect(g_ren, &rBar);
        setColor(C_BORDER);
        SDL_Rect rLn{x + 3, y + h - 42, w - 6, 1}; SDL_RenderFillRect(g_ren, &rLn);
        int padX = 10;
        int pGap = (cols == 5) ? 4 : 6;
        int pw = (w - 2 * padX - 4 * pGap) / 5;
        int ph = 26;
        int py = y + h - 34;
        for (int rIdx = 0; rIdx < 5; rIdx++) {
            drawRoundPillV16(x + padX + rIdx * (pw + pGap), py, pw, ph, rIdx + 1, p.roundHist[rIdx], true);
        }

        onHit(x, y, w, h, i);
    }

    if (ready) {
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar equipe"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 2, t);
    } else {
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar / Remover"}, {"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
    }
}
