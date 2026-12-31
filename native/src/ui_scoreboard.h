// ui_scoreboard.h — Placar/HUD estilo transmissão AAA (Figma v0.18.0):
// Pílulas R1–R5 grandes e coloridas com selo 2x na M4, lados de placar
// Azul Resistência × Vermelho Espiões com animação pop, e trilha de rejeições.
#pragma once

// Estados da pílula: 0=futura, 1=sucesso (azul vivo), 2=sabotagem (vermelho vivo),
// 3=atual (dourado Figma no HUD / verde NA BATALHA nos cards), 4=atual fora, 5=passada fora.
static inline void drawRoundPillV16(int x, int y, int w, int h, int roundNum, int st,
                                    bool compact = false, int teamSize = -1, int sabotageCount = -1,
                                    bool twoFails = false) {
    Color topC = hex(UiTheme::HEX_ID_CAPSULA_TOP);
    Color botC = hex(UiTheme::HEX_ID_CAPSULA_BOT);
    Color bd = hex(UiTheme::HEX_ID_BORDA);
    Color tx = hex(0xCBD5E1);
    const char* ico = nullptr;
    Color icoCol = tx;
    int dot = 0;
    int bdW = 1;

    if (st == 1) {
        topC = hex(UiTheme::HEX_ID_PROX_LIDER);
        botC = hex(UiTheme::HEX_ID_PROX_FIM);
        bd = hex(0x7DD3FC);
        tx = hex(0xFFFFFF);
        ico = "v16_check";
        icoCol = hex(0xFFFFFF);
        bdW = 2;
    } else if (st == 2) {
        topC = hex(0xE11D2E);
        botC = hex(0x7F111B);
        bd = hex(0xFCA5A5);
        tx = hex(0xFFFFFF);
        ico = "v16_x";
        icoCol = hex(0xFFFFFF);
        bdW = 2;
    } else if (st == 3 && compact) {
        topC = hex(UiTheme::HEX_ID_APROVADO);
        botC = hex(0x166B3E);
        bd = hex(0x86EFAC);
        tx = hex(0xFFFFFF);
        dot = 1;
        icoCol = hex(0xFFFFFF);
        bdW = 2;
    } else if (st == 3) {
        topC = hex(UiTheme::HEX_ID_DOURADO);
        botC = hex(UiTheme::HEX_ID_LIDER_FIM);
        bd = hex(UiTheme::HEX_ID_SELECIONANDO);
        tx = hex(0x050910);
        ico = "v16_clock";
        icoCol = hex(0x050910);
        bdW = 3;
    } else if (st == 4) {
        topC = hex(0x2B3442);
        botC = hex(0x141B26);
        bd = hex(UiTheme::HEX_ID_BORDA);
        tx = hex(0xE2E8F0);
        dot = 2;
        icoCol = hex(0xE2E8F0);
    } else if (st == 5) {
        topC = hex(0x1F242D);
        botC = hex(0x0E1219);
        bd = hex(0x475569);
        tx = hex(0x64748B);
    } else if (st == 0) {
        topC = hex(0x1C2432);
        botC = hex(0x0D131D);
        bd = hex(0x475569);
        tx = hex(0x94A3B8);
    }

    roundedRectGrad(x, y, w, h, h / 2, topC, botC, bd, bdW);

    std::string lbl = "R" + std::to_string(roundNum);
    if (st == 5) lbl += " —";
    else if (teamSize > 0 && (st == 0 || st == 3)) lbl += "·" + std::to_string(teamSize);
    std::string tail = (sabotageCount > 0 && st == 2) ? std::to_string(sabotageCount) : "";
    int fontPx = compact ? (w < 42 ? 14 : 16) : 23;
    int icoSz = compact ? (w < 42 ? 12 : 14) : 18;

    if (ico || dot || !tail.empty()) {
        int tw = textWidth(g_fontDisp800, lbl, fontPx);
        int tailW = tail.empty() ? 0 : textWidth(g_fontDisp800, tail, fontPx) + 2;
        int tot = tw + 5 + icoSz + tailW;
        int sx = x + (w - tot) / 2;
        drawText(g_fontDisp800, lbl, fontPx, tx, sx, y + h / 2 + 1, 0);
        int ix = sx + tw + 4;
        if (ico) drawSpriteTinted(ico, ix, y + (h - icoSz) / 2, icoSz, icoSz, icoCol);
        else if (dot == 1) fillCircle(ix + icoSz / 2, y + h / 2, 6, icoCol);
        else if (dot == 2) strokeCircle(ix + icoSz / 2, y + h / 2, 6, 2, icoCol);
        if (!tail.empty())
            drawText(g_fontDisp800, tail, fontPx, tx, ix + icoSz + 2, y + h / 2 + 1, 0);
    } else {
        drawText(g_fontDisp800, lbl, fontPx, tx, x + w / 2, y + h / 2 + 1, 1);
    }

    // Selo vermelho "2x" quando a rodada exige 2 sabotagens (M4 com 7–10 jogadores)
    if (!compact && twoFails) {
        int bx = x + w - 26, by = y - 8;
        roundedRect(bx, by, 30, 19, 9, hex(UiTheme::HEX_ID_ALVO), hex(0xFFFFFF), 1);
        drawText(g_fontDisp800, "2x", 15, hex(0xFFFFFF), bx + 15, by + 10, 1);
    }
}

// Faixa inferior do card com as 5 pílulas ovais R1–R5 (compatibilidade).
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

// Lados do placar estilo transmissão AAA: Resistência (azul) à esquerda,
// Espiões (vermelho) à direita espelhado. Número grande + 3 gemas de vitória.
enum class ScoreSide { Resistance, Spy };

static inline void drawScoreSide(ScoreSide side, int score, double t = 0.0) {
    bool res = (side == ScoreSide::Resistance);
    Color topC = res ? hex(0x0B345C) : hex(0x4A121B);
    Color botC = res ? hex(0x07203A) : hex(0x250A10);
    Color accent = res ? hex(UiTheme::HEX_ID_VOTOU) : hex(UiTheme::HEX_ID_ALVO);
    Color softTxt = res ? hex(0x93C5FD) : hex(0xFCA5A5);

    double popAge = t - g_scorePopAt;
    bool popping = (popAge >= 0.0 && popAge < 0.65 &&
                    ((res && g_scorePopSide == 1) || (!res && g_scorePopSide == 2)));
    int popBoost = popping ? int(std::sin((popAge / 0.65) * 3.14159265) * 14.0) : 0;

    const int boxW = 304, boxH = 88, boxY = 12;
    int boxX = res ? 22 : (W - 22 - boxW);
    roundedRectGrad(boxX, boxY, boxW, boxH, 18, topC, botC, accent, popping ? 4 : 2);

    int icoBox = 64;
    int icoX = res ? (boxX + 12) : (boxX + boxW - 12 - icoBox);
    int icoY = boxY + (boxH - icoBox) / 2;
    roundedRect(icoX, icoY, icoBox, icoBox, 14, hex(0x060B11, 220), accent, 2);
    drawSpriteTinted(res ? "v16_shield" : "v16_mask", icoX + 10, icoY + 10, 44, 44,
                     res ? hex(0x7DD3FC) : hex(0xFCA5A5));

    std::string num = std::to_string(score);
    int numPx = 62 + popBoost;
    if (res) {
        drawText(g_fontDisp800, "RESISTÊNCIA", 20, softTxt, boxX + 88, boxY + 22, 0);
        // 3 gemas grandes de vitória (azul brilhante quando conquistada)
        for (int k = 0; k < 3; k++) {
            int gx = boxX + 98 + k * 28, gy = boxY + 60;
            fillCircle(gx, gy, 10, k < score ? hex(0x7DD3FC) : hex(0x313842));
            fillCircle(gx, gy, 8, k < score ? accent : hex(0x111926));
        }
        drawText(g_fontDisp800, num, numPx, hex(0xFFFFFF), boxX + boxW - 56, boxY + 46, 2);
        drawText(g_fontDisp700, "/3", 26, softTxt, boxX + boxW - 18, boxY + 56, 2);
    } else {
        drawText(g_fontDisp800, "ESPIÕES", 20, softTxt, boxX + boxW - 88, boxY + 22, 2);
        for (int k = 0; k < 3; k++) {
            int gx = boxX + boxW - 98 - k * 28, gy = boxY + 60;
            fillCircle(gx, gy, 10, k < score ? hex(0xFCA5A5) : hex(0x313842));
            fillCircle(gx, gy, 8, k < score ? accent : hex(0x111926));
        }
        drawText(g_fontDisp800, num, numPx, hex(0xFFFFFF), boxX + 20, boxY + 46, 0);
        int nw = textWidth(g_fontDisp800, num, numPx);
        drawText(g_fontDisp700, "/3", 26, softTxt, boxX + 24 + nw, boxY + 56, 0);
    }
}

// Rejeições seguidas centradas: "REJEIÇÕES" + 5 círculos numerados 1..5 + alerta "ÚLTIMA CHANCE!"
static inline void drawRejectionsRow(int rejections, int cy, double t = 0.0) {
    bool danger = (rejections >= 4);
    const std::string lbl = "REJEIÇÕES";
    const std::string warn = danger ? "ÚLTIMA CHANCE!" : "";
    int lblW = textWidth(g_fontDisp800, lbl, 20);
    int warnW = warn.empty() ? 0 : (textWidth(g_fontDisp800, warn, 20) + 26);
    const int step = 34;
    const int dotsW = 4 * step + 26;
    int totalW = lblW + 14 + dotsW + (warnW > 0 ? 12 + warnW : 0);
    int sx = (W - totalW) / 2;

    drawText(g_fontDisp800, lbl, 20, danger ? hex(0xFCA5A5) : hex(0xCBD5E1), sx, cy + 1, 0);
    int d0 = sx + lblW + 14 + 13;
    for (int k = 0; k < 5; k++) {
        bool on = k < rejections;
        int dx = d0 + k * step;
        Color ring = on ? hex(0xFCA5A5) : (k == 4 ? hex(UiTheme::HEX_ID_ALVO) : hex(0x475569));
        Color fill = on ? hex(UiTheme::HEX_ID_ALVO) : hex(0x111926);
        fillCircle(dx, cy, 13, ring);
        fillCircle(dx, cy, 10, fill);
        drawText(g_fontDisp800, std::to_string(k + 1), 17,
                 on ? hex(0xFFFFFF) : (k == 4 ? hex(0xFCA5A5) : hex(0x94A3B8)),
                 dx, cy + 1, 1);
    }
    if (danger) {
        double p = 0.5 + 0.5 * std::sin(t * 7.5);
        int wx = d0 + 4 * step + 22;
        Color bg = hex(UiTheme::HEX_ID_ALVO, Uint8(180 + int(75 * p)));
        roundedRect(wx, cy - 14, warnW, 28, 14, bg, hex(0xFFFFFF), 1);
        drawText(g_fontDisp800, warn, 19, hex(0xFFFFFF), wx + warnW / 2, cy + 1, 1);
    }
}
