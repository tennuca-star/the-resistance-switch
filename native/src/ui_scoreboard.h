// ui_scoreboard.h — Placar/HUD: pílulas R1–R5, lados do placar e rejeições
// Componente compartilhado (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
#pragma once

// Estados da pílula: 0=futura (só contorno), 1=foi+sucesso, 2=foi+sabotagem,
// 3=atual (HUD: relógio / card do jogador: NA BATALHA verde com ●),
// 4=atual fora da batalha (○ vazado), 5=rodada passada e NÃO foi ("R1 —").
// teamSize>0 (HUD, futura/atual) vira "R3·5"; sabotageCount>0 (HUD, sabotada)
// vira "R2 ✗1" (o ✗ é o ícone v16_x + o número, sem depender de glifo da fonte).
static inline void drawRoundPillV16(int x, int y, int w, int h, int roundNum, int st,
                                    bool compact = false, int teamSize = -1, int sabotageCount = -1) {
    Color bg = hex(UiTheme::HEX_AZUL_FUNDO_0D1522, 220), bd = hex(UiTheme::HEX_BORDER), tx = C_MUTED;
    const char* ico = nullptr;
    Color icoCol = tx;
    int dot = 0; // 1 = ● cheio (na batalha), 2 = ○ vazado (fora)
    if (st == 1) { bg = hex(UiTheme::HEX_AZUL_ESCURO_0E3A66); bd = C_RES; tx = hex(UiTheme::HEX_AZUL_GELO_BFE3FF); ico = "v16_check"; icoCol = hex(UiTheme::HEX_ACCENT); }
    else if (st == 2) { bg = hex(UiTheme::HEX_VERMELHO_ESCURO_4A121B); bd = C_SPY; tx = hex(UiTheme::HEX_VERMELHO_GELO_FFC2C8); ico = "v16_x"; icoCol = hex(UiTheme::HEX_SPY_TEXT); }
    else if (st == 3 && compact) { bg = hex(UiTheme::HEX_GREEN_DEEP); bd = C_GREEN; tx = hex(UiTheme::HEX_GREEN_TEXT); dot = 1; icoCol = hex(UiTheme::HEX_GREEN_ICON); }
    else if (st == 3) { bg = hex(UiTheme::HEX_AZUL_ESCURO_16283E); bd = C_FOCUS; tx = C_FOCUS; ico = "v16_clock"; icoCol = C_FOCUS; }
    else if (st == 4) { bg = hex(UiTheme::HEX_AZUL_FUNDO_101A28); bd = hex(UiTheme::HEX_AZUL_MEDIO_5B718C); tx = C_TEXT2; dot = 2; icoCol = C_TEXT2; }
    else if (st == 5) { bg = hex(UiTheme::HEX_AZUL_FUNDO_0D1522, 160); bd = hex(UiTheme::HEX_AZUL_MEDIO_46586E); tx = C_MUTED; }
    // Futura (0) = só contorno, sem preenchimento que pareça "já aconteceu".
    if (st == 0) bg = hex(UiTheme::HEX_HEADER, 120);
    roundedRect(x, y, w, h, h / 2, bg, bd, (st == 3 || (compact && st == 3)) ? 2 : 1);
    std::string lbl = "R" + std::to_string(roundNum);
    if (st == 5) lbl += " —";
    else if (teamSize > 0 && (st == 0 || st == 3)) lbl += "·" + std::to_string(teamSize);
    std::string tail = (sabotageCount > 0 && st == 2) ? std::to_string(sabotageCount) : "";
    int fontPx = compact ? (w < 42 ? 13 : 15) : 17;
    int icoSz = compact ? (w < 42 ? 12 : 14) : 16;
    if (ico || dot || !tail.empty()) {
        int tw = textWidth(g_fontUi800, lbl, fontPx);
        int tailW = tail.empty() ? 0 : textWidth(g_fontUi800, tail, fontPx) + 2;
        int tot = tw + 4 + icoSz + tailW;
        int sx = x + (w - tot) / 2;
        drawText(g_fontUi800, lbl, fontPx, tx, sx, y + h / 2 + 1, 0);
        int ix = sx + tw + 3;
        if (ico) drawSpriteTinted(ico, ix, y + (h - icoSz) / 2, icoSz, icoSz, icoCol);
        else if (dot == 1) fillCircle(ix + icoSz / 2, y + h / 2, 6, icoCol);
        else if (dot == 2) strokeCircle(ix + icoSz / 2, y + h / 2, 6, 2, icoCol);
        if (!tail.empty())
            drawText(g_fontUi800, tail, fontPx, tx, ix + icoSz + 2, y + h / 2 + 1, 0);
    } else {
        drawText(g_fontUi800, lbl, fontPx, tx, x + w / 2, y + h / 2 + 1, 1);
    }
}

// Faixa inferior do card com as 5 pílulas ovais R1–R5 (Convocação e Votação).
// states[m]: 0=futura, 1=foi+sucesso, 2=foi+sabotagem, 3=atual na batalha,
// 4=atual fora, 5=passada e não foi. Quem ainda passa 0 numa rodada já passada
// (Convocação) é corrigido aqui: zero antes da última rodada ativa = não foi.
// barDy/barH/pillDy preservam a geometria de cada tela.
static inline void drawRoundPillsBar(int x, int y, int w, int h, const int states[5],
                                     int barDy, int barH, int pillDy, int padX, int pGap) {
    setColor(hex(UiTheme::HEX_HEADER, 244));
    SDL_Rect bar{x + 3, y + h - barDy, w - 6, barH}; SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect ln{x + 3, y + h - barDy, w - 6, 1}; SDL_RenderFillRect(g_ren, &ln);
    int pw = (w - 2 * padX - 4 * pGap) / 5;
    int lastActive = -1;
    for (int m = 0; m < 5; m++) if (states[m] != 0) lastActive = m;
    for (int m = 0; m < 5; m++) {
        int st = (states[m] == 0 && m < lastActive) ? 5 : states[m];
        drawRoundPillV16(x + padX + m * (pw + pGap), y + h - pillDy, pw, 26, m + 1, st, true);
    }
}

// Lados do placar (variações do mesmo objeto): Resistência à esquerda,
// Espiões à direita espelhado. Ícone + nome do time + placar "N / 3".
enum class ScoreSide { Resistance, Spy };

static inline void drawScoreSide(ScoreSide side, int score) {
    bool res = (side == ScoreSide::Resistance);
    Color accent = res ? C_RES : C_SPY;
    int iconX = res ? 48 : W - 48 - 62;
    Color lineCol = accent; lineCol.a = 120;
    setColor(lineCol);
    SDL_Rect line{res ? 0 : W - 300, 107, 300, 2}; SDL_RenderFillRect(g_ren, &line);
    Color crestBd = accent; crestBd.a = 170;
    roundedRect(iconX, 24, 62, 62, 14,
                hex(res ? UiTheme::HEX_CREST_RES_BG : UiTheme::HEX_CREST_SPY_BG), crestBd, 2);
    drawSpriteTinted(res ? "v16_shield" : "v16_mask", iconX + 10, 34, 42, 42,
                     res ? C_ACCENT : hex(UiTheme::HEX_SPY_TEXT));
    std::string num = std::to_string(score);
    if (res) {
        drawText(g_fontUi800, "RESISTÊNCIA", 17, C_CMD, 126, 36);
        drawText(g_fontDisp800, num, 42, C_TEXT, 126, 72);
        int sw = textWidth(g_fontDisp800, num, 42);
        drawText(g_fontDisp700, " / 3", 22, C_MUTED, 126 + sw + 2, 78);
    } else {
        int textRight = W - 48 - 62 - 16;
        drawText(g_fontUi800, "ESPIÕES", 17, hex(UiTheme::HEX_SPY_TEXT), textRight, 36, 2);
        int swSlash = textWidth(g_fontDisp700, " / 3", 22);
        drawText(g_fontDisp700, " / 3", 22, C_MUTED, textRight, 78, 2);
        drawText(g_fontDisp800, num, 42, C_TEXT, textRight - swSlash - 2, 72, 2);
    }
}

// Rejeições seguidas centradas: "REJEIÇÕES SEGUIDAS ●●○○○ N de 5".
// A partir de 3 entra o aviso de perigo por extenso (âmbar em 3, vermelho em 4+).
static inline void drawRejectionsRow(int rejections, int cy) {
    std::string cnt = std::to_string(rejections) + "  de  5";
    std::string warn;
    if (rejections >= 5) warn = "·  ESPIÕES  VENCEM";
    else if (rejections == 4) warn = "·  ÚLTIMA  CHANCE!";
    else if (rejections == 3) warn = "·  FALTAM  2  PARA  OS  ESPIÕES";
    bool danger = rejections >= 4;
    bool warnOn = rejections >= 3;
    Color lblCol = danger ? hex(UiTheme::HEX_SPY_TEXT)
                          : (warnOn ? hex(UiTheme::HEX_AMBER_TEXT) : C_MUTED);
    int lblW = textWidth(g_fontUi800, "REJEIÇÕES  SEGUIDAS", 16);
    int cntW = textWidth(g_fontUi800, cnt, 16);
    int warnW = warn.empty() ? 0 : textWidth(g_fontUi800, warn, 16) + 14;
    int dotsW = 4 * 24;
    int groupX = (W - (lblW + 16 + dotsW + 16 + cntW + warnW)) / 2;
    drawText(g_fontUi800, "REJEIÇÕES  SEGUIDAS", 16, lblCol, groupX, cy, 0);
    int dStartX = groupX + lblW + 22;
    for (int k = 0; k < 5; k++) {
        bool on = k < rejections;
        int dx = dStartX + k * 24;
        fillCircle(dx, cy, 9, on ? hex(UiTheme::HEX_VERMELHO_GELO_FFC2C8) : hex(UiTheme::HEX_AZUL_MEDIO_46586E));
        fillCircle(dx, cy, 7, on ? C_SPY : hex(UiTheme::HEX_AZUL_ESCURO_1B2839));
    }
    drawText(g_fontUi800, cnt, 16, danger ? hex(UiTheme::HEX_SPY_TEXT) : C_TEXT2,
             dStartX + dotsW + 22, cy, 0);
    if (!warn.empty())
        drawText(g_fontUi800, warn, 16, lblCol, dStartX + dotsW + 22 + cntW + 14, cy, 0);
}
