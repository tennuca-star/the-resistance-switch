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

    // Faixa superior compacta
    roundedRect(MARGIN_X, CONV_RIBBON_Y, W - 2 * MARGIN_X, CONV_RIBBON_H, 11, hex(0x111A28, 244), C_BORDER, 1);
    if (d.leaderIsBot) {
        drawText(g_fontDisp700, d.leaderName + " (ROBÔ) está escolhendo a equipe...", FONT_CONV_RIBBON - 1, C_TEXT2, MARGIN_X + 22, CONV_RIBBON_Y + 25, 0);
    } else {
        std::string p1 = "Escolha ";
        std::string p2 = std::to_string(d.teamSize) + " agentes";
        std::string p3 = " para a batalha";
        int w1 = textWidth(g_fontDisp700, p1, FONT_CONV_RIBBON);
        int w2 = textWidth(g_fontDisp800, p2, FONT_CONV_RIBBON);
        drawText(g_fontDisp700, p1, FONT_CONV_RIBBON, C_TEXT, MARGIN_X + 22, CONV_RIBBON_Y + 25, 0);
        drawText(g_fontDisp800, p2, FONT_CONV_RIBBON, C_ACCENT, MARGIN_X + 22 + w1, CONV_RIBBON_Y + 25, 0);
        drawText(g_fontDisp700, p3, FONT_CONV_RIBBON, C_TEXT, MARGIN_X + 22 + w1 + w2, CONV_RIBBON_Y + 25, 0);
    }

    // Contador à direita: "[espadas] X DE Y NA BATALHA"
    bool ready = (d.selectedCount == d.teamSize);
    std::string cntTxt = std::to_string(d.selectedCount) + " DE " + std::to_string(d.teamSize) + " NA BATALHA";
    int cntW = textWidth(g_fontUi800, cntTxt, FONT_CONV_COUNT) + 46;
    int cntX = W - MARGIN_X - 12 - cntW;
    roundedRect(cntX, CONV_RIBBON_Y + 8, cntW, 32, 16, ready ? hex(HEX_GREEN_DEEP) : hex(0x162235),
                ready ? C_GREEN : C_ACCENT, 1);
    drawSpriteTinted("v16_swords", cntX + 12, CONV_RIBBON_Y + 16, 16, 16, ready ? hex(HEX_GREEN_ICON) : C_ACCENT);
    drawText(g_fontUi800, cntTxt, FONT_CONV_COUNT, ready ? hex(HEX_GREEN_TEXT) : C_CMD, cntX + 34, CONV_RIBBON_Y + 25, 0);

    // Cronômetro opcional ao lado esquerdo do contador
    if (d.timerSec > 0) {
        int mm = d.timerSec / 60, ss = d.timerSec % 60;
        char tbuf[16]; snprintf(tbuf, sizeof(tbuf), "%02d:%02d", mm, ss);
        std::string tStr = std::string(tbuf) + (d.timerPaused ? " PAUSA" : "");
        int tw = textWidth(g_fontUi800, tStr, FONT_CONV_COUNT) + 38;
        int tx = cntX - 10 - tw;
        bool low = (d.timerSec <= 15);
        roundedRect(tx, CONV_RIBBON_Y + 8, tw, 32, 16, low ? hex(HEX_SPY_CHIP_BG) : hex(0x131D2D), low ? C_SPY : C_BORDER, 1);
        drawSpriteTinted("v16_clock", tx + 10, CONV_RIBBON_Y + 16, 16, 16, low ? hex(HEX_SPY_TEXT) : C_TEXT2);
        drawText(g_fontUi800, tStr, FONT_CONV_COUNT, low ? hex(HEX_SPY_TEXT) : C_TEXT, tx + 30, CONV_RIBBON_Y + 25, 0);
    }

    // Grade horizontal balanceada em largura total
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = (cols == 5) ? 14 : 18;
    int gapY = 18;
    int w = (cols == 3) ? CONV_W6 : (cols == 4 ? CONV_W8 : CONV_W10);
    int h = CONV_CARD_H;
    int topY = CONV_GRID_Y;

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
        Uint8 alpha = (f || p.inTeam) ? 255 : 212;

        if (f) focusGlow(x, y, w, h, RADIUS_PLAYER_CARD, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, w, h, RADIUS_PLAYER_CARD, {0, 0, 0, 115}, {0, 0, 0, 0}, 0);

        Color topGrad = p.inTeam ? hex(HEX_TEAM_TOP) : hex(HEX_CARD_ALT_TOP);
        Color botGrad = p.inTeam ? hex(HEX_TEAM_BOT) : hex(HEX_CARD_ALT_BOT);
        Color bdCol = f ? C_FOCUS : (p.inTeam ? C_GREEN : C_BORDER);
        roundedRectGrad(x, y, w, h, RADIUS_PLAYER_CARD, topGrad, botGrad, bdCol, (f || p.inTeam) ? 2 : 1, alpha);

        int strip = (w < 240) ? 78 : (w < 300 ? 102 : 138);
        drawAgentAvatarV16(x + 2, y + 2, strip - 2, h - 4, p.name, p.seatNum, alpha, p.isLeader, p.avatarIdx);

        int ix = x + strip + 12;
        int iw = w - strip - 20;

        int nameTop = y + 36;
        if (p.isLeader || p.isNextLeader) {
            const char* cTxt = p.isLeader ? "LÍDER" : (w < 240 ? "PRÓXIMO" : "PRÓXIMO LÍDER");
            Color cBg = p.isLeader ? hex(HEX_AMBER_BG) : hex(HEX_RES_CHIP_BG);
            Color cBd = p.isLeader ? C_AMBER : C_RES;
            Color cFg = p.isLeader ? hex(HEX_AMBER_TEXT) : C_CMD;
            int cw = std::min(iw, textWidth(g_fontUi800, cTxt, FONT_CONV_CHIP) + 30);
            roundedRect(ix, y + 12, cw, 22, RADIUS_TAG, cBg, cBd, 1);
            drawSpriteTinted("v16_crown", ix + 6, y + 16, 13, 13, cFg);
            drawText(g_fontUi800, cTxt, FONT_CONV_CHIP, cFg, ix + 22, y + 24, 0);
            nameTop = y + 54;
        }

        int namePx = (w >= 350) ? FONT_CONV_NAME_6P : (w >= 260 ? FONT_CONV_NAME_8P : FONT_CONV_NAME_10P);
        std::string nm = p.name;
        while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > iw) nm.pop_back();
        drawText(g_fontDisp800, nm, namePx, hex(HEX_TEXT, alpha), ix, nameTop, 0);

        int stY = y + h - 86;
        if (p.inTeam) {
            int sw = std::min(iw, w < 240 ? 116 : 134);
            roundedRect(ix, stY, sw, 28, RADIUS_CHIP, hex(HEX_GREEN_DEEP), C_GREEN, 1);
            drawSpriteTinted("v16_swords", ix + 8, stY + 6, 15, 15, hex(HEX_GREEN_ICON));
            drawText(g_fontUi800, "NA BATALHA", FONT_CONV_BATTLE, hex(HEX_GREEN_TEXT), ix + 27, stY + 15, 0);
        } else {
            int sw = std::min(iw, 102);
            roundedRect(ix, stY, sw, 26, 7, hex(0x111A28), hex(HEX_BORDER), 1);
            drawText(g_fontUi700, "DISPONÍVEL", FONT_CONV_CHIP, C_MUTED, ix + sw / 2, stY + 14, 1);
        }

        int pGap = (w < 240) ? 3 : 4;
        int pw = (iw - 4 * pGap) / 5;
        int ph = (w < 240) ? 22 : 24;
        int py = y + h - ph - 12;
        for (int rIdx = 0; rIdx < 5; rIdx++) {
            drawRoundPillV16(ix + rIdx * (pw + pGap), py, pw, ph, rIdx + 1, p.roundHist[rIdx], true);
        }

        onHit(x, y, w, h, i);
    }

    if (ready) {
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar / Remover"}, {"+", "Confirmar equipe"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 2, t);
    } else {
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar / Remover"}, {"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
    }
}
