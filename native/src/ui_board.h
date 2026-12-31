// ui_board.h — MODO TABULEIRO (v0.16.0): o Switch deitado na mesa vira o
// tabuleiro físico. Cards dispostos ao redor do placar central (sem sobrepor
// botões, cartas ou rodapé em 5..10 jogadores), placar (tableau) no centro com
// trilha de missões + aviso 2× na M4 + trilha de rejeições, cartas de revelação
// dentro do tableau (com ícones reais v16_check/v16_x) e botões tocáveis.
#pragma once

static inline int boardAvatarIdx(int seat) {
    const auto& p = g_game.players[seat];
    return (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (seat % 18);
}

// Posição do card ao redor da mesa (sentido horário): topo, direita, base, esquerda.
// Garante zero sobreposição com o tableau central (332..948, 198..454),
// pílulas de topo (16..286 e 1004..1264) e rodapé (652..720) para 5..10 jogadores.
static inline void boardSeatRect(int seat, int n, int& x, int& y, int& w, int& h) {
    n = std::max(5, std::min(10, n));
    w = (n <= 6) ? 174 : (n <= 8 ? 160 : 146);
    h = (n <= 6) ? 172 : (n <= 8 ? 168 : 162);
    int gap = (n <= 6) ? 26 : (n <= 8 ? 20 : 14);

    // Distribuição horária equilibrada: topo, direita (1), base, esquerda (1).
    int topN = (n <= 6) ? 2 : (n <= 8 ? 3 : 4);
    int rightN = 1;
    int leftN = 1;
    int botN = std::max(1, n - topN - rightN - leftN);

    if (seat < topN) {
        int totalW = topN * w + (topN - 1) * gap;
        x = (W - totalW) / 2 + seat * (w + gap);
        y = 14;
    } else if (seat < topN + rightN) {
        x = W - 46 - w;
        y = 240;
    } else if (seat < topN + rightN + botN) {
        int bi = seat - topN - rightN;
        int rev = (botN - 1) - bi; // sentido horário: direita -> esquerda na base
        int totalW = botN * w + (botN - 1) * gap;
        x = (W - totalW) / 2 + rev * (w + gap);
        y = 468;
    } else {
        x = 46;
        y = 240;
    }
}

static inline void drawBoardTopActions(bool showDossier) {
    if (showDossier) {
        roundedRect(1000, 16, 126, 52, 26, hex(0x111926),
                    hex(UiTheme::HEX_ID_VOTOU), 2);
        drawSpriteTinted("v16_dossier", 1014, 30, 24, 24, hex(0x7DD3FC));
        drawText(g_fontDisp800, "DOSSIÊ", 23, hex(0xFFFFFF), 1082, 43, 1);
        addHit(1000, 16, 126, 52, HIT_HISTORY, 0);
    }
    roundedRect(1136, 16, 126, 52, 26, hex(0x111926),
                hex(UiTheme::HEX_ID_BORDA), 2);
    drawSpriteTinted("v16_exit", 1150, 31, 22, 22, C_TEXT2);
    drawText(g_fontDisp800, "PAUSA", 23, hex(0xFFFFFF), 1214, 43, 1);
    addHit(1136, 16, 126, 52, HIT_BOARD_PAUSE, 0);
}

static inline void drawBoardCard(int seat, double t, bool touchable) {
    using namespace game;
    int n = int(g_game.players.size());
    int x, y, w, h;
    boardSeatRect(seat, n, x, y, w, h);
    const auto& p = g_game.players[seat];
    bool inTeam = std::find(g_game.proposedTeam.begin(), g_game.proposedTeam.end(), seat) !=
                  g_game.proposedTeam.end();
    bool leader = seat == g_game.leaderIndex;
    bool focused = seat == g_gridFocus;
    PlayerBannerSpec banner;
    banner.kind = PlayerBannerKind::Square;
    banner.name = p.name;
    banner.avatarIdx = boardAvatarIdx(seat);
    banner.seatNum = seat + 1;
    banner.goldTag = leader;
    banner.border = inTeam ? hex(UiTheme::HEX_ID_APROVADO)
                    : leader ? hex(UiTheme::HEX_ID_DOURADO)
                    : hex(UiTheme::HEX_ID_BORDA);
    banner.borderW = (inTeam || leader) ? 4 : 3;
    banner.radius = 22;
    banner.focused = focused;
    banner.focusAccent = hex(UiTheme::HEX_ID_SELECIONANDO);
    banner.t = t;
    banner.pad = 3;
    banner.namePx = (n <= 6) ? 42 : (n <= 8 ? 38 : 34);
    banner.nameY = h - 26;
    banner.gradientH = 82;
    banner.topCol = hex(UiTheme::HEX_ID_FUNDO);
    banner.botCol = hex(UiTheme::HEX_ID_FUNDO_ESCURO);
    banner.state = inTeam ? CardState::Battle
                   : leader ? CardState::Leader : CardState::None;
    banner.extraLeaderCrown = (inTeam && leader);
    drawPlayerBanner(x, y, w, h, banner);
    if (touchable) addHit(x, y, w, h, HIT_GRID_CARD, seat);
}

// Placar central estilo tableau do jogo físico (332..948, 198..454):
// placar Azul × Vermelho nos cantos superiores, 5 missões grandes + selo 2×
// na M4 quando exigido, e trilha numerada de rejeições 1..5.
static inline void drawBoardTableauBox(const std::string& title, const std::string& sub,
                                       Color borderCol = hex(UiTheme::HEX_ID_BORDA)) {
    const int tw = 616, th = 256, tx = (W - tw) / 2, ty = 198;
    drawCardShadow(tx + 2, ty, tw, th, UiTheme::RADIUS_ID_CARD, 155, 10);
    roundedRectGrad(tx, ty, tw, th, UiTheme::RADIUS_ID_CARD,
                    hex(UiTheme::HEX_ID_FUNDO), hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                    borderCol, 3);
    // Mini placar colorido Azul × Vermelho nos cantos do tableau
    roundedRect(tx + 18, ty + 14, 92, 36, 18, hex(0x0B345C), hex(UiTheme::HEX_ID_VOTOU), 2);
    drawSpriteTinted("v16_shield", tx + 28, ty + 20, 24, 24, hex(0x7DD3FC));
    drawText(g_fontDisp800, std::to_string(g_game.resistanceScore) + "/3", 24, hex(0xFFFFFF), tx + 78, ty + 33, 1);

    roundedRect(tx + tw - 110, ty + 14, 92, 36, 18, hex(0x4A121B), hex(UiTheme::HEX_ID_ALVO), 2);
    drawSpriteTinted("v16_mask", tx + tw - 100, ty + 20, 24, 24, hex(0xFCA5A5));
    drawText(g_fontDisp800, std::to_string(g_game.spyScore) + "/3", 24, hex(0xFFFFFF), tx + tw - 50, ty + 33, 1);

    drawTextFit(g_fontDisp800, title, 40, hex(0xFFFFFF), W / 2, ty + 33, tw - 248, 1, 24);
    drawTextFit(g_fontDisp600, sub, 21, C_TEXT2, W / 2, ty + 66, tw - 44, 1, 16);
}

static inline void drawBoardTableau(const std::string& title, const std::string& sub,
                                    bool showRejectTrack = true) {
    using namespace game;
    const int tw = 616, tx = (W - tw) / 2, ty = 198;
    drawBoardTableauBox(title, sub);
    int n = int(g_game.players.size());
    for (int m = 0; m < 5; m++) {
        int cx = tx + 88 + m * 110, cy = ty + 132, r = 38;
        const auto& mr = g_game.missionResults[m];
        Color fill = hex(0x161E2B);
        Color ring = hex(UiTheme::HEX_ID_BORDA);
        if (mr.completed) {
            fill = mr.outcome == Faction::Resistance ? hex(0x0E4A8A)
                                                     : hex(0x991B1B);
            ring = mr.outcome == Faction::Resistance ? hex(UiTheme::HEX_ID_VOTOU)
                                                     : hex(UiTheme::HEX_ID_ALVO);
        } else if (m == g_game.missionIndex) {
            fill = hex(0x302816);
            ring = hex(UiTheme::HEX_ID_DOURADO);
        }
        fillCircle(cx, cy, r, ring);
        fillCircle(cx, cy, r - (m == g_game.missionIndex ? 4 : 3), fill);
        MissionConfig mc{};
        std::string label = "?";
        if (missionConfig(n, m, mc)) label = std::to_string(mc.teamSize);
        drawText(g_fontDisp800, label, 40, hex(0xFFFFFF), cx, cy - 2, 1);
        drawText(g_fontDisp700, "M" + std::to_string(m + 1), 17,
                 m == g_game.missionIndex ? hex(UiTheme::HEX_ID_SELECIONANDO) : C_TEXT2,
                 cx, cy + r + 14, 1);
        if (mc.failsRequired > 1) {
            roundedRect(cx + r - 20, cy - r - 4, 38, 22, 11,
                        hex(UiTheme::HEX_ID_ALVO), hex(0xFFFFFF), 1);
            drawText(g_fontDisp800, "2x", 16, hex(0xFFFFFF), cx + r - 1, cy - r + 7, 1);
        }
    }
    if (showRejectTrack) {
        int ry = ty + 224;
        drawText(g_fontDisp800, "REJEIÇÕES:", 19, C_TEXT2, tx + 118, ry, 2);
        for (int i = 0; i < 5; i++) {
            int cx = tx + 162 + i * 76;
            bool on = i < g_game.consecutiveRejections;
            fillCircle(cx, ry, 17, on ? hex(0xFCA5A5) : (i == 4 ? hex(UiTheme::HEX_ID_ALVO) : hex(UiTheme::HEX_ID_BORDA)));
            fillCircle(cx, ry, 14, on ? hex(UiTheme::HEX_ID_ALVO) : hex(0x111926));
            drawText(g_fontDisp800, std::to_string(i + 1), 20,
                     on ? hex(0xFFFFFF) : (i == 4 ? hex(0xFCA5A5) : C_TEXT2),
                     cx, ry + 1, 1);
        }
    }
}

static inline void drawBoardTable(double t, const std::string& title,
                                  const std::string& sub, bool touchable,
                                  bool showRejectTrack = true) {
    int n = int(g_game.players.size());
    drawBoardTableau(title, sub, showRejectTrack);
    for (int seat = 0; seat < n; seat++) drawBoardCard(seat, t, touchable);
}

// Verifica se algum humano já votou/selou carta na fase atual (para o título da cortina).
static inline bool boardHasPriorVoteInPhase() {
    using namespace game;
    if (g_game.phase == Phase::TeamVote) {
        for (int i = 0; i < int(g_game.players.size()); i++)
            if (!g_game.players[i].isBot && i < int(g_game.votes.size()) && g_game.votes[i] >= 0)
                return true;
    } else if (g_game.phase == Phase::MissionExecution) {
        for (int i = 0; i < int(g_game.missionQueue.size()); i++) {
            int pid = g_game.missionQueue[i];
            if (!g_game.players[pid].isBot && i < int(g_game.missionCards.size()) && g_game.missionCards[i] >= 0)
                return true;
        }
    }
    return false;
}

// Cortina entre votantes no aparelho único: confirmação neutra, igual dos
// dois lados; tocar no centro entrega a vez sem revelar o voto anterior.
static inline bool drawBoardCurtainIfNeeded(int activeSeat) {
    if (!g_boardMode || g_secretSimultaneous || activeSeat < 0) return false;
    if (g_boardCurtainSeat != activeSeat) {
        g_boardCurtainSeat = activeSeat;
        g_boardCurtain = true;
    }
    if (!g_boardCurtain) return false;
    bool hasPrior = boardHasPriorVoteInPhase();
    drawBoardTopActions(false);
    roundedRectGrad(190, 124, 900, 464, UiTheme::RADIUS_ID_CARD,
                    hex(UiTheme::HEX_ID_FUNDO), hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                    hex(UiTheme::HEX_ID_SELECIONANDO), 3);
    drawText(g_fontDisp800, hasPrior ? "CARTA SELADA" : "SUA VEZ — PRIVADO",
             40, hex(UiTheme::HEX_ID_SELECIONANDO), W / 2, 224, 1);
    drawTextFit(g_fontDisp800, "PASSE PARA " + g_game.players[activeSeat].name,
                64, C_TEXT, W / 2, 324, 840, 1, 40);
    drawText(g_fontUi700, "Toque aqui quando estiver pronto. Ninguém vê sua escolha.",
             24, C_TEXT2, W / 2, 424, 1);
    addHit(190, 124, 900, 464, HIT_BOARD_CURTAIN, 0);
    drawFooter({{"A", "Estou pronto"}, {"-", "Pausar"}}, 0, elapsedSec());
    return true;
}

// Metades gigantes tocáveis (voto da equipe e carta da missão). Estrutura
// idêntica dos dois lados; o toque vira (Y)/(A) e o fluxo secreto decide.
static inline void drawBoardHalves(const std::string& leftTitle,
                                   const std::string& rightTitle,
                                   Color leftCol,
                                   const std::string& header,
                                   const std::string& sub, double t) {
    drawBoardTopActions(true);
    drawTextFit(g_fontDisp800, header, 46, C_TEXT, W / 2, 54, 760, 1, 30);
    drawTextFit(g_fontUi700, sub, 22, C_TEXT2, W / 2, 98, 1100, 1, 17);
    const int hy = 136, hh = 468, hw = 596;
    roundedRectGrad(28, hy, hw, hh, UiTheme::RADIUS_ID_CARD,
                    leftCol, hex(UiTheme::HEX_ID_FUNDO_ESCURO), leftCol, 4);
    drawSpriteTinted("v16_check", 28 + hw / 2 - 70, hy + 72, 140, 140, C_TEXT);
    drawTextFit(g_fontDisp800, leftTitle, 84, C_TEXT, 28 + hw / 2, hy + 332, hw - 40, 1, 52);
    drawText(g_fontUi800, "toque nesta metade · (Y)", 22, C_TEXT, 28 + hw / 2, hy + 402, 1);
    addHit(28, hy, hw, hh, HIT_BOARD_Y, 0);

    Color rightCol = hex(UiTheme::HEX_ID_ALVO);
    roundedRectGrad(W - 28 - hw, hy, hw, hh, UiTheme::RADIUS_ID_CARD,
                    rightCol, hex(UiTheme::HEX_ID_FUNDO_ESCURO), rightCol, 4);
    drawSpriteTinted("v16_x", W - 28 - hw / 2 - 70, hy + 72, 140, 140, C_TEXT);
    drawTextFit(g_fontDisp800, rightTitle, 84, C_TEXT, W - 28 - hw / 2, hy + 332, hw - 40, 1, 52);
    drawText(g_fontUi800, "toque nesta metade · (A)", 22, C_TEXT, W - 28 - hw / 2, hy + 402, 1);
    addHit(W - 28 - hw, hy, hw, hh, HIT_BOARD_A, 0);
    drawFooter({{"Y", leftTitle}, {"A", rightTitle}, {"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
}

static void drawBoardGame(double t) {
    using namespace game;
    Phase ph = g_game.phase;
    if (g_preMatchSummary) {
        drawBoardTable(t, "CONFIRA A MESA",
                       std::to_string(g_game.players.size()) + " agentes ao redor do tabuleiro",
                       false, false);
        // Botão COMEÇAR dentro da faixa inferior do tableau (zero sobreposição com os cards!).
        roundedRect(W / 2 - 170, 392, 340, 48, 24, hex(UiTheme::HEX_ID_APROVADO),
                    hex(UiTheme::HEX_ID_APROVADO), 2);
        drawText(g_fontDisp800, "COMEÇAR PARTIDA", 30, C_TEXT, W / 2, 417, 1);
        addHit(W / 2 - 170, 392, 340, 48, HIT_MODAL_A, 0);
        drawFooter({{"A", "Começar"}, {"B", "Voltar"}}, 0, t);
        return;
    }
    if (ph == Phase::TeamProposal) {
        MissionConfig mc{}; currentMissionConfig(g_game, mc);
        std::string sub = "Líder " + g_game.players[g_game.leaderIndex].name +
            " · toque nos cards: " + std::to_string(g_game.proposedTeam.size()) +
            " de " + std::to_string(mc.teamSize) + " na equipe";
        drawBoardTable(t, "MONTE A EQUIPE", sub, true);
        drawBoardTopActions(true);
        bool full = int(g_game.proposedTeam.size()) == mc.teamSize;
        roundedRect(20, 18, 266, 52, 26,
                    full ? hex(UiTheme::HEX_ID_APROVADO) : hex(UiTheme::HEX_ID_CAPSULA_TOP),
                    full ? hex(UiTheme::HEX_ID_APROVADO) : hex(UiTheme::HEX_ID_BORDA), 2);
        drawText(g_fontDisp800, full ? "CONFIRMAR EQUIPE" : "ESCOLHA A EQUIPE",
                 26, C_TEXT, 153, 45, 1);
        addHit(20, 18, 266, 52, HIT_BOARD_PLUS, 0);
        drawFooter({{"A", "Tocar no card"}, {"+", "Confirmar"}, {"X", "Dossiê"}, {"-", "Pausar"}},
                   full ? 1 : 0, t);
        return;
    }
    if (ph == Phase::TeamVote) {
        if (g_game.voteBannerActive) {
            auto& vr = g_game.lastVoteResult;
            drawBoardTable(t, vr.approved ? "EQUIPE APROVADA!" : "EQUIPE REJEITADA!",
                           std::to_string(vr.approvals) + " aprovaram × " +
                           std::to_string(vr.rejections) + " rejeitaram", false);
            drawBoardTopActions(true);
            addHit(340, 202, 600, 250, HIT_MODAL_A, 0);
            drawFooter({{"A", vr.approved ? "Ir à missão" : "Próximo líder"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 0, t);
            return;
        }
        if (g_secretRoomVote) { drawTeamVotePhase(t); return; }
        int activeSeat = secretFallbackSeat();
        if (drawBoardCurtainIfNeeded(activeSeat)) return;
        std::string who = activeSeat >= 0 ? g_game.players[activeSeat].name + ", vote em segredo"
                                          : "Votem nos seus controles";
        drawBoardHalves(g_content.votoAprovar, g_content.votoRejeitar,
                        hex(UiTheme::HEX_ID_APROVADO),
                        "VOTAÇÃO DA EQUIPE", who + " · " + listNamesFull(g_game.proposedTeam), t);
        return;
    }
    if (ph == Phase::MissionExecution) {
        int activeSeat = secretFallbackSeat();
        if (drawBoardCurtainIfNeeded(activeSeat)) return;
        int sealed = 0;
        for (int c : g_game.missionCards) if (c >= 0) sealed++;
        std::string who = activeSeat >= 0 ? g_game.players[activeSeat].name + ", escolha sua carta"
                                          : "Escolham nos seus controles";
        drawBoardHalves(g_content.missaoSucesso, g_content.missaoSabotar,
                        hex(UiTheme::HEX_ID_VOTOU),
                        "CARTA DA MISSÃO",
                        who + " · " + std::to_string(sealed) + " de " +
                        std::to_string(g_game.missionQueue.size()) + " seladas", t);
        return;
    }
    if (ph == Phase::MissionReveal) {
        int nCards = int(g_game.missionRevealCards.size());
        MissionRevealStep st = updateMissionRevealState(t, nCards, false, 0, 0, 0);
        bool allShown = !st.shuffling && st.shown >= nCards;
        bool okMission = g_game.missionRevealOutcome == Faction::Resistance;
        std::string title = st.shuffling ? "EMBARALHANDO CARTAS..."
            : allShown ? (okMission ? "MISSÃO CUMPRIDA!" : "MISSÃO SABOTADA!")
                       : "REVELANDO CARTAS...";
        std::string sub = st.shuffling ? "Ordem 100% misturada — sigilo garantido"
            : allShown ? (std::to_string(g_game.missionRevealSabotages) +
                          (g_game.missionRevealSabotages == 1 ? " sabotagem revelada" : " sabotagens reveladas"))
                       : "As cartas da missão, embaralhadas";
        Color tabBd = allShown ? (okMission ? hex(UiTheme::HEX_ID_VOTOU) : hex(UiTheme::HEX_ID_ALVO))
                               : hex(UiTheme::HEX_ID_DOURADO);
        drawBoardTableauBox(title, sub, tabBd);
        // Cartas de revelação DENTRO do tableau central (zero sobreposição com cards da base!).
        const int cw = (nCards <= 4) ? 104 : 94;
        const int ch = 136;
        const int gap = (nCards <= 4) ? 18 : 14;
        int sx = (W - (nCards * cw + (nCards - 1) * gap)) / 2;
        int cy = 298;
        for (int i = 0; i < nCards; i++) {
            int x = sx + i * (cw + gap);
            bool shown = !st.shuffling && i < st.shown;
            bool ok = shown && g_game.missionRevealCards[i] == 1;
            Color topC = shown ? (ok ? hex(UiTheme::HEX_ID_VOTOU) : hex(UiTheme::HEX_ID_ALVO))
                               : hex(UiTheme::HEX_ID_CAPSULA_TOP);
            Color bdC  = shown ? (ok ? C_RES : C_SPY) : hex(UiTheme::HEX_ID_BORDA);
            roundedRectGrad(x, cy, cw, ch, 16, topC, hex(UiTheme::HEX_ID_FUNDO_ESCURO), bdC, 3);
            int icoSz = 52;
            drawSpriteTinted(shown ? (ok ? "v16_check" : "v16_x") : "v16_shield",
                             x + (cw - icoSz) / 2, cy + 24, icoSz, icoSz,
                             shown ? C_TEXT : C_ACCENT);
            drawTextFit(g_fontDisp800, shown ? (ok ? "SUCESSO" : "SABOTOU") : "SELADA",
                        20, shown ? C_TEXT : C_TEXT2, x + cw / 2, cy + 106, cw - 10, 1, 14);
        }
        int nPlayers = int(g_game.players.size());
        for (int seat = 0; seat < nPlayers; seat++) drawBoardCard(seat, t, false);
        drawBoardTopActions(true);
        if (allShown) addHit(340, 202, 600, 250, HIT_MODAL_A, 0);
        drawFooter({{"A", allShown ? "Continuar" : "Revelando..."}, {"X", "Dossiê"}, {"-", "Pausar"}},
                   allShown ? 0 : -1, t);
        return;
    }
    // Papel secreto, noite, tiro final e fim de jogo reusam as telas do
    // modo TV (cortina e toque já funcionam nelas).
    drawScoreBar(t);
    if (g_nightActive) { drawNightNarration(t); return; }
    if (ph == Phase::RoleReveal) { drawRoleRevealPhase(t); return; }
    if (ph == Phase::Assassination) { drawAssassinationPhase(t); return; }
    if (ph == Phase::GameOver) { drawGameOverPhase(t); return; }
    drawBoardTable(t, "TABULEIRO", "Preparando a mesa...", false);
}
