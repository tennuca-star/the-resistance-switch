// ui_scoreboard.h — Placar/HUD: pílulas R1–R5 e placar da rodada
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

// HUD superior compacto v1.6 (Placar Azul x Vermelho + pílulas ovais R1..R5 + Rejeições)
static inline void drawHudV16(int resScore, int spyScore, const int roundStates[5], int rejections) {
    setColor({8, 12, 19, 240});
    SDL_Rect bar{0, 0, W, 86}; SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect ln{0, 85, W, 1}; SDL_RenderFillRect(g_ren, &ln);

    // Placar à esquerda
    roundedRect(48, 22, 134, 42, 10, hex(UiTheme::HEX_RES_CHIP_BG), C_RES, 1);
    drawText(g_fontUi800, "AZUL", 15, C_CMD, 64, 44, 0);
    drawText(g_fontDisp800, std::to_string(resScore), 30, C_TEXT, 158, 44, 2);

    drawText(g_fontDisp800, "×", 24, C_MUTED, 196, 44, 1);

    roundedRect(210, 22, 144, 42, 10, hex(UiTheme::HEX_SPY_CHIP_BG), C_SPY, 1);
    drawText(g_fontUi800, "ESPIÕES", 15, hex(UiTheme::HEX_SPY_TEXT), 226, 44, 0);
    drawText(g_fontDisp800, std::to_string(spyScore), 30, C_TEXT, 338, 44, 2);

    // Pílulas ovais R1..R5 no centro
    int pw = 66, ph = 30, pgap = 10;
    int totW = 5 * pw + 4 * pgap;
    int px0 = (W - totW) / 2;
    for (int i = 0; i < 5; i++) {
        drawRoundPillV16(px0 + i * (pw + pgap), 28, pw, ph, i + 1, roundStates[i], false);
    }

    // Rejeições à direita (L3: bolinhas maiores + "1 de 5")
    int rx = W - 48 - 252;
    roundedRect(rx, 20, 252, 46, 10, hex(UiTheme::HEX_AZUL_FUNDO_131D2D), rejections >= 4 ? C_AMBER : C_BORDER, 1);
    drawText(g_fontUi800, "REJEIÇÕES", 15, rejections >= 4 ? hex(UiTheme::HEX_AMBER_TEXT) : C_MUTED, rx + 14, 44, 0);
    for (int i = 0; i < 5; i++) {
        Color dc = (i < rejections) ? (rejections >= 4 ? C_SPY : C_AMBER) : hex(UiTheme::HEX_BORDER);
        fillCircle(rx + 118 + i * 18, 43, 7, dc);
    }
    drawText(g_fontUi800, std::to_string(rejections) + " de 5", 15, C_TEXT2, rx + 238, 44, 2);
}
