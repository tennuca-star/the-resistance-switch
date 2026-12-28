// ui_banner.h — Banner de impacto, dog tag e interruptor
// Componente compartilhado (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
#pragma once

static inline void drawDogTag(int x, int y, const std::string& label, bool isGold) {
    Color bg = isGold ? hex(UiTheme::HEX_AMARELO_ESCURO_85641A) : hex(UiTheme::HEX_AZUL_MEDIO_475569);
    Color bd = isGold ? C_FOCUS : hex(UiTheme::HEX_AZUL_CLARO_94A3B8);
    Color tx = isGold ? hex(UiTheme::HEX_AMARELO_CLARO_FEF08A) : C_TEXT;
    // Corrente superior sutil
    fillCircle(x + 16, y - 4, 2, bd);
    fillCircle(x + 16, y + 1, 2, bd);
    roundedRect(x, y + 4, 34, 44, 8, bg, bd, 2);
    fillCircle(x + 17, y + 12, 3, C_DARK);
    drawText(g_fontBodyBold, label, 15, tx, x + 17, y + 32, 1);
}

static inline void drawImpactBanner(int cx, int y, int w, int h, Color /*bg*/, Color accent,
                                    const std::string& title, const std::string& sub = "") {
    // A1: título limpo — sem retângulo translúcido atravessando o texto.
    // Só tipografia grande, subtítulo e linha fina de acento embaixo.
    if (sub.empty()) {
        drawTextFit(g_fontDisp800, title, 44, C_TEXT, cx, y + h / 2 - 4, w - 16, 1, 28);
    } else {
        drawTextFit(g_fontDisp800, title, 42, C_TEXT, cx, y + h / 2 - 14, w - 16, 1, 28);
        drawTextFit(g_fontUi700, sub, UiTheme::FONT_INSTRUCTION, C_TEXT2, cx, y + h / 2 + 20, w - 16, 1, 16);
    }
    int lineW = std::min(w - 140, 560);
    Color lc = accent; lc.a = 200;
    setColor(lc);
    SDL_Rect hair{cx - lineW / 2, y + h - 2, lineW, 2};
    SDL_RenderFillRect(g_ren, &hair);
}

static inline void drawSwitchToggle(int x, int y, bool on, bool disabled = false) {
    Color bg = disabled ? hex(UiTheme::HEX_AZUL_FUNDO_1E2530) : (on ? hex(UiTheme::HEX_VERDE_ESCURO_14532D) : hex(UiTheme::HEX_AZUL_FUNDO_1E2530));
    Color bd = disabled ? hex(UiTheme::HEX_AZUL_ESCURO_334155) : (on ? C_GREEN : hex(UiTheme::HEX_AZUL_MEDIO_475569));
    roundedRect(x, y, 134, 34, 17, bg, bd, 2);
    if (on && !disabled) {
        drawText(g_fontBodyBold, "LIGADO", 14, hex(UiTheme::HEX_VERDE_GELO_DCFCE7), x + 48, y + 18, 1);
        fillCircle(x + 114, y + 17, 11, C_FOCUS);
    } else {
        fillCircle(x + 20, y + 17, 11, hex(UiTheme::HEX_AZUL_MEDIO_64748B));
        drawText(g_fontBodyBold, "DESLIGADO", 13, C_MUTED, x + 80, y + 18, 1);
    }
}
