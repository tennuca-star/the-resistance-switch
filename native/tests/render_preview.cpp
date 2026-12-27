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
static void drawScoreBarReal(const game::GameState& g, double t = 0.0, int /*timerSec*/ = 0) {
    setColor(hex(UiTheme::HEX_HEADER, 245));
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

    // Centro: RODADA N + 5 pílulas ovais R1..R5 (68x30) + REJEIÇÕES centralizadas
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

    int lblW = textWidth(g_fontUi800, "REJEIÇÕES", 12);
    int dotsW = 5 * 20;
    int groupX = (W - (lblW + 12 + dotsW)) / 2;
    drawText(g_fontUi800, "REJEIÇÕES", 12, C_MUTED, groupX, 88, 0);
    int dStartX = groupX + lblW + 16;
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
    using namespace UiTheme;
    int n = int(g.players.size());
    if (sniperMode) {
        int rows = (n <= 6) ? 1 : 2;
        int gapX = 16, gapY = 14;
        int topCount = (rows == 1) ? n : ((n + 1) / 2);
        int botCount = n - topCount;
        int w = (W - 2 * MARGIN_X - (topCount - 1) * gapX) / topCount;
        int h = (rows == 1) ? 430 : 210;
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
            int y = topY + r * (h + gapY) + (f ? -8 : 0);
            int cx = x + w / 2;
            Uint8 alpha = isDim ? 74 : (f ? 255 : 215);

            if (f) focusGlow(x, y, w, h, 18, hex(0xFF9AA3), t);
            else roundedRect(x + 2, y + 8, w, h, 18, {0, 0, 0, 125}, {0, 0, 0, 0}, 0);

            Color bd = isDim ? hex(0x1C2533) : (f ? C_SPY : C_BORDER);
            roundedRectGrad(x, y, w, h, 18, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), bd, f ? 3 : 2, alpha);
            Color glaze = f ? Color{224, 51, 63, 45} : Color{0, 0, 0, 0};
            drawAgentAvatarV16(x + 3, y + 3, w - 6, h - 6, p.name, 0, alpha, false, i % 10, glaze);
            if (isDim) {
                setColor({4, 7, 11, 195});
                SDL_Rect ov{x + 3, y + 3, w - 6, h - 6}; SDL_RenderFillRect(g_ren, &ov);
            } else {
                int gradH = 112;
                for (int gy = 0; gy < gradH; gy += 4) {
                    float k = float(gy) / float(gradH);
                    setColor({5, 8, 14, Uint8(k * k * 245)});
                    SDL_Rect st{x + 3, y + h - 3 - gradH + gy, w - 6, 4};
                    SDL_RenderFillRect(g_ren, &st);
                }
            }
            if (isDim) {
                roundedRect(x + 12, y + 12, w - 24, 30, 8, hex(0x141B26, 240), hex(0x334155), 1);
                drawText(g_fontUi800, "FORA DA MIRA", 14, C_MUTED, cx, y + 27, 1);
            } else if (f) {
                roundedRect(x + 12, y + 12, w - 24, 30, 8, C_SPY, C_SPY, 0);
                drawText(g_fontUi800, "ALVO NA MIRA!", 14, C_TEXT, cx, y + 27, 1);
                int crossSz = (h >= 300) ? 116 : 76;
                drawSpriteTinted("v16_crosshair", cx - crossSz / 2, y + (h - 70 - crossSz) / 2, crossSz, crossSz, hex(0xFFD7DB));
            }
            int namePx = (w >= 200) ? 42 : 34;
            std::string nm = p.name;
            while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > w - 16) nm.pop_back();
            drawText(g_fontDisp800, nm, namePx, isDim ? hex(0x64748B) : C_TEXT, cx, y + h - 46, 1);
            drawText(g_fontUi800, isDim ? "ATIRADOR" : (f ? "APERTE (A) P/ ATIRAR" : "SUSPEITO"),
                     16, isDim ? hex(0x475569) : (f ? hex(HEX_SPY_TEXT) : C_TEXT2), cx, y + h - 18, 1);
        }
        return;
    }

    // Modo 1 (Votação Secreta): Cards VERTICAIS com sinalização de VOTOU no CARD INTEIRO!
    if (voteGridMode == 1) {
        int rows = (n <= 6) ? 1 : 2;
        int topCount = (rows == 1) ? n : ((n + 1) / 2);
        int botCount = n - topCount;
        int gapX = 14, gapY = 12;
        int w = (W - 2 * MARGIN_X - (topCount - 1) * gapX) / topCount;
        int h = (rows == 1) ? 314 : 156;

        for (int i = 0; i < n; i++) {
            int r = (i < topCount) ? 0 : 1;
            int col = (r == 0) ? i : (i - topCount);
            int rowCount = (r == 0) ? topCount : botCount;
            int rowW = rowCount * w + (rowCount - 1) * gapX;
            int startX = (W - rowW) / 2;

            const auto& p = g.players[i];
            bool isTurn = (i == activeSeat);
            bool voted = (g.votes[i] >= 0);
            bool isMarked = std::find(marked.begin(), marked.end(), i) != marked.end();
            int x = startX + col * (w + gapX);
            int y = topY + r * (h + gapY) + (isTurn ? -6 : 0);
            Uint8 alpha = (isTurn || voted) ? 255 : 195;

            if (isTurn) focusGlow(x, y, w, h, 18, C_AMBER, t);
            else roundedRect(x + 2, y + 8, w, h, 18, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

            Color bd = voted ? C_RES : (isTurn ? C_AMBER : C_BORDER);
            roundedRectGrad(x, y, w, h, 18, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), bd, (voted || isTurn) ? 3 : 2, alpha);

            Color glaze = voted ? Color{46, 155, 255, 86} : (isTurn ? Color{232, 179, 60, 32} : Color{0, 0, 0, 0});
            drawAgentAvatarV16(x + 3, y + 3, w - 6, h - 6, p.name, 0, alpha, false, i % 10, glaze);

            int gradH = (rows == 1) ? 124 : 84;
            for (int gy = 0; gy < gradH; gy += 3) {
                float k = float(gy) / float(gradH);
                setColor({5, 8, 14, Uint8(k * k * 248)});
                SDL_Rect st{x + 3, y + h - 3 - gradH + gy, w - 6, 3};
                SDL_RenderFillRect(g_ren, &st);
            }

            if (voted) {
                setColor({10, 38, 72, 130});
                SDL_Rect fullVeil{x + 3, y + 3, w - 6, h - 6};
                SDL_RenderFillRect(g_ren, &fullVeil);
                int bY = y + (rows == 1 ? 82 : 16);
                roundedRect(x + 14, bY, w - 28, 44, 12, hex(0x0B2B4A, 248), C_ACCENT, 2);
                drawSpriteTinted("v16_check", x + 24, bY + 11, 22, 22, C_ACCENT);
                drawText(g_fontDisp800, "VOTOU", 28, C_TEXT, x + w / 2 + 10, bY + 23, 1);
            } else if (isTurn) {
                roundedRect(x + 14, y + 12, w - 28, 34, 10, C_AMBER, C_AMBER, 0);
                drawText(g_fontUi800, "SUA VEZ!", 16, hex(0x1E1402), x + w / 2, y + 29, 1);
            } else if (isMarked && rows == 1) {
                roundedRect(x + 14, y + 12, w - 28, 28, 8, hex(HEX_GREEN_DEEP, 235), C_GREEN, 1);
                drawText(g_fontUi800, "NA BATALHA", 12, hex(HEX_GREEN_TEXT), x + w / 2, y + 26, 1);
            }

            int namePx = (rows == 1) ? 40 : 32;
            std::string nm = p.name;
            while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > w - 16) nm.pop_back();
            drawText(g_fontDisp800, nm, namePx, C_TEXT, x + w / 2, y + h - (rows == 1 ? 52 : 24), 1);

            if (rows == 1) {
                int pGap = 3, pw = (w - 16 - 4 * pGap) / 5, ph = 22, py = y + h - 30;
                for (int m = 0; m < 5; m++) {
                    const auto& mr = g.missionResults[m];
                    int pst = 0;
                    if (mr.completed) {
                        bool inM = std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
                        if (inM) pst = (mr.outcome == game::Faction::Resistance) ? 1 : 2;
                    } else if (m == g.missionIndex) pst = isMarked ? 3 : 4;
                    drawRoundPillV16(x + 8 + m * (pw + pGap), py, pw, ph, m + 1, pst, true);
                }
            }
        }
        return;
    }

    // Modo 2 (Resultado da Votação): Cards horizontais com foto 4:5 + NOME GIGANTE + APROVOU/REJEITOU
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = (cols == 5) ? 14 : 18;
    int gapY = 16;
    int w = (W - 2 * MARGIN_X - (cols - 1) * gapX) / cols;
    int h = 216;

    for (int i = 0; i < n; i++) {
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int startX = (W - rowW) / 2;

        const auto& p = g.players[i];
        bool isMarked = std::find(marked.begin(), marked.end(), i) != marked.end();
        bool f = (focus == i);
        int curVote = g.voteBannerActive ? p.lastVote : g.votes[i];
        int x = startX + col * (w + gapX);
        int y = topY + r * (h + gapY) + (f ? -6 : 0);

        if (f) focusGlow(x, y, w, h, 16, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, w, h, 16, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

        bool app = (curVote == 1);
        Color bd = (curVote >= 0) ? (app ? C_GREEN : C_SPY) : C_BORDER;
        Color glaze = (curVote >= 0) ? (app ? Color{47, 191, 113, 66} : Color{224, 51, 63, 68}) : Color{0, 0, 0, 0};
        roundedRectGrad(x, y, w, h, 16,
                        (curVote >= 0 && app) ? hex(HEX_TEAM_TOP) : (curVote >= 0 ? hex(HEX_ROLE_RED_TOP) : hex(HEX_CARD_TOP)),
                        (curVote >= 0 && app) ? hex(HEX_TEAM_BOT) : (curVote >= 0 ? hex(HEX_ROLE_RED_BOT) : hex(HEX_CARD_BOT)),
                        bd, 3);

        int strip = (w < 240) ? 76 : (w < 300 ? 96 : 132);
        drawAgentAvatarV16(x + 8, y + 8, strip, h - 16, p.name, 0, 255, false, i % 10, glaze);

        int ix = x + 8 + strip + 14;
        int iw = w - (8 + strip + 14) - 12;
        int namePx = (w >= 350) ? 50 : (w >= 260 ? 40 : 32);
        std::string nm = p.name;
        while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > iw) nm.pop_back();
        drawText(g_fontDisp800, nm, namePx, C_TEXT, ix, y + 40, 0);

        int stY = y + h - 86, stH = 38;
        std::string stTxt = (curVote >= 0) ? (app ? "APROVOU" : "REJEITOU") : "AGUARDANDO";
        Color stBg = (curVote >= 0) ? (app ? hex(0x0C4A28) : hex(0x4F121C)) : hex(0x0D1522);
        Color stCol = (curVote >= 0) ? (app ? hex(HEX_GREEN_TEXT) : hex(HEX_SPY_TEXT)) : C_MUTED;
        roundedRect(ix, stY, iw, stH, 10, stBg, bd, 2);
        drawText(g_fontDisp800, stTxt, 24, stCol, ix + iw / 2, stY + stH / 2 + 1, 1);

        int pGap = (iw < 140) ? 3 : 4;
        int pw = (iw - 4 * pGap) / 5;
        int ph = 24, py = y + h - 34;
        for (int m = 0; m < 5; m++) {
            const auto& mr = g.missionResults[m];
            int pst = 0;
            if (mr.completed) {
                bool inM = std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
                if (inM) pst = (mr.outcome == game::Faction::Resistance) ? 1 : 2;
            } else if (m == g.missionIndex) pst = isMarked ? 3 : 4;
            drawRoundPillV16(ix + m * (pw + pGap), py, pw, ph, m + 1, pst, true);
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
        drawImpactBanner(W / 2, 114, 960, 58, hex(0x16233A, 245), C_ACCENT, "VOTAÇÃO SECRETA", sub);
        drawPlayerGridReal(g, -1, g.proposedTeam, {}, 182, 0.0, 1, 3, false);

        int optY = 516, optH = 128, optW = 568;
        int lx = W / 2 - optW - 18, rx = W / 2 + 18;
        roundedRectGrad(lx, optY, optW, optH, 20, hex(0x114E2F), hex(0x092918), C_GREEN, 3);
        drawGlyph(lx + 42, optY + optH / 2, "Y");
        drawText(g_fontDisp800, "APROVAR EQUIPE", 50, hex(0x86EFAC), lx + 92, optY + 46);
        drawText(g_fontUi700, "Aperte (Y) em segredo", 19, C_TEXT2, lx + 92, optY + 90);
        drawSpriteTinted("v16_check", lx + optW - 82, optY + 35, 58, 58, hex(0x7DE8AE));

        roundedRectGrad(rx, optY, optW, optH, 20, hex(0x57131F), hex(0x300A11), C_SPY, 3);
        drawGlyph(rx + 42, optY + optH / 2, "A");
        drawText(g_fontDisp800, "REJEITAR EQUIPE", 50, hex(0xFF9AA3), rx + 92, optY + 46);
        drawText(g_fontUi700, "Aperte (A) em segredo", 19, C_TEXT2, rx + 92, optY + 90);
        drawSpriteTinted("v16_x", rx + optW - 82, optY + 35, 58, 58, hex(0xFF9AA3));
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
        drawImpactBanner(W / 2, 114, 960, 56, hex(UiTheme::HEX_PANEL_DARK, 244), C_ACCENT,
                         "EXECUÇÃO SECRETA DA MISSÃO", "1 DE 3 CARTAS SELADAS");

        int qn = int(g.missionQueue.size());
        int gap = 18, cw = 188, ch = 210;
        int sx = (W - (qn * cw + (qn - 1) * gap)) / 2, cyTop = 182;
        for (int i = 0; i < qn; i++) {
            int seat = g.missionQueue[i];
            const auto& p = g.players[seat];
            bool submitted = (g.missionCards[i] >= 0);
            bool isTurn = (i == 1);
            int x = sx + i * (cw + gap), y = cyTop + (isTurn ? -6 : 0);
            Uint8 alpha = (submitted || isTurn) ? 255 : 190;
            if (isTurn) focusGlow(x, y, cw, ch, 16, C_FOCUS, 0.0);
            else roundedRect(x + 2, y + 8, cw, ch, 16, {0, 0, 0, 125}, {0, 0, 0, 0}, 0);
            roundedRectGrad(x, y, cw, ch, 16, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT),
                            submitted ? C_GREEN : (isTurn ? C_FOCUS : C_BORDER), 3, alpha);
            drawAgentAvatarV16(x + 3, y + 3, cw - 6, ch - 6, p.name, 0, alpha, false, seat % 10,
                               submitted ? Color{47, 191, 113, 55} : Color{0, 0, 0, 0});
            for (int gy = 0; gy < 92; gy += 4) {
                float k = float(gy) / 92.0f;
                setColor({5, 8, 14, Uint8(k * k * 245)});
                SDL_Rect st{x + 3, y + ch - 3 - 92 + gy, cw - 6, 4};
                SDL_RenderFillRect(g_ren, &st);
            }
            if (submitted) {
                roundedRect(x + 10, y + 10, cw - 20, 30, 8, hex(0x0A3D22, 245), C_GREEN, 2);
                drawText(g_fontUi800, "CARTA SELADA", 14, hex(UiTheme::HEX_GREEN_TEXT), x + cw / 2, y + 25, 1);
            } else if (isTurn) {
                roundedRect(x + 16, y + 10, cw - 32, 30, 8, C_AMBER, C_AMBER, 0);
                drawText(g_fontUi800, "SUA VEZ!", 14, hex(0x241A02), x + cw / 2, y + 25, 1);
            }
            drawText(g_fontDisp800, p.name, 34, C_TEXT, x + cw / 2, y + ch - 42, 1);
            drawText(g_fontUi800, submitted ? "CONFIRMADO" : (isTurn ? "ESCOLHA ABAIXO" : "AGUARDANDO"),
                     14, submitted ? hex(UiTheme::HEX_GREEN_ICON) : (isTurn ? C_ACCENT : C_MUTED), x + cw / 2, y + ch - 16, 1);
        }

        int cardY = 404, cardH = 238, cardW = 556;
        int leftX = W / 2 - cardW - 22, rightX = W / 2 + 22;
        roundedRectGrad(leftX, cardY, cardW, cardH, 20, hex(0x113B66), hex(0x091F38), C_RES, 3);
        roundedRect(leftX + 28, cardY + 52, 132, 132, 24, {46, 155, 255, 45}, C_RES, 2);
        drawSpriteTinted("v16_check", leftX + 52, cardY + 76, 84, 84, C_ACCENT);
        drawText(g_fontDisp800, "SUCESSO", 56, C_TEXT, leftX + 184, cardY + 72);
        drawText(g_fontUi700, "APOIAR A MISSÃO", 20, C_CMD, leftX + 184, cardY + 120);
        drawGlyph(leftX + 196, cardY + 174, "Y");
        drawText(g_fontUi700, "Enviar em segredo", 19, C_TEXT2, leftX + 236, cardY + 175);

        roundedRectGrad(rightX, cardY, cardW, cardH, 20, hex(0x52131E), hex(0x2E0A11), C_SPY, 3);
        roundedRect(rightX + 28, cardY + 52, 132, 132, 24, {224, 51, 63, 45}, C_SPY, 2);
        drawSpriteTinted("v16_x", rightX + 52, cardY + 76, 84, 84, hex(UiTheme::HEX_SPY_TEXT));
        drawText(g_fontDisp800, "SABOTAR", 56, C_TEXT, rightX + 184, cardY + 72);
        drawText(g_fontUi700, "FRACASSAR A MISSÃO", 20, hex(UiTheme::HEX_SPY_TEXT), rightX + 184, cardY + 120);
        drawGlyph(rightX + 196, cardY + 174, "A");
        drawText(g_fontUi700, "Enviar em segredo", 19, C_TEXT2, rightX + 236, cardY + 175);
        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, 0.0);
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
            drawImpactBanner(W / 2, 122, 1020, 68, hex(UiTheme::HEX_PANEL, 245), C_ACCENT,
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
            drawImpactBanner(W / 2, 122, 1080, 72, hex(UiTheme::HEX_ROLE_RED_TOP, 248), C_SPY,
                             "OPERAÇÃO 2 — MISSÃO SABOTADA!",
                             "1 sabotagem(ns) · Ordem embaralhada (ninguém sabe quem jogou o quê)");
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
                            suc ? Color{46, 155, 255, 45} : Color{224, 51, 63, 48},
                            suc ? C_RES : C_SPY, 2);
                drawSpriteTinted(suc ? "v16_check" : "v16_x", cx - 39, y + 77, 78, 78,
                                 suc ? C_ACCENT : hex(UiTheme::HEX_SPY_TEXT));
                drawText(g_fontDisp800, suc ? "SUCESSO" : "SABOTAGEM", 36, C_TEXT, cx, y + 230, 1);
                drawText(g_fontUi800, suc ? "RESISTÊNCIA" : "ESPIÃO", 16,
                         suc ? C_CMD : hex(UiTheme::HEX_SPY_TEXT), cx, y + 270, 1);
            }
            drawFooter({{"A", "Continuar"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 0, 0.0);
        }
        return;
    }

    if (id == "tiro_final") {
        auto g = makeDemoState(6, 3, 1, 3, 0);
        drawScoreBarReal(g, 0.0);
        drawImpactBanner(W / 2, 120, 1020, 62, hex(UiTheme::HEX_ROLE_RED_TOP, 245), C_SPY,
                         "TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE",
                         "CARLA, mire no Comandante com o D-Pad e aperte (A) para atirar!");
        drawPlayerGridReal(g, 0, {}, {2}, 198, 0.0, 0, -1, true);
        drawFooter({{"D-Pad", "Mirar alvo"}, {"A", "Atirar"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 1, 0.0);
        return;
    }

    if (id == "fim_de_jogo") {
        auto g = makeDemoState(6, 3, 1, 3, 0);
        g.phase = Phase::GameOver;
        drawScoreBarReal(g, 0.0);
        drawImpactBanner(W / 2, 114, 1208, 68, hex(UiTheme::HEX_ROLE_BLUE_TOP, 245), C_RES,
                         "A RESISTÊNCIA VENCEU!", "O Assassino errou o tiro final!");

        struct Trophy { const char* title; int pid; const char* stat; Color col; };
        Trophy tr[3] = {
            {"MAIS CONVOCADO", 0, "4 missões", C_ACCENT},
            {"MAIS DESCONFIADO", 5, "5 rejeições", hex(UiTheme::HEX_SPY_TEXT)},
            {"MAIS CONFIANTE", 1, "6 aprovações", hex(UiTheme::HEX_GREEN_ICON)},
        };
        const int tGap = 18, tW = (1208 - 2 * tGap) / 3, tH = 92, tY = 198;
        for (int k = 0; k < 3; k++) {
            int tx = 36 + k * (tW + tGap);
            const auto& tp = g.players[tr[k].pid];
            roundedRectGrad(tx, tY, tW, tH, 16, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), C_BORDER, 2);
            drawAgentAvatarV16(tx + 12, tY + 12, 68, 68, tp.name, 0, 255, false, tr[k].pid % 10, {0, 0, 0, 0});
            drawSpriteTinted("v16_trophy", tx + tW - 44, tY + 14, 28, 28, tr[k].col);
            drawText(g_fontUi800, tr[k].title, 12, tr[k].col, tx + 92, tY + 22);
            drawText(g_fontDisp800, tp.name, 34, C_TEXT, tx + 92, tY + 49);
            drawText(g_fontUi700, tr[k].stat, 14, C_TEXT2, tx + 92, tY + 76);
        }

        int n = 6, cols = 3, gapX = 14, gapY = 14;
        int cw = (1208 - (cols - 1) * gapX) / cols, ch = 160, gridY = 304;
        for (int i = 0; i < n; i++) {
            int r = i / cols, col = i % cols;
            int x = 36 + col * (cw + gapX), y = gridY + r * (ch + gapY);
            const auto& p = g.players[i];
            auto meta = roleMeta(p.role);
            bool spy = (p.faction == Faction::Spy);
            Color rc = spy ? C_SPY : C_RES;
            roundedRectGrad(x, y, cw, ch, 16,
                            spy ? hex(UiTheme::HEX_ROLE_RED_TOP) : hex(UiTheme::HEX_ROLE_BLUE_TOP),
                            spy ? hex(UiTheme::HEX_ROLE_RED_BOT) : hex(UiTheme::HEX_ROLE_BLUE_BOT),
                            rc, 2);
            drawAgentAvatarV16(x + 10, y + 10, 104, ch - 20, p.name, i + 1, 255, false, i % 10,
                               spy ? UiTheme::GLAZE_ROLE_RED : UiTheme::GLAZE_ROLE_BLUE);
            int tx = x + 124;
            roundedRect(tx, y + 14, 134, 24, 6,
                        spy ? hex(UiTheme::HEX_SPY_CHIP_BG) : hex(UiTheme::HEX_RES_CHIP_BG), rc, 1);
            drawText(g_fontUi800, spy ? "TIME VERMELHO" : "TIME AZUL", 11,
                     spy ? hex(UiTheme::HEX_SPY_TEXT) : C_CMD, tx + 67, y + 26, 1);
            drawText(g_fontDisp800, p.name, 44, C_TEXT, tx, y + 74);
            drawText(g_fontUi800, meta.name, 18,
                     spy ? hex(UiTheme::HEX_SPY_SOFT) : hex(UiTheme::HEX_BLUE_SOFT), tx, y + 122);
        }
        drawFooter({{"A", "Revanche"}, {"X", "Dossiê"}, {"B", "Voltar ao menu"}}, 0, 0.0);
        return;
    }

    if (id == "pausa") {
        using namespace UiTheme;
        auto g = makeDemoState(6, 1, 1, 2, 1);
        drawScoreBarReal(g, 0.0);
        renderConvokeHelper(g);

        setColor({4, 7, 11, 224}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
        int px = 76, py = 74, pw = 1128, ph = 556;
        roundedRect(px + 4, py + 12, pw, ph, 22, {0, 0, 0, 170}, {0, 0, 0, 0}, 0);
        roundedRectGrad(px, py, pw, ph, 22, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), C_BORDER, 2);
        int lx = px + 36, lw = 504;
        drawText(g_fontDisp800, "JOGO PAUSADO", 48, C_TEXT, lx, py + 46);
        drawText(g_fontUi600, "Respire, confira o placar e volte para a mesa.", 18, C_TEXT2, lx, py + 86);
        struct PItem { const char* ico; const char* label; bool danger; };
        PItem items[5] = {
            {"v16_play", "Continuar Partida", false}, {"v16_eye", "Esqueci meu Papel", false},
            {"v16_dossier", "Dossiê / Regras & Config", false}, {"v16_history", "Salvar e Ir ao Menu", false},
            {"v16_exit", "Encerrar Partida", true}
        };
        for (int i = 0; i < 5; i++) {
            int iy = py + 122 + i * 80;
            bool f = (i == 0);
            if (f) focusGlow(lx, iy, lw, 66, 14, C_FOCUS);
            roundedRect(lx, iy, lw, 66, 14, f ? hex(0x1B304D) : hex(HEX_ROW_BG), f ? C_FOCUS : C_BORDER, f ? 3 : 1);
            drawSpriteTinted(items[i].ico, lx + 20, iy + 18, 30, 30, items[i].danger ? hex(HEX_SPY_TEXT) : (f ? C_FOCUS : C_TEXT2));
            drawText(g_fontUi800, items[i].label, 22, items[i].danger ? hex(HEX_SPY_TEXT) : C_TEXT, lx + 64, iy + 34);
        }
        setColor(C_BORDER);
        SDL_Rect sep{px + 566, py + 32, 2, ph - 64}; SDL_RenderFillRect(g_ren, &sep);
        int rx = px + 596, rw = 496;
        drawText(g_fontDisp800, "STATUS DA PARTIDA", 28, C_ACCENT, rx, py + 46);
        roundedRect(rx, py + 82, rw, 114, 16, hex(HEX_HEADER), C_BORDER, 1);
        drawSpriteTinted("v16_shield", rx + 26, py + 114, 48, 48, C_ACCENT);
        drawText(g_fontUi800, "RESISTÊNCIA", 15, C_CMD, rx + 88, py + 118);
        drawText(g_fontDisp800, "1", 48, C_TEXT, rx + 88, py + 158);
        drawText(g_fontDisp800, "×", 34, C_MUTED, rx + rw / 2, py + 140, 1);
        drawSpriteTinted("v16_mask", rx + rw - 74, py + 114, 48, 48, hex(HEX_SPY_TEXT));
        drawText(g_fontUi800, "ESPIÕES", 15, hex(HEX_SPY_TEXT), rx + rw - 88, py + 118, 2);
        drawText(g_fontDisp800, "1", 48, C_TEXT, rx + rw - 88, py + 158, 2);

        std::pair<std::string, std::string> rows[4] = {
            {"Rodada atual", "Rodada 3 · equipe de 4"}, {"Rejeições seguidas", "1 de 5"},
            {"Líder da rodada", "ANA"}, {"Regras ativas", "Completo · 6 agentes"}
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
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Confirmar"}, {"B", "Voltar ao jogo"}}, -1, 0.0);
        return;
    }

    if (id == "dossie") {
        using namespace UiTheme;
        auto g = makeDemoState(6, 1, 1, 2, 1);
        drawScoreBarReal(g, 0.0);
        renderConvokeHelper(g);

        setColor({4, 7, 11, 224}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
        int mx = 32, my = 20, mw = W - 64, mh = H - 40;
        roundedRect(mx + 4, my + 12, mw, mh, 22, {0, 0, 0, 175}, {0, 0, 0, 0}, 0);
        roundedRectGrad(mx, my, mw, mh, 22, hex(HEX_HEADER, 252), hex(0x090F19, 252), C_BORDER, 2);

        drawSpriteTinted("v16_dossier", mx + 26, my + 20, 34, 34, C_ACCENT);
        drawText(g_fontDisp800, "DOSSIÊ DA PARTIDA", 38, C_TEXT, mx + 72, my + 37);

        roundedRect(W / 2 - 236, my + 16, 472, 42, 12, hex(HEX_PANEL), C_BORDER, 1);
        drawText(g_fontDisp800, "RESISTÊNCIA 1  ×  1 ESPIÕES   ·   REJEIÇÕES 1/5", 22, C_TEXT, W / 2, my + 38, 1);

        drawGlyph(mx + mw - 134, my + 37, "X");
        drawText(g_fontUi800, "Fechar", 19, C_TEXT, mx + mw - 92, my + 38);

        setColor(C_BORDER);
        SDL_Rect div{mx + 22, my + 72, mw - 44, 1}; SDL_RenderFillRect(g_ren, &div);

        const int pad = 22, gap = 12;
        const int colW = (mw - 2 * pad - 4 * gap) / 5;
        const int colY = my + 86, colH = mh - 106;

        for (int r = 0; r < 5; r++) {
            int cx = mx + pad + r * (colW + gap), midX = cx + colW / 2;
            const auto& mr = g.missionResults[r];
            MissionConfig mc{}; missionConfig(6, r, mc);
            const HistoryEntry* lastH = nullptr;
            for (const auto& he : g.history) if (he.missionNumber == r + 1) lastH = &he;
            bool isCur = (r == g.missionIndex && !mr.completed);
            Color rBd = mr.completed ? (mr.outcome == Faction::Resistance ? C_RES : C_SPY) : (isCur ? C_ACCENT : C_BORDER);
            Color rTop = mr.completed ? (mr.outcome == Faction::Resistance ? hex(0x0E2844) : hex(0x361118)) : (isCur ? hex(0x16263C) : hex(0x0E1522));
            Color rBot = mr.completed ? (mr.outcome == Faction::Resistance ? hex(0x09192B) : hex(0x200A0F)) : hex(0x0A0F19);
            roundedRectGrad(cx, colY, colW, colH, 16, rTop, rBot, rBd, (isCur || mr.completed) ? 2 : 1);

            drawText(g_fontDisp800, "RODADA " + std::to_string(r + 1), 30, C_TEXT, midX, colY + 26, 1);
            drawText(g_fontUi700, std::to_string(mc.teamSize) + " agentes" + (mc.failsRequired > 1 ? " · 2 falhas" : ""),
                     14, C_TEXT2, midX, colY + 52, 1);

            std::string stTxt = isCur ? "EM ANDAMENTO" : "PENDENTE";
            Color stBg = isCur ? hex(HEX_RES_CHIP_BG) : hex(0x141D2B);
            Color stCol = isCur ? C_ACCENT : C_MUTED;
            const char* stIco = "v16_clock";
            if (mr.completed) {
                if (mr.outcome == Faction::Resistance) {
                    stTxt = "CUMPRIDA"; stBg = hex(HEX_GREEN_DEEP); stCol = hex(HEX_GREEN_TEXT); stIco = "v16_check";
                } else {
                    stTxt = "SABOTADA"; stBg = hex(HEX_SPY_CHIP_BG); stCol = hex(HEX_SPY_TEXT); stIco = "v16_x";
                }
            }
            roundedRect(cx + 12, colY + 70, colW - 24, 34, 10, stBg, stCol, 1);
            int stTw = textWidth(g_fontUi800, stTxt, 14);
            int stStart = midX - (18 + 6 + stTw) / 2;
            drawSpriteTinted(stIco, stStart, colY + 78, 18, 18, stCol);
            drawText(g_fontUi800, stTxt, 14, stCol, stStart + 24, colY + 88, 0);

            if (!mr.completed && !lastH) {
                drawSpriteTinted(isCur ? "v16_swords" : "v16_shield", midX - 30, colY + 210, 60, 60,
                                 isCur ? C_ACCENT : hex(0x283548));
                drawText(g_fontDisp700, isCur ? "RODADA ATUAL" : "AGUARDANDO", 24,
                         isCur ? C_TEXT : C_MUTED, midX, colY + 298, 1);
                if (isCur) drawText(g_fontUi700, "Líder: ANA", 16, hex(HEX_AMBER_TEXT), midX, colY + 328, 1);
                continue;
            }

            std::string ldr = g.players[lastH->leaderId].name;
            roundedRect(cx + 12, colY + 114, colW - 24, 32, 8, hex(0x271D0B), C_AMBER, 1);
            drawSpriteTinted("v16_crown", cx + 20, colY + 122, 16, 16, hex(HEX_AMBER_TEXT));
            drawText(g_fontUi800, "LÍDER: " + ldr, 14, hex(HEX_AMBER_TEXT), cx + 42, colY + 131, 0);

            const auto& teamIds = lastH->teamIds;
            drawText(g_fontUi800, "EQUIPE NA MISSÃO", 12, C_TEXT2, cx + 14, colY + 162);
            int ty = colY + 176, pillH = (teamIds.size() <= 3) ? 30 : 25, pillGap = 5;
            for (size_t k = 0; k < teamIds.size() && k < 5; k++) {
                roundedRect(cx + 12, ty, colW - 24, pillH, 8, hex(HEX_PANEL_DARK), rBd, 1);
                drawText(g_fontDisp800, g.players[teamIds[k]].name, (pillH >= 28) ? 22 : 18, C_TEXT, midX, ty + pillH / 2 + 1, 1);
                ty += pillH + pillGap;
            }

            int vy = std::max(ty + 8, colY + 336);
            roundedRect(cx + 12, vy, colW - 24, 24, 6, hex(HEX_GREEN_DEEP), C_GREEN, 1);
            drawText(g_fontUi800, "APROVARAM (" + std::to_string(lastH->approverIds.size()) + ")", 12, hex(HEX_GREEN_TEXT), midX, vy + 13, 1);
            drawWrapped(g_fontUi700, listNamesFull(g, lastH->approverIds), 14, hex(0xB8F5CE), midX, vy + 36, colW - 24, 18, 1);

            int ry2 = vy + 78;
            roundedRect(cx + 12, ry2, colW - 24, 24, 6, hex(HEX_SPY_CHIP_BG), C_SPY, 1);
            drawText(g_fontUi800, "REJEITARAM (" + std::to_string(lastH->rejecterIds.size()) + ")", 12, hex(HEX_SPY_TEXT), midX, ry2 + 13, 1);
            drawWrapped(g_fontUi700, listNamesFull(g, lastH->rejecterIds), 14, hex(0xFFC2C8), midX, ry2 + 36, colW - 24, 18, 1);

            if (mr.completed) {
                bool noSab = (mr.sabotageCount == 0);
                std::string sabTxt = noSab ? "SEM SABOTAGENS"
                    : (std::to_string(mr.sabotageCount) + (mr.sabotageCount == 1 ? " SABOTAGEM" : " SABOTAGENS"));
                roundedRect(cx + 12, colY + colH - 46, colW - 24, 34, 10,
                            noSab ? hex(HEX_GREEN_DEEP) : hex(HEX_SPY_CHIP_BG), noSab ? C_GREEN : C_SPY, 2);
                drawText(g_fontDisp800, sabTxt, 20, noSab ? hex(HEX_GREEN_TEXT) : hex(HEX_SPY_TEXT), midX, colY + colH - 28, 1);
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
