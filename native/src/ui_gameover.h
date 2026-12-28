// ui_gameover.h — Fim de jogo: vencedor, papéis e troféus
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawGameOverPhase(double t) {
    using namespace game;
    bool blue = g_game.winner == Faction::Resistance;
    const char* why = "";
    switch (g_game.winReason) {
        case WinReason::FiveRejections: why = "Cinco equipes rejeitadas seguidas (DEFCON 5)."; break;
        case WinReason::ThreeSabotagedMissions: why = "Três operações sabotadas pelos espiões."; break;
        case WinReason::ThreeSuccessfulMissions: why = "Três operações cumpridas com sucesso."; break;
        case WinReason::CommanderAssassinated: why = "O Assassino acertou o Comandante!"; break;
        case WinReason::AssassinationMissed: why = "O Assassino errou o tiro final!"; break;
        default: break;
    }
    // Cabeçalho aberto de vitória (sem faixa pesada!)
    drawImpactBanner(W / 2, 114, 1208, 68,
                     blue ? BannerTone::Resistance : BannerTone::Fail,
                     blue ? "A RESISTÊNCIA VENCEU!" : "OS ESPIÕES VENCERAM!", why);

    // 3 Cards de Destaques da Partida com v16_trophy
    int n = int(g_game.players.size());
    std::vector<int> convCount(n, 0), rejCount(n, 0), appCount(n, 0);
    for (const auto& h : g_game.history) {
        for (int id : h.teamIds) if (id >= 0 && id < n) convCount[id]++;
        for (int id : h.rejecterIds) if (id >= 0 && id < n) rejCount[id]++;
        for (int id : h.approverIds) if (id >= 0 && id < n) appCount[id]++;
    }
    int bestConv = 0, bestRej = 0, bestApp = 0;
    for (int i = 1; i < n; i++) {
        if (convCount[i] > convCount[bestConv]) bestConv = i;
        if (rejCount[i] > rejCount[bestRej]) bestRej = i;
        if (appCount[i] > appCount[bestApp]) bestApp = i;
    }
    struct Trophy { const char* title; int pid; std::string stat; Color col; };
    Trophy tr[3] = {
        {"MAIS CONVOCADO", bestConv, std::to_string(convCount[bestConv]) + " missões", C_ACCENT},
        {"MAIS DESCONFIADO", bestRej, std::to_string(rejCount[bestRej]) + " rejeições", hex(UiTheme::HEX_SPY_TEXT)},
        {"MAIS CONFIANTE", bestApp, std::to_string(appCount[bestApp]) + " aprovações", hex(UiTheme::HEX_GREEN_ICON)},
    };
    const int tGap = 18, tW = (1184 - 2 * tGap) / 3, tH = 104, tY = 196;
    for (int k = 0; k < 3; k++) {
        int tx = 48 + k * (tW + tGap);
        const auto& tp = g_game.players[tr[k].pid];
        int avIdx = (tp.familyId >= 0 && tp.familyId < 18) ? g_customAvatar[tp.familyId] : (tr[k].pid % 10);
        roundedRectGrad(tx, tY, tW, tH, 16, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), C_BORDER, 2);
        drawAgentAvatarV16(tx + 12, tY + 12, 68, 68, tp.name, 0, 255, false, avIdx, {0, 0, 0, 0});
        drawSpriteTinted("v16_trophy", tx + tW - 44, tY + 14, 28, 28, tr[k].col);
        drawText(g_fontUi800, tr[k].title, 15, tr[k].col, tx + 92, tY + 24);
        drawPlayerName(tp.name, 38, C_TEXT, tx + 92, tY + 56, tW - 150, 0);
        drawText(g_fontUi700, tr[k].stat, 16, C_TEXT2, tx + 92, tY + 86);
    }

    // Revelação de todos os papéis em cards horizontais v1.6 limpos (foco total no NOME!)
    int ch = 156;
    PlayerGridLayout grid = horizontalPlayerGrid(n, 314, ch, 14, 14);
    int cw = grid.cardW;
    for (int i = 0; i < n; i++) {
        UiRect cell = grid.cell(i);
        int x = cell.x, y = cell.y;
        auto& p = g_game.players[i];
        auto meta = roleMeta(p.role);
        bool spy = (p.faction == Faction::Spy);
        Color rc = spy ? C_SPY : C_RES;
        int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 10);

        // Banner do jogador (agrupamento único), sem sombra nesta tela
        PlayerBannerSpec banner;
        banner.kind = (n > 8) ? PlayerBannerKind::Compact : PlayerBannerKind::Horizontal;
        banner.name = p.name;
        banner.avatarIdx = avIdx;
        banner.seatNum = i + 1;
        banner.border = rc;
        banner.borderW = 2;
        banner.radius = 16;
        banner.shadowAlpha = 0;
        banner.pad = 10;
        banner.avatarW = (n <= 6) ? 104 : ((n <= 8) ? 84 : 68);
        banner.avatarH = ch - 20;
        banner.infoGap = 10;
        banner.infoRightPad = 8;
        banner.namePx = (n <= 6) ? 46 : ((n <= 8) ? 40 : 34);
        banner.nameY = 82;
        PlayerBannerInfo info = drawPlayerBanner(x, y, cw, ch, banner);
        int tx = info.infoX, tw = info.infoW;

        // Chip de facção (selo compartilhado)
        SealSpec chip = sealTone(spy ? SealTone::FactionSpy : SealTone::FactionRes,
                                 spy ? "TIME VERMELHO" : "TIME AZUL",
                                 spy ? "v16_mask" : "v16_shield");
        chip.h = 28; chip.fontPx = 14; chip.centerText = true;
        chip.centerTextDx = 10; chip.fitSlack = 34;
        drawSealBox(tx, y + 12, std::min(tw, 150), chip);
        drawTextFit(g_fontUi800, meta.name, 18,
                    spy ? hex(UiTheme::HEX_SPY_SOFT) : hex(UiTheme::HEX_BLUE_SOFT), tx, y + 126, tw, 0, 15);
    }

    drawFooter({{"A", "Revanche"}, {"X", "Dossiê"}, {"B", "Voltar ao menu"}}, 0, t);
    return;
}
