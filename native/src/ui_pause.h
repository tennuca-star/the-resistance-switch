// ui_pause.h — Pausa e overlays (banner da rodada, espiar papel, confirmar)
// Tela desfragmentada (v0.9.8): desenho desta tela mora aqui; componentes
// compartilhados vêm de ui_gfx.h/ui_theme.h. Incluído pelo main.cpp.
#pragma once

static void drawRoundBannerOverlay(double t) {
    if (t >= g_roundBannerUntil || g_roundBannerText.empty()) return;
    double rem = g_roundBannerUntil - t;
    double alpha = std::min(1.0, rem * 2.5);
    // Animação cinematográfica estilo LoL (faixa central imponente com degradê e brilho)
    setColor({4, 7, 12, Uint8(180 * alpha)});
    SDL_Rect veil{0, 0, W, H}; SDL_RenderFillRect(g_ren, &veil);

    int bh = 196, by = H / 2 - bh / 2;
    setColor({10, 18, 30, Uint8(245 * alpha)});
    SDL_Rect band{0, by, W, bh}; SDL_RenderFillRect(g_ren, &band);
    Color lineCol = (g_game.phase == game::Phase::Assassination ||
                     (g_game.phase == game::Phase::GameOver && g_game.winner == game::Faction::Spy))
                        ? C_SPY : C_ACCENT;
    lineCol.a = Uint8(255 * alpha);
    setColor(lineCol);
    SDL_Rect topL{0, by, W, 5}; SDL_RenderFillRect(g_ren, &topL);
    SDL_Rect botL{0, by + bh - 5, W, 5}; SDL_RenderFillRect(g_ren, &botL);

    Color tCol = C_TEXT; tCol.a = Uint8(255 * alpha);
    Color sCol = C_TEXT2; sCol.a = Uint8(255 * alpha);
    drawText(g_fontDisp800, g_roundBannerText, 68, tCol, W / 2, H / 2 - 20, 1);
    drawText(g_fontUi700, g_roundBannerSub, 24, sCol, W / 2, H / 2 + 44, 1);
}

static void drawPeekOverlay(double t) {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({4, 7, 11, 244}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    if (g_peekStage == 1) {
        roundedRect(240, 82, 800, 520, 20, C_PANEL, C_FOCUS, 3);
        drawText(g_fontDisplay, "ESQUECI MEU PAPEL — QUEM É VOCÊ?", 28, C_FOCUS, W / 2, 126, 1);
        drawText(g_fontBody, "Escolha seu nome e passe o controle com segurança.", 18, C_TEXT2, W / 2, 160, 1);
        int n = int(g_game.players.size());
        int cols = 2, cw = 350, ch = 66, gapX = 24, gapY = 12;
        for (int i = 0; i < n; i++) {
            int col = i % cols, r = i / cols;
            int x = 278 + col * (cw + gapX), y = 192 + r * (ch + gapY);
            bool f = (g_peekTarget == i);
            const auto& p = g_game.players[i];
            if (f) focusGlow(x, y, cw, ch, 12);
            roundedRect(x, y, cw, ch, 12, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : playerAccentColor(p), f ? 3 : 1);
            drawSpriteCoverRounded(playerPortraitKey(p), x + 12, y + 6, 44, 54, 8);
            drawText(g_fontDisplay, p.name, 22, f ? C_FOCUS : C_TEXT, x + 70, y + 34);
        }
        drawFooter({{"D-Pad", "Escolher nome"}, {"A", "Confirmar"}, {"B", "Cancelar"}}, 1, t);
    } else if (g_peekStage == 2) {
        const auto& p = g_game.players[g_peekTarget];
        drawCurtain(p.name, "Segure (A) por 0,65s para rever seu papel com segurança.", g_revealHold / 0.65);
        drawFooter({{"Segurar A", "Rever meu papel"}, {"B", "Cancelar"}}, 0, t);
    } else if (g_peekStage == 3) {
        const auto& p = g_game.players[g_peekTarget];
        drawRoleCardSecret(p, t - g_peekShownAt, true, t);
    }
}

static void drawConfirmOverlay() {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({4, 7, 11, 232}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(280, 200, 720, 310, 20, C_PANEL, C_SPY, 3);
    drawTacticalCorners(288, 208, 704, 294, 16, C_SPY, 2);
    drawText(g_fontDisplay, g_confirmTitle, 32, C_TEXT, W / 2, 266, 1);
    drawWrapped(g_fontBody, g_confirmSub, 20, C_TEXT2, W / 2, 326, 620, 28, 1);
    roundedRect(350, 412, 260, 60, 12, C_SPY, hex(UiTheme::HEX_VERMELHO_GELO_FCA5A5), 2);
    drawText(g_fontDisplay, "(A) SIM, CONFIRMAR", 20, C_TEXT, 480, 443, 1);
    roundedRect(670, 412, 260, 60, 12, C_CARD, C_BORDER, 2);
    drawText(g_fontDisplay, "(B) CANCELAR", 20, C_TEXT, 800, 443, 1);
}

static void drawPause() {
    using namespace UiTheme;
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({4, 7, 11, 224}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);

    int px = 76, py = 74, pw = 1128, ph = 556;
    drawCardShadow(px + 2, py, pw, ph, 22, 170, 12);
    roundedRectGrad(px, py, pw, ph, 22, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), C_BORDER, 2);

    // Coluna esquerda: JOGO PAUSADO + 5 opções grandes (legível a 3m!)
    int lx = px + 36, lw = 504;
    drawText(g_fontDisp800, "JOGO PAUSADO", 48, C_TEXT, lx, py + 46);
    drawText(g_fontUi600, "Respire, confira o placar e volte para a mesa.", 18, C_TEXT2, lx, py + 86);

    struct PItem { const char* ico; const char* label; const char* sub; Color acc; bool danger; };
    PItem items[5] = {
        {"v16_play", "Continuar Partida", "Voltar para a rodada", C_FOCUS, false},
        {"v16_eye", "Esqueci meu Papel", "Rever seu papel em segredo", C_ACCENT, false},
        {"v16_dossier", "Dossiê da partida", "Histórico rodada por rodada", C_CMD, false},
        {"v16_history", "Salvar e Ir ao Menu", "Guarda a partida e volta à Home", C_AMBER, false},
        {"v16_exit", "Encerrar Partida", "Termina esta partida agora", C_SPY, true},
    };
    for (int i = 0; i < 5; i++) {
        int iy = py + 122 + i * 80;
        bool f = (g_pauseFocus == i);
        if (f) focusGlow(lx, iy, lw, 66, 14, items[i].danger ? C_SPY : C_FOCUS);
        Color bg = f ? (items[i].danger ? hex(UiTheme::HEX_VERMELHO_ESCURO_4F121C) : hex(UiTheme::HEX_AZUL_ESCURO_1B304D)) : hex(HEX_ROW_BG);
        Color bd = f ? (items[i].danger ? C_SPY : C_FOCUS) : C_BORDER;
        roundedRect(lx, iy, lw, 66, 14, bg, bd, f ? 3 : 1);
        drawSpriteTinted(items[i].ico, lx + 20, iy + 18, 30, 30, items[i].danger ? hex(HEX_SPY_TEXT) : (f ? C_FOCUS : C_TEXT2));
        drawText(g_fontUi800, items[i].label, 22, items[i].danger ? hex(HEX_SPY_TEXT) : C_TEXT, lx + 64, iy + 25);
        drawText(g_fontUi600, items[i].sub, 16, C_TEXT2, lx + 64, iy + 48);
        addHit(lx, iy, lw, 66, HIT_PAUSE_ITEM, i);
    }

    // Separador vertical
    setColor(C_BORDER);
    SDL_Rect sep{px + 566, py + 32, 2, ph - 64}; SDL_RenderFillRect(g_ren, &sep);

    // Coluna direita: STATUS DA PARTIDA
    int rx = px + 596, rw = 496;
    drawText(g_fontDisp800, "STATUS DA PARTIDA", 28, C_ACCENT, rx, py + 46);

    // Placar Azul × Vermelho
    roundedRect(rx, py + 82, rw, 114, 16, hex(HEX_HEADER), C_BORDER, 1);
    drawSpriteTinted("v16_shield", rx + 26, py + 114, 48, 48, C_ACCENT);
    drawText(g_fontUi800, "RESISTÊNCIA", 15, C_CMD, rx + 88, py + 118);
    drawText(g_fontDisp800, std::to_string(g_game.resistanceScore), 48, C_TEXT, rx + 88, py + 158);
    drawText(g_fontDisp800, "×", 34, C_MUTED, rx + rw / 2, py + 140, 1);
    drawSpriteTinted("v16_mask", rx + rw - 74, py + 114, 48, 48, hex(HEX_SPY_TEXT));
    drawText(g_fontUi800, "ESPIÕES", 15, hex(HEX_SPY_TEXT), rx + rw - 88, py + 118, 2);
    drawText(g_fontDisp800, std::to_string(g_game.spyScore), 48, C_TEXT, rx + rw - 88, py + 158, 2);

    // Linhas de status ao vivo (fontes maiores!)
    int nP = std::max(5, int(g_game.players.size()));
    game::MissionConfig mc; game::currentMissionConfig(g_game, mc);
    std::string ldr = (g_game.leaderIndex >= 0 && g_game.leaderIndex < int(g_game.players.size()))
        ? g_game.players[g_game.leaderIndex].name : "-";
    std::string rulesStr = std::string(g_game.mode == game::Mode::Classic ? "Clássico" : "Completo") +
                           " · " + std::to_string(nP) + " agentes";
    std::pair<std::string, std::string> rows[4] = {
        {"Rodada atual", "Rodada " + std::to_string(std::min(5, g_game.missionIndex + 1)) + " · equipe de " + std::to_string(mc.teamSize)},
        {"Rejeições seguidas", std::to_string(g_game.consecutiveRejections) + " de 5"},
        {"Líder da rodada", ldr},
        {"Regras ativas", rulesStr}
    };
    for (int r = 0; r < 4; r++) {
        int ry = py + 214 + r * 62;
        roundedRect(rx, ry, rw, 52, 12, hex(HEX_ROW_BG), C_BORDER, 1);
        drawText(g_fontUi600, rows[r].first, 17, C_TEXT2, rx + 18, ry + 26);
        drawText(g_fontUi800, rows[r].second, 18, C_TEXT, rx + rw - 18, ry + 26, 2);
    }

    roundedRect(rx, py + 472, rw, 54, 14, hex(HEX_GREEN_DEEP), C_GREEN, 1);
    drawSpriteTinted("v16_check", rx + 18, py + 487, 24, 24, hex(HEX_GREEN_ICON));
    drawText(g_fontUi700, "Partida salva automaticamente no SD", 17, hex(HEX_GREEN_TEXT), rx + 52, py + 499);

    // Linha discreta: onde fica o diagnostico local anonimo (so totais).
    {
        char diagLine[128];
        snprintf(diagLine, sizeof(diagLine),
                 "Diagnóstico local anônimo no SD: FPS médio %.0f · the-resistance-diagnostico.txt",
                 g_diag.fpsAvg());
        drawText(g_fontUi600, diagLine, 14, C_MUTED, lx, py + ph - 24);
    }
    drawFooter({{"D-Pad", "Escolher"}, {"A", "Confirmar"}, {"B", "Voltar ao jogo"}}, -1, 0.0);
}
