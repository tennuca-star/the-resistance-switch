// ui_reveal.h — Revelação: embaralhar e virar as cartas
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

struct MissionRevealStep {
    double elapsed = 0.0;
    double post = 0.0;
    bool shuffling = true;
    int shown = 0;
};

static inline MissionRevealStep updateMissionRevealState(double t, int n, bool emitPulse,
                                                         int bx0, int cardWFull, int cardGap) {
    MissionRevealStep st{};
    const double kShuffleDur = 2.1;
    st.elapsed = std::max(0.0, t - g_phaseStart);
    st.shuffling = st.elapsed < kShuffleDur;
    if (st.shuffling) {
        int sTick = int(st.elapsed / 0.42);
        if (sTick != g_shuffleLastSound) {
            g_shuffleLastSound = sTick;
            g_sfx.play(Sfx::Shuffle);
            g_vib.pulseAll(VibPattern::Click);
        }
        return st;
    }
    st.post = st.elapsed - kShuffleDur;
    for (int i = 0; i < n; i++) {
        double revealAt = i * 1.15 + ((i == n - 1 && n >= 2) ? 0.60 : 0.0);
        if (st.post >= revealAt) st.shown = i + 1;
    }
    if (st.shown > g_missionRevealLastShown && st.shown <= n) {
        g_missionRevealLastShown = st.shown;
        bool isSuc = g_game.missionRevealCards[st.shown - 1] == 1;
        if (emitPulse) {
            int cardX = bx0 + (st.shown - 1) * (cardWFull + cardGap) + cardWFull / 2;
            g_fx.pulse(cardX, 386, isSuc ? C_RES : C_SPY, 180, 0.50);
        }
        if (!isSuc) {
            g_sfx.play(Sfx::Sabotage);
            g_fx.shake(14.0, 0.36);
            g_vib.pulseAll(VibPattern::LongStrong);
        } else {
            g_sfx.play(Sfx::Success);
            g_vib.pulseAll(VibPattern::Short);
        }
    }
    return st;
}

static void drawMissionRevealPhase(double t) {
    using namespace game;
    bool ok = g_game.missionRevealOutcome == Faction::Resistance;
    int n = int(g_game.missionRevealCards.size());
    const double kShuffleDur = 2.1;
    // Cartas BEM MAIORES (216x328) para máximo impacto a 3m da TV!
    const int cardWFull = (n <= 4) ? 224 : 204;
    const int cardH = 328;
    const int cardGap = (n <= 4) ? 26 : 18;
    int bx0 = centeredRowStartX(n, cardWFull, cardGap);
    MissionRevealStep st = updateMissionRevealState(t, n, true, bx0, cardWFull, cardGap);
    double elapsed = st.elapsed;

    if (st.shuffling) {
        drawImpactBanner(W / 2, 122, 1020, 68, BannerTone::Neutral,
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
            drawCardShadow(x + 4, y, cardWFull, cardH, 22, 165, 12);
            roundedRectGrad(x, y, cardWFull, cardH, 22, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), C_ACCENT, 3);
            roundedRect(x + 14, y + 14, cardWFull - 28, cardH - 28, 14, hex(UiTheme::HEX_HEADER, 175), C_BORDER, 1);
            drawSpriteTinted("v16_shield", x + (cardWFull - 86) / 2, y + 82, 86, 86, C_ACCENT);
            drawText(g_fontDisp800, "CARTA", 32, C_TEXT, x + cardWFull / 2, y + 216, 1);
            drawText(g_fontUi800, "SELADA", 17, C_TEXT2, x + cardWFull / 2, y + 252, 1);
        }
        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
        return;
    }
    double post = st.post;
    int shown = st.shown;
    BannerTone banTone = shown >= n ? (ok ? BannerTone::Resistance : BannerTone::Fail)
                                    : BannerTone::Neutral;
    drawImpactBanner(W / 2, 122, 1080, 72, banTone,
                     "OPERAÇÃO " + std::to_string(g_game.missionIndex + 1) +
                     (shown >= n ? (ok ? " — CUMPRIDA COM SUCESSO!" : " — MISSÃO SABOTADA!") : " — REVELANDO CARTAS..."),
                     shown >= n ? (std::to_string(g_game.missionRevealSabotages) +
                                   (g_game.missionRevealSabotages == 1 ? " sabotagem" : " sabotagens"))
                                : "");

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
        drawCardShadow(x + 4, y, cw, cardH, 22, 165, 12);
        Color topC = vis ? (success ? hex(UiTheme::HEX_ROLE_BLUE_TOP) : hex(UiTheme::HEX_ROLE_RED_TOP))
                         : hex(UiTheme::HEX_CARD_TOP);
        Color botC = vis ? (success ? hex(UiTheme::HEX_ROLE_BLUE_BOT) : hex(UiTheme::HEX_ROLE_RED_BOT))
                         : hex(UiTheme::HEX_CARD_BOT);
        Color bdC  = vis ? (success ? C_RES : C_SPY) : C_BORDER;
        roundedRectGrad(x, y, cw, cardH, 22, topC, botC, bdC, 3);
        if (cw > 90) {
            int icoBox = std::min(124, cw - 36);
            Color icoFill = vis ? hex(success ? UiTheme::HEX_RES_CHIP_BG : UiTheme::HEX_SPY_CHIP_BG)
                                : Color{20, 31, 48, 180}; // opaco suave, igual à execução
            roundedRect(cx - icoBox / 2, y + 54, icoBox, icoBox, 24, icoFill, bdC, 2);
            int icoSz = std::min(78, icoBox - 28);
            drawSpriteTinted(vis ? (success ? "v16_check" : "v16_x") : "v16_shield",
                             cx - icoSz / 2, y + 54 + (icoBox - icoSz) / 2, icoSz, icoSz,
                             vis ? (success ? C_ACCENT : hex(UiTheme::HEX_SPY_TEXT)) : C_MUTED);
            if (cw > 136) {
                drawText(g_fontDisp800, vis ? (success ? "SUCESSO" : "SABOTAGEM") : "CARTA SELADA",
                         vis ? 36 : 24,
                         vis ? C_TEXT : C_MUTED, cx, y + 230, 1);

            }
        }
    }
    drawFooter({{"A", shown >= n ? "Continuar" : "Aguarde revelar..."}, {"X", "Dossiê"}, {"-", "Pausar"}}, shown >= n ? 0 : -1, t);
    return;
}
