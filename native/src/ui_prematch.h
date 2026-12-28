// ui_prematch.h — Resumo da sala antes da distribuição
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawPreMatchSummary(double t) {
    using namespace game;
    int n = int(g_game.players.size());
    MissionTableRow row; missionTable(n, row);
    drawImpactBanner(W / 2, 122, 920, 56, hex(UiTheme::HEX_AZUL_FUNDO_161E2B, 245), C_FOCUS,
                     "RESUMO DA OPERAÇÃO — CONFIRA A MESA");

    roundedRect(96, 194, 336, 52, 12, C_RES_DEEP, C_RES, 2);
    drawText(g_fontDisplay, std::to_string(row.resistance) + " AGENTES DA RESISTÊNCIA", 20, C_CMD, 264, 221, 1);
    roundedRect(452, 194, 336, 52, 12, C_SPY_DEEP, C_SPY, 2);
    drawText(g_fontDisplay, std::to_string(row.spies) + " ESPIÕES INFILTRADOS", 20, hex(UiTheme::HEX_VERMELHO_GELO_FCA5A5), 620, 221, 1);
    roundedRect(808, 194, 376, 52, 12, C_HEADER, C_FOCUS, 2);
    drawText(g_fontDisplay, g_game.mode == Mode::Complete ? "MODO COMPLETO (ESPECIAIS)" : "MODO CLÁSSICO (BLEFE PURO)",
             19, C_FOCUS, 996, 221, 1);

    int cols = std::min(5, n);
    int gapX = 16, gapY = 16;
    int cw = (1088 - (cols - 1) * gapX) / cols, ch = 172;
    for (int i = 0; i < n; i++) {
        int col = i % cols, r = i / cols;
        int px = 96 + col * (cw + gapX), py = 266 + r * (ch + gapY);
        const auto& p = g_game.players[i];
        Color ac = playerAccentColor(p);
        roundedRect(px + 3, py + 5, cw, ch, 12, {0, 0, 0, 140}, {0, 0, 0, 0}, 0);
        roundedRect(px, py, cw, ch, 12, C_CARD, ac, 2);
        drawSpriteRect(playerPortraitKey(p), px + 6, py + 6, cw - 12, ch - 52);
        setColor({10, 14, 20, 220});
        SDL_Rect strip{px + 2, py + ch - 48, cw - 4, 46}; SDL_RenderFillRect(g_ren, &strip);
        drawPlayerName(p.name, 30, C_TEXT, px + cw / 2, py + ch - 32, cw - 16, 1);
        drawText(g_fontBodyBold, p.isBot ? "ROBÔ" : ("ASSENTO " + std::to_string(i + 1)), 15, ac, px + cw / 2, py + ch - 11, 1);
    }
    drawFooter({{"A", "Começar distribuição de papéis"}, {"B", "Voltar ao Setup"}}, 0, t);
    return;
}
