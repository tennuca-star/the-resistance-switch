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
                     blue ? hex(UiTheme::HEX_ROLE_BLUE_TOP, 245) : hex(UiTheme::HEX_ROLE_RED_TOP, 245),
                     blue ? C_RES : C_SPY,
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
    int cols = (n <= 6) ? 3 : ((n <= 8) ? 4 : 5);
    int gapX = 14, gapY = 14;
    int cw = (1184 - (cols - 1) * gapX) / cols;
    int ch = 156;
    int gridY = 314;
    for (int i = 0; i < n; i++) {
        int r = i / cols, col = i % cols;
        int rowCount = (r == 0) ? std::min(cols, n) : (n - cols);
        int rowW = rowCount * cw + std::max(0, rowCount - 1) * gapX;
        int startX = (W - rowW) / 2;
        int x = startX + col * (cw + gapX), y = gridY + r * (ch + gapY);
        auto& p = g_game.players[i];
        auto meta = roleMeta(p.role);
        bool spy = (p.faction == Faction::Spy);
        Color rc = spy ? C_SPY : C_RES;
        int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 10);

        roundedRectGrad(x, y, cw, ch, 16, hex(UiTheme::HEX_CARD_TOP),
                        hex(UiTheme::HEX_CARD_BOT), rc, 2);
        int avW = (n <= 6) ? 104 : ((n <= 8) ? 84 : 68);
        drawAgentAvatarV16(x + 10, y + 10, avW, ch - 20, p.name, i + 1, 255, false, avIdx);

        int tx = x + avW + 20;
        int tw = cw - avW - 28;
        // Chip de facção
        int chipW = std::min(tw, 150);
        roundedRect(tx, y + 12, chipW, 28, 6,
                    spy ? hex(UiTheme::HEX_SPY_CHIP_BG) : hex(UiTheme::HEX_RES_CHIP_BG), rc, 1);
        drawSpriteTinted(spy ? "v16_mask" : "v16_shield", tx + 8, y + 18, 16, 16,
                         spy ? hex(UiTheme::HEX_SPY_TEXT) : C_CMD);
        drawTextFit(g_fontUi800, spy ? "TIME VERMELHO" : "TIME AZUL", 14,
                    spy ? hex(UiTheme::HEX_SPY_TEXT) : C_CMD, tx + chipW / 2 + 10, y + 27, chipW - 34, 1, 12);

        int nameSz = (n <= 6) ? 46 : ((n <= 8) ? 40 : 34);
        drawPlayerName(p.name, nameSz, C_TEXT, tx, y + 82, tw, 0);
        drawTextFit(g_fontUi800, meta.name, 18,
                    spy ? hex(UiTheme::HEX_SPY_SOFT) : hex(UiTheme::HEX_BLUE_SOFT), tx, y + 126, tw, 0, 15);
    }

    drawFooter({{"A", "Revanche"}, {"X", "Dossiê"}, {"B", "Voltar ao menu"}}, 0, t);
    return;
}
