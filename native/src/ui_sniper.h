// ui_sniper.h — Tiro final do Assassino (segurar A 1,2s)
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawAssassinationPhase(double t) {
    using namespace game;
    if (t - g_lastHeartbeatAt >= 1.05) {
        g_lastHeartbeatAt = t;
        g_sfx.play(Sfx::Heartbeat);
        g_vib.pulseAll(VibPattern::Click);
    }
    auto& assassin = g_game.players[g_game.assassinId];
    drawImpactBanner(W / 2, 120, 1020, 62, hex(UiTheme::HEX_ROLE_RED_TOP, 245), C_SPY,
                     "TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE",
                     assassin.isBot
                         ? (assassin.name + " (CPU) está mirando no Comandante...")
                         : (assassin.name + ", mire no Comandante e SEGURE (A) por 1,2 segundo para atirar!"));
    drawPlayerGrid(assassin.isBot ? -1 : g_gridFocus, {}, C_SPY, {g_game.assassinId}, 198, t, 0, -1, true);
    drawFooter({{"D-Pad", "Mirar alvo"}, {"Segurar A", "Segure para atirar"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 1, t);
    return;
}
