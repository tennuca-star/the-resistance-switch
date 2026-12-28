// ui_night.h — Narração da noite (passos guiados)
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawNightNarration(double t) {
    using namespace game;
    auto& st = g_nightSteps[g_nightStep];
    unsigned v = 0; sscanf(st.accent.c_str() + 1, "%x", &v);
    roundedRect(160, 148, 960, 476, 20, hex(UiTheme::HEX_AZUL_FUNDO_131924, 245), hex(v), 3);
    drawTacticalCorners(168, 156, 944, 460, 18, hex(v), 2);
    drawMetalRivets(160, 148, 960, 476);
    drawText(g_fontBodyBold, st.badge + "  •  PASSO " + std::to_string(g_nightStep + 1) +
             " DE " + std::to_string(g_nightSteps.size()), 19, hex(v), W / 2, 188, 1);
    drawSprite(st.spriteKey, W / 2 - 74, 214, 148);
    drawWrapped(g_fontDisplay, st.title, 34, C_TEXT, W / 2, 398, 860, 42, 1);
    drawWrapped(g_fontBody, st.script, 22, C_TEXT2, W / 2, 490, 860, 30, 1);
    drawFooter({{"A", "Próximo passo"}, {"-", "Pausar"}}, 0, t);
    return;
}
