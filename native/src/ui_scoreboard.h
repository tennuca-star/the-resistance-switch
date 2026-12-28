// ui_scoreboard.h — Placar/HUD: pílulas R1–R5, lados do placar e rejeições
// Componente compartilhado (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
#pragma once

static inline void drawRoundPillV16(int x, int y, int w, int h, int roundNum, int st, bool compact = false) {
    Color bg = hex(UiTheme::HEX_AZUL_FUNDO_0D1522, 220), bd = hex(UiTheme::HEX_BORDER), tx = C_MUTED;
    const char* ico = nullptr;
    Color icoCol = tx;
    if (st == 1) { bg = hex(UiTheme::HEX_AZUL_ESCURO_0E3A66); bd = C_RES; tx = hex(UiTheme::HEX_AZUL_GELO_BFE3FF); ico = "v16_check"; icoCol = hex(UiTheme::HEX_ACCENT); }
    else if (st == 2) { bg = hex(UiTheme::HEX_VERMELHO_ESCURO_4A121B); bd = C_SPY; tx = hex(UiTheme::HEX_VERMELHO_GELO_FFC2C8); ico = "v16_x"; icoCol = hex(UiTheme::HEX_SPY_TEXT); }
    else if (st == 3) { bg = hex(UiTheme::HEX_AZUL_ESCURO_16283E); bd = C_FOCUS; tx = C_FOCUS; ico = "v16_clock"; icoCol = C_FOCUS; }
    else if (st == 4) { bg = hex(UiTheme::HEX_AZUL_FUNDO_101A28); bd = hex(UiTheme::HEX_AZUL_MEDIO_5B718C); tx = C_TEXT2; ico = "v16_clock"; icoCol = C_MUTED; }
    roundedRect(x, y, w, h, h / 2, bg, bd, st == 3 ? 2 : 1);
    std::string lbl = "R" + std::to_string(roundNum);
    int fontPx = compact ? (w < 42 ? 13 : 15) : 16;
    int icoSz = compact ? (w < 42 ? 12 : 14) : 16;
    if (ico) {
        int tw = textWidth(g_fontUi800, lbl, fontPx);
        int tot = tw + 4 + icoSz;
        int sx = x + (w - tot) / 2;
        drawText(g_fontUi800, lbl, fontPx, tx, sx, y + h / 2 + 1, 0);
        drawSpriteTinted(ico, sx + tw + 3, y + (h - icoSz) / 2, icoSz, icoSz, icoCol);
    } else {
        drawText(g_fontUi800, lbl, fontPx, tx, x + w / 2, y + h / 2 + 1, 1);
    }
}

// Faixa inferior do card com as 5 pílulas ovais R1–R5 (Convocação e Votação).
// states[m]: 0=futura/fora, 1=foi+sucesso, 2=foi+sabotagem, 3=atual na batalha,
// 4=atual fora. barDy/barH/pillDy preservam a geometria de cada tela.
static inline void drawRoundPillsBar(int x, int y, int w, int h, const int states[5],
                                     int barDy, int barH, int pillDy, int padX, int pGap) {
    setColor(hex(UiTheme::HEX_HEADER, 244));
    SDL_Rect bar{x + 3, y + h - barDy, w - 6, barH}; SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect ln{x + 3, y + h - barDy, w - 6, 1}; SDL_RenderFillRect(g_ren, &ln);
    int pw = (w - 2 * padX - 4 * pGap) / 5;
    for (int m = 0; m < 5; m++) {
        drawRoundPillV16(x + padX + m * (pw + pGap), y + h - pillDy, pw, 26, m + 1, states[m], true);
    }
}

// Lados do placar (variações do mesmo objeto): Resistência à esquerda,
// Espiões à direita espelhado. Ícone + nome do time + placar "N / 3".
enum class ScoreSide { Resistance, Spy };

static inline void drawScoreSide(ScoreSide side, int score) {
    bool res = (side == ScoreSide::Resistance);
    Color accent = res ? C_RES : C_SPY;
    int iconX = res ? 48 : W - 48 - 62;
    setColor(accent);
    SDL_Rect line{res ? 0 : W - 348, 107, 348, 3}; SDL_RenderFillRect(g_ren, &line);
    roundedRect(iconX, 24, 62, 62, 14,
                res ? Color{46, 155, 255, 42} : Color{224, 51, 63, 42}, accent, 2);
    drawSpriteTinted(res ? "v16_shield" : "v16_mask", iconX + 10, 34, 42, 42,
                     res ? C_ACCENT : hex(UiTheme::HEX_SPY_TEXT));
    std::string num = std::to_string(score);
    if (res) {
        drawText(g_fontUi800, "RESISTÊNCIA", 16, C_CMD, 126, 36);
        drawText(g_fontDisp800, num, 42, C_TEXT, 126, 72);
        int sw = textWidth(g_fontDisp800, num, 42);
        drawText(g_fontDisp700, " / 3", 24, C_MUTED, 126 + sw + 2, 78);
    } else {
        int textRight = W - 48 - 62 - 16;
        drawText(g_fontUi800, "ESPIÕES", 16, hex(UiTheme::HEX_SPY_TEXT), textRight, 36, 2);
        int swSlash = textWidth(g_fontDisp700, " / 3", 24);
        drawText(g_fontDisp700, " / 3", 24, C_MUTED, textRight, 78, 2);
        drawText(g_fontDisp800, num, 42, C_TEXT, textRight - swSlash - 2, 72, 2);
    }
}

// Rejeições seguidas centradas: "REJEIÇÕES ●●○○○ N de 5" (vermelho se >= 4).
static inline void drawRejectionsRow(int rejections, int cy) {
    std::string cnt = std::to_string(rejections) + " de 5";
    int lblW = textWidth(g_fontUi800, "REJEIÇÕES", 16);
    int cntW = textWidth(g_fontUi800, cnt, 16);
    int dotsW = 4 * 24;
    int groupX = (W - (lblW + 16 + dotsW + 16 + cntW)) / 2;
    bool danger = rejections >= 4;
    drawText(g_fontUi800, "REJEIÇÕES", 16, danger ? hex(UiTheme::HEX_SPY_TEXT) : C_MUTED, groupX, cy, 0);
    int dStartX = groupX + lblW + 22;
    for (int k = 0; k < 5; k++) {
        bool on = k < rejections;
        int dx = dStartX + k * 24;
        fillCircle(dx, cy, 9, on ? hex(UiTheme::HEX_VERMELHO_GELO_FFC2C8) : hex(UiTheme::HEX_AZUL_MEDIO_46586E));
        fillCircle(dx, cy, 7, on ? C_SPY : hex(UiTheme::HEX_AZUL_ESCURO_1B2839));
    }
    drawText(g_fontUi800, cnt, 16, danger ? hex(UiTheme::HEX_SPY_TEXT) : C_TEXT2,
             dStartX + dotsW + 22, cy, 0);
}
