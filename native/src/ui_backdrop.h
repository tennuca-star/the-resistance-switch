// ui_backdrop.h — Fundo da sala de guerra, casca de painel e fade de tela
// Componente compartilhado (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
#pragma once

static inline void drawBackdrop(double /*t*/ = 0.0, int mood = 0, bool useThemeBg = false) {
    g_uiFrame++; // 1x por frame: relogio de idade do cache de texto
    SDL_Texture* bg = nullptr;
    if (!useThemeBg) {
        bg = backgroundTex(mood == 3 ? "bg_redalert_v16" : "bg_warroom_v16");
    }
    if (bg) {
        SDL_Rect dst{0, 0, W, H};
        SDL_RenderCopy(g_ren, bg, nullptr, &dst);
    } else {
        rebuildBgTex();
        if (g_bgTex) {
            SDL_Rect dst{0, 0, W, H};
            SDL_RenderCopy(g_ren, g_bgTex, nullptr, &dst);
        } else {
            setColor(C_BG); SDL_RenderClear(g_ren);
        }
    }
}

static inline void drawPanelShell(const std::string& title, const std::string& sub, const char* version) {
    // Barra superior metálica estilo Foto5 / Foto6
    setColor({15, 20, 28, 240});
    SDL_Rect topBar{0, 0, W, 62};
    SDL_RenderFillRect(g_ren, &topBar);
    setColor(C_BORDER);
    SDL_Rect bLine{0, 62, W, 2};
    SDL_RenderFillRect(g_ren, &bLine);
    drawText(g_fontDisplay, title, 28, C_TEXT, 56, 32);
    if (!sub.empty()) drawText(g_fontBody, sub, 18, C_MUTED, 56, 84);
    std::string meta = currentClockHHMM() + "   •   v" + std::string(version);
    drawText(g_fontBodyBold, meta, 18, C_TEXT2, 1232, 32, 2);
}

static inline void drawScreenFade(double age) {
    const double dur = 0.20;
    if (age < 0.0 || age >= dur) return;
    double k = 1.0 - (age / dur);
    setColor({8, 10, 14, Uint8(k * 155)});
    SDL_Rect full{0, 0, W, H};
    SDL_RenderFillRect(g_ren, &full);
}
