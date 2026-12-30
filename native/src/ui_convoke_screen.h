// ui_convoke_screen.h — Convocação: líder escolhe a equipe (usa ui_convoke.h)
// Tela desfragmentada (v0.9.8). Componentes compartilhados: ui_gfx.h + ui_theme.h.
// Incluído pelo main.cpp; o drawGame só escolhe a fase e chama aqui.
#pragma once

static void drawTeamProposalPhase(double t) {
    using namespace game;
    MissionConfig mc; currentMissionConfig(g_game, mc);
    auto& leader = g_game.players[g_game.leaderIndex];
    int n = int(g_game.players.size());
    ConvokeViewData cd;
    cd.teamSize = mc.teamSize;
    cd.selectedCount = int(g_game.proposedTeam.size());
    cd.focus = leader.isBot ? -1 : g_gridFocus;
    cd.leaderIsBot = leader.isBot;
    cd.leaderName = leader.name;
    cd.timerSec = (g_timerOption > 0) ? int(std::ceil(std::max(0.0, g_timerRem))) : 0;
    cd.timerPaused = g_timerPaused;
    cd.consecutiveRejections = g_game.consecutiveRejections;
    int nextLdr = (n > 0) ? ((g_game.leaderIndex + 1) % n) : 0;
    for (int i = 0; i < n; i++) {
        const auto& p = g_game.players[i];
        ConvokePlayerV16 cp;
        cp.name = p.name;
        cp.seatNum = i + 1;
        cp.avatarIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 18);
        cp.isLeader = (i == g_game.leaderIndex);
        cp.isNextLeader = (i == nextLdr);
        cp.inTeam = (std::find(g_game.proposedTeam.begin(), g_game.proposedTeam.end(), i) != g_game.proposedTeam.end());
        for (int r = 0; r < 5; r++) {
            const auto& mr = g_game.missionResults[r];
            if (mr.completed) {
                bool went = std::find(mr.teamIds.begin(), mr.teamIds.end(), i) != mr.teamIds.end();
                cp.roundHist[r] = went ? (mr.outcome == Faction::Resistance ? 1 : 2) : 0;
            } else if (r == g_game.missionIndex) {
                cp.roundHist[r] = cp.inTeam ? 3 : 4;
            } else {
                cp.roundHist[r] = 0;
            }
            cp.voteHist[r] = 0;
        }
        for (const auto& he : g_game.history) {
            int mi = he.missionNumber - 1;
            if (mi < 0 || mi >= 5) continue;
            if (std::find(he.approverIds.begin(), he.approverIds.end(), i) != he.approverIds.end())
                cp.voteHist[mi] = 1;
            else if (std::find(he.rejecterIds.begin(), he.rejecterIds.end(), i) != he.rejecterIds.end())
                cp.voteHist[mi] = 2;
        }
        cd.players.push_back(cp);
    }
    renderConvokeV16(cd, t, [](int x, int y, int w, int h, int idx) {
        addHit(x, y, w, h, HIT_GRID_CARD, idx);
    });
    return;
}
