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
    std::vector<HomeCardSpec> cards;
    cards.push_back({"v16_book", "REGRAS", "Veja os papéis do jogo", "",
                     hex(0x1B3A5C), hex(0x0B1E33), hex(0x8FCBFF), 1});
    cards.push_back({"v16_shield", "NOVA PARTIDA", "5 a 10 jogadores na TV", "",
                     hex(0x12406E), hex(0x0B2B4A), hex(0x7FE3FF), 0});
    if (hasSave) {
        cards.push_back({"v16_history", "CONTINUAR", saveDesc.empty() ? "Retomar partida salva" : saveDesc,
                         "PARTIDA SALVA", hex(0x2A2140), hex(0x171126), hex(0xC4B0F0), 5});
    }
    return cards;
}

// Renderiza a Tela 1 (HOME) exatamente conforme o contrato v1.6 (1280x720)
template <typename HitFn>
static inline void renderHomeV16(double t, int focusIdx, bool hasSave, const std::string& saveDesc,
                                 const char* versionStr, HitFn onHit, bool instant = false) {
    // 1. Cabeçalho (.home-top: y=0..110, rgba(8,12,19,0.90), border-bottom 1px #2B3A4F)
    setColor({8, 12, 19, 230});
    SDL_Rect topBar{0, 0, W, 110};
    SDL_RenderFillRect(g_ren, &topBar);
    setColor(C_BORDER);
    SDL_Rect topLine{0, 109, W, 1};
    SDL_RenderFillRect(g_ren, &topLine);

    // Título centralizado: "THE " (#F4F8FC) + "RESISTANCE" (#7FE3FF) em Saira Condensed 800, 58px
    int wThe = textWidth(g_fontDisp800, "THE ", 58);
    int wRes = textWidth(g_fontDisp800, "RESISTANCE", 58);
    int titleX = (W - (wThe + wRes)) / 2;
    drawText(g_fontDisp800, "THE ", 58, C_TEXT, titleX, 56, 0);
    drawText(g_fontDisp800, "RESISTANCE", 58, C_ACCENT, titleX + wThe, 56, 0);

    // Versão discreta no canto superior direito (.home-version: top 18px, right 48px, 15px, #7E93AB)
    drawText(g_fontUi700, std::string("v") + versionStr, 15, C_MUTED, W - 48, 26, 2);

    // 2. Cards verticais (.home-cards: top 160px, gap 20px, w=368, h=452, r=20)
    auto cards = buildHomeCards(hasSave, saveDesc);
    int count = int(cards.size());
    const int cw = 368, ch = 452, gap = 20, baseY = 160;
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
        Uint8 alpha = f ? 255 : 196; // 77% opacidade nos cards fora de foco

        // Sombra + cantoneiras de foco (ou sombra suave nos não-focados)
        if (f) {
            focusGlow(bx, by, cw, ch, 20, C_FOCUS, t);
        } else {
            roundedRect(bx + 2, by + 10, cw, ch, 20, {0, 0, 0, 115}, {0, 0, 0, 0}, 0);
        }

        // Corpo do card com degradê linear (#1C2C46 -> #111D2F) e borda 2px (#EAF7FF focado / #2B3A4F)
        roundedRectGrad(bx, by, cw, ch, 20, hex(0x1C2C46), hex(0x111D2F),
                        f ? C_FOCUS : C_BORDER, 2, alpha);

        // Caixa interna de arte (.h-art: padding 16px, w=336, h=288, r=14)
        int ax = bx + 16, ay = by + 16, aw = cw - 32, ah = 288;
        roundedRectGrad(ax, ay, aw, ah, 14, cards[i].artTop, cards[i].artBot, C_BORDER, 1, alpha);
        drawSceneGrid(ax + 4, ay + 4, aw - 8, ah - 8, 32, hex(0x3A506E, Uint8((56 * int(alpha)) / 255)));

        // Ícone SVG rasterizado 152x152 centralizado
        drawSpriteTinted(cards[i].iconName, ax + (aw - 152) / 2, ay + (ah - 152) / 2,
                         152, 152, cards[i].iconColor, alpha);

        // Título do card (Saira Condensed 800, 40px) e subtítulo (Barlow 700, 17px)
        Color tCol = C_TEXT; tCol.a = alpha;
        int titleY = by + 16 + ah + 36;
        drawText(g_fontDisp800, cards[i].title, 40, tCol, bx + cw / 2, titleY, 1);
        drawText(g_fontUi700, cards[i].desc, 17, tCol, bx + cw / 2, titleY + 33, 1);

        // Chip "PARTIDA SALVA" no card CONTINUAR (.chip.save-tag)
        if (!cards[i].saveTag.empty()) {
            int tw = textWidth(g_fontUi800, cards[i].saveTag, 14);
            int chipW = 12 + 17 + 6 + tw + 12;
            int chipH = 26;
            int cx = bx + (cw - chipW) / 2;
            int cy = titleY + 52;
            Color bgChip{10, 16, 26, Uint8((230 * int(alpha)) / 255)};
            Color bdChip = C_BORDER; bdChip.a = alpha;
            Color txChip = C_TEXT2; txChip.a = alpha;
            roundedRect(cx, cy, chipW, chipH, 13, bgChip, bdChip, 2);
            drawSpriteTinted("v16_check", cx + 10, cy + 4, 17, 17, C_TEXT2, alpha);
            drawText(g_fontUi800, cards[i].saveTag, 14, txChip, cx + 33, cy + 13, 0);
        }

        onHit(bx, by, cw, ch, i);
    }

    // 3. Rodapé centralizado v1.6 (D-Pad Escolher · (A) Abrir · (ZL)+(ZR) Atualizar)
    drawFooter({{"D-Pad", "Escolher"}, {"A", "Abrir"}, {"ZL+ZR", "Atualizar"}}, -1, t);
}
