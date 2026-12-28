// ui_footer.h — Rodapé fixo e glifos dos botões do Switch
// Componente compartilhado (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
#pragma once

static inline Color tokenAccent(const std::string& tok) {
    if (tok == "A" || tok == "+") return C_GREEN;
    if (tok == "B") return C_SPY;
    if (tok == "X") return C_AMBER;
    if (tok == "Y") return C_FOCUS;
    if (tok == "L" || tok == "R" || tok == "L/R") return C_CMD;
    return C_TEXT;
}

static inline void drawButtonCross(int cx, int cy, char letter, int r = 15, Color accent = C_FOCUS) {
    fillCircle(cx, cy, r + 2, C_DARK);
    fillCircle(cx, cy, r, accent);
    drawText(g_fontBodyBold, std::string(1, letter), r + 5, C_DARK, cx, cy + 1, 1);
}

static inline void drawShoulderIcon(int cx, int cy, const std::string& label, Color accent = C_CMD) {
    int w = label.size() > 1 ? 52 : 34;
    roundedRect(cx - w / 2, cy - 13, w, 26, 8, accent, C_DARK, 1);
    drawText(g_fontBodyBold, label, 15, C_DARK, cx, cy + 1, 1);
}

static inline void drawDpadIcon(int cx, int cy, Color accent = C_TEXT) {
    roundedRect(cx - 5, cy - 13, 10, 26, 3, accent, accent, 0);
    roundedRect(cx - 13, cy - 5, 26, 10, 3, accent, accent, 0);
    fillCircle(cx, cy, 3, C_DARK);
}

static inline int measureGlyph(const std::string& tok) {
    auto plusPos = tok.find('+');
    if (plusPos != std::string::npos && plusPos > 0) {
        return measureGlyph(tok.substr(0, plusPos)) + 10 + measureGlyph(tok.substr(plusPos + 1));
    }
    if (tok == "D-Pad") return 26;
    if (tok == "A" || tok == "B" || tok == "X" || tok == "Y" || tok == "+" || tok == "-" || tok == "−") return 26;
    if (tok == "Segurar A") return 86;
    return std::max(44, textWidth(g_fontUi800, tok, 15) + 18);
}

static inline void drawGlyph(int x, int cy, const std::string& tok) {
    auto plusPos = tok.find('+');
    if (plusPos != std::string::npos && plusPos > 0) {
        std::string a = tok.substr(0, plusPos);
        std::string b = tok.substr(plusPos + 1);
        int wa = measureGlyph(a);
        drawGlyph(x, cy, a);
        drawText(g_fontUi800, "+", 15, C_MUTED, x + wa + 5, cy, 1);
        drawGlyph(x + wa + 10, cy, b);
        return;
    }
    if (tok == "D-Pad") {
        drawSprite("v16_dpad", x, cy - 13, 26);
        return;
    }
    if (tok == "A" || tok == "B" || tok == "X" || tok == "Y" || tok == "+" || tok == "-" || tok == "−") {
        bool prim = (tok == "A" || tok == "Y");
        fillCircle(x + 13, cy + 1, 13, {0, 0, 0, 140});
        fillCircle(x + 13, cy, 13, prim ? hex(UiTheme::HEX_CINZA_GELO_FFFFFF) : hex(UiTheme::HEX_AZUL_MEDIO_5B718C));
        fillCircle(x + 13, cy, 12, prim ? C_FOCUS : hex(UiTheme::HEX_AZUL_ESCURO_1A2638));
        drawText(g_fontUi800, tok, 15, prim ? C_DARK : C_TEXT, x + 13, cy + 1, 1);
        return;
    }
    if (tok == "Segurar A") {
        drawGlyph(x, cy, "A");
        drawText(g_fontUi700, "segure", 16, C_FOCUS, x + 32, cy + 1);
        return;
    }
    int w = measureGlyph(tok);
    roundedRect(x, cy - 11, w, 24, 12, {0, 0, 0, 130}, {0, 0, 0, 0}, 0);
    roundedRect(x, cy - 12, w, 24, 12, hex(UiTheme::HEX_AZUL_ESCURO_1A2638), hex(UiTheme::HEX_AZUL_MEDIO_5B718C), 1);
    drawText(g_fontUi800, tok, 15, C_TEXT, x + w / 2, cy + 1, 1);
}

static inline int measureButtonPill(const std::string& tok, const std::string& label) {
    return measureGlyph(tok) + 8 + textWidth(g_fontUi700, label, UiTheme::FONT_FOOTER_LABEL);
}

static inline void drawButtonPill(int x, int y, const std::string& tok, const std::string& label,
                                  bool /*isPrimary*/ = false, double /*t*/ = 0.0) {
    int cy = y + UiTheme::FOOTER_H / 2;
    int gw = measureGlyph(tok);
    drawGlyph(x, cy, tok);
    drawText(g_fontUi700, label, UiTheme::FONT_FOOTER_LABEL, C_TEXT2, x + gw + 8, cy + 1);
}

static inline void drawFooter(const std::vector<std::pair<std::string, std::string>>& items,
                              int primaryIdx = -1, double t = 0.0) {
    int y = UiTheme::FOOTER_Y;
    setColor({7, 11, 18, 245});
    SDL_Rect bar{0, y, W, H - y};
    SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect line{0, y, W, 1};
    SDL_RenderFillRect(g_ren, &line);

    int totalW = 0;
    const int gap = UiTheme::FOOTER_ITEM_GAP;
    for (size_t i = 0; i < items.size(); i++) {
        totalW += measureButtonPill(items[i].first, items[i].second);
        if (i + 1 < items.size()) totalW += gap;
    }
    int x = (W - totalW) / 2;
    for (size_t i = 0; i < items.size(); i++) {
        drawButtonPill(x, y, items[i].first, items[i].second, int(i) == primaryIdx, t);
        x += measureButtonPill(items[i].first, items[i].second) + gap;
    }
}

// Pílula oval R1..R5 (HUD 68x30 ou rodapé do card horizontal 54x27 / 46x25 / 38x24)
// state: 0=future/off, 1=ok(azul+check), 2=fail(vermelho+x), 3=cur(contorno claro+clock), 4=offcur
