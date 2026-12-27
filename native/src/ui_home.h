// ui_home.h — Tela 1: HOME (Conversão 1:1 do preview v1.6 para C++ / SDL2)
#pragma once
#include "ui_gfx.h"
#include <string>
#include <vector>

struct HomeCardSpec {
    std::string iconName;
    std::string title;
    std::string desc;
    std::string saveTag;
    Color artTop;
    Color artBot;
    Color iconColor;
    int action; // 1 = Regras, 0 = Nova Partida, 5 = Continuar
};

static inline std::vector<HomeCardSpec> buildHomeCards(bool hasSave, const std::string& saveDesc) {
    using namespace UiTheme;
    std::vector<HomeCardSpec> cards;
    // Ordem solicitada: 1. NOVA PARTIDA, 2. CONTINUAR (se save), 3. REGRAS, 4. ATUALIZAR
    cards.push_back({"v16_shield", "NOVA PARTIDA", "5 a 10 jogadores na TV", "",
                     hex(HEX_ART_BLUE_TOP), hex(HEX_ART_BLUE_BOT), hex(HEX_ACCENT), 0});
    if (hasSave) {
        cards.push_back({"v16_history", "CONTINUAR", saveDesc.empty() ? "Retomar partida salva" : saveDesc,
                         "PARTIDA SALVA", hex(HEX_ART_PURP_TOP), hex(HEX_ART_PURP_BOT), hex(HEX_ART_PURP_ICO), 5});
    }
    cards.push_back({"v16_book", "REGRAS", "Veja os papéis do jogo", "",
                     hex(HEX_ART_BOOK_TOP), hex(HEX_ART_BOOK_BOT), hex(HEX_CMD), 1});
    cards.push_back({"v16_play", "ATUALIZAR", "Checar nova versão", "",
                     hex(HEX_ART_GRN_TOP), hex(HEX_ART_GRN_BOT), hex(HEX_GREEN_ICON), 2});
    return cards;
}

// Renderiza a Tela 1 (HOME) com foco em legibilidade 3m+ na TV
template <typename HitFn>
static inline void renderHomeV16(double t, int focusIdx, bool hasSave, const std::string& saveDesc,
                                 const char* versionStr, HitFn onHit, bool instant = false) {
    using namespace UiTheme;
    // 1. Cabeçalho limpo e bem legível
    setColor(hex(HEX_HEADER, 245));
    SDL_Rect topBar{0, 0, W, HEADER_HOME_H};
    SDL_RenderFillRect(g_ren, &topBar);
    setColor(C_BORDER);
    SDL_Rect topLine{0, HEADER_HOME_H - 1, W, 1};
    SDL_RenderFillRect(g_ren, &topLine);

    int logoSz = 62;
    int wThe = textWidth(g_fontDisp800, "THE ", logoSz);
    int wRes = textWidth(g_fontDisp800, "RESISTANCE", logoSz);
    int titleX = (W - (wThe + wRes)) / 2;
    drawText(g_fontDisp800, "THE ", logoSz, C_TEXT, titleX, 48, 0);
    drawText(g_fontDisp800, "RESISTANCE", logoSz, C_ACCENT, titleX + wThe, 48, 0);

    // Versão no canto superior direito
    drawText(g_fontUi800, std::string("v") + versionStr, 17, C_TEXT2, W - MARGIN_X, 48, 2);

    // 2. Cards verticais (3 cards sem save / 4 cards com save — sempre preenchendo bem a TV)
    auto cards = buildHomeCards(hasSave, saveDesc);
    int count = int(cards.size());
    const int gap = (count >= 4) ? 18 : 24;
    const int cw = (W - 2 * MARGIN_X - (count - 1) * gap) / count;
    const int ch = HOME_CARD_H;
    const int baseY = HOME_CARD_Y;
    const int artH = (count >= 4) ? 276 : HOME_ART_H;
    const int icoSz = (count >= 4) ? 136 : HOME_ICON_SZ;
    const int titleSz = (count >= 4) ? 40 : 48;
    const int descSz  = (count >= 4) ? 17 : 20;
    int startX = MARGIN_X;

    static double lift[4] = {};
    for (int i = 0; i < count; i++) {
        bool f = (i == focusIdx);
        double targetLift = f ? -10.0 : 0.0;
        if (instant) lift[i] = targetLift;
        else lift[i] += (targetLift - lift[i]) * 0.25;

        int bx = startX + i * (cw + gap);
        int by = baseY + int(round(lift[i]));
        Uint8 alpha = f ? 255 : 204;

        if (f) {
            focusGlow(bx, by, cw, ch, RADIUS_HOME_CARD, C_FOCUS, t);
        } else {
            roundedRect(bx + 2, by + 10, cw, ch, RADIUS_HOME_CARD, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);
        }

        roundedRectGrad(bx, by, cw, ch, RADIUS_HOME_CARD, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT),
                        f ? C_FOCUS : C_BORDER, f ? 3 : 2, alpha);

        int ax = bx + 14, ay = by + 14, aw = cw - 28;
        roundedRectGrad(ax, ay, aw, artH, RADIUS_PLAYER_CARD - 4, cards[i].artTop, cards[i].artBot, C_BORDER, 1, alpha);
        drawSceneGrid(ax + 4, ay + 4, aw - 8, artH - 8, 32, hex(0x3A506E, Uint8((56 * int(alpha)) / 255)));

        drawSpriteTinted(cards[i].iconName, ax + (aw - icoSz) / 2, ay + (artH - icoSz) / 2,
                         icoSz, icoSz, cards[i].iconColor, alpha);

        Color tCol = C_TEXT; tCol.a = alpha;
        Color dCol = C_TEXT2; dCol.a = alpha;
        int titleY = by + 14 + artH + 40;
        drawText(g_fontDisp800, cards[i].title, titleSz, tCol, bx + cw / 2, titleY, 1);
        drawText(g_fontUi700, cards[i].desc, descSz, dCol, bx + cw / 2, titleY + 38, 1);

        if (!cards[i].saveTag.empty()) {
            int tw = textWidth(g_fontUi800, cards[i].saveTag, 14);
            int chipW = 12 + 17 + 6 + tw + 12;
            int chipH = 28;
            int cx = bx + (cw - chipW) / 2;
            int cy = titleY + 62;
            Color bgChip{10, 16, 26, Uint8((235 * int(alpha)) / 255)};
            Color bdChip = C_GREEN; bdChip.a = alpha;
            roundedRect(cx, cy, chipW, chipH, 14, bgChip, bdChip, 2);
            drawSpriteTinted("v16_check", cx + 10, cy + 5, 17, 17, hex(HEX_GREEN_ICON), alpha);
            drawText(g_fontUi800, cards[i].saveTag, 14, hex(HEX_GREEN_TEXT, alpha), cx + 33, cy + 14, 0);
        }

        onHit(bx, by, cw, ch, i);
    }

    drawFooter({{"D-Pad", "Escolher"}, {"A", "Abrir"}}, 1, t);
}
