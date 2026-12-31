// ui_wrappers.h — Pontes desenho↔estado (fluxo de início, Central de Controles,
// Central de Agentes fixos, grade, cortina, dossiê, papel — v0.18.0).
#pragma once

static PadCenterData buildPadCenterData(double t, bool inWizard, bool fromMatch) {
    PadCenterData pd;
    pd.controlMode = g_controlMode;
    pd.focusCard = g_padFocusCard;
    pd.inWizard = inWizard;
    pd.fromMatch = fromMatch;
    auto selIdx = selectedFamilyIndices();
    for (int i = 0; i < 8; i++) {
        PadKind k = padKindForSlot(i);
        pd.slots[i].connected = (k != PadKind::None);
        pd.slots[i].kind = (k == PadKind::Full) ? 1 : (k == PadKind::JoyLeft ? 2 : (k == PadKind::JoyRight ? 3 : 0));
        if (fromMatch && i < int(g_game.players.size())) {
            pd.slots[i].agentName = g_game.players[i].name;
            pd.slots[i].avatarIdx = (g_game.players[i].familyId >= 0 && g_game.players[i].familyId < 18)
                                        ? g_game.players[i].familyId : (i % 18);
        } else if (i < int(selIdx.size())) {
            int f = selIdx[i];
            pd.slots[i].agentName = game::kFamilyRoster[f];
            pd.slots[i].avatarIdx = f;
        }
        pd.slots[i].lastAction = g_padTestLastBtn[i];
        pd.slots[i].actionColor = g_padTestColor[i];
        pd.slots[i].flashAge = (g_padTestFlash[i] > 0.0) ? std::max(0.0, t - g_padTestFlash[i]) : 99.0;
    }
    return pd;
}

static void drawPadCenterScreen(double t) {
    PadCenterData pd = buildPadCenterData(t, false, g_padCenterFromPause);
    renderPadCenter(pd, t, [](int x, int y, int w, int h, int code) {
        addHit(x, y, w, h, HIT_SETUP_ITEM, code);
    });
}

static void drawAgentsCenterScreen(double t) {
    AgentsCenterData ad;
    ad.focus = g_agentsFocus;
    ad.targetCount = std::max(5, std::min(10, selectedCount()));
    ad.inWizard = false;
    for (int i = 0; i < 18; i++) { ad.sel[i] = g_sel[i]; ad.isBot[i] = g_botFlag[i]; }
    renderAgentsCenter(ad, t, [](int x, int y, int w, int h, int code) {
        addHit(x, y, w, h, HIT_SETUP_ITEM, code);
    });
}

static void drawSetup() {
    double t = elapsedSec();
    auto hitFn = [](int x, int y, int w, int h, int code) {
        if (code >= 500 && code < 505) addHit(x, y, w, h, HIT_SETUP_TAB, code - 500);
        else addHit(x, y, w, h, HIT_SETUP_ITEM, code);
    };

    if (g_setupTab == 0) {
        renderStartVenueScreen(g_venueFocus, g_boardMode, t, hitFn);
        return;
    }
    if (g_setupTab == 1) {
        renderPlayerCountScreen(selectedCount(), g_boardMode, t, hitFn);
        return;
    }
    if (g_setupTab == 2) {
        PadCenterData pd = buildPadCenterData(t, true, false);
        renderPadCenter(pd, t, hitFn);
        return;
    }
    if (g_setupTab == 3) {
        AgentsCenterData ad;
        ad.focus = g_agentsFocus;
        ad.targetCount = std::max(5, std::min(10, g_setupTargetPlayers));
        ad.inWizard = true;
        for (int i = 0; i < 18; i++) { ad.sel[i] = g_sel[i]; ad.isBot[i] = g_botFlag[i]; }
        renderAgentsCenter(ad, t, hitFn);
        return;
    }

    // Passo 5 (g_setupTab == 4): Regras & Papéis (ui_setup.h tab == 1)
    auto selIdx = selectedFamilyIndices();
    int n = std::max(5, std::min(10, int(selIdx.size())));
    SetupViewData sd;
    sd.tab = 1;
    sd.focus = g_setupFocus;
    sd.playerCount = n;
    sd.controlMode = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
    sd.secretVote = (g_voteStyle == 1);
    sd.classicMode = (g_setupMode == game::Mode::Classic);
    sd.timerOption = g_timerOption;
    sd.mediatorMode = g_mediatorMode;
    sd.rolesOn[0] = true;
    sd.rolesOn[1] = g_setupOpts.bodyguard;
    sd.rolesOn[2] = true;
    sd.rolesOn[3] = g_setupOpts.falseCommander;
    sd.rolesOn[4] = g_setupOpts.deepCover;
    sd.rolesOn[5] = g_setupOpts.blindSpy;
    for (int i = 0; i < n && i < int(selIdx.size()); i++) {
        int f = selIdx[i];
        sd.names[i] = game::kFamilyRoster[f];
        sd.avatars[i] = f;
        sd.isBot[i] = g_botFlag[f];
    }
    renderSetupV16(sd, t, hitFn);
}

static void drawPlayerGrid(int focus, const std::vector<int>& marked, Color /*markColor*/,
                           const std::vector<int>& dimmed, int topY = 174, double t = 0.0,
                           int voteGridMode = 0, int activeSeat = -1, bool sniperMode = false) {
    std::vector<int> avatars;
    for (int i = 0; i < int(g_game.players.size()); i++) {
        const auto& p = g_game.players[i];
        avatars.push_back((p.familyId >= 0 && p.familyId < 18) ? p.familyId : (i % 18));
    }
    GridOptions o;
    o.focus = focus; o.marked = marked; o.dimmed = dimmed; o.topY = topY; o.t = t;
    o.mode = sniperMode ? 0 : voteGridMode;
    o.activeSeat = activeSeat;
    o.sniperHold = g_sniperHold;
    renderPlayerGridV16(g_game, avatars, o,
                        [](int x, int y, int w, int h, int i) { addHit(x, y, w, h, HIT_GRID_CARD, i); });
}

static void drawCurtain(const std::string& who, const std::string& /*hint*/, double holdProgress = -1.0) {
    int cx = W / 2, cw = 720, ch = 468, x = cx - cw / 2, y = 148;
    focusGlow(x, y, cw, ch, 24, hex(UiTheme::HEX_ID_SELECIONANDO), elapsedSec());
    roundedRectGrad(x, y, cw, ch, 24, hex(UiTheme::HEX_ID_FUNDO), hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                    hex(UiTheme::HEX_ID_SELECIONANDO), 3);

    int seatIdx = -1;
    for (int i = 0; i < int(g_game.players.size()); i++) {
        if (g_game.players[i].name == who) { seatIdx = i; break; }
    }
    if (seatIdx >= 0) {
        drawAgentAvatarV16(cx - 78, y + 26, 156, 178, who, seatIdx + 1, 255, false,
                           g_game.players[seatIdx].familyId, {0, 0, 0, 0}, 16);
    } else {
        drawSpriteTinted("v16_eye_off", cx - 54, y + 48, 108, 108, C_ACCENT);
    }

    drawText(g_fontDisp800, "É A SUA VEZ · AGENTE", 22, C_TEXT2, cx, y + 226, 1);
    drawPlayerName(who, 68, C_TEXT, cx, y + 278, cw - 64, 1);

    if (holdProgress >= 0.0) {
        drawHoldRing(cx - 160, y + 370, 36, holdProgress, hex(UiTheme::HEX_ID_DOURADO));
        drawText(g_fontDisp800, "SEGURE (A) PARA VER SEU PAPEL", 28, hex(0xFFFFFF), cx - 102, y + 356, 0);
        drawText(g_fontDisp600, "Depois de ler, aperte (A) para esconder", 21, C_TEXT2, cx - 102, y + 388, 0);
    } else {
        drawText(g_fontDisp700, "Todos os outros desviem o olhar da TV", 24, C_TEXT2, cx, y + 370, 1);
    }
}

static void drawHistoryOverlay() {
    DossierData d;
    d.g = &g_game;
    d.page = g_historyPage;
    d.slide = (elapsedSec() - g_historyOpenedAt) / 0.28;
    d.famResWins = g_statsResWins; d.famSpyWins = g_statsSpyWins; d.famGames = g_statsGames;
    renderDossierV16(d, elapsedSec());
}

static RoleViewData makeRoleViewData(const game::Player& p, int seatIdx, int stage, double holdProgress) {
    using namespace game;
    RoleViewData rd;
    rd.stage = stage;
    rd.playerName = p.name;
    rd.seatNum = seatIdx + 1;
    rd.avatarIdx = (p.familyId >= 0 && p.familyId < 18) ? p.familyId : (seatIdx % 18);
    rd.doneCount = std::max(0, g_game.revealCursor);
    rd.totalPlayers = std::max(5, int(g_game.players.size()));
    rd.holdProgress = holdProgress;

    auto meta = roleMeta(p.role);
    bool isSpy = (p.faction == Faction::Spy);
    rd.isRed = isSpy;
    rd.roleTitle = meta.name;
    rd.roleDesc = meta.summary;
    if (p.role == Role::Assassin) rd.roleIcon = "v16_crosshair";
    else if (p.role == Role::FalseCommander) rd.roleIcon = "v16_mask";
    else if (p.role == Role::DeepCover || p.role == Role::BlindSpy) rd.roleIcon = "v16_eye_off";
    else if (isSpy) rd.roleIcon = "v16_mask";
    else rd.roleIcon = "v16_shield";

    auto know = knowledgeFor(p, g_game.players);
    rd.knownTitle = know.headline.empty() ? (isSpy ? "ESPIÕES CONHECIDOS" : "INFORMAÇÃO SECRETA") : know.headline;
    // Usa sempre a nota oficial de game_core.h (corrige texto do Espião Cego!)
    rd.knownNote = know.note;
    for (const auto& k : know.known) {
        if (k.id >= 0 && k.id < int(g_game.players.size())) {
            const auto& kp = g_game.players[k.id];
            int kav = (kp.familyId >= 0 && kp.familyId < 18) ? kp.familyId : (k.id % 18);
            rd.known.push_back({kp.name, k.id + 1, kav, k.label});
        }
    }
    return rd;
}

static void drawRoleCardSecret(const game::Player& p, double /*shownAge*/, bool /*isPeek*/, double t) {
    int seatIdx = 0;
    for (int i = 0; i < int(g_game.players.size()); i++) {
        if (g_game.players[i].id == p.id) { seatIdx = i; break; }
    }
    renderRoleV16(makeRoleViewData(p, seatIdx, 2, 1.0), t);
}
