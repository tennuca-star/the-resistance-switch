// render_preview.cpp — Exporta screenshots 1280x720 100% fiéis ao que roda no Nintendo Switch hoje!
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
#include "ui_setup.h"
#include "ui_role.h"
#include "ui_convoke.h"

static const char* kDemoNames[10] = {
    "ANA", "BRUNO", "CARLA", "DIEGO", "ELENA",
    "FELIPE", "GABI", "HUGO", "INES", "JOAO"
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
    return "portrait_" + std::to_string(std::max(0, p.id) % 10);
}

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

    // Rodada 1 concluída com sucesso (Resistência 1x0)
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

// ---------- CÓPIA EXATA DO drawScoreBar() QUE RODA NO SWITCH HOJE (main.cpp:394) ----------
static void drawScoreBarReal(const game::GameState& g, double t = 0.0, int timerSec = 0) {
    setColor({8, 12, 19, 240});
    SDL_Rect topBg{0, 0, W, 110};
    SDL_RenderFillRect(g_ren, &topBg);
    setColor(C_BORDER);
    SDL_Rect botBorder{0, 109, W, 1};
    SDL_RenderFillRect(g_ren, &botBorder);

    // Asa esquerda: RESISTÊNCIA (w=348, padding 48)
    setColor({11, 43, 74, 155});
    SDL_Rect leftWing{0, 0, 348, 107}; SDL_RenderFillRect(g_ren, &leftWing);
    setColor(C_RES);
    SDL_Rect leftLine{0, 107, 348, 3}; SDL_RenderFillRect(g_ren, &leftLine);
    roundedRect(48, 24, 62, 62, 14, {46, 155, 255, 42}, C_RES, 2);
    drawSpriteTinted("v16_shield", 58, 34, 42, 42, C_ACCENT);
    drawText(g_fontUi800, "RESISTÊNCIA", 15, C_CMD, 126, 36);
    drawText(g_fontDisp800, std::to_string(g.resistanceScore), 42, C_TEXT, 126, 72);
    int swBlue = textWidth(g_fontDisp800, std::to_string(g.resistanceScore), 42);
    drawText(g_fontDisp700, " / 3", 24, C_MUTED, 126 + swBlue + 2, 78);

    // Asa direita: ESPIÕES (w=348, padding 48)
    setColor({58, 14, 21, 155});
    SDL_Rect rightWing{W - 348, 0, 348, 107}; SDL_RenderFillRect(g_ren, &rightWing);
    setColor(C_SPY);
    SDL_Rect rightLine{W - 348, 107, 348, 3}; SDL_RenderFillRect(g_ren, &rightLine);
    roundedRect(W - 48 - 62, 24, 62, 62, 14, {224, 51, 63, 42}, C_SPY, 2);
    drawSpriteTinted("v16_mask", W - 48 - 52, 34, 42, 42, hex(0xFF9AA3));
    int spyTextRight = W - 48 - 62 - 16;
    drawText(g_fontUi800, "ESPIÕES", 15, hex(0xFF9AA3), spyTextRight, 36, 2);
    int swSlash = textWidth(g_fontDisp700, " / 3", 24);
    drawText(g_fontDisp700, " / 3", 24, C_MUTED, spyTextRight, 78, 2);
    drawText(g_fontDisp800, std::to_string(g.spyScore), 42, C_TEXT, spyTextRight - swSlash - 2, 72, 2);

    // Centro: RODADA N + 5 pílulas ovais R1..R5 (68x30) + DEFCON
    int roundNum = std::min(5, g.missionIndex + 1);
    drawText(g_fontUi800, "RODADA " + std::to_string(roundNum), 15, C_TEXT2, W / 2, 20, 1);

    const int pw = 68, ph = 30, pgap = 12;
    int totalPw = 5 * pw + 4 * pgap;
    int px0 = (W - totalPw) / 2;
    for (int i = 0; i < 5; i++) {
        auto& r = g.missionResults[i];
        bool cur = (i == g.missionIndex && g.phase != game::Phase::GameOver);
        int st = 0;
        if (r.completed) st = (r.outcome == game::Faction::Resistance) ? 1 : 2;
        else if (cur) st = 3;
        int extra = cur ? int(round(2.5 * (0.5 + 0.5 * sin(t * 3.9)))) : 0;
        drawRoundPillV16(px0 + i * (pw + pgap) - extra, 36 - extra / 2, pw + extra * 2, ph + extra, i + 1, st, false);
    }

    if (timerSec > 0) {
        char tbuf[32]; snprintf(tbuf, sizeof(tbuf), "DEBATE %02d:%02d", timerSec / 60, timerSec % 60);
        drawText(g_fontUi800, tbuf, 13, C_TEXT2, W / 2 - 108, 88, 2);
    }
    int dStartX = W / 2 - 54;
    drawText(g_fontUi800, "REJEIÇÕES", 12, C_MUTED, dStartX - 10, 88, 2);
    for (int k = 0; k < 5; k++) {
        bool on = k < g.consecutiveRejections;
        int dx = dStartX + k * 20;
        fillCircle(dx, 88, 7, on ? hex(0xFFC2C8) : hex(0x46586E));
        fillCircle(dx, 88, 5, on ? C_SPY : hex(0x1B2839));
    }
}

// ---------- CÓPIA EXATA DO drawPlayerGrid() DE main.cpp:731 (Votação e Tiro Final) ----------
static void drawPlayerGridReal(const game::GameState& g, int focus, const std::vector<int>& marked,
                               const std::vector<int>& dimmed, int topY, double t,
                               int voteGridMode, int activeSeat, bool sniperMode) {
    int n = int(g.players.size());
    if (sniperMode) {
        int rows = (n <= 6) ? 1 : 2;
        int gapX = 16, gapY = 14;
        int w = (n == 5) ? 224 : (n == 6 ? 184 : (n <= 8 ? 284 : 224));
        int h = (rows == 1) ? 400 : 196;
        int topCount = (rows == 1) ? n : ((n + 1) / 2);
        int botCount = n - topCount;
        for (int i = 0; i < n; i++) {
            int r = (i < topCount) ? 0 : 1;
            int col = (r == 0) ? i : (i - topCount);
            int rowCount = (r == 0) ? topCount : botCount;
            int rowW = rowCount * w + (rowCount - 1) * gapX;
            int startX = (W - rowW) / 2;
            const auto& p = g.players[i];
            bool isDim = std::find(dimmed.begin(), dimmed.end(), i) != dimmed.end();
            bool f = (focus == i);
            int x = startX + col * (w + gapX);
            int y = topY + r * (h + gapY) + (f ? -6 : 0);
            int cx = x + w / 2;
            Uint8 alpha = isDim ? 148 : (f ? 255 : 196);

            if (f) focusGlow(x, y, w, h, 14, hex(0xFFC2C8), t);
            else roundedRect(x + 2, y + 8, w, h, 14, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

            roundedRectGrad(x, y, w, h, 14, hex(0x1C2C46), hex(0x111D2F), f ? hex(0xFFC2C8) : C_BORDER, 2, alpha);
            int imgH = h - 62;
            drawSpriteRect(playerPortraitKey(p), x + 4, y + 4, w - 8, imgH);
            if (isDim) {
                setColor({8, 12, 19, 140});
                SDL_Rect ov{x + 4, y + 4, w - 8, imgH}; SDL_RenderFillRect(g_ren, &ov);
            }
            roundedRect(x + 10, y + 10, 38, 28, 8, {8, 13, 21, 224}, hex(0x5B718C), 1);
            drawText(g_fontUi800, "P" + std::to_string(i + 1), 14, C_TEXT, x + 29, y + 24, 1);
            if (isDim) {
                roundedRect(x + w - 92, y + 10, 82, 24, 7, C_SPY, C_SPY, 0);
                drawText(g_fontUi800, "ATIRADOR", 12, C_TEXT, x + w - 51, y + 22, 1);
            } else if (f) {
                roundedRect(x + w - 116, y + 10, 106, 24, 7, C_SPY, C_SPY, 0);
                drawText(g_fontUi800, "COMANDANTE?", 12, C_TEXT, x + w - 63, y + 22, 1);
                int crossSz = (h >= 300) ? 104 : 72;
                drawSpriteTinted("v16_crosshair", cx - crossSz / 2, y + 4 + (imgH - crossSz) / 2, crossSz, crossSz, hex(0xFFD7DB));
            }
            setColor({8, 12, 19, 242});
            SDL_Rect bot{x + 2, y + h - 58, w - 4, 56}; SDL_RenderFillRect(g_ren, &bot);
            drawText(g_fontDisp800, p.name, (w >= 220) ? 30 : 25, isDim ? C_MUTED : C_TEXT, cx, y + h - 38, 1);
            drawText(g_fontUi800, isDim ? "FORA DA MIRA" : (f ? "ALVO MARCADO" : "SUSPEITO"),
                     13, f ? hex(0xFF9AA3) : C_MUTED, cx, y + h - 14, 1);
        }
        return;
    }

    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = 16;
    int gapY = (voteGridMode == 1) ? 12 : 16;
    int w = (cols == 3) ? 384 : (cols == 4 ? 284 : 224);
    int h = (voteGridMode == 1) ? 164 : ((voteGridMode == 2) ? 208 : 228);

    for (int i = 0; i < n; i++) {
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int startX = (W - rowW) / 2;

        const auto& p = g.players[i];
        bool isMarked = std::find(marked.begin(), marked.end(), i) != marked.end();
        bool isLeader = (i == g.leaderIndex);
        bool isTurn = (i == activeSeat);
        bool f = (focus == i) || isTurn;
        int curVote = (voteGridMode == 2) ? (g.voteBannerActive ? p.lastVote : g.votes[i]) : -1;
        int x = startX + col * (w + gapX);
        int y = topY + r * (h + gapY) + (f ? -6 : 0);
        bool bright = f || isMarked || voteGridMode == 2;
        Uint8 alpha = bright ? 255 : 196;

        if (f) focusGlow(x, y, w, h, 14, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, w, h, 14, {0, 0, 0, 115}, {0, 0, 0, 0}, 0);

        Color bd = C_BORDER, bgTop = hex(0x1C2C46), bgBot = hex(0x111D2F);
        if (voteGridMode == 2 && curVote >= 0) {
            bd = (curVote == 1) ? C_GREEN : C_SPY;
            bgTop = (curVote == 1) ? hex(0x103322) : hex(0x3A1118);
            bgBot = (curVote == 1) ? hex(0x0B1E16) : hex(0x210B10);
        } else if (f) bd = C_FOCUS;
        else if (isMarked) bd = C_RES;
        roundedRectGrad(x, y, w, h, 14, bgTop, bgBot, bd, 2, alpha);

        int histH = 38, mainH = h - histH;
        int strip = (w < 240) ? 84 : (w < 300 ? 112 : (h < 180 ? 128 : 150));
        drawSpriteRect(playerPortraitKey(p), x + 2, y + 2, strip - 2, mainH - 2);
        if (!bright) {
            setColor({8, 12, 19, 60});
            SDL_Rect veil{x + 2, y + 2, strip - 2, mainH - 2}; SDL_RenderFillRect(g_ren, &veil);
        }
        roundedRect(x + 8, y + 8, 36, 26, 7, {8, 13, 21, 224}, isLeader ? C_AMBER : hex(0x5B718C), 1);
        drawText(g_fontUi800, "P" + std::to_string(i + 1), 13, isLeader ? hex(0xF5D488) : C_TEXT, x + 26, y + 21, 1);

        if (isMarked) {
            int sSz = (strip >= 112) ? 38 : 30;
            int sx = x + strip - sSz - 6, sy = y + mainH - sSz - 6;
            roundedRect(sx, sy, sSz, sSz, 10, hex(0x0E3D24, 240), C_GREEN, 2);
            drawSpriteTinted("v16_swords", sx + 6, sy + 6, sSz - 12, sSz - 12, hex(0xB9F4D2));
        }

        int ix = x + strip + 12, iw = w - strip - 20;
        int namePx = (w >= 350) ? (h >= 210 ? 44 : 36) : (w >= 260 ? 34 : 28);
        Color nCol = C_TEXT; nCol.a = alpha;
        std::string nm = p.name;
        while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > iw) nm.pop_back();
        drawText(g_fontDisp800, nm, namePx, nCol, ix, y + 28, 0);

        int chipY = y + (h >= 200 ? 60 : 50);
        if (voteGridMode >= 1 && isMarked) {
            int cw2 = std::min(iw, 114);
            roundedRect(ix, chipY, cw2, 24, 7, hex(0x0E3D24), C_GREEN, 1);
            drawSpriteTinted("v16_swords", ix + 6, chipY + 4, 15, 15, hex(0xB9F4D2));
            drawText(g_fontUi800, "NA BATALHA", 11, hex(0xB9F4D2), ix + 24, chipY + 12, 0);
        }

        int stY = y + mainH - 38, stH = 30;
        std::string stTxt = "DISPONÍVEL";
        const char* stIco = nullptr;
        Color stBg = hex(0x0D1522, 220), stBd = C_BORDER, stCol = C_MUTED;
        if (voteGridMode == 2 && curVote >= 0) {
            bool app = (curVote == 1);
            stTxt = app ? "APROVOU" : "REJEITOU";
            stIco = app ? "v16_check" : "v16_x";
            stBg = app ? hex(0x0E3D24) : hex(0x4A121B);
            stBd = app ? C_GREEN : C_SPY;
            stCol = app ? hex(0x7DE8AE) : hex(0xFF9AA3);
        } else if (voteGridMode == 1 && isTurn) {
            stTxt = "SUA VEZ"; stIco = "v16_pass";
            stBg = hex(0x3B2B08); stBd = C_AMBER; stCol = hex(0xF5D488);
        } else if (voteGridMode == 1 && g.votes[i] >= 0) {
            stTxt = "VOTOU"; stIco = "v16_lock";
            stBg = hex(0x0E3054); stBd = C_RES; stCol = C_CMD;
        } else if (voteGridMode == 1) {
            stTxt = "AGUARDANDO";
        }
        roundedRect(ix, stY, iw, stH, 8, stBg, stBd, 1);
        int stFont = (w < 240) ? 12 : 14;
        if (stIco && iw >= 110) {
            int tw = textWidth(g_fontUi800, stTxt, stFont);
            int tx = ix + (iw - (16 + 5 + tw)) / 2;
            drawSpriteTinted(stIco, tx, stY + (stH - 16) / 2, 16, 16, stCol);
            drawText(g_fontUi800, stTxt, stFont, stCol, tx + 21, stY + stH / 2 + 1, 0);
        } else {
            drawText(g_fontUi800, stTxt, stFont, stCol, ix + iw / 2, stY + stH / 2 + 1, 1);
        }

        setColor({8, 12, 19, 235});
        SDL_Rect hBar{x + 2, y + mainH, w - 4, histH - 2}; SDL_RenderFillRect(g_ren, &hBar);
        setColor(C_BORDER);
        SDL_Rect hLine{x + 2, y + mainH, w - 4, 1}; SDL_RenderFillRect(g_ren, &hLine);
        int pillW = (w >= 350) ? 54 : (w >= 260 ? 46 : 38);
        int pillH = (w >= 350) ? 26 : (w >= 260 ? 24 : 22);
        int pGap = std::max(4, (w - 16 - 5 * pillW) / 4);
        int pStart = x + (w - (5 * pillW + 4 * pGap)) / 2;
        for (int m = 0; m < 5; m++) {
            const auto& mr = g.missionResults[m];
            int pst = 0;
            if (mr.completed) {
                bool inM = std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
                if (inM) pst = (mr.outcome == game::Faction::Resistance) ? 1 : 2;
            } else if (m == g.missionIndex) pst = isMarked ? 3 : 4;
            drawRoundPillV16(pStart + m * (pillW + pGap), y + mainH + (histH - pillH) / 2, pillW, pillH, m + 1, pst, true);
        }
    }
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

    if (id == "home_com_save" || id == "home_sem_save") {
        renderHomeV16(0.0, 1, id == "home_com_save", "Rodada 2 · Resistência 1 × 0", "0.9.1",
                      [](int, int, int, int, int) {}, true);
        return;
    }

    if (id == "setup_aba1" || id == "setup_aba2" || id == "setup_aba3") {
        SetupViewData sd;
        sd.tab = (id == "setup_aba1") ? 0 : (id == "setup_aba2" ? 1 : 2);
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
            rd.stage = 0; rd.playerName = "CARLA"; rd.seatNum = 3; rd.avatarIdx = 2;
        } else if (id == "papel_cortina") {
            rd.stage = 1; rd.playerName = "CARLA"; rd.seatNum = 3; rd.avatarIdx = 2; rd.holdProgress = 0.42;
        } else if (id == "papel_azul") {
            rd.stage = 2; rd.isRed = false; rd.playerName = "ANA"; rd.seatNum = 1; rd.avatarIdx = 0;
            rd.roleTitle = "COMANDANTE"; rd.roleIcon = "v16_shield";
            rd.roleDesc = "Você sabe quem são os Espiões. Guie a mesa sem se entregar ao Assassino.";
            rd.knownTitle = "ESPIÕES IDENTIFICADOS";
            rd.knownNote = "Convença a mesa sem revelar que você sabe.";
            rd.known = {{"CARLA", 3, 2, "ESPIÃO"}, {"FELIPE", 6, 5, "ESPIÃO"}};
        } else {
            rd.stage = 2; rd.isRed = true; rd.playerName = "CARLA"; rd.seatNum = 3; rd.avatarIdx = 2;
            rd.roleTitle = "ASSASSINO"; rd.roleIcon = "v16_crosshair";
            rd.roleDesc = "Sabote sem ser descoberto. Se a Resistência fizer 3 pontos, você terá 1 tiro final no Comandante.";
            rd.knownTitle = "ESPIÕES CONHECIDOS";
            rd.knownNote = "Seus aliados. Não se entreguem na mesa!";
            rd.known = {{"FELIPE", 6, 5, "SEU ALIADO"}};
        }
        renderRoleV16(rd, 0.0);
        return;
    }

    if (id == "convocacao") {
        auto g = makeDemoState(paramN, 1, 0, 1, 1);
        drawScoreBarReal(g, 0.0, 94);
        renderConvokeHelper(g);
        return;
    }

    if (id == "votacao_secreta") {
        auto g = makeDemoState(6, 1, 0, 1, 1);
        g.votes[0] = 1; g.votes[1] = 0; g.votes[2] = 1;
        drawScoreBarReal(g, 0.0);
        std::string sub = "EQUIPE: " + listNamesFull(g, g.proposedTeam) + " · 3 DE 6 JÁ VOTARAM";
        drawImpactBanner(W / 2, 118, 960, 58, hex(0x16233A, 245), C_BORDER, "VOTAÇÃO SECRETA", sub);
        drawPlayerGridReal(g, -1, g.proposedTeam, {}, 192, 0.0, 1, 3, false);

        int optY = 552, optH = 96, optW = 460;
        int lx = W / 2 - optW - 18, rx = W / 2 + 18;
        roundedRectGrad(lx, optY, optW, optH, 14, hex(0x103B24), hex(0x0A2416), C_GREEN, 2);
        drawGlyph(lx + 26, optY + optH / 2, "Y");
        drawText(g_fontDisp800, "APROVAR", 34, hex(0x7DE8AE), lx + 80, optY + 34);
        drawText(g_fontUi600, "Sem ninguém ver", 15, C_TEXT2, lx + 80, optY + 66);
        drawSpriteTinted("v16_check", lx + optW - 64, optY + 26, 44, 44, hex(0x7DE8AE));

        roundedRectGrad(rx, optY, optW, optH, 14, hex(0x47121A), hex(0x2B0A10), C_SPY, 2);
        drawGlyph(rx + 26, optY + optH / 2, "A");
        drawText(g_fontDisp800, "REJEITAR", 34, hex(0xFF9AA3), rx + 80, optY + 34);
        drawText(g_fontUi600, "Sem ninguém ver", 15, C_TEXT2, rx + 80, optY + 66);
        drawSpriteTinted("v16_x", rx + optW - 64, optY + 26, 44, 44, hex(0xFF9AA3));
        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, 0.0);
        return;
    }

    if (id == "votacao_resultado") {
        auto g = makeDemoState(6, 1, 0, 1, 1);
        g.voteBannerActive = true;
        drawScoreBarReal(g, 0.0);
        std::string sub = "4 APROVARAM × 2 REJEITARAM · EQUIPE: " + listNamesFull(g, g.proposedTeam);
        drawImpactBanner(W / 2, 118, 960, 62, hex(0x0C3520, 245), C_GREEN, "EQUIPE APROVADA!", sub);
        drawPlayerGridReal(g, -1, g.proposedTeam, {}, 196, 0.0, 2, -1, false);
        drawFooter({{"A", "Ir à missão"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 0, 0.0);
        return;
    }

    if (id == "execucao") {
        auto g = makeDemoState(6, 1, 0, 1, 0);
        g.missionCards = {1, -1, -1};
        drawScoreBarReal(g, 0.0);
        roundedRect(190, 120, 900, 44, 12, hex(0x141F31, 240), C_BORDER, 1);
        drawText(g_fontDisp700, "EXECUÇÃO SECRETA", 26, C_TEXT, 218, 142);
        std::string cntS = "1 DE 3 CARTAS SELADAS";
        int cwS = textWidth(g_fontUi800, cntS, 14) + 28;
        roundedRect(1072 - cwS, 127, cwS, 30, 15, hex(0x0A1422), C_ACCENT, 1);
        drawText(g_fontUi800, cntS, 14, C_ACCENT, 1072 - cwS / 2, 142, 1);

        int qn = int(g.missionQueue.size());
        int gap = 20, cw = 156, ch = 224;
        int sx = (W - (qn * cw + (qn - 1) * gap)) / 2, cyTop = 178;
        for (int i = 0; i < qn; i++) {
            int seat = g.missionQueue[i];
            const auto& p = g.players[seat];
            bool submitted = (g.missionCards[i] >= 0);
            bool isTurn = (i == 1);
            int x = sx + i * (cw + gap), y = cyTop + (isTurn ? -6 : 0);
            Uint8 alpha = (submitted || isTurn) ? 255 : 178;
            if (isTurn) focusGlow(x, y, cw, ch, 14, C_FOCUS, 0.0);
            else roundedRect(x + 2, y + 8, cw, ch, 14, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);
            roundedRectGrad(x, y, cw, ch, 14, hex(0x1C2C46), hex(0x111D2F), submitted ? C_GREEN : (isTurn ? C_FOCUS : C_BORDER), 2, alpha);
            drawSpriteRect(playerPortraitKey(p), x + 4, y + 4, cw - 8, ch - 64);
            roundedRect(x + 6, y + ch - 84, cw - 12, 22, 6, hex(0x0E3D24, 230), C_GREEN, 1);
            drawText(g_fontUi800, "NA BATALHA", 11, hex(0xB9F4D2), x + cw / 2, y + ch - 73, 1);
            if (submitted) {
                setColor({8, 30, 20, 155});
                SDL_Rect veil{x + 4, y + 4, cw - 8, ch - 64}; SDL_RenderFillRect(g_ren, &veil);
                roundedRect(x + 8, y + 66, cw - 16, 36, 8, hex(0x0A2E1A, 245), C_GREEN, 2);
                drawText(g_fontDisp800, "CARTA SELADA", 17, hex(0xB9F4D2), x + cw / 2, y + 84, 1);
            } else if (isTurn) {
                roundedRect(x + 18, y + 8, cw - 36, 22, 6, C_AMBER, C_AMBER, 0);
                drawText(g_fontUi800, "SUA VEZ!", 12, hex(0x241A02), x + cw / 2, y + 19, 1);
            }
            setColor({8, 12, 19, 240});
            SDL_Rect bot{x + 2, y + ch - 58, cw - 4, 56}; SDL_RenderFillRect(g_ren, &bot);
            drawText(g_fontDisp800, p.name, 26, C_TEXT, x + cw / 2, y + ch - 38, 1);
            drawText(g_fontUi800, submitted ? "CONFIRMADO" : (isTurn ? "SUA CARTA" : "AGUARDANDO"),
                     12, submitted ? hex(0x7DE8AE) : (isTurn ? C_ACCENT : C_MUTED), x + cw / 2, y + ch - 14, 1);
        }

        int cardY = 420, cardH = 224, cardW = 468;
        int leftX = W / 2 - cardW - 22, rightX = W / 2 + 22;
        roundedRectGrad(leftX, cardY, cardW, cardH, 16, hex(0x113B66), hex(0x091F38), C_RES, 2);
        roundedRect(leftX + 26, cardY + 54, 116, 116, 20, {46, 155, 255, 42}, C_RES, 2);
        drawSpriteTinted("v16_check", leftX + 48, cardY + 76, 72, 72, C_ACCENT);
        drawText(g_fontDisp800, "SUCESSO", 42, C_TEXT, leftX + 166, cardY + 74);
        drawText(g_fontUi700, "APOIAR A MISSÃO", 16, C_CMD, leftX + 166, cardY + 114);
        drawGlyph(leftX + 166, cardY + 162, "Y");
        drawText(g_fontUi700, "Aperte para enviar em segredo", 15, C_TEXT2, leftX + 208, cardY + 163);

        roundedRectGrad(rightX, cardY, cardW, cardH, 16, hex(0x52131E), hex(0x2E0A11), C_SPY, 2);
        roundedRect(rightX + 26, cardY + 54, 116, 116, 20, {224, 51, 63, 42}, C_SPY, 2);
        drawSpriteTinted("v16_x", rightX + 48, cardY + 76, 72, 72, hex(0xFF9AA3));
        drawText(g_fontDisp800, "SABOTAR", 42, C_TEXT, rightX + 166, cardY + 74);
        drawText(g_fontUi700, "FRACASSAR A MISSÃO", 16, hex(0xFF9AA3), rightX + 166, cardY + 114);
        drawGlyph(rightX + 166, cardY + 162, "A");
        drawText(g_fontUi700, "Aperte para enviar em segredo", 15, C_TEXT2, rightX + 208, cardY + 163);
        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, 0.0);
        return;
    }

    if (id == "revelacao_embaralhando" || id == "revelacao_revelada") {
        auto g = makeDemoState(6, 1, 1, 1, 0);
        drawScoreBarReal(g, 0.0);
        int n = 3;
        if (id == "revelacao_embaralhando") {
            drawImpactBanner(W / 2, 126, 860, 62, hex(0x161E2B, 245), C_FOCUS,
                             "EMBARALHANDO CARTAS NA MESA...",
                             "Ordem misturada para sigilo absoluto de quem jogou o quê.");
            double elapsed = 0.85, prog = elapsed / 1.9, spread = sin(prog * 3.14159265);
            for (int i = 0; i < n; i++) {
                double base = W / 2 - n * 86 + i * 172;
                double orbX = sin(elapsed * 10.5 + i * 1.7) * 160.0 * spread;
                double orbY = cos(elapsed * 8.5 + i * 2.1) * 38.0 * spread;
                int x = int(base * (1.0 - spread * 0.62) + (W / 2 - 74) * (spread * 0.62) + orbX);
                int y = 264 + int(orbY);
                roundedRect(x + 4, y + 6, 148, 226, 16, {0, 0, 0, 140}, {0, 0, 0, 0}, 0);
                roundedRect(x, y, 148, 226, 16, C_CARD, C_FOCUS, 3);
                drawMetalRivets(x, y, 148, 226);
                drawSprite("deep_cover", x + 24, y + 36, 100);
                drawText(g_fontDisplay, "?", 34, C_FOCUS, x + 74, y + 182, 1);
            }
            drawFooter({{"Y", "Dossiê"}, {"-", "Pausar"}}, -1, 0.0);
        } else {
            int cards[3] = {1, 0, 1};
            drawImpactBanner(W / 2, 126, 940, 62, C_SPY_DEEP, C_SPY,
                             "OPERAÇÃO 2 — SABOTADA!", "1 sabotagem(ns) revelada(s)");
            for (int i = 0; i < n; i++) {
                int cx = W / 2 - n * 86 + i * 172 + 74;
                bool suc = cards[i] == 1;
                int cw = 152, x = cx - cw / 2;
                roundedRect(x + 4, 246, cw, 244, 16, {0, 0, 0, 145}, {0, 0, 0, 0}, 0);
                roundedRect(x, 240, cw, 244, 16, suc ? C_RES_DEEP : C_SPY_DEEP, suc ? C_RES : C_SPY, 3);
                drawSpriteRect(suc ? "card_success" : "card_sabotage", cx - 54, 274, 108, 108);
                drawText(g_fontDisplay, suc ? "SUCESSO" : "SABOTAGEM", 20, suc ? C_CMD : C_SPY, cx, 434, 1);
            }
            drawFooter({{"A", "Continuar"}, {"Y", "Dossiê"}, {"-", "Pausar"}}, 0, 0.0);
        }
        return;
    }

    if (id == "tiro_final") {
        auto g = makeDemoState(6, 3, 1, 3, 0);
        drawScoreBarReal(g, 0.0);
        drawImpactBanner(W / 2, 118, 980, 62, C_SPY_DEEP, C_SPY,
                         "TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE",
                         "CARLA, mire no Comandante com o D-Pad e aperte (A) para atirar!");
        drawPlayerGridReal(g, 0, {}, {2}, 198, 0.0, 0, -1, true);
        drawFooter({{"D-Pad", "Mirar alvo"}, {"A", "Atirar"}, {"Y", "Dossiê"}, {"-", "Pausar"}}, 1, 0.0);
        return;
    }

    if (id == "fim_de_jogo") {
        auto g = makeDemoState(6, 3, 1, 3, 0);
        g.phase = Phase::GameOver;
        drawScoreBarReal(g, 0.0);
        drawImpactBanner(W / 2, 118, 1024, 72, C_RES_DEEP, C_RES,
                         "A RESISTÊNCIA VENCEU!", "O Assassino errou o tiro final!");
        drawSprite("resistance_shield", 148, 122, 64);
        drawSprite("resistance_shield", W - 212, 122, 64);

        struct Trophy { const char* title; int pid; const char* stat; Color col; };
        Trophy tr[3] = {
            {"MAIS CONVOCADO", 0, "4 missões", C_FOCUS},
            {"MAIS DESCONFIADO", 5, "5 rejeições", C_SPY},
            {"MAIS CONFIANTE", 1, "6 aprovações", C_GREEN},
        };
        for (int k = 0; k < 3; k++) {
            int tx = 64 + k * 392, ty = 204, tw = 368, th = 110;
            const auto& tp = g.players[tr[k].pid];
            roundedRect(tx + 4, ty + 6, tw, th, 14, {0, 0, 0, 145}, {0, 0, 0, 0}, 0);
            roundedRect(tx, ty, tw, th, 14, hex(0x161E2B, 245), tr[k].col, 2);
            drawMetalRivets(tx, ty, tw, th);
            drawSpriteRect(playerPortraitKey(tp), tx + 14, ty + 14, 78, 82);
            drawSprite("leader_crown", tx + tw - 54, ty + 14, 38);
            drawText(g_fontBodyBold, tr[k].title, 13, tr[k].col, tx + 106, ty + 28);
            drawText(g_fontDisplay, tp.name, 26, C_TEXT, tx + 106, ty + 58);
            drawText(g_fontBodyBold, tr[k].stat, 15, C_TEXT2, tx + 106, ty + 88);
        }

        int n = 6, gap = 16, cw = 178, ch = 282;
        int sx = (W - (n * cw + (n - 1) * gap)) / 2, ry = 342;
        for (int i = 0; i < n; i++) {
            int x = sx + i * (cw + gap);
            const auto& p = g.players[i];
            auto meta = roleMeta(p.role);
            bool spy = (p.faction == Faction::Spy);
            Color rc = roleColor(p.role);
            roundedRect(x + 4, ry + 6, cw, ch, 14, {0, 0, 0, 150}, {0, 0, 0, 0}, 0);
            roundedRect(x, ry, cw, ch, 14, spy ? C_SPY_DEEP : C_RES_DEEP, rc, 3);
            drawSpriteRect(playerPortraitKey(p), x + 4, ry + 4, cw - 8, ch - 76);
            drawDogTag(x + 8, ry + 6, "P" + std::to_string(i + 1), p.role == Role::Commander);
            fillCircle(x + cw - 26, ry + 26, 20, C_DARK);
            strokeCircle(x + cw - 26, ry + 26, 20, 2, rc);
            drawSprite(meta.spriteKey, x + cw - 42, ry + 10, 32);
            setColor({10, 14, 20, 236});
            SDL_Rect bot{x + 3, ry + ch - 72, cw - 6, 69}; SDL_RenderFillRect(g_ren, &bot);
            drawText(g_fontDisplay, p.name, 23, C_TEXT, x + cw / 2, ry + ch - 52, 1);
            roundedRect(x + 10, ry + ch - 34, cw - 20, 26, 7, spy ? C_SPY_DEEP : C_RES_DEEP, rc, 2);
            drawText(g_fontBodyBold, meta.shortName, 13, rc, x + cw / 2, ry + ch - 20, 1);
        }
        drawFooter({{"A", "Revanche"}, {"Y", "Dossiê"}, {"B", "Voltar ao menu"}}, 0, 0.0);
        return;
    }

    if (id == "pausa") {
        auto g = makeDemoState(6, 1, 1, 2, 1);
        drawScoreBarReal(g, 0.0);
        renderConvokeHelper(g);

        setColor({4, 7, 11, 212}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
        int px = 116, py = 96, pw = 1048, ph = 540;
        roundedRect(px + 4, py + 12, pw, ph, 20, {0, 0, 0, 160}, {0, 0, 0, 0}, 0);
        roundedRectGrad(px, py, pw, ph, 20, hex(0x141E2E), hex(0x0C131E), C_BORDER, 2);
        int lx = px + 34, lw = 472;
        drawText(g_fontDisp800, "JOGO PAUSADO", 42, C_TEXT, lx, py + 44);
        drawText(g_fontUi600, "Respire, confira o placar e volte.", 16, C_TEXT2, lx, py + 82);
        struct PItem { const char* ico; const char* label; bool danger; };
        PItem items[5] = {
            {"v16_play", "Continuar Partida", false}, {"v16_eye", "Esqueci meu Papel", false},
            {"v16_dossier", "Dossiê / Regras & Config", false}, {"v16_history", "Salvar e Ir ao Menu", false},
            {"v16_exit", "Encerrar Partida", true}
        };
        for (int i = 0; i < 5; i++) {
            int iy = py + 114 + i * 76;
            bool f = (i == 0);
            if (f) focusGlow(lx, iy, lw, 60, 12, C_FOCUS);
            roundedRect(lx, iy, lw, 60, 12, f ? hex(0x1C2C46) : hex(0x111A28), f ? C_FOCUS : C_BORDER, f ? 2 : 1);
            drawSpriteTinted(items[i].ico, lx + 18, iy + 16, 28, 28, items[i].danger ? hex(0xFF9AA3) : (f ? C_FOCUS : C_TEXT2));
            drawText(g_fontUi700, items[i].label, 19, items[i].danger ? hex(0xFF9AA3) : C_TEXT, lx + 58, iy + 30);
        }
        setColor(C_BORDER);
        SDL_Rect sep{px + 532, py + 28, 1, ph - 56}; SDL_RenderFillRect(g_ren, &sep);
        int rx = px + 562, rw = 452;
        drawText(g_fontDisp800, "STATUS DA PARTIDA", 24, C_ACCENT, rx, py + 44);
        roundedRect(rx, py + 76, rw, 108, 14, hex(0x0B121D), C_BORDER, 1);
        drawSpriteTinted("v16_shield", rx + 24, py + 106, 44, 44, C_ACCENT);
        drawText(g_fontUi800, "RESISTÊNCIA", 13, C_CMD, rx + 82, py + 112);
        drawText(g_fontDisp800, "1", 44, C_TEXT, rx + 82, py + 148);
        drawText(g_fontDisp800, "×", 30, C_MUTED, rx + rw / 2, py + 132, 1);
        drawSpriteTinted("v16_mask", rx + rw - 68, py + 106, 44, 44, hex(0xFF9AA3));
        drawText(g_fontUi800, "ESPIÕES", 13, hex(0xFF9AA3), rx + rw - 82, py + 112, 2);
        drawText(g_fontDisp800, "1", 44, C_TEXT, rx + rw - 82, py + 148, 2);

        std::pair<std::string, std::string> rows[4] = {
            {"Rodada atual", "Rodada 3 · equipe de 4"}, {"Rejeições seguidas", "1 de 5"},
            {"Líder da rodada", "ANA"}, {"Regras ativas", "Completo · 6 jogadores"}
        };
        for (int r = 0; r < 4; r++) {
            int ry = py + 206 + r * 58;
            roundedRect(rx, ry, rw, 48, 10, hex(0x0D1624), C_BORDER, 1);
            drawText(g_fontUi600, rows[r].first, 15, C_TEXT2, rx + 16, ry + 24);
            drawText(g_fontUi800, rows[r].second, 15, C_TEXT, rx + rw - 16, ry + 24, 2);
        }
        roundedRect(rx, py + 452, rw, 54, 12, hex(0x0C2A1A), C_GREEN, 1);
        drawSpriteTinted("v16_check", rx + 18, py + 467, 22, 22, hex(0x7DE8AE));
        drawText(g_fontUi700, "Partida salva automaticamente no SD", 15, hex(0xB9F4D2), rx + 48, py + 479);
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Confirmar"}, {"B", "Voltar ao jogo"}}, -1, 0.0);
        return;
    }

    if (id == "dossie") {
        auto g = makeDemoState(6, 1, 1, 2, 1);
        drawScoreBarReal(g, 0.0);
        renderConvokeHelper(g);

        setColor({4, 7, 11, 185}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
        int dw = 890, dx = W - dw;
        roundedRect(dx, 0, dw, H, 0, hex(0x0D1522, 250), C_BORDER, 0);
        setColor(C_ACCENT); SDL_Rect leftEdge{dx, 0, 2, H}; SDL_RenderFillRect(g_ren, &leftEdge);
        drawSpriteTinted("v16_dossier", dx + 32, 24, 30, 30, C_ACCENT);
        drawText(g_fontDisp800, "DOSSIÊ DA PARTIDA", 34, C_TEXT, dx + 74, 39);
        drawGlyph(W - 148, 39, "X");
        drawText(g_fontUi700, "Fechar", 16, C_TEXT2, W - 106, 40);

        roundedRect(dx + 32, 76, 404, 36, 10, hex(0x131F31), C_BORDER, 1);
        drawText(g_fontUi700, "Placar: Resistência 1 × 1 Espiões", 15, C_TEXT, dx + 46, 94);
        roundedRect(dx + 448, 76, 410, 36, 10, hex(0x131F31), C_BORDER, 1);
        drawText(g_fontUi700, "Rodada 3 de 5  ·  Rejeições seguidas: 1 de 5", 15, C_TEXT, dx + 462, 94);
        roundedRect(dx + 32, 120, 826, 34, 10, hex(0x131F31), C_BORDER, 1);
        drawText(g_fontUi700, "Líder desta rodada: ANA  ·  Próximo líder: BRUNO  ·  Placar da família: Azul 4 × 3 Espiões",
                 14, C_TEXT2, dx + 46, 137);

        for (int r = 0; r < 5; r++) {
            int ry = 170 + r * 102, rh = 92;
            const auto& mr = g.missionResults[r];
            MissionConfig mc{}; missionConfig(6, r, mc);
            const HistoryEntry* lastH = nullptr;
            for (const auto& he : g.history) if (he.missionNumber == r + 1) lastH = &he;
            bool isCur = (r == g.missionIndex && !mr.completed);
            Color rBd = mr.completed ? (mr.outcome == Faction::Resistance ? C_RES : C_SPY) : (isCur ? C_ACCENT : C_BORDER);
            Color rBg = mr.completed ? (mr.outcome == Faction::Resistance ? hex(0x0D243C) : hex(0x321017)) : (isCur ? hex(0x152336) : hex(0x101826));
            roundedRect(dx + 32, ry, 826, rh, 12, rBg, rBd, isCur ? 2 : 1);
            roundedRect(dx + 44, ry + 12, 94, 28, 8, hex(0x0A111C), rBd, 1);
            drawText(g_fontUi800, "Rodada " + std::to_string(r + 1), 14, C_TEXT, dx + 91, ry + 26, 1);
            if (!mr.completed && !lastH) {
                std::string fut = "Equipe de " + std::to_string(mc.teamSize) + " agentes  ·  " + (isCur ? "Rodada em andamento" : "Ainda não aconteceu");
                drawText(g_fontUi600, fut, 15, isCur ? C_TEXT : C_MUTED, dx + 152, ry + 46);
            } else {
                drawText(g_fontUi700, "Líder: " + g.players[lastH->leaderId].name + "  ·  Equipe: " + listNamesFull(g, lastH->teamIds), 15, C_TEXT, dx + 152, ry + 24);
                bool ok = (mr.outcome == Faction::Resistance);
                drawText(g_fontUi800, ok ? "Missão cumprida" : "Missão sabotada", 14, ok ? hex(0x7DE8AE) : hex(0xFF9AA3), dx + 840, ry + 24, 2);
                drawText(g_fontUi600, "Aprovaram: " + listNamesFull(g, lastH->approverIds), 14, hex(0x86EFAC), dx + 152, ry + 50);
                std::string rej = "Rejeitaram: " + listNamesFull(g, lastH->rejecterIds);
                rej += (lastH->sabotageCount == 0) ? "  ·  Nenhuma sabotagem" : ("  ·  " + std::to_string(lastH->sabotageCount) + " carta(s) de sabotagem");
                drawText(g_fontUi600, rej, 14, hex(0xFCA5A5), dx + 152, ry + 73);
            }
        }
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

    SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormat(0, W, H, 32, SDL_PIXELFORMAT_ARGB8888);
    if (!surf) { fprintf(stderr, "Surface failed\n"); return 1; }
    g_ren = SDL_CreateSoftwareRenderer(surf);
    if (!g_ren) { fprintf(stderr, "Renderer failed\n"); return 1; }
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);

    g_romfsPrefix = "native/romfs/";
    loadAllFonts();

    if (argc >= 2 && std::string(argv[1]) == "--all") {
        std::string dir = (argc >= 3) ? argv[2] : "preview_real";
        if (argc >= 4) g_avatarStyle = atoi(argv[3]);
        mkdir(dir.c_str(), 0755);

        struct Job { const char* file; const char* id; int n; };
        Job jobs[] = {
            {"01_home_com_save.png",          "home_com_save",         6},
            {"01_home_sem_save.png",          "home_sem_save",         6},
            {"02_setup_aba1_como_jogar.png",  "setup_aba1",            6},
            {"02_setup_aba2_regras.png",      "setup_aba2",            6},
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
        };
        int ok = 0;
        for (const auto& j : jobs) {
            drawScreenById(j.id, j.n);
            SDL_RenderPresent(g_ren);
            std::string path = dir + "/" + j.file;
            if (saveSurfacePng(surf, path)) { printf("[OK] %s\n", path.c_str()); ok++; }
            else fprintf(stderr, "[ERRO] %s: %s\n", path.c_str(), IMG_GetError());
        }
        printf("\nExportados %d/%zu screenshots 1280x720 em %s/\n", ok, sizeof(jobs) / sizeof(jobs[0]), dir.c_str());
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
        printf("Saved %s (%dx%d)\n", outPath.c_str(), W, H);
    }

    uiShutdown();
    SDL_DestroyRenderer(g_ren);
    SDL_FreeSurface(surf);
    IMG_Quit();
    SDL_Quit();
    return 0;
}
