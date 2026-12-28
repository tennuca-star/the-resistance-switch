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
    int states[5] = {};
    for (int m = 0; m < 5; m++) {
        const auto& mr = g.missionResults[m];
        if (mr.completed) {
            if (gridContains(mr.teamIds, seat))
                states[m] = (mr.outcome == game::Faction::Resistance) ? 1 : 2;
        } else if (m == g.missionIndex) states[m] = isMarked ? 3 : 4;
    }
    drawRoundPillsBar(x, y, w, h, states, 40, 37, 33, 10, (w < 250) ? 4 : 6);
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
        PlayerGridLayout grid = verticalPlayerGrid(n, o.topY);
        int w = grid.cardW, h = grid.cardH;
        for (int i = 0; i < n; i++) {
            const auto& p = g.players[i];
            bool isDim = gridContains(o.dimmed, i);
            bool f = (o.focus == i);
            UiRect cell = grid.cell(i, f ? -6 : 0);
            int x = cell.x, y = cell.y;
            Uint8 alpha = isDim ? 90 : (f ? 255 : 215);
            // Banner vertical (agrupamento único); nome depois do véu do dim.
            PlayerBannerSpec banner;
            banner.kind = PlayerBannerKind::Vertical;
            banner.name = p.name;
            banner.avatarIdx = avOf(i);
            banner.alpha = alpha;
            banner.border = isDim ? hex(UiTheme::HEX_AZUL_FUNDO_1C2533) : (f ? C_SPY : C_BORDER);
            banner.borderW = f ? 3 : 2;
            banner.radius = 18;
            banner.focused = f;
            banner.focusAccent = hex(UiTheme::HEX_SPY_TEXT);
            banner.t = o.t;
            banner.shadowAlpha = 125;
            banner.pad = 3;
            banner.showName = false;
            banner.gradientH = isDim ? 0 : 112;
            drawPlayerBanner(x, y, w, h, banner);
            if (isDim) {
                setColor({4, 7, 11, 190});
                SDL_Rect ov{x + 3, y + 3, w - 6, h - 6}; SDL_RenderFillRect(g_ren, &ov);
            }
            if (isDim || f) {
                SealSpec seal = sealTone(isDim ? SealTone::Dimmed : SealTone::SolidFail,
                                         isDim ? "FORA DA MIRA" : "ALVO NA MIRA!", nullptr);
                seal.h = 32; seal.fontPx = 15; seal.minPx = 13;
                seal.centerText = true; seal.fitSlack = 8;
                drawSealBox(x + 12, y + 12, w - 24, seal);
            }
            if (!isDim && f) {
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
    int h = secret ? 150 : 204;
    PlayerGridLayout grid = horizontalPlayerGrid(n, o.topY, h);
    int cols = grid.cols;
    int w = grid.cardW;

    for (int i = 0; i < n; i++) {
        const auto& p = g.players[i];
        bool isMarked = gridContains(o.marked, i);
        bool isTurn = secret && (i == o.activeSeat);
        bool voted = (i < int(g.votes.size()) && g.votes[i] >= 0);
        int curVote = g.voteBannerActive ? p.lastVote : (i < int(g.votes.size()) ? g.votes[i] : -1);
        bool f = (o.focus == i);
        UiRect cell = grid.cell(i, (f || isTurn) ? -5 : 0);
        int x = cell.x, y = cell.y;
        Uint8 alpha = (f || isTurn || voted || !secret) ? 255 : 210;

        Color bd = C_BORDER;
        if (secret) bd = voted ? C_FOCUS : (isTurn ? C_AMBER : C_BORDER);
        else if (curVote >= 0) bd = (curVote == 1) ? C_GREEN : C_SPY;
        if (f) bd = C_FOCUS;
        // Banner do jogador; fundo neutro sempre, resultado só borda + selo.
        PlayerBannerSpec banner;
        banner.kind = (cols == 5) ? PlayerBannerKind::Compact : PlayerBannerKind::Horizontal;
        banner.name = p.name;
        banner.avatarIdx = avOf(i);
        banner.alpha = alpha;
        banner.border = bd;
        banner.borderW = (f || isTurn || voted || curVote >= 0) ? 3 : 1;
        banner.radius = 16;
        banner.focused = (f || isTurn);
        banner.focusAccent = isTurn ? C_AMBER : C_FOCUS;
        banner.t = o.t;
        banner.shadowAlpha = 120;
        banner.pad = 8;
        banner.avatarW = secret ? (cols == 3 ? 96 : (cols == 4 ? 84 : 72))
                                : (cols == 3 ? 132 : (cols == 4 ? 112 : 88));
        banner.namePx = secret ? (cols == 3 ? 42 : 38) : (cols == 3 ? 50 : (cols == 4 ? 44 : 38));
        banner.nameY = secret ? 72 : 84;
        banner.nameColor = hex(HEX_TEXT, alpha);
        PlayerBannerInfo info = drawPlayerBanner(x, y, w, h, banner);
        int ix = info.infoX, iw = info.infoW;

        // Selo principal (ícone + texto, S6) — tom por estado, em ui_seal.h
        SealSpec seal;
        if (secret) {
            if (voted) seal = sealTone(SealTone::NeutralWhite, "VOTOU", "v16_check"); // não entrega a escolha
            else if (isTurn) seal = sealTone(SealTone::AmberSolid, "SUA VEZ!", "v16_clock");
            else seal = sealTone(SealTone::Muted, "AGUARDANDO", "v16_clock");
        } else {
            if (curVote == 1) seal = sealTone(SealTone::Success, "APROVOU", "v16_check");
            else if (curVote == 0) seal = sealTone(SealTone::Fail, "REJEITOU", "v16_x");
            else seal = sealTone(SealTone::Muted, "AGUARDANDO", "v16_clock");
        }
        seal.h = 30; seal.fontPx = 16; seal.widthPad = 36; seal.fitSlack = 34;
        drawSealFit(ix, y + 10, iw, seal);

        // Selo NA BATALHA visível em 5–10 (secreto, aberto e resultado)
        if (isMarked) {
            SealSpec battle = sealTone(SealTone::Battle, "NA BATALHA", "v16_swords");
            battle.h = 30; battle.fontPx = 15; battle.widthPad = 34; battle.fitSlack = 32;
            drawSealFit(ix, y + h - 78, iw, battle);
        }

        drawGridPills(g, i, isMarked, x, y, w, h);
        onHit(x, y, w, h, i);
    }
}
