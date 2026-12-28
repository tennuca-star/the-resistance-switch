// ui_vote_execution.h — Votação + Execução — SEGREDO: VOTOU só, anti-entrega, modos de controle
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawTeamVotePhase(double t) {
    using namespace game;
    std::string teamNames = listNamesFull(g_game.proposedTeam);
    if (g_game.voteBannerActive) {
        auto& vr = g_game.lastVoteResult;
        std::string sub = std::to_string(vr.approvals) + " APROVARAM × " + std::to_string(vr.rejections) +
                          " REJEITARAM · EQUIPE: " + listNamesFull(vr.teamIds);
        drawImpactBanner(W / 2, 118, 960, 62, vr.approved ? BannerTone::Success : BannerTone::Fail,
                         vr.approved ? "EQUIPE APROVADA!" : "EQUIPE REJEITADA!", sub);
        drawPlayerGrid(-1, vr.teamIds, C_RES, {}, 196, t, 2);
        drawFooter({{"A", vr.approved ? "Ir à missão" : "Próximo líder"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 0, t);
        return;
    }
    if (g_secretRoomVote) {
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
        drawImpactBanner(W / 2, 118, 1100, 58, BannerTone::Success,
                         "VOTAÇÃO NA SALA",
                         g_game.consecutiveRejections >= 4
                             ? "ÚLTIMA CHANCE: se rejeitar, os Espiões vencem"
                             : "Aperte (A) em quem REJEITOU (joinha pra baixo), depois (+)");
        drawPlayerGrid(g_gridFocus, g_game.proposedTeam, C_RES, {}, 196, t, 2);
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Alternar voto"}, {"+", "Confirmar votos"}, {"X", "Dossiê"}}, -1, t);
        return;
    }
    bool liveMulti = g_secretSimultaneous;
    int activeSeat = secretFallbackSeat();
    if (activeSeat < 0 && !liveMulti && g_voteCursor < int(g_voteQueue.size())) activeSeat = g_voteQueue[g_voteCursor];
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
    drawImpactBanner(W / 2, 114, 1184, 58, BannerTone::Neutral, "VOTAÇÃO SECRETA", sub);

    // Cards VERTICAIS (fileira única, y=178..480) + 2 botões PROTAGONISTAS
    // GIGANTES (Y) APROVAR / (A) REJEITAR embaixo (y=492, h=150 -> 642,
    // acima do rodapé em 656). Estrutura idêntica dos dois lados: anti-entrega.
    drawPlayerGrid(-1, g_game.proposedTeam, C_RES, {}, UiTheme::VOTE_GRID_Y, t, 1, activeSeat);

    int optY = UiTheme::VOTE_CHOICE_Y, optH = UiTheme::VOTE_CHOICE_H, optW = 568;
    int lx = W / 2 - optW - 18, rx = W / 2 + 18;
    // Cartões de escolha (agrupamento único): (Y) aprova à esquerda, (A) rejeita à direita
    ChoiceCardSpec approve;
    approve.glyph = "Y"; approve.title = "APROVAR EQUIPE"; approve.sub = "Botão da esquerda, em segredo";
    approve.icon = "v16_check";
    approve.topCol = hex(UiTheme::HEX_VERDE_ESCURO_114E2F); approve.botCol = hex(UiTheme::HEX_VERDE_FUNDO_092918);
    approve.border = C_GREEN; approve.titleColor = hex(UiTheme::HEX_VERDE_CLARO_86EFAC);
    approve.subColor = C_TEXT2; approve.iconColor = hex(UiTheme::HEX_GREEN_ICON);
    drawChoiceCard(lx, optY, optW, optH, approve);

    ChoiceCardSpec reject;
    reject.glyph = "A"; reject.title = "REJEITAR EQUIPE"; reject.sub = "Botão da direita, em segredo";
    reject.icon = "v16_x";
    reject.topCol = hex(UiTheme::HEX_VERMELHO_ESCURO_57131F); reject.botCol = hex(UiTheme::HEX_VERMELHO_FUNDO_300A11);
    reject.border = C_SPY; reject.titleColor = hex(UiTheme::HEX_SPY_TEXT);
    reject.subColor = C_TEXT2; reject.iconColor = hex(UiTheme::HEX_SPY_TEXT);
    drawChoiceCard(rx, optY, optW, optH, reject);

    drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
    return;
}

static void drawMissionExecutionPhase(double t) {
    using namespace game;
    // v1.6: (Y) SUCESSO à esquerda, (A) SABOTAR à direita — 100% iguais para Resistência e Espiões, SEM cursor!
    bool liveMulti = g_secretSimultaneous;
    int activeSeat = secretFallbackSeat();
    if (activeSeat < 0 && !liveMulti && g_missionCursorUi < int(g_missionQueueUi.size())) activeSeat = g_missionQueueUi[g_missionCursorUi];
    int sealedCnt = 0;
    for (int c : g_game.missionCards) if (c >= 0) sealedCnt++;

    // Cabeçalho aberto sem faixa/caixa pesada (alinhado ao estilo de Convocação)
    std::string cntS = (activeSeat >= 0 && !liveMulti)
        ? (g_game.players[activeSeat].name + ", escolha sua carta em segredo · " +
           std::to_string(sealedCnt) + " de " + std::to_string(g_game.missionQueue.size()) + " cartas seladas")
        : (std::to_string(sealedCnt) + " DE " + std::to_string(g_game.missionQueue.size()) + " CARTAS SELADAS");
    drawImpactBanner(W / 2, 114, 960, 56, BannerTone::Neutral,
                     "EXECUÇÃO SECRETA DA MISSÃO", cntS);

    // Linha superior: cards proporcionais (drawAgentAvatarV16 — ZERO achatamento!) dos agentes na missão
    int qn = int(g_game.missionQueue.size());
    int gap = 18, cw = 188, ch = 210;
    int sx = centeredRowStartX(qn, cw, gap);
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

        // Banner vertical (agrupamento único): foto + degradê + nome gigante
        PlayerBannerSpec banner;
        banner.kind = PlayerBannerKind::Vertical;
        banner.name = p.name;
        banner.avatarIdx = avIdx;
        banner.alpha = alpha;
        banner.border = submitted ? C_GREEN : (isTurn ? C_FOCUS : C_BORDER);
        banner.borderW = 3;
        banner.radius = 16;
        banner.focused = isTurn;
        banner.t = t;
        banner.shadowAlpha = 125;
        banner.pad = 3;
        banner.namePx = 42; // nome protagonista, encolhe sem cortar
        banner.nameY = ch - 44;
        banner.gradientH = 92;
        drawPlayerBanner(x, y, cw, ch, banner);

        if (submitted) {
            SealSpec seal = sealTone(SealTone::SuccessDeep, "CARTA SELADA", "v16_check");
            seal.h = 32; seal.fontPx = 15; seal.minPx = 15;
            seal.iconDx = 12; seal.centerText = true; seal.centerTextDx = 10; seal.fitSlack = 0;
            drawSealBox(x + 10, y + 10, cw - 20, seal);
        } else if (isTurn) {
            SealSpec seal = sealTone(SealTone::Amber, liveMulti ? "VOTE AGORA!" : "SUA VEZ!", nullptr);
            seal.h = 32; seal.fontPx = 15; seal.minPx = 15;
            seal.centerText = true; seal.fitSlack = 0;
            drawSealBox(x + 16, y + 10, cw - 32, seal);
        }
        drawText(g_fontUi800, submitted ? "CONFIRMADO" : (isTurn ? "ESCOLHA ABAIXO" : "AGUARDANDO"),
                 15, submitted ? hex(UiTheme::HEX_GREEN_ICON) : (isTurn ? C_ACCENT : C_MUTED), x + cw / 2, y + ch - 16, 1);
    }

    // Cartas PROTAGONISTAS GIGANTES embaixo: (Y) SUCESSO e (A) SABOTAR — SEM cursor!
    int cardY = 404, cardH = 238, cardW = 556;
    int leftX = W / 2 - cardW - 22;
    int rightX = W / 2 + 22;

    // Mesma função, mesma estrutura dos dois lados (anti-entrega visual)
    ChoiceCardSpec success;
    success.kind = ChoiceCardKind::Large;
    success.glyph = "Y"; success.title = "SUCESSO"; success.sub = "APOIAR A MISSÃO";
    success.hint = "Enviar em segredo"; success.icon = "v16_check";
    success.topCol = hex(UiTheme::HEX_AZUL_ESCURO_113B66); success.botCol = hex(UiTheme::HEX_ART_BLUE_BOT);
    success.border = C_RES; success.titleColor = C_TEXT; success.subColor = C_CMD;
    success.iconColor = C_ACCENT; success.iconBoxFill = hex(UiTheme::HEX_RES_CHIP_BG); // opaco suave
    drawChoiceCard(leftX, cardY, cardW, cardH, success);

    ChoiceCardSpec sabotage;
    sabotage.kind = ChoiceCardKind::Large;
    sabotage.glyph = "A"; sabotage.title = "SABOTAR"; sabotage.sub = "FRACASSAR A MISSÃO";
    sabotage.hint = "Enviar em segredo"; sabotage.icon = "v16_x";
    sabotage.topCol = hex(UiTheme::HEX_VERMELHO_ESCURO_52131E); sabotage.botCol = hex(UiTheme::HEX_VERMELHO_FUNDO_2E0A11);
    sabotage.border = C_SPY; sabotage.titleColor = C_TEXT; sabotage.subColor = hex(UiTheme::HEX_SPY_TEXT);
    sabotage.iconColor = hex(UiTheme::HEX_SPY_TEXT); sabotage.iconBoxFill = hex(UiTheme::HEX_SPY_CHIP_BG); // opaco suave
    drawChoiceCard(rightX, cardY, cardW, cardH, sabotage);

    drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
    return;
}
