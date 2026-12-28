// ui_role_screen.h — Distribuição de papéis (usa ui_role.h)
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawRoleRevealPhase(double t) {
    using namespace game;
    int seat = g_game.revealQueue[g_game.revealCursor];
    auto& p = g_game.players[seat];
    int stage = g_roleEyesGate ? 0 : (g_revealShown ? 2 : 1);
    renderRoleV16(makeRoleViewData(p, seat, stage, g_revealHold / 0.65), t);
    return;
}
