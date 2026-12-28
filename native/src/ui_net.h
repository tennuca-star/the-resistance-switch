// ui_net.h — Tela de atualização simples (v0.9.9): sem log na tela.
// O diagnostico continua gravado em arquivo, em silencio.
#pragma once

static void drawNet() {
    drawPanelShell("ATUALIZAÇÃO", "Seu jogo se atualiza sozinho pelo Wi-Fi.");
    drawText(g_fontDisplay, std::string("Versão atual: v") + kVersion, 34, C_TEXT, W / 2, 280, 1);
    drawText(g_fontBody, updateNetStatus(), 20, C_TEXT2, W / 2, 340, 1);
    drawText(g_fontBody, "Na Home, ZL+ZR também procura atualização.", 17, C_MUTED, W / 2, 392, 1);
    addHit(0, 662, W, 58, HIT_BACK, 0);
    drawFooter({{"A", "Procurar atualização"}, {"B", "Voltar"}}, 0, elapsedSec());
}
