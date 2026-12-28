// ui_scoreboard_screen.h — Placar/HUD da partida (drawScoreBar)
// Componente único do placar: RESISTÊNCIA x ESPIÕES, pílulas R1–R5 e rejeições.
// Mudar o placar aqui muda em todas as telas da partida. Incluído pelo main.cpp.
#pragma once

static void drawScoreBar(double t = 0.0) {
    // HUD v1.6: y=0..110, fundo OLED escuro, borda inferior 1px
    setColor(hex(UiTheme::HEX_HEADER, 245));
    SDL_Rect topBg{0, 0, W, 110};
    SDL_RenderFillRect(g_ren, &topBg);
    setColor(C_BORDER);
    SDL_Rect botBorder{0, 109, W, 1};
    SDL_RenderFillRect(g_ren, &botBorder);

    // Esquerda: RESISTÊNCIA (sem retângulo translúcido atravessando o texto)
    setColor(C_RES);
    SDL_Rect leftLine{0, 107, 348, 3}; SDL_RenderFillRect(g_ren, &leftLine);
    roundedRect(48, 24, 62, 62, 14, {46, 155, 255, 42}, C_RES, 2);
    drawSpriteTinted("v16_shield", 58, 34, 42, 42, C_ACCENT);
    drawText(g_fontUi800, "RESISTÊNCIA", 16, C_CMD, 126, 36);
    drawText(g_fontDisp800, std::to_string(g_game.resistanceScore), 42, C_TEXT, 126, 72);
    int swBlue = textWidth(g_fontDisp800, std::to_string(g_game.resistanceScore), 42);
    drawText(g_fontDisp700, " / 3", 24, C_MUTED, 126 + swBlue + 2, 78);

    // Direita: ESPIÕES
    setColor(C_SPY);
    SDL_Rect rightLine{W - 348, 107, 348, 3}; SDL_RenderFillRect(g_ren, &rightLine);
    roundedRect(W - 48 - 62, 24, 62, 62, 14, {224, 51, 63, 42}, C_SPY, 2);
    drawSpriteTinted("v16_mask", W - 48 - 52, 34, 42, 42, hex(UiTheme::HEX_SPY_TEXT));
    int spyTextRight = W - 48 - 62 - 16;
    drawText(g_fontUi800, "ESPIÕES", 16, hex(UiTheme::HEX_SPY_TEXT), spyTextRight, 36, 2);
    int swSlash = textWidth(g_fontDisp700, " / 3", 24);
    drawText(g_fontDisp700, " / 3", 24, C_MUTED, spyTextRight, 78, 2);
    drawText(g_fontDisp800, std::to_string(g_game.spyScore), 42, C_TEXT, spyTextRight - swSlash - 2, 72, 2);

    // Centro: RODADA N + 5 pílulas ovais R1..R5 (68x30) + REJEIÇÕES centralizadas
    int roundNum = std::min(5, g_game.missionIndex + 1);
    std::string rLbl = "RODADA " + std::to_string(roundNum);
    drawText(g_fontUi800, rLbl, 18, C_TEXT2, W / 2, 20, 1);

    const int pw = 68, ph = 30, pgap = 12;
    int totalPw = 5 * pw + 4 * pgap;
    int px0 = (W - totalPw) / 2;
    for (int i = 0; i < 5; i++) {
        auto& r = g_game.missionResults[i];
        bool cur = (i == g_game.missionIndex && g_game.phase != game::Phase::GameOver);
        int st = 0;
        if (r.completed) st = (r.outcome == game::Faction::Resistance) ? 1 : 2;
        else if (cur) st = 3;
        int extra = cur ? int(round(2.5 * (0.5 + 0.5 * sin(t * 3.9)))) : 0;
        drawRoundPillV16(px0 + i * (pw + pgap) - extra, 36 - extra / 2, pw + extra * 2, ph + extra, i + 1, st, false);
    }

    // L3: REJEIÇÕES com bolinhas maiores + "1 de 5" por extenso
    std::string rejCnt = std::to_string(g_game.consecutiveRejections) + " de 5";
    int lblW = textWidth(g_fontUi800, "REJEIÇÕES", 16);
    int cntW = textWidth(g_fontUi800, rejCnt, 16);
    int dotsW = 4 * 24;
    int groupX = (W - (lblW + 16 + dotsW + 16 + cntW)) / 2;
    bool danger = g_game.consecutiveRejections >= 4;
    drawText(g_fontUi800, "REJEIÇÕES", 16, danger ? hex(UiTheme::HEX_SPY_TEXT) : C_MUTED, groupX, 90, 0);
    int dStartX = groupX + lblW + 22;
    for (int k = 0; k < 5; k++) {
        bool on = k < g_game.consecutiveRejections;
        int dx = dStartX + k * 24;
        fillCircle(dx, 90, 9, on ? hex(UiTheme::HEX_VERMELHO_GELO_FFC2C8) : hex(UiTheme::HEX_AZUL_MEDIO_46586E));
        fillCircle(dx, 90, 7, on ? C_SPY : hex(UiTheme::HEX_AZUL_ESCURO_1B2839));
    }
    drawText(g_fontUi800, rejCnt, 16, danger ? hex(UiTheme::HEX_SPY_TEXT) : C_TEXT2,
             dStartX + dotsW + 22, 90, 0);
}