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
    int voteHist[5] = {};  // 0=sem voto/futuro, 1=aprovou, 2=rejeitou (Figma HISTÓRICO DE VOTAÇÃO)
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

    // v0.13.0 dieta de texto: coroa + nome do líder + quantos faltam.
    int hdrY = 126;
    drawSpriteTinted("v16_crown", MARGIN_X, hdrY - 20, 40, 40, hex(HEX_ID_DOURADO));
    std::string guide = d.leaderName + (d.leaderIsBot ? " (robô)" : "") +
                        "  ·  escolha " + std::to_string(d.teamSize);
    drawTextFit(g_fontDisp800, guide, 36, C_TEXT, MARGIN_X + 52, hdrY,
                W - 2 * MARGIN_X - 382, 0, 22);

    // Contador à direita (ícone + texto, S6)
    bool ready = (d.selectedCount == d.teamSize);
    std::string cntTxt = std::to_string(d.selectedCount) + " / " + std::to_string(d.teamSize);
    SealSpec cntSeal = sealTone(ready ? SealTone::CounterOk : SealTone::CounterWait, cntTxt, "v16_swords");
    cntSeal.h = 38; cntSeal.radius = 19; cntSeal.fontPx = FONT_CONV_COUNT;
    cntSeal.iconSz = 18; cntSeal.iconDx = 13; cntSeal.textDx = 39;
    cntSeal.widthPad = 54; cntSeal.fitSlack = 54; cntSeal.textDy = 19;
    int cntW = measureSealFit(cntSeal);
    int cntX = W - MARGIN_X - cntW;
    drawSealFit(cntX, hdrY - 19, cntW, cntSeal);

    if (d.timerSec > 0) {
        int mm = d.timerSec / 60, ss = d.timerSec % 60;
        char tbuf[16]; snprintf(tbuf, sizeof(tbuf), "%02d:%02d", mm, ss);
        std::string tStr = std::string(tbuf) + (d.timerPaused ? " PAUSADO" : "");
        int tw = textWidth(g_fontUi800, tStr, FONT_CONV_COUNT) + 48;
        int tx = cntX - 12 - tw;
        bool low = (d.timerSec <= 15);
        SealSpec tSeal = sealTone(low ? SealTone::TimerLow : SealTone::Timer, tStr, "v16_clock");
        tSeal.h = 38; tSeal.radius = 19; tSeal.fontPx = FONT_CONV_COUNT;
        tSeal.iconSz = 18; tSeal.iconDx = 12; tSeal.textDx = 38;
        tSeal.widthPad = 48; tSeal.fitSlack = 48; tSeal.textDy = 19;
        drawSealFit(tx, hdrY - 19, tw, tSeal);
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
    PlayerGridLayout grid = horizontalPlayerGrid(n, topY, h);
    int cols = grid.cols;
    int w = grid.cardW;

    for (int i = 0; i < n; i++) {
        const auto& p = d.players[i];
        bool f = (d.focus == i);
        UiRect cell = grid.cell(i, f ? -5 : 0);
        int x = cell.x, y = cell.y;
        Uint8 alpha = (f || p.inTeam) ? 255 : 225;

        // Componente-mestre Figma card_horizontal (docs/FIGMA_ORGANIZADO.md):
        // foto em altura cheia à esquerda (recorte do card), cápsulas R1..R5 +
        // HISTÓRICO DE VOTAÇÃO (anéis vazados) no topo direito e NOME GIGANTE
        // metálico na base!
        PlayerBannerSpec banner;
        banner.kind = (cols == 5) ? PlayerBannerKind::Compact : PlayerBannerKind::Horizontal;
        banner.name = p.name;
        banner.avatarIdx = p.avatarIdx;
        banner.alpha = alpha;
        banner.topCol = hex(HEX_ID_FUNDO);
        banner.botCol = hex(HEX_ID_FUNDO_ESCURO);
        banner.border = hex(HEX_ID_BORDA);
        banner.borderW = 2;
        banner.radius = 22;
        banner.focused = f;
        banner.focusAccent = hex(HEX_ID_SELECIONANDO);
        banner.t = t;
        banner.shadowAlpha = 125;
        banner.pad = 4;
        banner.avatarW = (cols == 3) ? 148 : (cols == 4 ? 112 : 84);
        banner.avatarH = 0; // altura cheia (recorte pertence ao card)
        banner.infoGap = (cols == 5) ? 6 : 10;
        banner.infoRightPad = (cols == 5) ? 8 : 12;
        banner.namePx = (cols == 3) ? 74 : (cols == 4 ? 58 : 44);
        banner.nameY = h - 48;
        banner.nameColor = hex(HEX_TEXT, alpha);
        banner.showRoundResults = true;
        banner.showVoteHistory = true;
        for (int m = 0; m < 5; m++) {
            banner.roundHist[m] = p.roundHist[m];
            banner.voteHist[m] = p.voteHist[m];
        }
        banner.state = p.inTeam ? CardState::Battle
                       : p.isLeader ? CardState::Leader
                       : p.isNextLeader ? CardState::NextLeader : CardState::None;
        banner.extraLeaderCrown = (p.inTeam && p.isLeader);
        drawPlayerBanner(x, y, w, h, banner);

        onHit(x, y, w, h, i);
    }

    if (ready) {
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar equipe"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 2, t);
    } else {
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar / Remover"}, {"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
    }
}
