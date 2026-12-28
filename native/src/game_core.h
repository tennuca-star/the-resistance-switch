// game_core.h — Núcleo do The Resistance (nativo Switch v0.3.0), header-only.
//
// Porte fiel de src/core/rules.js, src/core/game-engine.js e src/core/bot-ai.js.
// Sem dependências de Switch/SDL; compila no host e no devkitPro com
// -std=c++17 -fno-exceptions -fno-rtti (nenhum throw/dynamic_cast/typeid;
// erros são reportados por retorno bool / -1, estado intocado em falha).
//
// API (namespace game):
//   Constantes/dados:
//     kFamilyRoster[18], kFamilyRosterSize   elenco fixo dos 18 primos
//     roleMeta(Role) -> RoleMeta{name,shortName,faction,color,summary,spriteKey}
//     factionOf(Role) -> Faction
//     missionTable(n, MissionTableRow&) -> bool      (resistance/spies/missions[5]/failsRequired[5])
//     missionConfig(n, missionIndex, MissionConfig&) -> bool  (teamSize/failsRequired)
//     nightNarrationSteps(mode, opts) -> vector<NarrationStep>
//   Papéis:
//     reconcileRoleOptions(n, mode, opts, preferred) -> ReconcileResult{options,warnings}
//     buildRoleDeck(n, mode, opts, vector<Role>&) -> bool
//     assignRoles(vector<Player>&, mode, opts, mt19937&) -> bool
//     knowledgeFor(player, allPlayers) -> Knowledge{headline,note,known[{id,name,label,color}]}
//   Partida (GameState& + mt19937& injetável):
//     makePlayers(familyIndices, botFlags) / defaultPlayers(count, allBots)
//     startMatch(state, rng) -> bool     (players já montados; reconcilia, sorteia
//                                         papéis e líder; RoleReveal se há humano,
//                                         senão TeamProposal; bots já viram o papel)
//     confirmRevealSeen(state) -> bool   (avança a fila de revelação humana)
//     toggleTeamMember(state, id) -> bool
//     confirmTeam(state) -> bool         (equipe cheia -> TeamVote, votos pendentes)
//     castVote(state, id, approve) -> bool
//     allVotesCast(state) -> bool
//     resolveVote(state) -> bool         (maioria estrita aprova; empate rejeita;
//                                         5 rejeições seguidas = espiões vencem;
//                                         senão voteBannerActive=true p/ a UI mostrar)
//     finishVoteBanner(state) -> bool    (aprovado -> MissionExecution;
//                                         rejeitado -> líder+1, TeamProposal)
//     submitMissionCard(state, id, success) -> bool
//                                         (só quem está na equipe, 1 carta cada;
//                                         Resistência NUNCA sabota)
//     allMissionCardsIn(state) -> bool
//     resolveMission(state, rng) -> bool (embaralha cartas -> MissionReveal,
//                                         missionRevealCards/sabotageCount/outcome)
//     finishMissionReveal(state) -> bool (grava resultado/placar/histórico;
//                                         3 sabotagens = espiões; 3 sucessos =
//                                         Assassination no Completo, vitória no
//                                         Clássico; senão próxima missão, líder+1)
//     assassinate(state, targetId) -> bool (só alvo da Resistência)
//     missionBadge(state, playerId, missionIndex) -> int (-1 fora/pendente,
//                                         0 missão falhou, 1 missão teve sucesso)
//   Bots (porte de bot-ai.js; rng injetável):
//     botSuspicionScores(state, botId) -> vector<double> (indexado por id)
//     botProposeTeam(state, botId, rng) -> vector<int>
//     botVote(state, botId, rng) -> bool (true = aprova)
//     botMissionCard(state, botId, rng, alreadyPlannedSabotages=0) -> bool (true = sucesso)
//     botAssassinationTarget(state, botId, rng) -> int (id, -1 se impossível)
//   Save/load (auto-save em string simples "TR1", uma chave=valor por linha):
//     serialize(state) -> string
//     deserialize(text, GameState& out) -> bool (validação básica; em falha,
//                                         `out` não é tocado)
//
// Convenções: Player::id é o assento (0..n-1, == índice em players);
// lastVote/votes/cartas usam -1 = pendente/nenhum, 0 = rejeita/sabota,
// 1 = aprova/sucesso. GameState::hasWinner/winner/winReason só valem em
// Phase::GameOver. missionResults tem sempre 5 entradas (completed=false
// enquanto pendente).

#pragma once

#include <algorithm>
#include <cstdint>
#include <random>
#include <string>
#include <utility>
#include <vector>

namespace game {

// ------------------------------------------------------------------ enums
enum class Role {
  Resistance,
  Spy,
  Commander,
  Bodyguard,
  Assassin,
  FalseCommander,
  DeepCover,
  BlindSpy,
};

enum class Faction { Resistance, Spy };
enum class Mode { Classic, Complete };

enum class Phase {
  Title,
  Setup,
  RoleReveal,
  TeamProposal,
  TeamVote,
  MissionExecution,
  MissionReveal,
  Assassination,
  GameOver,
};

enum class WinReason {
  None,
  FiveRejections,
  ThreeSabotagedMissions,
  ThreeSuccessfulMissions,
  CommanderAssassinated,
  AssassinationMissed,
};

// Chave preferida no reconcile (o papel recém-ligado tem prioridade).
enum class RoleOptionKey { None, Bodyguard, FalseCommander, DeepCover, BlindSpy };

struct RoleOptions {
  bool bodyguard = true;
  bool falseCommander = true;
  bool deepCover = false;
  bool blindSpy = false;
};

inline bool operator==(const RoleOptions& a, const RoleOptions& b) {
  return a.bodyguard == b.bodyguard && a.falseCommander == b.falseCommander &&
         a.deepCover == b.deepCover && a.blindSpy == b.blindSpy;
}

// ----------------------------------------------------------------- elenco
inline const char* const kFamilyRoster[] = {
    "Thiago",   "Bruna 1", "Bruna 2", "Yasmin",  "Caio",    "Jennifer",
    "Let\xC3\xAD" "cia", "Mateus",  "Jo\xC3\xA3" "o", "Fernanda", "Lara",
    "Israel",   "Juliane", "Louro",   "Nana",    "Igor",    "Luana",
    "Luan",
};
inline const int kFamilyRosterSize = 18;

// ------------------------------------------------------------------ dados
struct RoleMeta {
  const char* name;
  const char* shortName;
  Faction faction;
  const char* color;
  const char* summary;
  const char* spriteKey;
};

inline RoleMeta roleMeta(Role role) {
  switch (role) {
    case Role::Resistance:
      return {"Agente da Resist\xC3\xAA" "ncia", "Resist\xC3\xAA" "ncia",
              Faction::Resistance, "#0EA5E9",
              "Descubra quem s\xC3\xA3" "o os espi\xC3\xB5" "es e garanta 3 miss\xC3\xB5" "es de sucesso.",
              "resistance_shield"};
    case Role::Spy:
      return {"Espi\xC3\xA3" "o", "Espi\xC3\xA3" "o", Faction::Spy, "#EF4444",
              "Sabote 3 miss\xC3\xB5" "es ou force 5 rejei\xC3\xA7\xC3\xB5" "es seguidas sem ser descoberto.",
              "spy_mask"};
    case Role::Commander:
      return {"Comandante", "Comandante", Faction::Resistance, "#38BDF8",
              "Voc\xC3\xAA sabe quem s\xC3\xA3" "o os espi\xC3\xB5" "es. Guie a Resist\xC3\xAA" "ncia sem entregar sua identidade ao Assassino!",
              "commander_star"};
    case Role::Bodyguard:
      return {"Guarda-Costas", "Guarda-Costas", Faction::Resistance, "#14B8A6",
              "Proteja o Comandante verdadeiro e desmascare o Falso Comandante.",
              "bodyguard_shield"};
    case Role::Assassin:
      return {"Assassino", "Assassino", Faction::Spy, "#F43F5E",
              "Se a Resist\xC3\xAA" "ncia vencer 3 miss\xC3\xB5" "es, voc\xC3\xAA tem 1 tiro final para matar o Comandante e virar o jogo!",
              "assassin_crosshair"};
    case Role::FalseCommander:
      return {"Falso Comandante", "Falso Cmd.", Faction::Spy, "#A855F7",
              "Voc\xC3\xAA aparece como se fosse o Comandante para o Guarda-Costas. Confunda a Resist\xC3\xAA" "ncia!",
              "false_commander"};
    case Role::DeepCover:
      return {"Espi\xC3\xA3" "o Infiltrado", "Infiltrado", Faction::Spy, "#F97316",
              "Voc\xC3\xAA \xC3\xA9 invis\xC3\xAD" "vel para o Comandante, mas conhece seus aliados espi\xC3\xB5" "es.",
              "deep_cover"};
    case Role::BlindSpy:
      return {"Espi\xC3\xA3" "o Cego", "Esp. Cego", Faction::Spy, "#EC4899",
              "Voc\xC3\xAA n\xC3\xA3" "o conhece os outros espi\xC3\xB5" "es (e eles n\xC3\xA3" "o conhecem voc\xC3\xAA), mas o Comandante sabe quem voc\xC3\xAA \xC3\xA9.",
              "blind_spy"};
  }
  return {"", "", Faction::Resistance, "#000000", "", ""};
}

inline Faction factionOf(Role role) { return roleMeta(role).faction; }

// Tabela oficial (rules.js MISSION_TABLE).
struct MissionTableRow {
  int resistance;
  int spies;
  int missions[5];
  int failsRequired[5];
};

inline bool missionTable(int playerCount, MissionTableRow& out) {
  switch (playerCount) {
    case 5:  out = {3, 2, {2, 3, 2, 3, 3}, {1, 1, 1, 1, 1}}; return true;
    case 6:  out = {4, 2, {2, 3, 4, 3, 4}, {1, 1, 1, 1, 1}}; return true;
    case 7:  out = {4, 3, {2, 3, 3, 4, 4}, {1, 1, 1, 2, 1}}; return true;
    case 8:  out = {5, 3, {3, 4, 4, 5, 5}, {1, 1, 1, 2, 1}}; return true;
    case 9:  out = {6, 3, {3, 4, 4, 5, 5}, {1, 1, 1, 2, 1}}; return true;
    case 10: out = {6, 4, {3, 4, 4, 5, 5}, {1, 1, 1, 2, 1}}; return true;
    default: return false;
  }
}

struct MissionConfig {
  int teamSize = 0;
  int failsRequired = 1;
};

inline bool missionConfig(int playerCount, int missionIndex, MissionConfig& out) {
  MissionTableRow row;
  if (!missionTable(playerCount, row)) return false;
  if (missionIndex < 0 || missionIndex >= 5) return false;
  out.teamSize = row.missions[missionIndex];
  out.failsRequired = row.failsRequired[missionIndex];
  return true;
}

// ------------------------------------------------------------ rng helpers
inline double rng01(std::mt19937& rng) {
  std::uniform_real_distribution<double> dist(0.0, 1.0);
  return dist(rng);
}

inline int rngInt(std::mt19937& rng, int exclusiveMax) {  // [0, exclusiveMax)
  if (exclusiveMax <= 1) return 0;
  std::uniform_int_distribution<int> dist(0, exclusiveMax - 1);
  return dist(rng);
}

template <typename T>
inline void shuffleInPlace(std::vector<T>& list, std::mt19937& rng) {
  for (int i = static_cast<int>(list.size()) - 1; i > 0; --i) {
    int j = rngInt(rng, i + 1);
    std::swap(list[static_cast<size_t>(i)], list[static_cast<size_t>(j)]);
  }
}

// Semeia o mt19937 com entropia EXTERNA (quem chama fornece; no Switch,
// randomGet() da libnx no main.cpp -- o nucleo nao conhece a plataforma).
// seed_seq com varias palavras: tick de boot sozinho e previsivel o
// bastante p/ adivinhar sorteio de papeis; 8+ palavras de CSPRNG nao.
// Sem palavras (nullptr/0), mantem o estado atual do rng.
inline void seedRngFromEntropy(std::mt19937& rng, const uint32_t* words,
                               size_t count) {
  if (!words || count == 0) return;
  std::seed_seq seq(words, words + count);
  rng.seed(seq);
}

// ------------------------------------------------------- papéis / deck
struct ReconcileResult {
  RoleOptions options;
  std::vector<std::string> warnings;
};

inline Role roleForOptionKey(RoleOptionKey key) {
  switch (key) {
    case RoleOptionKey::FalseCommander: return Role::FalseCommander;
    case RoleOptionKey::DeepCover: return Role::DeepCover;
    case RoleOptionKey::BlindSpy: return Role::BlindSpy;
    default: return Role::Bodyguard;
  }
}

// Porte de reconcileRoleOptions: no Completo o Assassino ocupa 1 vaga de
// espião; papéis extras de espião acima do limite são cortados na ordem
// inversa de prioridade (preferido > Falso Comandante > Infiltrado > Cego).
// Em 5 jogadores, Guarda-Costas exige Falso Comandante ou Infiltrado.
inline ReconcileResult reconcileRoleOptions(int playerCount, Mode mode,
                                            RoleOptions raw,
                                            RoleOptionKey preferred = RoleOptionKey::None) {
  ReconcileResult result;
  result.options = raw;
  MissionTableRow row;
  if (!missionTable(playerCount, row)) return result;  // chamador valida 5..10
  if (mode != Mode::Complete) return result;

  RoleOptions& options = result.options;
  const int maxExtraSpies = std::max(0, row.spies - 1);

  RoleOptionKey spyKeys[3] = {RoleOptionKey::FalseCommander,
                              RoleOptionKey::DeepCover,
                              RoleOptionKey::BlindSpy};
  if (preferred == RoleOptionKey::DeepCover || preferred == RoleOptionKey::BlindSpy) {
    // Move o preferido para a frente, mantendo a ordem dos demais.
    RoleOptionKey reordered[3];
    reordered[0] = preferred;
    int w = 1;
    for (int i = 0; i < 3; ++i) {
      if (spyKeys[i] != preferred) reordered[w++] = spyKeys[i];
    }
    for (int i = 0; i < 3; ++i) spyKeys[i] = reordered[i];
  }

  auto flag = [&options](RoleOptionKey key) -> bool& {
    switch (key) {
      case RoleOptionKey::FalseCommander: return options.falseCommander;
      case RoleOptionKey::DeepCover: return options.deepCover;
      default: return options.blindSpy;
    }
  };

  std::vector<RoleOptionKey> active;
  for (int i = 0; i < 3; ++i) {
    if (flag(spyKeys[i])) active.push_back(spyKeys[i]);
  }
  for (int i = static_cast<int>(active.size()) - 1; i >= maxExtraSpies; --i) {
    RoleOptionKey removed = active[static_cast<size_t>(i)];
    flag(removed) = false;
    result.warnings.push_back(
        std::string("Papel \"") + roleMeta(roleForOptionKey(removed)).shortName +
        "\" desativado pelo limite de " + std::to_string(row.spies) +
        " espi\xC3\xB5" "es.");
  }

  if (playerCount == 5 && options.bodyguard && !options.falseCommander &&
      !options.deepCover) {
    if (options.blindSpy) options.blindSpy = false;
    options.falseCommander = true;
    result.warnings.push_back(
        "Em 5 jogadores com Guarda-Costas, o Falso Comandante foi ativado "
        "para manter o equil\xC3\xAD" "brio.");
  }
  return result;
}

inline bool buildRoleDeck(int playerCount, Mode mode, RoleOptions rawOptions,
                          std::vector<Role>& out) {
  MissionTableRow row;
  if (!missionTable(playerCount, row)) return false;
  out.clear();
  if (mode != Mode::Complete) {
    for (int i = 0; i < row.resistance; ++i) out.push_back(Role::Resistance);
    for (int i = 0; i < row.spies; ++i) out.push_back(Role::Spy);
    return true;
  }
  RoleOptions options = reconcileRoleOptions(playerCount, mode, rawOptions).options;
  std::vector<Role> resRoles;
  resRoles.push_back(Role::Commander);
  if (options.bodyguard) resRoles.push_back(Role::Bodyguard);
  while (static_cast<int>(resRoles.size()) < row.resistance) {
    resRoles.push_back(Role::Resistance);
  }
  std::vector<Role> spyRoles;
  spyRoles.push_back(Role::Assassin);
  if (options.falseCommander) spyRoles.push_back(Role::FalseCommander);
  if (options.deepCover) spyRoles.push_back(Role::DeepCover);
  if (options.blindSpy) spyRoles.push_back(Role::BlindSpy);
  while (static_cast<int>(spyRoles.size()) < row.spies) {
    spyRoles.push_back(Role::Spy);
  }
  out.insert(out.end(), resRoles.begin(), resRoles.end());
  out.insert(out.end(), spyRoles.begin(), spyRoles.end());
  return true;
}

// -------------------------------------------------------------- jogadores
// Limite unico de nome (bytes UTF-8) p/ save, perfis e teclado do Switch.
// Antes: deserialize aceitava 64, perfis nao tinham teto e o nome editado
// no swkbd entrava cru (controle/quebra de linha corrompia o arquivo).
inline const size_t kMaxPlayerNameBytes = 64;

// UTF-8 bem-formado, sem controles (incl. \n/\r/\t e DEL), nao vazio,
// dentro do teto. Espaco nas pontas e recusado (nome " fantasma").
inline bool validPlayerName(const std::string& name) {
  if (name.empty() || name.size() > kMaxPlayerNameBytes) return false;
  if (name.front() == ' ' || name.back() == ' ') return false;
  for (size_t i = 0; i < name.size();) {
    unsigned char c = static_cast<unsigned char>(name[i]);
    if (c < 0x20 || c == 0x7f) return false;
    if (c < 0x80) { i += 1; continue; }
    size_t extra = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2
                   : (c & 0xF8) == 0xF0 ? 3 : 0;
    if (extra == 0 || i + extra >= name.size()) return false;
    uint32_t cp = c & (extra == 1 ? 0x1F : extra == 2 ? 0x0F : 0x07);
    for (size_t k = 1; k <= extra; ++k) {
      unsigned char cc = static_cast<unsigned char>(name[i + k]);
      if ((cc & 0xC0) != 0x80) return false;
      cp = (cp << 6) | (cc & 0x3F);
    }
    // Overlong, surrogates e acima de U+10FFFF nao sao nome de ninguem.
    uint32_t minCp = extra == 1 ? 0x80 : extra == 2 ? 0x800 : 0x10000;
    if (cp < minCp || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF))
      return false;
    i += extra + 1;
  }
  return true;
}

// Limpa nome vindo de teclado/arquivo: tira controles, apara pontas e
// corta no teto SEM partir um caractere UTF-8 no meio. Retorna "" se
// nao sobrar nada utilizavel (chamador mantem o nome anterior).
inline std::string sanitizePlayerName(const std::string& raw,
                                      size_t maxBytes = kMaxPlayerNameBytes) {
  std::string out;
  for (size_t i = 0; i < raw.size();) {
    unsigned char c = static_cast<unsigned char>(raw[i]);
    if (c < 0x20 || c == 0x7f) { i += 1; continue; }
    size_t len = c < 0x80 ? 1 : (c & 0xE0) == 0xC0 ? 2
                 : (c & 0xF0) == 0xE0 ? 3 : (c & 0xF8) == 0xF0 ? 4 : 0;
    if (len == 0 || i + len > raw.size()) break; // sequencia quebrada: para
    bool contOk = true;
    for (size_t k = 1; k < len; ++k)
      if ((static_cast<unsigned char>(raw[i + k]) & 0xC0) != 0x80) contOk = false;
    if (!contOk) break;
    if (out.size() + len > maxBytes) break;
    out.append(raw, i, len);
    i += len;
  }
  size_t begin = out.find_first_not_of(' ');
  if (begin == std::string::npos) return "";
  size_t end = out.find_last_not_of(' ');
  out = out.substr(begin, end - begin + 1);
  return validPlayerName(out) ? out : std::string("");
}

struct Player {
  int id = 0;         // assento 0..n-1 (== índice em players)
  int familyId = 0;   // índice em kFamilyRoster
  std::string name;
  Role role = Role::Resistance;
  Faction faction = Faction::Resistance;
  bool isBot = false;
  bool hasSeenRole = false;
  int lastVote = -1;  // -1 nenhum, 0 rejeitou, 1 aprovou
};

inline bool assignRoles(std::vector<Player>& players, Mode mode,
                        RoleOptions options, std::mt19937& rng) {
  std::vector<Role> deck;
  if (!buildRoleDeck(static_cast<int>(players.size()), mode, options, deck)) {
    return false;
  }
  shuffleInPlace(deck, rng);
  for (size_t i = 0; i < players.size(); ++i) {
    players[i].role = deck[i];
    players[i].faction = factionOf(deck[i]);
    players[i].hasSeenRole = false;
    players[i].lastVote = -1;
  }
  return true;
}

// Monta jogadores a partir de índices do elenco; botFlags pode vir vazio
// (todos humanos) ou com o mesmo tamanho de familyIndices.
inline std::vector<Player> makePlayers(const std::vector<int>& familyIndices,
                                       const std::vector<bool>& botFlags) {
  std::vector<Player> players;
  for (size_t i = 0; i < familyIndices.size(); ++i) {
    int fam = familyIndices[i];
    if (fam < 0 || fam >= kFamilyRosterSize) fam = static_cast<int>(i) % kFamilyRosterSize;
    Player p;
    p.id = static_cast<int>(i);
    p.familyId = fam;
    p.name = kFamilyRoster[fam];
    p.isBot = i < botFlags.size() ? botFlags[i] : false;
    players.push_back(p);
  }
  return players;
}

inline std::vector<Player> defaultPlayers(int count, bool allBots) {
  std::vector<int> indices;
  std::vector<bool> bots;
  for (int i = 0; i < count; ++i) {
    indices.push_back(i % kFamilyRosterSize);
    bots.push_back(allBots);
  }
  return makePlayers(indices, bots);
}

// --------------------------------------------------------- conhecimento
struct KnownPlayer {
  int id = -1;
  std::string name;
  std::string label;
  std::string color;
};

struct Knowledge {
  std::string headline;
  std::string note;
  std::vector<KnownPlayer> known;
};

// Porte de computeRoleKnowledge (rules.js).
inline Knowledge knowledgeFor(const Player& player,
                              const std::vector<Player>& allPlayers) {
  Knowledge out;
  if (player.role == Role::Resistance) {
    out.headline = "INFORMA\xC3\x87\xC3\x83" "O CONFIDENCIAL";
    out.note = "Voc\xC3\xAA n\xC3\xA3" "o conhece a identidade de nenhum outro jogador. Observe votos e miss\xC3\xB5" "es!";
    return out;
  }
  if (player.role == Role::Commander) {
    bool hasDeepCover = false;
    for (const Player& p : allPlayers) {
      if (p.role == Role::DeepCover) hasDeepCover = true;
      if (p.faction == Faction::Spy && p.role != Role::DeepCover) {
        out.known.push_back({p.id, p.name, "ESPI\xC3\x83" "O DETECTADO", "#EF4444"});
      }
    }
    out.headline = "ESPI\xC3\x95" "ES IDENTIFICADOS";
    out.note = hasDeepCover
        ? "Aten\xC3\xA7\xC3\xA3" "o: existe 1 Espi\xC3\xA3" "o Oculto invis\xC3\xAD" "vel ao seu radar. Esconda sua identidade do Assassino!"
        : "Guie a equipe com cuidado para n\xC3\xA3" "o entregar sua identidade ao Assassino.";
    return out;
  }
  if (player.role == Role::Bodyguard) {
    std::vector<const Player*> candidates;
    for (const Player& p : allPlayers) {
      if (p.role == Role::Commander || p.role == Role::FalseCommander) {
        candidates.push_back(&p);
      }
    }
    std::sort(candidates.begin(), candidates.end(),
              [](const Player* a, const Player* b) {
                if (a->name != b->name) return a->name < b->name;
                return a->id < b->id;
              });
    for (const Player* p : candidates) {
      out.known.push_back({p->id, p->name, "POSS\xC3\x8D" "VEL COMANDANTE", "#38BDF8"});
    }
    out.headline = candidates.size() > 1 ? "SINAL DE COMANDANTE (2 CANDIDATOS)"
                                         : "COMANDANTE CONFIRMADO";
    out.note = candidates.size() > 1
        ? "Um deles \xC3\xA9 o Comandante real e o outro \xC3\xA9 o Falso Comandante espi\xC3\xA3" "o!"
        : "Proteja o Comandante para que o Assassino n\xC3\xA3" "o o descubra.";
    return out;
  }
  if (player.role == Role::BlindSpy) {
    out.headline = "OPERA\xC3\x87\xC3\x83" "O SOLO";
    out.note = "Voc\xC3\xAA \xC3\xA9 o Espi\xC3\xA3" "o Cego: n\xC3\xA3" "o sabe quem s\xC3\xA3" "o seus aliados espi\xC3\xB5" "es (e eles tamb\xC3\xA9" "m n\xC3\xA3" "o sabem quem voc\xC3\xAA \xC3\xA9).";
    return out;
  }
  // Espião comum, Assassino, Falso Comandante, Infiltrado.
  bool hasBlindSpy = false;
  for (const Player& p : allPlayers) {
    if (p.role == Role::BlindSpy) hasBlindSpy = true;
    if (p.faction == Faction::Spy && p.id != player.id &&
        p.role != Role::BlindSpy) {
      out.known.push_back({p.id, p.name, "ALIADO ESPI\xC3\x83" "O", "#EF4444"});
    }
  }
  out.headline = "SEUS ALIADOS ESPI\xC3\x95" "ES";
  out.note = hasBlindSpy
      ? "Aten\xC3\xA7\xC3\xA3" "o: h\xC3\xA1 1 Espi\xC3\xA3" "o Cego na mesa que n\xC3\xA3" "o aparece nesta lista."
      : "Coordene sabotagens com sutileza para n\xC3\xA3" "o entregar a equipe inteira.";
  return out;
}

// ------------------------------------------------- ritual da mesa (noite)
struct NarrationStep {
  std::string id;
  std::string badge;
  std::string title;
  std::string script;
  std::string accent;
  std::string spriteKey;
};

// Porte de buildNightNarrationSteps (rules.js).
inline std::vector<NarrationStep> nightNarrationSteps(Mode mode, RoleOptions opts) {
  std::vector<NarrationStep> steps;
  steps.push_back({"close_eyes", "PASSO 1 \xE2\x80\xA2 TODOS",
                   "TODOS FECHEM OS OLHOS",
                   "Coloquem a m\xC3\xA3" "o fechada em punho na frente do corpo e mantenham os olhos bem fechados.",
                   "#FACC15", "skull_alert"});
  steps.push_back({"spies_wake", "PASSO 2 \xE2\x80\xA2 ESPI\xC3\x95" "ES",
                   opts.blindSpy ? "ESPI\xC3\x95" "ES (EXCETO CEGO), ABRAM OS OLHOS"
                                 : "ESPI\xC3\x95" "ES, ABRAM OS OLHOS",
                   "Olhem ao redor em sil\xC3\xAA" "ncio e memorizem quem s\xC3\xA3" "o seus aliados espi\xC3\xB5" "es. Depois fechem os olhos.",
                   "#EF4444", "spy_mask"});
  if (mode == Mode::Complete) {
    steps.push_back({"commander_wake", "PASSO 3 \xE2\x80\xA2 COMANDANTE",
                     "ESPI\xC3\x95" "ES LEVANTEM O POLEGAR \xE2\x80\x94 COMANDANTE ABRA OS OLHOS",
                     opts.deepCover
                         ? "Espi\xC3\xB5" "es (exceto o Espi\xC3\xA3" "o Infiltrado) levantem o polegar. Comandante, memorize os Espi\xC3\xB5" "es e feche os olhos."
                         : "Todos os Espi\xC3\xB5" "es levantem o polegar. Comandante, abra os olhos, memorize os Espi\xC3\xB5" "es e depois feche os olhos.",
                     "#38BDF8", "commander_star"});
    if (opts.bodyguard) {
      steps.push_back({"bodyguard_wake", "PASSO 4 \xE2\x80\xA2 GUARDA-COSTAS",
                       opts.falseCommander
                           ? "GUARDA-COSTAS, ABRA OS OLHOS (COMANDANTE + FALSO COMANDANTE)"
                           : "GUARDA-COSTAS, ABRA OS OLHOS E VEJA O COMANDANTE",
                       opts.falseCommander
                           ? "Comandante e Falso Comandante levantem o polegar. Guarda-Costas (\"Salva-vidas\"), veja os 2 candidatos \xE2\x80\x94 um \xC3\xA9 real e o outro \xC3\xA9 falso!"
                           : "Comandante levante o polegar. Guarda-Costas (\"Salva-vidas\"), reconhe\xC3\xA7" "a o Comandante e depois feche os olhos.",
                       "#14B8A6", "bodyguard_shield"});
    }
  }
  steps.push_back({"everyone_wake", "FINAL \xE2\x80\xA2 MESA LIBERADA",
                   "TODOS ABAIXEM OS POLEGARES E ABRAM OS OLHOS!",
                   "Todos j\xC3\xA1 sabem suas identidades. A miss\xC3\xA3" "o vai come\xC3\xA7" "ar \xE2\x80\x94 que ven\xC3\xA7" "a quem blefar melhor!",
                   "#22C55E", "resistance_shield"});
  return steps;
}

// ------------------------------------------------------------ estado
struct MissionResult {
  bool completed = false;
  int missionNumber = 0;  // 1..5 quando completed
  std::vector<int> teamIds;
  int sabotageCount = 0;
  Faction outcome = Faction::Resistance;  // válido quando completed
};

struct VoteResult {
  int missionNumber = 0;
  int leaderId = -1;
  std::vector<int> teamIds;
  int approvals = 0;
  int rejections = 0;
  std::vector<int> approverIds;
  std::vector<int> rejecterIds;
  bool approved = false;
};

struct HistoryEntry {
  int missionNumber = 0;
  int leaderId = -1;
  std::vector<int> teamIds;
  std::vector<int> approverIds;
  std::vector<int> rejecterIds;
  bool approved = false;
  bool hasMissionOutcome = false;
  Faction missionOutcome = Faction::Resistance;
  int sabotageCount = -1;  // -1 enquanto a missão não resolveu
};

struct GameState {
  Phase phase = Phase::Title;
  Mode mode = Mode::Complete;
  RoleOptions roleOptions;
  std::vector<std::string> roleWarnings;

  std::vector<Player> players;
  int leaderIndex = 0;
  int missionIndex = 0;  // 0..4
  std::vector<MissionResult> missionResults = std::vector<MissionResult>(5);
  int resistanceScore = 0;
  int spyScore = 0;
  int consecutiveRejections = 0;  // vote track: 5 seguidas = espiões vencem
  std::vector<int> proposedTeam;  // ids

  // Revelação de papéis (só humanos, em ordem de assento).
  std::vector<int> revealQueue;
  int revealCursor = 0;

  // Votação atual: votes[id] = -1 pendente, 0 rejeita, 1 aprova.
  std::vector<int> votes;
  bool hasLastVoteResult = false;
  VoteResult lastVoteResult;
  bool voteBannerActive = false;  // resultado pronto, aguardando finishVoteBanner

  // Missão atual: missionCards[i] é a carta de missionQueue[i]
  // (-1 pendente, 0 sabotagem, 1 sucesso), na ordem da fila.
  std::vector<int> missionQueue;
  std::vector<int> missionCards;
  // Revelação: cartas embaralhadas (0 sabotagem, 1 sucesso) + desfecho.
  std::vector<int> missionRevealCards;
  int missionRevealSabotages = 0;
  int missionRevealFailsRequired = 1;
  Faction missionRevealOutcome = Faction::Resistance;

  // Assassinato.
  int assassinId = -1;
  int assassinationTargetId = -1;
  int assassinationHitCommander = -1;  // -1 pendente, 0 errou, 1 acertou

  std::vector<HistoryEntry> history;

  bool hasWinner = false;
  Faction winner = Faction::Resistance;
  WinReason winReason = WinReason::None;
};

inline int playerCount(const GameState& state) {
  return static_cast<int>(state.players.size());
}

inline const Player* findPlayer(const GameState& state, int id) {
  if (id < 0 || id >= playerCount(state)) return nullptr;
  return &state.players[static_cast<size_t>(id)];
}

inline bool currentMissionConfig(const GameState& state, MissionConfig& out) {
  return missionConfig(playerCount(state), state.missionIndex, out);
}

// -1 = não participou / missão pendente, 0 = missão falhou, 1 = sucesso.
inline int missionBadge(const GameState& state, int playerId, int missionIndex) {
  if (missionIndex < 0 || missionIndex >= 5) return -1;
  if (missionIndex >= static_cast<int>(state.missionResults.size())) return -1;
  const MissionResult& result = state.missionResults[static_cast<size_t>(missionIndex)];
  if (!result.completed) return -1;
  for (int id : result.teamIds) {
    if (id == playerId) return result.outcome == Faction::Resistance ? 1 : 0;
  }
  return -1;
}

// ------------------------------------------------------------- fluxo
// state.players/mode/roleOptions já configurados (5..10 jogadores).
inline bool startMatch(GameState& state, std::mt19937& rng) {
  const int n = playerCount(state);
  MissionTableRow row;
  if (!missionTable(n, row)) return false;
  for (int i = 0; i < n; ++i) {
    state.players[static_cast<size_t>(i)].id = i;  // id == assento
  }
  ReconcileResult reconciled =
      reconcileRoleOptions(n, state.mode, state.roleOptions);
  state.roleOptions = reconciled.options;
  state.roleWarnings = reconciled.warnings;
  if (!assignRoles(state.players, state.mode, state.roleOptions, rng)) {
    return false;
  }

  state.leaderIndex = rngInt(rng, n);
  state.missionIndex = 0;
  state.missionResults.assign(5, MissionResult());
  state.resistanceScore = 0;
  state.spyScore = 0;
  state.consecutiveRejections = 0;
  state.proposedTeam.clear();
  state.votes.clear();
  state.hasLastVoteResult = false;
  state.lastVoteResult = VoteResult();
  state.voteBannerActive = false;
  state.missionQueue.clear();
  state.missionCards.clear();
  state.missionRevealCards.clear();
  state.missionRevealSabotages = 0;
  state.missionRevealFailsRequired = 1;
  state.assassinId = -1;
  state.assassinationTargetId = -1;
  state.assassinationHitCommander = -1;
  state.history.clear();
  state.hasWinner = false;
  state.winReason = WinReason::None;

  state.revealQueue.clear();
  for (Player& p : state.players) {
    if (p.isBot) {
      p.hasSeenRole = true;
    } else {
      state.revealQueue.push_back(p.id);
    }
  }
  state.revealCursor = 0;
  state.phase = state.revealQueue.empty() ? Phase::TeamProposal
                                          : Phase::RoleReveal;
  return true;
}

// Humano atual confirmou que viu o papel; ao esgotar a fila, propõe equipe.
inline bool confirmRevealSeen(GameState& state) {
  if (state.phase != Phase::RoleReveal) return false;
  if (state.revealCursor < 0 ||
      state.revealCursor >= static_cast<int>(state.revealQueue.size())) {
    return false;
  }
  int id = state.revealQueue[static_cast<size_t>(state.revealCursor)];
  if (!findPlayer(state, id)) return false;
  state.players[static_cast<size_t>(id)].hasSeenRole = true;
  state.revealCursor += 1;
  if (state.revealCursor >= static_cast<int>(state.revealQueue.size())) {
    state.proposedTeam.clear();
    state.phase = Phase::TeamProposal;
  }
  return true;
}

inline int currentRevealPlayerId(const GameState& state) {
  if (state.phase != Phase::RoleReveal) return -1;
  if (state.revealCursor < 0 ||
      state.revealCursor >= static_cast<int>(state.revealQueue.size())) {
    return -1;
  }
  return state.revealQueue[static_cast<size_t>(state.revealCursor)];
}

inline bool toggleTeamMember(GameState& state, int playerId) {
  if (state.phase != Phase::TeamProposal) return false;
  if (!findPlayer(state, playerId)) return false;
  for (size_t i = 0; i < state.proposedTeam.size(); ++i) {
    if (state.proposedTeam[i] == playerId) {
      state.proposedTeam.erase(state.proposedTeam.begin() +
                               static_cast<long>(i));
      return true;
    }
  }
  MissionConfig cfg;
  if (!currentMissionConfig(state, cfg)) return false;
  if (static_cast<int>(state.proposedTeam.size()) >= cfg.teamSize) return false;
  state.proposedTeam.push_back(playerId);
  return true;
}

inline bool confirmTeam(GameState& state) {
  if (state.phase != Phase::TeamProposal) return false;
  MissionConfig cfg;
  if (!currentMissionConfig(state, cfg)) return false;
  if (static_cast<int>(state.proposedTeam.size()) != cfg.teamSize) return false;
  state.phase = Phase::TeamVote;
  state.voteBannerActive = false;
  state.hasLastVoteResult = false;
  state.lastVoteResult = VoteResult();
  state.votes.assign(state.players.size(), -1);
  return true;
}

inline bool castVote(GameState& state, int playerId, bool approve) {
  if (state.phase != Phase::TeamVote || state.voteBannerActive) return false;
  if (!findPlayer(state, playerId)) return false;
  if (static_cast<int>(state.votes.size()) != playerCount(state)) return false;
  state.votes[static_cast<size_t>(playerId)] = approve ? 1 : 0;
  return true;
}

inline bool allVotesCast(const GameState& state) {
  if (static_cast<int>(state.votes.size()) != playerCount(state)) return false;
  for (int v : state.votes) {
    if (v != 0 && v != 1) return false;
  }
  return true;
}

// Maioria estrita aprova; empate rejeita. 5 rejeições seguidas encerram na
// hora (espiões); nos demais casos voteBannerActive aguarda finishVoteBanner.
inline bool resolveVote(GameState& state) {
  if (state.phase != Phase::TeamVote || state.voteBannerActive) return false;
  if (!allVotesCast(state)) return false;

  VoteResult result;
  result.missionNumber = state.missionIndex + 1;
  result.leaderId = state.leaderIndex;
  result.teamIds = state.proposedTeam;
  for (Player& p : state.players) {
    bool approved = state.votes[static_cast<size_t>(p.id)] == 1;
    p.lastVote = approved ? 1 : 0;
    if (approved) {
      result.approvals += 1;
      result.approverIds.push_back(p.id);
    } else {
      result.rejections += 1;
      result.rejecterIds.push_back(p.id);
    }
  }
  result.approved = result.approvals > result.rejections;
  if (result.approved) {
    state.consecutiveRejections = 0;
  } else {
    state.consecutiveRejections += 1;
  }
  state.lastVoteResult = result;
  state.hasLastVoteResult = true;

  HistoryEntry entry;
  entry.missionNumber = result.missionNumber;
  entry.leaderId = result.leaderId;
  entry.teamIds = result.teamIds;
  entry.approverIds = result.approverIds;
  entry.rejecterIds = result.rejecterIds;
  entry.approved = result.approved;
  state.history.push_back(entry);

  if (!result.approved && state.consecutiveRejections >= 5) {
    state.hasWinner = true;
    state.winner = Faction::Spy;
    state.winReason = WinReason::FiveRejections;
    state.phase = Phase::GameOver;
    state.voteBannerActive = false;
    return true;
  }
  state.voteBannerActive = true;
  return true;
}

inline bool finishVoteBanner(GameState& state) {
  if (state.phase != Phase::TeamVote || !state.voteBannerActive) return false;
  if (!state.hasLastVoteResult) return false;
  state.voteBannerActive = false;
  if (state.lastVoteResult.approved) {
    state.phase = Phase::MissionExecution;
    state.missionQueue = state.proposedTeam;
    state.missionCards.assign(state.missionQueue.size(), -1);
  } else {
    state.leaderIndex = (state.leaderIndex + 1) % playerCount(state);
    state.proposedTeam.clear();
    state.phase = Phase::TeamProposal;
  }
  return true;
}

inline bool submitMissionCard(GameState& state, int playerId, bool success) {
  if (state.phase != Phase::MissionExecution) return false;
  const Player* player = findPlayer(state, playerId);
  if (!player) return false;
  if (player->faction == Faction::Resistance && !success) return false;
  for (size_t i = 0; i < state.missionQueue.size(); ++i) {
    if (state.missionQueue[i] == playerId) {
      if (i >= state.missionCards.size()) return false;
      if (state.missionCards[i] != -1) return false;  // já enviou
      state.missionCards[i] = success ? 1 : 0;
      return true;
    }
  }
  return false;  // fora da equipe
}

inline bool allMissionCardsIn(const GameState& state) {
  if (state.missionQueue.empty()) return false;
  if (state.missionCards.size() != state.missionQueue.size()) return false;
  for (int card : state.missionCards) {
    if (card != 0 && card != 1) return false;
  }
  return true;
}

// Cartas já submetidas nesta missão (humanos + bots), p/ a IA não sabotar
// além do necessário.
inline int submittedSabotages(const GameState& state) {
  int count = 0;
  for (int card : state.missionCards) {
    if (card == 0) count += 1;
  }
  return count;
}

// Embaralha as cartas e abre a revelação; placar só muda em
// finishMissionReveal (a UI anima missionRevealCards antes).
inline bool resolveMission(GameState& state, std::mt19937& rng) {
  if (state.phase != Phase::MissionExecution) return false;
  if (!allMissionCardsIn(state)) return false;
  MissionConfig cfg;
  if (!currentMissionConfig(state, cfg)) return false;
  state.missionRevealCards = state.missionCards;
  shuffleInPlace(state.missionRevealCards, rng);
  state.missionRevealSabotages = submittedSabotages(state);
  state.missionRevealFailsRequired = cfg.failsRequired;
  state.missionRevealOutcome =
      state.missionRevealSabotages >= cfg.failsRequired ? Faction::Spy
                                                        : Faction::Resistance;
  state.phase = Phase::MissionReveal;
  return true;
}

inline bool finishMissionReveal(GameState& state) {
  if (state.phase != Phase::MissionReveal) return false;
  if (state.missionIndex < 0 || state.missionIndex >= 5) return false;
  if (state.missionResults.size() != 5) return false;

  MissionResult& result =
      state.missionResults[static_cast<size_t>(state.missionIndex)];
  result.completed = true;
  result.missionNumber = state.missionIndex + 1;
  result.teamIds = state.proposedTeam;
  result.sabotageCount = state.missionRevealSabotages;
  result.outcome = state.missionRevealOutcome;

  for (int i = static_cast<int>(state.history.size()) - 1; i >= 0; --i) {
    HistoryEntry& entry = state.history[static_cast<size_t>(i)];
    if (entry.approved && !entry.hasMissionOutcome) {
      entry.hasMissionOutcome = true;
      entry.missionOutcome = state.missionRevealOutcome;
      entry.sabotageCount = state.missionRevealSabotages;
      break;
    }
  }

  if (state.missionRevealOutcome == Faction::Resistance) {
    state.resistanceScore += 1;
  } else {
    state.spyScore += 1;
  }

  if (state.spyScore >= 3) {
    state.hasWinner = true;
    state.winner = Faction::Spy;
    state.winReason = WinReason::ThreeSabotagedMissions;
    state.phase = Phase::GameOver;
    return true;
  }
  if (state.resistanceScore >= 3) {
    if (state.mode == Mode::Complete) {
      state.assassinId = -1;
      for (const Player& p : state.players) {
        if (p.role == Role::Assassin) state.assassinId = p.id;
      }
      state.assassinationTargetId = -1;
      state.assassinationHitCommander = -1;
      state.phase = Phase::Assassination;
    } else {
      state.hasWinner = true;
      state.winner = Faction::Resistance;
      state.winReason = WinReason::ThreeSuccessfulMissions;
      state.phase = Phase::GameOver;
    }
    return true;
  }

  state.missionIndex += 1;
  state.leaderIndex = (state.leaderIndex + 1) % playerCount(state);
  state.proposedTeam.clear();
  state.phase = Phase::TeamProposal;
  return true;
}

inline bool assassinate(GameState& state, int targetId) {
  if (state.phase != Phase::Assassination) return false;
  const Player* target = findPlayer(state, targetId);
  if (!target) return false;
  if (target->faction != Faction::Resistance) return false;
  bool hit = target->role == Role::Commander;
  state.assassinationTargetId = targetId;
  state.assassinationHitCommander = hit ? 1 : 0;
  state.hasWinner = true;
  state.winner = hit ? Faction::Spy : Faction::Resistance;
  state.winReason = hit ? WinReason::CommanderAssassinated
                        : WinReason::AssassinationMissed;
  state.phase = Phase::GameOver;
  return true;
}

// --------------------------------------------------------------- bots
// Porte de bot-ai.js (mesmas probabilidades/pesos).
inline std::vector<double> botSuspicionScores(const GameState& state, int botId) {
  std::vector<double> scores(state.players.size(), 0.25);
  const Player* bot = findPlayer(state, botId);
  if (!bot) return scores;
  scores[static_cast<size_t>(botId)] = 0.0;

  Knowledge knowledge = knowledgeFor(*bot, state.players);
  if (bot->role == Role::Commander) {
    for (const KnownPlayer& known : knowledge.known) {
      scores[static_cast<size_t>(known.id)] = 0.98;
    }
  } else if (bot->role == Role::Bodyguard) {
    for (const KnownPlayer& known : knowledge.known) {
      scores[static_cast<size_t>(known.id)] = 0.12;
    }
  } else if (bot->faction == Faction::Spy) {
    for (const KnownPlayer& known : knowledge.known) {
      scores[static_cast<size_t>(known.id)] = 0.95;
    }
  }

  for (const HistoryEntry& entry : state.history) {
    if (!entry.approved || !entry.hasMissionOutcome) continue;
    double n = std::max(1, static_cast<int>(entry.teamIds.size()));
    if (entry.missionOutcome == Faction::Spy) {
      double delta = std::max(1, entry.sabotageCount) / n;
      for (int id : entry.teamIds) {
        if (id == botId || id < 0 || id >= playerCount(state)) continue;
        double& score = scores[static_cast<size_t>(id)];
        score = std::min(1.0, score + delta * 0.6);
      }
      for (int id : entry.approverIds) {
        if (id == botId || id < 0 || id >= playerCount(state)) continue;
        double& score = scores[static_cast<size_t>(id)];
        score = std::min(1.0, score + 0.06);
      }
    } else {
      for (int id : entry.teamIds) {
        if (id == botId || id < 0 || id >= playerCount(state)) continue;
        double& score = scores[static_cast<size_t>(id)];
        score = std::max(0.02, score - 0.12);
      }
    }
  }

  // Conhecimento de papel não decai com o histórico.
  if (bot->role == Role::Commander) {
    for (const KnownPlayer& known : knowledge.known) {
      double& score = scores[static_cast<size_t>(known.id)];
      score = std::max(score, 0.98);
    }
  } else if (bot->faction == Faction::Spy) {
    for (const KnownPlayer& known : knowledge.known) {
      double& score = scores[static_cast<size_t>(known.id)];
      score = std::max(score, 0.95);
    }
  }
  return scores;
}

inline bool idInList(const std::vector<int>& list, int id) {
  for (int v : list) {
    if (v == id) return true;
  }
  return false;
}

inline std::vector<int> botProposeTeam(const GameState& state, int botId,
                                       std::mt19937& rng) {
  std::vector<int> picked;
  const Player* bot = findPlayer(state, botId);
  MissionConfig cfg;
  if (!bot || !currentMissionConfig(state, cfg)) return picked;
  std::vector<double> scores = botSuspicionScores(state, botId);

  if (bot->faction == Faction::Spy) {
    Knowledge knowledge = knowledgeFor(*bot, state.players);
    std::vector<int> knownAllies;
    for (const KnownPlayer& known : knowledge.known) knownAllies.push_back(known.id);
    picked.push_back(botId);

    // Missão 4 com 7+ exige 2 sabotagens: líder espião leva um aliado
    // conhecido em 90% das vezes (Cego não conhece ninguém p/ levar).
    if (cfg.failsRequired > 1 && !knownAllies.empty() && cfg.teamSize > 1 &&
        rng01(rng) < 0.9) {
      int bestAlly = knownAllies[0];
      double bestJitter = rng01(rng);
      for (size_t i = 1; i < knownAllies.size(); ++i) {
        double jitter = rng01(rng);
        if (jitter < bestJitter) {
          bestJitter = jitter;
          bestAlly = knownAllies[i];
        }
      }
      picked.push_back(bestAlly);
    }

    std::vector<std::pair<double, int>> others;  // (peso, id)
    for (const Player& p : state.players) {
      if (p.id == botId || idInList(picked, p.id)) continue;
      bool isAlly = idInList(knownAllies, p.id);
      double publicSuspicion = isAlly ? 0.25 : scores[static_cast<size_t>(p.id)];
      double weight = (isAlly ? 0.45 : 0.2) + publicSuspicion * 0.4 +
                      rng01(rng) * 0.25;
      others.push_back({weight, p.id});
    }
    std::sort(others.begin(), others.end());
    for (const std::pair<double, int>& item : others) {
      if (static_cast<int>(picked.size()) >= cfg.teamSize) break;
      picked.push_back(item.second);
    }
    if (static_cast<int>(picked.size()) > cfg.teamSize) {
      picked.resize(static_cast<size_t>(cfg.teamSize));
    }
    return picked;
  }

  // Resistência (incl. Comandante/Guarda-Costas): si + menores suspeitas.
  std::vector<std::pair<double, int>> ranked;
  for (const Player& p : state.players) {
    if (p.id == botId) continue;
    ranked.push_back({scores[static_cast<size_t>(p.id)] + rng01(rng) * 0.08, p.id});
  }
  std::sort(ranked.begin(), ranked.end());
  picked.push_back(botId);
  for (const std::pair<double, int>& item : ranked) {
    if (static_cast<int>(picked.size()) >= cfg.teamSize) break;
    picked.push_back(item.second);
  }
  if (static_cast<int>(picked.size()) > cfg.teamSize) {
    picked.resize(static_cast<size_t>(cfg.teamSize));
  }
  return picked;
}

inline bool botVote(const GameState& state, int botId, std::mt19937& rng) {
  const Player* bot = findPlayer(state, botId);
  if (!bot) return true;
  const bool isLastChance = state.consecutiveRejections >= 4;

  if (bot->faction == Faction::Spy) {
    if (isLastChance) return false;  // tenta forçar a 5ª rejeição
    Knowledge knowledge = knowledgeFor(*bot, state.players);
    std::vector<int> spyIds;
    spyIds.push_back(botId);
    for (const KnownPlayer& known : knowledge.known) spyIds.push_back(known.id);
    int knownSpiesOnTeam = 0;
    for (int id : state.proposedTeam) {
      if (idInList(spyIds, id)) knownSpiesOnTeam += 1;
    }
    if (knownSpiesOnTeam > 0) {
      MissionConfig cfg;
      if (currentMissionConfig(state, cfg) && cfg.failsRequired > 1 &&
          knownSpiesOnTeam < cfg.failsRequired) {
        return rng01(rng) < 0.3;  // 1 espião só não derruba: costuma rejeitar
      }
      return true;
    }
    return state.missionIndex == 0 && rng01(rng) < 0.35;  // blefe na M1
  }

  if (isLastChance) return true;  // Resistência aprova p/ não perder
  std::vector<double> scores = botSuspicionScores(state, botId);
  double maxSuspicion = 0.0;
  for (int id : state.proposedTeam) {
    if (id >= 0 && id < playerCount(state)) {
      maxSuspicion = std::max(maxSuspicion, scores[static_cast<size_t>(id)]);
    }
  }
  if (bot->role == Role::Commander) {
    if (maxSuspicion >= 0.9) {
      return state.missionIndex == 0 && rng01(rng) < 0.1;
    }
    return true;
  }
  if (state.missionIndex == 0) {
    return idInList(state.proposedTeam, botId) || rng01(rng) < 0.65;
  }
  return maxSuspicion < 0.55;
}

// true = carta de Sucesso. alreadyPlannedSabotages = sabotagens já
// planejadas por outros bots nesta missão; cartas já submetidas (humanos
// inclusive) também contam — vale o maior dos dois, nunca a soma.
inline bool botMissionCard(const GameState& state, int botId, std::mt19937& rng,
                           int alreadyPlannedSabotages = 0) {
  const Player* bot = findPlayer(state, botId);
  if (!bot || bot->faction == Faction::Resistance) return true;
  MissionConfig cfg;
  if (!currentMissionConfig(state, cfg)) return true;
  int covered = std::max(alreadyPlannedSabotages, submittedSabotages(state));
  if (covered >= cfg.failsRequired) return true;  // já caiu: não se entregar
  // Furtividade na missão 1: 50% de sucesso p/ ganhar confiança.
  if (state.missionIndex == 0 && state.resistanceScore < 2 && rng01(rng) < 0.5) {
    return true;
  }
  return false;
}

// Quem mais rejeitou equipes com espiões CONHECIDOS do Assassino (o Cego
// não conta) e aprovou equipes limpas é o provável Comandante.
inline int botAssassinationTarget(const GameState& state, int botId,
                                  std::mt19937& rng) {
  const Player* bot = findPlayer(state, botId);
  if (!bot) return -1;
  std::vector<int> resistanceIds;
  for (const Player& p : state.players) {
    if (p.faction == Faction::Resistance) resistanceIds.push_back(p.id);
  }
  if (resistanceIds.empty()) return -1;

  Knowledge knowledge = knowledgeFor(*bot, state.players);
  std::vector<int> spyIds;
  spyIds.push_back(botId);
  for (const KnownPlayer& known : knowledge.known) spyIds.push_back(known.id);

  std::vector<double> signal(state.players.size(), 0.0);
  for (int id : resistanceIds) signal[static_cast<size_t>(id)] = rng01(rng) * 0.2;
  for (const HistoryEntry& entry : state.history) {
    bool teamHasSpy = false;
    for (int id : entry.teamIds) {
      if (idInList(spyIds, id)) teamHasSpy = true;
    }
    for (int id : entry.rejecterIds) {
      if (id >= 0 && id < playerCount(state) && teamHasSpy &&
          state.players[static_cast<size_t>(id)].faction == Faction::Resistance) {
        signal[static_cast<size_t>(id)] += 1.0;
      }
    }
    for (int id : entry.approverIds) {
      if (id >= 0 && id < playerCount(state) && !teamHasSpy &&
          state.players[static_cast<size_t>(id)].faction == Faction::Resistance) {
        signal[static_cast<size_t>(id)] += 0.5;
      }
    }
  }
  int best = resistanceIds[0];
  for (int id : resistanceIds) {
    if (signal[static_cast<size_t>(id)] > signal[static_cast<size_t>(best)]) {
      best = id;
    }
  }
  return best;
}

// ---------------------------------------------------------- save/load
// Formato "TR1": linhas chave=valor; listas separadas por vírgula; nomes
// com escape %XX. deserialize valida faixas/coerência básica e só atribui
// em `out` se tudo passar.
namespace detail {

inline std::string escapeName(const std::string& name) {
  const char* hex = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : name) {
    bool safe = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                (c >= '0' && c <= '9') || c == ' ' || c == '-' || c == '.' ||
                c == '_' || c >= 0x80;
    if (safe) {
      out += static_cast<char>(c);
    } else {
      out += '%';
      out += hex[(c >> 4) & 0xF];
      out += hex[c & 0xF];
    }
  }
  return out;
}

inline bool unescapeName(const std::string& text, std::string& out) {
  out.clear();
  for (size_t i = 0; i < text.size(); ++i) {
    if (text[i] != '%') {
      out += text[i];
      continue;
    }
    if (i + 2 >= text.size()) return false;
    auto nibble = [](char c) -> int {
      if (c >= '0' && c <= '9') return c - '0';
      if (c >= 'A' && c <= 'F') return c - 'A' + 10;
      if (c >= 'a' && c <= 'f') return c - 'a' + 10;
      return -1;
    };
    int hi = nibble(text[i + 1]);
    int lo = nibble(text[i + 2]);
    if (hi < 0 || lo < 0) return false;
    out += static_cast<char>((hi << 4) | lo);
    i += 2;
  }
  return true;
}

inline bool parseInt(const std::string& text, int& out) {
  if (text.empty() || text.size() > 10) return false;
  size_t i = 0;
  bool negative = false;
  if (text[0] == '-') {
    negative = true;
    i = 1;
    if (text.size() == 1) return false;
  }
  long value = 0;
  for (; i < text.size(); ++i) {
    if (text[i] < '0' || text[i] > '9') return false;
    value = value * 10 + (text[i] - '0');
    if (value > 100000000L) return false;
  }
  out = static_cast<int>(negative ? -value : value);
  return true;
}

inline std::string joinInts(const std::vector<int>& list) {
  std::string out;
  for (size_t i = 0; i < list.size(); ++i) {
    if (i > 0) out += ',';
    out += std::to_string(list[i]);
  }
  return out;
}

inline bool splitInts(const std::string& text, std::vector<int>& out) {
  out.clear();
  if (text.empty()) return true;
  size_t start = 0;
  while (start <= text.size()) {
    size_t comma = text.find(',', start);
    std::string part = text.substr(
        start, comma == std::string::npos ? std::string::npos : comma - start);
    int value = 0;
    if (!parseInt(part, value)) return false;
    out.push_back(value);
    if (comma == std::string::npos) break;
    start = comma + 1;
  }
  return true;
}

inline bool validIdList(const std::vector<int>& list, int n, bool unique) {
  for (size_t i = 0; i < list.size(); ++i) {
    if (list[i] < 0 || list[i] >= n) return false;
    if (unique) {
      for (size_t j = i + 1; j < list.size(); ++j) {
        if (list[i] == list[j]) return false;
      }
    }
  }
  return true;
}

}  // namespace detail

inline std::string serialize(const GameState& state) {
  std::string out = "TR1\n";
  auto line = [&out](const char* key, const std::string& value) {
    out += key;
    out += '=';
    out += value;
    out += '\n';
  };
  auto num = [&line](const char* key, int value) {
    line(key, std::to_string(value));
  };
  num("phase", static_cast<int>(state.phase));
  num("mode", static_cast<int>(state.mode));
  num("opts", (state.roleOptions.bodyguard ? 1 : 0) |
                  (state.roleOptions.falseCommander ? 2 : 0) |
                  (state.roleOptions.deepCover ? 4 : 0) |
                  (state.roleOptions.blindSpy ? 8 : 0));
  num("players", playerCount(state));
  for (const Player& p : state.players) {
    std::string key = "p" + std::to_string(p.id);
    line(key.c_str(),
         std::to_string(p.familyId) + "," + std::to_string(static_cast<int>(p.role)) +
             "," + (p.isBot ? "1" : "0") + "," + (p.hasSeenRole ? "1" : "0") +
             "," + std::to_string(p.lastVote) + "," + detail::escapeName(p.name));
  }
  num("leader", state.leaderIndex);
  num("mission", state.missionIndex);
  num("rscore", state.resistanceScore);
  num("sscore", state.spyScore);
  num("rejections", state.consecutiveRejections);
  line("team", detail::joinInts(state.proposedTeam));
  line("revealq", detail::joinInts(state.revealQueue));
  num("revealc", state.revealCursor);
  line("votes", detail::joinInts(state.votes));
  num("banner", state.voteBannerActive ? 1 : 0);
  num("hasvote", state.hasLastVoteResult ? 1 : 0);
  if (state.hasLastVoteResult) {
    const VoteResult& v = state.lastVoteResult;
    line("vote", std::to_string(v.missionNumber) + "," +
                     std::to_string(v.leaderId) + "," + (v.approved ? "1" : "0") +
                     ";" + detail::joinInts(v.teamIds) + ";" +
                     detail::joinInts(v.approverIds) + ";" +
                     detail::joinInts(v.rejecterIds));
  }
  line("mqueue", detail::joinInts(state.missionQueue));
  line("mcards", detail::joinInts(state.missionCards));
  line("mreveal", detail::joinInts(state.missionRevealCards));
  num("msabotages", state.missionRevealSabotages);
  num("mfails", state.missionRevealFailsRequired);
  num("moutcome", static_cast<int>(state.missionRevealOutcome));
  for (int i = 0; i < 5 && i < static_cast<int>(state.missionResults.size()); ++i) {
    const MissionResult& r = state.missionResults[static_cast<size_t>(i)];
    if (!r.completed) continue;
    std::string key = "result" + std::to_string(i);
    line(key.c_str(),
         std::to_string(r.sabotageCount) + "," +
             std::to_string(static_cast<int>(r.outcome)) + ";" +
             detail::joinInts(r.teamIds));
  }
  num("assassin", state.assassinId);
  num("target", state.assassinationTargetId);
  num("hit", state.assassinationHitCommander);
  num("haswinner", state.hasWinner ? 1 : 0);
  num("winner", static_cast<int>(state.winner));
  num("winreason", static_cast<int>(state.winReason));
  num("history", static_cast<int>(state.history.size()));
  for (size_t i = 0; i < state.history.size(); ++i) {
    const HistoryEntry& h = state.history[i];
    std::string key = "h" + std::to_string(i);
    line(key.c_str(),
         std::to_string(h.missionNumber) + "," + std::to_string(h.leaderId) +
             "," + (h.approved ? "1" : "0") + "," +
             (h.hasMissionOutcome ? "1" : "0") + "," +
             std::to_string(static_cast<int>(h.missionOutcome)) + "," +
             std::to_string(h.sabotageCount) + ";" + detail::joinInts(h.teamIds) +
             ";" + detail::joinInts(h.approverIds) + ";" +
             detail::joinInts(h.rejecterIds));
  }
  return out;
}

inline bool deserialize(const std::string& text, GameState& out) {
  if (text.size() > 256 * 1024) return false;  // save real tem poucos KB
  // Coleta chave=valor; chave duplicada ou linha ruim rejeita (antes a
  // ultima ocorrencia vencia em silencio).
  std::vector<std::pair<std::string, std::string>> entries;
  size_t start = 0;
  bool firstLine = true;
  while (start <= text.size()) {
    size_t newline = text.find('\n', start);
    std::string raw = text.substr(
        start, newline == std::string::npos ? std::string::npos : newline - start);
    if (!raw.empty() && raw.back() == '\r') raw.pop_back();
    if (firstLine) {
      if (raw != "TR1") return false;
      firstLine = false;
    } else if (!raw.empty()) {
      size_t eq = raw.find('=');
      if (eq == std::string::npos || eq == 0) return false;
      for (const std::pair<std::string, std::string>& e : entries)
        if (e.first == raw.substr(0, eq)) return false;
      entries.push_back({raw.substr(0, eq), raw.substr(eq + 1)});
    }
    if (newline == std::string::npos) break;
    start = newline + 1;
  }
  if (firstLine) return false;

  auto get = [&entries](const std::string& key, std::string& value) -> bool {
    bool found = false;
    for (const std::pair<std::string, std::string>& e : entries) {
      if (e.first == key) {
        value = e.second;
        found = true;
      }
    }
    return found;
  };
  auto getInt = [&get](const std::string& key, int& value) -> bool {
    std::string raw;
    return get(key, raw) && detail::parseInt(raw, value);
  };
  auto getList = [&get](const std::string& key, std::vector<int>& value) -> bool {
    std::string raw;
    return get(key, raw) && detail::splitInts(raw, value);
  };
  auto splitSemi = [](const std::string& raw, std::vector<std::string>& parts) {
    parts.clear();
    size_t s = 0;
    while (s <= raw.size()) {
      size_t semi = raw.find(';', s);
      parts.push_back(raw.substr(
          s, semi == std::string::npos ? std::string::npos : semi - s));
      if (semi == std::string::npos) break;
      s = semi + 1;
    }
  };

  GameState state;
  int phase = 0, mode = 0, opts = 0, n = 0;
  if (!getInt("phase", phase) || phase < 0 ||
      phase > static_cast<int>(Phase::GameOver)) return false;
  if (!getInt("mode", mode) || (mode != 0 && mode != 1)) return false;
  if (!getInt("opts", opts) || opts < 0 || opts > 15) return false;
  if (!getInt("players", n) || n < 5 || n > 10) return false;
  state.phase = static_cast<Phase>(phase);
  state.mode = static_cast<Mode>(mode);
  state.roleOptions.bodyguard = (opts & 1) != 0;
  state.roleOptions.falseCommander = (opts & 2) != 0;
  state.roleOptions.deepCover = (opts & 4) != 0;
  state.roleOptions.blindSpy = (opts & 8) != 0;

  // Jogadores + deck coerente com modo/opções (fora de Title/Setup os
  // papéis já foram sorteados; em Title/Setup o deck também é aceito).
  std::vector<int> roleCounts(8, 0);
  bool familySeen[kFamilyRosterSize] = {false};
  for (int i = 0; i < n; ++i) {
    std::string raw;
    if (!get("p" + std::to_string(i), raw)) return false;
    // familyId,role,isBot,hasSeen,lastVote,nome(escapado, sem vírgula crua)
    std::vector<std::string> parts;
    size_t s = 0;
    for (int part = 0; part < 5; ++part) {
      size_t comma = raw.find(',', s);
      if (comma == std::string::npos) return false;
      parts.push_back(raw.substr(s, comma - s));
      s = comma + 1;
    }
    parts.push_back(raw.substr(s));
    int familyId = 0, role = 0, isBot = 0, hasSeen = 0, lastVote = 0;
    if (!detail::parseInt(parts[0], familyId) || familyId < 0 ||
        familyId >= kFamilyRosterSize || familySeen[familyId]) return false;
    familySeen[familyId] = true;  // mesmo primo 2x na mesa: save invalido
    if (!detail::parseInt(parts[1], role) || role < 0 || role > 7) return false;
    if (!detail::parseInt(parts[2], isBot) || (isBot != 0 && isBot != 1)) return false;
    if (!detail::parseInt(parts[3], hasSeen) || (hasSeen != 0 && hasSeen != 1)) return false;
    if (!detail::parseInt(parts[4], lastVote) || lastVote < -1 || lastVote > 1) return false;
    Player p;
    p.id = i;
    p.familyId = familyId;
    if (!detail::unescapeName(parts[5], p.name) || !validPlayerName(p.name))
      return false;
    p.role = static_cast<Role>(role);
    p.faction = factionOf(p.role);
    p.isBot = isBot == 1;
    p.hasSeenRole = hasSeen == 1;
    p.lastVote = lastVote;
    roleCounts[static_cast<size_t>(role)] += 1;
    state.players.push_back(p);
  }
  {
    std::vector<Role> deck;
    if (!buildRoleDeck(n, state.mode, state.roleOptions, deck)) return false;
    std::vector<int> expected(8, 0);
    for (Role r : deck) expected[static_cast<size_t>(r)] += 1;
    if (expected != roleCounts) return false;
    // Opções salvas já reconciliadas.
    if (!(reconcileRoleOptions(n, state.mode, state.roleOptions).options ==
          state.roleOptions)) return false;
  }

  int value = 0;
  if (!getInt("leader", state.leaderIndex) || state.leaderIndex < 0 ||
      state.leaderIndex >= n) return false;
  if (!getInt("mission", state.missionIndex) || state.missionIndex < 0 ||
      state.missionIndex > 4) return false;
  if (!getInt("rscore", state.resistanceScore) || state.resistanceScore < 0 ||
      state.resistanceScore > 3) return false;
  if (!getInt("sscore", state.spyScore) || state.spyScore < 0 ||
      state.spyScore > 3) return false;
  if (!getInt("rejections", state.consecutiveRejections) ||
      state.consecutiveRejections < 0 || state.consecutiveRejections > 5) return false;
  if (!getList("team", state.proposedTeam) ||
      !detail::validIdList(state.proposedTeam, n, true)) return false;
  MissionConfig cfg;
  if (!missionConfig(n, state.missionIndex, cfg)) return false;
  if (static_cast<int>(state.proposedTeam.size()) > cfg.teamSize) return false;
  if (!getList("revealq", state.revealQueue) ||
      !detail::validIdList(state.revealQueue, n, true)) return false;
  if (!getInt("revealc", state.revealCursor) || state.revealCursor < 0 ||
      state.revealCursor > static_cast<int>(state.revealQueue.size())) return false;
  if (!getList("votes", state.votes)) return false;
  if (!state.votes.empty() && static_cast<int>(state.votes.size()) != n) return false;
  for (int v : state.votes) {
    if (v < -1 || v > 1) return false;
  }
  if (!getInt("banner", value) || (value != 0 && value != 1)) return false;
  state.voteBannerActive = value == 1;
  if (!getInt("hasvote", value) || (value != 0 && value != 1)) return false;
  state.hasLastVoteResult = value == 1;
  if (state.hasLastVoteResult) {
    std::string raw;
    if (!get("vote", raw)) return false;
    std::vector<std::string> parts;
    splitSemi(raw, parts);
    if (parts.size() != 4) return false;
    std::vector<int> head;
    if (!detail::splitInts(parts[0], head) || head.size() != 3) return false;
    VoteResult& v = state.lastVoteResult;
    v.missionNumber = head[0];
    v.leaderId = head[1];
    if (v.missionNumber < 1 || v.missionNumber > 5 || v.leaderId < 0 ||
        v.leaderId >= n || (head[2] != 0 && head[2] != 1)) return false;
    v.approved = head[2] == 1;
    if (!detail::splitInts(parts[1], v.teamIds) ||
        !detail::validIdList(v.teamIds, n, true)) return false;
    if (!detail::splitInts(parts[2], v.approverIds) ||
        !detail::validIdList(v.approverIds, n, true)) return false;
    if (!detail::splitInts(parts[3], v.rejecterIds) ||
        !detail::validIdList(v.rejecterIds, n, true)) return false;
    if (static_cast<int>(v.approverIds.size() + v.rejecterIds.size()) != n) return false;
    for (int id : v.approverIds)
      if (idInList(v.rejecterIds, id)) return false;  // particao, nao sobreposicao
    MissionConfig voteCfg;
    if (!missionConfig(n, v.missionNumber - 1, voteCfg) ||
        static_cast<int>(v.teamIds.size()) != voteCfg.teamSize) return false;
    v.approvals = static_cast<int>(v.approverIds.size());
    v.rejections = static_cast<int>(v.rejecterIds.size());
    if (v.approved != (v.approvals > v.rejections)) return false;
  }
  if (!getList("mqueue", state.missionQueue) ||
      !detail::validIdList(state.missionQueue, n, true)) return false;
  if (!getList("mcards", state.missionCards)) return false;
  if (state.missionCards.size() != state.missionQueue.size()) return false;
  for (size_t i = 0; i < state.missionCards.size(); ++i) {
    int card = state.missionCards[i];
    if (card < -1 || card > 1) return false;
    if (card == 0 &&
        state.players[static_cast<size_t>(state.missionQueue[i])].faction ==
            Faction::Resistance) return false;
  }
  if (!getList("mreveal", state.missionRevealCards)) return false;
  for (int card : state.missionRevealCards) {
    if (card != 0 && card != 1) return false;
  }
  if (!getInt("msabotages", state.missionRevealSabotages) ||
      state.missionRevealSabotages < 0 || state.missionRevealSabotages > 5) return false;
  if (!getInt("mfails", state.missionRevealFailsRequired) ||
      (state.missionRevealFailsRequired != 1 &&
       state.missionRevealFailsRequired != 2)) return false;
  if (!getInt("moutcome", value) || (value != 0 && value != 1)) return false;
  state.missionRevealOutcome = static_cast<Faction>(value);

  state.missionResults.assign(5, MissionResult());
  int resistanceWins = 0, spyWins = 0;
  for (int i = 0; i < 5; ++i) {
    std::string raw;
    if (!get("result" + std::to_string(i), raw)) continue;
    std::vector<std::string> parts;
    splitSemi(raw, parts);
    if (parts.size() != 2) return false;
    std::vector<int> head;
    if (!detail::splitInts(parts[0], head) || head.size() != 2) return false;
    MissionConfig missionCfg;
    if (!missionConfig(n, i, missionCfg)) return false;
    MissionResult& r = state.missionResults[static_cast<size_t>(i)];
    if (!detail::splitInts(parts[1], r.teamIds) ||
        !detail::validIdList(r.teamIds, n, true) ||
        static_cast<int>(r.teamIds.size()) != missionCfg.teamSize) return false;
    if (head[0] < 0 || head[0] > missionCfg.teamSize) return false;
    if (head[1] != 0 && head[1] != 1) return false;
    r.completed = true;
    r.missionNumber = i + 1;
    r.sabotageCount = head[0];
    r.outcome = static_cast<Faction>(head[1]);
    Faction expected = r.sabotageCount >= missionCfg.failsRequired
                           ? Faction::Spy
                           : Faction::Resistance;
    if (r.outcome != expected) return false;
    if (r.outcome == Faction::Resistance) resistanceWins += 1;
    else spyWins += 1;
  }
  // Placar precisa bater com os resultados gravados (exceto na revelação,
  // em que o resultado atual ainda não entrou no placar — mas ele também
  // ainda não está em missionResults, então a igualdade vale sempre).
  if (state.resistanceScore != resistanceWins || state.spyScore != spyWins) {
    return false;
  }

  if (!getInt("assassin", state.assassinId) || state.assassinId < -1 ||
      state.assassinId >= n) return false;
  if (!getInt("target", state.assassinationTargetId) ||
      state.assassinationTargetId < -1 || state.assassinationTargetId >= n) return false;
  if (!getInt("hit", state.assassinationHitCommander) ||
      state.assassinationHitCommander < -1 ||
      state.assassinationHitCommander > 1) return false;
  if (!getInt("haswinner", value) || (value != 0 && value != 1)) return false;
  state.hasWinner = value == 1;
  if (!getInt("winner", value) || (value != 0 && value != 1)) return false;
  state.winner = static_cast<Faction>(value);
  if (!getInt("winreason", value) || value < 0 ||
      value > static_cast<int>(WinReason::AssassinationMissed)) return false;
  state.winReason = static_cast<WinReason>(value);
  if (state.hasWinner != (state.phase == Phase::GameOver)) return false;

  int historyCount = 0;
  if (!getInt("history", historyCount) || historyCount < 0 || historyCount > 200) {
    return false;
  }
  for (int i = 0; i < historyCount; ++i) {
    std::string raw;
    if (!get("h" + std::to_string(i), raw)) return false;
    std::vector<std::string> parts;
    splitSemi(raw, parts);
    if (parts.size() != 4) return false;
    std::vector<int> head;
    if (!detail::splitInts(parts[0], head) || head.size() != 6) return false;
    HistoryEntry h;
    h.missionNumber = head[0];
    h.leaderId = head[1];
    if (h.missionNumber < 1 || h.missionNumber > 5 || h.leaderId < 0 ||
        h.leaderId >= n) return false;
    if ((head[2] != 0 && head[2] != 1) || (head[3] != 0 && head[3] != 1) ||
        (head[4] != 0 && head[4] != 1) || head[5] < -1 || head[5] > 5) return false;
    h.approved = head[2] == 1;
    h.hasMissionOutcome = head[3] == 1;
    h.missionOutcome = static_cast<Faction>(head[4]);
    h.sabotageCount = head[5];
    if (h.hasMissionOutcome && !h.approved) return false;
    if (!detail::splitInts(parts[1], h.teamIds) ||
        !detail::validIdList(h.teamIds, n, true)) return false;
    if (!detail::splitInts(parts[2], h.approverIds) ||
        !detail::validIdList(h.approverIds, n, true)) return false;
    if (!detail::splitInts(parts[3], h.rejecterIds) ||
        !detail::validIdList(h.rejecterIds, n, true)) return false;
    if (static_cast<int>(h.approverIds.size() + h.rejecterIds.size()) != n) return false;
    for (int id : h.approverIds)
      if (idInList(h.rejecterIds, id)) return false;
    MissionConfig histCfg;
    if (!missionConfig(n, h.missionNumber - 1, histCfg) ||
        static_cast<int>(h.teamIds.size()) != histCfg.teamSize) return false;
    if (h.hasMissionOutcome) {
      if (h.sabotageCount < 0 || h.sabotageCount > histCfg.teamSize) return false;
      Faction expected = h.sabotageCount >= histCfg.failsRequired
                             ? Faction::Spy : Faction::Resistance;
      if (h.missionOutcome != expected) return false;
    } else if (h.sabotageCount != -1) return false;
    if (h.approved != (h.approverIds.size() > h.rejecterIds.size())) return false;
    state.history.push_back(h);
  }

  // ---- coerencia de fase (save adulterado/corrompido nao entra no jogo) ----
  // Invariantes do fluxo real (startMatch..assassinate). Campos "velhos"
  // que o fluxo nao limpa (mreveal/mqueue apos a missao) so sao cobrados
  // na fase em que sao o estado vivo.
  {
    const Phase ph = state.phase;
    if (ph == Phase::Title || ph == Phase::Setup) return false;

    // Revelacao: fila = humanos em ordem de assento, cursor dentro dela.
    std::vector<int> humans;
    for (const Player& pl : state.players)
      if (!pl.isBot) humans.push_back(pl.id);
    if (state.revealQueue != humans) return false;
    if (ph == Phase::RoleReveal) {
      if (humans.empty() ||
          state.revealCursor >= static_cast<int>(humans.size())) return false;
      for (int i = 0; i < static_cast<int>(humans.size()); ++i) {
        bool seen = state.players[static_cast<size_t>(humans[static_cast<size_t>(i)])].hasSeenRole;
        if (seen != (i < state.revealCursor)) return false;
      }
      for (const Player& pl : state.players)
        if (pl.isBot && !pl.hasSeenRole) return false;
      if (!state.proposedTeam.empty() || !state.votes.empty() ||
          state.hasLastVoteResult || state.voteBannerActive ||
          !state.missionQueue.empty() || !state.history.empty() ||
          state.missionIndex != 0 || state.resistanceScore != 0 ||
          state.spyScore != 0 || state.consecutiveRejections != 0)
        return false;
    } else {
      if (state.revealCursor != static_cast<int>(humans.size())) return false;
      for (const Player& pl : state.players)
        if (!pl.hasSeenRole) return false;
    }

    // Resultados contiguos desde a missao 1; placar ja conferido acima.
    int completed = 0;
    while (completed < 5 &&
           state.missionResults[static_cast<size_t>(completed)].completed)
      completed += 1;
    for (int i = completed; i < 5; ++i)
      if (state.missionResults[static_cast<size_t>(i)].completed) return false;
    // missionIndex aponta a missao viva; so no fim (Assassination/GameOver
    // por 3 pontos) o ultimo resultado ja entrou sem avancar o indice.
    bool terminalScore = state.resistanceScore >= 3 || state.spyScore >= 3;
    if (completed == state.missionIndex + 1) {
      if (!terminalScore ||
          (ph != Phase::Assassination && ph != Phase::GameOver)) return false;
    } else if (completed != state.missionIndex) return false;
    if (terminalScore && ph != Phase::Assassination && ph != Phase::GameOver)
      return false;
    if (state.resistanceScore >= 3 && state.spyScore >= 3) return false;

    // Banner so existe com resultado de voto, na fase de votacao.
    if (state.voteBannerActive &&
        (ph != Phase::TeamVote || !state.hasLastVoteResult)) return false;

    // Equipe proposta: cheia da votacao em diante; parcial so propondo.
    if (ph == Phase::TeamVote || ph == Phase::MissionExecution ||
        ph == Phase::MissionReveal || ph == Phase::Assassination ||
        ph == Phase::GameOver) {
      if (static_cast<int>(state.proposedTeam.size()) != cfg.teamSize)
        return false;
    }

    // Votos: tamanho da mesa quando existem; na votacao, sempre existem.
    if (ph == Phase::TeamVote &&
        static_cast<int>(state.votes.size()) != n) return false;
    if (ph == Phase::TeamVote && !state.voteBannerActive &&
        state.hasLastVoteResult) return false;  // confirmTeam limpa
    if (state.hasLastVoteResult) {
      const VoteResult& v = state.lastVoteResult;
      if (state.history.empty()) return false;
      const HistoryEntry& last = state.history.back();
      if (v.missionNumber != last.missionNumber || v.leaderId != last.leaderId ||
          v.teamIds != last.teamIds || v.approverIds != last.approverIds ||
          v.rejecterIds != last.rejecterIds || v.approved != last.approved)
        return false;
      // Votos gravados batem com a particao aprovou/rejeitou.
      if (static_cast<int>(state.votes.size()) != n) return false;
      for (int id : v.approverIds)
        if (state.votes[static_cast<size_t>(id)] != 1) return false;
      for (int id : v.rejecterIds)
        if (state.votes[static_cast<size_t>(id)] != 0) return false;
      if (ph == Phase::TeamVote || ph == Phase::MissionExecution ||
          ph == Phase::MissionReveal) {
        if (v.missionNumber != state.missionIndex + 1 ||
            v.leaderId != state.leaderIndex ||
            v.teamIds != state.proposedTeam) return false;
      }
      if ((ph == Phase::MissionExecution || ph == Phase::MissionReveal ||
           ph == Phase::Assassination) && !v.approved) return false;
    }
    // lastVote de cada jogador = ultimo voto do historico (ou -1 sem ele).
    for (const Player& pl : state.players) {
      int expected = -1;
      if (!state.history.empty())
        expected = idInList(state.history.back().approverIds, pl.id) ? 1 : 0;
      if (pl.lastVote != expected) return false;
    }

    // Historico: missoes em sequencia, desfechos casam com os resultados,
    // no maximo 1 aprovada aguardando missao (e ela e a ultima).
    int outcomeIdx = 0, pendingApproved = 0;
    for (size_t i = 0; i < state.history.size(); ++i) {
      const HistoryEntry& h = state.history[i];
      if (i == 0 && h.missionNumber != 1) return false;
      if (i > 0) {
        const HistoryEntry& prev = state.history[i - 1];
        int expectedMission = prev.missionNumber +
            ((prev.approved && prev.hasMissionOutcome) ? 1 : 0);
        if (h.missionNumber != expectedMission) return false;
      }
      if (h.approved && h.hasMissionOutcome) {
        if (outcomeIdx >= completed) return false;
        const MissionResult& r =
            state.missionResults[static_cast<size_t>(outcomeIdx)];
        if (h.missionNumber != outcomeIdx + 1 || h.teamIds != r.teamIds ||
            h.sabotageCount != r.sabotageCount ||
            h.missionOutcome != r.outcome) return false;
        outcomeIdx += 1;
      } else if (h.approved) {
        pendingApproved += 1;
        if (i + 1 != state.history.size()) return false;
        if (ph != Phase::MissionExecution && ph != Phase::MissionReveal &&
            !(ph == Phase::TeamVote && state.voteBannerActive)) return false;
        if (h.missionNumber != state.missionIndex + 1 ||
            h.teamIds != state.proposedTeam) return false;
      }
    }
    if (outcomeIdx != completed || pendingApproved > 1) return false;
    // Rejeicoes seguidas = rabo de rejeitadas do historico.
    int trailingRejected = 0;
    for (int i = static_cast<int>(state.history.size()) - 1; i >= 0; --i) {
      if (state.history[static_cast<size_t>(i)].approved) break;
      trailingRejected += 1;
    }
    if (trailingRejected != state.consecutiveRejections) return false;
    if (state.consecutiveRejections >= 5 && ph != Phase::GameOver) return false;

    // Missao viva: fila == equipe proposta (mesma ordem), tamanho da missao.
    if (ph == Phase::MissionExecution || ph == Phase::MissionReveal) {
      if (state.missionQueue != state.proposedTeam ||
          static_cast<int>(state.missionQueue.size()) != cfg.teamSize)
        return false;
    }
    if (ph == Phase::MissionReveal) {
      if (!allMissionCardsIn(state)) return false;
      if (static_cast<int>(state.missionRevealCards.size()) != cfg.teamSize)
        return false;
      std::vector<int> a = state.missionCards, b = state.missionRevealCards;
      std::sort(a.begin(), a.end());
      std::sort(b.begin(), b.end());
      if (a != b) return false;  // revelacao e as cartas, embaralhadas
      int sabotages = 0;
      for (int card : state.missionRevealCards)
        if (card == 0) sabotages += 1;
      if (state.missionRevealSabotages != sabotages ||
          state.missionRevealFailsRequired != cfg.failsRequired) return false;
      Faction expected = sabotages >= cfg.failsRequired ? Faction::Spy
                                                         : Faction::Resistance;
      if (state.missionRevealOutcome != expected) return false;
    }

    // Assassinato / fim de jogo.
    int assassinRoleId = -1;
    for (const Player& pl : state.players)
      if (pl.role == Role::Assassin) assassinRoleId = pl.id;
    if (ph == Phase::Assassination) {
      if (state.mode != Mode::Complete || state.resistanceScore != 3 ||
          state.spyScore >= 3 || state.assassinId != assassinRoleId ||
          assassinRoleId < 0 || state.assassinationTargetId != -1 ||
          state.assassinationHitCommander != -1 || state.hasWinner)
        return false;
    } else if (ph == Phase::GameOver) {
      switch (state.winReason) {
        case WinReason::FiveRejections:
          if (state.winner != Faction::Spy ||
              state.consecutiveRejections < 5 || terminalScore) return false;
          break;
        case WinReason::ThreeSabotagedMissions:
          if (state.winner != Faction::Spy || state.spyScore != 3) return false;
          break;
        case WinReason::ThreeSuccessfulMissions:
          if (state.winner != Faction::Resistance ||
              state.resistanceScore != 3 || state.mode != Mode::Classic)
            return false;
          break;
        case WinReason::CommanderAssassinated:
        case WinReason::AssassinationMissed: {
          if (state.mode != Mode::Complete || state.resistanceScore != 3 ||
              state.assassinId != assassinRoleId || assassinRoleId < 0)
            return false;
          const Player* target = findPlayer(state, state.assassinationTargetId);
          if (!target || target->faction != Faction::Resistance) return false;
          bool hit = target->role == Role::Commander;
          if (state.assassinationHitCommander != (hit ? 1 : 0)) return false;
          if (hit != (state.winReason == WinReason::CommanderAssassinated))
            return false;
          if (state.winner != (hit ? Faction::Spy : Faction::Resistance))
            return false;
          break;
        }
        default: return false;
      }
      if (state.winReason != WinReason::CommanderAssassinated &&
          state.winReason != WinReason::AssassinationMissed &&
          (state.assassinationTargetId != -1 ||
           state.assassinationHitCommander != -1 || state.assassinId != -1))
        return false;
    } else {
      if (state.assassinId != -1 || state.assassinationTargetId != -1 ||
          state.assassinationHitCommander != -1 || state.hasWinner ||
          state.winReason != WinReason::None) return false;
    }
  }

  out = state;
  return true;
}

}  // namespace game
