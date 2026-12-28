// ui_vote_execution.h — Votação + Execução — SEGREDO: VOTOU só, anti-entrega, modos de controle
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawTeamVotePhase(double t) {
    using namespace game;
    std::string teamNames = listNamesFull(g_game.proposedTeam);
    if (g_game.voteBannerActive) {
        auto& vr = g_game.lastVoteResult;
        Color barBg = vr.approved ? hex(UiTheme::HEX_VERDE_FUNDO_0C3520, 245) : hex(UiTheme::HEX_SPY_DEEP, 245);
        Color barCol = vr.approved ? C_GREEN : C_SPY;
        std::string sub = std::to_string(vr.approvals) + " APROVARAM × " + std::to_string(vr.rejections) +
                          " REJEITARAM · EQUIPE: " + listNamesFull(vr.teamIds);
        drawImpactBanner(W / 2, 118, 960, 62, barBg, barCol,
                         vr.approved ? "EQUIPE APROVADA!" : "EQUIPE REJEITADA!", sub);
        drawPlayerGrid(-1, vr.teamIds, C_RES, {}, 196, t, 2);
        drawFooter({{"A", vr.approved ? "Ir à missão" : "Próximo líder"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 0, t);
        return;
    }
    if (g_voteStyle == 0 && !(g_controlMode > 0 && g_vib.connectedCount() >= 2)) {
        double el = std::max(0.0, t - g_phaseStart);
        if (!g_roomVoteReady && el < 2.6) {
            int step = int(el / 0.65);
            if (step != g_roomVoteCountBeep) {
                g_roomVoteCountBeep = step;
                if (step < 3) { g_sfx.play(Sfx::Tick); g_vib.pulseAll(VibPattern::Short); }
                else { g_sfx.play(Sfx::Convoke); g_vib.pulseAll(VibPattern::Double); }
            }
            roundedRectGrad(220, 154, 840, 446, 20, hex(UiTheme::HEX_AZUL_ESCURO_1C2C46), hex(UiTheme::HEX_AZUL_FUNDO_111D2F), step >= 3 ? C_GREEN : C_FOCUS, 2);
            drawText(g_fontUi800, "VOTAÇÃO AO VIVO NA SALA — PREPARE O JOINHA!", 20, C_TEXT2, W / 2, 212, 1);
            drawText(g_fontUi800, "Equipe: " + teamNames, 22, C_ACCENT, W / 2, 258, 1);
            const char* big = step == 0 ? "3" : (step == 1 ? "2" : (step == 2 ? "1" : "VOTEM AGORA!"));
            drawText(g_fontDisp800, big, step >= 3 ? 64 : 116, step >= 3 ? C_GREEN : C_FOCUS, W / 2, 390, 1);
            drawText(g_fontUi600, "Joinha pra cima = APROVA   ·   Joinha pra baixo = REJEITA", 19, C_TEXT2, W / 2, 524, 1);
            drawFooter({{"A", "Pular contagem"}, {"-", "Pausar"}}, 0, t);
            return;
        }
        g_roomVoteReady = true;
        drawImpactBanner(W / 2, 118, 1100, 58, hex(UiTheme::HEX_AZUL_FUNDO_141F31, 245), C_GREEN,
                         "VOTAÇÃO NA SALA",
                         g_game.consecutiveRejections >= 4
                             ? "ÚLTIMA CHANCE: se rejeitar, os Espiões vencem"
                             : "Aperte (A) em quem REJEITOU (joinha pra baixo), depois (+)");
        drawPlayerGrid(g_gridFocus, g_game.proposedTeam, C_RES, {}, 196, t, 2);
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Alternar voto"}, {"+", "Confirmar votos"}, {"X", "Dossiê"}}, -1, t);
        return;
    }
    bool liveMulti = (g_controlMode > 0 && g_vib.connectedCount() >= 2);
    int activeSeat = (!liveMulti && g_voteCursor < int(g_voteQueue.size())) ? g_voteQueue[g_voteCursor] : -1;
    int doneCnt = 0;
    for (int v : g_game.votes) if (v >= 0) doneCnt++;
    std::string sub;
    if (g_game.consecutiveRejections >= 4)
        sub = "ÚLTIMA CHANCE: se rejeitar, os Espiões vencem · Equipe: " + teamNames;
    else if (activeSeat >= 0)
        sub = g_game.players[activeSeat].name + ", aprove ou rejeite a equipe: " + teamNames +
              " · " + std::to_string(doneCnt) + " de " + std::to_string(g_game.players.size()) + " já votaram";
    else
        sub = "EQUIPE: " + teamNames + " · " + std::to_string(doneCnt) + " DE " +
              std::to_string(g_game.players.size()) + " JÁ VOTARAM";
    drawImpactBanner(W / 2, 114, 1184, 58, hex(UiTheme::HEX_AZUL_FUNDO_16233A, 245), C_ACCENT, "VOTAÇÃO SECRETA", sub);

    // Cards HORIZONTAIS + 2 botões PROTAGONISTAS GIGANTES (Y) APROVAR / (A) REJEITAR embaixo!
    drawPlayerGrid(-1, g_game.proposedTeam, C_RES, {}, 182, t, 1, activeSeat);

    int optY = 510, optH = 138, optW = 568;
    int lx = W / 2 - optW - 18, rx = W / 2 + 18;
    // Esquerda: (Y) APROVAR (Verde)
    roundedRectGrad(lx, optY, optW, optH, 20, hex(UiTheme::HEX_VERDE_ESCURO_114E2F), hex(UiTheme::HEX_VERDE_FUNDO_092918), C_GREEN, 3);
    drawGlyph(lx + 42, optY + optH / 2, "Y");
    drawText(g_fontDisp800, "APROVAR EQUIPE", 50, hex(UiTheme::HEX_VERDE_CLARO_86EFAC), lx + 92, optY + 46);
    drawText(g_fontUi700, "Aperte (Y) em segredo", 19, C_TEXT2, lx + 92, optY + 90);
    drawSpriteTinted("v16_check", lx + optW - 82, optY + 35, 58, 58, hex(UiTheme::HEX_GREEN_ICON));

    // Direita: (A) REJEITAR (Vermelho)
    roundedRectGrad(rx, optY, optW, optH, 20, hex(UiTheme::HEX_VERMELHO_ESCURO_57131F), hex(UiTheme::HEX_VERMELHO_FUNDO_300A11), C_SPY, 3);
    drawGlyph(rx + 42, optY + optH / 2, "A");
    drawText(g_fontDisp800, "REJEITAR EQUIPE", 50, hex(UiTheme::HEX_SPY_TEXT), rx + 92, optY + 46);
    drawText(g_fontUi700, "Aperte (A) em segredo", 19, C_TEXT2, rx + 92, optY + 90);
    drawSpriteTinted("v16_x", rx + optW - 82, optY + 35, 58, 58, hex(UiTheme::HEX_SPY_TEXT));

    drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
    return;
}

static void drawMissionExecutionPhase(double t) {
    using namespace game;
    // v1.6: (Y) SUCESSO à esquerda, (A) SABOTAR à direita — 100% iguais para Resistência e Espiões, SEM cursor!
    bool liveMulti = (g_controlMode == 1 && g_vib.connectedCount() >= 2);
    int activeSeat = (!liveMulti && g_missionCursorUi < int(g_missionQueueUi.size())) ? g_missionQueueUi[g_missionCursorUi] : -1;
    int sealedCnt = 0;
    for (int c : g_game.missionCards) if (c >= 0) sealedCnt++;

    // Cabeçalho aberto sem faixa/caixa pesada (alinhado ao estilo de Convocação)
    std::string cntS = (activeSeat >= 0 && !liveMulti)
        ? (g_game.players[activeSeat].name + ", escolha sua carta em segredo · " +
           std::to_string(sealedCnt) + " de " + std::to_string(g_game.missionQueue.size()) + " cartas seladas")
        : (std::to_string(sealedCnt) + " DE " + std::to_string(g_game.missionQueue.size()) + " CARTAS SELADAS");
    drawImpactBanner(W / 2, 114, 960, 56, hex(UiTheme::HEX_PANEL_DARK, 244), C_ACCENT,
                     "EXECUÇÃO SECRETA DA MISSÃO", cntS);

    // Linha superior: cards proporcionais (drawAgentAvatarV16 — ZERO achatamento!) dos agentes na missão
    int qn = int(g_game.missionQueue.size());
    int gap = 18, cw = 188, ch = 210;
    int totalW = qn * cw + std::max(0, qn - 1) * gap;
    int sx = (W - totalW) / 2;
    int cyTop = 182;

    for (int i = 0; i < qn; i++) {
        int seat = g_game.missionQueue[i];
        const auto& p = g_game.players[seat];
        int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (seat % 10);
        bool submitted = (g_game.missionCards[i] >= 0);
        bool isTurn = (seat == activeSeat) || (liveMulti && !submitted && !p.isBot);
        int x = sx + i * (cw + gap);
        int y = cyTop + (isTurn ? -6 : 0);
        Uint8 alpha = (submitted || isTurn) ? 255 : 190;

        if (isTurn) focusGlow(x, y, cw, ch, 16, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, cw, ch, 16, {0, 0, 0, 125}, {0, 0, 0, 0}, 0);

        Color bd = submitted ? C_GREEN : (isTurn ? C_FOCUS : C_BORDER);
        roundedRectGrad(x, y, cw, ch, 16, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), bd, 3, alpha);
        drawAgentAvatarV16(x + 3, y + 3, cw - 6, ch - 6, p.name, 0, alpha, false, avIdx);

        // Degradê escuro na base para o NOME GIGANTE
        for (int gy = 0; gy < 92; gy += 4) {
            float k = float(gy) / 92.0f;
            setColor({5, 8, 14, Uint8(k * k * 245)});
            SDL_Rect st{x + 3, y + ch - 3 - 92 + gy, cw - 6, 4};
            SDL_RenderFillRect(g_ren, &st);
        }

        if (submitted) {
            roundedRect(x + 10, y + 10, cw - 20, 32, 8, hex(UiTheme::HEX_VERDE_FUNDO_0A3D22, 245), C_GREEN, 2);
            drawSpriteTinted("v16_check", x + 22, y + 18, 16, 16, hex(UiTheme::HEX_GREEN_ICON));
            drawText(g_fontUi800, "CARTA SELADA", 15, hex(UiTheme::HEX_GREEN_TEXT), x + cw / 2 + 10, y + 27, 1);
        } else if (isTurn) {
            roundedRect(x + 16, y + 10, cw - 32, 32, 8, hex(UiTheme::HEX_AMARELO_FUNDO_2A2008, 248), C_AMBER, 2);
            drawText(g_fontUi800, liveMulti ? "VOTE AGORA!" : "SUA VEZ!", 15, hex(UiTheme::HEX_AMBER_TEXT), x + cw / 2, y + 27, 1);
        }

        drawPlayerName(p.name, 36, C_TEXT, x + cw / 2, y + ch - 44, cw - 16, 1);
        drawText(g_fontUi800, submitted ? "CONFIRMADO" : (isTurn ? "ESCOLHA ABAIXO" : "AGUARDANDO"),
                 15, submitted ? hex(UiTheme::HEX_GREEN_ICON) : (isTurn ? C_ACCENT : C_MUTED), x + cw / 2, y + ch - 16, 1);
    }

    // Cartas PROTAGONISTAS GIGANTES embaixo: (Y) SUCESSO e (A) SABOTAR — SEM cursor!
    int cardY = 404, cardH = 238, cardW = 556;
    int leftX = W / 2 - cardW - 22;
    int rightX = W / 2 + 22;

    roundedRectGrad(leftX, cardY, cardW, cardH, 20, hex(UiTheme::HEX_AZUL_ESCURO_113B66), hex(UiTheme::HEX_ART_BLUE_BOT), C_RES, 3);
    roundedRect(leftX + 28, cardY + 52, 132, 132, 24, {46, 155, 255, 45}, C_RES, 2);
    drawSpriteTinted("v16_check", leftX + 52, cardY + 76, 84, 84, C_ACCENT);
    drawText(g_fontDisp800, "SUCESSO", 56, C_TEXT, leftX + 184, cardY + 72);
    drawText(g_fontUi700, "APOIAR A MISSÃO", 20, C_CMD, leftX + 184, cardY + 120);
    drawGlyph(leftX + 196, cardY + 174, "Y");
    drawText(g_fontUi700, "Enviar em segredo", 19, C_TEXT2, leftX + 236, cardY + 175);

    roundedRectGrad(rightX, cardY, cardW, cardH, 20, hex(UiTheme::HEX_VERMELHO_ESCURO_52131E), hex(UiTheme::HEX_VERMELHO_FUNDO_2E0A11), C_SPY, 3);
    roundedRect(rightX + 28, cardY + 52, 132, 132, 24, {224, 51, 63, 45}, C_SPY, 2);
    drawSpriteTinted("v16_x", rightX + 52, cardY + 76, 84, 84, hex(UiTheme::HEX_SPY_TEXT));
    drawText(g_fontDisp800, "SABOTAR", 56, C_TEXT, rightX + 184, cardY + 72);
    drawText(g_fontUi700, "FRACASSAR A MISSÃO", 20, hex(UiTheme::HEX_SPY_TEXT), rightX + 184, cardY + 120);
    drawGlyph(rightX + 196, cardY + 174, "A");
    drawText(g_fontUi700, "Enviar em segredo", 19, C_TEXT2, rightX + 236, cardY + 175);

    drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
    return;
}
