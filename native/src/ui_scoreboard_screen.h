// ui_scoreboard_screen.h — Placar/HUD da partida (drawScoreBar)
// Componente único do placar: RESISTÊNCIA x ESPIÕES, pílulas R1–R5 e rejeições.
// As peças (lados, pílulas, rejeições) moram em ui_scoreboard.h; aqui só a
// montagem com os dados da partida. Incluído pelo main.cpp.
#pragma once

static void drawScoreBar(double t = 0.0) {
    // HUD v1.6: y=0..110, fundo OLED escuro, borda inferior 1px
    setColor(hex(UiTheme::HEX_HEADER, 245));
    SDL_Rect topBg{0, 0, W, 110};
    SDL_RenderFillRect(g_ren, &topBg);
    setColor(C_BORDER);
    SDL_Rect botBorder{0, 109, W, 1};
    SDL_RenderFillRect(g_ren, &botBorder);

    drawScoreSide(ScoreSide::Resistance, g_game.resistanceScore);
    drawScoreSide(ScoreSide::Spy, g_game.spyScore);

    // Centro: RODADA N · EQUIPE DE M + 5 pílulas ovais R1..R5 (72x32, atual
    // pulsa; futura/atual mostram o tamanho da equipe "R3·5", sabotada mostra
    // quantas sabotagens "R2 ✗1") + REJEIÇÕES SEGUIDAS.
    int roundNum = std::min(5, g_game.missionIndex + 1);
    int nPlayers = std::max(5, int(g_game.players.size()));
    game::MissionConfig curMc{};
    bool hasMc = game::missionConfig(nPlayers, std::min(4, g_game.missionIndex), curMc);
    std::string rLbl = "RODADA " + std::to_string(roundNum);
    if (hasMc && curMc.teamSize > 0)
        rLbl += " · EQUIPE DE " + std::to_string(curMc.teamSize);
    drawText(g_fontUi800, rLbl, 18, C_TEXT2, W / 2, 20, 1);

    const int pw = 72, ph = 32, pgap = 10;
    int px0 = centeredRowStartX(5, pw, pgap);
    for (int i = 0; i < 5; i++) {
        auto& r = g_game.missionResults[i];
        bool cur = (i == g_game.missionIndex && g_game.phase != game::Phase::GameOver);
        int st = 0;
        if (r.completed) st = (r.outcome == game::Faction::Resistance) ? 1 : 2;
        else if (cur) st = 3;
        game::MissionConfig mc{};
        int teamSize = game::missionConfig(nPlayers, i, mc) ? mc.teamSize : -1;
        int sab = r.completed ? r.sabotageCount : -1;
        int extra = cur ? int(round(2.5 * (0.5 + 0.5 * sin(t * 3.9)))) : 0;
        drawRoundPillV16(px0 + i * (pw + pgap) - extra, 36 - extra / 2, pw + extra * 2, ph + extra,
                         i + 1, st, false, teamSize, sab);
    }

    drawRejectionsRow(g_game.consecutiveRejections, 90);
}
