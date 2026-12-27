// ui_convoke.h — Tela 4: CONVOCAÇÃO v1.6 (grade horizontal largura total, LÍDER, PRÓXIMO LÍDER, NA BATALHA, R1..R5)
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
    std::vector<ConvokePlayerV16> players;
};

template <typename HitFn>
static inline void renderConvokeV16(const ConvokeViewData& d, double t, HitFn onHit) {
    using namespace UiTheme;
    int n = int(d.players.size());
    if (n <= 0) return;

    // Cabeçalho aberto e limpo (SEM caixa pesada abaixo do placar!)
    int hdrY = 126;
    if (d.leaderIsBot) {
        drawText(g_fontDisp800, d.leaderName + " (ROBÔ) está escolhendo a equipe...", 30, C_TEXT2, MARGIN_X, hdrY, 0);
    } else {
        std::string p1 = "CONVOCAÇÃO  ·  Escolha ";
        std::string p2 = std::to_string(d.teamSize) + " agentes";
        std::string p3 = " para a missão";
        int w1 = textWidth(g_fontDisp700, p1, 30);
        int w2 = textWidth(g_fontDisp800, p2, 30);
        drawText(g_fontDisp700, p1, 30, C_TEXT2, MARGIN_X, hdrY, 0);
        drawText(g_fontDisp800, p2, 30, C_ACCENT, MARGIN_X + w1, hdrY, 0);
        drawText(g_fontDisp700, p3, 30, C_TEXT2, MARGIN_X + w1 + w2, hdrY, 0);
    }

    // Contador à direita
    bool ready = (d.selectedCount == d.teamSize);
    std::string cntTxt = std::to_string(d.selectedCount) + " DE " + std::to_string(d.teamSize) + " NA BATALHA";
    int cntW = textWidth(g_fontUi800, cntTxt, 16) + 48;
    int cntX = W - MARGIN_X - cntW;
    roundedRect(cntX, hdrY - 17, cntW, 34, 17, ready ? hex(HEX_GREEN_DEEP) : hex(0x162235),
                ready ? C_GREEN : C_ACCENT, 2);
    drawSpriteTinted("v16_swords", cntX + 12, hdrY - 8, 17, 17, ready ? hex(HEX_GREEN_ICON) : C_ACCENT);
    drawText(g_fontUi800, cntTxt, 16, ready ? hex(HEX_GREEN_TEXT) : C_CMD, cntX + 35, hdrY, 0);

    if (d.timerSec > 0) {
        int mm = d.timerSec / 60, ss = d.timerSec % 60;
        char tbuf[16]; snprintf(tbuf, sizeof(tbuf), "%02d:%02d", mm, ss);
        std::string tStr = std::string(tbuf) + (d.timerPaused ? " PAUSA" : "");
        int tw = textWidth(g_fontUi800, tStr, 16) + 42;
        int tx = cntX - 12 - tw;
        bool low = (d.timerSec <= 15);
        roundedRect(tx, hdrY - 17, tw, 34, 17, low ? hex(HEX_SPY_CHIP_BG) : hex(0x131D2D), low ? C_SPY : C_BORDER, 1);
        drawSpriteTinted("v16_clock", tx + 11, hdrY - 8, 17, 17, low ? hex(HEX_SPY_TEXT) : C_TEXT2);
        drawText(g_fontUi800, tStr, 16, low ? hex(HEX_SPY_TEXT) : C_TEXT, tx + 33, hdrY, 0);
    }

    // Grade balanceada: foto 4:5 sem zoom exagerado + NOME GIGANTE em destaque + rounds bem legíveis
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = (cols == 5) ? 14 : 18;
    int gapY = 16;
    int w = (W - 2 * MARGIN_X - (cols - 1) * gapX) / cols;
    int h = 238;
    int topY = 156;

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

        Color teamGlaze = p.inTeam ? Color{47, 191, 113, 56} : Color{0, 0, 0, 0};

        if (cols <= 4) {
            // 5-8p: Foto proporcional 4:5 à esquerda (rosto inteiro sem estourar!) + NOME GIGANTE à direita
            int pad = 10;
            int avW = (cols == 3) ? 148 : 106;
            int avH = h - 54;
            drawAgentAvatarV16(x + pad, y + pad, avW, avH, p.name, 0, alpha, false, p.avatarIdx, teamGlaze);

            int ix = x + pad + avW + 14;
            int iw = w - (pad + avW + 14) - 12;

            // Chip topo: LÍDER ou PRÓXIMO LÍDER
            int nameY = y + 54;
            if (p.isLeader || p.isNextLeader) {
                const char* cTxt = p.isLeader ? "LÍDER" : (cols == 4 ? "PRÓXIMO" : "PRÓX. LÍDER");
                Color cBg = p.isLeader ? hex(0x45300A, 248) : hex(0x0E2E52, 248);
                Color cBd = p.isLeader ? C_AMBER : C_ACCENT;
                Color cFg = p.isLeader ? hex(HEX_AMBER_TEXT) : C_ACCENT;
                int cw = std::min(iw, textWidth(g_fontUi800, cTxt, 13) + 32);
                roundedRect(ix, y + 12, cw, 26, 8, cBg, cBd, 2);
                drawSpriteTinted("v16_crown", ix + 6, y + 17, 15, 15, cFg);
                drawText(g_fontUi800, cTxt, 13, cFg, ix + 24, y + 25, 0);
                nameY = y + 70;
            }

            // NOME GIGANTE protagonista
            int namePx = (cols == 3) ? 52 : 42;
            std::string nm = p.name;
            while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > iw) nm.pop_back();
            drawText(g_fontDisp800, nm, namePx, hex(HEX_TEXT, alpha), ix, nameY, 0);

            // Selo NA BATALHA verde vibrante
            if (p.inTeam) {
                int sw = std::min(iw, 146);
                roundedRect(ix, y + h - 84, sw, 30, 8, hex(0x0C4A28, 248), C_GREEN, 2);
                drawSpriteTinted("v16_swords", ix + 8, y + h - 77, 16, 16, hex(HEX_GREEN_ICON));
                drawText(g_fontUi800, "NA BATALHA", 13, hex(HEX_GREEN_TEXT), ix + 28, y + h - 69, 0);
            }
        } else {
            // 9-10p: Vertical proporcional com degradê alto e NOME GIGANTE
            drawAgentAvatarV16(x + 3, y + 3, w - 6, h - 46, p.name, 0, alpha, false, p.avatarIdx, teamGlaze);
            int gradH = 120;
            for (int gy = 0; gy < gradH; gy += 3) {
                float k = float(gy) / float(gradH);
                setColor({5, 8, 14, Uint8(k * k * 250)});
                SDL_Rect st{x + 3, y + h - 43 - gradH + gy, w - 6, 3};
                SDL_RenderFillRect(g_ren, &st);
            }
            if (p.isLeader || p.isNextLeader) {
                const char* cTxt = p.isLeader ? "LÍDER" : "PRÓXIMO";
                Color cBg = p.isLeader ? hex(0x45300A, 248) : hex(0x0E2E52, 248);
                Color cBd = p.isLeader ? C_AMBER : C_ACCENT;
                Color cFg = p.isLeader ? hex(HEX_AMBER_TEXT) : C_ACCENT;
                int cw = textWidth(g_fontUi800, cTxt, 12) + 28;
                roundedRect(x + 8, y + 8, cw, 24, 7, cBg, cBd, 2);
                drawSpriteTinted("v16_crown", x + 13, y + 13, 14, 14, cFg);
                drawText(g_fontUi800, cTxt, 12, cFg, x + 30, y + 20, 0);
            }
            if (p.inTeam) {
                int sw = 88;
                roundedRect(x + w - 8 - sw, y + 8, sw, 24, 7, hex(0x0C4A28, 248), C_GREEN, 2);
                drawText(g_fontUi800, "BATALHA", 12, hex(HEX_GREEN_TEXT), x + w - 8 - sw / 2, y + 20, 1);
            }
            int namePx = 42;
            std::string nm = p.name;
            while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > w - 16) nm.pop_back();
            drawText(g_fontDisp800, nm, namePx, hex(HEX_TEXT, alpha), x + w / 2, y + h - 68, 1);
        }

        // Faixa inferior limpa e escura com 5 pílulas R1..R5 bem contrastadas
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
