// ui_scoreboard_screen.h — Placar/HUD da partida (drawScoreBar — Figma v0.18.0)
// Fundo sólido #060B11 com linha #313842 (igual cabecalho.png), lados de placar
// Azul Resistência × Vermelho Espiões, 5 pílulas grandes R1–R5 (com selo 2x na
// M4 para 7–10 jogadores) e trilha numerada de rejeições seguidas.
#pragma once

static void drawScoreBar(double t = 0.0) {
    setColor(hex(0x060B11));
    SDL_Rect topBg{0, 0, W, 112};
    SDL_RenderFillRect(g_ren, &topBg);
    setColor(hex(0x313842));
    SDL_Rect botBorder{0, 110, W, 2};
    SDL_RenderFillRect(g_ren, &botBorder);

    drawScoreSide(ScoreSide::Resistance, g_game.resistanceScore, t);
    drawScoreSide(ScoreSide::Spy, g_game.spyScore, t);

    int nPlayers = std::max(5, int(g_game.players.size()));
    const int pw = 94, ph = 42, pgap = 10;
    int px0 = centeredRowStartX(5, pw, pgap);
    for (int i = 0; i < 5; i++) {
        auto& r = g_game.missionResults[i];
        bool cur = (i == g_game.missionIndex && g_game.phase != game::Phase::GameOver);
        int st = 0;
        if (r.completed) st = (r.outcome == game::Faction::Resistance) ? 1 : 2;
        else if (cur) st = 3;
        game::MissionConfig mc{};
        bool hasMc = game::missionConfig(nPlayers, i, mc);
        int teamSize = hasMc ? mc.teamSize : -1;
        bool twoFails = hasMc && mc.failsRequired > 1;
        int sab = r.completed ? r.sabotageCount : -1;
        int extra = cur ? int(std::round(2.5 * (0.5 + 0.5 * std::sin(t * 4.2)))) : 0;
        drawRoundPillV16(px0 + i * (pw + pgap) - extra, 16 - extra / 2, pw + extra * 2, ph + extra,
                         i + 1, st, false, teamSize, sab, twoFails);
    }

    drawRejectionsRow(g_game.consecutiveRejections, 86, t);
}
