// ui_board.h — MODO TABULEIRO (v0.15.0): o Switch deitado na mesa vira o
// tabuleiro físico. Cards ao redor da mesa, placar (tableau) no centro com
// trilha de missões + trilha de rejeições, fichas de líder/equipe e cartas
// gigantes de voto/missão tocáveis. Mesma máquina de estados do modo TV:
// aqui só muda o desenho e os alvos de toque. Ver docs/MODO_TABULEIRO.md.
#pragma once

static inline int boardAvatarIdx(int seat) {
    const auto& p = g_game.players[seat];
    return (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (seat % 18);
}

// Posição do card na mesa: elipse ao redor do placar central.
static inline void boardSeatRect(int seat, int n, int& x, int& y, int& w, int& h) {
    w = n <= 6 ? 176 : (n <= 8 ? 156 : 138);
    h = n <= 6 ? 196 : (n <= 8 ? 176 : 158);
    double ang = -3.14159265 / 2.0 + 2.0 * 3.14159265 * seat / std::max(1, n);
    double cx = W / 2.0 + std::cos(ang) * 512.0;
    double cy = 352.0 + std::sin(ang) * 208.0;
    x = int(cx - w / 2); y = int(cy - h / 2);
    x = std::max(14, std::min(W - w - 14, x));
    y = std::max(14, std::min(H - h - 14, y));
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
    banner.kind = PlayerBannerKind::Vertical;
    banner.name = p.name;
    banner.avatarIdx = boardAvatarIdx(seat);
    banner.seatNum = seat + 1;
    banner.border = inTeam ? hex(UiTheme::HEX_ID_APROVADO)
                    : leader ? hex(UiTheme::HEX_ID_DOURADO)
                    : hex(UiTheme::HEX_ID_BORDA);
    banner.borderW = (inTeam || leader) ? 5 : 3;
    banner.radius = 22;
    banner.focused = focused;
    banner.focusAccent = hex(UiTheme::HEX_ID_SELECIONANDO);
    banner.t = t;
    banner.pad = 3;
    banner.namePx = 40;
    banner.nameY = h - 34;
    banner.gradientH = 84;
    banner.topCol = hex(UiTheme::HEX_ID_FUNDO);
    banner.botCol = hex(UiTheme::HEX_ID_FUNDO_ESCURO);
    banner.state = inTeam ? CardState::Battle
                   : leader ? CardState::Leader : CardState::None;
    drawPlayerBanner(x, y, w, h, banner);
    if (leader) {
        roundedRect(x + w / 2 - 52, y + 6, 104, 30, 15,
                    hex(UiTheme::HEX_ID_DOURADO), hex(UiTheme::HEX_ID_LIDER_FIM), 2);
        drawText(g_fontDisp800, "LÍDER", 20, hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                 x + w / 2, y + 22, 1);
    }
    if (touchable) addHit(x, y, w, h, HIT_GRID_CARD, seat);
}

// Placar central estilo tableau do jogo físico: 5 missões (tamanho da
// equipe dentro), marcadores azul/vermelho e trilha de rejeições 0..5.
static inline void drawBoardTableau(const std::string& title, const std::string& sub) {
    using namespace game;
    const int tw = 520, th = 300, tx = (W - tw) / 2, ty = 218;
    roundedRectGrad(tx, ty, tw, th, UiTheme::RADIUS_ID_CARD,
                    hex(UiTheme::HEX_ID_FUNDO), hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                    hex(UiTheme::HEX_ID_BORDA), 3);
    drawTextFit(g_fontDisp800, title, 44, C_TEXT, W / 2, ty + 44, tw - 40, 1, 30);
    drawTextFit(g_fontUi700, sub, 21, C_TEXT2, W / 2, ty + 82, tw - 40, 1, 17);
    int n = int(g_game.players.size());
    for (int m = 0; m < 5; m++) {
        int cx = tx + 78 + m * 92, cy = ty + 152, r = 38;
        const auto& mr = g_game.missionResults[m];
        Color fill = hex(UiTheme::HEX_ID_CAPSULA_BOT);
        Color ring = hex(UiTheme::HEX_ID_BORDA);
        if (mr.completed) {
            fill = mr.outcome == Faction::Resistance ? hex(UiTheme::HEX_ID_VOTOU)
                                                     : hex(UiTheme::HEX_ID_ALVO);
            ring = fill;
        } else if (m == g_game.missionIndex) {
            ring = hex(UiTheme::HEX_ID_DOURADO);
        }
        fillCircle(cx, cy, r, fill);
        strokeCircle(cx, cy, r, m == g_game.missionIndex ? 5 : 3, ring);
        MissionConfig mc;
        std::string label = "?";
        // tamanho da equipe da missão m para n jogadores
        static const int kTeam[6][5] = {{2,3,2,3,3},{2,3,4,3,4},{2,3,3,4,4},
                                        {3,4,4,5,5},{3,4,4,5,5},{3,4,4,5,5}};
        if (n >= 5 && n <= 10) label = std::to_string(kTeam[n - 5][m]);
        drawText(g_fontDisp800, label, 40, C_TEXT, cx, cy + 2, 1);
        drawText(g_fontUi800, "M" + std::to_string(m + 1), 17, C_TEXT2, cx, cy + r + 18, 1);
    }
    // Trilha de rejeições: 5 casas, acende conforme as equipes rejeitadas.
    drawText(g_fontUi800, "EQUIPES REJEITADAS", 18, C_TEXT2, W / 2, ty + 232, 1);
    for (int i = 0; i < 5; i++) {
        int cx = W / 2 - 104 + i * 52, cy = ty + 264;
        bool on = i < g_game.consecutiveRejections;
        fillCircle(cx, cy, 17, on ? hex(UiTheme::HEX_ID_ALVO)
                                  : hex(UiTheme::HEX_ID_CAPSULA_TOP));
        strokeCircle(cx, cy, 17, 2, on ? hex(UiTheme::HEX_ID_ALVO)
                                       : hex(UiTheme::HEX_ID_BORDA));
        if (i == 4) drawText(g_fontDisp800, "5", 20, C_TEXT, cx, cy + 1, 1);
    }
}

static inline void drawBoardTable(double t, const std::string& title,
                                  const std::string& sub, bool touchable) {
    int n = int(g_game.players.size());
    drawBoardTableau(title, sub);
    for (int seat = 0; seat < n; seat++) drawBoardCard(seat, t, touchable);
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
    roundedRectGrad(190, 130, 900, 460, UiTheme::RADIUS_ID_CARD,
                    hex(UiTheme::HEX_ID_FUNDO), hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                    hex(UiTheme::HEX_ID_SELECIONANDO), 3);
    drawText(g_fontDisp800, "CARTA SELADA", 40, hex(UiTheme::HEX_ID_SELECIONANDO),
             W / 2, 240, 1);
    drawTextFit(g_fontDisp800, "PASSE PARA " + g_game.players[activeSeat].name,
                64, C_TEXT, W / 2, 330, 840, 1, 40);
    drawText(g_fontUi700, "Toque aqui quando estiver pronto. Ninguém vê seu voto.",
             24, C_TEXT2, W / 2, 430, 1);
    addHit(190, 130, 900, 460, HIT_BOARD_CURTAIN, 0);
    drawFooter({{"A", "Estou pronto"}, {"-", "Pausar"}}, 0, elapsedSec());
    return true;
}

// Metades gigantes tocáveis (voto da equipe e carta da missão). Estrutura
// idêntica dos dois lados; o toque vira (Y)/(A) e o fluxo secreto decide.
static inline void drawBoardHalves(const std::string& leftTitle,
                                   const std::string& rightTitle,
                                   const std::string& header,
                                   const std::string& sub, double t) {
    drawTextFit(g_fontDisp800, header, 46, C_TEXT, W / 2, 58, 1100, 1, 32);
    drawTextFit(g_fontUi700, sub, 23, C_TEXT2, W / 2, 104, 1100, 1, 18);
    const int hy = 140, hh = 452, hw = 596;
    roundedRectGrad(28, hy, hw, hh, UiTheme::RADIUS_ID_CARD,
                    hex(UiTheme::HEX_ID_APROVADO), hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                    hex(UiTheme::HEX_ID_APROVADO), 4);
    drawSpriteTinted("v16_check", 28 + hw / 2 - 70, hy + 70, 140, 140, C_TEXT);
    drawTextFit(g_fontDisp800, leftTitle, 84, C_TEXT, 28 + hw / 2, hy + 330, hw - 40, 1, 52);
    drawText(g_fontUi800, "toque nesta metade · (Y)", 22, C_TEXT, 28 + hw / 2, hy + 398, 1);
    addHit(28, hy, hw, hh, HIT_BOARD_Y, 0);
    roundedRectGrad(W - 28 - hw, hy, hw, hh, UiTheme::RADIUS_ID_CARD,
                    hex(UiTheme::HEX_ID_ALVO), hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                    hex(UiTheme::HEX_ID_ALVO), 4);
    drawSpriteTinted("v16_x", W - 28 - hw / 2 - 70, hy + 70, 140, 140, C_TEXT);
    drawTextFit(g_fontDisp800, rightTitle, 84, C_TEXT, W - 28 - hw / 2, hy + 330, hw - 40, 1, 52);
    drawText(g_fontUi800, "toque nesta metade · (A)", 22, C_TEXT, W - 28 - hw / 2, hy + 398, 1);
    addHit(W - 28 - hw, hy, hw, hh, HIT_BOARD_A, 0);
    drawFooter({{"Y", leftTitle}, {"A", rightTitle}, {"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
}

static void drawBoardGame(double t) {
    using namespace game;
    Phase ph = g_game.phase;
    if (g_preMatchSummary) {
        drawBoardTable(t, "CONFIRA A MESA",
                       std::to_string(g_game.players.size()) + " agentes ao redor do tabuleiro",
                       false);
        roundedRect(W / 2 - 220, 612, 440, 72, 36, hex(UiTheme::HEX_ID_APROVADO),
                    hex(UiTheme::HEX_ID_APROVADO), 2);
        drawText(g_fontDisp800, "COMEÇAR", 40, C_TEXT, W / 2, 649, 1);
        addHit(W / 2 - 220, 612, 440, 72, HIT_MODAL_A, 0);
        return;
    }
    if (ph == Phase::TeamProposal) {
        MissionConfig mc; currentMissionConfig(g_game, mc);
        std::string sub = "Líder " + g_game.players[g_game.leaderIndex].name +
            " · toque nos cards: " + std::to_string(g_game.proposedTeam.size()) +
            " de " + std::to_string(mc.teamSize) + " na equipe";
        drawBoardTable(t, "MONTE A EQUIPE", sub, true);
        bool full = int(g_game.proposedTeam.size()) == mc.teamSize;
        roundedRect(24, 16, 330, 60, 30,
                    full ? hex(UiTheme::HEX_ID_APROVADO) : hex(UiTheme::HEX_ID_CAPSULA_TOP),
                    full ? hex(UiTheme::HEX_ID_APROVADO) : hex(UiTheme::HEX_ID_BORDA), 2);
        drawText(g_fontDisp800, full ? "CONFIRMAR EQUIPE" : "ESCOLHA A EQUIPE",
                 32, C_TEXT, 189, 47, 1);
        addHit(24, 16, 330, 60, HIT_BOARD_PLUS, 0);
        drawFooter({{"A", "Tocar no card"}, {"+", "Confirmar"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 1, t);
        return;
    }
    if (ph == Phase::TeamVote) {
        if (g_game.voteBannerActive) {
            auto& vr = g_game.lastVoteResult;
            drawBoardTable(t, vr.approved ? "EQUIPE APROVADA!" : "EQUIPE REJEITADA!",
                           std::to_string(vr.approvals) + " aprovaram × " +
                           std::to_string(vr.rejections) + " rejeitaram", false);
            addHit(0, 0, W, H, HIT_MODAL_A, 0);
            drawFooter({{"A", vr.approved ? "Ir à missão" : "Próximo líder"}, {"-", "Pausar"}}, 0, t);
            return;
        }
        if (g_secretRoomVote) { drawTeamVotePhase(t); return; }
        int activeSeat = secretFallbackSeat();
        if (drawBoardCurtainIfNeeded(activeSeat)) return;
        std::string who = activeSeat >= 0 ? g_game.players[activeSeat].name + ", vote em segredo"
                                          : "Votem nos seus controles";
        drawBoardHalves(g_content.votoAprovar, g_content.votoRejeitar,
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
                        "CARTA DA MISSÃO",
                        who + " · " + std::to_string(sealed) + " de " +
                        std::to_string(g_game.missionQueue.size()) + " seladas", t);
        return;
    }
    if (ph == Phase::MissionReveal) {
        int nCards = int(g_game.missionRevealCards.size());
        drawBoardTable(t, "REVELAÇÃO", "As cartas da missão, embaralhadas", false);
        for (int i = 0; i < nCards; i++) {
            int cw = 120, ch = 160, gap = 18;
            int sx = (W - (nCards * cw + (nCards - 1) * gap)) / 2;
            int x = sx + i * (cw + gap), y = 560;
            bool shown = i < g_missionRevealLastShown;
            bool ok = shown && g_game.missionRevealCards[i];
            roundedRectGrad(x, y, cw, ch, 18,
                            shown ? (ok ? hex(UiTheme::HEX_ID_VOTOU) : hex(UiTheme::HEX_ID_ALVO))
                                  : hex(UiTheme::HEX_ID_CAPSULA_TOP),
                            hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                            hex(UiTheme::HEX_ID_BORDA), 3);
            drawText(g_fontDisp800, shown ? (ok ? "✓" : "✕") : "?", 64, C_TEXT,
                     x + cw / 2, y + ch / 2, 1);
        }
        if (g_missionRevealLastShown >= nCards) addHit(0, 0, W, H, HIT_MODAL_A, 0);
        drawFooter({{"A", "Continuar"}, {"-", "Pausar"}}, 0, t);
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
