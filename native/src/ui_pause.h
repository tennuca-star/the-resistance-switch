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
    setColor({4, 7, 11, 232}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);

    int px = 64, py = 46, pw = 1152, ph = 588;
    drawCardShadow(px + 2, py, pw, ph, 26, 180, 12);
    roundedRectGrad(px, py, pw, ph, 26, hex(HEX_ID_FUNDO), hex(HEX_ID_FUNDO_ESCURO), hex(HEX_ID_BORDA), 3);

    // Coluna esquerda: JOGO PAUSADO + 6 opções grandes (inclui Controles ao vivo sem perder a partida!)
    int lx = px + 34, lw = 516;
    drawText(g_fontDisp800, "JOGO PAUSADO", 46, hex(0xFFFFFF), lx, py + 40);
    drawText(g_fontDisp600, "Respire, ajuste os controles ou confira o placar.", 21, C_TEXT2, lx, py + 76);

    struct PItem { const char* ico; const char* label; const char* sub; Color acc; bool danger; };
    PItem items[6] = {
        {"v16_play", "Continuar Partida", "Voltar imediatamente para a rodada", hex(HEX_ID_APROVADO), false},
        {"v16_eye", "Esqueci meu Papel", "Rever seu papel em segredo", hex(HEX_ID_VOTOU), false},
        {"v16_dossier", "Dossiê da Partida", "Histórico completo rodada por rodada", hex(HEX_ID_PROX_LIDER), false},
        {"v16_gamepads", "Central de Controles", "Ver, testar e trocar controles sem perder o jogo", hex(HEX_ID_DOURADO), false},
        {"v16_history", "Salvar e Ir ao Menu", "Guarda a partida e volta à tela inicial", hex(HEX_ID_SELECIONANDO), false},
        {"v16_exit", "Encerrar Partida", "Termina esta partida agora", hex(HEX_ID_ALVO), true},
    };
    for (int i = 0; i < 6; i++) {
        int iy = py + 104 + i * 74;
        bool f = (g_pauseFocus == i);
        if (f) focusGlow(lx, iy, lw, 64, 16, items[i].danger ? hex(HEX_ID_ALVO) : hex(HEX_ID_SELECIONANDO), elapsedSec());
        Color bg = f ? (items[i].danger ? hex(0x4A121B) : hex(0x132238)) : hex(0x0B111C);
        Color bd = f ? (items[i].danger ? hex(HEX_ID_ALVO) : hex(HEX_ID_SELECIONANDO)) : hex(0x313842);
        roundedRect(lx, iy, lw, 64, 16, bg, bd, f ? 3 : 2);
        drawSpriteTinted(items[i].ico, lx + 18, iy + 17, 30, 30,
                         items[i].danger ? hex(0xFCA5A5) : (f ? items[i].acc : C_TEXT2));
        drawText(g_fontDisp800, items[i].label, 27, items[i].danger ? hex(0xFCA5A5) : hex(0xFFFFFF), lx + 62, iy + 23);
        drawText(g_fontDisp600, items[i].sub, 18, C_TEXT2, lx + 62, iy + 48);
        addHit(lx, iy, lw, 64, HIT_PAUSE_ITEM, i);
    }

    // Separador vertical
    setColor(hex(0x313842));
    SDL_Rect sep{px + 576, py + 28, 2, ph - 56}; SDL_RenderFillRect(g_ren, &sep);

    // Coluna direita: STATUS DA PARTIDA
    int rx = px + 604, rw = 514;
    drawText(g_fontDisp800, "STATUS DA PARTIDA", 32, hex(HEX_ID_DOURADO), rx, py + 40);

    // Placar Azul × Vermelho
    roundedRectGrad(rx, py + 76, rw, 122, 18, hex(0x0A1220), hex(0x060B11), hex(0x313842), 2);
    drawSpriteTinted("v16_shield", rx + 24, py + 112, 52, 52, hex(HEX_ID_VOTOU));
    drawText(g_fontDisp800, "RESISTÊNCIA", 20, hex(0x93C5FD), rx + 88, py + 112);
    drawText(g_fontDisp800, std::to_string(g_game.resistanceScore), 54, hex(0xFFFFFF), rx + 88, py + 158);
    drawText(g_fontDisp800, "×", 38, C_MUTED, rx + rw / 2, py + 138, 1);
    drawSpriteTinted("v16_mask", rx + rw - 76, py + 112, 52, 52, hex(HEX_ID_ALVO));
    drawText(g_fontDisp800, "ESPIÕES", 20, hex(0xFCA5A5), rx + rw - 88, py + 112, 2);
    drawText(g_fontDisp800, std::to_string(g_game.spyScore), 54, hex(0xFFFFFF), rx + rw - 88, py + 158, 2);

    // Linhas de status ao vivo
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
        int ry = py + 216 + r * 66;
        roundedRect(rx, ry, rw, 56, 14, hex(0x0B111C), hex(0x313842), 1);
        drawText(g_fontDisp600, rows[r].first, 21, C_TEXT2, rx + 18, ry + 29);
        drawText(g_fontDisp800, rows[r].second, 23, hex(0xFFFFFF), rx + rw - 18, ry + 29, 2);
    }

    roundedRect(rx, py + 486, rw, 54, 14, hex(0x16312D), hex(HEX_ID_APROVADO), 2);
    drawSpriteTinted("v16_check", rx + 18, py + 501, 24, 24, hex(HEX_ID_APROVADO));
    drawText(g_fontDisp700, "Partida salva automaticamente no cartão SD", 21, hex(0x86EFAC), rx + 52, py + 514);

    // Linha discreta: diagnóstico local
    {
        char diagLine[128];
        snprintf(diagLine, sizeof(diagLine),
                 "Diagnóstico local no SD: FPS médio %.0f · the-resistance-diagnostico.txt",
                 g_diag.fpsAvg());
        drawText(g_fontUi600, diagLine, 14, C_MUTED, lx, py + ph - 22);
    }
    drawFooter({{"D-Pad", "Escolher"}, {"A", "Confirmar"}, {"B", "Voltar ao jogo"}}, 1, elapsedSec());
}
