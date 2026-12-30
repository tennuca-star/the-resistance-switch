// test_core.cpp — testes host do game_core.h (sem Switch/SDL).
// Compilar: g++ -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra
//   -I native/src native/tests/test_core.cpp -o /tmp/test_core && /tmp/test_core
// Retorna 0 se tudo passar, != 0 se alguma verificação falhar.

#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "game_core.h"
#include "ui_scale.h"

using namespace game;

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                     \
  do {                                                                  \
    ++g_checks;                                                         \
    if (!(cond)) {                                                      \
      ++g_failures;                                                     \
      std::printf("FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond);      \
    }                                                                   \
  } while (0)

static int countRole(const std::vector<Role>& deck, Role role) {
  int n = 0;
  for (Role r : deck) {
    if (r == role) ++n;
  }
  return n;
}

static int countRole(const std::vector<Player>& players, Role role) {
  int n = 0;
  for (const Player& p : players) {
    if (p.role == role) ++n;
  }
  return n;
}

static bool contains(const std::vector<int>& list, int id) {
  for (int v : list) {
    if (v == id) return true;
  }
  return false;
}

static GameState makeState(int n, Mode mode, RoleOptions opts, unsigned seed,
                           bool allBots = true) {
  GameState state;
  state.mode = mode;
  state.roleOptions = opts;
  state.players = defaultPlayers(n, allBots);
  std::mt19937 rng(seed);
  CHECK(startMatch(state, rng));
  return state;
}

// Fixa papéis conhecidos p/ cenários roteirizados.
static void setRoles(GameState& state, const std::vector<Role>& roles) {
  CHECK(roles.size() == state.players.size());
  for (size_t i = 0; i < roles.size() && i < state.players.size(); ++i) {
    state.players[i].role = roles[i];
    state.players[i].faction = factionOf(roles[i]);
  }
}

// Propõe `team`, todos aprovam, envia cartas (sabotageIds sabotam) e fecha
// a revelação. Pressupõe fase TeamProposal.
static void runApprovedMission(GameState& state, const std::vector<int>& team,
                               const std::vector<int>& sabotageIds,
                               std::mt19937& rng) {
  CHECK(state.phase == Phase::TeamProposal);
  for (int id : team) CHECK(toggleTeamMember(state, id));
  CHECK(confirmTeam(state));
  for (const Player& p : state.players) CHECK(castVote(state, p.id, true));
  CHECK(resolveVote(state));
  CHECK(state.voteBannerActive);
  CHECK(finishVoteBanner(state));
  CHECK(state.phase == Phase::MissionExecution);
  for (int id : team) {
    CHECK(submitMissionCard(state, id, !contains(sabotageIds, id)));
  }
  CHECK(allMissionCardsIn(state));
  CHECK(resolveMission(state, rng));
  CHECK(state.phase == Phase::MissionReveal);
  CHECK(finishMissionReveal(state));
}

// ------------------------------------------------------------- tabela
static void testMissionTable() {
  struct Expected {
    int n, resistance, spies, missions[5], fails[5];
  };
  const Expected expected[] = {
      {5, 3, 2, {2, 3, 2, 3, 3}, {1, 1, 1, 1, 1}},
      {6, 4, 2, {2, 3, 4, 3, 4}, {1, 1, 1, 1, 1}},
      {7, 4, 3, {2, 3, 3, 4, 4}, {1, 1, 1, 2, 1}},
      {8, 5, 3, {3, 4, 4, 5, 5}, {1, 1, 1, 2, 1}},
      {9, 6, 3, {3, 4, 4, 5, 5}, {1, 1, 1, 2, 1}},
      {10, 6, 4, {3, 4, 4, 5, 5}, {1, 1, 1, 2, 1}},
  };
  for (const Expected& e : expected) {
    MissionTableRow row;
    CHECK(missionTable(e.n, row));
    CHECK(row.resistance == e.resistance);
    CHECK(row.spies == e.spies);
    CHECK(row.resistance + row.spies == e.n);
    for (int i = 0; i < 5; ++i) {
      CHECK(row.missions[i] == e.missions[i]);
      CHECK(row.failsRequired[i] == e.fails[i]);
      MissionConfig cfg;
      CHECK(missionConfig(e.n, i, cfg));
      CHECK(cfg.teamSize == e.missions[i]);
      CHECK(cfg.failsRequired == e.fails[i]);
    }
  }
  MissionTableRow row;
  MissionConfig cfg;
  CHECK(!missionTable(4, row));
  CHECK(!missionTable(11, row));
  CHECK(!missionConfig(5, 5, cfg));
  CHECK(!missionConfig(5, -1, cfg));
  CHECK(!missionConfig(4, 0, cfg));
}

// ------------------------------------------------- decks e reconcile
static void testDecksAndReconcile() {
  std::vector<Role> deck;

  // Clássico: só Resistência/Espião, nas contagens da tabela.
  for (int n = 5; n <= 10; ++n) {
    MissionTableRow row;
    CHECK(missionTable(n, row));
    CHECK(buildRoleDeck(n, Mode::Classic, RoleOptions(), deck));
    CHECK(static_cast<int>(deck.size()) == n);
    CHECK(countRole(deck, Role::Resistance) == row.resistance);
    CHECK(countRole(deck, Role::Spy) == row.spies);
  }
  CHECK(!buildRoleDeck(4, Mode::Classic, RoleOptions(), deck));
  CHECK(!buildRoleDeck(11, Mode::Complete, RoleOptions(), deck));

  // Completo padrão (Guarda-Costas + Falso Comandante).
  CHECK(buildRoleDeck(8, Mode::Complete, RoleOptions(), deck));
  CHECK(countRole(deck, Role::Commander) == 1);
  CHECK(countRole(deck, Role::Bodyguard) == 1);
  CHECK(countRole(deck, Role::Resistance) == 3);
  CHECK(countRole(deck, Role::Assassin) == 1);
  CHECK(countRole(deck, Role::FalseCommander) == 1);
  CHECK(countRole(deck, Role::Spy) == 1);

  // Completo 10 com tudo ligado: 4 espiões especiais, nenhum comum.
  RoleOptions all;
  all.bodyguard = all.falseCommander = all.deepCover = all.blindSpy = true;
  CHECK(buildRoleDeck(10, Mode::Complete, all, deck));
  CHECK(countRole(deck, Role::Commander) == 1);
  CHECK(countRole(deck, Role::Bodyguard) == 1);
  CHECK(countRole(deck, Role::Resistance) == 4);
  CHECK(countRole(deck, Role::Assassin) == 1);
  CHECK(countRole(deck, Role::FalseCommander) == 1);
  CHECK(countRole(deck, Role::DeepCover) == 1);
  CHECK(countRole(deck, Role::BlindSpy) == 1);
  CHECK(countRole(deck, Role::Spy) == 0);

  // 5 jogadores com tudo: só cabe 1 espião extra (Falso, pela prioridade).
  ReconcileResult rec = reconcileRoleOptions(5, Mode::Complete, all);
  CHECK(rec.options.bodyguard);
  CHECK(rec.options.falseCommander);
  CHECK(!rec.options.deepCover);
  CHECK(!rec.options.blindSpy);
  CHECK(rec.warnings.size() == 2);
  CHECK(buildRoleDeck(5, Mode::Complete, all, deck));
  CHECK(countRole(deck, Role::Commander) == 1);
  CHECK(countRole(deck, Role::Bodyguard) == 1);
  CHECK(countRole(deck, Role::Resistance) == 1);
  CHECK(countRole(deck, Role::Assassin) == 1);
  CHECK(countRole(deck, Role::FalseCommander) == 1);

  // Preferido recém-ligado vence o corte (6 jogadores: 1 espião extra).
  rec = reconcileRoleOptions(6, Mode::Complete, all, RoleOptionKey::BlindSpy);
  CHECK(rec.options.blindSpy);
  CHECK(!rec.options.falseCommander);
  CHECK(!rec.options.deepCover);
  rec = reconcileRoleOptions(6, Mode::Complete, all, RoleOptionKey::DeepCover);
  CHECK(rec.options.deepCover);
  CHECK(!rec.options.falseCommander);
  CHECK(!rec.options.blindSpy);
  rec = reconcileRoleOptions(6, Mode::Complete, all);
  CHECK(rec.options.falseCommander);
  CHECK(!rec.options.deepCover);
  CHECK(!rec.options.blindSpy);

  // Regra de equilíbrio em 5: Guarda-Costas sem Falso/Infiltrado força Falso
  // (e desliga o Cego, que ocuparia a vaga).
  RoleOptions opts;
  opts.bodyguard = true;
  opts.falseCommander = false;
  opts.deepCover = false;
  opts.blindSpy = true;
  rec = reconcileRoleOptions(5, Mode::Complete, opts);
  CHECK(rec.options.falseCommander);
  CHECK(!rec.options.blindSpy);
  CHECK(!rec.warnings.empty());
  // Sem Guarda-Costas, nada é forçado.
  opts.bodyguard = false;
  opts.blindSpy = true;
  rec = reconcileRoleOptions(5, Mode::Complete, opts);
  CHECK(!rec.options.falseCommander);
  CHECK(rec.options.blindSpy);
  // Com Infiltrado, Guarda-Costas em 5 não força o Falso.
  opts.bodyguard = true;
  opts.deepCover = true;
  opts.blindSpy = false;
  rec = reconcileRoleOptions(5, Mode::Complete, opts);
  CHECK(rec.options.deepCover);
  CHECK(!rec.options.falseCommander);

  // Clássico: reconcile não mexe nas opções.
  rec = reconcileRoleOptions(5, Mode::Classic, all);
  CHECK(rec.options == all);
  CHECK(rec.warnings.empty());

  // assignRoles: contagens, facção coerente, flags resetadas.
  std::vector<Player> players = defaultPlayers(9, false);
  for (Player& p : players) {
    p.hasSeenRole = true;
    p.lastVote = 1;
  }
  std::mt19937 rng(42);
  CHECK(assignRoles(players, Mode::Complete, all, rng));
  CHECK(countRole(players, Role::Commander) == 1);
  CHECK(countRole(players, Role::Assassin) == 1);
  for (const Player& p : players) {
    CHECK(p.faction == factionOf(p.role));
    CHECK(!p.hasSeenRole);
    CHECK(p.lastVote == -1);
  }
  std::vector<Player> tooFew = defaultPlayers(4, true);
  CHECK(!assignRoles(tooFew, Mode::Classic, RoleOptions(), rng));
}

// ----------------------------------------------------- conhecimento
static void testKnowledge() {
  // 10 jogadores com todos os papéis especiais, ids fixos.
  std::vector<Player> players = defaultPlayers(10, false);
  const Role roles[10] = {Role::Commander, Role::Bodyguard, Role::Resistance,
                          Role::Resistance, Role::Assassin,
                          Role::FalseCommander, Role::DeepCover,
                          Role::BlindSpy, Role::Resistance, Role::Resistance};
  for (int i = 0; i < 10; ++i) {
    players[static_cast<size_t>(i)].role = roles[i];
    players[static_cast<size_t>(i)].faction = factionOf(roles[i]);
  }
  auto knownIds = [](const Knowledge& k) {
    std::vector<int> ids;
    for (const KnownPlayer& known : k.known) ids.push_back(known.id);
    return ids;
  };

  // Comandante vê Assassino/Falso/Cego, mas NÃO o Infiltrado.
  Knowledge k = knowledgeFor(players[0], players);
  CHECK(contains(knownIds(k), 4));
  CHECK(contains(knownIds(k), 5));
  CHECK(contains(knownIds(k), 7));
  CHECK(!contains(knownIds(k), 6));
  CHECK(k.known.size() == 3);
  CHECK(!k.headline.empty() && !k.note.empty());

  // Guarda-Costas vê Comandante + Falso (2 candidatos).
  k = knowledgeFor(players[1], players);
  CHECK(k.known.size() == 2);
  CHECK(contains(knownIds(k), 0));
  CHECK(contains(knownIds(k), 5));

  // Resistência comum não sabe de ninguém.
  k = knowledgeFor(players[2], players);
  CHECK(k.known.empty());

  // Assassino/Infiltrado/Falso conhecem os aliados, exceto o Cego.
  for (int id : {4, 5, 6}) {
    k = knowledgeFor(players[static_cast<size_t>(id)], players);
    CHECK(k.known.size() == 2);
    CHECK(!contains(knownIds(k), 7));   // Cego invisível p/ aliados
    CHECK(!contains(knownIds(k), id));  // não lista a si mesmo
  }

  // Cego não conhece ninguém.
  k = knowledgeFor(players[7], players);
  CHECK(k.known.empty());

  // Sem Falso Comandante, Guarda-Costas tem 1 candidato confirmado.
  players[5].role = Role::Spy;
  players[5].faction = Faction::Spy;
  k = knowledgeFor(players[1], players);
  CHECK(k.known.size() == 1);
  CHECK(k.known[0].id == 0);

  // Clássico: espião conhece o(s) outro(s) espião(ões).
  std::vector<Player> classic = defaultPlayers(5, false);
  const Role classicRoles[5] = {Role::Resistance, Role::Resistance,
                                Role::Resistance, Role::Spy, Role::Spy};
  for (int i = 0; i < 5; ++i) {
    classic[static_cast<size_t>(i)].role = classicRoles[i];
    classic[static_cast<size_t>(i)].faction = factionOf(classicRoles[i]);
  }
  k = knowledgeFor(classic[3], classic);
  CHECK(k.known.size() == 1 && k.known[0].id == 4);
  k = knowledgeFor(classic[0], classic);
  CHECK(k.known.empty());
}

// ------------------------------------------- elenco / narração / meta
static void testRosterAndNarration() {
  CHECK(kFamilyRosterSize == 18);
  CHECK(std::string(kFamilyRoster[0]) == "Thiago");
  CHECK(std::string(kFamilyRoster[17]) == "Luan");
  std::vector<Player> players = defaultPlayers(8, false);
  CHECK(players.size() == 8);
  CHECK(players[0].name == "Thiago");
  CHECK(players[7].name == "Mateus");
  for (int i = 0; i < 8; ++i) {
    CHECK(players[static_cast<size_t>(i)].id == i);
    CHECK(players[static_cast<size_t>(i)].familyId == i);
    CHECK(!players[static_cast<size_t>(i)].isBot);
  }

  CHECK(roleMeta(Role::Commander).faction == Faction::Resistance);
  CHECK(roleMeta(Role::BlindSpy).faction == Faction::Spy);
  CHECK(std::string(roleMeta(Role::Assassin).spriteKey) ==
        "assassin_crosshair");

  // Clássico: fecha olhos, espiões, todos acordam.
  std::vector<NarrationStep> steps =
      nightNarrationSteps(Mode::Classic, RoleOptions());
  CHECK(steps.size() == 3);
  // Completo padrão: + comandante + guarda-costas.
  steps = nightNarrationSteps(Mode::Complete, RoleOptions());
  CHECK(steps.size() == 5);
  RoleOptions noBodyguard;
  noBodyguard.bodyguard = false;
  steps = nightNarrationSteps(Mode::Complete, noBodyguard);
  CHECK(steps.size() == 4);
  RoleOptions blind;
  blind.blindSpy = true;
  steps = nightNarrationSteps(Mode::Complete, blind);
  CHECK(steps[1].title.find("CEGO") != std::string::npos);
}

// ------------------------------------------------- fluxo roteirizado
static void testFiveRejections() {
  GameState state = makeState(5, Mode::Classic, RoleOptions(), 7);
  CHECK(state.phase == Phase::TeamProposal);  // todos bots: sem revelação
  int firstLeader = state.leaderIndex;
  for (int round = 0; round < 5; ++round) {
    MissionConfig cfg;
    CHECK(currentMissionConfig(state, cfg));
    for (int i = 0; i < cfg.teamSize; ++i) CHECK(toggleTeamMember(state, i));
    CHECK(confirmTeam(state));
    for (const Player& p : state.players) CHECK(castVote(state, p.id, false));
    CHECK(allVotesCast(state));
    CHECK(resolveVote(state));
    CHECK(state.hasLastVoteResult && !state.lastVoteResult.approved);
    CHECK(state.consecutiveRejections == round + 1);
    if (round < 4) {
      CHECK(state.voteBannerActive);
      CHECK(finishVoteBanner(state));
      CHECK(state.phase == Phase::TeamProposal);
      CHECK(state.leaderIndex == (firstLeader + round + 1) % 5);
      CHECK(state.proposedTeam.empty());
    }
  }
  CHECK(state.phase == Phase::GameOver);
  CHECK(state.hasWinner && state.winner == Faction::Spy);
  CHECK(state.winReason == WinReason::FiveRejections);
  CHECK(state.history.size() == 5);
}

static void testTieVoteRejectsAndGuards() {
  GameState state = makeState(6, Mode::Classic, RoleOptions(), 11);
  // Equipe incompleta não confirma; toggle além do tamanho é recusado.
  CHECK(!confirmTeam(state));
  CHECK(toggleTeamMember(state, 0));
  CHECK(toggleTeamMember(state, 1));
  CHECK(!toggleTeamMember(state, 2));  // missão 1 com 6 = 2 vagas
  CHECK(toggleTeamMember(state, 1));   // desmarca
  CHECK(toggleTeamMember(state, 2));
  CHECK(confirmTeam(state));
  CHECK(state.phase == Phase::TeamVote);
  CHECK(!resolveVote(state));  // votos pendentes
  for (int i = 0; i < 6; ++i) CHECK(castVote(state, i, i < 3));  // 3x3
  CHECK(resolveVote(state));
  CHECK(!state.lastVoteResult.approved);  // empate rejeita
  CHECK(state.consecutiveRejections == 1);
  CHECK(finishVoteBanner(state));
  for (const Player& p : state.players) {
    CHECK(p.lastVote == (p.id < 3 ? 1 : 0));
  }
}

static void testMissionCardsGuards() {
  GameState state = makeState(5, Mode::Classic, RoleOptions(), 13);
  setRoles(state, {Role::Resistance, Role::Resistance, Role::Resistance,
                   Role::Spy, Role::Spy});
  state.phase = Phase::TeamProposal;
  state.proposedTeam.clear();
  std::mt19937 rng(1);
  CHECK(toggleTeamMember(state, 0));
  CHECK(toggleTeamMember(state, 3));
  CHECK(confirmTeam(state));
  for (const Player& p : state.players) CHECK(castVote(state, p.id, true));
  CHECK(resolveVote(state));
  CHECK(finishVoteBanner(state));
  CHECK(!submitMissionCard(state, 1, true));   // fora da equipe
  CHECK(!submitMissionCard(state, 0, false));  // Resistência não sabota
  CHECK(submitMissionCard(state, 0, true));
  CHECK(!submitMissionCard(state, 0, true));   // duplicada
  CHECK(!allMissionCardsIn(state));
  CHECK(!resolveMission(state, rng));
  CHECK(submitMissionCard(state, 3, false));   // espião sabota
  CHECK(resolveMission(state, rng));
  CHECK(state.missionRevealSabotages == 1);
  CHECK(state.missionRevealOutcome == Faction::Spy);
  CHECK(finishMissionReveal(state));
  CHECK(state.spyScore == 1 && state.resistanceScore == 0);
  CHECK(state.missionIndex == 1);
  CHECK(missionBadge(state, 0, 0) == 0);
  CHECK(missionBadge(state, 1, 0) == -1);
  CHECK(missionBadge(state, 0, 1) == -1);
  CHECK(state.history.size() == 1);
  CHECK(state.history[0].hasMissionOutcome);
  CHECK(state.history[0].sabotageCount == 1);
}

static void testMission4TwoFails() {
  // 7 jogadores, missão 4 (índice 3): equipe de 4, exige 2 sabotagens.
  for (int sabotages = 0; sabotages <= 2; ++sabotages) {
    GameState state = makeState(7, Mode::Classic, RoleOptions(), 17);
    setRoles(state, {Role::Resistance, Role::Resistance, Role::Resistance,
                     Role::Resistance, Role::Spy, Role::Spy, Role::Spy});
    state.phase = Phase::TeamProposal;
    state.proposedTeam.clear();
    state.missionIndex = 3;
    state.resistanceScore = 1;
    state.spyScore = 1;
    std::mt19937 rng(2);
    std::vector<int> saboteurs;
    if (sabotages >= 1) saboteurs.push_back(4);
    if (sabotages >= 2) saboteurs.push_back(5);
    runApprovedMission(state, {0, 1, 4, 5}, saboteurs, rng);
    if (sabotages < 2) {
      // 0 ou 1 sabotagem: missão tem sucesso mesmo com espião dentro.
      CHECK(state.missionResults[3].outcome == Faction::Resistance);
      CHECK(state.resistanceScore == 2);
      CHECK(state.phase == Phase::TeamProposal);
      CHECK(state.missionIndex == 4);
    } else {
      CHECK(state.missionResults[3].outcome == Faction::Spy);
      CHECK(state.spyScore == 2);
    }
  }
}

static void testWinPaths() {
  std::mt19937 rng(3);
  // Clássico: 3 sucessos = Resistência vence direto.
  {
    GameState state = makeState(5, Mode::Classic, RoleOptions(), 19);
    setRoles(state, {Role::Resistance, Role::Resistance, Role::Resistance,
                     Role::Spy, Role::Spy});
    state.phase = Phase::TeamProposal;
    state.proposedTeam.clear();
    runApprovedMission(state, {0, 1}, {}, rng);       // M1: 2
    runApprovedMission(state, {0, 1, 2}, {}, rng);    // M2: 3
    runApprovedMission(state, {0, 1}, {}, rng);       // M3: 2
    CHECK(state.phase == Phase::GameOver);
    CHECK(state.hasWinner && state.winner == Faction::Resistance);
    CHECK(state.winReason == WinReason::ThreeSuccessfulMissions);
  }
  // 3 sabotagens = espiões vencem.
  {
    GameState state = makeState(5, Mode::Classic, RoleOptions(), 23);
    setRoles(state, {Role::Resistance, Role::Resistance, Role::Resistance,
                     Role::Spy, Role::Spy});
    state.phase = Phase::TeamProposal;
    state.proposedTeam.clear();
    runApprovedMission(state, {0, 3}, {3}, rng);
    runApprovedMission(state, {0, 1, 3}, {3}, rng);
    runApprovedMission(state, {0, 3}, {3}, rng);
    CHECK(state.phase == Phase::GameOver);
    CHECK(state.hasWinner && state.winner == Faction::Spy);
    CHECK(state.winReason == WinReason::ThreeSabotagedMissions);
  }
  // Completo: 3 sucessos abrem o assassinato; acertar o Comandante vira.
  {
    GameState state = makeState(5, Mode::Complete, RoleOptions(), 29);
    setRoles(state, {Role::Commander, Role::Bodyguard, Role::Resistance,
                     Role::Assassin, Role::FalseCommander});
    state.phase = Phase::TeamProposal;
    state.proposedTeam.clear();
    runApprovedMission(state, {0, 1}, {}, rng);
    runApprovedMission(state, {0, 1, 2}, {}, rng);
    runApprovedMission(state, {0, 1}, {}, rng);
    CHECK(state.phase == Phase::Assassination);
    CHECK(state.assassinId == 3);
    CHECK(!state.hasWinner);
    CHECK(!assassinate(state, 4));   // alvo espião é inválido
    CHECK(!assassinate(state, 99));  // alvo inexistente
    CHECK(assassinate(state, 0));    // Comandante!
    CHECK(state.phase == Phase::GameOver);
    CHECK(state.winner == Faction::Spy);
    CHECK(state.winReason == WinReason::CommanderAssassinated);
    CHECK(state.assassinationHitCommander == 1);
  }
  // Completo: errar o tiro mantém a vitória da Resistência.
  {
    GameState state = makeState(5, Mode::Complete, RoleOptions(), 31);
    setRoles(state, {Role::Commander, Role::Bodyguard, Role::Resistance,
                     Role::Assassin, Role::FalseCommander});
    state.phase = Phase::TeamProposal;
    state.proposedTeam.clear();
    runApprovedMission(state, {0, 1}, {}, rng);
    runApprovedMission(state, {0, 1, 2}, {}, rng);
    runApprovedMission(state, {0, 1}, {}, rng);
    CHECK(state.phase == Phase::Assassination);
    CHECK(assassinate(state, 1));  // Guarda-Costas, não o Comandante
    CHECK(state.winner == Faction::Resistance);
    CHECK(state.winReason == WinReason::AssassinationMissed);
    CHECK(state.assassinationHitCommander == 0);
  }
}

static void testRevealFlow() {
  // Mistura humano/bot: só humanos entram na fila de revelação.
  GameState state;
  state.mode = Mode::Complete;
  state.players = makePlayers({0, 1, 2, 3, 4, 5},
                              {false, true, false, true, true, true});
  std::mt19937 rng(37);
  CHECK(startMatch(state, rng));
  CHECK(state.phase == Phase::RoleReveal);
  CHECK(state.revealQueue.size() == 2);
  CHECK(currentRevealPlayerId(state) == 0);
  CHECK(state.players[1].hasSeenRole);   // bot já viu
  CHECK(!state.players[0].hasSeenRole);
  CHECK(confirmRevealSeen(state));
  CHECK(state.players[0].hasSeenRole);
  CHECK(currentRevealPlayerId(state) == 2);
  CHECK(confirmRevealSeen(state));
  CHECK(state.phase == Phase::TeamProposal);
  CHECK(currentRevealPlayerId(state) == -1);
  CHECK(!confirmRevealSeen(state));

  // Contagem inválida não inicia.
  GameState bad;
  bad.players = defaultPlayers(4, true);
  CHECK(!startMatch(bad, rng));
}

// ------------------------------------------------------------ bots
static void testBotBehaviors() {
  std::mt19937 rng(41);

  // Comandante propõe equipe sem espiões conhecidos (quando cabe).
  {
    GameState state = makeState(8, Mode::Complete, RoleOptions(), 43);
    setRoles(state, {Role::Commander, Role::Bodyguard, Role::Resistance,
                     Role::Resistance, Role::Resistance, Role::Assassin,
                     Role::FalseCommander, Role::Spy});
    state.phase = Phase::TeamProposal;
    state.missionIndex = 1;  // equipe de 4; há 5 da Resistência
    std::vector<int> team = botProposeTeam(state, 0, rng);
    CHECK(team.size() == 4);
    CHECK(contains(team, 0));
    for (int id : team) {
      CHECK(state.players[static_cast<size_t>(id)].faction ==
            Faction::Resistance);
    }
    // Suspeita do Comandante nos espiões conhecidos é máxima.
    std::vector<double> scores = botSuspicionScores(state, 0);
    CHECK(scores[5] >= 0.98 && scores[6] >= 0.98 && scores[7] >= 0.98);
    CHECK(scores[0] == 0.0);
  }

  // Líder espião na missão 4 (7+) leva aliado conhecido na maioria das
  // vezes (90% no código + chance no sorteio dos demais).
  {
    GameState state = makeState(7, Mode::Classic, RoleOptions(), 47);
    setRoles(state, {Role::Resistance, Role::Resistance, Role::Resistance,
                     Role::Resistance, Role::Spy, Role::Spy, Role::Spy});
    state.phase = Phase::TeamProposal;
    state.missionIndex = 3;
    int withAlly = 0;
    const int trials = 400;
    for (int i = 0; i < trials; ++i) {
      std::vector<int> team = botProposeTeam(state, 4, rng);
      CHECK(team.size() == 4);
      CHECK(contains(team, 4));
      if (contains(team, 5) || contains(team, 6)) ++withAlly;
    }
    CHECK(withAlly > trials * 3 / 4);
  }

  // Última chance (4 rejeições): espião rejeita, Resistência aprova.
  {
    GameState state = makeState(5, Mode::Classic, RoleOptions(), 53);
    setRoles(state, {Role::Resistance, Role::Resistance, Role::Resistance,
                     Role::Spy, Role::Spy});
    state.consecutiveRejections = 4;
    state.proposedTeam = {0, 1};
    CHECK(!botVote(state, 3, rng));
    CHECK(botVote(state, 0, rng));
    // Espião aprova equipe com espião conhecido (missão comum).
    state.consecutiveRejections = 0;
    state.missionIndex = 1;
    state.proposedTeam = {0, 3, 4};
    CHECK(botVote(state, 3, rng));
  }

  // Carta de missão: Resistência sempre sucesso; espião sabota fora da M1,
  // mas joga sucesso se a sabotagem necessária já está coberta.
  {
    GameState state = makeState(7, Mode::Classic, RoleOptions(), 59);
    setRoles(state, {Role::Resistance, Role::Resistance, Role::Resistance,
                     Role::Resistance, Role::Spy, Role::Spy, Role::Spy});
    state.missionIndex = 1;
    CHECK(botMissionCard(state, 0, rng));
    CHECK(!botMissionCard(state, 4, rng));
    CHECK(botMissionCard(state, 4, rng, 1));  // já planejada 1 = failsRequired
    // Missão 4 (2 falhas): 1 cobertura não basta, 2 bastam.
    state.missionIndex = 3;
    CHECK(!botMissionCard(state, 4, rng, 1));
    CHECK(botMissionCard(state, 4, rng, 2));
    // Carta já submetida por humano espião também cobre.
    state.missionIndex = 1;
    state.missionQueue = {0, 3, 4};
    state.missionCards = {1, 1, 0};
    CHECK(botMissionCard(state, 4, rng, 0));
    // Furtividade na M1: ~50% de sucesso.
    state.missionIndex = 0;
    state.missionQueue.clear();
    state.missionCards.clear();
    state.resistanceScore = 0;
    int successes = 0;
    const int trials = 1000;
    for (int i = 0; i < trials; ++i) {
      if (botMissionCard(state, 4, rng)) ++successes;
    }
    CHECK(successes > trials * 35 / 100);
    CHECK(successes < trials * 65 / 100);
  }

  // Assassino mira em quem rejeitou equipes com espiões conhecidos.
  {
    GameState state = makeState(5, Mode::Complete, RoleOptions(), 61);
    setRoles(state, {Role::Commander, Role::Bodyguard, Role::Resistance,
                     Role::Assassin, Role::FalseCommander});
    HistoryEntry entry;
    entry.missionNumber = 1;
    entry.leaderId = 3;
    entry.teamIds = {3, 1};            // tinha o Assassino
    entry.approverIds = {1, 2, 3, 4};
    entry.rejecterIds = {0};           // só o Comandante rejeitou
    entry.approved = true;
    state.history.push_back(entry);
    entry.missionNumber = 2;
    entry.teamIds = {4, 1, 2};         // tinha o Falso Comandante
    entry.approverIds = {1, 2, 3, 4};
    entry.rejecterIds = {0};
    state.history.push_back(entry);
    CHECK(botAssassinationTarget(state, 3, rng) == 0);
  }
}

// -------------------------------------------------------- save/load
static void testSerializeRoundTrip() {
  std::mt19937 rng(67);
  GameState state;
  state.mode = Mode::Complete;
  RoleOptions opts;
  opts.deepCover = true;
  state.roleOptions = opts;
  state.players = makePlayers({0, 1, 2, 3, 4, 5, 6, 7},
                              {false, true, true, true, true, true, true, true});
  CHECK(startMatch(state, rng));
  CHECK(confirmRevealSeen(state));  // humano viu o papel
  // Joga uma missão aprovada p/ ter histórico/resultado no save.
  MissionConfig cfg;
  CHECK(currentMissionConfig(state, cfg));
  std::vector<int> team;
  for (int i = 0; i < cfg.teamSize; ++i) team.push_back(i);
  runApprovedMission(state, team, {}, rng);
  // E deixa uma proposta parcial na missão seguinte.
  CHECK(toggleTeamMember(state, state.leaderIndex));

  std::string text = serialize(state);
  GameState restored;
  CHECK(deserialize(text, restored));
  CHECK(restored.phase == state.phase);
  CHECK(restored.mode == state.mode);
  CHECK(restored.roleOptions == state.roleOptions);
  CHECK(restored.players.size() == state.players.size());
  for (size_t i = 0; i < state.players.size(); ++i) {
    CHECK(restored.players[i].name == state.players[i].name);
    CHECK(restored.players[i].familyId == state.players[i].familyId);
    CHECK(restored.players[i].role == state.players[i].role);
    CHECK(restored.players[i].faction == state.players[i].faction);
    CHECK(restored.players[i].isBot == state.players[i].isBot);
    CHECK(restored.players[i].hasSeenRole == state.players[i].hasSeenRole);
    CHECK(restored.players[i].lastVote == state.players[i].lastVote);
  }
  CHECK(restored.leaderIndex == state.leaderIndex);
  CHECK(restored.missionIndex == state.missionIndex);
  CHECK(restored.resistanceScore == state.resistanceScore);
  CHECK(restored.spyScore == state.spyScore);
  CHECK(restored.proposedTeam == state.proposedTeam);
  CHECK(restored.history.size() == state.history.size());
  CHECK(restored.missionResults[0].completed);
  CHECK(restored.missionResults[0].teamIds ==
        state.missionResults[0].teamIds);
  // Round-trip estável.
  CHECK(serialize(restored) == text);

  // Saves inválidos são rejeitados sem tocar o destino.
  GameState sentinel = makeState(5, Mode::Classic, RoleOptions(), 71);
  GameState out = sentinel;
  CHECK(!deserialize("", out));
  CHECK(!deserialize("lixo", out));
  CHECK(!deserialize("TR1\nphase=99\n", out));
  CHECK(out.players.size() == sentinel.players.size());
  CHECK(out.leaderIndex == sentinel.leaderIndex);

  std::string tampered = text;
  size_t pos = tampered.find("rscore=");
  CHECK(pos != std::string::npos);
  tampered[pos + 7] = tampered[pos + 7] == '0' ? '1' : '0';
  CHECK(!deserialize(tampered, out));  // placar não bate com resultados

  tampered = text.substr(0, text.size() / 2);
  CHECK(!deserialize(tampered, out));  // truncado

  // Trocar o papel de um jogador quebra o deck esperado.
  tampered = text;
  pos = tampered.find("\np0=");
  CHECK(pos != std::string::npos);
  size_t comma = tampered.find(',', pos);
  CHECK(comma != std::string::npos);
  tampered[comma + 1] = tampered[comma + 1] == '0' ? '1' : '0';
  CHECK(!deserialize(tampered, out));
}

// ------------------------------------------------- validacao do save
static bool saveAccepts(const GameState& state) {
  GameState restored;
  return deserialize(serialize(state), restored);
}
template <typename Mutate>
static bool saveRejects(GameState state, Mutate mutate) {
  mutate(state);
  GameState restored;
  return !deserialize(serialize(state), restored);
}

static void testSaveValidation() {
  std::mt19937 rng(97);
  // Revelacao de papel (1 humano + bots).
  {
    GameState state;
    state.mode = Mode::Complete;
    state.players = makePlayers({0, 1, 2, 3, 4},
                                {false, true, true, true, true});
    CHECK(startMatch(state, rng));
    CHECK(state.phase == Phase::RoleReveal);
    CHECK(saveAccepts(state));
    CHECK(saveRejects(state, [](GameState& s) { s.revealCursor = 5; }));
    CHECK(saveRejects(state, [](GameState& s) { s.revealQueue.push_back(0); }));
    CHECK(saveRejects(state, [](GameState& s) { s.revealQueue = {1}; }));
    CHECK(saveRejects(state,
                      [](GameState& s) { s.players[0].hasSeenRole = true; }));
    CHECK(saveRejects(state, [](GameState& s) { s.voteBannerActive = true; }));
    CHECK(saveRejects(state, [](GameState& s) { s.players[1].familyId = 0; }));
    CHECK(saveRejects(state,
                      [](GameState& s) { s.players[0].name = "A\nB"; }));
    CHECK(saveRejects(state, [](GameState& s) { s.phase = Phase::Setup; }));
  }
  // Proposta -> votacao -> banner -> execucao -> revelacao da missao.
  {
    GameState state = makeState(5, Mode::Classic, RoleOptions(), 101);
    setRoles(state, {Role::Resistance, Role::Resistance, Role::Resistance,
                     Role::Spy, Role::Spy});
    CHECK(saveAccepts(state));  // TeamProposal
    CHECK(toggleTeamMember(state, 0));
    CHECK(toggleTeamMember(state, 3));
    CHECK(confirmTeam(state));
    CHECK(castVote(state, 0, true));
    CHECK(saveAccepts(state));  // votando
    CHECK(saveRejects(state, [](GameState& s) { s.votes.pop_back(); }));
    CHECK(saveRejects(state,
                      [](GameState& s) { s.hasLastVoteResult = true; }));
    for (int i = 1; i < 5; ++i) CHECK(castVote(state, i, i < 3));
    CHECK(resolveVote(state));  // 3 aprovam, 2 rejeitam
    CHECK(state.voteBannerActive);
    CHECK(saveAccepts(state));  // banner
    CHECK(saveRejects(state, [](GameState& s) {
      s.lastVoteResult.rejecterIds.push_back(s.lastVoteResult.approverIds[0]);
    }));
    CHECK(saveRejects(state, [](GameState& s) { s.votes[0] = 0; }));
    CHECK(saveRejects(state,
                      [](GameState& s) { s.hasLastVoteResult = false; }));
    CHECK(finishVoteBanner(state));
    CHECK(state.phase == Phase::MissionExecution);
    CHECK(submitMissionCard(state, 0, true));
    CHECK(saveAccepts(state));  // execucao parcial
    CHECK(saveRejects(state, [](GameState& s) { s.missionQueue = {3, 0}; }));
    CHECK(saveRejects(state, [](GameState& s) { s.missionQueue = {0, 1}; }));
    CHECK(saveRejects(state, [](GameState& s) { s.missionCards.pop_back(); }));
    CHECK(submitMissionCard(state, 3, false));
    CHECK(resolveMission(state, rng));
    CHECK(state.phase == Phase::MissionReveal);
    CHECK(saveAccepts(state));
    CHECK(saveRejects(state,
                      [](GameState& s) { s.missionRevealSabotages += 1; }));
    CHECK(saveRejects(state, [](GameState& s) {
      s.missionRevealCards[0] = s.missionRevealCards[0] ? 0 : 1;
    }));
    CHECK(saveRejects(state,
                      [](GameState& s) { s.missionRevealFailsRequired = 2; }));
    CHECK(finishMissionReveal(state));
    CHECK(saveAccepts(state));  // proxima proposta, campos velhos coerentes
    // Resultado nao contiguo (missao 2 sem a 1) e rejeicoes incoerentes.
    CHECK(saveRejects(state, [](GameState& s) {
      s.missionResults[1] = s.missionResults[0];
      s.missionResults[0] = MissionResult();
    }));
    CHECK(saveRejects(state,
                      [](GameState& s) { s.consecutiveRejections = 2; }));
    CHECK(saveRejects(state, [](GameState& s) { s.history.clear(); }));
  }
  // Banner rejeitado e 5 rejeicoes (fim de jogo).
  {
    GameState state = makeState(5, Mode::Classic, RoleOptions(), 103);
    for (int round = 0; round < 5; ++round) {
      MissionConfig cfg;
      CHECK(currentMissionConfig(state, cfg));
      for (int i = 0; i < cfg.teamSize; ++i)
        CHECK(toggleTeamMember(state, i));
      CHECK(confirmTeam(state));
      for (const Player& p : state.players)
        CHECK(castVote(state, p.id, false));
      CHECK(resolveVote(state));
      CHECK(saveAccepts(state));
      if (round < 4) CHECK(finishVoteBanner(state));
    }
    CHECK(state.phase == Phase::GameOver);
    CHECK(saveRejects(state, [](GameState& s) { s.winner = Faction::Resistance; }));
    CHECK(saveRejects(state, [](GameState& s) { s.assassinId = 0; }));
  }
  // Tiro final (Completo, 3 sucessos) e desfecho.
  {
    GameState state = makeState(5, Mode::Complete, RoleOptions(), 107);
    for (int m = 0; m < 3; ++m) {
      MissionConfig cfg;
      CHECK(currentMissionConfig(state, cfg));
      std::vector<int> team;
      for (int i = 0; i < cfg.teamSize; ++i) team.push_back(i);
      runApprovedMission(state, team, {}, rng);
    }
    CHECK(state.phase == Phase::Assassination);
    CHECK(saveAccepts(state));
    int resistanceId = -1, commanderId = -1;
    for (const Player& p : state.players) {
      if (p.role == Role::Commander) commanderId = p.id;
      if (p.faction == Faction::Resistance && p.role != Role::Commander)
        resistanceId = p.id;
    }
    CHECK(commanderId >= 0 && resistanceId >= 0);
    CHECK(saveRejects(state,
                      [resistanceId](GameState& s) { s.assassinId = resistanceId; }));
    CHECK(saveRejects(state, [resistanceId](GameState& s) {
      s.assassinationTargetId = resistanceId;
    }));
    CHECK(assassinate(state, resistanceId));  // errou o Comandante
    CHECK(state.phase == Phase::GameOver);
    CHECK(saveAccepts(state));
    CHECK(saveRejects(state,
                      [](GameState& s) { s.assassinationHitCommander = 1; }));
    CHECK(saveRejects(state, [commanderId](GameState& s) {
      s.assassinationTargetId = commanderId;
    }));
  }
  // Nome: limite, UTF-8, controles, corte sem partir caractere.
  CHECK(validPlayerName("Thiago"));
  CHECK(validPlayerName("Let\xC3\xAD" "cia"));
  CHECK(!validPlayerName(""));
  CHECK(!validPlayerName(" Thiago"));
  CHECK(!validPlayerName(std::string(65, 'a')));
  CHECK(!validPlayerName("A\tB"));
  CHECK(!validPlayerName("\xC3\x28"));        // UTF-8 quebrado
  CHECK(!validPlayerName("\xC0\x80"));        // overlong
  CHECK(sanitizePlayerName("  Bruna\n") == "Bruna");
  CHECK(sanitizePlayerName("\n\t").empty());
  {
    std::string cut = sanitizePlayerName(std::string(63, 'a') + "\xC3\xAD" "x");
    CHECK(cut.size() == 63);  // nao parte o i acentuado no teto de 64
    CHECK(validPlayerName(cut));
  }
  // Seed por entropia externa: mesma entropia, mesma sequencia.
  {
    uint32_t words[8] = {1, 2, 3, 4, 5, 6, 7, 8};
    std::mt19937 a, b;
    seedRngFromEntropy(a, words, 8);
    seedRngFromEntropy(b, words, 8);
    CHECK(a() == b());
    std::mt19937 c(42);
    uint32_t before = c();
    seedRngFromEntropy(c, nullptr, 0);  // sem entropia: nao mexe
    std::mt19937 d(42);
    CHECK(d() == before);
  }
  // Save gigante e chave duplicada sao recusados.
  {
    GameState state = makeState(5, Mode::Classic, RoleOptions(), 109);
    std::string text = serialize(state);
    GameState out;
    CHECK(!deserialize(text + std::string(300 * 1024, 'x'), out));
    CHECK(!deserialize(text + "leader=0\n", out));
  }
}

// ------------------------------------------- partidas completas (bots)
static bool simulateBotGame(int n, Mode mode, RoleOptions opts, unsigned seed,
                            Faction& winnerOut, WinReason& reasonOut) {
  GameState state;
  state.mode = mode;
  state.roleOptions = opts;
  state.players = defaultPlayers(n, true);
  std::mt19937 rng(seed);
  if (!startMatch(state, rng)) return false;

  for (int step = 0; step < 10000; ++step) {
    switch (state.phase) {
      case Phase::RoleReveal:
        if (!confirmRevealSeen(state)) return false;
        break;
      case Phase::TeamProposal: {
        int leader = state.leaderIndex;
        std::vector<int> team = botProposeTeam(state, leader, rng);
        MissionConfig cfg;
        if (!currentMissionConfig(state, cfg)) return false;
        if (static_cast<int>(team.size()) != cfg.teamSize) return false;
        if (!contains(team, leader)) return false;  // bot sempre se inclui
        for (int id : team) {
          if (!toggleTeamMember(state, id)) return false;
        }
        if (!confirmTeam(state)) return false;
        break;
      }
      case Phase::TeamVote:
        for (const Player& p : state.players) {
          if (!castVote(state, p.id, botVote(state, p.id, rng))) return false;
        }
        if (!resolveVote(state)) return false;
        if (state.phase == Phase::TeamVote && !finishVoteBanner(state)) {
          return false;
        }
        break;
      case Phase::MissionExecution: {
        int plannedSabotages = 0;
        for (int id : state.missionQueue) {
          bool success = botMissionCard(state, id, rng, plannedSabotages);
          if (!success) plannedSabotages += 1;
          if (!submitMissionCard(state, id, success)) return false;
        }
        if (!resolveMission(state, rng)) return false;
        if (!finishMissionReveal(state)) return false;
        break;
      }
      case Phase::Assassination: {
        int target = botAssassinationTarget(state, state.assassinId, rng);
        if (target < 0 || !assassinate(state, target)) return false;
        break;
      }
      case Phase::GameOver: {
        if (!state.hasWinner) return false;
        // Coerência do desfecho.
        if (state.winReason == WinReason::FiveRejections) {
          if (state.winner != Faction::Spy) return false;
          if (state.consecutiveRejections < 5) return false;
        } else if (state.winReason == WinReason::ThreeSabotagedMissions) {
          if (state.winner != Faction::Spy || state.spyScore < 3) return false;
        } else if (state.winReason == WinReason::ThreeSuccessfulMissions) {
          if (state.winner != Faction::Resistance) return false;
          if (state.resistanceScore < 3 || mode != Mode::Classic) return false;
        } else if (state.winReason == WinReason::CommanderAssassinated) {
          if (state.winner != Faction::Spy) return false;
          if (state.assassinationHitCommander != 1) return false;
        } else if (state.winReason == WinReason::AssassinationMissed) {
          if (state.winner != Faction::Resistance) return false;
          if (state.assassinationHitCommander != 0) return false;
        } else {
          return false;
        }
        for (const HistoryEntry& entry : state.history) {
          if (static_cast<int>(entry.approverIds.size() +
                               entry.rejecterIds.size()) != n) {
            return false;
          }
        }
        winnerOut = state.winner;
        reasonOut = state.winReason;
        return true;
      }
      default:
        return false;
    }
  }
  return false;  // travou (passos demais)
}

static void testBotSimulations() {
  const RoleOptions variants[] = {
      RoleOptions(),  // padrão: Guarda-Costas + Falso
      [] { RoleOptions o; o.bodyguard = false; o.falseCommander = false; return o; }(),
      [] { RoleOptions o; o.deepCover = true; return o; }(),
      [] { RoleOptions o; o.blindSpy = true; o.falseCommander = false; return o; }(),
      [] {
        RoleOptions o;
        o.deepCover = true;
        o.blindSpy = true;
        return o;
      }(),
  };
  int games = 0;
  int resistanceWins[2] = {0, 0};
  int spyWins[2] = {0, 0};
  int assassinations = 0;
  int fiveRejections = 0;
  for (int modeIdx = 0; modeIdx < 2; ++modeIdx) {
    Mode mode = modeIdx == 0 ? Mode::Classic : Mode::Complete;
    for (int n = 5; n <= 10; ++n) {
      for (int i = 0; i < 40; ++i) {
        RoleOptions opts = variants[(n + i) % 5];
        unsigned seed = 1000u * static_cast<unsigned>(modeIdx + 1) +
                        100u * static_cast<unsigned>(n) +
                        static_cast<unsigned>(i);
        Faction winner;
        WinReason reason;
        bool ok = simulateBotGame(n, mode, opts, seed, winner, reason);
        CHECK(ok);
        if (!ok) continue;
        ++games;
        if (winner == Faction::Resistance) resistanceWins[modeIdx] += 1;
        else spyWins[modeIdx] += 1;
        if (reason == WinReason::CommanderAssassinated ||
            reason == WinReason::AssassinationMissed) {
          assassinations += 1;
        }
        if (reason == WinReason::FiveRejections) fiveRejections += 1;
      }
    }
  }
  CHECK(games >= 200);
  // Os dois lados vencem nos dois modos (jogo não é degenerado).
  CHECK(resistanceWins[0] > 0 && spyWins[0] > 0);
  CHECK(resistanceWins[1] > 0 && spyWins[1] > 0);
  std::printf(
      "simulacoes: %d partidas | classico R=%d E=%d | completo R=%d E=%d | "
      "assassinatos=%d cinco-rejeicoes=%d\n",
      games, resistanceWins[0], spyWins[0], resistanceWins[1], spyWins[1],
      assassinations, fiveRejections);
}

// v0.12.0: matematica de resolucao nativa (portatil 720p x dock 1080p).
static void testUiScale() {
  using namespace UiScale;
  CHECK(scaleForOutput(1280, 720) == 1.0f);   // portatil
  CHECK(scaleForOutput(1920, 1080) == 1.5f);  // dock/TV Full HD
  CHECK(scaleForOutput(0, 0) == 1.0f);        // saida desconhecida
  CHECK(scaleForOutput(3840, 2160) == 2.0f);  // teto de seguranca
  CHECK(scaleForOutput(640, 360) == 0.5f);    // piso de seguranca
  CHECK(scaleForOutput(1920, 720) == 1.0f);   // menor eixo manda (palco cabe)
  CHECK(fontRasterPx(56, 1.0f) == 56);        // nome gigante portatil
  CHECK(fontRasterPx(56, 1.5f) == 84);        // nome gigante na TV (nativo)
  CHECK(fontRasterPx(15, 1.5f) == 23);        // texto pequeno na TV
  CHECK(fontRasterPx(10, 0.5f) == 8);         // minimo legivel
  CHECK(gradientSubSteps(1.0f) == 1);         // portatil identico ao antigo
  CHECK(gradientSubSteps(1.5f) == 2);         // dock: passos ~1px do aparelho
  CHECK(designSizeOf(84, 1.5f) == 56.0f);     // 1 texel = 1 pixel na TV
  CHECK(designSizeOf(56, 1.0f) == 56.0f);
}

// Modo tabuleiro (v0.16.0): tamanhos de equipe do placar central e os
// 18 agentes novos + 13 botoes extraidos em native/romfs/sprites/.
static bool isValidPngFile(const std::string& rel) {
  const char* prefixes[2] = {"native/romfs/sprites/", "romfs/sprites/"};
  for (const char* pre : prefixes) {
    std::string p = std::string(pre) + rel;
    std::FILE* f = std::fopen(p.c_str(), "rb");
    if (!f) continue;
    unsigned char hdr[8]{};
    size_t n = std::fread(hdr, 1, 8, f);
    std::fclose(f);
    static const unsigned char kPng[8] = {0x89,'P','N','G',0x0D,0x0A,0x1A,0x0A};
    return n == 8 && std::memcmp(hdr, kPng, 8) == 0;
  }
  return false;
}

static void testBoardMode() {
  static const int kTeam[6][5] = {{2,3,2,3,3},{2,3,4,3,4},{2,3,3,4,4},
                                  {3,4,4,5,5},{3,4,4,5,5},{3,4,4,5,5}};
  for (int n = 5; n <= 10; n++)
    for (int m = 0; m < 5; m++) {
      MissionConfig mc{};
      CHECK(missionConfig(n, m, mc));
      CHECK(mc.teamSize == kTeam[n - 5][m]);
    }
  for (int i = 1; i <= 18; i++) {
    std::string name = "agente_" + std::string(i < 10 ? "0" : "") + std::to_string(i) + ".png";
    CHECK(isValidPngFile(name));
  }
  static const char* kBtns[] = {"btn_a.png","btn_b.png","btn_x.png","btn_y.png",
    "btn_l.png","btn_r.png","btn_zl.png","btn_zr.png","btn_plus.png","btn_minus.png",
    "btn_dpad.png","btn_sl.png","btn_sr.png"};
  for (const char* b : kBtns) CHECK(isValidPngFile(b));
  CHECK(!isValidPngFile("portrait_0.png"));
}

int main() {
  testUiScale();
  testMissionTable();
  testDecksAndReconcile();
  testKnowledge();
  testRosterAndNarration();
  testFiveRejections();
  testTieVoteRejectsAndGuards();
  testMissionCardsGuards();
  testMission4TwoFails();
  testWinPaths();
  testRevealFlow();
  testBotBehaviors();
  testSerializeRoundTrip();
  testSaveValidation();
  testBotSimulations();
  testBoardMode();

  std::printf("%d verificacoes, %d falhas\n", g_checks, g_failures);
  if (g_failures == 0) {
    std::printf("TODOS OS TESTES PASSARAM\n");
    return 0;
  }
  return 1;
}
