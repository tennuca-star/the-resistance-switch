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
    // v0.13.0: sem frase embaixo do placar — as pílulas R1–R5 (maiores)
    // já dizem rodada, tamanho da equipe e resultado. (roundNum/hasMc
    // seguem calculados p/ compatibilidade de leitura do código.)
    (void)roundNum; (void)hasMc; (void)curMc;
    const int pw = 80, ph = 38, pgap = 10;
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
        drawRoundPillV16(px0 + i * (pw + pgap) - extra, 18 - extra / 2, pw + extra * 2, ph + extra,
                         i + 1, st, false, teamSize, sab);
    }

    drawRejectionsRow(g_game.consecutiveRejections, 84);
}
