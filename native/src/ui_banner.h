// ui_banner.h — Banner de impacto e interruptor
// Componentes compartilhados (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
#pragma once

// Variações do banner de impacto: o tom escolhe a cor da linha de acento.
// Para criar uma variação nova: adicione um BannerTone + uma linha no bannerAccent().
enum class BannerTone {
    Neutral,    // ciano: votação secreta, execução, revelando cartas
    Info,       // branco-ciano de foco: resumo da operação
    Success,    // verde: equipe aprovada / votação na sala
    Fail,       // vermelho: equipe rejeitada / tiro final / espiões venceram
    Resistance, // azul: resistência venceu / operação cumprida
};

static inline Color bannerAccent(BannerTone tone) {
    switch (tone) {
        case BannerTone::Success:    return C_GREEN;
        case BannerTone::Fail:       return C_SPY;
        case BannerTone::Resistance: return C_RES;
        case BannerTone::Info:       return C_FOCUS;
        case BannerTone::Neutral:    return C_ACCENT;
    }
    return C_ACCENT;
}

// Título gigante + subtítulo + linha fina de acento (sem caixa atrás do texto).
static inline void drawImpactBanner(int cx, int y, int w, int h, BannerTone tone,
                                    const std::string& title, const std::string& sub = "") {
    if (sub.empty()) {
        drawTextFit(g_fontDisp800, title, 44, C_TEXT, cx, y + h / 2 - 4, w - 16, 1, 28);
    } else {
        drawTextFit(g_fontDisp800, title, 42, C_TEXT, cx, y + h / 2 - 14, w - 16, 1, 28);
        drawTextFit(g_fontUi700, sub, UiTheme::FONT_INSTRUCTION, C_TEXT2, cx, y + h / 2 + 20, w - 16, 1, 16);
    }
    int lineW = std::min(w - 140, 560);
    Color lc = bannerAccent(tone); lc.a = 200;
    setColor(lc);
    SDL_Rect hair{cx - lineW / 2, y + h - 2, lineW, 2};
    SDL_RenderFillRect(g_ren, &hair);
}

// Interruptor liga/desliga compacto (Setup, aba Regras). rightX = borda direita.
// Variações: ligado / desligado / apagado (dimmed, quando o modo clássico trava).
static inline void drawToggleSwitch(int rightX, int cy, bool on, bool dimmed = false) {
    Uint8 a = dimmed ? 85 : 255;
    int sw = 50, sh = 26;
    int sx = rightX - sw;
    int sy = cy - sh / 2;
    drawText(g_fontUi800, on ? "ATIVO" : "DESLIGADO", 14,
             on ? hex(UiTheme::HEX_CIANO_CLARO_6EE7B7, a) : hex(UiTheme::HEX_AZUL_MEDIO_64748B, a), sx - 10, cy + 1, 2);
    Color bg = on ? hex(UiTheme::HEX_CIANO_ESCURO_134E32, a) : hex(UiTheme::HEX_AZUL_FUNDO_182232, a);
    Color bd = on ? hex(UiTheme::HEX_GREEN, a) : hex(UiTheme::HEX_AZUL_MEDIO_46586E, a);
    roundedRect(sx, sy, sw, sh, sh / 2, bg, bd, 1);
    int kx = on ? (sx + sw - 13) : (sx + 13);
    fillCircle(kx, cy, 9, on ? hex(UiTheme::HEX_CIANO_MEDIO_34D399, a) : hex(UiTheme::HEX_AZUL_MEDIO_64748B, a));
}
