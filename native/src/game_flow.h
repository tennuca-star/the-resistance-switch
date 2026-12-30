// game_flow.h — Fluxo da partida: entrar de fase, robôs, grade e entrada simultânea (modos de controle)
// Desfragmentado na v0.9.8. Incluído pelo main.cpp. Controles: docs/CONTROLES.md.
#pragma once

// Fotografa o estilo secreto da fase que está começando (ver main.cpp).
// Simultâneo só nos modos 2/3 e com 2+ controles presentes na entrada;
// joinha na sala só no modo 1 com essa opção. Fora disso, sequencial
// secreto no controle principal. A foto não muda no meio da fase.
static void lockSecretStyle(bool isVote) {
    g_secretLocked = true;
    g_secretControlMode = g_controlMode;
    g_secretMainConsumed = false;
    int present = 0;
    for (int i = 0; i < 8; i++) {
        g_secretPadKind[i] = padKindForSlot(i);
        g_secretPadPresent[i] = g_secretPadKind[i] != PadKind::None;
        if (g_secretPadPresent[i]) present++;
    }
    g_secretSimultaneous = (g_controlMode > 0 && present >= 2);
    g_secretRoomVote = (isVote && g_controlMode == 0 && g_voteStyle == 0);
}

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
    g_boardCurtain = false;
    g_boardCurtainSeat = -1;
    if (g_game.phase == Phase::TeamProposal) {
        MissionConfig mc; currentMissionConfig(g_game, mc);
        g_roundBannerText = "OPERAÇÃO 0" + std::to_string(g_game.missionIndex + 1) + "  —  " + std::to_string(mc.teamSize) + " AGENTES";
        g_roundBannerSub = "Líder da vez: " + g_game.players[g_game.leaderIndex].name +
            (mc.failsRequired > 1 ? "   •   EXIGE 2 SABOTAGENS!" : "");
        g_roundBannerUntil = 0.0; // v0.13.0: intersticial substitui a faixa
        g_interstitial.show("v16_swords", g_content.interEquipe,
            "Líder: " + g_game.players[g_game.leaderIndex].name + " · " +
            std::to_string(mc.teamSize) + " agentes" +
            (mc.failsRequired > 1 ? " · exige 2 sabotagens" : ""), C_GREEN);
        g_transition.start(C_GREEN);
        g_sfx.play(Sfx::RoundBanner);
    }
    if (g_game.phase != Phase::TeamVote && g_game.phase != Phase::MissionExecution)
        clearSecretLock();
    if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
        g_interstitial.show("v16_users", g_content.interVotacao, g_content.interVotacaoSub, C_AMBER);
        g_transition.start(C_AMBER);
        lockSecretStyle(true);
        for (auto& p : g_game.players) if (p.isBot) castVote(g_game, p.id, botVote(g_game, p.id, g_rng));
        if (g_secretRoomVote) {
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
        g_interstitial.show("v16_shield", g_content.interMissao, g_content.interMissaoSub, C_GREEN);
        g_transition.start(C_GREEN);
        lockSecretStyle(false);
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
        // Simultâneo (modos 2/3): vibra só os controles dos convocados
        // (lista pública na tela; o pulso não diz nada da carta).
        if (g_secretSimultaneous) {
            for (int seat : g_missionQueueUi)
                if (seat < 8 && g_secretPadPresent[seat]) g_vib.pulse(seat, VibPattern::Double);
        }
        if (g_missionQueueUi.empty() && allMissionCardsIn(g_game)) resolveMission(g_game, g_rng);
    }
    if (g_game.phase == Phase::MissionReveal) {
        g_interstitial.show("v16_eye", g_content.interRevelacao, g_content.interRevelacaoSub, C_FOCUS);
        g_transition.start(C_FOCUS);
    }
    if (g_game.phase == Phase::Assassination) {
        g_interstitial.show("v16_crosshair", g_content.interTiro, g_content.interTiroSub, C_SPY);
        g_transition.start(C_SPY);
        g_sniperHold = 0.0; g_sniperHoldTarget = -1; g_touchHeld = false;
        if (g_gridFocus == g_game.assassinId)
            g_gridFocus = (g_game.assassinId == 0 && int(g_game.players.size()) > 1) ? 1 : 0;
        g_lastHeartbeatAt = elapsedSec();
        g_sfx.play(Sfx::Sabotage);
        g_fx.shake(10.0, 0.35);
        g_vib.pulseAll(VibPattern::LongStrong);
    }
    if (g_game.phase == Phase::GameOver) {
        g_transition.start(g_game.winner == Faction::Resistance ? C_RES : C_SPY);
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

// Navegação já filtrada pelo main.cpp (analógico sempre; D-Pad só no
// controle completo — deitado, os botões de direção são aprovar/rejeitar/
// dossiê/voltar e não podem mover a grade ao mesmo tempo).
static void gridMove(bool right, bool left, bool down, bool up) {
    int n = int(g_game.players.size()), cols = gridCols();
    if (right) g_gridFocus = std::min(n - 1, g_gridFocus + 1);
    if (left) g_gridFocus = std::max(0, g_gridFocus - 1);
    if (down) g_gridFocus = std::min(n - 1, g_gridFocus + cols);
    if (up) g_gridFocus = std::max(0, g_gridFocus - cols);
}

// Entrada simultânea dos modos 2 (duplas deitadas) e 3 (multi).
// Só roda se o estilo travado na entrada da fase for simultâneo; fora
// disso, só o controle principal vota, na vez (main.cpp). Cada slot é
// uma cadeira e os botões são traduzidos pelo estilo TRAVADO do slot
// (completo / Joy-Con esquerdo deitado / direito deitado). Cadeiras
// 9-10, sem slot ou desconectadas caem no fallback sequencial secreto
// do controle principal (secretFallbackSeat), nunca travam a fase.
// Retorno idêntico aprovar/rejeitar e sucesso/sabotar: mesmo som e
// mesma vibração neutra, tela só mostra VOTOU / CARTA SELADA.
static void simultaneousInput(PadState* pads) {
    using namespace game;
    g_secretMainConsumed = false;
    if (!g_secretLocked || !g_secretSimultaneous) return;
    bool isVote = (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive);
    bool isExec = (g_game.phase == Phase::MissionExecution);
    if (!isVote && !isExec) return;
    for (int seat = 0; seat < 8 && seat < int(g_game.players.size()); seat++) {
        if (g_game.players[seat].isBot || !g_secretPadPresent[seat]) continue;
        PadActions act = translatePad(g_secretPadKind[seat], padGetButtonsDown(&pads[seat]));
        if (!act.approve && !act.rejectConfirm) continue;
        // Apertar os dois lados juntos conta como aprovar/sucesso
        // (mesma prioridade de antes, igual para qualquer facção).
        bool approveSide = act.approve;
        if (isVote) {
            if (g_game.votes[seat] >= 0) continue;
            castVote(g_game, seat, approveSide);
        } else {
            auto it = std::find(g_game.missionQueue.begin(), g_game.missionQueue.end(), seat);
            if (it == g_game.missionQueue.end()) continue;
            int idx = int(it - g_game.missionQueue.begin());
            if (g_game.missionCards[idx] >= 0) continue;
            bool success = approveSide;
            // Anti-entrega: Resistência apertando o lado de sabotar grava
            // SUCESSO em silêncio, com retorno 100% igual ao do Espião.
            if (!success && g_game.players[seat].faction == Faction::Resistance)
                success = true;
            submitMissionCard(g_game, seat, success);
        }
        g_sfx.play(Sfx::Confirm);
        g_vib.pulse(seat, VibPattern::Neutral);
        if (seat == 0) g_secretMainConsumed = true;
        autoSave();
    }
    if (isVote) {
        while (g_voteCursor < int(g_voteQueue.size()) &&
               g_game.votes[g_voteQueue[g_voteCursor]] >= 0) g_voteCursor++;
        if (allVotesCast(g_game) && !g_game.voteBannerActive) {
            resolveVote(g_game);
            if (!g_game.lastVoteResult.approved) { g_sfx.play(Sfx::Sabotage); g_fx.shake(8.0, 0.25); }
            else g_sfx.play(Sfx::Success);
            g_vib.pulseAll(g_game.lastVoteResult.approved ? VibPattern::Short : VibPattern::LongStrong);
            autoSave();
        }
    } else if (allMissionCardsIn(g_game)) {
        resolveMission(g_game, g_rng);
        g_phaseStart = elapsedSec();
        g_missionRevealLastShown = 0;
        g_shuffleLastSound = -1;
        autoSave();
    }
}
