// ui_reveal.h — Revelação: embaralhar e virar as cartas
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawMissionRevealPhase(double t) {
    using namespace game;
    bool ok = g_game.missionRevealOutcome == Faction::Resistance;
    int n = int(g_game.missionRevealCards.size());
    const double kShuffleDur = 2.1;
    double elapsed = std::max(0.0, t - g_phaseStart);
    bool shuffling = elapsed < kShuffleDur;
    // Cartas BEM MAIORES (216x328) para máximo impacto a 3m da TV!
    const int cardWFull = (n <= 4) ? 224 : 204;
    const int cardH = 328;
    const int cardGap = (n <= 4) ? 26 : 18;
    int totalW = n * cardWFull + std::max(0, n - 1) * cardGap;
    int bx0 = (W - totalW) / 2;

    if (shuffling) {
        int sTick = int(elapsed / 0.42);
        if (sTick != g_shuffleLastSound) {
            g_shuffleLastSound = sTick;
            g_sfx.play(Sfx::Shuffle);
            g_vib.pulseAll(VibPattern::Click);
        }
        drawImpactBanner(W / 2, 122, 1020, 68, hex(UiTheme::HEX_PANEL, 245), C_ACCENT,
                         "EMBARALHANDO CARTAS EM SIGILO...",
                         "Ordem 100% misturada — ninguém sabe quem jogou qual carta!");
        double prog = elapsed / kShuffleDur;
        double spread = sin(prog * 3.14159265);
        for (int i = 0; i < n; i++) {
            double base = bx0 + i * (cardWFull + cardGap);
            double orbX = sin(elapsed * 12.5 + i * 2.1) * 260.0 * spread;
            double orbY = cos(elapsed * 9.5 + i * 2.4) * 44.0 * spread;
            int x = int(base * (1.0 - spread * 0.70) + (W / 2 - cardWFull / 2) * (spread * 0.70) + orbX);
            int y = 232 + int(orbY);
            roundedRect(x + 6, y + 12, cardWFull, cardH, 22, {0, 0, 0, 165}, {0, 0, 0, 0}, 0);
            roundedRectGrad(x, y, cardWFull, cardH, 22, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), C_ACCENT, 3);
            roundedRect(x + 14, y + 14, cardWFull - 28, cardH - 28, 14, hex(UiTheme::HEX_HEADER, 175), C_BORDER, 1);
            drawSpriteTinted("v16_shield", x + (cardWFull - 86) / 2, y + 82, 86, 86, C_ACCENT);
            drawText(g_fontDisp800, "CARTA", 32, C_TEXT, x + cardWFull / 2, y + 216, 1);
            drawText(g_fontUi800, "SELADA", 17, C_TEXT2, x + cardWFull / 2, y + 252, 1);
        }
        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
        return;
    }
    double post = elapsed - kShuffleDur;
    int shown = 0;
    for (int i = 0; i < n; i++) {
        double revealAt = i * 1.15 + ((i == n - 1 && n >= 2) ? 0.60 : 0.0);
        if (post >= revealAt) shown = i + 1;
    }

    if (shown > g_missionRevealLastShown && shown <= n) {
        g_missionRevealLastShown = shown;
        bool isSuc = g_game.missionRevealCards[shown - 1] == 1;
        int cardX = bx0 + (shown - 1) * (cardWFull + cardGap) + cardWFull / 2;
        g_fx.pulse(cardX, 386, isSuc ? C_RES : C_SPY, 180, 0.50);
        if (!isSuc) {
            g_sfx.play(Sfx::Sabotage);
            g_fx.shake(14.0, 0.36);
            g_vib.pulseAll(VibPattern::LongStrong);
        } else {
            g_sfx.play(Sfx::Success);
            g_vib.pulseAll(VibPattern::Short);
        }
    }
    Color banBg = shown >= n ? (ok ? hex(UiTheme::HEX_ROLE_BLUE_TOP, 248) : hex(UiTheme::HEX_ROLE_RED_TOP, 248))
                             : hex(UiTheme::HEX_PANEL, 245);
    Color banBd = shown >= n ? (ok ? C_RES : C_SPY) : C_ACCENT;
    drawImpactBanner(W / 2, 122, 1080, 72, banBg, banBd,
                     "OPERAÇÃO " + std::to_string(g_game.missionIndex + 1) +
                     (shown >= n ? (ok ? " — CUMPRIDA COM SUCESSO!" : " — MISSÃO SABOTADA!") : " — REVELANDO CARTAS..."),
                     shown >= n ? (std::to_string(g_game.missionRevealSabotages) + (g_game.missionRevealSabotages == 1 ? " sabotagem" : " sabotagens") + " · Ordem embaralhada (ninguém sabe quem jogou o quê)")
                                : "Aguarde cada carta virar na mesa");

    for (int i = 0; i < n; i++) {
        int cx = bx0 + i * (cardWFull + cardGap) + cardWFull / 2;
        bool success = g_game.missionRevealCards[i] == 1;
        double revealAt = i * 1.15 + ((i == n - 1 && n >= 2) ? 0.60 : 0.0);
        bool vis = i < shown;
        double flipAge = vis ? (post - revealAt) : 0.0;
        double scaleX = vis ? std::max(0.10, fabs(cos((1.0 - std::min(1.0, flipAge / 0.32)) * 1.5707963))) : 1.0;
        int cw = int(cardWFull * scaleX);
        int x = cx - cw / 2;
        int y = 228;
        roundedRect(x + 6, y + 12, cw, cardH, 22, {0, 0, 0, 165}, {0, 0, 0, 0}, 0);
        Color topC = vis ? (success ? hex(UiTheme::HEX_ROLE_BLUE_TOP) : hex(UiTheme::HEX_ROLE_RED_TOP))
                         : hex(UiTheme::HEX_CARD_TOP);
        Color botC = vis ? (success ? hex(UiTheme::HEX_ROLE_BLUE_BOT) : hex(UiTheme::HEX_ROLE_RED_BOT))
                         : hex(UiTheme::HEX_CARD_BOT);
        Color bdC  = vis ? (success ? C_RES : C_SPY) : C_BORDER;
        roundedRectGrad(x, y, cw, cardH, 22, topC, botC, bdC, 3);
        if (cw > 90) {
            int icoBox = std::min(124, cw - 36);
            Color icoFill = vis ? (success ? Color{46, 155, 255, 45} : Color{224, 51, 63, 48})
                                : Color{20, 31, 48, 180};
            roundedRect(cx - icoBox / 2, y + 54, icoBox, icoBox, 24, icoFill, bdC, 2);
            int icoSz = std::min(78, icoBox - 28);
            drawSpriteTinted(vis ? (success ? "v16_check" : "v16_x") : "v16_shield",
                             cx - icoSz / 2, y + 54 + (icoBox - icoSz) / 2, icoSz, icoSz,
                             vis ? (success ? C_ACCENT : hex(UiTheme::HEX_SPY_TEXT)) : C_MUTED);
            if (cw > 136) {
                drawText(g_fontDisp800, vis ? (success ? "SUCESSO" : "SABOTAGEM") : "CARTA SELADA",
                         vis ? 36 : 24,
                         vis ? C_TEXT : C_MUTED, cx, y + 230, 1);
                drawText(g_fontUi800, vis ? (success ? "RESISTÊNCIA" : "ESPIÃO") : "AGUARDANDO",
                         16, vis ? (success ? C_CMD : hex(UiTheme::HEX_SPY_TEXT)) : C_MUTED, cx, y + 270, 1);
            }
        }
    }
    drawFooter({{"A", shown >= n ? "Continuar" : "Aguarde revelar..."}, {"X", "Dossiê"}, {"-", "Pausar"}}, shown >= n ? 0 : -1, t);
    return;
}
