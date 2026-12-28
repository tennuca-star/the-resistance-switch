// game_flow.h — Fluxo da partida: entrar de fase, robôs, grade e entrada simultânea (modos de controle)
// Desfragmentado na v0.9.8. Incluído pelo main.cpp.
#pragma once

static void enterPhase() {
    using namespace game;
    g_phaseStart = elapsedSec(); g_botActed = false; g_botTimer = elapsedSec();
    g_gridFocus = g_game.leaderIndex >= 0 ? g_game.leaderIndex : 0;
    g_revealHold = 0.0; g_revealHoldLocked = true;
    g_missionRevealLastShown = 0;
    g_shuffleLastSound = -1;
    g_timerRem = double(timerSecondsForOption(g_timerOption));
    g_timerPaused = false;
    g_timerLastBeep = -1;
    g_roomVoteCountBeep = -1;
    g_roomVoteReady = false;
    g_historyOpen = false;
    if (g_game.phase == Phase::TeamProposal) {
        MissionConfig mc; currentMissionConfig(g_game, mc);
        g_roundBannerText = "OPERAÇÃO 0" + std::to_string(g_game.missionIndex + 1) + "  —  " + std::to_string(mc.teamSize) + " AGENTES";
        g_roundBannerSub = "Líder da vez: " + g_game.players[g_game.leaderIndex].name +
            (mc.failsRequired > 1 ? "   •   EXIGE 2 SABOTAGENS!" : "");
        g_roundBannerUntil = elapsedSec() + 1.15;
        g_sfx.play(Sfx::RoundBanner);
    }
    if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
        for (auto& p : g_game.players) if (p.isBot) castVote(g_game, p.id, botVote(g_game, p.id, g_rng));
        bool liveMulti = (g_controlMode > 0 && g_vib.connectedCount() >= 2);
        if (!liveMulti && g_voteStyle == 0) {
            for (auto& p : g_game.players) if (!p.isBot) g_game.votes[p.id] = 1;
            g_voteQueue.clear();
            g_voteCursor = 0; g_voteCurtain = false;
            g_gridFocus = 0;
        } else {
            g_voteQueue.clear();
            for (auto& p : g_game.players) if (!p.isBot && g_game.votes[p.id] < 0) g_voteQueue.push_back(p.id);
            g_voteCursor = 0; g_voteCurtain = false;
            if (g_voteQueue.empty() && allVotesCast(g_game)) resolveVote(g_game);
        }
    }
    if (g_game.phase == Phase::MissionExecution) {
        int planned = 0;
        for (int id : g_game.missionQueue) {
            auto& p = g_game.players[id];
            if (p.isBot) {
                bool success = botMissionCard(g_game, id, g_rng, planned);
                if (!success) planned++;
                submitMissionCard(g_game, id, success);
            }
        }
        g_missionQueueUi.clear();
        for (int i = 0; i < int(g_game.missionQueue.size()); i++)
            if (!g_game.players[g_game.missionQueue[i]].isBot && g_game.missionCards[i] < 0)
                g_missionQueueUi.push_back(g_game.missionQueue[i]);
        g_missionCursorUi = 0; g_missionCurtain = false;
        g_missionSwapped = (g_rng() & 1) != 0;
        g_missionChoice = -1;
        // Multi-Controle: vibra APENAS os controles dos convocados!
        if (g_controlMode == 1 && g_vib.connectedCount() >= 2) {
            for (int seat : g_missionQueueUi) vibrateForPlayer(seat, VibPattern::Double);
        }
        if (g_missionQueueUi.empty() && allMissionCardsIn(g_game)) resolveMission(g_game, g_rng);
    }
    if (g_game.phase == Phase::Assassination) {
        g_sniperHold = 0.0; g_sniperHoldTarget = -1; g_touchHeld = false;
        if (g_gridFocus == g_game.assassinId)
            g_gridFocus = (g_game.assassinId == 0 && int(g_game.players.size()) > 1) ? 1 : 0;
        g_lastHeartbeatAt = elapsedSec();
        g_sfx.play(Sfx::Sabotage);
        g_fx.shake(10.0, 0.35);
        g_vib.pulseAll(VibPattern::LongStrong);
    }
    if (g_game.phase == Phase::GameOver) {
        bool blue = g_game.winner == Faction::Resistance;
        if (!g_statsRecordedForMatch) {
            g_statsRecordedForMatch = true;
            g_statsGames++;
            if (blue) g_statsResWins++; else g_statsSpyWins++;
            saveFamilyStats();
        }
        g_sfx.play(blue ? Sfx::Victory : Sfx::Defeat);
        g_fx.burst(W / 2, 240, blue ? C_RES : C_SPY, 44);
        g_vib.pulseAll(blue ? VibPattern::Double : VibPattern::TripleSpy);
    }
    autoSave();
}

static void afterPhaseChange(game::Phase before) {
    if (g_game.phase != before) enterPhase(); else autoSave();
}

static void botStep() {
    using namespace game;
    double now = elapsedSec();
    if (g_botActed || now - g_botTimer < 1.4) return;
    Phase ph = g_game.phase;
    if (ph == Phase::TeamProposal && g_game.players[g_game.leaderIndex].isBot) {
        auto team = botProposeTeam(g_game, g_game.leaderIndex, g_rng);
        g_game.proposedTeam.clear();
        for (int id : team) toggleTeamMember(g_game, id);
        g_botActed = true; g_botTimer = now;
        autoSave();
    }
    if (ph == Phase::Assassination && g_game.assassinId >= 0 && g_game.players[g_game.assassinId].isBot) {
        int target = botAssassinationTarget(g_game, g_game.assassinId, g_rng);
        if (target >= 0) {
            Phase before = g_game.phase;
            assassinate(g_game, target); g_botActed = true; clearSave(); afterPhaseChange(before);
        }
    }
}

static void botConfirmStep() {
    using namespace game;
    if (g_game.phase == Phase::TeamProposal && g_botActed &&
        g_game.players[g_game.leaderIndex].isBot && elapsedSec() - g_botTimer > 1.6) {
        Phase before = g_game.phase;
        if (confirmTeam(g_game)) afterPhaseChange(before);
        g_botActed = false;
    }
}

static int gridCols() { int n = int(g_game.players.size()); return std::max(1, (n + 1) / 2); }

static void gridMove(u64 down) {
    int n = int(g_game.players.size()), cols = gridCols();
    if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) g_gridFocus = std::min(n - 1, g_gridFocus + 1);
    if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) g_gridFocus = std::max(0, g_gridFocus - 1);
    if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) g_gridFocus = std::min(n - 1, g_gridFocus + cols);
    if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) g_gridFocus = std::max(0, g_gridFocus - cols);
}

static void simultaneousInput(PadState* pads) {
    using namespace game;
    if (g_controlMode == 0) return;
    bool liveMulti = g_vib.connectedCount() >= 2;
    int startPad = liveMulti ? 0 : 1;
    for (int i = startPad; i < 8; i++) {
        u64 d = padGetButtonsDown(&pads[i]);
        if (!d) continue;
        if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
            if (g_controlMode == 1) {
                int seat = i;
                if (seat < int(g_game.players.size()) && !g_game.players[seat].isBot && g_game.votes[seat] < 0) {
                    if (d & HidNpadButton_Y) { castVote(g_game, seat, true); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & HidNpadButton_A) { castVote(g_game, seat, false); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                }
            } else {
                for (int half = 0; half < 2; half++) {
                    int seat = i * 2 + half;
                    if (seat >= int(g_game.players.size()) || g_game.players[seat].isBot || g_game.votes[seat] >= 0) continue;
                    // 1 controle para 2 pessoas: esquerda aprova, direita rejeita
                    u64 yes = half == 0 ? HidNpadButton_Left : HidNpadButton_Y;
                    u64 no = half == 0 ? HidNpadButton_Right : HidNpadButton_A;
                    if (d & yes) { castVote(g_game, seat, true); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & no) { castVote(g_game, seat, false); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                }
            }
            while (g_voteCursor < int(g_voteQueue.size()) &&
                   g_game.votes[g_voteQueue[g_voteCursor]] >= 0) { g_voteCursor++; }
            if (allVotesCast(g_game) && !g_game.voteBannerActive) {
                resolveVote(g_game);
                if (!g_game.lastVoteResult.approved) { g_sfx.play(Sfx::Sabotage); g_fx.shake(8.0, 0.25); }
                else g_sfx.play(Sfx::Success);
                autoSave();
            }
        } else if (g_game.phase == Phase::MissionExecution && g_controlMode == 1 && liveMulti) {
            int seat = i;
            if (seat < int(g_game.players.size()) && !g_game.players[seat].isBot) {
                auto it = std::find(g_game.missionQueue.begin(), g_game.missionQueue.end(), seat);
                if (it != g_game.missionQueue.end()) {
                    int idx = int(it - g_game.missionQueue.begin());
                    if (g_game.missionCards[idx] < 0 && (d & (HidNpadButton_Y | HidNpadButton_A))) {
                        bool wantSuccess = (d & HidNpadButton_Y) != 0;
                        // REGRA ANTI-ENTREGA v1.6: Resistência apertando (A) grava SUCESSO em silêncio!
                        if (!wantSuccess && g_game.players[seat].faction == Faction::Resistance) wantSuccess = true;
                        submitMissionCard(g_game, seat, wantSuccess);
                        g_sfx.play(Sfx::Confirm);
                        vibrateForPlayer(seat, VibPattern::Short);
                        if (allMissionCardsIn(g_game)) {
                            resolveMission(g_game, g_rng);
                            g_phaseStart = elapsedSec();
                            g_missionRevealLastShown = 0;
                            g_shuffleLastSound = -1;
                        }
                        autoSave();
                    }
                }
            }
        }
    }
}
