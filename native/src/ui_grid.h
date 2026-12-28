// ui_grid.h — Grade de jogadores compartilhada jogo/preview (v0.9.6):
// votação secreta/aberta/resultado em cards HORIZONTAIS (foto colorida
// preenchendo o banner, nome gigante, selo NA BATALHA visível em 5–10,
// pílulas ovais R1–R5) e tiro final com anel de segurar (A) por 1,2 s.
// Foto nunca é tingida por cor de time/resultado: só borda + selo + ✓/✗.
#pragma once
#include "game_core.h"
#include "ui_gfx.h"
#include <string>
#include <vector>

struct GridOptions {
    int focus = -1;
    std::vector<int> marked;   // na batalha (equipe proposta)
    std::vector<int> dimmed;   // fora da mira (tiro final)
    int topY = 182;
    double t = 0.0;
    int mode = 0;              // 0 = tiro final, 1 = voto secreto, 2 = voto aberto/resultado
    int activeSeat = -1;       // quem está votando agora (modo 1)
    double sniperHold = 0.0;   // 0..1 progresso de segurar (A) no alvo focado
};

static inline bool gridContains(const std::vector<int>& v, int i) {
    return std::find(v.begin(), v.end(), i) != v.end();
}

static inline void drawGridPills(const game::GameState& g, int seat, bool isMarked,
                                 int x, int y, int w, int h) {
    using namespace UiTheme;
    setColor(hex(HEX_HEADER, 244));
    SDL_Rect bar{x + 3, y + h - 40, w - 6, 37}; SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect ln{x + 3, y + h - 40, w - 6, 1}; SDL_RenderFillRect(g_ren, &ln);
    int padX = 10, pGap = (w < 250) ? 4 : 6;
    int pw = (w - 2 * padX - 4 * pGap) / 5;
    for (int m = 0; m < 5; m++) {
        const auto& mr = g.missionResults[m];
        int pst = 0;
        if (mr.completed) {
            bool inM = gridContains(mr.teamIds, seat);
            if (inM) pst = (mr.outcome == game::Faction::Resistance) ? 1 : 2;
        } else if (m == g.missionIndex) pst = isMarked ? 3 : 4;
        drawRoundPillV16(x + padX + m * (pw + pGap), y + h - 33, pw, 26, m + 1, pst, true);
    }
}

template <typename HitFn>
static inline void renderPlayerGridV16(const game::GameState& g, const std::vector<int>& avatarIdx,
                                       const GridOptions& o, HitFn onHit) {
    using namespace UiTheme;
    int n = int(g.players.size());
    if (n <= 0) return;
    auto avOf = [&](int i) {
        return (i < int(avatarIdx.size()) && avatarIdx[i] >= 0) ? avatarIdx[i] : (i % 10);
    };

    // ---------- Tiro final: cards verticais + anel de segurar (A) ----------
    if (o.mode == 0) {
        int rows = (n <= 6) ? 1 : 2;
        int gapX = 16, gapY = 14;
        int topCount = (rows == 1) ? n : ((n + 1) / 2);
        int botCount = n - topCount;
        int w = (W - 2 * MARGIN_X - (topCount - 1) * gapX) / topCount;
        int h = (rows == 1) ? 430 : 210;
        for (int i = 0; i < n; i++) {
            int r = (i < topCount) ? 0 : 1;
            int col = (r == 0) ? i : (i - topCount);
            int rowCount = (r == 0) ? topCount : botCount;
            int rowW = rowCount * w + (rowCount - 1) * gapX;
            int x = (W - rowW) / 2 + col * (w + gapX);
            int y = o.topY + r * (h + gapY) + ((o.focus == i) ? -6 : 0);
            const auto& p = g.players[i];
            bool isDim = gridContains(o.dimmed, i);
            bool f = (o.focus == i);
            Uint8 alpha = isDim ? 90 : (f ? 255 : 215);
            if (f) focusGlow(x, y, w, h, 18, hex(UiTheme::HEX_SPY_TEXT), o.t);
            else roundedRect(x + 2, y + 8, w, h, 18, {0, 0, 0, 125}, {0, 0, 0, 0}, 0);
            Color bd = isDim ? hex(UiTheme::HEX_AZUL_FUNDO_1C2533) : (f ? C_SPY : C_BORDER);
            roundedRectGrad(x, y, w, h, 18, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), bd, f ? 3 : 2, alpha);
            // Foto colorida preenchendo o card, sem verniz vermelho.
            drawAgentAvatarV16(x + 3, y + 3, w - 6, h - 6, p.name, 0, alpha, false, avOf(i));
            if (isDim) {
                setColor({4, 7, 11, 190});
                SDL_Rect ov{x + 3, y + 3, w - 6, h - 6}; SDL_RenderFillRect(g_ren, &ov);
            } else {
                int gradH = 112;
                for (int gy = 0; gy < gradH; gy += 4) {
                    float k = float(gy) / float(gradH);
                    setColor({5, 8, 14, Uint8(k * k * 245)});
                    SDL_Rect st{x + 3, y + h - 3 - gradH + gy, w - 6, 4};
                    SDL_RenderFillRect(g_ren, &st);
                }
            }
            if (isDim) {
                roundedRect(x + 12, y + 12, w - 24, 32, 8, hex(UiTheme::HEX_AZUL_FUNDO_141B26, 240), hex(UiTheme::HEX_AZUL_ESCURO_334155), 1);
                drawTextFit(g_fontUi800, "FORA DA MIRA", 15, C_MUTED, x + w / 2, y + 29, w - 32, 1, 13);
            } else if (f) {
                roundedRect(x + 12, y + 12, w - 24, 32, 8, C_SPY, C_SPY, 0);
                drawTextFit(g_fontUi800, "ALVO NA MIRA!", 15, C_TEXT, x + w / 2, y + 29, w - 32, 1, 13);
                int crossSz = (h >= 300) ? 116 : 72;
                drawSpriteTinted("v16_crosshair", x + (w - crossSz) / 2, y + (h - 84 - crossSz) / 2,
                                 crossSz, crossSz, hex(UiTheme::HEX_VERMELHO_GELO_FFD7DB));
                // C2: anel de progresso de segurar (A) por 1,2 s sobre o alvo.
                drawHoldRing(x + w / 2, y + (h - 84) / 2, (h >= 300) ? 44 : 34, o.sniperHold, C_SPY);
            }
            drawPlayerName(p.name, (w >= 200) ? 42 : 36, isDim ? hex(UiTheme::HEX_AZUL_MEDIO_64748B) : C_TEXT,
                           x + w / 2, y + h - 48, w - 16, 1);
            drawTextFit(g_fontUi800,
                        isDim ? "ATIRADOR" : (f ? "SEGURE (A) PARA ATIRAR" : "SUSPEITO"),
                        16, isDim ? hex(UiTheme::HEX_AZUL_MEDIO_475569) : (f ? hex(HEX_SPY_TEXT) : C_TEXT2),
                        x + w / 2, y + h - 18, w - 14, 1, 13);
            onHit(x, y, w, h, i);
        }
        return;
    }

    // ---------- Votação (secreta, aberta e resultado): cards horizontais ----------
    bool secret = (o.mode == 1);
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = (cols == 5) ? 14 : 18;
    int gapY = 14;
    int w = (W - 2 * MARGIN_X - (cols - 1) * gapX) / cols;
    int h = secret ? 150 : 204;

    for (int i = 0; i < n; i++) {
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int x = (W - rowW) / 2 + col * (w + gapX);
        const auto& p = g.players[i];
        bool isMarked = gridContains(o.marked, i);
        bool isTurn = secret && (i == o.activeSeat);
        bool voted = (i < int(g.votes.size()) && g.votes[i] >= 0);
        int curVote = g.voteBannerActive ? p.lastVote : (i < int(g.votes.size()) ? g.votes[i] : -1);
        bool f = (o.focus == i);
        int y = o.topY + r * (h + gapY) + ((f || isTurn) ? -5 : 0);
        Uint8 alpha = (f || isTurn || voted || !secret) ? 255 : 210;

        if (f || isTurn) focusGlow(x, y, w, h, 16, isTurn ? C_AMBER : C_FOCUS, o.t);
        else roundedRect(x + 2, y + 8, w, h, 16, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

        Color bd = C_BORDER;
        if (secret) bd = voted ? C_FOCUS : (isTurn ? C_AMBER : C_BORDER);
        else if (curVote >= 0) bd = (curVote == 1) ? C_GREEN : C_SPY;
        if (f) bd = C_FOCUS;
        // Fundo neutro sempre; resultado só na borda + selo com ✓/✗.
        roundedRectGrad(x, y, w, h, 16, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), bd,
                        (f || isTurn || voted || curVote >= 0) ? 3 : 1, alpha);

        int pad = 8;
        int avW = secret ? (cols == 3 ? 96 : (cols == 4 ? 84 : 72))
                         : (cols == 3 ? 132 : (cols == 4 ? 112 : 88));
        int avH = h - 48;
        drawAgentAvatarV16(x + pad, y + pad, avW, avH, p.name, 0, alpha, false, avOf(i));

        int ix = x + pad + avW + 12;
        int iw = w - (pad + avW + 12) - 10;

        // Selo principal (ícone + texto, S6)
        std::string seal;
        const char* sealIco = nullptr;
        Color sealBg = hex(UiTheme::HEX_AZUL_FUNDO_0D1522), sealBd = C_BORDER, sealFg = C_MUTED;
        if (secret) {
            if (voted) { // neutro branco: não entrega a escolha
                seal = "VOTOU"; sealIco = "v16_check";
                sealBg = hex(HEX_TEXT); sealBd = hex(HEX_TEXT); sealFg = hex(HEX_DARK);
            } else if (isTurn) { // sem âmbar cheio
                seal = "SUA VEZ!"; sealIco = "v16_clock";
                sealBg = hex(UiTheme::HEX_AMARELO_FUNDO_2A2008); sealBd = C_AMBER; sealFg = hex(HEX_AMBER_TEXT);
            } else {
                seal = "AGUARDANDO"; sealIco = "v16_clock";
            }
        } else {
            if (curVote == 1) {
                seal = "APROVOU"; sealIco = "v16_check";
                sealBg = hex(UiTheme::HEX_VERDE_ESCURO_0C4A28); sealBd = C_GREEN; sealFg = hex(HEX_GREEN_TEXT);
            } else if (curVote == 0) {
                seal = "REJEITOU"; sealIco = "v16_x";
                sealBg = hex(UiTheme::HEX_VERMELHO_ESCURO_4F121C); sealBd = C_SPY; sealFg = hex(HEX_SPY_TEXT);
            } else {
                seal = "AGUARDANDO"; sealIco = "v16_clock";
            }
        }
        int sealPx = fitFontPx(g_fontUi800, seal, 16, iw - 34, 12);
        int sealW = std::min(iw, textWidth(g_fontUi800, seal, sealPx) + 36);
        roundedRect(ix, y + 10, sealW, 30, 8, sealBg, sealBd, 2);
        if (sealIco) drawSpriteTinted(sealIco, ix + 8, y + 17, 16, 16, sealFg);
        drawText(g_fontUi800, seal, sealPx, sealFg, ix + 29, y + 26, 0);

        // NOME gigante protagonista
        int namePx = secret ? (cols == 3 ? 42 : 38) : (cols == 3 ? 50 : (cols == 4 ? 44 : 38));
        drawPlayerName(p.name, namePx, hex(HEX_TEXT, alpha), ix, y + (secret ? 72 : 84), iw, 0);

        // Selo NA BATALHA visível em 5–10 (secreto, aberto e resultado)
        if (isMarked) {
            int bPx = fitFontPx(g_fontUi800, "NA BATALHA", 15, iw - 32, 12);
            int bw = std::min(iw, textWidth(g_fontUi800, "NA BATALHA", bPx) + 34);
            int by = y + h - 78;
            roundedRect(ix, by, bw, 30, 8, hex(UiTheme::HEX_VERDE_ESCURO_0C4A28, 248), C_GREEN, 2);
            drawSpriteTinted("v16_swords", ix + 8, by + 7, 16, 16, hex(HEX_GREEN_ICON));
            drawText(g_fontUi800, "NA BATALHA", bPx, hex(HEX_GREEN_TEXT), ix + 29, by + 16, 0);
        }

        drawGridPills(g, i, isMarked, x, y, w, h);
        onHit(x, y, w, h, i);
    }
}
