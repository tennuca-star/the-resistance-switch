// rml_app.h — Orquestrador completo do jogo em RmlUi (v0.19.2 — JOGO_COMPLETO_PARA_ANTIGRAVITY.md).
// Coordena g_rmlHome, g_rmlPart1 e g_rmlPart2 diretamente sobre game_core.h,
// save_io.h, update_check.h, sound_fx.h, vibration.h e controles por posicao do Switch.
#pragma once

#include "rml_backend.h"
#include "rml_home.h"
#include "rml_part1.h"
#include "rml_part2.h"
#include "game_core.h"
#include "version.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

namespace rml_app {

enum class Layer { Home, Part1, Part2 };

struct InputFrame {
    // Controle principal (slot 0 / handheld / qualquer controle em menus)
    bool up = false, down = false, left = false, right = false;
    bool posRight = false; // confirmar / escalar / recusar / sabotar
    bool posDown  = false; // voltar / sair
    bool posLeft  = false; // aprovar / sucesso / robo / dossie
    bool posUp    = false; // confirmar equipe / trocar
    bool plus     = false; // Start / Pausa
    bool minus    = false; // Pausa
    bool btnL     = false;
    bool btnR     = false;
    bool btnSL    = false;
    bool btnSR    = false;
    bool stickMoved = false;

    // Estado continuo (para Testar Controles acender em tempo real)
    bool heldSL = false, heldSR = false, heldMinus = false, heldPlus = false;
    bool heldStick = false, heldUp = false, heldDown = false, heldLeft = false, heldRight = false;

    // Votos simultaneos por slot (0..7) nos modos Duplas / 3+ Controles
    bool slotApprove[8] = {false};
    bool slotReject[8]  = {false};
    int  connectedCount = 1;
    std::string connectedSummary;
};

struct Callbacks {
    void (*playClick)() = nullptr;
    void (*playConfirm)() = nullptr;
    void (*playBack)() = nullptr;
    void (*playWin)() = nullptr;
    void (*playLose)() = nullptr;
    void (*pulseAllNeutral)() = nullptr;
    void (*saveMatch)() = nullptr;
    bool (*loadMatch)() = nullptr;
    void (*deleteMatch)() = nullptr;
    void (*saveSettings)() = nullptr;
    void (*saveAgentNames)() = nullptr;
    bool (*renameAgentSwkbd)(int agentIdx, std::string& inOutName) = nullptr;
    void (*triggerUpdateCheck)() = nullptr;
    void (*triggerUpdateDownload)() = nullptr;
    void (*quitToSwitchHome)() = nullptr;
    bool (*peekSaveFull)(game::GameState& out) = nullptr;
};

struct App {
    rml_home::Screen  home;
    rml_part1::Screen part1;
    rml_part2::Screen part2;

    Layer layer = Layer::Home;
    bool loaded = false;

    // Home state
    bool hasSave = false;
    int  homeFocus = 0;
    int  savePlayers = 0;
    int  saveRound = 1;
    bool homePopupOpen = false;
    int  homePopupFocus = 1;

    // Part 1 state
    rml_part1::ViewData p1;
    rml_part1::Page testReturnPage = rml_part1::Page::Controles;
    int popupActionKind = 0; // 1=soon_board, 2=delete_save, 3=info_only

    // Part 2 state
    rml_part2::ViewData p2;
    rml_part2::Phase pausePrevPhase = rml_part2::Phase::Equipe;
    rml_part2::Phase interNextPhase = rml_part2::Phase::Votacao;
    rml_part2::Phase introNextPhase = rml_part2::Phase::Equipe;

    // Setup seats chosen on "Quem vai jogar?" (size 5..10, values 0..17)
    std::vector<int>  chosenAgents;
    std::vector<bool> chosenBots;

    // Timers (all shifted on Switch standby wakeup!)
    double phaseStartAt = 0.0;
    double phaseDuration = 0.0;
    double carouselStartAt = 0.0;
    double botActAt = 0.0;
    double toastUntil = 0.0;
    double revealFlipStart = 4.2;
    bool   revealResultApplied = false;
    bool   correctedResSabotage = false;
    std::vector<int> rawMissionCards; // shuffled 1=ok, 0=sab

    // Shared references to host/Switch engine state
    game::GameState* gameState = nullptr;
    std::mt19937*    rng = nullptr;
    std::string*     customNames = nullptr; // array[18]
    int*             controlModePtr = nullptr; // 0=1ctrl, 1=multi, 2=pair (note UI order: 0=1ctrl, 1=pair, 2=multi)
    bool*            rumblePtr = nullptr;
    int*             volumePtr = nullptr;
    int*             timerPtr = nullptr;
    int*             voteStylePtr = nullptr; // 0=open, 1=secret
    Callbacks        cb;

    bool init(rml_bridge::Runtime& rt) {
        if (loaded) return true;
        if (!rt.ok) return false;
        bool okH = home.load(rt);
        bool ok1 = part1.load(rt);
        bool ok2 = part2.load(rt);
        loaded = okH && ok1 && ok2;
        if (loaded) {
            setLayer(Layer::Home);
            p1.versionStr = std::string("v") + APP_VERSION_STR;
        }
        return loaded;
    }

    void shutdown() {
        home.unload();
        part1.unload();
        part2.unload();
        loaded = false;
    }

    void shiftTimers(double gap) {
        if (gap <= 0.0) return;
        phaseStartAt += gap;
        carouselStartAt += gap;
        if (botActAt > 0.0) botActAt += gap;
        if (toastUntil > 0.0) toastUntil += gap;
    }

    void setLayer(Layer l) {
        layer = l;
        home.setVisible(l == Layer::Home);
        part1.setVisible(l == Layer::Part1);
        part2.setVisible(l == Layer::Part2);
    }

    void showToast(const std::string& msg, double now, double sec = 2.4) {
        p2.toastText = msg;
        toastUntil = now + sec;
    }

    void refreshSaveInfo() {
        game::GameState tmp;
        if (cb.peekSaveFull && cb.peekSaveFull(tmp) && !tmp.players.empty()) {
            hasSave = true;
            savePlayers = int(tmp.players.size());
            saveRound = std::max(1, std::min(5, tmp.missionIndex + 1));
            p1.savePlayers = savePlayers;
            p1.saveRound = saveRound;
            p1.saveResScore = tmp.resistanceScore;
            p1.saveSpyScore = tmp.spyScore;
            for (int r = 0; r < 5; r++) {
                if (tmp.missionResults[r].completed) {
                    p1.saveMissionState[r] = (tmp.missionResults[r].outcome == game::Faction::Resistance) ? 1 : 2;
                } else {
                    p1.saveMissionState[r] = 0;
                }
            }
            switch (tmp.phase) {
                case game::Phase::RoleReveal: p1.savePhaseText = "Faltava revelar os papéis"; break;
                case game::Phase::TeamProposal: p1.savePhaseText = "Agora é a vez de montar a equipe"; break;
                case game::Phase::TeamVote: p1.savePhaseText = "Votação da equipe em andamento"; break;
                case game::Phase::MissionExecution: p1.savePhaseText = "Missão secreta em andamento"; break;
                case game::Phase::MissionReveal: p1.savePhaseText = "Revelação das cartas da missão"; break;
                case game::Phase::Assassination: p1.savePhaseText = "Tiro final do Assassino"; break;
                default: p1.savePhaseText = "Partida em andamento"; break;
            }
        } else {
            hasSave = false;
            savePlayers = 0;
            saveRound = 1;
        }
    }

    // Sync UI controlMode (0=1ctrl, 1=pair, 2=multi) <-> engine g_controlMode (0=1ctrl, 1=multi, 2=pair)
    int engineToUiCtrl(int eng) const { return (eng == 2) ? 1 : ((eng == 1) ? 2 : 0); }
    int uiToEngineCtrl(int ui) const  { return (ui == 1) ? 2 : ((ui == 2) ? 1 : 0); }

    std::string agentName(int idx) const {
        int a = ((idx % 18) + 18) % 18;
        if (customNames && !customNames[a].empty()) return customNames[a];
        return game::kFamilyRoster[a];
    }

    void syncFromEngineSettings() {
        if (controlModePtr) p1.controlMode = engineToUiCtrl(*controlModePtr);
        if (rumblePtr)      p1.rumble = *rumblePtr;
        if (volumePtr)      p1.volumeLevel = *volumePtr;
        if (timerPtr)       p1.timerOption = *timerPtr;
        if (voteStylePtr)   p1.openVote = (*voteStylePtr == 0);
        p1.agentName = agentName(p1.agentIdx);
    }

    void pushSettingsToEngine() {
        if (controlModePtr) *controlModePtr = uiToEngineCtrl(p1.controlMode);
        if (rumblePtr)      *rumblePtr = p1.rumble;
        if (volumePtr)      *volumePtr = p1.volumeLevel;
        if (timerPtr)       *timerPtr = p1.timerOption;
        if (voteStylePtr)   *voteStylePtr = p1.openVote ? 0 : 1;
        if (cb.saveSettings) cb.saveSettings();
    }

    // ==================== PART 2 MATCH HELPERS ====================
    void initSeatsForCount(int n) {
        n = std::max(5, std::min(10, n));
        if (int(chosenAgents.size()) != n) {
            chosenAgents.resize(n);
            chosenBots.assign(n, false);
            for (int i = 0; i < n; i++) chosenAgents[i] = i;
        }
        p2.playerCount = n;
        p2.seats.resize(n);
        for (int i = 0; i < n; i++) {
            p2.seats[i] = rml_part2::SeatItem{};
            p2.seats[i].agentIdx = chosenAgents[i];
            p2.seats[i].name = agentName(chosenAgents[i]);
            p2.seats[i].isBot = chosenBots[i];
        }
        p2.cursor = std::max(0, std::min(n - 1, p2.cursor));
    }

    void swapSeatAgent(int seatIdx, int dir) {
        int n = int(chosenAgents.size());
        if (seatIdx < 0 || seatIdx >= n) return;
        int a = chosenAgents[seatIdx];
        for (int tries = 0; tries < 18; tries++) {
            a = (a + dir + 18) % 18;
            if (std::find(chosenAgents.begin(), chosenAgents.end(), a) == chosenAgents.end()) break;
        }
        chosenAgents[seatIdx] = a;
        initSeatsForCount(n);
    }

    void syncP2FromGameState() {
        if (!gameState) return;
        const auto& g = *gameState;
        int n = int(g.players.size());
        if (n < 5) return;
        p2.playerCount = n;
        p2.leaderIdx = g.leaderIndex;
        p2.roundIdx = std::max(0, std::min(4, g.missionIndex));
        p2.resScore = g.resistanceScore;
        p2.spyScore = g.spyScore;
        p2.rejects = g.consecutiveRejections;
        p2.openVote = p1.openVote;
        p2.simultaneous = (p1.controlMode != 0);
        p2.picked = g.proposedTeam;

        for (int r = 0; r < 5; r++) {
            if (g.missionResults[r].completed) {
                p2.missionResults[r] = (g.missionResults[r].outcome == game::Faction::Resistance) ? 1 : 2;
            } else {
                p2.missionResults[r] = 0;
            }
        }

        p2.seats.resize(n);
        for (int i = 0; i < n; i++) {
            const auto& pl = g.players[i];
            auto& s = p2.seats[i];
            s.agentIdx = pl.familyId;
            s.name = pl.name;
            s.isBot = pl.isBot;
            s.isSpy = (pl.faction == game::Faction::Spy);
            s.roleLabel = game::roleMeta(pl.role).shortName;
            for (int r = 0; r < 5; r++) {
                if (g.missionResults[r].completed) {
                    bool inT = std::find(g.missionResults[r].teamIds.begin(), g.missionResults[r].teamIds.end(), i)
                               != g.missionResults[r].teamIds.end();
                    s.missionHist[r] = inT ? ((g.missionResults[r].outcome == game::Faction::Resistance) ? 1 : 2) : 0;
                } else if (r == g.missionIndex) {
                    bool inP = std::find(g.proposedTeam.begin(), g.proposedTeam.end(), i) != g.proposedTeam.end();
                    s.missionHist[r] = inP ? 3 : 0;
                } else {
                    s.missionHist[r] = 0;
                }
            }
            s.voteHist.clear();
            for (const auto& he : g.history) {
                if (std::find(he.approverIds.begin(), he.approverIds.end(), i) != he.approverIds.end())
                    s.voteHist.push_back(1);
                else if (std::find(he.rejecterIds.begin(), he.rejecterIds.end(), i) != he.rejecterIds.end())
                    s.voteHist.push_back(0);
            }
        }

        // Dossier rounds
        for (int r = 0; r < 5; r++) p2.dossier[r] = rml_part2::DossierRound{};
        for (const auto& he : g.history) {
            if (!he.approved) continue;
            int mi = he.missionNumber - 1;
            if (mi < 0 || mi >= 5) continue;
            auto& dr = p2.dossier[mi];
            dr.played = true;
            dr.resWon = (he.missionOutcome == game::Faction::Resistance);
            dr.teamSeatIds = he.teamIds;
            dr.approvers = he.approverIds;
            dr.rejecters = he.rejecterIds;
            dr.sabotages = he.sabotageCount;
        }
    }

    void enterP2Phase(rml_part2::Phase ph, double now, double autoSec = 0.0) {
        p2.phase = ph;
        phaseStartAt = now;
        phaseDuration = autoSec;
        p2.autoProgressPct = (autoSec > 0.0) ? 0 : -1;
        if (ph == rml_part2::Phase::Equipe) {
            p2.scorePanel = 0;
            carouselStartAt = now;
        }
        botActAt = 0.0;
    }

    void fillRoleScreen(int personIdx) {
        if (!gameState || personIdx < 0 || personIdx >= int(gameState->players.size())) return;
        const auto& g = *gameState;
        const auto& pl = g.players[personIdx];
        p2.rolePersonIdx = personIdx;
        p2.roleIsRed = (pl.faction == game::Faction::Spy);

        auto meta = game::roleMeta(pl.role);
        p2.roleHeadline = (pl.role == game::Role::Resistance) ? "Resistência"
                        : (pl.role == game::Role::Spy) ? "Infiltrado"
                        : meta.shortName;

        std::string task = p2.roleIsRed
            ? "Sabote 3 missões sem ser descoberto."
            : "Descubra os infiltrados e aprove 3 missões.";
        switch (pl.role) {
            case game::Role::Commander:
                task += " Você sabe quem são os infiltrados — cuidado com o Assassino no fim."; break;
            case game::Role::Bodyguard:
                task += " Um dos dois abaixo é o Comandante de verdade."; break;
            case game::Role::Assassin:
                task += " Se a Resistência vencer as missões, você ainda pode acertar o Comandante."; break;
            case game::Role::FalseCommander:
                task += " Para o Guarda-Costas, você parece o Comandante."; break;
            case game::Role::DeepCover:
                task += " O Comandante não enxerga você."; break;
            case game::Role::BlindSpy:
                task += " Você não conhece os outros infiltrados."; break;
            default: break;
        }
        p2.roleTask = task;

        auto kn = game::knowledgeFor(pl, g.players);
        p2.rolePartnerSeats.clear();
        for (const auto& kp : kn.known) p2.rolePartnerSeats.push_back(kp.id);
        if (pl.faction == game::Faction::Spy) p2.rolePartnersCap = "Seus parceiros infiltrados";
        else if (pl.role == game::Role::Commander) p2.rolePartnersCap = "Os infiltrados são estes";
        else if (pl.role == game::Role::Bodyguard) p2.rolePartnersCap = "Comandante ou Falso Comandante";
        else p2.rolePartnersCap.clear();
    }

    int nextHumanRoleIdx(int fromIdx) const {
        if (!gameState) return -1;
        for (int i = fromIdx; i < int(gameState->players.size()); i++) {
            if (!gameState->players[i].isBot) return i;
        }
        return -1;
    }

    void startNewMatchFromSeats(double now) {
        if (!gameState || !rng) return;
        game::GameState g;
        g.mode = p1.completeMode ? game::Mode::Complete : game::Mode::Classic;
        g.roleOptions.bodyguard = p1.roleOn[1];
        g.roleOptions.falseCommander = p1.roleOn[3];
        g.roleOptions.deepCover = p1.roleOn[4];
        g.roleOptions.blindSpy = p1.roleOn[5];
        g.players = game::makePlayers(chosenAgents, chosenBots);
        for (size_t i = 0; i < g.players.size(); i++) {
            g.players[i].name = agentName(chosenAgents[i]);
        }
        game::startMatch(g, *rng);
        *gameState = g;
        if (cb.saveMatch) cb.saveMatch();
        syncP2FromGameState();
        p2.rolePersonIdx = nextHumanRoleIdx(0);
        enterP2Phase(rml_part2::Phase::PreJogo, now, 6.0);
    }

    void resumeSavedMatch(double now) {
        if (!cb.loadMatch || !cb.loadMatch() || !gameState) return;
        syncP2FromGameState();
        setLayer(Layer::Part2);
        switch (gameState->phase) {
            case game::Phase::RoleReveal: {
                int nxt = nextHumanRoleIdx(0);
                if (nxt >= 0) {
                    p2.rolePersonIdx = nxt;
                    enterP2Phase(rml_part2::Phase::Cortina, now, 0.0);
                } else {
                    enterP2Phase(rml_part2::Phase::Debate, now, 0.0);
                }
                break;
            }
            case game::Phase::TeamVote:
                beginTeamVote(now);
                break;
            case game::Phase::MissionExecution:
                beginMissionExec(now);
                break;
            case game::Phase::Assassination:
                p2.cursor = 0;
                enterP2Phase(rml_part2::Phase::TiroFinal, now, 0.0);
                break;
            default:
                p2.cursor = gameState->leaderIndex;
                enterP2Phase(rml_part2::Phase::Equipe, now, 0.0);
                break;
        }
    }

    void startRoundIntro(const std::string& eyebrow, double now) {
        syncP2FromGameState();
        p2.introEyebrow = eyebrow;
        introNextPhase = rml_part2::Phase::Equipe;
        enterP2Phase(rml_part2::Phase::RodadaIntro, now, 6.5);
    }

    void beginTeamVote(double now) {
        if (!gameState) return;
        syncP2FromGameState();
        int n = int(gameState->players.size());
        p2.votes.assign(n, -1);
        for (int i = 0; i < n && i < int(gameState->votes.size()); i++) {
            p2.votes[i] = gameState->votes[i];
        }
        p2.voterIdx = 0;
        while (p2.voterIdx < n && p2.votes[p2.voterIdx] >= 0) p2.voterIdx++;
        enterP2Phase(rml_part2::Phase::Votacao, now, 0.0);
        scheduleBotsIfNeeded(now);
    }

    void beginMissionExec(double now) {
        if (!gameState) return;
        syncP2FromGameState();
        p2.missionTeam = gameState->missionQueue;
        p2.missionDone.assign(p2.missionTeam.size(), 0);
        for (size_t i = 0; i < p2.missionTeam.size() && i < gameState->missionCards.size(); i++) {
            if (gameState->missionCards[i] >= 0) p2.missionDone[i] = 1;
        }
        p2.missionQueueIdx = 0;
        while (p2.missionQueueIdx < int(p2.missionDone.size()) && p2.missionDone[p2.missionQueueIdx]) p2.missionQueueIdx++;
        correctedResSabotage = false;
        p2.correctedResSabotage = false;
        enterP2Phase(rml_part2::Phase::Missao, now, 0.0);
        scheduleBotsIfNeeded(now);
    }

    void scheduleBotsIfNeeded(double now) {
        if (!gameState) return;
        if (p2.phase == rml_part2::Phase::Equipe) {
            int ldr = gameState->leaderIndex;
            if (ldr >= 0 && ldr < int(gameState->players.size()) && gameState->players[ldr].isBot) {
                if (botActAt <= 0.0) botActAt = now + 1.4;
            }
        } else if (p2.phase == rml_part2::Phase::Votacao) {
            bool needBot = false;
            if (p2.simultaneous) {
                for (size_t i = 0; i < gameState->players.size(); i++)
                    if (gameState->players[i].isBot && p2.votes[i] < 0) needBot = true;
            } else if (p2.voterIdx < int(gameState->players.size()) && gameState->players[p2.voterIdx].isBot) {
                needBot = true;
            }
            if (needBot && botActAt <= 0.0) botActAt = now + (p2.simultaneous ? 1.8 : 1.2);
        } else if (p2.phase == rml_part2::Phase::Missao) {
            bool needBot = false;
            if (p2.simultaneous) {
                for (size_t t = 0; t < p2.missionTeam.size(); t++)
                    if (!p2.missionDone[t] && gameState->players[p2.missionTeam[t]].isBot) needBot = true;
            } else if (p2.missionQueueIdx < int(p2.missionTeam.size()) && gameState->players[p2.missionTeam[p2.missionQueueIdx]].isBot) {
                needBot = true;
            }
            if (needBot && botActAt <= 0.0) botActAt = now + (p2.simultaneous ? 1.8 : 1.2);
        } else if (p2.phase == rml_part2::Phase::TiroFinal) {
            int aid = gameState->assassinId;
            if (aid >= 0 && aid < int(gameState->players.size()) && gameState->players[aid].isBot) {
                if (botActAt <= 0.0) botActAt = now + 2.2;
            }
        }
    }

    void castTeamVoteForSeat(int seatIdx, bool approve, double now) {
        if (!gameState || seatIdx < 0 || seatIdx >= int(gameState->players.size())) return;
        if (p2.votes[seatIdx] >= 0) return;
        p2.votes[seatIdx] = approve ? 1 : 0;
        game::castVote(*gameState, seatIdx, approve);
        if (cb.playClick) cb.playClick();
        if (cb.pulseAllNeutral) cb.pulseAllNeutral();

        int n = int(gameState->players.size());
        int voted = 0;
        for (int v : p2.votes) if (v >= 0) voted++;
        if (voted >= n) {
            finishTeamVote(now);
            return;
        }
        if (!p2.simultaneous) {
            p2.voterIdx = seatIdx + 1;
            while (p2.voterIdx < n && p2.votes[p2.voterIdx] >= 0) p2.voterIdx++;
            if (p2.voterIdx >= n) { finishTeamVote(now); return; }
        }
        botActAt = 0.0;
        scheduleBotsIfNeeded(now);
    }

    void finishTeamVote(double now) {
        if (!gameState) return;
        int yes = 0, no = 0;
        for (int v : p2.votes) { if (v == 1) yes++; else no++; }
        bool approved = (yes > int(p2.votes.size()) / 2);
        game::resolveVote(*gameState);
        if (gameState->phase != game::Phase::GameOver) {
            game::finishVoteBanner(*gameState);
        } else if (cb.deleteMatch) {
            cb.deleteMatch();
        }
        if (gameState->phase != game::Phase::GameOver && cb.saveMatch) cb.saveMatch();
        syncP2FromGameState();
        p2.voteApproved = approved;
        p2.voteYesCount = yes;
        p2.voteNoCount = no;
        if (approved) { if (cb.playWin) cb.playWin(); }
        else          { if (cb.playLose) cb.playLose(); }
        enterP2Phase(rml_part2::Phase::VotacaoResultado, now, 6.5);
    }

    void submitMissionForQueuePos(int qpos, bool wantSabotage, double now) {
        if (!gameState || qpos < 0 || qpos >= int(p2.missionTeam.size())) return;
        if (p2.missionDone[qpos]) return;
        int seatId = p2.missionTeam[qpos];
        bool isSpy = (gameState->players[seatId].faction == game::Faction::Spy);
        // Regra sagrada anti-entrega: Resistencia apertando Sabotar grava Sucesso em silencio!
        bool finalSab = wantSabotage && isSpy;
        if (wantSabotage && !isSpy) correctedResSabotage = true;
        game::submitMissionCard(*gameState, seatId, !finalSab);
        p2.missionDone[qpos] = 1;
        // Som e vibracao 100% identicos dos dois lados!
        if (cb.playClick) cb.playClick();
        if (cb.pulseAllNeutral) cb.pulseAllNeutral();

        int doneCnt = 0;
        for (int d : p2.missionDone) if (d) doneCnt++;
        if (doneCnt >= int(p2.missionTeam.size())) {
            beginReveal(now);
            return;
        }
        if (!p2.simultaneous) {
            p2.missionQueueIdx = qpos + 1;
            while (p2.missionQueueIdx < int(p2.missionDone.size()) && p2.missionDone[p2.missionQueueIdx])
                p2.missionQueueIdx++;
            if (p2.missionQueueIdx >= int(p2.missionTeam.size())) { beginReveal(now); return; }
        }
        botActAt = 0.0;
        scheduleBotsIfNeeded(now);
    }

    void beginReveal(double now) {
        if (!gameState || !rng) return;
        game::resolveMission(*gameState, *rng);
        rawMissionCards = gameState->missionRevealCards;
        p2.revealCards = rawMissionCards;
        p2.revealShuffling = true;
        p2.revealFlippedCount = 0;
        p2.revealResWon = (gameState->missionRevealOutcome == game::Faction::Resistance);
        p2.revealElapsed = 0.0;
        p2.correctedResSabotage = correctedResSabotage;
        revealResultApplied = false;
        double totalDur = 4.2 + double(rawMissionCards.size()) * 0.8 + 6.0;
        enterP2Phase(rml_part2::Phase::Revelacao, now, totalDur);
    }

    void finishRevealAndAdvance(double now) {
        if (!gameState || revealResultApplied) return;
        revealResultApplied = true;
        game::finishMissionReveal(*gameState);
        if (gameState->phase == game::Phase::GameOver) {
            if (cb.deleteMatch) cb.deleteMatch();
        } else if (cb.saveMatch) {
            cb.saveMatch();
        }
        syncP2FromGameState();
        if (gameState->phase == game::Phase::Assassination) {
            p2.cursor = 0;
            enterP2Phase(rml_part2::Phase::TiroFinal, now, 0.0);
            scheduleBotsIfNeeded(now);
        } else if (gameState->phase == game::Phase::GameOver) {
            p2.resWonGame = (gameState->winner == game::Faction::Resistance);
            p2.fimFocus = 0;
            if (p2.resWonGame) { if (cb.playWin) cb.playWin(); }
            else               { if (cb.playLose) cb.playLose(); }
            enterP2Phase(rml_part2::Phase::Fim, now, 0.0);
        } else {
            p2.cursor = gameState->leaderIndex;
            startRoundIntro("Rodada " + std::to_string(gameState->missionIndex + 1), now);
        }
    }

    // ==================== UPDATE LOOP (INPUT + TIMERS + SYNC) ====================
    void update(const InputFrame& in, double now) {
        if (!loaded) return;

        // Clear expired toast
        if (!p2.toastText.empty() && now >= toastUntil) {
            p2.toastText.clear();
        }

        if (layer == Layer::Home) {
            updateHome(in, now);
        } else if (layer == Layer::Part1) {
            updatePart1(in, now);
        } else {
            updatePart2(in, now);
        }
    }

    void updateHome(const InputFrame& in, double now) {
        auto click = home.takeClick();
        if (homePopupOpen) {
            if (in.left || in.right) { homePopupFocus = 1 - homePopupFocus; if (cb.playClick) cb.playClick(); }
            if (in.posDown || click == rml_home::ClickEvent::PopupCancel) {
                homePopupOpen = false; if (cb.playBack) cb.playBack();
            } else if (in.posRight || in.plus || click == rml_home::ClickEvent::PopupConfirm) {
                bool confirm = (click == rml_home::ClickEvent::PopupConfirm) || (homePopupFocus == 1);
                homePopupOpen = false;
                if (confirm) {
                    if (cb.playConfirm) cb.playConfirm();
                    openPart1(rml_part1::Page::Atualizar);
                    if (cb.triggerUpdateCheck) cb.triggerUpdateCheck();
                } else {
                    if (cb.playBack) cb.playBack();
                }
            }
        } else {
            // 2D grid navigation matching ui_home.h
            int oldF = homeFocus;
            if (in.right) {
                if (hasSave) {
                    if (homeFocus == 0) homeFocus = 1;
                    else if (homeFocus == 2) homeFocus = 3;
                    else if (homeFocus == 3) homeFocus = 4;
                } else {
                    if (homeFocus == 1) homeFocus = 2;
                    else if (homeFocus == 2) homeFocus = 3;
                }
            } else if (in.left) {
                if (hasSave) {
                    if (homeFocus == 1) homeFocus = 0;
                    else if (homeFocus == 4) homeFocus = 3;
                    else if (homeFocus == 3) homeFocus = 2;
                } else {
                    if (homeFocus == 3) homeFocus = 2;
                    else if (homeFocus == 2) homeFocus = 1;
                }
            } else if (in.down) {
                if (hasSave) {
                    if (homeFocus == 0) homeFocus = 2;
                    else if (homeFocus == 1) homeFocus = 4;
                } else {
                    if (homeFocus == 0) homeFocus = 1;
                }
            } else if (in.up) {
                if (hasSave) {
                    if (homeFocus == 2 || homeFocus == 3) homeFocus = 0;
                    else if (homeFocus == 4) homeFocus = 1;
                } else {
                    if (homeFocus >= 1) homeFocus = 0;
                }
            }
            if (homeFocus != oldF && cb.playClick) cb.playClick();

            int actIdx = -1;
            if (click == rml_home::ClickEvent::CardNew) actIdx = 0;
            else if (click == rml_home::ClickEvent::CardContinue && hasSave) actIdx = 1;
            else if (click == rml_home::ClickEvent::CardRules) actIdx = hasSave ? 2 : 1;
            else if (click == rml_home::ClickEvent::CardSettings) actIdx = hasSave ? 3 : 2;
            else if (click == rml_home::ClickEvent::CardUpdate) actIdx = hasSave ? 4 : 3;
            else if (click == rml_home::ClickEvent::OpenFocused || in.posRight || in.plus) actIdx = homeFocus;
            else if (click == rml_home::ClickEvent::Quit || in.posDown) {
                if (cb.quitToSwitchHome) cb.quitToSwitchHome();
                return;
            }

            if (actIdx >= 0) {
                homeFocus = actIdx;
                if (cb.playConfirm) cb.playConfirm();
                if (actIdx == 0) {
                    openPart1(rml_part1::Page::Modo);
                } else if (hasSave && actIdx == 1) {
                    refreshSaveInfo();
                    openPart1(rml_part1::Page::Continuar);
                } else if ((hasSave && actIdx == 2) || (!hasSave && actIdx == 1)) {
                    p1.ruleStep = 0; p1.ruleFocus = 1;
                    openPart1(rml_part1::Page::Regras);
                } else if ((hasSave && actIdx == 3) || (!hasSave && actIdx == 2)) {
                    syncFromEngineSettings();
                    p1.settingsTab = 0; p1.settingsFocus = 0;
                    openPart1(rml_part1::Page::Ajustes);
                } else {
                    homePopupOpen = true;
                    homePopupFocus = 1;
                }
            }
        }
        (void)now;
        std::string sp = std::to_string(savePlayers > 0 ? savePlayers : 8) + " jogadores";
        std::string sr = "Rodada " + std::to_string(saveRound > 0 ? saveRound : 1) + " de 5";
        home.sync(hasSave, homeFocus, sp, sr, std::string("v") + APP_VERSION_STR, homePopupOpen, homePopupFocus);
    }

    void openPart1(rml_part1::Page pg) {
        p1.page = pg;
        p1.popup.open = false;
        setLayer(Layer::Part1);
        part1.sync(p1);
    }

    void updatePart1(const InputFrame& in, double now) {
        std::string clk = part1.takeClick();

        // Popup ativo na Parte 1
        if (p1.popup.open) {
            if (p1.popup.showCancel && (in.left || in.right)) {
                p1.popup.focus = 1 - p1.popup.focus;
                if (cb.playClick) cb.playClick();
            }
            if (in.posDown || clk == "popup-cancel" || clk == "popup-bg") {
                p1.popup.open = false;
                if (cb.playBack) cb.playBack();
            } else if (in.posRight || in.plus || clk == "popup-ok") {
                bool ok = !p1.popup.showCancel || (clk == "popup-ok") || (p1.popup.focus == 1);
                int kind = popupActionKind;
                p1.popup.open = false;
                if (ok) {
                    if (cb.playConfirm) cb.playConfirm();
                    if (kind == 1) { p1.modoFocus = 0; openPart1(rml_part1::Page::Quantidade); }
                    else if (kind == 2) {
                        if (cb.deleteMatch) cb.deleteMatch();
                        refreshSaveInfo();
                        homeFocus = 0;
                        setLayer(Layer::Home);
                        return;
                    } else if (kind == 4) {
                        if (cb.triggerUpdateDownload) cb.triggerUpdateDownload();
                    }
                } else {
                    if (cb.playBack) cb.playBack();
                }
            }
            part1.sync(p1);
            return;
        }

        // Voltar global da Parte 1
        bool goBack = (in.posDown || clk == "back") && p1.page != rml_part1::Page::Testar;

        switch (p1.page) {
            case rml_part1::Page::Modo:
                if (in.left || in.right) { p1.modoFocus = 1 - p1.modoFocus; if (cb.playClick) cb.playClick(); }
                if (clk == "modo-tv") { p1.modoFocus = 0; openPart1(rml_part1::Page::Quantidade); if (cb.playConfirm) cb.playConfirm(); }
                else if (clk == "modo-board" || ((in.posRight || in.plus || clk == "confirm") && p1.modoFocus == 1)) {
                    p1.modoFocus = 1;
                    popupActionKind = 1;
                    p1.popup = {true, "Modo tabuleiro — em breve",
                                "O modo tabuleiro ainda está sendo preparado. Por enquanto, jogue na TV com todo mundo!",
                                "Fechar", "Jogar na TV", true, 1};
                    if (cb.playClick) cb.playClick();
                } else if (in.posRight || in.plus || clk == "confirm") {
                    if (cb.playConfirm) cb.playConfirm();
                    openPart1(rml_part1::Page::Quantidade);
                } else if (goBack) {
                    if (cb.playBack) cb.playBack();
                    setLayer(Layer::Home);
                    return;
                }
                break;

            case rml_part1::Page::Quantidade:
                if (in.up || clk == "qty-up") {
                    if (p1.playerCount < 10) { p1.playerCount++; if (cb.playClick) cb.playClick(); }
                } else if (in.down || clk == "qty-dn") {
                    if (p1.playerCount > 5) { p1.playerCount--; if (cb.playClick) cb.playClick(); }
                } else if (in.posRight || in.plus || clk == "confirm" || clk == "qty-next") {
                    if (cb.playConfirm) cb.playConfirm();
                    syncFromEngineSettings();
                    p1.ctrlFocus = p1.controlMode;
                    openPart1(rml_part1::Page::Controles);
                } else if (goBack) {
                    if (cb.playBack) cb.playBack();
                    openPart1(rml_part1::Page::Modo);
                }
                break;

            case rml_part1::Page::Controles:
                if (in.left)  { p1.ctrlFocus = (p1.ctrlFocus > 0) ? p1.ctrlFocus - 1 : 6; if (cb.playClick) cb.playClick(); }
                if (in.right) { p1.ctrlFocus = (p1.ctrlFocus + 1) % 7; if (cb.playClick) cb.playClick(); }
                if (in.down && p1.ctrlFocus < 3) { p1.ctrlFocus = 6; if (cb.playClick) cb.playClick(); }
                if (in.up   && p1.ctrlFocus >= 3){ p1.ctrlFocus = p1.controlMode; if (cb.playClick) cb.playClick(); }

                if (clk == "scen-0") { p1.controlMode = 0; p1.ctrlFocus = 0; pushSettingsToEngine(); if (cb.playConfirm) cb.playConfirm(); }
                else if (clk == "scen-1") { p1.controlMode = 1; p1.ctrlFocus = 1; pushSettingsToEngine(); if (cb.playConfirm) cb.playConfirm(); }
                else if (clk == "scen-2") { p1.controlMode = 2; p1.ctrlFocus = 2; pushSettingsToEngine(); if (cb.playConfirm) cb.playConfirm(); }
                else if (clk == "ctrl-reg") {
                    p1.ctrlMsg = in.connectedSummary.empty()
                        ? "Controles conectados: " + std::to_string(in.connectedCount) + " pronto(s)."
                        : in.connectedSummary;
                    if (cb.playConfirm) cb.playConfirm();
                } else if (clk == "ctrl-test") {
                    testReturnPage = rml_part1::Page::Controles;
                    for (int i = 0; i < 8; i++) p1.testChecked[i] = false;
                    openPart1(rml_part1::Page::Testar);
                } else if (clk == "ctrl-disc") {
                    popupActionKind = 3;
                    p1.popup = {true, "Se um controle desligar",
                                "O jogo nunca trava nem revela segredo. Basta reconectar ou passar o controle principal para terminar o voto.",
                                "", "Entendi", false, 1};
                } else if (clk == "ctrl-next") {
                    if (cb.playConfirm) cb.playConfirm();
                    openPart1(rml_part1::Page::RegrasPartida);
                } else if (in.posRight || in.plus || clk == "confirm") {
                    if (p1.ctrlFocus < 3) {
                        p1.controlMode = p1.ctrlFocus;
                        pushSettingsToEngine();
                        p1.ctrlFocus = 6;
                        if (cb.playConfirm) cb.playConfirm();
                    } else if (p1.ctrlFocus == 3) {
                        p1.ctrlMsg = "Controles prontos: " + std::to_string(in.connectedCount) + " conectado(s).";
                        if (cb.playConfirm) cb.playConfirm();
                    } else if (p1.ctrlFocus == 4) {
                        testReturnPage = rml_part1::Page::Controles;
                        for (int i = 0; i < 8; i++) p1.testChecked[i] = false;
                        openPart1(rml_part1::Page::Testar);
                    } else if (p1.ctrlFocus == 5) {
                        popupActionKind = 3;
                        p1.popup = {true, "Se um controle desligar",
                                    "O jogo nunca trava nem revela segredo. Basta reconectar ou passar o controle principal para terminar o voto.",
                                    "", "Entendi", false, 1};
                    } else {
                        if (cb.playConfirm) cb.playConfirm();
                        openPart1(rml_part1::Page::RegrasPartida);
                    }
                } else if (goBack) {
                    if (cb.playBack) cb.playBack();
                    openPart1(rml_part1::Page::Quantidade);
                }
                break;

            case rml_part1::Page::Testar: {
                bool wasDownChecked = p1.testChecked[1];
                p1.testLit[0] = in.heldSL; p1.testLit[1] = in.heldSR;
                p1.testLit[2] = in.heldMinus; p1.testLit[3] = in.heldPlus;
                p1.testLit[4] = in.heldStick; p1.testLit[5] = in.heldUp;
                p1.testLit[6] = in.heldDown; p1.testLit[7] = in.heldLeft;
                p1.testLit[8] = in.heldRight;
                if (in.posRight)   { p1.testChecked[0] = true; if (cb.playClick) cb.playClick(); }
                if (in.posDown)    { p1.testChecked[1] = true; if (cb.playClick) cb.playClick(); }
                if (in.posUp)      { p1.testChecked[2] = true; if (cb.playClick) cb.playClick(); }
                if (in.posLeft)    { p1.testChecked[3] = true; if (cb.playClick) cb.playClick(); }
                if (in.stickMoved) { p1.testChecked[4] = true; }
                if (in.plus)       { p1.testChecked[5] = true; if (cb.playClick) cb.playClick(); }
                if (in.minus)      { p1.testChecked[6] = true; if (cb.playClick) cb.playClick(); }
                if (in.btnSL || in.btnSR) { p1.testChecked[7] = true; if (cb.playClick) cb.playClick(); }

                if (clk == "test-reset") {
                    for (int i = 0; i < 8; i++) p1.testChecked[i] = false;
                    if (cb.playClick) cb.playClick();
                } else if (clk == "back" || (in.posDown && (wasDownChecked || in.heldPlus))) {
                    if (cb.playBack) cb.playBack();
                    openPart1(testReturnPage);
                }
                break;
            }

            case rml_part1::Page::RegrasPartida: {
                int maxF = 10;
                if (in.right) { p1.rpFocus = (p1.rpFocus + 1) % (maxF + 1); if (!p1.completeMode && p1.rpFocus >= 4 && p1.rpFocus <= 9) p1.rpFocus = 10; if (cb.playClick) cb.playClick(); }
                if (in.left)  { p1.rpFocus = (p1.rpFocus + maxF) % (maxF + 1); if (!p1.completeMode && p1.rpFocus >= 4 && p1.rpFocus <= 9) p1.rpFocus = 3; if (cb.playClick) cb.playClick(); }
                if (in.down) {
                    if (p1.rpFocus <= 3) p1.rpFocus = p1.completeMode ? 4 : 10;
                    else if (p1.rpFocus <= 6) p1.rpFocus += 3;
                    else p1.rpFocus = 10;
                    if (cb.playClick) cb.playClick();
                }
                if (in.up) {
                    if (p1.rpFocus == 10) p1.rpFocus = p1.completeMode ? 7 : 0;
                    else if (p1.rpFocus >= 7) p1.rpFocus -= 3;
                    else if (p1.rpFocus >= 4) p1.rpFocus = 0;
                    if (cb.playClick) cb.playClick();
                }

                auto activateRp = [&](int f) {
                    if (f == 0) { p1.completeMode = false; if (cb.playConfirm) cb.playConfirm(); }
                    else if (f == 1) { p1.completeMode = true; if (cb.playConfirm) cb.playConfirm(); }
                    else if (f == 2) { p1.openVote = false; pushSettingsToEngine(); if (cb.playConfirm) cb.playConfirm(); }
                    else if (f == 3) { p1.openVote = true; pushSettingsToEngine(); if (cb.playConfirm) cb.playConfirm(); }
                    else if (f >= 4 && f <= 9 && p1.completeMode) {
                        int ri = f - 4;
                        p1.roleOn[ri] = !p1.roleOn[ri];
                        if (cb.playClick) cb.playClick();
                    } else if (f == 10) {
                        if (cb.playConfirm) cb.playConfirm();
                        initSeatsForCount(p1.playerCount);
                        p2.cursor = 0;
                        setLayer(Layer::Part2);
                        enterP2Phase(rml_part2::Phase::Quem, now, 0.0);
                        part2.sync(p2);
                    }
                };
                if (clk == "rp-classic") activateRp(0);
                else if (clk == "rp-complete") activateRp(1);
                else if (clk == "rp-vote-secret") activateRp(2);
                else if (clk == "rp-vote-open") activateRp(3);
                else if (clk.rfind("rp-role-", 0) == 0) activateRp(4 + (clk[8] - '0'));
                else if (clk == "rp-next") activateRp(10);
                else if (in.posRight || in.plus || clk == "confirm") activateRp(p1.rpFocus);
                else if (goBack) {
                    if (cb.playBack) cb.playBack();
                    openPart1(rml_part1::Page::Controles);
                }
                break;
            }

            case rml_part1::Page::Continuar:
                if (in.up || in.down) { p1.contFocus = 1 - p1.contFocus; if (cb.playClick) cb.playClick(); }
                if (clk == "cont-resume" || ((in.posRight || in.plus || clk == "confirm") && p1.contFocus == 0)) {
                    if (cb.playConfirm) cb.playConfirm();
                    resumeSavedMatch(now);
                    return;
                } else if (clk == "cont-delete" || ((in.posRight || in.plus || clk == "confirm") && p1.contFocus == 1)) {
                    popupActionKind = 2;
                    p1.popup = {true, "Apagar a partida?",
                                "A partida salva vai sumir pra sempre e não dá pra recuperar.",
                                "Agora não", "Apagar", true, 0};
                    if (cb.playClick) cb.playClick();
                } else if (goBack) {
                    if (cb.playBack) cb.playBack();
                    setLayer(Layer::Home);
                    return;
                }
                break;

            case rml_part1::Page::Regras:
                if (in.btnL || clk == "rule-prev") {
                    if (p1.ruleStep > 0) { p1.ruleStep--; if (cb.playClick) cb.playClick(); }
                } else if (in.btnR || clk == "rule-next") {
                    if (p1.ruleStep < 4) { p1.ruleStep++; if (cb.playClick) cb.playClick(); }
                    else { if (cb.playConfirm) cb.playConfirm(); setLayer(Layer::Home); return; }
                } else if (in.left || in.right) {
                    p1.ruleFocus = 1 - p1.ruleFocus; if (cb.playClick) cb.playClick();
                } else if (in.posRight || in.plus || clk == "confirm") {
                    if (p1.ruleFocus == 0 && p1.ruleStep > 0) { p1.ruleStep--; if (cb.playClick) cb.playClick(); }
                    else if (p1.ruleStep < 4) { p1.ruleStep++; if (cb.playClick) cb.playClick(); }
                    else { if (cb.playConfirm) cb.playConfirm(); setLayer(Layer::Home); return; }
                } else if (goBack) {
                    if (cb.playBack) cb.playBack();
                    setLayer(Layer::Home);
                    return;
                }
                break;

            case rml_part1::Page::Ajustes:
                if (in.btnL || clk == "stab-prev") { p1.settingsTab = (p1.settingsTab + 3) % 4; p1.settingsFocus = 0; if (cb.playClick) cb.playClick(); }
                if (in.btnR || clk == "stab-next") { p1.settingsTab = (p1.settingsTab + 1) % 4; p1.settingsFocus = 0; if (cb.playClick) cb.playClick(); }
                if (clk.rfind("stab-", 0) == 0 && clk.size() == 6) {
                    p1.settingsTab = clk[5] - '0'; p1.settingsFocus = 0; if (cb.playClick) cb.playClick();
                }
                if (p1.settingsTab == 0) {
                    if (in.down)  { p1.settingsFocus = (p1.settingsFocus + 1) % 6; if (cb.playClick) cb.playClick(); }
                    if (in.up)    { p1.settingsFocus = (p1.settingsFocus + 5) % 6; if (cb.playClick) cb.playClick(); }
                    if (in.right && p1.settingsFocus < 3)  { p1.settingsFocus += 3; if (cb.playClick) cb.playClick(); }
                    if (in.left  && p1.settingsFocus >= 3) { p1.settingsFocus -= 3; if (cb.playClick) cb.playClick(); }
                    int act = -1;
                    if (clk.rfind("s0-", 0) == 0) act = clk[3] - '0';
                    else if (in.posRight || in.plus || clk == "confirm") act = p1.settingsFocus;
                    if (act == 0) { p1.rumble = !p1.rumble; pushSettingsToEngine(); if (cb.playClick) cb.playClick(); }
                    else if (act == 1) { testReturnPage = rml_part1::Page::Ajustes; for (int i = 0; i < 8; i++) p1.testChecked[i] = false; openPart1(rml_part1::Page::Testar); }
                    else if (act == 2) {
                        popupActionKind = 3;
                        p1.popup = {true, "Quem está com qual controle",
                                    in.connectedSummary.empty() ? ("Controles ativos: " + std::to_string(in.connectedCount)) : in.connectedSummary,
                                    "", "Fechar", false, 1};
                    } else if (act >= 3 && act <= 5) {
                        p1.controlMode = act - 3; pushSettingsToEngine(); if (cb.playConfirm) cb.playConfirm();
                    }
                } else if (p1.settingsTab == 1) {
                    if (in.down || in.right) { p1.settingsFocus = (p1.settingsFocus + 1) % 4; if (cb.playClick) cb.playClick(); }
                    if (in.up   || in.left)  { p1.settingsFocus = (p1.settingsFocus + 3) % 4; if (cb.playClick) cb.playClick(); }
                    int act = (clk.rfind("s1-", 0) == 0) ? (clk[3] - '0') : ((in.posRight || in.plus || clk == "confirm") ? p1.settingsFocus : -1);
                    if (act == 0) { p1.volumeLevel = (p1.volumeLevel + 1) % 3; pushSettingsToEngine(); if (cb.playClick) cb.playClick(); }
                    else if (act == 1) { p1.rumble = !p1.rumble; pushSettingsToEngine(); if (cb.playClick) cb.playClick(); }
                } else if (p1.settingsTab == 2) {
                    if (in.down || in.right) { p1.settingsFocus = (p1.settingsFocus + 1) % 4; if (cb.playClick) cb.playClick(); }
                    if (in.up   || in.left)  { p1.settingsFocus = (p1.settingsFocus + 3) % 4; if (cb.playClick) cb.playClick(); }
                    int act = (clk.rfind("s2-", 0) == 0) ? (clk[3] - '0') : ((in.posRight || in.plus || clk == "confirm") ? p1.settingsFocus : -1);
                    if (act == 2) { p1.timerOption = (p1.timerOption + 1) % 4; pushSettingsToEngine(); if (cb.playClick) cb.playClick(); }
                } else if (p1.settingsTab == 3) {
                    if (in.left || clk == "ag-prev")  { p1.agentIdx = (p1.agentIdx + 17) % 18; p1.agentName = agentName(p1.agentIdx); if (cb.playClick) cb.playClick(); }
                    if (in.right || clk == "ag-next") { p1.agentIdx = (p1.agentIdx + 1) % 18; p1.agentName = agentName(p1.agentIdx); if (cb.playClick) cb.playClick(); }
                    if (in.posRight || in.posUp || in.plus || clk == "ag-rename" || clk == "confirm") {
                        std::string nm = agentName(p1.agentIdx);
                        if (cb.renameAgentSwkbd && cb.renameAgentSwkbd(p1.agentIdx, nm) && game::validPlayerName(nm)) {
                            if (customNames) customNames[p1.agentIdx] = nm;
                            p1.agentName = nm;
                            if (cb.saveAgentNames) cb.saveAgentNames();
                            if (cb.playConfirm) cb.playConfirm();
                        }
                    }
                }
                if (goBack) {
                    if (cb.playBack) cb.playBack();
                    setLayer(Layer::Home);
                    return;
                }
                break;

            case rml_part1::Page::Atualizar:
                if (in.left)  { p1.updFocus = (p1.updFocus + 2) % 3; if (cb.playClick) cb.playClick(); }
                if (in.right) { p1.updFocus = (p1.updFocus + 1) % 3; if (cb.playClick) cb.playClick(); }
                if (clk == "upd-check" || ((in.posRight || in.plus || clk == "confirm") && p1.updFocus == 0)) {
                    if (cb.playConfirm) cb.playConfirm();
                    if (cb.triggerUpdateCheck) cb.triggerUpdateCheck();
                } else if (clk == "upd-auto" || ((in.posRight || in.plus || clk == "confirm") && p1.updFocus == 1)) {
                    p1.autoCheck = !p1.autoCheck;
                    if (cb.playClick) cb.playClick();
                } else if (clk == "upd-offline" || ((in.posRight || in.plus || clk == "confirm") && p1.updFocus == 2)) {
                    popupActionKind = 3;
                    p1.popup = {true, "Sem internet",
                                "O jogo funciona 100% offline. Se a internet cair durante a conferência, ele avisa com calma e continua normal.",
                                "", "Entendi", false, 1};
                } else if (goBack) {
                    if (cb.playBack) cb.playBack();
                    setLayer(Layer::Home);
                    return;
                }
                break;
        }

        if (layer == Layer::Part1) part1.sync(p1);
    }

    void updatePart2(const InputFrame& in, double now) {
        std::string clk = part2.takeClick();

        // Update auto-progress bar for timed screens
        if (phaseDuration > 0.0) {
            double el = now - phaseStartAt;
            p2.autoProgressPct = std::max(0, std::min(100, int(el * 100.0 / phaseDuration)));
        } else {
            p2.autoProgressPct = -1;
        }

        // Pause shortcut (+) / (-) during active phases
        if (p2.phase != rml_part2::Phase::Pausa && p2.phase != rml_part2::Phase::Debate &&
            p2.phase != rml_part2::Phase::Dossie && (in.plus || in.minus)) {
            if (p2.phase == rml_part2::Phase::Quem || p2.phase == rml_part2::Phase::Equipe ||
                p2.phase == rml_part2::Phase::Votacao || p2.phase == rml_part2::Phase::Missao) {
                pausePrevPhase = p2.phase;
                p2.pauseFocus = 0;
                enterP2Phase(rml_part2::Phase::Pausa, now, 0.0);
                if (cb.playClick) cb.playClick();
                part2.sync(p2);
                return;
            }
        }

        int n = std::max(5, int(p2.seats.size()));
        int gridCols = (n <= 6) ? n : (n <= 8 ? 4 : 5);

        switch (p2.phase) {
            case rml_part2::Phase::Quem:
                if (in.right) { p2.cursor = (p2.cursor + 1) % n; if (cb.playClick) cb.playClick(); }
                if (in.left)  { p2.cursor = (p2.cursor + n - 1) % n; if (cb.playClick) cb.playClick(); }
                if (in.down && n > 6)  { p2.cursor = std::min(n - 1, p2.cursor + gridCols); if (cb.playClick) cb.playClick(); }
                if (in.up   && n > 6)  { p2.cursor = std::max(0, p2.cursor - gridCols); if (cb.playClick) cb.playClick(); }
                if (in.posUp) { swapSeatAgent(p2.cursor, 1); if (cb.playClick) cb.playClick(); }
                if (in.posLeft) {
                    chosenBots[p2.cursor] = !chosenBots[p2.cursor];
                    initSeatsForCount(n);
                    if (cb.playClick) cb.playClick();
                }
                if (clk.rfind("swap-up-", 0) == 0) { swapSeatAgent(std::atoi(clk.c_str() + 8), 1); if (cb.playClick) cb.playClick(); }
                else if (clk.rfind("swap-dn-", 0) == 0) { swapSeatAgent(std::atoi(clk.c_str() + 8), -1); if (cb.playClick) cb.playClick(); }
                else if (clk.rfind("bot-", 0) == 0) {
                    int idx = std::atoi(clk.c_str() + 4);
                    if (idx >= 0 && idx < n) { chosenBots[idx] = !chosenBots[idx]; initSeatsForCount(n); if (cb.playClick) cb.playClick(); }
                } else if (clk.rfind("seat-", 0) == 0) {
                    p2.cursor = std::max(0, std::min(n - 1, std::atoi(clk.c_str() + 5)));
                    if (cb.playClick) cb.playClick();
                } else if (in.posDown) {
                    if (cb.playBack) cb.playBack();
                    openPart1(rml_part1::Page::RegrasPartida);
                    return;
                } else if (in.posRight) {
                    if (cb.playConfirm) cb.playConfirm();
                    startNewMatchFromSeats(now);
                }
                break;

            case rml_part2::Phase::PreJogo:
                if (in.posRight || clk == "advance" || (now - phaseStartAt >= 6.0)) {
                    if (p2.rolePersonIdx >= 0) enterP2Phase(rml_part2::Phase::Cortina, now, 0.0);
                    else enterP2Phase(rml_part2::Phase::Debate, now, 0.0);
                }
                break;

            case rml_part2::Phase::Cortina:
                if (in.posRight || clk == "advance") {
                    if (cb.playConfirm) cb.playConfirm();
                    if (cb.pulseAllNeutral) cb.pulseAllNeutral();
                    fillRoleScreen(p2.rolePersonIdx);
                    enterP2Phase(rml_part2::Phase::Papel, now, 0.0);
                }
                break;

            case rml_part2::Phase::Papel:
                if (in.posRight || clk == "advance") {
                    if (cb.playConfirm) cb.playConfirm();
                    if (gameState) game::confirmRevealSeen(*gameState);
                    int nxt = nextHumanRoleIdx(p2.rolePersonIdx + 1);
                    if (nxt >= 0) {
                        p2.rolePersonIdx = nxt;
                        enterP2Phase(rml_part2::Phase::Cortina, now, 0.0);
                    } else {
                        if (gameState) gameState->phase = game::Phase::TeamProposal;
                        if (cb.saveMatch) cb.saveMatch();
                        enterP2Phase(rml_part2::Phase::Debate, now, 0.0);
                    }
                }
                break;

            case rml_part2::Phase::Debate:
                // So inicia apertando Start (+) ou tocando o botao!
                if (in.plus || clk == "start-match") {
                    if (cb.playConfirm) cb.playConfirm();
                    startRoundIntro("Rodada 1", now);
                }
                break;

            case rml_part2::Phase::RodadaIntro:
                if (in.posRight || clk == "advance" || (now - phaseStartAt >= 6.5)) {
                    p2.cursor = gameState ? gameState->leaderIndex : 0;
                    enterP2Phase(introNextPhase, now, 0.0);
                    scheduleBotsIfNeeded(now);
                }
                break;

            case rml_part2::Phase::Intersticial:
                if (in.posRight || clk == "advance" || (now - phaseStartAt >= 6.0)) {
                    if (interNextPhase == rml_part2::Phase::Votacao) beginTeamVote(now);
                    else beginMissionExec(now);
                }
                break;

            case rml_part2::Phase::Equipe: {
                // Carrossel automatico do placar a cada 6,8s
                if (now - carouselStartAt >= 6.8) {
                    p2.scorePanel = 1 - p2.scorePanel;
                    carouselStartAt = now;
                }
                // Se o lider for robo, monta e envia a equipe sozinho
                if (botActAt > 0.0 && now >= botActAt && gameState && rng) {
                    botActAt = 0.0;
                    int ldr = gameState->leaderIndex;
                    if (ldr >= 0 && ldr < n && gameState->players[ldr].isBot) {
                        gameState->proposedTeam = game::botProposeTeam(*gameState, ldr, *rng);
                        syncP2FromGameState();
                        if (game::confirmTeam(*gameState)) {
                            if (cb.saveMatch) cb.saveMatch();
                            if (cb.playConfirm) cb.playConfirm();
                            p2.interWord = "Votação";
                            p2.interTone = "green";
                            interNextPhase = rml_part2::Phase::Votacao;
                            enterP2Phase(rml_part2::Phase::Intersticial, now, 6.0);
                            break;
                        }
                    }
                }
                if (in.right) { p2.cursor = (p2.cursor + 1) % n; if (cb.playClick) cb.playClick(); }
                if (in.left)  { p2.cursor = (p2.cursor + n - 1) % n; if (cb.playClick) cb.playClick(); }
                if (in.down && n > 6) { p2.cursor = std::min(n - 1, p2.cursor + gridCols); if (cb.playClick) cb.playClick(); }
                if (in.up   && n > 6) { p2.cursor = std::max(0, p2.cursor - gridCols); if (cb.playClick) cb.playClick(); }

                auto toggleCard = [&](int idx) {
                    if (!gameState) return;
                    game::MissionConfig mc{};
                    game::missionConfig(n, gameState->missionIndex, mc);
                    auto& team = gameState->proposedTeam;
                    auto it = std::find(team.begin(), team.end(), idx);
                    if (it != team.end()) {
                        team.erase(it);
                        if (cb.playClick) cb.playClick();
                    } else if (int(team.size()) < mc.teamSize) {
                        team.push_back(idx);
                        if (cb.playConfirm) cb.playConfirm();
                    } else {
                        showToast("Equipe cheia!", now, 2.0);
                    }
                    syncP2FromGameState();
                };

                if (clk.rfind("card-", 0) == 0) {
                    int idx = std::max(0, std::min(n - 1, std::atoi(clk.c_str() + 5)));
                    p2.cursor = idx;
                    toggleCard(idx);
                } else if (in.posRight) {
                    toggleCard(p2.cursor);
                } else if (in.posUp) {
                    if (gameState) {
                        game::MissionConfig mc{};
                        game::missionConfig(n, gameState->missionIndex, mc);
                        if (int(gameState->proposedTeam.size()) < mc.teamSize) {
                            int rem = mc.teamSize - int(gameState->proposedTeam.size());
                            showToast("Faltam " + std::to_string(rem) + " na equipe", now, 2.2);
                        } else if (game::confirmTeam(*gameState)) {
                            if (cb.saveMatch) cb.saveMatch();
                            if (cb.playConfirm) cb.playConfirm();
                            p2.interWord = "Votação";
                            p2.interTone = "green";
                            interNextPhase = rml_part2::Phase::Votacao;
                            enterP2Phase(rml_part2::Phase::Intersticial, now, 6.0);
                        }
                    }
                } else if (in.posLeft || clk == "dossier") {
                    if (cb.playClick) cb.playClick();
                    enterP2Phase(rml_part2::Phase::Dossie, now, 0.0);
                }
                break;
            }

            case rml_part2::Phase::Dossie:
                if (in.posDown || in.posLeft || in.posRight || !clk.empty()) {
                    if (cb.playBack) cb.playBack();
                    enterP2Phase(rml_part2::Phase::Equipe, now, 0.0);
                }
                break;

            case rml_part2::Phase::Votacao:
                // Bots votam automaticamente apos 1.2s / 1.8s
                if (botActAt > 0.0 && now >= botActAt && gameState && rng) {
                    botActAt = 0.0;
                    if (p2.simultaneous) {
                        for (int i = 0; i < n; i++) {
                            if (gameState->players[i].isBot && p2.votes[i] < 0) {
                                bool v = game::botVote(*gameState, i, *rng);
                                castTeamVoteForSeat(i, v, now);
                                if (p2.phase != rml_part2::Phase::Votacao) break;
                            }
                        }
                    } else if (p2.voterIdx < n && gameState->players[p2.voterIdx].isBot) {
                        bool v = game::botVote(*gameState, p2.voterIdx, *rng);
                        castTeamVoteForSeat(p2.voterIdx, v, now);
                    }
                }
                if (p2.phase == rml_part2::Phase::Votacao) {
                    if (p2.simultaneous) {
                        for (int slot = 0; slot < 8 && slot < n; slot++) {
                            if (!gameState->players[slot].isBot && p2.votes[slot] < 0) {
                                if (in.slotApprove[slot]) castTeamVoteForSeat(slot, true, now);
                                else if (in.slotReject[slot]) castTeamVoteForSeat(slot, false, now);
                                if (p2.phase != rml_part2::Phase::Votacao) break;
                            }
                        }
                        // Fallback p/ toque ou seats 9-10 via controle principal
                        if (p2.phase == rml_part2::Phase::Votacao && (clk == "vote-left" || clk == "vote-right")) {
                            for (int i = 0; i < n; i++) {
                                if (!gameState->players[i].isBot && p2.votes[i] < 0) {
                                    castTeamVoteForSeat(i, clk == "vote-left", now);
                                    break;
                                }
                            }
                        }
                    } else {
                        if (p2.voterIdx < n && !gameState->players[p2.voterIdx].isBot) {
                            if (in.posLeft || clk == "vote-left") castTeamVoteForSeat(p2.voterIdx, true, now);
                            else if (in.posRight || clk == "vote-right") castTeamVoteForSeat(p2.voterIdx, false, now);
                        }
                    }
                }
                break;

            case rml_part2::Phase::VotacaoResultado:
                if (in.posRight || clk == "advance" || (now - phaseStartAt >= 6.5)) {
                    if (gameState && gameState->phase == game::Phase::GameOver) {
                        p2.resWonGame = (gameState->winner == game::Faction::Resistance);
                        p2.fimFocus = 0;
                        enterP2Phase(rml_part2::Phase::Fim, now, 0.0);
                    } else if (p2.voteApproved) {
                        p2.interWord = "Missão";
                        p2.interTone = "blue";
                        interNextPhase = rml_part2::Phase::Missao;
                        enterP2Phase(rml_part2::Phase::Intersticial, now, 6.0);
                    } else {
                        startRoundIntro("Equipe recusada · novo líder", now);
                    }
                }
                break;

            case rml_part2::Phase::Missao:
                if (botActAt > 0.0 && now >= botActAt && gameState && rng) {
                    botActAt = 0.0;
                    if (p2.simultaneous) {
                        int plannedSabs = 0;
                        for (int t = 0; t < int(p2.missionTeam.size()); t++) {
                            int sid = p2.missionTeam[t];
                            if (!p2.missionDone[t] && gameState->players[sid].isBot) {
                                bool suc = game::botMissionCard(*gameState, sid, *rng, plannedSabs);
                                if (!suc) plannedSabs++;
                                submitMissionForQueuePos(t, !suc, now);
                                if (p2.phase != rml_part2::Phase::Missao) break;
                            }
                        }
                    } else if (p2.missionQueueIdx < int(p2.missionTeam.size())) {
                        int sid = p2.missionTeam[p2.missionQueueIdx];
                        if (gameState->players[sid].isBot) {
                            bool suc = game::botMissionCard(*gameState, sid, *rng);
                            submitMissionForQueuePos(p2.missionQueueIdx, !suc, now);
                        }
                    }
                }
                if (p2.phase == rml_part2::Phase::Missao) {
                    if (p2.simultaneous) {
                        for (int t = 0; t < int(p2.missionTeam.size()); t++) {
                            int sid = p2.missionTeam[t];
                            if (!p2.missionDone[t] && !gameState->players[sid].isBot && sid < 8) {
                                if (in.slotApprove[sid]) submitMissionForQueuePos(t, false, now);
                                else if (in.slotReject[sid]) submitMissionForQueuePos(t, true, now);
                                if (p2.phase != rml_part2::Phase::Missao) break;
                            }
                        }
                        if (p2.phase == rml_part2::Phase::Missao && (clk == "vote-left" || clk == "vote-right")) {
                            for (int t = 0; t < int(p2.missionTeam.size()); t++) {
                                if (!p2.missionDone[t] && !gameState->players[p2.missionTeam[t]].isBot) {
                                    submitMissionForQueuePos(t, clk == "vote-right", now);
                                    break;
                                }
                            }
                        }
                    } else if (p2.missionQueueIdx < int(p2.missionTeam.size())) {
                        int sid = p2.missionTeam[p2.missionQueueIdx];
                        if (!gameState->players[sid].isBot) {
                            if (in.posLeft || clk == "vote-left") submitMissionForQueuePos(p2.missionQueueIdx, false, now);
                            else if (in.posRight || clk == "vote-right") submitMissionForQueuePos(p2.missionQueueIdx, true, now);
                        }
                    }
                }
                break;

            case rml_part2::Phase::Revelacao: {
                double el = now - phaseStartAt;
                p2.revealElapsed = el;
                int nc = int(p2.revealCards.size());
                if (el < 4.2) {
                    p2.revealShuffling = true;
                    p2.revealFlippedCount = 0;
                } else {
                    p2.revealShuffling = false;
                    int flipped = std::min(nc, int((el - 4.2) / 0.8) + 1);
                    if (flipped > p2.revealFlippedCount) {
                        p2.revealFlippedCount = flipped;
                        if (cb.playClick) cb.playClick();
                    }
                }
                double endAt = 4.2 + double(nc) * 0.8 + 6.0;
                if (in.posRight || clk == "advance" || el >= endAt) {
                    finishRevealAndAdvance(now);
                }
                break;
            }

            case rml_part2::Phase::TiroFinal:
                if (botActAt > 0.0 && now >= botActAt && gameState && rng) {
                    botActAt = 0.0;
                    int aid = gameState->assassinId;
                    if (aid >= 0 && aid < n && gameState->players[aid].isBot) {
                        int tgt = game::botAssassinationTarget(*gameState, aid, *rng);
                        if (tgt >= 0 && game::assassinate(*gameState, tgt)) {
                            if (cb.deleteMatch) cb.deleteMatch();
                            syncP2FromGameState();
                            p2.resWonGame = (gameState->winner == game::Faction::Resistance);
                            p2.fimFocus = 0;
                            if (p2.resWonGame) { if (cb.playWin) cb.playWin(); }
                            else               { if (cb.playLose) cb.playLose(); }
                            enterP2Phase(rml_part2::Phase::Fim, now, 0.0);
                            break;
                        }
                    }
                }
                if (in.right) { p2.cursor = (p2.cursor + 1) % n; if (cb.playClick) cb.playClick(); }
                if (in.left)  { p2.cursor = (p2.cursor + n - 1) % n; if (cb.playClick) cb.playClick(); }
                if (in.down && n > 6) { p2.cursor = std::min(n - 1, p2.cursor + gridCols); if (cb.playClick) cb.playClick(); }
                if (in.up   && n > 6) { p2.cursor = std::max(0, p2.cursor - gridCols); if (cb.playClick) cb.playClick(); }
                if (clk.rfind("card-", 0) == 0) p2.cursor = std::max(0, std::min(n - 1, std::atoi(clk.c_str() + 5)));
                if (in.posRight || clk.rfind("card-", 0) == 0) {
                    if (gameState) {
                        if (game::assassinate(*gameState, p2.cursor)) {
                            if (cb.deleteMatch) cb.deleteMatch();
                            syncP2FromGameState();
                            p2.resWonGame = (gameState->winner == game::Faction::Resistance);
                            p2.fimFocus = 0;
                            if (p2.resWonGame) { if (cb.playWin) cb.playWin(); }
                            else               { if (cb.playLose) cb.playLose(); }
                            enterP2Phase(rml_part2::Phase::Fim, now, 0.0);
                        } else {
                            if (cb.playBack) cb.playBack();
                            showToast("Escolha alguém da Resistência!", now, 2.2);
                        }
                    }
                }
                break;

            case rml_part2::Phase::Fim:
                if (in.left || in.right) { p2.fimFocus = 1 - p2.fimFocus; if (cb.playClick) cb.playClick(); }
                if (clk == "fim-again" || ((in.posRight || in.plus) && p2.fimFocus == 0)) {
                    if (cb.playConfirm) cb.playConfirm();
                    initSeatsForCount(p2.playerCount);
                    enterP2Phase(rml_part2::Phase::Quem, now, 0.0);
                } else if (clk == "fim-home" || ((in.posRight || in.plus) && p2.fimFocus == 1) || in.posDown) {
                    if (cb.playBack) cb.playBack();
                    refreshSaveInfo();
                    setLayer(Layer::Home);
                    return;
                }
                break;

            case rml_part2::Phase::Pausa:
                if (in.up || in.down) { p2.pauseFocus = 1 - p2.pauseFocus; if (cb.playClick) cb.playClick(); }
                if (in.posDown || in.plus || in.minus || clk == "pause-resume" || (in.posRight && p2.pauseFocus == 0)) {
                    if (cb.playConfirm) cb.playConfirm();
                    enterP2Phase(pausePrevPhase, now, 0.0);
                } else if (clk == "pause-home" || (in.posRight && p2.pauseFocus == 1)) {
                    if (cb.saveMatch) cb.saveMatch();
                    refreshSaveInfo();
                    if (cb.playBack) cb.playBack();
                    setLayer(Layer::Home);
                    return;
                }
                break;
        }

        if (layer == Layer::Part2) part2.sync(p2);
    }
};

} // namespace rml_app
