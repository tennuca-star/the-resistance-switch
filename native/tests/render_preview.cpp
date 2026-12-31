// render_preview.cpp — Exporta screenshots fiéis ao Nintendo Switch:
// 1280x720 (portátil) ou 1920x1080 (dock/TV, v0.12.0: mesmo caminho de
// desenho do jogo — palco lógico 1280x720 + escala de saída).
// Compilar (Linux/WSL):
//   g++ -std=c++17 -O2 -Wall -Wextra -Inative/src native/tests/render_preview.cpp -lSDL2 -lSDL2_image -lm -o /tmp/render_preview
// Rodar todas as 23 telas em preview_real/:
//   SDL_VIDEODRIVER=dummy /tmp/render_preview --all preview_real
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <sys/stat.h>
#include <vector>

#include "game_core.h"
#include "ui_gfx.h"
#include "ui_home.h"
#include "rml_backend.h"
#include "rml_home.h"
#include "rml_app.h"
#include "ui_setup_flow.h"
#include "ui_pad_center.h"
#include "ui_agents_center.h"
#include "ui_setup.h"
#include "ui_role.h"
#include "ui_convoke.h"
#include "ui_grid.h"
#include "ui_dossier.h"
#include "version.h"
static rml_bridge::Runtime g_rml;
static rml_app::App g_rmlApp;
static game::GameState g_game;
static int g_customColor[18] = {0};
static Color playerAccentColor(const game::Player& p){ int fi=p.familyId; if(fi>=0&&fi<18) return C_AVATAR[g_customColor[fi]%10]; return C_AVATAR[p.id%10]; }

static const char* kDemoNames[10] = {
    "Thiago", "Bruna 1", "Bruna 2", "Yasmin", "Caio",
    "Jennifer", "Letícia", "Mateus", "João", "Fernanda"
};

static Color roleColor(game::Role r) {
    using namespace game;
    switch (r) {
        case Role::Resistance: return C_RES;
        case Role::Commander: return C_CMD;
        case Role::Bodyguard: return hex(0x14B8A6);
        case Role::Spy: return C_SPY;
        case Role::Assassin: return hex(0xFF4D5A);
        case Role::FalseCommander: return hex(0xA855F7);
        case Role::DeepCover: return hex(0xF97316);
        case Role::BlindSpy: return hex(0xEC4899);
    }
    return C_TEXT;
}

static std::string playerPortraitKey(const game::Player& p) {
    int idx = std::max(0, p.id) % 18 + 1;
    return "agente_" + std::string(idx < 10 ? "0" : "") + std::to_string(idx);
}
// Stubs do modo tabuleiro para preview (v0.18.0)
enum HitKind { HIT_BLOCK=0, HIT_GRID_CARD, HIT_MODAL_A, HIT_MODAL_B, HIT_HISTORY,
               HIT_BOARD_Y, HIT_BOARD_A, HIT_BOARD_PLUS, HIT_BOARD_CURTAIN, HIT_BOARD_PAUSE };
static void addHit(int,int,int,int,int,int=0) {}
static bool g_boardMode = false, g_boardCurtain = false, g_secretSimultaneous = false;
static bool g_secretRoomVote = false, g_preMatchSummary = false, g_nightActive = false;
static int g_boardCurtainSeat = -1, g_gridFocus = 0, g_missionRevealLastShown = 0;
static int g_customAvatar[18] = {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17};
static double elapsedSec() { return 0.0; }
static int secretFallbackSeat() { return 0; }
static void drawScoreBar(double) {}
static void drawNightNarration(double) {}
static void drawRoleRevealPhase(double) {}
static void drawAssassinationPhase(double) {}
static void drawGameOverPhase(double) {}
static void drawTeamVotePhase(double) {}
struct MissionRevealStep { double elapsed = 0.0; double post = 0.0; bool shuffling = false; int shown = 0; };
static inline MissionRevealStep updateMissionRevealState(double t, int n, bool, int, int, int) {
    MissionRevealStep st{};
    st.elapsed = t;
    st.shuffling = (t < 2.1);
    st.post = std::max(0.0, t - 2.1);
    st.shown = st.shuffling ? 0 : std::min(n, g_missionRevealLastShown > 0 ? g_missionRevealLastShown : n);
    return st;
}

#include "ui_prematch.h"
static std::string listNamesFull(const game::GameState& g, const std::vector<int>& ids) {
    if (ids.empty()) return "Ninguém";
    std::string out;
    for (size_t i = 0; i < ids.size(); i++) {
        int id = ids[i];
        std::string nm = (id >= 0 && id < int(g.players.size())) ? g.players[id].name : "?";
        if (i > 0) out += (i + 1 == ids.size()) ? " e " : ", ";
        out += nm;
    }
    return out;
}

static std::string listNamesFull(const std::vector<int>& ids) {
    return listNamesFull(g_game, ids);
}
#include "ui_board.h"

// ---------- Estado demo realista para todas as telas ----------
static game::GameState makeDemoState(int n, int resScore = 1, int spyScore = 0, int missionIdx = 1, int rejections = 1) {
    using namespace game;
    GameState g;
    g.mode = Mode::Complete;
    g.missionIndex = missionIdx;
    g.resistanceScore = resScore;
    g.spyScore = spyScore;
    g.consecutiveRejections = rejections;
    g.leaderIndex = 0;
    g.assassinId = 2;

    Role rolePool[10] = {
        Role::Commander, Role::Bodyguard, Role::Assassin, Role::Resistance, Role::Resistance,
        Role::FalseCommander, Role::Resistance, Role::DeepCover, Role::Resistance, Role::BlindSpy
    };
    MissionTableRow row{};
    missionTable(n, row);

    for (int i = 0; i < n; i++) {
        Player p;
        p.id = i;
        p.familyId = i;
        p.name = kDemoNames[i];
        p.isBot = (i == 5);
        p.role = rolePool[i];
        p.faction = factionOf(p.role);
        p.lastVote = (i == 0 || i == 1 || i == 3 || i == 4 || i >= 6) ? 1 : 0;
        g.players.push_back(p);
        g.votes.push_back(-1);
    }

    if (missionIdx >= 1) {
        g.missionResults[0].completed = true;
        g.missionResults[0].outcome = Faction::Resistance;
        g.missionResults[0].teamIds = {0, 2};
        g.missionResults[0].sabotageCount = 0;

        HistoryEntry h1;
        h1.missionNumber = 1;
        h1.leaderId = 0;
        h1.teamIds = {0, 2};
        h1.approved = true;
        h1.approverIds = {0, 1, 2, 3, 4};
        h1.rejecterIds = {5};
        h1.missionOutcome = Faction::Resistance;
        h1.sabotageCount = 0;
        g.history.push_back(h1);
    }
    if (missionIdx >= 2 && spyScore >= 1) {
        g.missionResults[1].completed = true;
        g.missionResults[1].outcome = Faction::Spy;
        g.missionResults[1].teamIds = {0, 2, 4};
        g.missionResults[1].sabotageCount = 1;

        HistoryEntry h2;
        h2.missionNumber = 2;
        h2.leaderId = 1;
        h2.teamIds = {0, 2, 4};
        h2.approved = true;
        h2.approverIds = {0, 1, 2, 4};
        h2.rejecterIds = {3, 5};
        h2.missionOutcome = Faction::Spy;
        h2.sabotageCount = 1;
        g.history.push_back(h2);
    }

    int ts = row.missions[std::min(4, missionIdx)];
    std::vector<int> cand = {0, 2, 4, 5, 1};
    for (int i = 0; i < ts && i < int(cand.size()); i++) {
        if (cand[i] < n) g.proposedTeam.push_back(cand[i]);
    }
    g.missionQueue = g.proposedTeam;
    g.missionCards.assign(g.missionQueue.size(), -1);
    return g;
}

// ---------- drawScoreBar espelhando ui_scoreboard_screen.h (v0.18.0) ----------
static void drawScoreBarReal(const game::GameState& g, double t = 0.0, int /*timerSec*/ = 0) {
    setColor(hex(0x060B11));
    SDL_Rect topBg{0, 0, W, 112};
    SDL_RenderFillRect(g_ren, &topBg);
    setColor(hex(0x313842));
    SDL_Rect botBorder{0, 110, W, 2};
    SDL_RenderFillRect(g_ren, &botBorder);
    drawScoreSide(ScoreSide::Resistance, g.resistanceScore, t);
    drawScoreSide(ScoreSide::Spy, g.spyScore, t);
    int nPlayers = std::max(5, int(g.players.size()));
    const int pw = 94, ph = 42, pgap = 10;
    int px0 = centeredRowStartX(5, pw, pgap);
    for (int i = 0; i < 5; i++) {
        auto& r = g.missionResults[i];
        bool cur = (i == g.missionIndex && g.phase != game::Phase::GameOver);
        int st = r.completed ? (r.outcome == game::Faction::Resistance ? 1 : 2) : (cur ? 3 : 0);
        game::MissionConfig mc{};
        bool hasMc = game::missionConfig(nPlayers, i, mc);
        int teamSize = hasMc ? mc.teamSize : -1;
        bool twoFails = hasMc && mc.failsRequired > 1;
        int sab = r.completed ? r.sabotageCount : -1;
        int extra = cur ? int(std::round(2.5 * (0.5 + 0.5 * std::sin(t * 4.2)))) : 0;
        drawRoundPillV16(px0 + i * (pw + pgap) - extra, 16 - extra / 2, pw + extra * 2, ph + extra,
                         i + 1, st, false, teamSize, sab, twoFails);
    }
    drawRejectionsRow(g.consecutiveRejections, 86, t);
}

// ---------- Grade compartilhada com o jogo (ui_grid.h) ----------
static void drawPlayerGridReal(const game::GameState& g, int focus, const std::vector<int>& marked,
                               const std::vector<int>& dimmed, int topY, double t,
                               int voteGridMode, int activeSeat, bool sniperMode) {
    std::vector<int> avatars;
    for (int i = 0; i < int(g.players.size()); i++) avatars.push_back(i % 10);
    GridOptions o;
    o.focus = focus; o.marked = marked; o.dimmed = dimmed; o.topY = topY; o.t = t;
    o.mode = sniperMode ? 0 : voteGridMode;
    o.activeSeat = activeSeat;
    o.sniperHold = sniperMode ? 0.55 : 0.0; // mostra o anel de segurar (A)
    renderPlayerGridV16(g, avatars, o, [](int, int, int, int, int) {});
}

static void renderConvokeHelper(const game::GameState& g) {
    game::MissionConfig mc{}; game::currentMissionConfig(g, mc);
    int n = int(g.players.size());
    ConvokeViewData cd;
    cd.teamSize = mc.teamSize;
    cd.selectedCount = int(g.proposedTeam.size());
    cd.focus = std::min(5, n - 1);
    cd.leaderName = g.players[0].name;
    cd.timerSec = 94;
    cd.consecutiveRejections = g.consecutiveRejections;
    for (int i = 0; i < n; i++) {
        ConvokePlayerV16 cp;
        cp.name = g.players[i].name;
        cp.seatNum = i + 1;
        cp.avatarIdx = i;
        cp.isLeader = (i == 0);
        cp.isNextLeader = (i == 1);
        cp.inTeam = (std::find(g.proposedTeam.begin(), g.proposedTeam.end(), i) != g.proposedTeam.end());
        for (int r = 0; r < 5; r++) {
            const auto& mr = g.missionResults[r];
            if (mr.completed) {
                bool went = std::find(mr.teamIds.begin(), mr.teamIds.end(), i) != mr.teamIds.end();
                cp.roundHist[r] = went ? (mr.outcome == game::Faction::Resistance ? 1 : 2) : 0;
            } else if (r == g.missionIndex) cp.roundHist[r] = cp.inTeam ? 3 : 4;
            cp.voteHist[r] = 0;
        }
        for (const auto& he : g.history) {
            int mi = he.missionNumber - 1;
            if (mi < 0 || mi >= 5) continue;
            if (std::find(he.approverIds.begin(), he.approverIds.end(), i) != he.approverIds.end())
                cp.voteHist[mi] = 1;
            else if (std::find(he.rejecterIds.begin(), he.rejecterIds.end(), i) != he.rejecterIds.end())
                cp.voteHist[mi] = 2;
        }
        cd.players.push_back(cp);
    }
    renderConvokeV16(cd, 0.0, [](int, int, int, int, int) {});
}

// ---------- Renderizador mestre de cada tela real ----------
static void drawScreenById(const std::string& id, int paramN = 6) {
    using namespace game;
    bool redMood = (id == "tiro_final");
    drawBackdrop(0.0, redMood ? 2 : 0, false);

    if (id == "home_com_save" || id == "home_sem_save" || id == "home_popup_update") {
        if (g_rml.ok && g_rmlApp.home.loaded) {
            bool hasSave = (id != "home_sem_save");
            bool popupOpen = (id == "home_popup_update");
            std::string verPill = std::string("v") + APP_VERSION_STR;
            g_rmlApp.setLayer(rml_app::Layer::Home);
            g_rmlApp.home.sync(hasSave, popupOpen ? 4 : 0, "8 jogadores", "Rodada 2 de 5",
                               verPill, popupOpen, 1);
            g_rml.ctx->Update();
            g_rml.render(g_ren);
            return;
        }
        renderHomeV16(0.0, 0, id != "home_sem_save", "8 jogadores · Rodada 2 de 5", APP_VERSION_STR,
                      [](int, int, int, int, int) {}, true, "TV ou tabuleiro · 5–10 agentes");
        return;
    }

    if (id == "fluxo_tv_ou_tabuleiro") {
        renderStartVenueScreen(0, false, 0.0, [](int, int, int, int, int) {});
        return;
    }
    if (id == "fluxo_qtd_jogadores") {
        renderPlayerCountScreen(paramN, false, 0.0, [](int, int, int, int, int) {});
        return;
    }
    if (id == "central_controles") {
        PadCenterData pd;
        pd.controlMode = 2; // Joy-Con deitado ativo
        pd.focusCard = 1;
        pd.inWizard = true;
        for (int i = 0; i < 8; i++) {
            pd.slots[i].agentName = game::kFamilyRoster[i];
            pd.slots[i].avatarIdx = i;
        }
        pd.slots[0].connected = true; pd.slots[0].kind = 1;
        pd.slots[0].lastAction = "CONFIRMAR (A)"; pd.slots[0].actionColor = hex(UiTheme::HEX_ID_APROVADO); pd.slots[0].flashAge = 0.2;
        pd.slots[1].connected = true; pd.slots[1].kind = 2;
        pd.slots[1].lastAction = "APROVAR (Y)"; pd.slots[1].actionColor = hex(UiTheme::HEX_ID_DOURADO); pd.slots[1].flashAge = 0.3;
        pd.slots[2].connected = true; pd.slots[2].kind = 3;
        pd.slots[2].lastAction = "DOSSIÊ (X)"; pd.slots[2].actionColor = hex(UiTheme::HEX_ID_VOTOU); pd.slots[2].flashAge = 0.4;
        pd.slots[3].connected = true; pd.slots[3].kind = 1;
        renderPadCenter(pd, 0.0, [](int, int, int, int, int) {});
        return;
    }
    if (id == "central_agentes") {
        AgentsCenterData ad;
        ad.focus = 3; // Yasmin em destaque
        ad.targetCount = 8;
        ad.inWizard = true;
        for (int i = 0; i < 8; i++) ad.sel[i] = true;
        ad.isBot[5] = true;
        renderAgentsCenter(ad, 0.0, [](int, int, int, int, int) {});
        return;
    }

    if (id == "setup_aba1" || id == "setup_aba2" || id == "setup_aba2_classico" || id == "setup_aba3") {
        SetupViewData sd;
        sd.tab = (id == "setup_aba1") ? 0 : ((id == "setup_aba2" || id == "setup_aba2_classico") ? 1 : 2);
        sd.classicMode = (id == "setup_aba2_classico");
        sd.focus = (sd.tab == 0) ? 1 : 0;
        sd.playerCount = std::max(5, std::min(10, paramN));
        for (int i = 0; i < 10; i++) { sd.names[i] = kDemoNames[i]; sd.avatars[i] = i; }
        sd.isBot[5] = true;
        renderSetupV16(sd, 0.0, [](int, int, int, int, int) {});
        return;
    }

    if (id == "papel_olhos" || id == "papel_cortina" || id == "papel_azul" || id == "papel_vermelho") {
        auto g = makeDemoState(6, 0, 0, 0, 0);
        drawScoreBarReal(g, 0.0);
        RoleViewData rd;
        rd.doneCount = 2; rd.totalPlayers = 6;
        if (id == "papel_olhos") {
            rd.stage = 0; rd.playerName = "Bruna 2"; rd.seatNum = 3; rd.avatarIdx = 2;
        } else if (id == "papel_cortina") {
            rd.stage = 1; rd.playerName = "Bruna 2"; rd.seatNum = 3; rd.avatarIdx = 2; rd.holdProgress = 0.42;
        } else if (id == "papel_azul") {
            rd.stage = 2; rd.isRed = false; rd.playerName = "Thiago"; rd.seatNum = 1; rd.avatarIdx = 0;
            rd.roleTitle = "COMANDANTE"; rd.roleIcon = "v16_shield";
            rd.roleDesc = "Você sabe quem são os Espiões. Guie a mesa sem se entregar ao Assassino.";
            rd.knownTitle = "ESPIÕES IDENTIFICADOS";
            rd.knownNote = "Convença a mesa sem revelar que você sabe.";
            rd.known = {{"Bruna 2", 3, 2, "ESPIÃO"}, {"Jennifer", 6, 5, "ESPIÃO"}};
        } else {
            rd.stage = 2; rd.isRed = true; rd.playerName = "Bruna 2"; rd.seatNum = 3; rd.avatarIdx = 2;
            rd.roleTitle = "ASSASSINO"; rd.roleIcon = "v16_crosshair";
            rd.roleDesc = "Sabote sem ser descoberto. Se a Resistência fizer 3 pontos, você terá 1 tiro final no Comandante.";
            rd.knownTitle = "ESPIÕES CONHECIDOS";
            rd.knownNote = "Seus aliados. Não se entreguem na mesa!";
            rd.known = {{"Jennifer", 6, 5, "SEU ALIADO"}};
        }
        renderRoleV16(rd, 0.0);
        return;
    }

    if (id == "revisao") { g_boardMode = false; g_game = makeDemoState(paramN, 0, 0, 0, 0); drawPreMatchSummary(0.0); return; }
    if (id.rfind("tabuleiro", 0) == 0) {
        g_boardMode = true;
        g_game = makeDemoState(paramN, 1, 1, 2, 2);
        g_boardCurtain = false; g_boardCurtainSeat = -1; g_preMatchSummary = false;
        double bt = 5.0;
        if (id == "tabuleiro_mesa") { g_game.phase = Phase::TeamProposal; }
        else if (id == "tabuleiro_revisao") { g_preMatchSummary = true; g_game.phase = Phase::TeamProposal; }
        else if (id == "tabuleiro_voto") { g_game.phase = Phase::TeamVote; g_boardCurtainSeat = 0; }
        else if (id == "tabuleiro_missao") { g_game.phase = Phase::MissionExecution; g_boardCurtainSeat = 0; }
        else if (id == "tabuleiro_placar") { g_game.phase = Phase::TeamProposal; g_game.proposedTeam.clear(); }
        else if (id == "tabuleiro_cortina") { g_game.phase = Phase::TeamVote; }
        else if (id == "tabuleiro_revelacao") {
            g_game.phase = Phase::MissionReveal;
            g_game.missionRevealCards = {1, 0, 1, 1};
            g_game.missionRevealOutcome = Faction::Spy;
            g_game.missionRevealSabotages = 1;
            g_missionRevealLastShown = 4;
        }
        drawBoardGame(bt); g_boardMode = false; return;
    }
    if (id == "convocacao") {
        auto g = makeDemoState(paramN, 1, 1, 2, 1);
        drawScoreBarReal(g, 0.0, 94);
        renderConvokeHelper(g);
        return;
    }

    if (id == "votacao_secreta") {
        auto g = makeDemoState(6, 1, 0, 1, 1);
        g.votes[0] = 1; g.votes[1] = 0; g.votes[2] = 1;
        drawScoreBarReal(g, 0.0);
        std::string sub = listNamesFull(g, g.proposedTeam) + "  ·  3/6";
        drawImpactBanner(W / 2, 114, 1184, 58, BannerTone::Neutral, "VOTAÇÃO", sub);
        drawPlayerGridReal(g, -1, g.proposedTeam, {}, 182, 0.0, 1, 3, false);

        int optY = 516, optH = 128, optW = 568;
        int lx = W / 2 - optW - 18, rx = W / 2 + 18;
        roundedRectGrad(lx, optY, optW, optH, 20, hex(0x114E2F), hex(0x092918), C_GREEN, 3);
        drawGlyph(lx + 42, optY + optH / 2, "Y");
        drawText(g_fontDisp800, "APROVAR", 58, hex(0x86EFAC), lx + 92, optY + optH / 2 + 2);
        drawSpriteTinted("v16_check", lx + optW - 82, optY + 35, 58, 58, hex(0x7DE8AE));

        roundedRectGrad(rx, optY, optW, optH, 20, hex(0x57131F), hex(0x300A11), C_SPY, 3);
        drawGlyph(rx + 42, optY + optH / 2, "A");
        drawText(g_fontDisp800, "REJEITAR", 58, hex(0xFF9AA3), rx + 92, optY + optH / 2 + 2);
        drawSpriteTinted("v16_x", rx + optW - 82, optY + 35, 58, 58, hex(0xFF9AA3));
        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, 0.0);
        return;
    }

    if (id == "votacao_resultado") {
        auto g = makeDemoState(6, 1, 0, 1, 1);
        g.voteBannerActive = true;
        drawScoreBarReal(g, 0.0);
        std::string sub = "4 × 2";
        drawImpactBanner(W / 2, 118, 960, 62, BannerTone::Success, "EQUIPE APROVADA!", sub);
        drawPlayerGridReal(g, -1, g.proposedTeam, {}, 196, 0.0, 2, -1, false);
        drawFooter({{"A", "Ir à missão"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 0, 0.0);
        return;
    }

    if (id == "execucao") {
        auto g = makeDemoState(6, 1, 0, 1, 0);
        g.missionCards = {1, -1, -1};
        drawScoreBarReal(g, 0.0);
        drawImpactBanner(W / 2, 114, 960, 56, BannerTone::Neutral,
                         "MISSÃO", "1 / 3 cartas");

        int qn = int(g.missionQueue.size());
        int gap = 18, cw = 196, ch = 196;
        int sx = (W - (qn * cw + (qn - 1) * gap)) / 2, cyTop = 188;
        for (int i = 0; i < qn; i++) {
            int seat = g.missionQueue[i];
            const auto& p = g.players[seat];
            bool submitted = (g.missionCards[i] >= 0);
            bool isTurn = (i == 1);
            int x = sx + i * (cw + gap), y = cyTop + (isTurn ? -6 : 0);
            Uint8 alpha = (submitted || isTurn) ? 255 : 190;
            PlayerBannerSpec banner;
            banner.kind = PlayerBannerKind::Square;
            banner.name = p.name;
            banner.avatarIdx = seat % 18;
            banner.alpha = alpha;
            banner.border = hex(UiTheme::HEX_ID_BORDA);
            banner.borderW = 3;
            banner.radius = 22;
            banner.focused = isTurn;
            banner.focusAccent = hex(UiTheme::HEX_ID_SELECIONANDO);
            banner.t = 0.8;
            banner.shadowAlpha = 125;
            banner.pad = 3;
            banner.namePx = 48;
            banner.nameY = ch - 34;
            banner.gradientH = 92;
            banner.state = submitted ? CardState::Approved
                           : isTurn ? CardState::YourTurn : CardState::Waiting;
            drawPlayerBanner(x, y, cw, ch, banner);
        }

        int cardY = 404, cardH = 238, cardW = 556;
        int leftX = W / 2 - cardW - 22, rightX = W / 2 + 22;
        ChoiceCardSpec success;
        success.kind = ChoiceCardKind::Large;
        success.glyph = "Y"; success.title = "SUCESSO"; success.sub = "";
        success.hint = "Em segredo"; success.icon = "v16_check";
        success.topCol = hex(0x113B66); success.botCol = hex(0x091F38);
        success.border = C_RES; success.titleColor = C_TEXT; success.subColor = C_CMD;
        success.iconColor = C_ACCENT; success.iconBoxFill = hex(UiTheme::HEX_RES_CHIP_BG);
        drawChoiceCard(leftX, cardY, cardW, cardH, success);

        ChoiceCardSpec sabotage;
        sabotage.kind = ChoiceCardKind::Large;
        sabotage.glyph = "A"; sabotage.title = "SABOTAR"; sabotage.sub = "";
        sabotage.hint = "Em segredo"; sabotage.icon = "v16_x";
        sabotage.topCol = hex(0x52131E); sabotage.botCol = hex(0x2E0A11);
        sabotage.border = C_SPY; sabotage.titleColor = C_TEXT; sabotage.subColor = hex(UiTheme::HEX_SPY_TEXT);
        sabotage.iconColor = hex(UiTheme::HEX_SPY_TEXT); sabotage.iconBoxFill = hex(UiTheme::HEX_SPY_CHIP_BG);
        drawChoiceCard(rightX, cardY, cardW, cardH, sabotage);
        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, 0.0);
        return;
    }

    if (id == "intersticial_votacao" || id == "intersticial_missao") {
        auto g = makeDemoState(6, 1, 0, 1, 1);
        drawScoreBarReal(g, 0.0);
        Interstitial in;
        if (id == "intersticial_votacao")
            in.show("v16_users", "VOTAÇÃO", "Aprovar ou rejeitar?", C_AMBER);
        else
            in.show("v16_shield", "MISSÃO", "Cada um joga a sua carta, em segredo", C_GREEN);
        in.age = 0.7; // meio da animação (entrada completa, antes de sair)
        in.render();
        return;
    }

    if (id == "revelacao_embaralhando" || id == "revelacao_revelada") {
        auto g = makeDemoState(6, 1, 1, 1, 0);
        drawScoreBarReal(g, 0.0);
        int n = 3;
        const int cardWFull = 224, cardH = 328, cardGap = 26;
        int totalW = n * cardWFull + (n - 1) * cardGap;
        int bx0 = (W - totalW) / 2;
        if (id == "revelacao_embaralhando") {
            drawImpactBanner(W / 2, 122, 1020, 68, BannerTone::Neutral,
                             "EMBARALHANDO CARTAS EM SIGILO...",
                             "Ordem 100% misturada — ninguém sabe quem jogou qual carta!");
            double elapsed = 0.85, prog = elapsed / 2.1, spread = sin(prog * 3.14159265);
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
            drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, 0.0);
        } else {
            int cards[3] = {1, 0, 1};
            drawImpactBanner(W / 2, 122, 1080, 72, BannerTone::Fail,
                             "OPERAÇÃO 2 — MISSÃO SABOTADA!",
                             "1 sabotagem");
            for (int i = 0; i < n; i++) {
                int cx = bx0 + i * (cardWFull + cardGap) + cardWFull / 2;
                bool suc = cards[i] == 1;
                int x = cx - cardWFull / 2, y = 228;
                roundedRect(x + 6, y + 12, cardWFull, cardH, 22, {0, 0, 0, 165}, {0, 0, 0, 0}, 0);
                roundedRectGrad(x, y, cardWFull, cardH, 22,
                                suc ? hex(UiTheme::HEX_ROLE_BLUE_TOP) : hex(UiTheme::HEX_ROLE_RED_TOP),
                                suc ? hex(UiTheme::HEX_ROLE_BLUE_BOT) : hex(UiTheme::HEX_ROLE_RED_BOT),
                                suc ? C_RES : C_SPY, 3);
                roundedRect(cx - 62, y + 54, 124, 124, 24,
                            suc ? hex(UiTheme::HEX_RES_CHIP_BG) : hex(UiTheme::HEX_SPY_CHIP_BG),
                            suc ? C_RES : C_SPY, 2);
                drawSpriteTinted(suc ? "v16_check" : "v16_x", cx - 39, y + 77, 78, 78,
                                 suc ? C_ACCENT : hex(UiTheme::HEX_SPY_TEXT));
                drawText(g_fontDisp800, suc ? "SUCESSO" : "SABOTAGEM", 36, C_TEXT, cx, y + 230, 1);
            }
            drawFooter({{"A", "Continuar"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 0, 0.0);
        }
        return;
    }

    if (id == "tiro_final") {
        auto g = makeDemoState(6, 3, 1, 3, 0);
        drawScoreBarReal(g, 0.0);
        drawImpactBanner(W / 2, 120, 1020, 62, BannerTone::Fail,
                         "TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE",
                         "Bruna 2, mire no Comandante e SEGURE (A) por 1,2 segundo para atirar!");
        drawPlayerGridReal(g, 0, {}, {2}, 198, 0.0, 0, -1, true);
        drawFooter({{"D-Pad", "Mirar alvo"}, {"Segurar A", "Segure para atirar"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 1, 0.0);
        return;
    }

    if (id == "fim_de_jogo") {
        auto g = makeDemoState(6, 3, 1, 3, 0);
        g.phase = Phase::GameOver;
        drawScoreBarReal(g, 0.0);
        drawImpactBanner(W / 2, 114, 1208, 68, BannerTone::Resistance,
                         "A RESISTÊNCIA VENCEU!", "O Assassino errou o tiro final!");

        struct Trophy { const char* title; int pid; const char* stat; Color col; };
        Trophy tr[3] = {
            {"MAIS CONVOCADO", 0, "4 missões", C_ACCENT},
            {"MAIS DESCONFIADO", 5, "5 rejeições", hex(UiTheme::HEX_SPY_TEXT)},
            {"MAIS CONFIANTE", 1, "6 aprovações", hex(UiTheme::HEX_GREEN_ICON)},
        };
        const int tGap = 18, tW = (1184 - 2 * tGap) / 3, tH = 104, tY = 196;
        for (int k = 0; k < 3; k++) {
            int tx = 48 + k * (tW + tGap);
            const auto& tp = g.players[tr[k].pid];
            roundedRectGrad(tx, tY, tW, tH, 16, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), C_BORDER, 2);
            drawAgentAvatarV16(tx + 12, tY + 12, 68, 68, tp.name, 0, 255, false, tr[k].pid % 10, {0, 0, 0, 0});
            drawSpriteTinted("v16_trophy", tx + tW - 44, tY + 14, 28, 28, tr[k].col);
            drawText(g_fontUi800, tr[k].title, 15, tr[k].col, tx + 92, tY + 24);
            drawPlayerName(tp.name, 38, C_TEXT, tx + 92, tY + 56, tW - 150, 0);
            drawText(g_fontUi700, tr[k].stat, 16, C_TEXT2, tx + 92, tY + 86);
        }

        int n = 6, cols = 3, gapX = 14, gapY = 14;
        int cw = (1184 - (cols - 1) * gapX) / cols, ch = 156, gridY = 314;
        for (int i = 0; i < n; i++) {
            int r = i / cols, col = i % cols;
            int x = 48 + col * (cw + gapX), y = gridY + r * (ch + gapY);
            const auto& p = g.players[i];
            auto meta = roleMeta(p.role);
            bool spy = (p.faction == Faction::Spy);
            Color rc = spy ? C_SPY : C_RES;
            roundedRectGrad(x, y, cw, ch, 16, hex(UiTheme::HEX_CARD_TOP),
                            hex(UiTheme::HEX_CARD_BOT), rc, 2);
            drawAgentAvatarV16(x + 10, y + 10, 104, ch - 20, p.name, i + 1, 255, false, i % 10);
            int tx = x + 124;
            drawCardStateEffect(x, y, cw, ch, 16,
                                spy ? CardState::Sabotage : CardState::Success, 0.8, 255, true);
            drawPlayerName(p.name, 46, C_TEXT, tx, y + 66, cw - 134, 0);
            drawText(g_fontUi800, meta.name, 20,
                     spy ? hex(UiTheme::HEX_SPY_SOFT) : hex(UiTheme::HEX_BLUE_SOFT), tx, y + 112);
        }
        drawFooter({{"A", "Revanche"}, {"X", "Dossiê"}, {"B", "Voltar ao menu"}}, 0, 0.0);
        return;
    }

    if (id == "pausa") {
        using namespace UiTheme;
        auto g = makeDemoState(6, 1, 1, 2, 1);
        drawScoreBarReal(g, 0.0);
        renderConvokeHelper(g);

        setColor({4, 7, 11, 232}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
        int px = 64, py = 46, pw = 1152, ph = 588;
        drawCardShadow(px + 2, py, pw, ph, 26, 180, 12);
        roundedRectGrad(px, py, pw, ph, 26, hex(HEX_ID_FUNDO), hex(HEX_ID_FUNDO_ESCURO), hex(HEX_ID_BORDA), 3);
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
            bool f = (i == 0);
            if (f) focusGlow(lx, iy, lw, 64, 16, hex(HEX_ID_SELECIONANDO), 0.0);
            roundedRect(lx, iy, lw, 64, 16, f ? hex(0x132238) : hex(0x0B111C), f ? hex(HEX_ID_SELECIONANDO) : hex(0x313842), f ? 3 : 2);
            drawSpriteTinted(items[i].ico, lx + 18, iy + 17, 30, 30, items[i].danger ? hex(0xFCA5A5) : (f ? items[i].acc : C_TEXT2));
            drawText(g_fontDisp800, items[i].label, 27, items[i].danger ? hex(0xFCA5A5) : hex(0xFFFFFF), lx + 62, iy + 23);
            drawText(g_fontDisp600, items[i].sub, 18, C_TEXT2, lx + 62, iy + 48);
        }
        setColor(hex(0x313842));
        SDL_Rect sep{px + 576, py + 28, 2, ph - 56}; SDL_RenderFillRect(g_ren, &sep);
        int rx = px + 604, rw = 514;
        drawText(g_fontDisp800, "STATUS DA PARTIDA", 32, hex(HEX_ID_DOURADO), rx, py + 40);
        roundedRectGrad(rx, py + 76, rw, 122, 18, hex(0x0A1220), hex(0x060B11), hex(0x313842), 2);
        drawSpriteTinted("v16_shield", rx + 24, py + 112, 52, 52, hex(HEX_ID_VOTOU));
        drawText(g_fontDisp800, "RESISTÊNCIA", 20, hex(0x93C5FD), rx + 88, py + 112);
        drawText(g_fontDisp800, "1", 54, hex(0xFFFFFF), rx + 88, py + 158);
        drawText(g_fontDisp800, "×", 38, C_MUTED, rx + rw / 2, py + 138, 1);
        drawSpriteTinted("v16_mask", rx + rw - 76, py + 112, 52, 52, hex(HEX_ID_ALVO));
        drawText(g_fontDisp800, "ESPIÕES", 20, hex(0xFCA5A5), rx + rw - 88, py + 112, 2);
        drawText(g_fontDisp800, "1", 54, hex(0xFFFFFF), rx + rw - 88, py + 158, 2);

        std::pair<std::string, std::string> rows[4] = {
            {"Rodada atual", "Rodada 3 · equipe de 4"}, {"Rejeições seguidas", "1 de 5"},
            {"Líder da rodada", "Thiago"}, {"Regras ativas", "Completo · 6 agentes"}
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
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Confirmar"}, {"B", "Voltar ao jogo"}}, 1, 0.0);
        return;
    }

    if (id == "dossie") {
        auto g = makeDemoState(6, 1, 1, 2, 1);
        drawScoreBarReal(g, 0.0);
        renderConvokeHelper(g);
        DossierData d;
        d.g = &g; d.page = 1; d.slide = 1.0;
        d.famResWins = 3; d.famSpyWins = 2; d.famGames = 5;
        renderDossierV16(d, 0.0);
        return;
    }
}

static bool saveSurfacePng(SDL_Surface* surf, const std::string& outPath) {
    return IMG_SavePNG(surf, outPath.c_str()) == 0;
}

int main(int argc, char** argv) {
    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        fprintf(stderr, "SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }
    IMG_Init(IMG_INIT_PNG);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");

    // Escala de saída: último argumento opcional "1080" = dock/TV.
    bool docked = false;
    for (int i = 1; i < argc; i++) if (std::string(argv[i]) == "1080") docked = true;
    const int outW = docked ? 1920 : W, outH = docked ? 1080 : H;
    g_renderScale = UiScale::scaleForOutput(outW, outH);

    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, outW, outH, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surf) { fprintf(stderr, "Surface failed\n"); return 1; }
    g_ren = SDL_CreateSoftwareRenderer(surf);
    if (!g_ren) { fprintf(stderr, "Renderer failed\n"); return 1; }
    SDL_RenderSetIntegerScale(g_ren, SDL_FALSE);
    SDL_RenderSetLogicalSize(g_ren, W, H);
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);

    g_romfsPrefix = "native/romfs/";
    loadAllFonts();
    bool rmlOk = g_rml.init(g_ren, g_romfsPrefix, nullptr, nullptr) && g_rmlApp.init(g_rml);
    if (!rmlOk) fprintf(stderr, "[AVISO] RmlUi nao inicializou no preview; usando fallback SDL2\n");

    if (argc >= 2 && std::string(argv[1]) == "--bench-rmlui") {
        if (!rmlOk) { fprintf(stderr, "[ERRO] RmlUi falhou ao iniciar!\n"); return 2; }
        std::string verPill = std::string("v") + APP_VERSION_STR;
        g_rmlApp.setLayer(rml_app::Layer::Home);
        g_rmlApp.home.sync(true, 0, "8 jogadores", "Rodada 2 de 5", verPill, false, 1);
        g_rml.render(g_ren);

        g_rml.processTouchDown(1020, 548);
        g_rml.processTouchUp(1020, 548);
        auto evUpdCard = g_rmlApp.home.takeClick();

        g_rml.processTouchDown(920, 280);
        g_rml.processTouchUp(920, 280);
        auto evCont = g_rmlApp.home.takeClick();

        g_rmlApp.home.sync(true, 4, "8 jogadores", "Rodada 2 de 5", verPill, true, 1);
        g_rml.render(g_ren);
        g_rml.processTouchDown(720, 435);
        g_rml.processTouchUp(720, 435);
        auto evPopConfirm = g_rmlApp.home.takeClick();
        g_rmlApp.home.sync(true, 0, "8 jogadores", "Rodada 2 de 5", verPill, false, 1);

        Uint64 freq = SDL_GetPerformanceFrequency();
        const int N = 120;
        Uint64 u0 = SDL_GetPerformanceCounter();
        for (int i = 0; i < N; i++) {
            g_rmlApp.home.sync(true, (i / 15) % 5, "8 jogadores", "Rodada 2 de 5", verPill, false, 1);
            g_rml.ctx->Update();
        }
        Uint64 u1 = SDL_GetPerformanceCounter();
        double updMs = double(u1 - u0) * 1000.0 / double(freq) / double(N);
        double updFps = 1000.0 / std::max(0.001, updMs);

        printf("[RmlUi Bench] %dx%d dp=%.3f premul=%d | CPU Update: %.3f ms/frame (%.0f FPS equiv.)\n",
               outW, outH, double(g_rml.dpRatio),
               (g_rml.renIf && g_rml.renIf->usesPremultipliedBlend()) ? 1 : 0,
               updMs, updFps);
        printf("[RmlUi Touch] card-update=%s card-continue=%s popup-confirm=%s\n",
               evUpdCard == rml_home::ClickEvent::CardUpdate ? "OK" : "FAIL",
               evCont == rml_home::ClickEvent::CardContinue ? "OK" : "FAIL",
               evPopConfirm == rml_home::ClickEvent::PopupConfirm ? "OK" : "FAIL");
        g_rmlApp.shutdown();
        g_rml.shutdown();
        uiShutdown();
        SDL_DestroyRenderer(g_ren);
        SDL_FreeSurface(surf);
        IMG_Quit();
        SDL_Quit();
        return (evUpdCard == rml_home::ClickEvent::CardUpdate &&
                evCont == rml_home::ClickEvent::CardContinue &&
                evPopConfirm == rml_home::ClickEvent::PopupConfirm) ? 0 : 3;
    }

    if (argc >= 2 && std::string(argv[1]) == "--v0192") {
        if (!rmlOk) { fprintf(stderr, "[ERRO] RmlUi falhou ao iniciar!\n"); return 2; }
        std::string dir = (argc >= 3 && std::string(argv[2]) != "1080") ? argv[2] : "preview_real";
        mkdir(dir.c_str(), 0755);

        std::mt19937 rng(42);
        g_game = makeDemoState(8, 1, 0, 1, 1);
        g_rmlApp.gameState = &g_game;
        g_rmlApp.rng = &rng;
        g_rmlApp.p1.versionStr = std::string("v") + APP_VERSION_STR;
        g_rmlApp.p1.savePlayers = 8;
        g_rmlApp.p1.saveRound = 2;
        g_rmlApp.p1.saveResScore = 1;
        g_rmlApp.p1.saveSpyScore = 0;
        g_rmlApp.p1.saveMissionState[0] = 1;

        auto renderShot = [&](const std::string& filename) {
            SDL_SetRenderDrawColor(g_ren, 11, 18, 29, 255);
            SDL_RenderClear(g_ren);
            g_rml.ctx->Update();
            g_rml.render(g_ren);
            SDL_RenderPresent(g_ren);
            std::string path = dir + "/" + filename;
            if (saveSurfacePng(surf, path)) printf("[OK] %s\n", path.c_str());
            else fprintf(stderr, "[ERRO] %s: %s\n", path.c_str(), IMG_GetError());
        };

        // 01 Home
        g_rmlApp.setLayer(rml_app::Layer::Home);
        g_rmlApp.home.sync(true, 0, "8 jogadores", "Rodada 2 de 5", g_rmlApp.p1.versionStr, false, 1);
        renderShot("01_home.png");

        // Parte 1
        g_rmlApp.setLayer(rml_app::Layer::Part1);
        g_rmlApp.p1.popup.open = false;

        g_rmlApp.p1.page = rml_part1::Page::Modo; g_rmlApp.p1.modoFocus = 0;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("02_modo.png");

        g_rmlApp.p1.page = rml_part1::Page::Quantidade; g_rmlApp.p1.playerCount = 8;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("03_quantidade.png");

        g_rmlApp.p1.page = rml_part1::Page::Controles; g_rmlApp.p1.controlMode = 0; g_rmlApp.p1.ctrlFocus = 0;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("04_controles.png");

        g_rmlApp.p1.page = rml_part1::Page::Testar;
        g_rmlApp.p1.testChecked[0] = true; g_rmlApp.p1.testChecked[3] = true; g_rmlApp.p1.testLit[8] = true;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("05_testar.png");

        g_rmlApp.p1.page = rml_part1::Page::RegrasPartida; g_rmlApp.p1.completeMode = true; g_rmlApp.p1.rpFocus = 1;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("06_regras_partida.png");

        g_rmlApp.p1.page = rml_part1::Page::Continuar; g_rmlApp.p1.contFocus = 0;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("07_continuar.png");

        g_rmlApp.p1.page = rml_part1::Page::Regras; g_rmlApp.p1.ruleStep = 0; g_rmlApp.p1.ruleFocus = 1;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("08_regras.png");

        g_rmlApp.p1.page = rml_part1::Page::Ajustes; g_rmlApp.p1.settingsTab = 0; g_rmlApp.p1.settingsFocus = 0;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("09_ajustes.png");

        g_rmlApp.p1.settingsTab = 3; g_rmlApp.p1.agentIdx = 0; g_rmlApp.p1.agentName = "Thiago";
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("09b_ajustes_agentes.png");

        g_rmlApp.p1.page = rml_part1::Page::Atualizar; g_rmlApp.p1.updFocus = 0;
        g_rmlApp.part1.sync(g_rmlApp.p1); renderShot("10_atualizar.png");

        // Parte 2
        g_rmlApp.setLayer(rml_app::Layer::Part2);
        g_rmlApp.initSeatsForCount(8);
        g_rmlApp.p2.cursor = 0;
        g_rmlApp.p2.phase = rml_part2::Phase::Quem;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("11_quem_8p.png");

        g_rmlApp.syncP2FromGameState();
        g_rmlApp.p2.phase = rml_part2::Phase::PreJogo; g_rmlApp.p2.autoProgressPct = 40;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("12_prejogo.png");

        g_rmlApp.p2.phase = rml_part2::Phase::Cortina; g_rmlApp.p2.rolePersonIdx = 0; g_rmlApp.p2.autoProgressPct = -1;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("13_papel_cortina.png");

        g_rmlApp.fillRoleScreen(0);
        g_rmlApp.p2.phase = rml_part2::Phase::Papel;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("14_papel_resistencia.png");

        g_rmlApp.fillRoleScreen(2);
        g_rmlApp.p2.phase = rml_part2::Phase::Papel;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("15_papel_infiltrado.png");

        g_rmlApp.p2.phase = rml_part2::Phase::Debate;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("16_debate_start.png");

        g_rmlApp.p2.phase = rml_part2::Phase::RodadaIntro; g_rmlApp.p2.introEyebrow = "Rodada 2"; g_rmlApp.p2.autoProgressPct = 35;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("16b_rodada_intro.png");

        g_rmlApp.p2.phase = rml_part2::Phase::Equipe; g_rmlApp.p2.scorePanel = 0; g_rmlApp.p2.cursor = 1; g_rmlApp.p2.autoProgressPct = -1;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("17_equipe_8p.png");

        g_rmlApp.p2.scorePanel = 1;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("17b_equipe_placar_rodadas.png");

        // Equipe 5p & 10p checks
        g_game = makeDemoState(5, 1, 0, 1, 0);
        g_rmlApp.syncP2FromGameState();
        g_rmlApp.p2.phase = rml_part2::Phase::Equipe; g_rmlApp.p2.scorePanel = 0; g_rmlApp.p2.cursor = 0;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("17c_equipe_5p.png");

        g_game = makeDemoState(10, 1, 1, 2, 1);
        g_rmlApp.syncP2FromGameState();
        g_rmlApp.p2.phase = rml_part2::Phase::Equipe; g_rmlApp.p2.scorePanel = 0; g_rmlApp.p2.cursor = 2;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("17d_equipe_10p.png");

        // Volta p/ 8p para restante
        g_game = makeDemoState(8, 1, 0, 1, 1);
        g_rmlApp.syncP2FromGameState();

        g_rmlApp.p2.phase = rml_part2::Phase::Dossie;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("18_dossie.png");

        g_rmlApp.p2.phase = rml_part2::Phase::Votacao;
        g_rmlApp.p2.votes = {1, 0, 1, -1, -1, -1, -1, -1};
        g_rmlApp.p2.voterIdx = 3; g_rmlApp.p2.simultaneous = false; g_rmlApp.p2.openVote = false;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("19b_votacao_ativa.png");

        g_rmlApp.p2.phase = rml_part2::Phase::VotacaoResultado;
        g_rmlApp.p2.votes = {1, 0, 1, 1, 1, 0, 1, 1};
        g_rmlApp.p2.voteApproved = true; g_rmlApp.p2.voteYesCount = 6; g_rmlApp.p2.voteNoCount = 2; g_rmlApp.p2.autoProgressPct = 45;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("19_votacao_resultado.png");

        g_rmlApp.p2.phase = rml_part2::Phase::Missao;
        g_rmlApp.p2.missionTeam = {0, 2, 4, 5};
        g_rmlApp.p2.missionDone = {1, 1, 0, 0};
        g_rmlApp.p2.missionQueueIdx = 2; g_rmlApp.p2.autoProgressPct = -1;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("20b_missao_ativa.png");

        g_rmlApp.p2.phase = rml_part2::Phase::Revelacao;
        g_rmlApp.p2.revealCards = {1, 0, 1, 1};
        g_rmlApp.p2.revealShuffling = true; g_rmlApp.p2.revealFlippedCount = 0; g_rmlApp.p2.revealElapsed = 1.6;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("21_revelacao_embaralha.png");

        g_rmlApp.p2.revealShuffling = false; g_rmlApp.p2.revealFlippedCount = 4; g_rmlApp.p2.revealResWon = false;
        g_rmlApp.p2.revealElapsed = 8.0; g_rmlApp.p2.autoProgressPct = 60;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("21b_revelacao_cartas.png");

        g_rmlApp.p2.phase = rml_part2::Phase::TiroFinal; g_rmlApp.p2.cursor = 0; g_rmlApp.p2.autoProgressPct = -1;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("22_tiro_final.png");

        g_rmlApp.p2.phase = rml_part2::Phase::Fim; g_rmlApp.p2.resWonGame = true; g_rmlApp.p2.resScore = 3; g_rmlApp.p2.spyScore = 1; g_rmlApp.p2.fimFocus = 0;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("23_fim_de_jogo.png");

        g_rmlApp.p2.phase = rml_part2::Phase::Pausa; g_rmlApp.p2.pauseFocus = 0;
        g_rmlApp.part2.sync(g_rmlApp.p2); renderShot("24_pausa.png");

        printf("\nExportadas todas as telas v0.19.2 (%dx%d) em %s/\n", outW, outH, dir.c_str());
    } else if (argc >= 2 && std::string(argv[1]) == "--all") {
        std::string dir = (argc >= 3) ? argv[2] : "preview_real";
        if (argc >= 4) g_avatarStyle = atoi(argv[3]);
        mkdir(dir.c_str(), 0755);

        struct Job { const char* file; const char* id; int n; };
        Job jobs[] = {
            {"01_home_com_save.png",          "home_com_save",         6},
            {"01_home_sem_save.png",          "home_sem_save",         6},
            {"02_fluxo_tv_ou_tabuleiro.png",  "fluxo_tv_ou_tabuleiro", 6},
            {"02_fluxo_qtd_jogadores.png",    "fluxo_qtd_jogadores",   8},
            {"02_central_controles.png",      "central_controles",     6},
            {"02_central_agentes.png",        "central_agentes",       8},
            {"02_setup_aba1_como_jogar.png",  "setup_aba1",            6},
            {"02_setup_aba2_regras.png",      "setup_aba2",            6},
            {"02_setup_aba2_classico.png",    "setup_aba2_classico",   6},
            {"02_setup_aba3_jogadores_5p.png","setup_aba3",            5},
            {"02_setup_aba3_jogadores_8p.png","setup_aba3",            8},
            {"02_setup_aba3_jogadores_10p.png","setup_aba3",          10},
            {"03_papel_olhos_fechados.png",   "papel_olhos",           6},
            {"03_papel_cortina.png",          "papel_cortina",         6},
            {"03_papel_revelado_azul.png",    "papel_azul",            6},
            {"03_papel_revelado_vermelho.png","papel_vermelho",        6},
            {"04_convocacao_6p.png",          "convocacao",            6},
            {"04_convocacao_8p.png",          "convocacao",            8},
            {"04_convocacao_10p.png",         "convocacao",           10},
            {"05_votacao_secreta.png",        "votacao_secreta",       6},
            {"05_votacao_resultado.png",      "votacao_resultado",     6},
            {"06_execucao_missao.png",        "execucao",              6},
            {"07_revelacao_embaralhando.png", "revelacao_embaralhando",6},
            {"07_revelacao_revelada.png",     "revelacao_revelada",    6},
            {"08_tiro_final.png",             "tiro_final",            6},
            {"09_fim_de_jogo.png",            "fim_de_jogo",           6},
            {"10_pausa.png",                  "pausa",                 6},
            {"11_dossie.png",                 "dossie",                6},
            {"12_intersticial_votacao.png",   "intersticial_votacao",  6},
            {"12_intersticial_missao.png",    "intersticial_missao",   6},
            {"13_tabuleiro_mesa_6p.png",      "tabuleiro_mesa",        6},
            {"14_tabuleiro_mesa_10p.png",     "tabuleiro_mesa",       10},
            {"15_tabuleiro_votacao.png",      "tabuleiro_voto",        6},
            {"16_tabuleiro_revelacao.png",    "tabuleiro_revelacao",   6},
            {"17_confira_a_mesa.png",         "revisao",               8},
        };
        int ok = 0;
        for (const auto& j : jobs) {
            drawScreenById(j.id, j.n);
            SDL_RenderPresent(g_ren);
            std::string path = dir + "/" + j.file;
            if (saveSurfacePng(surf, path)) { printf("[OK] %s\n", path.c_str()); ok++; }
            else fprintf(stderr, "[ERRO] %s: %s\n", path.c_str(), IMG_GetError());
        }
        printf("\nExportados %d/%zu screenshots %dx%d em %s/\n", ok, sizeof(jobs) / sizeof(jobs[0]), outW, outH, dir.c_str());
    } else {
        std::string screen = (argc > 1) ? argv[1] : "home_com_save";
        std::string outPath = (argc > 2) ? argv[2] : "preview_real/preview.png";
        int n = (argc > 3) ? atoi(argv[3]) : 6;
        if (argc > 4) g_avatarStyle = atoi(argv[4]);
        drawScreenById(screen, n);
        SDL_RenderPresent(g_ren);
        if (!saveSurfacePng(surf, outPath)) {
            fprintf(stderr, "IMG_SavePNG failed: %s\n", IMG_GetError());
            return 1;
        }
        printf("Saved %s (%dx%d)\n", outPath.c_str(), outW, outH);
    }

    g_rmlApp.shutdown();
    g_rml.shutdown();
    uiShutdown();
    SDL_DestroyRenderer(g_ren);
    SDL_FreeSurface(surf);
    IMG_Quit();
    SDL_Quit();
    return 0;
}
