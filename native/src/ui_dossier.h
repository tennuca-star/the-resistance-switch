// ui_dossier.h — Dossiê da partida compartilhado jogo/preview (v0.9.6):
// carta grande deslizando da direita ao apertar (X); rodada por rodada
// (L/R troca) com líder, equipe, quem aprovou/rejeitou COM NOMES, placar
// da votação, resultado e nº de sabotagens — incluindo propostas
// rejeitadas. Tudo por extenso, texto >= 15px, placar da família discreto.
#pragma once
#include "game_core.h"
#include "ui_gfx.h"
#include <string>
#include <vector>

struct DossierData {
    const game::GameState* g = nullptr;
    int page = 0;          // rodada 0..4 em exibição
    double slide = 1.0;    // 0 = fora da tela (direita), 1 = no lugar
    int famResWins = 0, famSpyWins = 0, famGames = 0;
};

static inline std::string dossierNames(const game::GameState& g, const std::vector<int>& ids) {
    if (ids.empty()) return "Ninguém";
    std::string out;
    for (size_t i = 0; i < ids.size(); i++) {
        int id = ids[i];
        std::string nm = (id >= 0 && id < int(g.players.size())) ? g.players[id].name : "?";
        if (i > 0) out += (i + 1 == ids.size()) ? " e " : ", ";
        out += nm;
    }
    return out;
}

static inline void renderDossierV16(const DossierData& d, double t) {
    using namespace UiTheme;
    if (!d.g) return;
    const game::GameState& g = *d.g;
    int page = std::max(0, std::min(4, d.page));

    setColor({4, 7, 11, 224});
    SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);

    // Desliza da direita (só posição — animação permitida).
    double e = std::max(0.0, std::min(1.0, d.slide));
    e = 1.0 - (1.0 - e) * (1.0 - e) * (1.0 - e);
    int mx = MARGIN_X + int((1.0 - e) * (W - MARGIN_X));
    int my = 24, mw = W - 2 * MARGIN_X, mh = 616;
    drawCardShadow(mx + 2, my, mw, mh, 22, 175, 12);
    roundedRectGrad(mx, my, mw, mh, 22, hex(HEX_PANEL, 252), hex(HEX_BG, 252), C_BORDER, 2);

    // Cabeçalho
    drawSpriteTinted("v16_dossier", mx + 26, my + 20, 36, 36, C_ACCENT);
    drawText(g_fontDisp800, "DOSSIÊ DA PARTIDA", 40, C_TEXT, mx + 76, my + 39);
    std::string score = "RESISTÊNCIA " + std::to_string(g.resistanceScore) + "  ×  " +
                        std::to_string(g.spyScore) + " ESPIÕES   ·   REJEIÇÕES " +
                        std::to_string(g.consecutiveRejections) + " de 5";
    drawTextFit(g_fontDisp800, score, 24, C_TEXT, mx + mw / 2 + 90, my + 39, mw - 560, 1, 18);
    // Placar da família, discreto, no canto.
    if (d.famGames > 0) {
        std::string fam = "Família: Resistência " + std::to_string(d.famResWins) + " × " +
                          std::to_string(d.famSpyWins) + " Espiões em " +
                          std::to_string(d.famGames) + (d.famGames == 1 ? " partida" : " partidas");
        drawTextFit(g_fontUi600, fam, 15, C_MUTED, mx + mw - 24, my + 66, 520, 2, 15);
    }
    drawGlyph(mx + mw - 130, my + 37, "X");
    drawText(g_fontUi800, "Fechar", 18, C_TEXT, mx + mw - 88, my + 38);

    setColor(C_BORDER);
    SDL_Rect div{mx + 22, my + 80, mw - 44, 1}; SDL_RenderFillRect(g_ren, &div);

    // Abas das 5 rodadas com resultado (ícone + texto)
    int nPlayers = std::max(5, int(g.players.size()));
    int tabY = my + 94, tabH = 46, tabGap = 12;
    int tabW = (mw - 44 - 4 * tabGap) / 5;
    for (int r = 0; r < 5; r++) {
        const auto& mr = g.missionResults[r];
        bool sel = (r == page);
        bool isCur = (r == g.missionIndex && !mr.completed);
        std::string st = mr.completed ? (mr.outcome == game::Faction::Resistance ? "CUMPRIDA" : "SABOTADA")
                                      : (isCur ? "EM ANDAMENTO" : "PENDENTE");
        const char* ico = mr.completed ? (mr.outcome == game::Faction::Resistance ? "v16_check" : "v16_x")
                                       : "v16_clock";
        Color stCol = mr.completed ? (mr.outcome == game::Faction::Resistance ? hex(HEX_GREEN_TEXT) : hex(HEX_SPY_TEXT))
                                   : (isCur ? C_ACCENT : C_MUTED);
        int tx = mx + 22 + r * (tabW + tabGap);
        if (sel) focusGlow(tx, tabY, tabW, tabH, 12, C_FOCUS, t);
        roundedRect(tx, tabY, tabW, tabH, 12, sel ? hex(HEX_CARD) : hex(HEX_PANEL),
                    sel ? C_FOCUS : C_BORDER, sel ? 3 : 1);
        drawText(g_fontDisp800, "RODADA " + std::to_string(r + 1), 22, C_TEXT, tx + 14, tabY + 24, 0);
        int stPx = fitFontPx(g_fontUi800, st, 15, tabW - 118, 12);
        int stW = textWidth(g_fontUi800, st, stPx);
        drawSpriteTinted(ico, tx + tabW - stW - 36, tabY + 15, 16, 16, stCol);
        drawText(g_fontUi800, st, stPx, stCol, tx + tabW - 14, tabY + 24, 2);
    }

    // Resumo da rodada em exibição
    const auto& mr = g.missionResults[page];
    game::MissionConfig mc; game::missionConfig(nPlayers, page, mc);
    std::string head = "Rodada " + std::to_string(page + 1) + " · equipe de " +
                       std::to_string(mc.teamSize) + " agentes";
    if (mc.failsRequired > 1) head += " · exige 2 sabotagens para fracassar";
    if (mr.completed) {
        head += " · resultado: " + std::string(mr.outcome == game::Faction::Resistance ? "missão cumprida" : "missão sabotada") +
                " · " + std::to_string(mr.sabotageCount) +
                (mr.sabotageCount == 1 ? " sabotagem" : " sabotagens");
    }
    drawTextFit(g_fontUi800, head, 20, C_TEXT2, mx + 26, my + 166, mw - 52, 0, 16);

    // Propostas da rodada (todas, incluindo as rejeitadas)
    std::vector<const game::HistoryEntry*> props;
    for (const auto& he : g.history) if (he.missionNumber == page + 1) props.push_back(&he);

    int listY = my + 192;
    int listH = mh - 192 - 16;
    if (props.empty()) {
        bool isCur = (page == g.missionIndex && !mr.completed);
        std::string ldr = (g.leaderIndex >= 0 && g.leaderIndex < int(g.players.size()))
                              ? g.players[g.leaderIndex].name : "-";
        drawSpriteTinted(isCur ? "v16_swords" : "v16_shield", mx + mw / 2 - 36, listY + 70, 72, 72,
                         isCur ? C_ACCENT : hex(UiTheme::HEX_AZUL_ESCURO_283548));
        drawText(g_fontDisp800, isCur ? "RODADA ATUAL — NENHUMA PROPOSTA AINDA" : "AGUARDANDO ESTA RODADA",
                 30, isCur ? C_TEXT : C_MUTED, mx + mw / 2, listY + 190, 1);
        if (isCur)
            drawTextFit(g_fontUi700, "Líder da vez: " + ldr, 20, hex(HEX_AMBER_TEXT),
                        mx + mw / 2, listY + 228, mw - 120, 1, 18);
    } else {
        int blockH = std::min(108, listH / int(props.size()));
        for (size_t k = 0; k < props.size(); k++) {
            const auto& he = *props[k];
            int by = listY + int(k) * blockH;
            Color bd = he.approved ? C_GREEN : C_SPY;
            roundedRect(mx + 22, by, mw - 44, blockH - 8, 12, hex(HEX_CARD, 235), bd, 2);
            int tx = mx + 42;
            int tw = mw - 44 - 40 - 230; // reserva p/ selo de resultado à direita
            std::string ldr = (he.leaderId >= 0 && he.leaderId < int(g.players.size()))
                                  ? g.players[he.leaderId].name : "-";
            std::string line1 = "Proposta " + std::to_string(k + 1) + " · Líder: " + ldr +
                                " · Equipe: " + dossierNames(g, he.teamIds);
            drawTextFit(g_fontUi800, line1, 20, C_TEXT, tx, by + 24, tw, 0, 15);
            std::string line2 = "Aprovaram (" + std::to_string(he.approverIds.size()) + "): " +
                                dossierNames(g, he.approverIds);
            drawTextFit(g_fontUi700, line2, 18, hex(UiTheme::HEX_VERDE_GELO_B8F5CE), tx, by + 52, tw, 0, 15);
            std::string line3 = "Rejeitaram (" + std::to_string(he.rejecterIds.size()) + "): " +
                                dossierNames(g, he.rejecterIds);
            drawTextFit(g_fontUi700, line3, 18, hex(UiTheme::HEX_VERMELHO_GELO_FFC2C8), tx, by + 80, tw, 0, 15);
            // Selo: placar da votação + resultado (+ sabotagens se resolveu)
            std::string seal = std::string(he.approved ? "APROVADA " : "REJEITADA ") +
                               std::to_string(he.approverIds.size()) + " × " +
                               std::to_string(he.rejecterIds.size());
            int sealW = 210, sealX = mx + mw - 22 - sealW - 16;
            SealSpec sealSpec = sealTone(he.approved ? SealTone::Success : SealTone::Fail, seal,
                                         he.approved ? "v16_check" : "v16_x");
            sealSpec.h = 34; sealSpec.radius = 9; sealSpec.fontPx = 17; sealSpec.minPx = 15;
            sealSpec.iconSz = 18; sealSpec.iconDx = 10;
            sealSpec.centerText = true; sealSpec.centerTextDx = 10; sealSpec.fitSlack = 40;
            if (he.approved) sealSpec.iconFg = hex(HEX_GREEN_ICON); // dossiê usa o verde-ícone
            drawSealBox(sealX, by + 12, sealW, sealSpec);
            if (he.hasMissionOutcome) {
                std::string out = std::string(he.missionOutcome == game::Faction::Resistance
                                                  ? "Missão cumprida" : "Missão sabotada") +
                                  " · " + std::to_string(std::max(0, he.sabotageCount)) +
                                  (he.sabotageCount == 1 ? " sabotagem" : " sabotagens");
                drawTextFit(g_fontUi700, out, 15, C_TEXT2, sealX + sealW / 2, by + 66, sealW + 8, 1, 15);
            }
        }
    }

    drawFooter({{"L/R", "Trocar rodada"}, {"X", "Fechar dossiê"}}, -1, t);
}
