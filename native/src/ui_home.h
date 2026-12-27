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
    cards.push_back({"v16_book", "REGRAS", "Veja os papéis do jogo", "",
                     hex(HEX_ART_BOOK_TOP), hex(HEX_ART_BOOK_BOT), hex(HEX_CMD), 1});
    cards.push_back({"v16_shield", "NOVA PARTIDA", "5 a 10 jogadores na TV", "",
                     hex(HEX_ART_BLUE_TOP), hex(HEX_ART_BLUE_BOT), hex(HEX_ACCENT), 0});
    if (hasSave) {
        cards.push_back({"v16_history", "CONTINUAR", saveDesc.empty() ? "Retomar partida salva" : saveDesc,
                         "PARTIDA SALVA", hex(HEX_ART_PURP_TOP), hex(HEX_ART_PURP_BOT), hex(HEX_ART_PURP_ICO), 5});
    }
    return cards;
}

// Renderiza a Tela 1 (HOME) exatamente conforme o contrato v1.6 (1280x720)
template <typename HitFn>
static inline void renderHomeV16(double t, int focusIdx, bool hasSave, const std::string& saveDesc,
                                 const char* versionStr, HitFn onHit, bool instant = false) {
    using namespace UiTheme;
    // 1. Cabeçalho (.home-top: y=0..HEADER_HOME_H)
    setColor({8, 12, 19, 230});
    SDL_Rect topBar{0, 0, W, HEADER_HOME_H};
    SDL_RenderFillRect(g_ren, &topBar);
    setColor(C_BORDER);
    SDL_Rect topLine{0, HEADER_HOME_H - 1, W, 1};
    SDL_RenderFillRect(g_ren, &topLine);

    // Título centralizado: "THE " (#F4F8FC) + "RESISTANCE" (#7FE3FF)
    int wThe = textWidth(g_fontDisp800, "THE ", FONT_HOME_LOGO);
    int wRes = textWidth(g_fontDisp800, "RESISTANCE", FONT_HOME_LOGO);
    int titleX = (W - (wThe + wRes)) / 2;
    drawText(g_fontDisp800, "THE ", FONT_HOME_LOGO, C_TEXT, titleX, 56, 0);
    drawText(g_fontDisp800, "RESISTANCE", FONT_HOME_LOGO, C_ACCENT, titleX + wThe, 56, 0);

    // Versão discreta no canto superior direito
    drawText(g_fontUi700, std::string("v") + versionStr, FONT_HOME_VERSION, C_MUTED, W - MARGIN_X, 26, 2);

    // 2. Cards verticais
    auto cards = buildHomeCards(hasSave, saveDesc);
    int count = int(cards.size());
    const int cw = HOME_CARD_W, ch = HOME_CARD_H, gap = HOME_CARD_GAP, baseY = HOME_CARD_Y;
    int totalW = count * cw + (count - 1) * gap;
    int startX = (W - totalW) / 2;

    static double lift[4] = {};
    for (int i = 0; i < count; i++) {
        bool f = (i == focusIdx);
        double targetLift = f ? -8.0 : 0.0;
        if (instant) lift[i] = targetLift;
        else lift[i] += (targetLift - lift[i]) * 0.25;

        int bx = startX + i * (cw + gap);
        int by = baseY + int(round(lift[i]));
        Uint8 alpha = f ? 255 : 196;

        if (f) {
            focusGlow(bx, by, cw, ch, RADIUS_HOME_CARD, C_FOCUS, t);
        } else {
            roundedRect(bx + 2, by + 10, cw, ch, RADIUS_HOME_CARD, {0, 0, 0, 115}, {0, 0, 0, 0}, 0);
        }

        roundedRectGrad(bx, by, cw, ch, RADIUS_HOME_CARD, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT),
                        f ? C_FOCUS : C_BORDER, 2, alpha);

        int ax = bx + 16, ay = by + 16, aw = cw - 32, ah = HOME_ART_H;
        roundedRectGrad(ax, ay, aw, ah, RADIUS_PLAYER_CARD, cards[i].artTop, cards[i].artBot, C_BORDER, 1, alpha);
        drawSceneGrid(ax + 4, ay + 4, aw - 8, ah - 8, 32, hex(0x3A506E, Uint8((56 * int(alpha)) / 255)));

        drawSpriteTinted(cards[i].iconName, ax + (aw - HOME_ICON_SZ) / 2, ay + (ah - HOME_ICON_SZ) / 2,
                         HOME_ICON_SZ, HOME_ICON_SZ, cards[i].iconColor, alpha);

        Color tCol = C_TEXT; tCol.a = alpha;
        int titleY = by + 16 + ah + 36;
        drawText(g_fontDisp800, cards[i].title, FONT_HOME_CARD_TITLE, tCol, bx + cw / 2, titleY, 1);
        drawText(g_fontUi700, cards[i].desc, FONT_HOME_CARD_DESC, tCol, bx + cw / 2, titleY + 33, 1);

        if (!cards[i].saveTag.empty()) {
            int tw = textWidth(g_fontUi800, cards[i].saveTag, FONT_HOME_SAVE_CHIP);
            int chipW = 12 + 17 + 6 + tw + 12;
            int chipH = 26;
            int cx = bx + (cw - chipW) / 2;
            int cy = titleY + 52;
            Color bgChip{10, 16, 26, Uint8((230 * int(alpha)) / 255)};
            Color bdChip = C_BORDER; bdChip.a = alpha;
            Color txChip = C_TEXT2; txChip.a = alpha;
            roundedRect(cx, cy, chipW, chipH, 13, bgChip, bdChip, 2);
            drawSpriteTinted("v16_check", cx + 10, cy + 4, 17, 17, C_TEXT2, alpha);
            drawText(g_fontUi800, cards[i].saveTag, FONT_HOME_SAVE_CHIP, txChip, cx + 33, cy + 13, 0);
        }

        onHit(bx, by, cw, ch, i);
    }

    drawFooter({{"D-Pad", "Escolher"}, {"A", "Abrir"}, {"ZL+ZR", "Atualizar"}}, -1, t);
}
