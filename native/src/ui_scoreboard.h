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
    setColor(hex(UiTheme::HEX_ID_FUNDO_ESCURO, 236));
    SDL_Rect bar{x + 4, y + h - barDy, w - 8, barH - 2}; SDL_RenderFillRect(g_ren, &bar);
    setColor(hex(UiTheme::HEX_ID_BORDA, 120));
    SDL_Rect ln{x + 8, y + h - barDy, w - 16, 1}; SDL_RenderFillRect(g_ren, &ln);
    int pw = (w - 2 * padX - 4 * pGap) / 5;
    int lastActive = -1;
    for (int m = 0; m < 5; m++) if (states[m] != 0) lastActive = m;
    for (int m = 0; m < 5; m++) {
        int st = (states[m] == 0 && m < lastActive) ? 5 : states[m];
        drawRoundPillV16(x + padX + m * (pw + pGap), y + h - pillDy, pw, 26, m + 1, st, true);
    }
}

// Identidade visual Figma v0.16.0: "HISTÓRICO DE VOTAÇÃO" com 5 bolinhas
// numeradas (1..5): verde (#2FBF71) = aprovou, vermelho (#FF2E31) = rejeitou,
// cinza escuro = sem voto / rodada futura.
static inline void drawVoteHistoryDots(int x, int y, int maxW, const int voteHist[5],
                                       Uint8 alpha = 255) {
    if (maxW < 96) return;
    const char* lbl = (maxW >= 164) ? "HISTÓRICO DE VOTAÇÃO" : "VOTOS";
    drawTextFit(g_fontUi800, lbl, 13, hex(UiTheme::HEX_TEXT2, alpha), x, y, maxW, 0, 11);
    int r = (maxW >= 156) ? 12 : 10;
    int step = std::min(r * 2 + 8, (maxW - r * 2) / 4);
    if (step < r * 2 + 2) { r = std::max(8, (maxW - 8) / 10); step = r * 2 + 2; }
    int cy = y + 24;
    for (int m = 0; m < 5; m++) {
        int cx = x + r + m * step;
        int v = voteHist[m]; // 0=neutro, 1=aprovou, 2=rejeitou
        Color fill = (v == 1) ? hex(UiTheme::HEX_ID_APROVADO, alpha)
                   : (v == 2) ? hex(UiTheme::HEX_ID_ALVO, alpha)
                              : hex(UiTheme::HEX_ID_CAPSULA_BOT, alpha);
        Color ring = (v == 1) ? hex(UiTheme::HEX_ID_APROVADO, alpha)
                   : (v == 2) ? hex(UiTheme::HEX_ID_ALVO, alpha)
                              : hex(UiTheme::HEX_ID_BORDA, Uint8((165 * int(alpha)) / 255));
        Color txt  = (v > 0) ? hex(UiTheme::HEX_ID_FUNDO_ESCURO, alpha)
                             : hex(UiTheme::HEX_TEXT2, Uint8((190 * int(alpha)) / 255));
        fillCircle(cx, cy, r, fill);
        strokeCircle(cx, cy, r, 2, ring);
        drawText(g_fontUi800, std::to_string(m + 1), r >= 12 ? 14 : 12, txt, cx, cy + 1, 1);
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
    // v0.13.0: brasão + número gigante; nome do time saiu (ícone diz).
    // Três pontinhos embaixo = faltam p/ vencer (cheio = já tem).
    if (res) {
        drawText(g_fontDisp800, num, 56, C_TEXT, 126, 56);
        int sw = textWidth(g_fontDisp800, num, 56);
        drawText(g_fontDisp700, " / 3", 24, C_MUTED, 126 + sw + 4, 66);
        for (int k = 0; k < 3; k++)
            fillCircle(134 + k * 22, 92, 7, k < score ? C_RES : hex(UiTheme::HEX_AZUL_MEDIO_46586E));
    } else {
        int textRight = W - 48 - 62 - 16;
        int swSlash = textWidth(g_fontDisp700, " / 3", 24);
        drawText(g_fontDisp700, " / 3", 24, C_MUTED, textRight, 66, 2);
        drawText(g_fontDisp800, num, 56, C_TEXT, textRight - swSlash - 4, 56, 2);
        for (int k = 0; k < 3; k++)
            fillCircle(textRight - 8 - k * 22, 92, 7, k < score ? C_SPY : hex(UiTheme::HEX_AZUL_MEDIO_46586E));
    }
}

// Rejeições seguidas centradas: "REJEIÇÕES SEGUIDAS ●●○○○ N de 5".
// A partir de 3 entra o aviso de perigo por extenso (âmbar em 3, vermelho em 4+).
static inline void drawRejectionsRow(int rejections, int cy) {
    // v0.13.0: só as 5 bolas (vermelha = rejeição seguida) + aviso curto
    // no perigo. Rótulo e contador saíram — a bola cheia se lê a 3m.
    std::string warn;
    if (rejections >= 4) warn = "ÚLTIMA CHANCE!";
    bool danger = rejections >= 4;
    Color lblCol = danger ? hex(UiTheme::HEX_SPY_TEXT) : hex(UiTheme::HEX_AMBER_TEXT);
    int warnW = warn.empty() ? 0 : textWidth(g_fontUi800, warn, 18) + 18;
    int dotsW = 4 * 30;
    int groupX = (W - (dotsW + warnW)) / 2;
    for (int k = 0; k < 5; k++) {
        bool on = k < rejections;
        int dx = groupX + k * 30;
        fillCircle(dx, cy, 11, on ? hex(UiTheme::HEX_VERMELHO_GELO_FFC2C8) : hex(UiTheme::HEX_AZUL_MEDIO_46586E));
        fillCircle(dx, cy, 9, on ? C_SPY : hex(UiTheme::HEX_AZUL_ESCURO_1B2839));
    }
    if (!warn.empty())
        drawText(g_fontUi800, warn, 18, lblCol, groupX + dotsW + 18, cy, 0);
}
