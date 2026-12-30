// ui_grid.h — Grade de jogadores compartilhada jogo/preview (v0.9.6):
// votação SECRETA em cards VERTICAIS numa fileira só (foto cheia, nome gigante
// na base, selo de estado no topo, faixa NA BATALHA acima do nome, SEM pílulas
// R1–R5); votação aberta/resultado em cards HORIZONTAIS com pílulas R1–R5;
// tiro final com anel de segurar (A) por 1,2 s.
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
            // 5 = rodada passada e não foi ("R1 —"), diferente de futura (0).
            states[m] = gridContains(mr.teamIds, seat)
                            ? ((mr.outcome == game::Faction::Resistance) ? 1 : 2) : 5;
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
        return (i < int(avatarIdx.size()) && avatarIdx[i] >= 0) ? avatarIdx[i] : (i % 18);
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
            if (isDim) { // fora da mira: véu escuro arredondado, sem texto
                roundedRect(x + 3, y + 3, w - 6, h - 6, 16, {4, 7, 11, 190}, {0, 0, 0, 0}, 0);
            }
            if (!isDim && f) {
                int crossSz = (h >= 300) ? 116 : 72;
                drawSpriteTinted("v16_crosshair", x + (w - crossSz) / 2, y + (h - 84 - crossSz) / 2,
                                 crossSz, crossSz, hex(UiTheme::HEX_VERMELHO_GELO_FFD7DB));
                // C2: anel de progresso de segurar (A) por 1,2 s sobre o alvo.
                drawHoldRing(x + w / 2, y + (h - 84) / 2, (h >= 300) ? 44 : 34, o.sniperHold, C_SPY);
            }
            drawPlayerName(p.name, (w >= 200) ? 46 : 38, isDim ? hex(UiTheme::HEX_AZUL_MEDIO_64748B) : C_TEXT,
                           x + w / 2, y + h - 36, w - 16, 1);
            onHit(x, y, w, h, i);
        }
        return;
    }

    // ---------- Votação SECRETA: cards VERTICAIS, fileira única ----------
    // Geometria do contrato: topY=178, h=302, gap=12, largura por nº de
    // jogadores (5:227 6:187 7:158 8:137 9:120 10:107). Sem pílulas R1–R5:
    // aqui só importa quem já votou / de quem é a vez / quem está na batalha.
    // SIGILO: VOTOU é selo branco neutro com ✓ — nunca entrega a escolha.
    if (o.mode == 1) {
        const int topY = VOTE_GRID_Y, h = VOTE_CARD_H, gap = VOTE_CARD_GAP;
        int w = (SCREEN_W - 2 * MARGIN_X - (n - 1) * gap) / n;
        int startX = (SCREEN_W - (n * w + (n - 1) * gap)) / 2;
        // Nome protagonista (>> avatar): base gigante por nº de jogadores,
        // encolhendo só para caber numa linha — nunca cortado nem sobreposto.
        int nameBase = (n <= 5) ? 56 : (n == 6 ? 50 : (n == 7 ? 46 : (n == 8 ? 42 : (n == 9 ? 38 : 36))));
        for (int i = 0; i < n; i++) {
            const auto& p = g.players[i];
            bool isMarked = gridContains(o.marked, i);
            bool isTurn = (i == o.activeSeat);
            bool voted = (i < int(g.votes.size()) && g.votes[i] >= 0);
            int x = startX + i * (w + gap);
            int y = topY + (isTurn ? -4 : 0); // SUA VEZ sobe (lift)
            Uint8 alpha = (isTurn || voted) ? 255 : 205; // AGUARDANDO apagado

            PlayerBannerSpec banner;
            banner.kind = PlayerBannerKind::Vertical;
            banner.name = p.name;
            banner.avatarIdx = avOf(i);
            banner.alpha = alpha;
            banner.border = isTurn ? C_AMBER : (voted ? C_FOCUS : C_BORDER);
            banner.borderW = (isTurn || voted) ? 3 : 2;
            banner.radius = 18;
            banner.focused = false; // cantoneiras próprias abaixo (perto do card)
            banner.t = o.t;
            banner.shadowAlpha = 125;
            banner.pad = 3;
            banner.showName = false; // nome por cima do efeito, na base
            banner.gradientH = 156;
            // v0.13.0: estado = cor do card inteiro + ícone redondo no canto.
            // VOTOU branco neutro (nunca entrega a escolha), SUA VEZ âmbar
            // pulsante, AGUARDANDO apagado. Sem carimbo de texto.
            banner.state = isTurn ? CardState::YourTurn
                           : voted ? CardState::Voted : CardState::Waiting;
            banner.t = o.t;
            drawPlayerBanner(x, y, w, h, banner);
            if (isTurn) drawTacticalCorners(x - 4, y - 4, w + 8, h + 8, 20, C_AMBER, 3);
            // Na batalha: faixa verde arredondada com espadas acima do nome
            // (cor + ícone, sem palavra) — soma com o estado do voto.
            if (isMarked) {
                int bw = std::min(w - 20, 92);
                roundedRect(x + (w - bw) / 2, y + h - 96, bw, 30, 15,
                            hex(UiTheme::HEX_GREEN_DEEP, alpha), C_GREEN, 2);
                drawSpriteTinted("v16_swords", x + w / 2 - 11, y + h - 92, 22, 22,
                                 hex(UiTheme::HEX_GREEN_ICON, alpha), alpha);
            }

            // Nome gigante metálico na base, uma linha, encolhe sem cortar.
            Color nameCol = C_TEXT; nameCol.a = alpha;
            drawPlayerName(p.name, nameBase, nameCol, x + w / 2, y + h - 38, w - 16, 1);
            onHit(x, y, w, h, i);
        }
        return;
    }

    // ---------- Votação aberta/resultado: cards horizontais (Figma v0.16.0) ----------
    bool secret = false;
    int h = 204;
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

        PlayerBannerSpec banner;
        banner.kind = (cols == 5) ? PlayerBannerKind::Compact : PlayerBannerKind::Horizontal;
        banner.name = p.name;
        banner.avatarIdx = avOf(i);
        banner.alpha = alpha;
        banner.topCol = hex(UiTheme::HEX_ID_FUNDO);
        banner.botCol = hex(UiTheme::HEX_ID_FUNDO_ESCURO);
        banner.border = hex(UiTheme::HEX_ID_BORDA);
        banner.borderW = 2;
        banner.radius = 20;
        banner.focused = (f || isTurn);
        banner.focusAccent = isTurn ? hex(UiTheme::HEX_ID_DOURADO) : hex(UiTheme::HEX_ID_SELECIONANDO);
        banner.t = o.t;
        banner.shadowAlpha = 120;
        banner.pad = 8;
        banner.avatarW = (cols == 3 ? 128 : (cols == 4 ? 104 : 78));
        banner.namePx = (cols == 3 ? 46 : (cols == 4 ? 40 : 34));
        banner.nameY = 50;
        banner.nameColor = hex(HEX_TEXT, alpha);
        banner.state = (curVote == 1) ? CardState::Approved
                       : (curVote == 0) ? CardState::Rejected : CardState::Waiting;
        PlayerBannerInfo info = drawPlayerBanner(x, y, w, h, banner);

        int voteHist[5] = {};
        for (const auto& he : g.history) {
            int mi = he.missionNumber - 1;
            if (mi < 0 || mi >= 5) continue;
            if (gridContains(he.approverIds, i)) voteHist[mi] = 1;
            else if (gridContains(he.rejecterIds, i)) voteHist[mi] = 2;
        }
        drawVoteHistoryDots(info.infoX, y + 96, info.infoW - (isMarked ? 36 : 0), voteHist, alpha);

        if (isMarked) { // na batalha: espadas verdes no canto inferior direito
            fillCircle(x + w - 25, y + h - 58, 16, hex(UiTheme::HEX_GREEN_DEEP, alpha));
            strokeCircle(x + w - 25, y + h - 58, 16, 2, hex(UiTheme::HEX_ID_APROVADO, alpha));
            drawSpriteTinted("v16_swords", x + w - 35, y + h - 68, 20, 20,
                             hex(UiTheme::HEX_GREEN_ICON, alpha), alpha);
        }

        drawGridPills(g, i, isMarked, x, y, w, h);
        onHit(x, y, w, h, i);
    }
}
