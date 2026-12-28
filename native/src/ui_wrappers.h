// ui_wrappers.h — Pontes desenho↔estado (setup, grade, cortina, dossiê, papel)
// Tela desfragmentada (v0.9.8): desenho desta tela mora aqui; componentes
// compartilhados vêm de ui_gfx.h/ui_theme.h. Incluído pelo main.cpp.
#pragma once

static void drawSetup() {
    auto selIdx = selectedFamilyIndices();
    int n = std::max(5, std::min(10, int(selIdx.size())));
    SetupViewData sd;
    sd.tab = g_setupTab;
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
        sd.names[i] = playerDisplayName(f);
        sd.avatars[i] = g_customAvatar[f];
        sd.isBot[i] = g_botFlag[f];
    }
    renderSetupV16(sd, elapsedSec(), [](int x, int y, int w, int h, int code) {
        if (code >= 500 && code < 503) addHit(x, y, w, h, HIT_SETUP_TAB, code - 500);
        else addHit(x, y, w, h, HIT_SETUP_ITEM, code);
    });
}

static void drawPlayerGrid(int focus, const std::vector<int>& marked, Color /*markColor*/,
                           const std::vector<int>& dimmed, int topY = 174, double t = 0.0,
                           int voteGridMode = 0, int activeSeat = -1, bool sniperMode = false) {
    std::vector<int> avatars;
    for (int i = 0; i < int(g_game.players.size()); i++) {
        const auto& p = g_game.players[i];
        avatars.push_back((p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 10));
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
    // Cortina v1.6 centrada em linguagem simples ("É A SUA VEZ" + nome gigante UMA vez só)
    int cx = W / 2, cw = 680, ch = 468, x = cx - cw / 2, y = 148;
    roundedRect(x + 4, y + 10, cw, ch, 20, {0, 0, 0, 145}, {0, 0, 0, 0}, 0);
    roundedRectGrad(x, y, cw, ch, 20, hex(UiTheme::HEX_AZUL_ESCURO_1C2C46), hex(UiTheme::HEX_AZUL_FUNDO_111D2F), C_FOCUS, 2);
    drawTacticalCorners(x - 8, y - 8, cw + 16, ch + 16, 20, C_FOCUS, 3);

    // Retrato do jogador se encontrado
    int seatIdx = -1;
    for (int i = 0; i < int(g_game.players.size()); i++) {
        if (g_game.players[i].name == who) { seatIdx = i; break; }
    }
    if (seatIdx >= 0) {
        drawSpriteRect(playerPortraitKey(g_game.players[seatIdx]), cx - 72, y + 26, 144, 174);
        roundedRect(cx - 72, y + 168, 44, 30, 7, {8, 13, 21, 230}, C_AMBER, 1);
        drawText(g_fontUi800, "P" + std::to_string(seatIdx + 1), 16, hex(UiTheme::HEX_AMARELO_CLARO_F5D488), cx - 50, y + 184, 1);
    } else {
        drawSpriteTinted("v16_eye_off", cx - 54, y + 48, 108, 108, C_ACCENT);
    }

    drawText(g_fontUi800, "É A SUA VEZ · SEU PERSONAGEM É", 18, C_TEXT2, cx, y + 224, 1);
    drawPlayerName(who, 64, C_TEXT, cx, y + 276, cw - 64, 1);

    if (holdProgress >= 0.0) {
        drawHoldRing(cx - 150, y + 368, 36, holdProgress, C_FOCUS);
        drawText(g_fontUi800, "SEGURE (A) PARA VER SEU PAPEL", 20, C_TEXT, cx - 92, y + 356, 0);
        drawText(g_fontUi600, "Depois de ler, aperte (A) para esconder", 18, C_TEXT2, cx - 92, y + 384, 0);
    } else {
        drawText(g_fontUi700, "Todos os outros desviem o olhar da TV", 18, C_TEXT2, cx, y + 368, 1);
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
    rd.avatarIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (seatIdx % 10);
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
    if (know.known.empty()) {
        rd.knownNote = isSpy
            ? "Você é o Espião Cego: não conhece os outros Espiões, mas eles sabem quem você é."
            : "Você não conhece ninguém ainda. Observe a mesa e descubra quem está mentindo!";
    } else {
        rd.knownNote = isSpy
            ? "Seus aliados. Não se entreguem na mesa!"
            : "Convença a mesa sem revelar que você sabe.";
        for (const auto& k : know.known) {
            if (k.id >= 0 && k.id < int(g_game.players.size())) {
                const auto& kp = g_game.players[k.id];
                int kav = (kp.familyId >= 0 && kp.familyId < 18) ? g_customAvatar[kp.familyId] : (k.id % 10);
                rd.known.push_back({kp.name, k.id + 1, kav, k.label});
            }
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
