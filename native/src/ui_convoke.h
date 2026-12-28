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

    // S1: guia da rodada — quem faz o quê agora, em uma frase.
    int hdrY = 126;
    if (d.leaderIsBot) {
        drawTextFit(g_fontDisp800, d.leaderName + " (ROBÔ) está escolhendo a equipe...", 30,
                    C_TEXT2, MARGIN_X, hdrY, W - 2 * MARGIN_X - 330, 0, 22);
    } else {
        std::string guide = d.leaderName + ", escolha " + std::to_string(d.teamSize) +
                            (d.teamSize == 1 ? " pessoa" : " pessoas") + " para a missão";
        drawTextFit(g_fontDisp800, guide, 32, C_TEXT, MARGIN_X, hdrY, W - 2 * MARGIN_X - 330, 0, 22);
    }

    // Contador à direita (ícone + texto, S6)
    bool ready = (d.selectedCount == d.teamSize);
    std::string cntTxt = std::to_string(d.selectedCount) + " DE " + std::to_string(d.teamSize) + " NA BATALHA";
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
        Uint8 alpha = (f || p.inTeam) ? 255 : 215;

        // Banner do jogador (agrupamento único): casca + foto + nome gigante.
        // Foto colorida, sem tingir pela cor do time/selo — só borda + selo.
        PlayerBannerSpec banner;
        banner.kind = (cols == 5) ? PlayerBannerKind::Compact : PlayerBannerKind::Horizontal;
        banner.name = p.name;
        banner.avatarIdx = p.avatarIdx;
        banner.alpha = alpha;
        banner.topCol = p.inTeam ? hex(HEX_TEAM_TOP) : hex(HEX_CARD_TOP);
        banner.botCol = p.inTeam ? hex(HEX_TEAM_BOT) : hex(HEX_CARD_BOT);
        banner.border = f ? C_FOCUS : (p.inTeam ? C_GREEN : (p.isLeader ? C_AMBER : C_BORDER));
        banner.borderW = (f || p.inTeam || p.isLeader) ? 3 : 1;
        banner.radius = RADIUS_PLAYER_CARD;
        banner.focused = f;
        banner.t = t;
        banner.shadowAlpha = 125;
        banner.pad = (cols == 5) ? 8 : 10;
        banner.avatarW = (cols == 3) ? 148 : (cols == 4 ? 106 : 84);
        banner.avatarH = h - 54;
        banner.namePx = (cols == 3) ? 52 : (cols == 4 ? 42 : 36);
        banner.nameY = (p.isLeader || p.isNextLeader) ? 74 : 56;
        banner.nameColor = hex(HEX_TEXT, alpha);
        PlayerBannerInfo info = drawPlayerBanner(x, y, w, h, banner);
        int ix = info.infoX, iw = info.infoW;

        if (p.isLeader || p.isNextLeader) {
            SealSpec chip = sealTone(p.isLeader ? SealTone::Leader : SealTone::NextLeader,
                                     p.isLeader ? "LÍDER" : "PRÓXIMO LÍDER", "v16_crown");
            chip.h = 28; chip.fontPx = FONT_CONV_CHIP;
            chip.iconDx = 6; chip.textDx = 26; chip.widthPad = 32; chip.fitSlack = 30;
            drawSealFit(ix, y + 12, iw, chip);
        }

        // Selo NA BATALHA verde com ícone + texto (visível em 5–10).
        if (p.inTeam) {
            SealSpec seal = sealTone(SealTone::Battle, "NA BATALHA", "v16_swords");
            seal.h = 32; seal.fontPx = FONT_CONV_BATTLE;
            seal.iconSz = 17; seal.iconDy = 8; seal.textDx = 30;
            seal.widthPad = 34; seal.fitSlack = 30;
            drawSealFit(ix, y + h - 88, iw, seal);
        }

        // Faixa inferior com as 5 pílulas ovais R1–R5 (mantidas, legíveis).
        drawRoundPillsBar(x, y, w, h, p.roundHist, 42, 39, 34, 10, (cols == 5) ? 4 : 6);

        onHit(x, y, w, h, i);
    }

    if (ready) {
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar equipe"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 2, t);
    } else {
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar / Remover"}, {"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
    }
}
