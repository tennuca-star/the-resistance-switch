'use strict';
(function() {
// === src/core/rules.js ===
const FAMILY_ROSTER = Object.freeze([
  'Thiago',
  'Bruna 1',
  'Bruna 2',
  'Yasmin',
  'Caio',
  'Jennifer',
  'Letícia',
  'Mateus',
  'João',
  'Fernanda',
  'Lara',
  'Israel',
  'Juliane',
  'Louro',
  'Nana',
  'Igor',
  'Luana',
  'Luan',
]);

const FACTIONS = Object.freeze({
  RESISTANCE: 'RESISTANCE',
  SPY: 'SPY',
});

const MODES = Object.freeze({
  CLASSIC: 'CLASSIC',
  COMPLETE: 'COMPLETE',
});

const ROLES = Object.freeze({
  RESISTANCE: 'RESISTANCE',
  SPY: 'SPY',
  COMMANDER: 'COMMANDER',
  BODYGUARD: 'BODYGUARD',
  ASSASSIN: 'ASSASSIN',
  FALSE_COMMANDER: 'FALSE_COMMANDER',
  DEEP_COVER: 'DEEP_COVER',
  BLIND_SPY: 'BLIND_SPY',
});

const ROLE_META = Object.freeze({
  [ROLES.RESISTANCE]: Object.freeze({
    id: ROLES.RESISTANCE,
    name: 'Agente da Resistência',
    shortName: 'Resistência',
    faction: FACTIONS.RESISTANCE,
    color: '#0EA5E9',
    spriteKey: 'resistance_shield',
    summary: 'Descubra quem são os espiões e garanta 3 missões de sucesso.',
  }),
  [ROLES.SPY]: Object.freeze({
    id: ROLES.SPY,
    name: 'Espião',
    shortName: 'Espião',
    faction: FACTIONS.SPY,
    color: '#EF4444',
    spriteKey: 'spy_mask',
    summary: 'Sabote 3 missões ou force 5 rejeições seguidas sem ser descoberto.',
  }),
  [ROLES.COMMANDER]: Object.freeze({
    id: ROLES.COMMANDER,
    name: 'Comandante',
    shortName: 'Comandante',
    faction: FACTIONS.RESISTANCE,
    color: '#38BDF8',
    spriteKey: 'commander_star',
    summary: 'Você sabe quem são os espiões. Guie a Resistência sem entregar sua identidade ao Assassino!',
  }),
  [ROLES.BODYGUARD]: Object.freeze({
    id: ROLES.BODYGUARD,
    name: 'Guarda-Costas',
    shortName: 'Guarda-Costas',
    faction: FACTIONS.RESISTANCE,
    color: '#14B8A6',
    spriteKey: 'bodyguard_shield',
    summary: 'Proteja o Comandante verdadeiro e desmascare o Falso Comandante.',
  }),
  [ROLES.ASSASSIN]: Object.freeze({
    id: ROLES.ASSASSIN,
    name: 'Assassino',
    shortName: 'Assassino',
    faction: FACTIONS.SPY,
    color: '#F43F5E',
    spriteKey: 'assassin_crosshair',
    summary: 'Se a Resistência vencer 3 missões, você tem 1 tiro final para matar o Comandante e virar o jogo!',
  }),
  [ROLES.FALSE_COMMANDER]: Object.freeze({
    id: ROLES.FALSE_COMMANDER,
    name: 'Falso Comandante',
    shortName: 'Falso Cmd.',
    faction: FACTIONS.SPY,
    color: '#A855F7',
    spriteKey: 'false_commander',
    summary: 'Você aparece como se fosse o Comandante para o Guarda-Costas. Confunda a Resistência!',
  }),
  [ROLES.DEEP_COVER]: Object.freeze({
    id: ROLES.DEEP_COVER,
    name: 'Espião Infiltrado',
    shortName: 'Infiltrado',
    faction: FACTIONS.SPY,
    color: '#F97316',
    spriteKey: 'deep_cover',
    summary: 'Você é invisível para o Comandante, mas conhece seus aliados espiões.',
  }),
  [ROLES.BLIND_SPY]: Object.freeze({
    id: ROLES.BLIND_SPY,
    name: 'Espião Cego',
    shortName: 'Esp. Cego',
    faction: FACTIONS.SPY,
    color: '#EC4899',
    spriteKey: 'blind_spy',
    summary: 'Você não conhece os outros espiões (e eles não conhecem você), mas o Comandante sabe quem você é.',
  }),
});

function buildNightNarrationSteps(mode, rawOptions = DEFAULT_COMPLETE_ROLES) {
  const opts = { ...DEFAULT_COMPLETE_ROLES, ...(rawOptions || {}) };
  const steps = [
    {
      id: 'close_eyes',
      badge: 'PASSO 1 • TODOS',
      title: 'TODOS FECHEM OS OLHOS',
      script: 'Coloquem a mão fechada em punho na frente do corpo e mantenham os olhos bem fechados.',
      accent: '#FACC15',
      spriteKey: 'skull_alert',
    },
    {
      id: 'spies_wake',
      badge: 'PASSO 2 • ESPIÕES',
      title: opts.blindSpy ? 'ESPIÕES (EXCETO CEGO), ABRAM OS OLHOS' : 'ESPIÕES, ABRAM OS OLHOS',
      script: 'Olhem ao redor em silêncio e memorizem quem são seus aliados espiões. Depois fechem os olhos.',
      accent: '#EF4444',
      spriteKey: 'spy_mask',
    },
  ];

  if (mode === MODES.COMPLETE) {
    steps.push({
      id: 'commander_wake',
      badge: 'PASSO 3 • COMANDANTE',
      title: 'ESPIÕES LEVANTEM O POLEGAR — COMANDANTE ABRA OS OLHOS',
      script: opts.deepCover
        ? 'Espiões (exceto o Espião Infiltrado) levantem o polegar. Comandante, memorize os Espiões e feche os olhos.'
        : 'Todos os Espiões levantem o polegar. Comandante, abra os olhos, memorize os Espiões e depois feche os olhos.',
      accent: '#38BDF8',
      spriteKey: 'commander_star',
    });

    if (opts.bodyguard) {
      steps.push({
        id: 'bodyguard_wake',
        badge: 'PASSO 4 • GUARDA-COSTAS',
        title: opts.falseCommander
          ? 'GUARDA-COSTAS, ABRA OS OLHOS (COMANDANTE + FALSO COMANDANTE)'
          : 'GUARDA-COSTAS, ABRA OS OLHOS E VEJA O COMANDANTE',
        script: opts.falseCommander
          ? 'Comandante e Falso Comandante levantem o polegar. Guarda-Costas ("Salva-vidas"), veja os 2 candidatos — um é real e o outro é falso!'
          : 'Comandante levante o polegar. Guarda-Costas ("Salva-vidas"), reconheça o Comandante e depois feche os olhos.',
        accent: '#14B8A6',
        spriteKey: 'bodyguard_shield',
      });
    }
  }

  steps.push({
    id: 'everyone_wake',
    badge: 'FINAL • MESA LIBERADA',
    title: 'TODOS ABAIXEM OS POLEGARES E ABRAM OS OLHOS!',
    script: 'Todos já sabem suas identidades. A missão vai começar — que vença quem blefar melhor!',
    accent: '#22C55E',
    spriteKey: 'resistance_shield',
  });

  return steps;
}

const MISSION_TABLE = Object.freeze({
  5: Object.freeze({ resistance: 3, spies: 2, missions: [2, 3, 2, 3, 3], failsRequired: [1, 1, 1, 1, 1] }),
  6: Object.freeze({ resistance: 4, spies: 2, missions: [2, 3, 4, 3, 4], failsRequired: [1, 1, 1, 1, 1] }),
  7: Object.freeze({ resistance: 4, spies: 3, missions: [2, 3, 3, 4, 4], failsRequired: [1, 1, 1, 2, 1] }),
  8: Object.freeze({ resistance: 5, spies: 3, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] }),
  9: Object.freeze({ resistance: 6, spies: 3, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] }),
  10: Object.freeze({ resistance: 6, spies: 4, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] }),
});

const DEFAULT_COMPLETE_ROLES = Object.freeze({
  bodyguard: true,
  falseCommander: true,
  deepCover: false,
  blindSpy: false,
});

function shuffle(list, rng = Math.random) {
  const arr = list.slice();
  for (let i = arr.length - 1; i > 0; i--) {
    const j = Math.floor(rng() * (i + 1));
    [arr[i], arr[j]] = [arr[j], arr[i]];
  }
  return arr;
}

function getMissionConfig(playerCount, missionIndex) {
  const row = MISSION_TABLE[playerCount];
  if (!row) {
    throw new RangeError(`Contagem de jogadores inválida: ${playerCount} (use 5 a 10).`);
  }
  if (missionIndex < 0 || missionIndex >= row.missions.length) {
    throw new RangeError(`Índice de missão inválido: ${missionIndex} (use 0 a 4).`);
  }
  return {
    teamSize: row.missions[missionIndex],
    failsRequired: row.failsRequired[missionIndex],
  };
}

function reconcileRoleOptions(playerCount, mode, rawOptions = DEFAULT_COMPLETE_ROLES, preferredKey = null) {
  const row = MISSION_TABLE[playerCount];
  if (!row) {
    throw new RangeError(`Contagem de jogadores inválida: ${playerCount} (use 5 a 10).`);
  }
  const options = {
    bodyguard: Boolean(rawOptions?.bodyguard),
    falseCommander: Boolean(rawOptions?.falseCommander),
    deepCover: Boolean(rawOptions?.deepCover),
    blindSpy: Boolean(rawOptions?.blindSpy),
  };
  const warnings = [];

  if (mode !== MODES.COMPLETE) {
    return { options, warnings };
  }

  // Assassin always occupies 1 Spy slot in Mode 2.
  const maxExtraSpies = Math.max(0, row.spies - 1);
  // Priority order when trimming excess Spy roles: keep newly preferredKey first, then False Commander > Deep Cover > Blind Spy.
  const baseSpyKeys = ['falseCommander', 'deepCover', 'blindSpy'];
  const spyKeys = preferredKey && baseSpyKeys.includes(preferredKey)
    ? [preferredKey, ...baseSpyKeys.filter((k) => k !== preferredKey)]
    : baseSpyKeys;
  const activeSpies = spyKeys.filter((k) => options[k]);
  if (activeSpies.length > maxExtraSpies) {
    for (let i = activeSpies.length - 1; i >= maxExtraSpies; i--) {
      const removed = activeSpies[i];
      options[removed] = false;
      warnings.push(`Papel "${ROLE_META[keyToRole(removed)].shortName}" desativado pelo limite de ${row.spies} espiões.`);
    }
  }

  // Official 5-player balance rule: Bodyguard requires False Commander or Deep Cover.
  if (playerCount === 5 && options.bodyguard && !options.falseCommander && !options.deepCover) {
    if (options.blindSpy) {
      options.blindSpy = false;
    }
    options.falseCommander = true;
    warnings.push('Em 5 jogadores com Guarda-Costas, o Falso Comandante foi ativado para manter o equilíbrio.');
  }

  return { options, warnings };
}

function keyToRole(key) {
  if (key === 'falseCommander') return ROLES.FALSE_COMMANDER;
  if (key === 'deepCover') return ROLES.DEEP_COVER;
  if (key === 'blindSpy') return ROLES.BLIND_SPY;
  return ROLES.BODYGUARD;
}

function buildRoleDeck(playerCount, mode, rawOptions = DEFAULT_COMPLETE_ROLES) {
  const row = MISSION_TABLE[playerCount];
  if (!row) {
    throw new RangeError(`Contagem de jogadores inválida: ${playerCount} (use 5 a 10).`);
  }

  if (mode !== MODES.COMPLETE) {
    return [
      ...Array(row.resistance).fill(ROLES.RESISTANCE),
      ...Array(row.spies).fill(ROLES.SPY),
    ];
  }

  const { options } = reconcileRoleOptions(playerCount, mode, rawOptions);
  const resRoles = [ROLES.COMMANDER];
  if (options.bodyguard) resRoles.push(ROLES.BODYGUARD);
  while (resRoles.length < row.resistance) resRoles.push(ROLES.RESISTANCE);

  const spyRoles = [ROLES.ASSASSIN];
  if (options.falseCommander) spyRoles.push(ROLES.FALSE_COMMANDER);
  if (options.deepCover) spyRoles.push(ROLES.DEEP_COVER);
  if (options.blindSpy) spyRoles.push(ROLES.BLIND_SPY);
  while (spyRoles.length < row.spies) spyRoles.push(ROLES.SPY);

  return [...resRoles, ...spyRoles];
}

function assignRoles(players, mode, rawOptions = DEFAULT_COMPLETE_ROLES, rng = Math.random) {
  const deck = shuffle(buildRoleDeck(players.length, mode, rawOptions), rng);
  return players.map((player, index) => {
    const role = deck[index];
    const meta = ROLE_META[role];
    return {
      ...player,
      role,
      faction: meta.faction,
      hasSeenRole: false,
      lastVote: null,
    };
  });
}

function computeRoleKnowledge(player, allPlayers) {
  if (!player) {
    return { headline: '', knownPlayers: [], note: '' };
  }

  if (player.role === ROLES.RESISTANCE) {
    return {
      headline: 'INFORMAÇÃO CONFIDENCIAL',
      knownPlayers: [],
      note: 'Você não conhece a identidade de nenhum outro jogador. Observe votos e missões!',
    };
  }

  if (player.role === ROLES.COMMANDER) {
    const hasDeepCover = allPlayers.some((p) => p.role === ROLES.DEEP_COVER);
    const visibleSpies = allPlayers
      .filter((p) => p.faction === FACTIONS.SPY && p.role !== ROLES.DEEP_COVER)
      .map((p) => ({ id: p.id, name: p.name, label: 'ESPIÃO DETECTADO', color: '#EF4444' }));
    return {
      headline: 'ESPIÕES IDENTIFICADOS',
      knownPlayers: visibleSpies,
      note: hasDeepCover
        ? 'Atenção: existe 1 Espião Oculto invisível ao seu radar. Esconda sua identidade do Assassino!'
        : 'Guie a equipe com cuidado para não entregar sua identidade ao Assassino.',
    };
  }

  if (player.role === ROLES.BODYGUARD) {
    const candidates = allPlayers
      .filter((p) => p.role === ROLES.COMMANDER || p.role === ROLES.FALSE_COMMANDER)
      .slice()
      .sort((a, b) => a.name.localeCompare(b.name) || a.id - b.id)
      .map((p) => ({
        id: p.id,
        name: p.name,
        label: 'POSSÍVEL COMANDANTE',
        color: '#38BDF8',
      }));
    return {
      headline: candidates.length > 1 ? 'SINAL DE COMANDANTE (2 CANDIDATOS)' : 'COMANDANTE CONFIRMADO',
      knownPlayers: candidates,
      note: candidates.length > 1
        ? 'Um deles é o Comandante real e o outro é o Falso Comandante espião!'
        : 'Proteja o Comandante para que o Assassino não o descubra.',
    };
  }

  if (player.role === ROLES.BLIND_SPY) {
    return {
      headline: 'OPERAÇÃO SOLO',
      knownPlayers: [],
      note: 'Você é o Espião Cego: não sabe quem são seus aliados espiões (e eles também não sabem quem você é).',
    };
  }

  // Standard Spy, Assassin, False Commander, Deep Cover
  const hasBlindSpy = allPlayers.some((p) => p.role === ROLES.BLIND_SPY);
  const allies = allPlayers
    .filter((p) => p.faction === FACTIONS.SPY && p.id !== player.id && p.role !== ROLES.BLIND_SPY)
    .map((p) => ({ id: p.id, name: p.name, label: 'ALIADO ESPIÃO', color: '#EF4444' }));
  return {
    headline: 'SEUS ALIADOS ESPIÕES',
    knownPlayers: allies,
    note: hasBlindSpy
      ? 'Atenção: há 1 Espião Cego na mesa que não aparece nesta lista.'
      : 'Coordene sabotagens com sutileza para não entregar a equipe inteira.',
  };
}


// === src/core/game-engine.js ===


const STATES = Object.freeze({
  TITLE: 'TITLE',
  SETUP: 'SETUP',
  ROLE_REVEAL: 'ROLE_REVEAL',
  TEAM_PROPOSAL: 'TEAM_PROPOSAL',
  TEAM_VOTE: 'TEAM_VOTE',
  MISSION_EXECUTION: 'MISSION_EXECUTION',
  MISSION_REVEAL: 'MISSION_REVEAL',
  ASSASSINATION: 'ASSASSINATION',
  GAME_OVER: 'GAME_OVER',
});

const VOTE_MODES = Object.freeze({
  ROOM_QUICK: 'ROOM_QUICK',
  SECRET_PASS: 'SECRET_PASS',
});

const REVEAL_MODES = Object.freeze({
  DIGITAL_PASS: 'DIGITAL_PASS',
  TABLE_EYES_CLOSED: 'TABLE_EYES_CLOSED',
});

const CONTROL_MODES = Object.freeze({
  SINGLE_CONTROLLER: 'SINGLE_CONTROLLER',
  MULTI_CONTROLLER: 'MULTI_CONTROLLER',
  PAIRS_CONTROLLER: 'PAIRS_CONTROLLER',
});

const MISSION_CARDS = Object.freeze({
  SUCCESS: 'SUCCESS',
  SABOTAGE: 'SABOTAGE',
});

function getPlayerMissionBadges(playerId, missionResults = []) {
  return Array.from({ length: 5 }, (_, idx) => {
    const res = missionResults[idx];
    if (!res || !Array.isArray(res.teamIds)) return null;
    if (!res.teamIds.includes(playerId)) return null;
    return res.outcome;
  });
}

// ---------------------------------------------------------------------------
// Validação integral de snapshot (retomar partida salva).
// Um snapshot só é aceito se TODAS as partes forem coerentes entre si e com
// a fase; qualquer inconsistência rejeita o save inteiro (sem crash e sem
// tocar no estado atual). Os snapshots legítimos vêm de exportMatchSnapshot().
// ---------------------------------------------------------------------------
const SNAPSHOT_ACTIVE_PHASES = Object.freeze([
  STATES.ROLE_REVEAL,
  STATES.TEAM_PROPOSAL,
  STATES.TEAM_VOTE,
  STATES.MISSION_EXECUTION,
  STATES.MISSION_REVEAL,
  STATES.ASSASSINATION,
]);

function snapIsInt(value, min, max) {
  return Number.isInteger(value) && value >= min && value <= max;
}

function snapIsPlainObject(value) {
  return Boolean(value) && typeof value === 'object' && !Array.isArray(value);
}

// Lista de ids de jogadores: inteiros válidos, sem repetição.
function snapIsIdList(value, playerCount, maxLength) {
  if (!Array.isArray(value) || value.length > maxLength) return false;
  const seen = new Set();
  for (const id of value) {
    if (!snapIsInt(id, 0, playerCount - 1) || seen.has(id)) return false;
    seen.add(id);
  }
  return true;
}

function snapSameIdList(a, b) {
  return Array.isArray(a) && Array.isArray(b)
    && a.length === b.length && a.every((id, i) => id === b[i]);
}

// Aprovações/rejeições precisam particionar todos os jogadores.
function snapIsBallotPartition(approverIds, rejecterIds, playerCount) {
  if (!snapIsIdList(approverIds, playerCount, playerCount)) return false;
  if (!snapIsIdList(rejecterIds, playerCount, playerCount)) return false;
  if (approverIds.length + rejecterIds.length !== playerCount) return false;
  const approvers = new Set(approverIds);
  return rejecterIds.every((id) => !approvers.has(id));
}

function snapIsVoteRecord(record, playerCount, { requireApproved = null } = {}) {
  if (!snapIsPlainObject(record)) return false;
  if (!snapIsInt(record.missionNumber, 1, 5)) return false;
  if (!snapIsInt(record.leaderId, 0, playerCount - 1)) return false;
  const { teamSize } = getMissionConfig(playerCount, record.missionNumber - 1);
  if (!snapIsIdList(record.teamIds, playerCount, teamSize) || record.teamIds.length !== teamSize) return false;
  if (!snapIsBallotPartition(record.approverIds, record.rejecterIds, playerCount)) return false;
  if (typeof record.approved !== 'boolean') return false;
  if (record.approved !== (record.approverIds.length > record.rejecterIds.length)) return false;
  if (requireApproved !== null && record.approved !== requireApproved) return false;
  return true;
}

function validateMatchSnapshot(snapshot) {
  try {
    return snapValidateMatchSnapshot(snapshot);
  } catch {
    return false; // getters maliciosos, estruturas circulares etc.: rejeita sem crash
  }
}

function snapValidateMatchSnapshot(snap) {
  if (!snapIsPlainObject(snap)) return false;
  // Só fases de partida em andamento são retomáveis (TITLE/SETUP/GAME_OVER não).
  if (!SNAPSHOT_ACTIVE_PHASES.includes(snap.phase)) return false;
  if (snap.winner !== null || snap.winReason !== null) return false;

  // ---- config ----
  const cfg = snap.config;
  if (!snapIsPlainObject(cfg)) return false;
  if (!snapIsInt(cfg.playerCount, 5, 10)) return false;
  const playerCount = cfg.playerCount;
  if (cfg.mode !== MODES.CLASSIC && cfg.mode !== MODES.COMPLETE) return false;
  if (!snapIsPlainObject(cfg.roleOptions)) return false;
  for (const key of ['bodyguard', 'falseCommander', 'deepCover', 'blindSpy']) {
    if (typeof cfg.roleOptions[key] !== 'boolean') return false;
  }
  // As opções salvas já passaram por reconcileRoleOptions ao iniciar a partida.
  const reconciled = reconcileRoleOptions(playerCount, cfg.mode, cfg.roleOptions).options;
  for (const key of Object.keys(reconciled)) {
    if (reconciled[key] !== cfg.roleOptions[key]) return false;
  }
  if (!Array.isArray(cfg.roleWarnings) || !cfg.roleWarnings.every((w) => typeof w === 'string')) return false;
  if (!Object.values(VOTE_MODES).includes(cfg.voteMode)) return false;
  if (!Object.values(REVEAL_MODES).includes(cfg.revealMode)) return false;
  if (!Object.values(CONTROL_MODES).includes(cfg.controlMode)) return false;
  if (![0, 120, 180, 300].includes(cfg.discussionSeconds)) return false;
  if (typeof cfg.mediatorMode !== 'boolean') return false;
  if (cfg.graphicsQuality !== 'HIGH' && cfg.graphicsQuality !== 'PERFORMANCE') return false;
  if (typeof cfg.audioVolume !== 'number' || !Number.isFinite(cfg.audioVolume)
    || cfg.audioVolume < 0 || cfg.audioVolume > 1) return false;
  if (typeof cfg.rumbleEnabled !== 'boolean') return false;
  if (typeof cfg.updateServerUrl !== 'string' || cfg.updateServerUrl.length > 64) return false;

  // ---- jogadores: ids únicos (= assento), papéis/facções e contagens do modo ----
  if (!Array.isArray(snap.players) || snap.players.length !== playerCount) return false;
  const familyIds = new Set();
  const roleCounts = new Map();
  for (let i = 0; i < playerCount; i++) {
    const p = snap.players[i];
    if (!snapIsPlainObject(p)) return false;
    if (p.id !== i) return false; // o engine acessa players[id]; id é o assento
    if (!snapIsInt(p.familyId, 0, FAMILY_ROSTER.length - 1) || familyIds.has(p.familyId)) return false;
    familyIds.add(p.familyId);
    if (typeof p.name !== 'string' || !p.name.trim() || p.name.length > 14) return false;
    if (typeof p.isBot !== 'boolean' || typeof p.hasSeenRole !== 'boolean') return false;
    if (!Object.values(ROLES).includes(p.role)) return false;
    if (!ROLE_META[p.role] || p.faction !== ROLE_META[p.role].faction) return false;
    if (p.lastVote !== null && typeof p.lastVote !== 'boolean') return false;
    roleCounts.set(p.role, (roleCounts.get(p.role) || 0) + 1);
  }
  const expectedDeck = buildRoleDeck(playerCount, cfg.mode, cfg.roleOptions);
  if (expectedDeck.length !== playerCount) return false;
  for (const role of expectedDeck) {
    const left = (roleCounts.get(role) || 0) - 1;
    if (left < 0) return false;
    roleCounts.set(role, left);
  }
  if ([...roleCounts.values()].some((n) => n !== 0)) return false;

  // ---- placar / progresso ----
  if (!snapIsInt(snap.leaderIndex, 0, playerCount - 1)) return false;
  if (!snapIsInt(snap.missionIndex, 0, 4)) return false;
  if (!snapIsInt(snap.resistanceScore, 0, 3) || !snapIsInt(snap.spyScore, 0, 3)) return false;
  if (!snapIsInt(snap.consecutiveRejections, 0, 4)) return false; // 5 = GAME_OVER
  const missionIndex = snap.missionIndex;
  const currentMission = getMissionConfig(playerCount, missionIndex);

  if (!Array.isArray(snap.missionResults) || snap.missionResults.length !== 5) return false;
  // Missões concluídas: antes da atual (na ASSASSINATION, inclusive a atual,
  // pois finishMissionReveal não avança o índice ao fechar 3 sucessos).
  const completedCount = snap.phase === STATES.ASSASSINATION ? missionIndex + 1 : missionIndex;
  let resistanceWins = 0;
  let spyWins = 0;
  for (let i = 0; i < 5; i++) {
    const result = snap.missionResults[i];
    if (i >= completedCount) {
      if (result !== null) return false;
      continue;
    }
    if (!snapIsPlainObject(result) || result.missionNumber !== i + 1) return false;
    const missionCfg = getMissionConfig(playerCount, i);
    if (!snapIsIdList(result.teamIds, playerCount, missionCfg.teamSize)
      || result.teamIds.length !== missionCfg.teamSize) return false;
    if (!snapIsInt(result.sabotageCount, 0, missionCfg.teamSize)) return false;
    const expectedOutcome = result.sabotageCount >= missionCfg.failsRequired
      ? FACTIONS.SPY : FACTIONS.RESISTANCE;
    if (result.outcome !== expectedOutcome) return false;
    if (result.outcome === FACTIONS.RESISTANCE) resistanceWins++;
    else spyWins++;
  }
  if (snap.resistanceScore !== resistanceWins || snap.spyScore !== spyWins) return false;
  if (snap.spyScore >= 3) return false; // já seria GAME_OVER
  if (snap.phase === STATES.ASSASSINATION) {
    if (cfg.mode !== MODES.COMPLETE || snap.resistanceScore !== 3) return false;
    if (snap.missionResults[missionIndex].outcome !== FACTIONS.RESISTANCE) return false;
  } else if (snap.resistanceScore >= 3) {
    return false; // já seria ASSASSINATION (Completo) ou GAME_OVER (Clássico)
  }
  if (snap.phase === STATES.ROLE_REVEAL
    && (missionIndex !== 0 || snap.consecutiveRejections !== 0)) return false;

  // ---- equipe proposta ----
  if (!snapIsIdList(snap.proposedTeam, playerCount, currentMission.teamSize)) return false;
  if (snap.phase === STATES.ROLE_REVEAL && snap.proposedTeam.length !== 0) return false;
  if ([STATES.TEAM_VOTE, STATES.MISSION_EXECUTION, STATES.MISSION_REVEAL, STATES.ASSASSINATION]
    .includes(snap.phase) && snap.proposedTeam.length !== currentMission.teamSize) return false;

  // ---- revelação de papéis + ritual da mesa ----
  const humanIds = snap.players.filter((p) => !p.isBot).map((p) => p.id);
  if (!snapSameIdList(snap.revealQueue, humanIds)) return false;
  if (!snapIsInt(snap.revealCursor, 0, snap.revealQueue.length)) return false;
  if (typeof snap.revealCardOpen !== 'boolean' || typeof snap.revealCompleteBanner !== 'boolean') return false;
  const narration = snap.nightNarration;
  if (!snapIsPlainObject(narration)) return false;
  if (typeof narration.active !== 'boolean' || typeof narration.pending !== 'boolean') return false;
  if (narration.active && narration.pending) return false;
  if (!Array.isArray(narration.steps)) return false;
  const expectedSteps = buildNightNarrationSteps(cfg.mode, cfg.roleOptions);
  if (narration.steps.length !== expectedSteps.length) return false;
  for (let i = 0; i < expectedSteps.length; i++) {
    const step = narration.steps[i];
    if (!snapIsPlainObject(step) || step.id !== expectedSteps[i].id) return false;
    if (typeof step.title !== 'string' || typeof step.script !== 'string') return false;
  }
  if (!snapIsInt(narration.stepIndex, 0, narration.steps.length)) return false;
  const ritualWanted = cfg.revealMode === REVEAL_MODES.TABLE_EYES_CLOSED && humanIds.length > 0;
  if (snap.phase === STATES.ROLE_REVEAL) {
    if (ritualWanted) {
      // Revelação digital primeiro (pending) e ritual depois (active): um dos dois.
      if (narration.pending === narration.active) return false;
    } else if (narration.pending || narration.active) return false;
    if (narration.pending && narration.stepIndex !== 0) return false;
    if (narration.active && narration.stepIndex >= narration.steps.length) return false;
    if (narration.active && snap.revealCursor !== snap.revealQueue.length) return false;
    if (!narration.active && snap.revealCursor >= snap.revealQueue.length) return false;
  } else {
    if (narration.pending || narration.active) return false;
    if (snap.revealCursor !== snap.revealQueue.length) return false;
  }
  for (const p of snap.players) {
    const queuePos = snap.revealQueue.indexOf(p.id);
    const shouldHaveSeen = p.isBot || queuePos < snap.revealCursor;
    if (p.hasSeenRole !== shouldHaveSeen) return false;
  }

  // ---- votação ----
  if (!snapIsPlainObject(snap.quickVotes)) return false;
  for (const [key, value] of Object.entries(snap.quickVotes)) {
    if (!snapIsInt(Number(key), 0, playerCount - 1) || String(Number(key)) !== key) return false;
    if (typeof value !== 'boolean') return false;
  }
  const allIds = snap.players.map((p) => p.id);
  if (!snapIsIdList(snap.secretVoteQueue, playerCount, playerCount)) return false;
  if (!snapIsInt(snap.secretVoteCursor, 0, snap.secretVoteQueue.length)) return false;
  if (!snapIsPlainObject(snap.secretVoteBallots)) return false;
  for (const [key, value] of Object.entries(snap.secretVoteBallots)) {
    if (!snapIsInt(Number(key), 0, playerCount - 1) || String(Number(key)) !== key) return false;
    if (typeof value !== 'boolean') return false;
  }
  if (typeof snap.voteBannerActive !== 'boolean') return false;
  if (snap.voteBannerActive && snap.phase !== STATES.TEAM_VOTE) return false;
  if (snap.phase === STATES.TEAM_VOTE) {
    if (!snapSameIdList(snap.secretVoteQueue, allIds)) return false;
    if (Object.keys(snap.quickVotes).length !== playerCount) return false;
    if (cfg.voteMode === VOTE_MODES.SECRET_PASS) {
      const expectedBallots = snap.secretVoteQueue.slice(0, snap.secretVoteCursor);
      if (!snapSameIdList(Object.keys(snap.secretVoteBallots).map(Number).sort((a, b) => a - b),
        expectedBallots.slice().sort((a, b) => a - b))) return false;
      if (snap.voteBannerActive !== (snap.secretVoteCursor >= playerCount)) return false;
    } else {
      if (snap.secretVoteCursor !== 0 || Object.keys(snap.secretVoteBallots).length !== 0) return false;
    }
  }
  if (snap.lastVoteResult !== null && !snapIsVoteRecord(snap.lastVoteResult, playerCount)) return false;
  if (snap.lastVoteResult) {
    if (!snapIsInt(snap.lastVoteResult.approvals, 0, playerCount)) return false;
    if (!snapIsInt(snap.lastVoteResult.rejections, 0, playerCount)) return false;
    if (snap.lastVoteResult.approvals !== snap.lastVoteResult.approverIds.length) return false;
    if (snap.lastVoteResult.rejections !== snap.lastVoteResult.rejecterIds.length) return false;
    if (snap.lastVoteResult.missionNumber > missionIndex + 1) return false;
  }
  if (snap.phase === STATES.TEAM_VOTE && snap.voteBannerActive && !snap.lastVoteResult) return false;
  if (snap.phase === STATES.TEAM_VOTE && !snap.voteBannerActive && snap.lastVoteResult) return false;
  if ([STATES.MISSION_EXECUTION, STATES.MISSION_REVEAL, STATES.ASSASSINATION].includes(snap.phase)) {
    if (!snap.lastVoteResult || snap.lastVoteResult.approved !== true) return false;
    if (!snapSameIdList(snap.lastVoteResult.teamIds, snap.proposedTeam)) return false;
    if (snap.lastVoteResult.missionNumber !== missionIndex + 1) return false;
    if (snap.lastVoteResult.leaderId !== snap.leaderIndex) return false;
  }
  if (snap.phase === STATES.ROLE_REVEAL && snap.lastVoteResult !== null) return false;

  // ---- histórico ----
  if (!Array.isArray(snap.history)) return false;
  if (snap.phase === STATES.ROLE_REVEAL && snap.history.length !== 0) return false;
  for (const entry of snap.history) {
    if (!snapIsPlainObject(entry) || entry.type !== 'VOTE') return false;
    if (!snapIsVoteRecord(entry, playerCount)) return false;
    if (entry.missionNumber > missionIndex + 1) return false;
    if (entry.missionOutcome === null) {
      if (entry.sabotageCount !== null) return false;
    } else {
      if (!entry.approved) return false;
      const entryCfg = getMissionConfig(playerCount, entry.missionNumber - 1);
      if (!snapIsInt(entry.sabotageCount, 0, entryCfg.teamSize)) return false;
      const expected = entry.sabotageCount >= entryCfg.failsRequired ? FACTIONS.SPY : FACTIONS.RESISTANCE;
      if (entry.missionOutcome !== expected) return false;
    }
  }

  // ---- execução / revelação da missão ----
  if (!snapIsIdList(snap.missionQueue, playerCount, playerCount)) return false;
  if (!snapIsInt(snap.missionCursor, 0, snap.missionQueue.length)) return false;
  if (!Array.isArray(snap.missionSubmissions)
    || snap.missionSubmissions.length !== snap.missionCursor) return false;
  for (let i = 0; i < snap.missionSubmissions.length; i++) {
    const card = snap.missionSubmissions[i];
    if (card !== MISSION_CARDS.SUCCESS && card !== MISSION_CARDS.SABOTAGE) return false;
    // Na execução as cartas ainda estão na ordem da fila: Resistência não sabota.
    if (snap.phase === STATES.MISSION_EXECUTION
      && snap.players[snap.missionQueue[i]].faction === FACTIONS.RESISTANCE
      && card === MISSION_CARDS.SABOTAGE) return false;
  }
  if ([STATES.MISSION_EXECUTION, STATES.MISSION_REVEAL, STATES.ASSASSINATION].includes(snap.phase)
    && !snapSameIdList(snap.missionQueue, snap.proposedTeam)) return false;
  if (snap.phase === STATES.MISSION_EXECUTION && snap.missionCursor >= snap.missionQueue.length) return false;
  if (snap.phase === STATES.MISSION_REVEAL && snap.missionCursor !== snap.missionQueue.length) return false;

  const turn = snap.missionTurn;
  if (!snapIsPlainObject(turn)) return false;
  if (typeof turn.terminalOpen !== 'boolean' || typeof turn.awaitingConfirm !== 'boolean') return false;
  if (!Array.isArray(turn.cardOrder) || turn.cardOrder.length !== 2
    || !turn.cardOrder.includes(MISSION_CARDS.SUCCESS)
    || !turn.cardOrder.includes(MISSION_CARDS.SABOTAGE)) return false;
  if (turn.selectedCard !== null && turn.selectedCard !== MISSION_CARDS.SUCCESS
    && turn.selectedCard !== MISSION_CARDS.SABOTAGE) return false;
  if (turn.warning !== null && typeof turn.warning !== 'string') return false;

  const reveal = snap.missionReveal;
  if (!snapIsPlainObject(reveal) || !Array.isArray(reveal.cards)) return false;
  if (!reveal.cards.every((c) => c === MISSION_CARDS.SUCCESS || c === MISSION_CARDS.SABOTAGE)) return false;
  if (!snapIsInt(reveal.revealedCount, 0, reveal.cards.length)) return false;
  if (reveal.sabotageCount !== reveal.cards.filter((c) => c === MISSION_CARDS.SABOTAGE).length) return false;
  if (reveal.failsRequired !== 1 && reveal.failsRequired !== 2) return false;
  if (reveal.outcome !== null && reveal.outcome !== FACTIONS.RESISTANCE
    && reveal.outcome !== FACTIONS.SPY) return false;
  if (snap.phase === STATES.MISSION_REVEAL) {
    if (reveal.cards.length !== currentMission.teamSize) return false;
    if (reveal.failsRequired !== currentMission.failsRequired) return false;
    const submittedSabotages = snap.missionSubmissions
      .filter((c) => c === MISSION_CARDS.SABOTAGE).length;
    if (reveal.sabotageCount !== submittedSabotages) return false;
    const expected = reveal.sabotageCount >= reveal.failsRequired ? FACTIONS.SPY : FACTIONS.RESISTANCE;
    if (reveal.outcome !== expected) return false;
  }

  // ---- assassinato ----
  const assassination = snap.assassination;
  if (!snapIsPlainObject(assassination)) return false;
  if (snap.phase === STATES.ASSASSINATION) {
    const assassin = snap.players.find((p) => p.role === ROLES.ASSASSIN);
    if (!assassin || assassination.assassinId !== assassin.id) return false;
    if (assassination.targetId !== null || assassination.hitCommander !== null) return false;
  } else if (assassination.assassinId !== null || assassination.targetId !== null
    || assassination.hitCommander !== null) {
    return false;
  }

  return true;
}

class GameEngine {
  constructor(options = {}) {
    this._rng = options.rng || Math.random;
    this._familyPool = FAMILY_ROSTER.map((name, i) => ({
      familyId: i,
      name,
      isBot: false,
    }));
    // Default 8 cousins seated: Thiago, Bruna 1, Bruna 2, Yasmin, Caio, Jennifer, Letícia, Mateus
    this._selectedFamilyIndices = [0, 1, 2, 3, 4, 5, 6, 7];

    this.state = {
      phase: STATES.TITLE,
      config: {
        playerCount: 8,
        mode: MODES.COMPLETE,
        roleOptions: { ...DEFAULT_COMPLETE_ROLES },
        roleWarnings: [],
        voteMode: VOTE_MODES.ROOM_QUICK,
        revealMode: REVEAL_MODES.DIGITAL_PASS,
        controlMode: CONTROL_MODES.SINGLE_CONTROLLER,
        discussionSeconds: 180,
        mediatorMode: false,
        graphicsQuality: 'HIGH',
        audioVolume: 0.8,
        rumbleEnabled: true,
        updateServerUrl: '192.168.1.10:8787',
      },
      players: [],
      leaderIndex: 0,
      missionIndex: 0,
      missionResults: [null, null, null, null, null],
      resistanceScore: 0,
      spyScore: 0,
      consecutiveRejections: 0,
      proposedTeam: [],
      revealQueue: [],
      revealCursor: 0,
      revealCardOpen: false,
      revealCompleteBanner: false,
      nightNarration: {
        active: false,
        // Ritual da mesa aguardando a revelação digital terminar (vem DEPOIS dela).
        pending: false,
        steps: [],
        stepIndex: 0,
      },
      quickVotes: {},
      secretVoteQueue: [],
      secretVoteCursor: 0,
      secretVoteBallots: {},
      voteBannerActive: false,
      lastVoteResult: null,
      missionQueue: [],
      missionCursor: 0,
      missionSubmissions: [],
      missionTurn: {
        terminalOpen: false,
        cardOrder: [MISSION_CARDS.SUCCESS, MISSION_CARDS.SABOTAGE],
        selectedCard: null,
        awaitingConfirm: false,
        warning: null,
      },
      missionReveal: {
        cards: [],
        revealedCount: 0,
        sabotageCount: 0,
        failsRequired: 1,
        outcome: null,
      },
      assassination: {
        assassinId: null,
        targetId: null,
        hitCommander: null,
      },
      history: [],
      winner: null,
      winReason: null,
    };
    this._syncSetupPlayers();
  }

  getFamilyPool() {
    return this._familyPool;
  }

  getSelectedFamilyIndices() {
    return this._selectedFamilyIndices.slice();
  }

  _isSetupPhase() {
    return this.state.phase === STATES.TITLE || this.state.phase === STATES.SETUP;
  }

  toggleFamilyMember(familyIdx) {
    if (!this._isSetupPhase()) return false; // elenco só muda fora da partida
    if (familyIdx < 0 || familyIdx >= this._familyPool.length) return false;
    const pos = this._selectedFamilyIndices.indexOf(familyIdx);
    if (pos >= 0) {
      if (this._selectedFamilyIndices.length <= 5) return false;
      this._selectedFamilyIndices.splice(pos, 1);
    } else {
      if (this._selectedFamilyIndices.length >= 10) return false;
      this._selectedFamilyIndices.push(familyIdx);
    }
    this.state.config.playerCount = this._selectedFamilyIndices.length;
    this._syncSetupPlayers();
    return true;
  }

  renameFamilyMember(familyIdx, name) {
    if (!this._isSetupPhase()) return;
    if (familyIdx < 0 || familyIdx >= this._familyPool.length) return;
    const cleaned = String(name || '').trim().slice(0, 14);
    this._familyPool[familyIdx].name = cleaned || FAMILY_ROSTER[familyIdx] || `Primo ${familyIdx + 1}`;
    if (this._isSetupPhase()) {
      this._syncSetupPlayers();
    }
  }

  toggleFamilyBot(familyIdx) {
    if (!this._isSetupPhase()) return;
    if (familyIdx < 0 || familyIdx >= this._familyPool.length) return;
    this._familyPool[familyIdx].isBot = !this._familyPool[familyIdx].isBot;
    if (this._isSetupPhase()) {
      this._syncSetupPlayers();
    }
  }

  _adjustSelectedIndicesToCount(targetCount) {
    const count = Math.max(5, Math.min(10, Math.round(targetCount)));
    while (this._selectedFamilyIndices.length > count) {
      this._selectedFamilyIndices.pop();
    }
    for (let i = 0; i < this._familyPool.length && this._selectedFamilyIndices.length < count; i++) {
      if (!this._selectedFamilyIndices.includes(i)) {
        this._selectedFamilyIndices.push(i);
      }
    }
    this.state.config.playerCount = this._selectedFamilyIndices.length;
  }

  _syncSetupPlayers(preferredRoleKey = null) {
    // CRÍTICO: sincronizar o elenco recria os jogadores com role/faction null.
    // Fora de TITLE/SETUP isso apagaria os papéis no meio da partida.
    if (!this._isSetupPhase()) return;
    const count = this.state.config.playerCount;
    if (this._selectedFamilyIndices.length !== count) {
      this._adjustSelectedIndicesToCount(count);
    }
    const reconciled = reconcileRoleOptions(this.state.config.playerCount, this.state.config.mode, this.state.config.roleOptions, preferredRoleKey);
    this.state.config.roleOptions = reconciled.options;
    this.state.config.roleWarnings = reconciled.warnings;
    this.state.players = this._selectedFamilyIndices.map((famIdx, seatIdx) => {
      const member = this._familyPool[famIdx];
      return {
        id: seatIdx,
        familyId: famIdx,
        name: member.name,
        isBot: member.isBot,
        role: null,
        faction: null,
        hasSeenRole: false,
        lastVote: null,
      };
    });
  }

  getSetupRoster() {
    return this.state.players.slice();
  }

  loadSavedPreferences(saved) {
    if (!saved || typeof saved !== 'object') return;
    // Elenco (nomes/bots/seleção) só é restaurado fora da partida; no meio
    // dela só as preferências seguras do updateConfig são aplicadas.
    const inSetup = this._isSetupPhase();
    if (inSetup && Array.isArray(saved.familyNames)) {
      saved.familyNames.slice(0, this._familyPool.length).forEach((name, idx) => {
        if (typeof name === 'string' && name.trim()) {
          this._familyPool[idx].name = name.trim().slice(0, 14);
        }
      });
    } else if (inSetup && Array.isArray(saved.names)) {
      saved.names.slice(0, 10).forEach((name, idx) => {
        if (typeof name === 'string' && name.trim() && this._familyPool[idx]) {
          this._familyPool[idx].name = name.trim().slice(0, 14);
        }
      });
    }
    if (inSetup && Array.isArray(saved.familyBots)) {
      saved.familyBots.slice(0, this._familyPool.length).forEach((flag, idx) => {
        this._familyPool[idx].isBot = Boolean(flag);
      });
    } else if (inSetup && Array.isArray(saved.bots)) {
      saved.bots.slice(0, 10).forEach((flag, idx) => {
        if (this._familyPool[idx]) this._familyPool[idx].isBot = Boolean(flag);
      });
    }
    if (inSetup && Array.isArray(saved.selectedFamilyIndices)) {
      const valid = Array.from(new Set(saved.selectedFamilyIndices
        .filter((i) => Number.isInteger(i) && i >= 0 && i < this._familyPool.length)));
      if (valid.length >= 5 && valid.length <= 10) {
        this._selectedFamilyIndices = valid;
      }
    }
    const patch = {};
    if (typeof saved.playerCount === 'number' && saved.playerCount >= 5 && saved.playerCount <= 10) {
      patch.playerCount = saved.playerCount;
    }
    if (saved.mode === MODES.CLASSIC || saved.mode === MODES.COMPLETE) {
      patch.mode = saved.mode;
    }
    if (saved.roleOptions && typeof saved.roleOptions === 'object') {
      patch.roleOptions = { ...DEFAULT_COMPLETE_ROLES, ...saved.roleOptions };
    }
    if (saved.voteMode === VOTE_MODES.ROOM_QUICK || saved.voteMode === VOTE_MODES.SECRET_PASS) {
      patch.voteMode = saved.voteMode;
    }
    if (saved.revealMode === REVEAL_MODES.DIGITAL_PASS || saved.revealMode === REVEAL_MODES.TABLE_EYES_CLOSED) {
      patch.revealMode = saved.revealMode;
    }
    if (Object.values(CONTROL_MODES).includes(saved.controlMode)) {
      patch.controlMode = saved.controlMode;
    }
    if ([0, 120, 180, 300].includes(saved.discussionSeconds)) {
      patch.discussionSeconds = saved.discussionSeconds;
    }
    if (typeof saved.mediatorMode === 'boolean') {
      patch.mediatorMode = saved.mediatorMode;
    }
    if (saved.graphicsQuality === 'HIGH' || saved.graphicsQuality === 'PERFORMANCE') {
      patch.graphicsQuality = saved.graphicsQuality;
    }
    if (typeof saved.audioVolume === 'number' && saved.audioVolume >= 0 && saved.audioVolume <= 1) {
      patch.audioVolume = saved.audioVolume;
    }
    if (typeof saved.rumbleEnabled === 'boolean') {
      patch.rumbleEnabled = saved.rumbleEnabled;
    }
    if (typeof saved.updateServerUrl === 'string' && saved.updateServerUrl.trim()) {
      patch.updateServerUrl = saved.updateServerUrl.trim().slice(0, 64);
    }
    this.updateConfig(patch);
  }

  exportPreferences() {
    return {
      familyNames: this._familyPool.map((p) => p.name),
      familyBots: this._familyPool.map((p) => p.isBot),
      selectedFamilyIndices: this._selectedFamilyIndices.slice(),
      playerCount: this.state.config.playerCount,
      mode: this.state.config.mode,
      roleOptions: { ...this.state.config.roleOptions },
      voteMode: this.state.config.voteMode,
      revealMode: this.state.config.revealMode,
      controlMode: this.state.config.controlMode,
      discussionSeconds: this.state.config.discussionSeconds,
      mediatorMode: this.state.config.mediatorMode,
      graphicsQuality: this.state.config.graphicsQuality,
      audioVolume: this.state.config.audioVolume,
      rumbleEnabled: this.state.config.rumbleEnabled,
      updateServerUrl: this.state.config.updateServerUrl,
    };
  }

  exportMatchSnapshot() {
    const activePhases = [
      STATES.ROLE_REVEAL,
      STATES.TEAM_PROPOSAL,
      STATES.TEAM_VOTE,
      STATES.MISSION_EXECUTION,
      STATES.MISSION_REVEAL,
      STATES.ASSASSINATION,
    ];
    if (!activePhases.includes(this.state.phase)) return null;
    // Deep-clone state safely for JSON persistence across pause / lunch break / app reopen
    const snap = JSON.parse(JSON.stringify(this.state));
    // Never save an open secret card face-up so resuming stays 100% anti-leak!
    snap.revealCardOpen = false;
    if (snap.missionTurn) {
      snap.missionTurn.terminalOpen = false;
      snap.missionTurn.selectedCard = null;
      snap.missionTurn.awaitingConfirm = false;
      snap.missionTurn.warning = null;
    }
    return snap;
  }

  resumeMatchSnapshot(snapshot) {
    // Valida o snapshot inteiro antes de tocar em qualquer estado: save
    // inválido/corrompido é rejeitado sem crash e sem apagar a partida atual.
    if (!validateMatchSnapshot(snapshot)) return false;
    let restored;
    try {
      restored = JSON.parse(JSON.stringify(snapshot));
    } catch {
      return false;
    }
    if (!validateMatchSnapshot(restored)) return false;
    // Segredos sempre voltam fechados ao retomar.
    restored.revealCardOpen = false;
    restored.missionTurn.terminalOpen = false;
    restored.missionTurn.selectedCard = null;
    restored.missionTurn.awaitingConfirm = false;
    restored.missionTurn.warning = null;
    // Sincroniza elenco/pool a partir dos jogadores do snapshot para a
    // revanche (rematchSamePlayers) e o setup manterem exatamente o mesmo
    // elenco, nomes e humano/bot — mesmo retomando num aparelho "novo".
    this._selectedFamilyIndices = restored.players.map((player) => player.familyId);
    for (const player of restored.players) {
      const member = this._familyPool[player.familyId];
      if (member) {
        member.name = player.name;
        member.isBot = player.isBot;
      }
    }
    this.state = restored;
    return true;
  }

  goToSetup() {
    this.state.phase = STATES.SETUP;
    this._syncSetupPlayers();
  }

  returnToSetup() {
    this.goToSetup();
  }

  returnToTitle() {
    this.state.phase = STATES.TITLE;
  }

  updateConfig(patch = {}, preferredRoleKey = null) {
    if (!patch || typeof patch !== 'object') return;
    const cfg = this.state.config;
    const inSetup = this._isSetupPhase();

    // Configuração da partida (modo, papéis, contagem/elenco, votação,
    // revelação, timer, mediador) só muda em TITLE/SETUP. No meio da partida
    // essas mudanças são ignoradas — em especial NUNCA sincronizar o elenco,
    // pois isso recriaria os jogadores e apagaria papéis/facções (bug da
    // pausa: mudar o volume apagava a partida).
    if (inSetup) {
      if (patch.playerCount !== undefined && Number.isFinite(patch.playerCount)) {
        this._adjustSelectedIndicesToCount(patch.playerCount);
      }
      if (patch.mode === MODES.CLASSIC || patch.mode === MODES.COMPLETE) {
        cfg.mode = patch.mode;
      }
      if (patch.roleOptions && typeof patch.roleOptions === 'object') {
        cfg.roleOptions = { ...cfg.roleOptions, ...patch.roleOptions };
      }
      if (patch.voteMode === VOTE_MODES.ROOM_QUICK || patch.voteMode === VOTE_MODES.SECRET_PASS) {
        cfg.voteMode = patch.voteMode;
      }
      if (patch.revealMode === REVEAL_MODES.DIGITAL_PASS || patch.revealMode === REVEAL_MODES.TABLE_EYES_CLOSED) {
        cfg.revealMode = patch.revealMode;
      }
      if ([0, 120, 180, 300].includes(patch.discussionSeconds)) {
        cfg.discussionSeconds = patch.discussionSeconds;
      }
      if (patch.mediatorMode !== undefined) {
        cfg.mediatorMode = Boolean(patch.mediatorMode);
      }
    }

    // Preferências seguras valem em qualquer fase (pausa no meio da partida):
    // volume, vibração, gráficos, controles e IP do servidor de atualização.
    if (Object.values(CONTROL_MODES).includes(patch.controlMode)) {
      cfg.controlMode = patch.controlMode;
    }
    if (patch.graphicsQuality === 'HIGH' || patch.graphicsQuality === 'PERFORMANCE') {
      cfg.graphicsQuality = patch.graphicsQuality;
    }
    if (typeof patch.audioVolume === 'number' && Number.isFinite(patch.audioVolume)) {
      cfg.audioVolume = Math.max(0, Math.min(1, patch.audioVolume));
    }
    if (patch.rumbleEnabled !== undefined) {
      cfg.rumbleEnabled = Boolean(patch.rumbleEnabled);
    }
    if (typeof patch.updateServerUrl === 'string') {
      cfg.updateServerUrl = patch.updateServerUrl.trim().slice(0, 64);
    }

    if (inSetup) {
      this._syncSetupPlayers(preferredRoleKey);
    }
  }

  setPlayerCount(count) {
    this.updateConfig({ playerCount: count });
  }

  setPlayer(seatIndex, patch = {}) {
    if (!this._isSetupPhase()) return;
    if (seatIndex < 0 || seatIndex >= this._selectedFamilyIndices.length) return;
    const famIdx = this._selectedFamilyIndices[seatIndex];
    const member = this._familyPool[famIdx];
    if (!member) return;
    if (typeof patch.name === 'string') {
      const cleaned = patch.name.trim().slice(0, 14);
      member.name = cleaned || FAMILY_ROSTER[famIdx];
    }
    if (typeof patch.isBot === 'boolean') {
      member.isBot = patch.isBot;
    }
    if (this._isSetupPhase()) {
      this._syncSetupPlayers();
    }
  }

  getCurrentMissionConfig() {
    return getMissionConfig(this.state.players.length || this.state.config.playerCount, this.state.missionIndex);
  }

  startMatch() {
    const cfg = this.state.config;
    const reconciled = reconcileRoleOptions(cfg.playerCount, cfg.mode, cfg.roleOptions);
    cfg.roleOptions = reconciled.options;
    cfg.roleWarnings = reconciled.warnings;

    const basePlayers = this._selectedFamilyIndices.map((famIdx, seatIdx) => ({
      id: seatIdx,
      familyId: famIdx,
      name: this._familyPool[famIdx].name,
      isBot: this._familyPool[famIdx].isBot,
    }));

    cfg.playerCount = basePlayers.length;
    const assigned = assignRoles(basePlayers, cfg.mode, cfg.roleOptions, this._rng);
    const firstLeader = Math.min(assigned.length - 1, Math.floor(this._rng() * assigned.length));

    this.state.players = assigned;
    this.state.leaderIndex = firstLeader;
    this.state.missionIndex = 0;
    this.state.missionResults = [null, null, null, null, null];
    this.state.resistanceScore = 0;
    this.state.spyScore = 0;
    this.state.consecutiveRejections = 0;
    this.state.proposedTeam = [];
    this.state.history = [];
    this.state.winner = null;
    this.state.winReason = null;
    this.state.lastVoteResult = null;
    this.state.voteBannerActive = false;
    this.state.assassination = { assassinId: null, targetId: null, hitCommander: null };
    // Zera filas/turnos da partida anterior (revanche/setup com outra
    // contagem não pode vazar ids antigos para o snapshot novo).
    this.state.quickVotes = {};
    this.state.secretVoteQueue = [];
    this.state.secretVoteCursor = 0;
    this.state.secretVoteBallots = {};
    this.state.missionQueue = [];
    this.state.missionCursor = 0;
    this.state.missionSubmissions = [];
    this.state.missionTurn = {
      terminalOpen: false,
      cardOrder: [MISSION_CARDS.SUCCESS, MISSION_CARDS.SABOTAGE],
      selectedCard: null,
      awaitingConfirm: false,
      warning: null,
    };
    this.state.missionReveal = {
      cards: [],
      revealedCount: 0,
      sabotageCount: 0,
      failsRequired: 1,
      outcome: null,
    };

    const humanIds = [];
    for (const p of assigned) {
      if (p.isBot) {
        p.hasSeenRole = true;
      } else {
        humanIds.push(p.id);
      }
    }
    this.state.revealQueue = humanIds;
    this.state.revealCursor = 0;
    this.state.revealCardOpen = false;
    this.state.revealCompleteBanner = false;
    // Ritual da mesa (TABLE_EYES_CLOSED) vem DEPOIS da revelação digital:
    // primeiro cada humano vê o próprio papel no controle (senão ninguém
    // sabe o papel), e só então a narração "olhos fechados" roda.
    // Estado exposto p/ app/render: nightNarration.pending=true durante a
    // revelação digital; ao confirmar o último papel, pending=false e
    // active=true (mesma fase ROLE_REVEAL) até advanceNightNarration()
    // esgotar os passos e ir para TEAM_PROPOSAL.
    this.state.nightNarration = {
      active: false,
      pending: cfg.revealMode === REVEAL_MODES.TABLE_EYES_CLOSED && humanIds.length > 0,
      steps: buildNightNarrationSteps(cfg.mode, cfg.roleOptions),
      stepIndex: 0,
    };

    this.state.phase = humanIds.length === 0 ? STATES.TEAM_PROPOSAL : STATES.ROLE_REVEAL;
  }

  advanceNightNarration() {
    if (this.state.phase !== STATES.ROLE_REVEAL || !this.state.nightNarration.active) return false;
    this.state.nightNarration.stepIndex += 1;
    if (this.state.nightNarration.stepIndex >= this.state.nightNarration.steps.length) {
      this.state.nightNarration.active = false;
      this.state.phase = STATES.TEAM_PROPOSAL;
      this.state.proposedTeam = [];
    }
    return true;
  }

  rematchSamePlayers() {
    this.startMatch();
  }

  getCurrentRevealPlayer() {
    if (this.state.phase !== STATES.ROLE_REVEAL) return null;
    if (this.state.nightNarration.active) return null; // ritual: nenhum papel na tela
    const id = this.state.revealQueue[this.state.revealCursor];
    return id !== undefined ? this.state.players[id] : null;
  }

  getCurrentRevealKnowledge() {
    const player = this.getCurrentRevealPlayer();
    if (!player) return null;
    return computeRoleKnowledge(player, this.state.players);
  }

  openRevealCard() {
    if (this.state.phase !== STATES.ROLE_REVEAL) return false;
    const player = this.getCurrentRevealPlayer();
    if (!player || player.hasSeenRole) return false;
    this.state.revealCardOpen = true;
    return true;
  }

  confirmRevealSeen() {
    if (this.state.phase !== STATES.ROLE_REVEAL || !this.state.revealCardOpen) return false;
    const player = this.getCurrentRevealPlayer();
    if (!player) return false;
    player.hasSeenRole = true;
    this.state.revealCardOpen = false;
    this.state.revealCursor += 1;
    if (this.state.revealCursor >= this.state.revealQueue.length) {
      this.state.proposedTeam = [];
      if (this.state.nightNarration.pending && this.state.nightNarration.steps.length > 0) {
        // Todos já viram o papel: agora sim o ritual da mesa, ainda em
        // ROLE_REVEAL. app/render já tratam nightNarration.active primeiro.
        this.state.nightNarration.pending = false;
        this.state.nightNarration.active = true;
        this.state.nightNarration.stepIndex = 0;
      } else {
        this.state.nightNarration.pending = false;
        this.state.phase = STATES.TEAM_PROPOSAL;
      }
    }
    return true;
  }

  toggleTeamMember(playerId) {
    if (this.state.phase !== STATES.TEAM_PROPOSAL) return false;
    if (playerId < 0 || playerId >= this.state.players.length) return false;
    const idx = this.state.proposedTeam.indexOf(playerId);
    if (idx >= 0) {
      this.state.proposedTeam.splice(idx, 1);
      return true;
    }
    const { teamSize } = this.getCurrentMissionConfig();
    if (this.state.proposedTeam.length >= teamSize) {
      return false;
    }
    this.state.proposedTeam.push(playerId);
    return true;
  }

  submitProposedTeam() {
    if (this.state.phase !== STATES.TEAM_PROPOSAL) return false;
    const { teamSize } = this.getCurrentMissionConfig();
    if (this.state.proposedTeam.length !== teamSize) return false;

    this.state.phase = STATES.TEAM_VOTE;
    this.state.voteBannerActive = false;
    this.state.lastVoteResult = null;
    this.state.quickVotes = {};
    this.state.secretVoteBallots = {};
    for (const p of this.state.players) {
      this.state.quickVotes[p.id] = true; // default APPROVE in Mode A
    }
    this.state.secretVoteQueue = this.state.players.map((p) => p.id);
    this.state.secretVoteCursor = 0;
    return true;
  }

  setQuickVote(playerId, approve) {
    if (this.state.phase !== STATES.TEAM_VOTE || this.state.voteBannerActive) return false;
    if (playerId < 0 || playerId >= this.state.players.length) return false;
    this.state.quickVotes[playerId] = Boolean(approve);
    return true;
  }

  toggleQuickVote(playerId) {
    if (this.state.phase !== STATES.TEAM_VOTE || this.state.voteBannerActive) return false;
    if (playerId < 0 || playerId >= this.state.players.length) return false;
    this.state.quickVotes[playerId] = !this.state.quickVotes[playerId];
    return true;
  }

  submitQuickVotes() {
    if (this.state.phase !== STATES.TEAM_VOTE || this.state.voteBannerActive) return false;
    this._resolveVotes({ ...this.state.quickVotes });
    return true;
  }

  getCurrentSecretVoter() {
    if (this.state.phase !== STATES.TEAM_VOTE || this.state.voteBannerActive) return null;
    const id = this.state.secretVoteQueue[this.state.secretVoteCursor];
    return id !== undefined ? this.state.players[id] : null;
  }

  submitSecretVote(approve) {
    if (this.state.phase !== STATES.TEAM_VOTE || this.state.voteBannerActive) return false;
    const voter = this.getCurrentSecretVoter();
    if (!voter) return false;
    this.state.secretVoteBallots[voter.id] = Boolean(approve);
    this.state.secretVoteCursor += 1;
    if (this.state.secretVoteCursor >= this.state.secretVoteQueue.length) {
      this._resolveVotes({ ...this.state.secretVoteBallots });
    }
    return true;
  }

  _resolveVotes(ballots) {
    let approvals = 0;
    let rejections = 0;
    const approverIds = [];
    const rejecterIds = [];

    for (const p of this.state.players) {
      const approved = Boolean(ballots[p.id]);
      p.lastVote = approved;
      if (approved) {
        approvals++;
        approverIds.push(p.id);
      } else {
        rejections++;
        rejecterIds.push(p.id);
      }
    }

    // Strict majority approves; exact tie or majority reject => REJECTED.
    const approved = approvals > rejections;
    if (approved) {
      this.state.consecutiveRejections = 0;
    } else {
      this.state.consecutiveRejections += 1;
    }

    this.state.lastVoteResult = {
      missionNumber: this.state.missionIndex + 1,
      leaderId: this.state.leaderIndex,
      teamIds: this.state.proposedTeam.slice(),
      approvals,
      rejections,
      approverIds,
      rejecterIds,
      approved,
    };

    this.state.history.push({
      type: 'VOTE',
      missionNumber: this.state.missionIndex + 1,
      leaderId: this.state.leaderIndex,
      teamIds: this.state.proposedTeam.slice(),
      approverIds,
      rejecterIds,
      approved,
      missionOutcome: null,
      sabotageCount: null,
    });

    if (!approved && this.state.consecutiveRejections >= 5) {
      this.state.winner = FACTIONS.SPY;
      this.state.winReason = 'FIVE_REJECTIONS';
      this.state.phase = STATES.GAME_OVER;
      this.state.voteBannerActive = false;
      return;
    }

    this.state.voteBannerActive = true;
  }

  finishVoteBanner() {
    if (this.state.phase !== STATES.TEAM_VOTE || !this.state.voteBannerActive) return false;
    const approved = this.state.lastVoteResult?.approved;
    this.state.voteBannerActive = false;

    if (approved) {
      this.state.phase = STATES.MISSION_EXECUTION;
      this.state.missionQueue = this.state.proposedTeam.slice();
      this.state.missionCursor = 0;
      this.state.missionSubmissions = [];
      this._prepareNextMissionTurn();
    } else {
      this.state.leaderIndex = (this.state.leaderIndex + 1) % this.state.players.length;
      this.state.proposedTeam = [];
      this.state.phase = STATES.TEAM_PROPOSAL;
    }
    return true;
  }

  _prepareNextMissionTurn() {
    const swap = this._rng() >= 0.5;
    this.state.missionTurn = {
      terminalOpen: false,
      cardOrder: swap
        ? [MISSION_CARDS.SABOTAGE, MISSION_CARDS.SUCCESS]
        : [MISSION_CARDS.SUCCESS, MISSION_CARDS.SABOTAGE],
      selectedCard: null,
      awaitingConfirm: false,
      warning: null,
    };
  }

  getCurrentMissionAgent() {
    if (this.state.phase !== STATES.MISSION_EXECUTION) return null;
    const id = this.state.missionQueue[this.state.missionCursor];
    return id !== undefined ? this.state.players[id] : null;
  }

  getMissionCardOrder() {
    return this.state.missionTurn.cardOrder.slice();
  }

  openMissionTerminal() {
    if (this.state.phase !== STATES.MISSION_EXECUTION) return false;
    this.state.missionTurn.terminalOpen = true;
    this.state.missionTurn.selectedCard = null;
    this.state.missionTurn.awaitingConfirm = false;
    this.state.missionTurn.warning = null;
    return true;
  }

  selectMissionCard(card) {
    if (this.state.phase !== STATES.MISSION_EXECUTION || !this.state.missionTurn.terminalOpen) return false;
    if (card !== MISSION_CARDS.SUCCESS && card !== MISSION_CARDS.SABOTAGE) return false;
    this.state.missionTurn.selectedCard = card;
    this.state.missionTurn.awaitingConfirm = false;
    this.state.missionTurn.warning = null;
    return true;
  }

  confirmMissionCard() {
    if (this.state.phase !== STATES.MISSION_EXECUTION || !this.state.missionTurn.terminalOpen) {
      return { ok: false, blockedReason: 'TERMINAL_CLOSED' };
    }
    const agent = this.getCurrentMissionAgent();
    const card = this.state.missionTurn.selectedCard;
    if (!agent || !card) {
      return { ok: false, blockedReason: 'NO_CARD_SELECTED' };
    }
    if (agent.faction === FACTIONS.RESISTANCE && card === MISSION_CARDS.SABOTAGE) {
      this.state.missionTurn.warning = 'Protocolo bloqueado: agentes da Resistência só podem enviar SUCESSO.';
      this.state.missionTurn.awaitingConfirm = false;
      return { ok: false, blockedReason: 'RESISTANCE_ONLY_SUCCESS' };
    }

    this.state.missionSubmissions.push(card);
    this.state.missionCursor += 1;

    if (this.state.missionCursor >= this.state.missionQueue.length) {
      const cfg = this.getCurrentMissionConfig();
      const shuffledCards = shuffle(this.state.missionSubmissions, this._rng);
      const sabotageCount = shuffledCards.filter((c) => c === MISSION_CARDS.SABOTAGE).length;
      const outcome = sabotageCount >= cfg.failsRequired ? FACTIONS.SPY : FACTIONS.RESISTANCE;

      this.state.missionReveal = {
        cards: shuffledCards,
        revealedCount: 0,
        sabotageCount,
        failsRequired: cfg.failsRequired,
        outcome,
      };
      this.state.phase = STATES.MISSION_REVEAL;
    } else {
      this._prepareNextMissionTurn();
    }
    return { ok: true };
  }

  advanceMissionReveal() {
    if (this.state.phase !== STATES.MISSION_REVEAL) return false;
    if (this.state.missionReveal.revealedCount >= this.state.missionReveal.cards.length) return false;
    this.state.missionReveal.revealedCount += 1;
    return true;
  }

  finishMissionReveal() {
    if (this.state.phase !== STATES.MISSION_REVEAL) return false;
    if (this.state.missionReveal.revealedCount < this.state.missionReveal.cards.length) return false;

    const { outcome, sabotageCount } = this.state.missionReveal;
    this.state.missionResults[this.state.missionIndex] = {
      missionNumber: this.state.missionIndex + 1,
      teamIds: this.state.proposedTeam.slice(),
      sabotageCount,
      outcome,
    };

    // Attach mission result to the last approved vote entry in history.
    for (let i = this.state.history.length - 1; i >= 0; i--) {
      if (this.state.history[i].approved && this.state.history[i].missionOutcome === null) {
        this.state.history[i].missionOutcome = outcome;
        this.state.history[i].sabotageCount = sabotageCount;
        break;
      }
    }

    if (outcome === FACTIONS.RESISTANCE) {
      this.state.resistanceScore += 1;
    } else {
      this.state.spyScore += 1;
    }

    if (this.state.spyScore >= 3) {
      this.state.winner = FACTIONS.SPY;
      this.state.winReason = 'THREE_SABOTAGED_MISSIONS';
      this.state.phase = STATES.GAME_OVER;
      return true;
    }

    if (this.state.resistanceScore >= 3) {
      if (this.state.config.mode === MODES.COMPLETE) {
        const assassin = this.state.players.find((p) => p.role === ROLES.ASSASSIN);
        this.state.assassination = {
          assassinId: assassin ? assassin.id : null,
          targetId: null,
          hitCommander: null,
        };
        this.state.phase = STATES.ASSASSINATION;
      } else {
        this.state.winner = FACTIONS.RESISTANCE;
        this.state.winReason = 'THREE_SUCCESSFUL_MISSIONS';
        this.state.phase = STATES.GAME_OVER;
      }
      return true;
    }

    this.state.missionIndex += 1;
    this.state.leaderIndex = (this.state.leaderIndex + 1) % this.state.players.length;
    this.state.proposedTeam = [];
    this.state.phase = STATES.TEAM_PROPOSAL;
    return true;
  }

  submitAssassination(targetPlayerId) {
    if (this.state.phase !== STATES.ASSASSINATION) {
      throw new Error('Fase atual não é ASSASSINATION.');
    }
    const target = this.state.players[targetPlayerId];
    if (!target) {
      throw new RangeError(`Alvo inválido: ${targetPlayerId}`);
    }
    if (target.faction !== FACTIONS.RESISTANCE) {
      throw new Error('O Assassino só pode escolher um jogador da Resistência.');
    }

    const hitCommander = target.role === ROLES.COMMANDER;
    this.state.assassination.targetId = targetPlayerId;
    this.state.assassination.hitCommander = hitCommander;
    this.state.winner = hitCommander ? FACTIONS.SPY : FACTIONS.RESISTANCE;
    this.state.winReason = hitCommander ? 'COMMANDER_ASSASSINATED' : 'ASSASSINATION_MISSED';
    this.state.phase = STATES.GAME_OVER;
    return { hitCommander, winner: this.state.winner };
  }
}


// === src/core/bot-ai.js ===



class BotAI {
  constructor(rng = Math.random) {
    this._rng = rng;
  }

  computeSuspicionScores(botPlayer, gameState) {
    const scores = new Map();
    for (const p of gameState.players) {
      scores.set(p.id, p.id === botPlayer.id ? 0 : 0.25);
    }

    const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
    if (botPlayer.role === ROLES.COMMANDER) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, 0.98);
      }
    } else if (botPlayer.role === ROLES.BODYGUARD) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, 0.12);
      }
    } else if (botPlayer.faction === FACTIONS.SPY) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, 0.95);
      }
    }

    // Update from failed and successful missions in history
    for (const entry of gameState.history) {
      if (!entry.approved || !entry.missionOutcome) continue;
      const n = Math.max(1, entry.teamIds.length);
      if (entry.missionOutcome === FACTIONS.SPY) {
        const delta = (entry.sabotageCount || 1) / n;
        for (const id of entry.teamIds) {
          if (id === botPlayer.id) continue;
          const prev = scores.get(id) ?? 0.25;
          scores.set(id, Math.min(1, prev + delta * 0.6));
        }
        // Slight suspicion on players who approved a failed mission
        for (const id of entry.approverIds) {
          if (id === botPlayer.id) continue;
          const prev = scores.get(id) ?? 0.25;
          scores.set(id, Math.min(1, prev + 0.06));
        }
      } else {
        for (const id of entry.teamIds) {
          if (id === botPlayer.id) continue;
          const prev = scores.get(id) ?? 0.25;
          scores.set(id, Math.max(0.02, prev - 0.12));
        }
      }
    }

    // Conhecimento de papel NÃO decai: missão de sucesso com um espião
    // conhecido na equipe não pode "limpar" quem o Comandante já identificou
    // (nem um aliado que o espião conhece). Reaplica o piso após o histórico.
    if (botPlayer.role === ROLES.COMMANDER) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, Math.max(scores.get(known.id) ?? 0, 0.98));
      }
    } else if (botPlayer.faction === FACTIONS.SPY) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, Math.max(scores.get(known.id) ?? 0, 0.95));
      }
    }

    return scores;
  }

  proposeTeam(botPlayer, gameState) {
    const { teamSize } = getMissionConfig(gameState.players.length, gameState.missionIndex);
    const scores = this.computeSuspicionScores(botPlayer, gameState);

    if (botPlayer.faction === FACTIONS.SPY) {
      const { failsRequired } = getMissionConfig(gameState.players.length, gameState.missionIndex);
      const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
      const knownAllies = new Set(knowledge.knownPlayers.map((k) => k.id));
      const picked = [botPlayer.id];

      // Missão 4 com 7+ jogadores exige 2 sabotagens: sozinho o líder
      // espião NUNCA derruba a missão, então ele leva um aliado conhecido
      // na maioria das vezes (não sempre, para não virar padrão óbvio).
      // Espião Cego não conhece aliados, então não tem quem levar.
      if (failsRequired > 1 && knownAllies.size > 0 && teamSize > 1 && this._rng() < 0.9) {
        const ally = [...knownAllies]
          .map((id) => ({ id, jitter: this._rng() }))
          .sort((a, b) => a.jitter - b.jitter)[0];
        picked.push(ally.id);
      }

      const others = gameState.players
        .filter((p) => p.id !== botPlayer.id && !picked.includes(p.id))
        .map((p) => {
          const isAlly = knownAllies.has(p.id);
          // Para aliado, a suspeita "interna" (0.95) não é a suspeita da
          // mesa; usa a base pública para ele poder entrar às vezes também
          // nas missões de 1 sabotagem, sem lotar a equipe de espiões.
          const publicSuspicion = isAlly ? 0.25 : (scores.get(p.id) ?? 0.25);
          return {
            id: p.id,
            weight: (isAlly ? 0.45 : 0.2) + publicSuspicion * 0.4 + this._rng() * 0.25,
          };
        })
        .sort((a, b) => a.weight - b.weight);

      for (const item of others) {
        if (picked.length >= teamSize) break;
        picked.push(item.id);
      }
      return picked.slice(0, teamSize);
    }

    // Resistance (including Commander & Bodyguard): pick self + lowest-suspicion players
    const ranked = gameState.players
      .filter((p) => p.id !== botPlayer.id)
      .map((p) => ({
        id: p.id,
        score: (scores.get(p.id) ?? 0.25) + this._rng() * 0.08,
      }))
      .sort((a, b) => a.score - b.score);

    const team = [botPlayer.id];
    for (const item of ranked) {
      if (team.length >= teamSize) break;
      team.push(item.id);
    }
    return team.slice(0, teamSize);
  }

  voteTeam(botPlayer, gameState) {
    const team = gameState.proposedTeam;
    const isLastChance = gameState.consecutiveRejections >= 4;

    if (botPlayer.faction === FACTIONS.SPY) {
      if (isLastChance) return false; // Try to force 5th consecutive rejection win!
      const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
      const spyTeamIds = new Set([botPlayer.id, ...knowledge.knownPlayers.map((k) => k.id)]);
      const knownSpiesOnTeam = team.filter((id) => spyTeamIds.has(id)).length;
      if (knownSpiesOnTeam > 0) {
        // Missão que exige 2 sabotagens com só 1 espião conhecido na equipe
        // não cai: o espião costuma rejeitar para tentar uma equipe melhor.
        const { failsRequired } = getMissionConfig(gameState.players.length, gameState.missionIndex);
        if (failsRequired > 1 && knownSpiesOnTeam < failsRequired) {
          return this._rng() < 0.3;
        }
        return true;
      }
      // Occasional bluff approval on Mission 1
      return gameState.missionIndex === 0 && this._rng() < 0.35;
    }

    // Resistance must approve on 5th proposal (4 rejections already) to avoid automatic Spy win
    if (isLastChance) return true;

    const scores = this.computeSuspicionScores(botPlayer, gameState);
    const maxSuspicion = Math.max(...team.map((id) => scores.get(id) ?? 0.25));

    if (botPlayer.role === ROLES.COMMANDER) {
      // Commander strongly rejects teams with known spies, with small stealth noise on M1
      if (maxSuspicion >= 0.9) return gameState.missionIndex === 0 && this._rng() < 0.1;
      return true;
    }

    if (gameState.missionIndex === 0) {
      return team.includes(botPlayer.id) || this._rng() < 0.65;
    }
    return maxSuspicion < 0.55;
  }

  // Assinaturas aceitas (compatível com a chamada antiga do app):
  //   executeMission(bot, state, alreadyPlannedSabotages)
  //   executeMission(bot, state, { alreadyPlannedSabotages, missionSubmissions })
  //   executeMission(bot, state, alreadyPlannedSabotages, { missionSubmissions })
  //   executeMission(bot, state, alreadyPlannedSabotages, { submittedSabotages })
  // missionSubmissions = cartas já submetidas nesta missão (humanos + bots);
  // submittedSabotages = quantas sabotagens já foram submetidas. Sem contexto
  // explícito, lê gameState.missionSubmissions durante MISSION_EXECUTION.
  // Sabotagens já submetidas por HUMANOS contam: se um humano espião já
  // sabotou o suficiente, o bot joga Sucesso em vez de se entregar à toa.
  executeMission(botPlayer, gameState, alreadyPlannedSabotages = 0, context = null) {
    if (botPlayer.faction === FACTIONS.RESISTANCE) {
      return MISSION_CARDS.SUCCESS;
    }

    const { failsRequired } = getMissionConfig(gameState.players.length, gameState.missionIndex);

    let planned = 0;
    let submitted = null;
    const readContext = (ctx) => {
      if (!ctx || typeof ctx !== 'object') return;
      if (Number.isFinite(ctx.alreadyPlannedSabotages)) {
        planned = Math.max(planned, ctx.alreadyPlannedSabotages);
      }
      if (Array.isArray(ctx.missionSubmissions)) {
        submitted = ctx.missionSubmissions.filter((c) => c === MISSION_CARDS.SABOTAGE).length;
      } else if (Number.isFinite(ctx.submittedSabotages)) {
        submitted = ctx.submittedSabotages;
      }
    };
    if (typeof alreadyPlannedSabotages === 'number' && Number.isFinite(alreadyPlannedSabotages)) {
      planned = alreadyPlannedSabotages;
    } else {
      readContext(alreadyPlannedSabotages);
    }
    readContext(context);
    if (submitted === null && gameState.phase === 'MISSION_EXECUTION'
      && Array.isArray(gameState.missionSubmissions)) {
      submitted = gameState.missionSubmissions
        .filter((c) => c === MISSION_CARDS.SABOTAGE).length;
    }
    // planned (bots) e submitted (humanos+bots) se sobrepõem: usa o maior,
    // nunca a soma, para não contar a mesma sabotagem duas vezes.
    const coveredSabotages = Math.max(planned, submitted ?? 0);

    // If the required sabotages are already covered, play Success to avoid revealing extra spies
    if (coveredSabotages >= failsRequired) {
      return MISSION_CARDS.SUCCESS;
    }

    // Mission 1 stealth rule (50% chance to build trust if spies aren't close to losing)
    if (gameState.missionIndex === 0 && gameState.resistanceScore < 2 && this._rng() < 0.5) {
      return MISSION_CARDS.SUCCESS;
    }

    return MISSION_CARDS.SABOTAGE;
  }

  chooseAssassinationTarget(botPlayer, gameState) {
    const resistancePlayers = gameState.players.filter((p) => p.faction === FACTIONS.RESISTANCE);
    if (resistancePlayers.length === 0) return 0;

    // Score which Resistance player most consistently rejected Spy-tainted teams.
    // Só contam os espiões que o Assassino CONHECE (ele mesmo + aliados da
    // revelação): o Espião Cego é desconhecido para ele, então rejeitar uma
    // equipe que só tinha o Cego não é sinal de Comandante.
    const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
    const spyIds = new Set([botPlayer.id, ...knowledge.knownPlayers.map((k) => k.id)]);
    const signal = new Map();
    for (const p of resistancePlayers) signal.set(p.id, this._rng() * 0.2);

    for (const entry of gameState.history) {
      const teamHasSpy = entry.teamIds.some((id) => spyIds.has(id));
      for (const id of entry.rejecterIds) {
        if (signal.has(id) && teamHasSpy) signal.set(id, signal.get(id) + 1.0);
      }
      for (const id of entry.approverIds) {
        if (signal.has(id) && !teamHasSpy) signal.set(id, signal.get(id) + 0.5);
      }
    }

    resistancePlayers.sort((a, b) => (signal.get(b.id) ?? 0) - (signal.get(a.id) ?? 0));
    return resistancePlayers[0].id;
  }
}


// === src/input/input-manager.js ===
const ACTIONS = Object.freeze({
  UP: 'UP',
  DOWN: 'DOWN',
  LEFT: 'LEFT',
  RIGHT: 'RIGHT',
  CONFIRM: 'CONFIRM',
  BACK: 'BACK',
  ACTION_X: 'ACTION_X',
  HISTORY: 'HISTORY',
  PREV_TAB: 'PREV_TAB',
  NEXT_TAB: 'NEXT_TAB',
  ADVANCE: 'ADVANCE',
  RULES_PAUSE: 'RULES_PAUSE',
});

const DIRECTION_ACTIONS = [ACTIONS.UP, ACTIONS.DOWN, ACTIONS.LEFT, ACTIONS.RIGHT];

const KEY_TO_ACTION = {
  ArrowUp: ACTIONS.UP,
  KeyW: ACTIONS.UP,
  ArrowDown: ACTIONS.DOWN,
  KeyS: ACTIONS.DOWN,
  ArrowLeft: ACTIONS.LEFT,
  KeyA: ACTIONS.LEFT,
  ArrowRight: ACTIONS.RIGHT,
  KeyD: ACTIONS.RIGHT,
  Enter: ACTIONS.CONFIRM,
  Space: ACTIONS.CONFIRM,
  Backspace: ACTIONS.BACK,
  Escape: ACTIONS.BACK,
  KeyX: ACTIONS.ACTION_X,
  KeyY: ACTIONS.HISTORY,
  KeyH: ACTIONS.HISTORY,
  Tab: ACTIONS.HISTORY,
  KeyQ: ACTIONS.PREV_TAB,
  KeyE: ACTIONS.NEXT_TAB,
  ShiftLeft: ACTIONS.ADVANCE,
  ShiftRight: ACTIONS.ADVANCE,
  KeyF: ACTIONS.ADVANCE,
  KeyM: ACTIONS.RULES_PAUSE,
  KeyP: ACTIONS.RULES_PAUSE,
};

// Standard Web Gamepad indices mapped to Nintendo Switch physical face/shoulder buttons.
// On Switch (nx.js & standard position layout):
//   0 = B (bottom), 1 = A (right), 2 = Y (left), 3 = X (top)
//   4 = L / SL, 5 = R / SR, 6 = ZL, 7 = ZR
//   8 = Minus (-), 9 = Plus (+)
//   12 = D-Pad Up, 13 = D-Pad Down, 14 = D-Pad Left, 15 = D-Pad Right
const GAMEPAD_BUTTON_MAP = [
  [0, ACTIONS.BACK],
  [1, ACTIONS.CONFIRM],
  [2, ACTIONS.HISTORY],
  [3, ACTIONS.ACTION_X],
  [4, ACTIONS.PREV_TAB],
  [5, ACTIONS.NEXT_TAB],
  [6, ACTIONS.PREV_TAB],
  [7, ACTIONS.NEXT_TAB],
  [8, ACTIONS.RULES_PAUSE],
  [9, ACTIONS.ADVANCE],
  [10, ACTIONS.RULES_PAUSE],
  [11, ACTIONS.RULES_PAUSE],
  [12, ACTIONS.UP],
  [13, ACTIONS.DOWN],
  [14, ACTIONS.LEFT],
  [15, ACTIONS.RIGHT],
];

const STICK_DEADZONE = 0.45;
const REPEAT_DELAY = 0.30;
const REPEAT_INTERVAL = 0.12;

class InputManager {
  constructor() {
    this._keysDown = new Set();
    this._prevHeld = new Set();
    this._prevPerPadHeld = new Map();
    this._repeatTimers = new Map();
    this._confirmHoldSeconds = 0;
    this._confirmHoldLockedUntilRelease = false;
  }

  setKeyState(code, isDown) {
    if (isDown) {
      this._keysDown.add(code);
    } else {
      this._keysDown.delete(code);
    }
  }

  clearKeys() {
    this._keysDown.clear();
  }

  resetConfirmHold() {
    this._confirmHoldSeconds = 0;
    this._confirmHoldLockedUntilRelease = true;
  }

  _collectPadActions(pad) {
    const held = new Set();
    if (!pad) return held;
    const buttons = pad.buttons || [];
    for (const [idx, action] of GAMEPAD_BUTTON_MAP) {
      if (buttons[idx] && buttons[idx].pressed) {
        held.add(action);
      }
    }
    const axes = pad.axes || [];
    const ax = Number(axes[0] || 0);
    const ay = Number(axes[1] || 0);
    if (ax < -STICK_DEADZONE) held.add(ACTIONS.LEFT);
    if (ax > STICK_DEADZONE) held.add(ACTIONS.RIGHT);
    if (ay < -STICK_DEADZONE) held.add(ACTIONS.UP);
    if (ay > STICK_DEADZONE) held.add(ACTIONS.DOWN);
    return held;
  }

  _collectHeldActions(gamepads) {
    const held = new Set();

    for (const code of this._keysDown) {
      const action = KEY_TO_ACTION[code];
      if (action) held.add(action);
    }

    const perPadHeld = [];
    if (Array.isArray(gamepads)) {
      gamepads.forEach((pad, idx) => {
        // Slot vazio (null) fica null: quem conta controles conectados
        // não pode confundir slot vazio com controle presente.
        if (!pad) {
          perPadHeld[idx] = null;
          return;
        }
        const padActions = this._collectPadActions(pad);
        perPadHeld[idx] = padActions;
        for (const a of padActions) held.add(a);
      });
    }

    return { held, perPadHeld };
  }

  update(dt, gamepads = []) {
    const clampedDt = Math.min(Math.max(dt || 0, 0), 0.5);
    const { held, perPadHeld } = this._collectHeldActions(gamepads);
    const pressed = new Set();
    const perPadPressed = [];

    perPadHeld.forEach((padSet, idx) => {
      if (!padSet) {
        perPadPressed[idx] = null;
        this._prevPerPadHeld.delete(idx);
        return;
      }
      const prevSet = this._prevPerPadHeld.get(idx) || new Set();
      const padEdge = new Set();
      for (const a of padSet) {
        if (!prevSet.has(a)) padEdge.add(a);
      }
      perPadPressed[idx] = padEdge;
      this._prevPerPadHeld.set(idx, padSet);
    });

    for (const action of held) {
      if (!this._prevHeld.has(action)) {
        pressed.add(action);
        if (DIRECTION_ACTIONS.includes(action)) {
          this._repeatTimers.set(action, REPEAT_DELAY);
        }
      } else if (DIRECTION_ACTIONS.includes(action)) {
        const remaining = (this._repeatTimers.get(action) ?? REPEAT_DELAY) - clampedDt;
        if (remaining <= 0) {
          pressed.add(action);
          this._repeatTimers.set(action, REPEAT_INTERVAL);
        } else {
          this._repeatTimers.set(action, remaining);
        }
      }
    }

    for (const action of DIRECTION_ACTIONS) {
      if (!held.has(action)) {
        this._repeatTimers.delete(action);
      }
    }

    if (held.has(ACTIONS.CONFIRM)) {
      if (!this._confirmHoldLockedUntilRelease) {
        this._confirmHoldSeconds += clampedDt;
      }
    } else {
      this._confirmHoldSeconds = 0;
      this._confirmHoldLockedUntilRelease = false;
    }

    this._prevHeld = held;

    return {
      pressed,
      held,
      perPadPressed,
      confirmHoldSeconds: this._confirmHoldSeconds,
    };
  }
}


// === src/audio/sound-fx.js ===
const SAMPLE_RATE = 22050;

function synthNotes(segments) {
  const totalSec = segments.reduce((acc, s) => Math.max(acc, (s.start || 0) + s.dur), 0);
  const length = Math.max(1, Math.ceil(totalSec * SAMPLE_RATE));
  const data = new Float32Array(length);

  for (const seg of segments) {
    const startIdx = Math.floor((seg.start || 0) * SAMPLE_RATE);
    const segLen = Math.floor(seg.dur * SAMPLE_RATE);
    const vol = seg.vol ?? 0.25;
    const wave = seg.wave || 'sine';
    const f0 = seg.freq;
    const f1 = seg.freqEnd ?? seg.freq;

    let phase = 0;
    for (let i = 0; i < segLen; i++) {
      const idx = startIdx + i;
      if (idx >= length) break;
      const t = i / Math.max(1, segLen - 1);
      const freq = f0 + (f1 - f0) * t;
      phase += (2 * Math.PI * freq) / SAMPLE_RATE;

      let sample = 0;
      if (wave === 'square') {
        sample = Math.sin(phase) >= 0 ? 0.65 : -0.65;
      } else if (wave === 'triangle') {
        sample = (2 / Math.PI) * Math.asin(Math.sin(phase));
      } else {
        sample = Math.sin(phase);
      }

      const attack = Math.min(1, i / Math.max(1, SAMPLE_RATE * 0.008));
      const release = Math.min(1, (segLen - i) / Math.max(1, SAMPLE_RATE * 0.03));
      const env = attack * release * (1 - t * 0.35);
      data[idx] = Math.max(-1, Math.min(1, data[idx] + sample * vol * env));
    }
  }
  return data;
}

const SOUND_RECIPES = {
  move: () => synthNotes([{ freq: 520, freqEnd: 620, dur: 0.045, vol: 0.14, wave: 'triangle' }]),
  confirm: () => synthNotes([
    { start: 0, freq: 523.25, dur: 0.06, vol: 0.20, wave: 'triangle' },
    { start: 0.055, freq: 783.99, dur: 0.10, vol: 0.22, wave: 'triangle' },
  ]),
  back: () => synthNotes([
    { start: 0, freq: 440, freqEnd: 290, dur: 0.09, vol: 0.18, wave: 'triangle' },
  ]),
  hold_tick: () => synthNotes([{ freq: 680, dur: 0.03, vol: 0.08, wave: 'sine' }]),
  curtain_closed: () => synthNotes([
    { start: 0, freq: 392, dur: 0.07, vol: 0.22, wave: 'sine' },
    { start: 0.08, freq: 523.25, dur: 0.12, vol: 0.24, wave: 'sine' },
  ]),
  countdown: () => synthNotes([{ freq: 660, dur: 0.11, vol: 0.24, wave: 'triangle' }]),
  countdown_go: () => synthNotes([
    { start: 0, freq: 880, dur: 0.22, vol: 0.28, wave: 'triangle' },
    { start: 0.02, freq: 1174.66, dur: 0.20, vol: 0.16, wave: 'sine' },
  ]),
  flip: () => synthNotes([{ freq: 300, freqEnd: 740, dur: 0.11, vol: 0.18, wave: 'triangle' }]),
  success: () => synthNotes([
    { start: 0, freq: 523.25, dur: 0.12, vol: 0.22, wave: 'triangle' },
    { start: 0.10, freq: 659.25, dur: 0.12, vol: 0.22, wave: 'triangle' },
    { start: 0.20, freq: 783.99, dur: 0.24, vol: 0.25, wave: 'sine' },
  ]),
  sabotage: () => synthNotes([
    { start: 0, freq: 240, freqEnd: 170, dur: 0.18, vol: 0.26, wave: 'square' },
    { start: 0.17, freq: 185, freqEnd: 110, dur: 0.26, vol: 0.28, wave: 'square' },
  ]),
  victory: () => synthNotes([
    { start: 0, freq: 523.25, dur: 0.12, vol: 0.24, wave: 'triangle' },
    { start: 0.11, freq: 659.25, dur: 0.12, vol: 0.24, wave: 'triangle' },
    { start: 0.22, freq: 783.99, dur: 0.14, vol: 0.24, wave: 'triangle' },
    { start: 0.35, freq: 1046.5, dur: 0.36, vol: 0.28, wave: 'sine' },
  ]),
  defeat: () => synthNotes([
    { start: 0, freq: 330, dur: 0.16, vol: 0.24, wave: 'square' },
    { start: 0.16, freq: 261.63, dur: 0.18, vol: 0.24, wave: 'square' },
    { start: 0.34, freq: 196, freqEnd: 150, dur: 0.35, vol: 0.26, wave: 'square' },
  ]),
};

class SoundFX {
  constructor() {
    this.muted = false;
    this.volume = 0.8;
    this.rumbleEnabled = true;
    this._ctx = null;
    this._buffers = new Map();
  }

  setMuted(flag) {
    this.muted = Boolean(flag);
  }

  setVolume(val) {
    const v = Number(val);
    if (!Number.isNaN(v)) {
      this.volume = Math.max(0, Math.min(1, v));
      this.muted = this.volume === 0;
    }
  }

  setRumble(flag) {
    this.rumbleEnabled = Boolean(flag);
  }

  // resume() pode não retornar Promise (nx.js) ou até lançar: nunca
  // assume .catch nem deixa exceção escapar.
  _resumeCtx() {
    try {
      if (this._ctx && this._ctx.state === 'suspended' && typeof this._ctx.resume === 'function') {
        const result = this._ctx.resume();
        if (result && typeof result.catch === 'function') {
          result.catch(() => {});
        }
      }
    } catch {
      // Áudio é opcional: segue mudo sem quebrar o jogo.
    }
  }

  unlock() {
    // Idempotente e sem throw: pode ser chamado a cada input.
    try {
      if (this._ctx) {
        this._resumeCtx();
        return;
      }
      const AudioCtx = globalThis.AudioContext || globalThis.webkitAudioContext;
      if (!AudioCtx) return;
      this._ctx = new AudioCtx();
      this._resumeCtx();
    } catch {
      this._ctx = null;
    }
  }

  _getBuffer(name) {
    if (!this._ctx || !SOUND_RECIPES[name]) return null;
    if (this._buffers.has(name)) return this._buffers.get(name);
    try {
      const pcm = SOUND_RECIPES[name]();
      const buffer = this._ctx.createBuffer(1, pcm.length, SAMPLE_RATE);
      buffer.getChannelData(0).set(pcm);
      this._buffers.set(name, buffer);
      return buffer;
    } catch {
      return null;
    }
  }

  play(name) {
    if (this.muted || this.volume <= 0) return;
    if (!this._ctx) this.unlock();
    const buffer = this._getBuffer(name);
    if (!buffer || !this._ctx) return;
    let src = null;
    let gain = null;
    try {
      src = this._ctx.createBufferSource();
      gain = this._ctx.createGain();
      gain.gain.value = this.volume;
      src.buffer = buffer;
      src.connect(gain);
      gain.connect(this._ctx.destination);
      // Desconecta os nós ao terminar para não acumular grafo de áudio.
      src.onended = () => {
        try { src.disconnect(); } catch { /* já desconectado */ }
        try { gain.disconnect(); } catch { /* já desconectado */ }
        src.onended = null;
      };
      src.start(0);
    } catch {
      try { if (src) src.disconnect(); } catch { /* ignora */ }
      try { if (gain) gain.disconnect(); } catch { /* ignora */ }
      // Graceful silent fallback if audio output is restricted.
    }
  }

  vibrate(ms = 40) {
    if (!this.rumbleEnabled) return;
    try {
      const pads = typeof navigator !== 'undefined' && navigator.getGamepads ? navigator.getGamepads() : [];
      for (const pad of pads || []) {
        if (pad && pad.vibrationActuator && typeof pad.vibrationActuator.playEffect === 'function') {
          const result = pad.vibrationActuator.playEffect('dual-rumble', {
            duration: ms,
            strongMagnitude: 0.35,
            weakMagnitude: 0.25,
          });
          if (result && typeof result.catch === 'function') {
            result.catch(() => {});
          }
          break;
        }
      }
    } catch {
      // Rumble is strictly optional.
    }
  }
}


// === src/render/theme.js ===
const THEME = Object.freeze({
  WIDTH: 1280,
  HEIGHT: 720,
  SAFE: Object.freeze({
    left: 64,
    right: 1216,
    top: 36,
    bottom: 684,
    width: 1152,
    height: 648,
  }),
  COLORS: Object.freeze({
    bg: '#060911',
    bgElevated: '#0C1220',
    headerBg: '#0B111E',
    cardBg: '#121A2A',
    cardBgTop: '#182236',
    cardBgHover: '#19263D',
    cardBorder: '#243247',
    cardRim: 'rgba(255, 255, 255, 0.08)',
    focus: '#FACC15',
    focusGlow: 'rgba(250, 204, 21, 0.36)',
    resistance: '#0EA5E9',
    resistanceDeep: '#092B47',
    commander: '#38BDF8',
    bodyguard: '#14B8A6',
    spy: '#EF4444',
    spyDeep: '#3E0B14',
    assassin: '#F43F5E',
    falseCommander: '#A855F7',
    deepCover: '#F97316',
    blindSpy: '#EC4899',
    approve: '#22C55E',
    reject: '#EF4444',
    textPrimary: '#F8FAFC',
    textSecondary: '#94A3B8',
    textMuted: '#64748B',
    overlayBg: 'rgba(5, 8, 15, 0.92)',
  }),
  AVATAR_COLORS: Object.freeze([
    '#38BDF8', '#F472B6', '#34D399', '#FBBF24', '#A78BFA',
    '#FB7185', '#2DD4BF', '#FB923C', '#818CF8', '#A3E635',
  ]),
  // Famílias curtas de propósito: no Switch nenhuma fonte nomeada longa
  // existe e o parser de fonte roda a cada atribuição de ctx.font.
  // "Bahnschrift" mantém o visual aprovado no preview web; no console
  // cai direto no sans-serif do sistema.
  DISPLAY_FONT: '"Bahnschrift", sans-serif',
  FONT_FAMILY: 'sans-serif',
});

// Cache das strings de fonte por peso+tamanho: sem isso cada frame
// recriava ~100 strings idênticas (85-102x/frame medido na auditoria).
const fontStringCache = new Map();
const displayFontStringCache = new Map();

function font(size, weight = '700') {
  const key = `${weight}|${size}`;
  let cached = fontStringCache.get(key);
  if (cached === undefined) {
    cached = `${weight} ${size}px ${THEME.FONT_FAMILY}`;
    fontStringCache.set(key, cached);
  }
  return cached;
}

// v1.1.3 (log real v1.1.2): cada frame desenhado somava ~70MiB ao arena
// nativo e GC nao devolvia. Suspeito: "Bahnschrift" nao existe no Switch e
// o fallback de fonte pode recriar typeface/cache a cada fillText. No
// console a fonte de display vira so sans-serif (a do sistema); o preview
// web mantem Bahnschrift e o visual aprovado.
let displayFontFamily = THEME.DISPLAY_FONT;
function setSwitchFontMode(enabled) {
  displayFontFamily = enabled ? THEME.FONT_FAMILY : THEME.DISPLAY_FONT;
  displayFontStringCache.clear();
}
function getDisplayFontFamily() {
  return displayFontFamily;
}

function displayFont(size, weight = '800') {
  const key = `${weight}|${size}`;
  let cached = displayFontStringCache.get(key);
  if (cached === undefined) {
    cached = `${weight} ${size}px ${displayFontFamily}`;
    displayFontStringCache.set(key, cached);
  }
  return cached;
}

// v1.1.4: atribuir ctx.font reparseia a string e pode recriar typeface no
// motor nativo; textos seguidos com a mesma fonte nao reatribuem. WeakMap
// por ctx (tela + canvases do cache) sem vazar referencia.
const lastFontByCtx = new WeakMap();
function setFont(ctx, value) {
  if (!ctx) return;
  if (lastFontByCtx.get(ctx) === value) return;
  lastFontByCtx.set(ctx, value);
  ctx.font = value;
}


// === src/render/animator.js ===
function easeOutCubic(t) {
  const c = Math.max(0, Math.min(1, t));
  return 1 - Math.pow(1 - c, 3);
}

function easeOutBack(t) {
  const c = Math.max(0, Math.min(1, t));
  const c1 = 1.70158;
  const c3 = c1 + 1;
  return 1 + c3 * Math.pow(c - 1, 3) + c1 * Math.pow(c - 1, 2);
}

class Animator {
  constructor() {
    this.time = 0;
    this.shakeTimer = 0;
    this.shakeDuration = 0.001;
    this.shakeIntensity = 0;
    this.particles = [];
    this.rings = [];
    this.focusSpring = { active: false, x: 0, y: 0, w: 0, h: 0 };
    this._shakeOffset = { x: 0, y: 0 };
    this.ambientDots = Array.from({ length: 20 }, (_, i) => ({
      x: ((i * 211) % 1280),
      y: ((i * 137) % 720),
      r: 1.4 + (i % 3) * 0.8,
      speed: 7 + (i % 5) * 3.5,
      color: i % 2 === 0 ? 'rgba(14, 165, 233, 0.14)' : 'rgba(239, 68, 68, 0.12)',
    }));
  }

  update(dt) {
    const step = Math.min(Math.max(dt || 0, 0), 0.05);
    this.time += step;

    if (this.shakeTimer > 0) {
      this.shakeTimer = Math.max(0, this.shakeTimer - step);
    }

    for (const d of this.ambientDots) {
      d.y -= d.speed * step;
      if (d.y < -10) d.y = 730;
    }

    for (let i = this.rings.length - 1; i >= 0; i--) {
      const ring = this.rings[i];
      ring.age += step;
      if (ring.age >= ring.duration) {
        this.rings.splice(i, 1);
      }
    }

    for (let i = this.particles.length - 1; i >= 0; i--) {
      const p = this.particles[i];
      p.life -= step;
      if (p.life <= 0) {
        this.particles.splice(i, 1);
        continue;
      }
      p.x += p.vx * step;
      p.y += p.vy * step;
      p.vy += 260 * step;
      p.rot += p.vrot * step;
    }
  }

  trackFocusRect(targetRect, dt = 0.016) {
    if (!targetRect) {
      this.focusSpring.active = false;
      return null;
    }
    if (!this.focusSpring.active) {
      this.focusSpring = { active: true, x: targetRect.x, y: targetRect.y, w: targetRect.w, h: targetRect.h };
      return this.focusSpring;
    }
    const alpha = 1 - Math.exp(-20 * Math.min(dt, 0.05));
    this.focusSpring.x += (targetRect.x - this.focusSpring.x) * alpha;
    this.focusSpring.y += (targetRect.y - this.focusSpring.y) * alpha;
    this.focusSpring.w += (targetRect.w - this.focusSpring.w) * alpha;
    this.focusSpring.h += (targetRect.h - this.focusSpring.h) * alpha;
    return this.focusSpring;
  }

  spawnPulseRing(x, y, color = '#FACC15', maxRadius = 110, duration = 0.45) {
    this.rings.push({ x, y, color, maxRadius, duration, age: 0 });
  }

  triggerShake(intensity = 10, duration = 0.28) {
    this.shakeIntensity = intensity;
    this.shakeDuration = Math.max(0.05, duration);
    this.shakeTimer = this.shakeDuration;
  }

  getShakeOffset() {
    // Objeto reutilizado (lido na hora por quem chama): zero alocação/frame.
    if (this.shakeTimer <= 0) {
      this._shakeOffset.x = 0;
      this._shakeOffset.y = 0;
      return this._shakeOffset;
    }
    const ratio = this.shakeTimer / this.shakeDuration;
    const amp = this.shakeIntensity * ratio;
    this._shakeOffset.x = Math.sin(this.time * 75) * amp;
    this._shakeOffset.y = Math.cos(this.time * 63) * amp * 0.7;
    return this._shakeOffset;
  }

  spawnVictoryBurst(primaryColor = '#0EA5E9') {
    const palette = [primaryColor, '#FACC15', '#F9FAFB', '#22C55E'];
    for (let i = 0; i < 64; i++) {
      const angle = (Math.PI * 2 * i) / 64 + (i % 5) * 0.07;
      const speed = 150 + (i % 7) * 55;
      this.particles.push({
        x: 640 + ((i % 9) - 4) * 28,
        y: 250 + ((i % 5) - 2) * 18,
        vx: Math.cos(angle) * speed,
        vy: Math.sin(angle) * speed - 130,
        size: 5 + (i % 6),
        color: palette[i % palette.length],
        life: 1.6 + (i % 4) * 0.35,
        maxLife: 2.4,
        rot: i * 0.4,
        vrot: (i % 2 === 0 ? 1 : -1) * 5,
      });
    }
  }

  renderParticles(ctx) {
    // Anéis não mexem na transform: sem save/restore por anel, só
    // restaura o globalAlpha no fim.
    for (const ring of this.rings) {
      const t = easeOutCubic(ring.age / ring.duration);
      ctx.globalAlpha = Math.max(0, (1 - t) * 0.65);
      ctx.strokeStyle = ring.color;
      ctx.lineWidth = Math.max(1.5, 5 * (1 - t));
      ctx.beginPath();
      ctx.arc(ring.x, ring.y, 18 + ring.maxRadius * t, 0, Math.PI * 2);
      ctx.stroke();
    }
    if (this.rings.length > 0) ctx.globalAlpha = 1;

    for (const p of this.particles) {
      ctx.save();
      ctx.globalAlpha = Math.max(0, Math.min(1, p.life / 0.8));
      ctx.translate(p.x, p.y);
      ctx.rotate(p.rot);
      ctx.fillStyle = p.color;
      ctx.fillRect(-p.size / 2, -p.size / 2, p.size, p.size * 0.65);
      ctx.restore();
    }
  }
}


// === src/render/sprites.js ===
const SPRITE_KEYS = Object.freeze([
  'resistance_shield',
  'spy_mask',
  'commander_star',
  'bodyguard_shield',
  'false_commander',
  'assassin_crosshair',
  'deep_cover',
  'blind_spy',
  'leader_crown',
  'card_success',
  'card_sabotage',
  'skull_alert',
]);

class SpriteBank {
  constructor() {
    this._images = new Map();
    this._loading = new Set();
    this._vectorOnly = false;
    this.stats = { imageDraws: 0, vectorDraws: 0 };
  }

  loadedCount() {
    return this._images.size;
  }

  // Modo de emergência de memória (v1.1.2): só desenho vetorial, sem
  // drawImage de PNG, para não alocar superfícies nativas novas.
  setVectorOnly(enabled) {
    this._vectorOnly = !!enabled;
  }

  loadAll(baseUrl = '', dataUrlMap = null) {
    if (typeof globalThis.Image === 'undefined') return;
    const queue = [];
    for (const key of SPRITE_KEYS) {
      if (this._images.has(key) || this._loading.has(key)) continue;
      const src = dataUrlMap && dataUrlMap[key]
        ? dataUrlMap[key]
        : baseUrl
          ? `${baseUrl.replace(/\/$/, '')}/${key}.png`
          : null;
      if (!src) continue;
      queue.push({ key, src });
    }

    // Escalonado: no máximo 2 decodes por vez (disparar os 12 de uma vez
    // engasga o boot no Switch). Cada onload/onerror libera o próximo;
    // o fallback vetorial cobre os sprites que ainda não chegaram.
    const MAX_PARALLEL_LOADS = 2;
    let inFlight = 0;
    const pump = () => {
      while (inFlight < MAX_PARALLEL_LOADS && queue.length > 0) {
        const { key, src } = queue.shift();
        this._loading.add(key);
        inFlight++;
        let settled = false;
        let timer = null;
        const settle = () => {
          if (settled) return;
          settled = true;
          if (timer !== null && typeof clearTimeout === 'function') clearTimeout(timer);
          this._loading.delete(key);
          inFlight--;
          pump();
        };
        try {
          const img = new globalThis.Image();
          img.onload = () => {
            this._images.set(key, img);
            settle();
          };
          img.onerror = () => {
            // Vector fallback stays active seamlessly.
            settle();
          };
          // Se um decode travar sem onload/onerror, não segura a fila:
          // libera a vaga (a imagem ainda pode chegar depois via onload).
          if (typeof setTimeout === 'function') {
            timer = setTimeout(settle, 4000);
          }
          img.src = src;
        } catch {
          settle();
        }
      }
    };
    pump();
  }

  draw(ctx, key, x, y, size) {
    // Coordenadas/tamanho inteiros: evita resampling fracionário a cada
    // frame (ex.: sprites com "bob" senoidal na tela de título).
    const ix = Math.round(x);
    const iy = Math.round(y);
    const isize = Math.max(1, Math.round(size));
    const img = this._images.get(key);
    if (!this._vectorOnly && img && img.width > 0) {
      this.stats.imageDraws++;
      ctx.drawImage(img, ix, iy, isize, isize);
      return;
    }
    this.stats.vectorDraws++;
    this._drawVectorFallback(ctx, key, ix + isize / 2, iy + isize / 2, isize * 0.44);
  }

  _drawVectorFallback(ctx, key, cx, cy, r) {
    ctx.save();
    ctx.translate(cx, cy);
    ctx.lineJoin = 'round';
    ctx.lineCap = 'round';

    const drawShield = (fill, stroke) => {
      ctx.beginPath();
      ctx.moveTo(0, -r);
      ctx.lineTo(r * 0.88, -r * 0.66);
      ctx.lineTo(r * 0.80, r * 0.24);
      ctx.lineTo(0, r);
      ctx.lineTo(-r * 0.80, r * 0.24);
      ctx.lineTo(-r * 0.88, -r * 0.66);
      ctx.closePath();
      ctx.fillStyle = fill;
      ctx.fill();
      ctx.lineWidth = Math.max(2, r * 0.12);
      ctx.strokeStyle = stroke;
      ctx.stroke();
    };

    const drawStar = (outer, inner, fill, stroke) => {
      ctx.beginPath();
      for (let i = 0; i < 10; i++) {
        const ang = -Math.PI / 2 + (i * Math.PI) / 5;
        const rad = i % 2 === 0 ? outer : inner;
        const px = Math.cos(ang) * rad;
        const py = Math.sin(ang) * rad;
        if (i === 0) ctx.moveTo(px, py);
        else ctx.lineTo(px, py);
      }
      ctx.closePath();
      ctx.fillStyle = fill;
      ctx.fill();
      ctx.lineWidth = Math.max(1.5, r * 0.08);
      ctx.strokeStyle = stroke;
      ctx.stroke();
    };

    const drawCircleBadge = (fill, stroke) => {
      ctx.beginPath();
      ctx.arc(0, 0, r, 0, Math.PI * 2);
      ctx.fillStyle = fill;
      ctx.fill();
      ctx.lineWidth = Math.max(2, r * 0.12);
      ctx.strokeStyle = stroke;
      ctx.stroke();
    };

    if (key === 'resistance_shield' || key === 'card_success') {
      drawShield('#0B3B5E', '#0EA5E9');
      ctx.beginPath();
      ctx.moveTo(-r * 0.38, 0);
      ctx.lineTo(-r * 0.08, r * 0.34);
      ctx.lineTo(r * 0.44, -r * 0.30);
      ctx.strokeStyle = '#F9FAFB';
      ctx.lineWidth = Math.max(2.5, r * 0.16);
      ctx.stroke();
    } else if (key === 'spy_mask' || key === 'card_sabotage') {
      drawCircleBadge('#3B0D14', '#EF4444');
      ctx.beginPath();
      ctx.moveTo(-r * 0.45, -r * 0.45);
      ctx.lineTo(r * 0.45, r * 0.45);
      ctx.moveTo(r * 0.45, -r * 0.45);
      ctx.lineTo(-r * 0.45, r * 0.45);
      ctx.strokeStyle = '#F9FAFB';
      ctx.lineWidth = Math.max(2.5, r * 0.16);
      ctx.stroke();
    } else if (key === 'commander_star') {
      drawCircleBadge('#0C2F4D', '#38BDF8');
      drawStar(r * 0.65, r * 0.28, '#38BDF8', '#F9FAFB');
    } else if (key === 'bodyguard_shield') {
      drawShield('#0A3B3A', '#14B8A6');
      ctx.fillStyle = '#F9FAFB';
      ctx.fillRect(-r * 0.14, -r * 0.45, r * 0.28, r * 0.90);
      ctx.fillRect(-r * 0.45, -r * 0.14, r * 0.90, r * 0.28);
    } else if (key === 'false_commander') {
      drawCircleBadge('#2E104E', '#A855F7');
      drawStar(r * 0.62, r * 0.26, '#A855F7', '#F43F5E');
      ctx.beginPath();
      ctx.moveTo(-r * 0.6, r * 0.6);
      ctx.lineTo(r * 0.6, -r * 0.6);
      ctx.strokeStyle = '#EF4444';
      ctx.lineWidth = Math.max(2.5, r * 0.14);
      ctx.stroke();
    } else if (key === 'assassin_crosshair') {
      drawCircleBadge('#380B18', '#F43F5E');
      ctx.beginPath();
      ctx.arc(0, 0, r * 0.55, 0, Math.PI * 2);
      ctx.strokeStyle = '#F9FAFB';
      ctx.lineWidth = Math.max(2, r * 0.08);
      ctx.stroke();
      ctx.beginPath();
      ctx.moveTo(0, -r * 0.9);
      ctx.lineTo(0, r * 0.9);
      ctx.moveTo(-r * 0.9, 0);
      ctx.lineTo(r * 0.9, 0);
      ctx.strokeStyle = '#F43F5E';
      ctx.lineWidth = Math.max(2, r * 0.10);
      ctx.stroke();
    } else if (key === 'deep_cover') {
      drawCircleBadge('#3B1C08', '#F97316');
      ctx.beginPath();
      ctx.moveTo(0, -r * 0.55);
      ctx.lineTo(r * 0.52, r * 0.48);
      ctx.lineTo(-r * 0.52, r * 0.48);
      ctx.closePath();
      ctx.fillStyle = '#111827';
      ctx.fill();
      ctx.strokeStyle = '#F97316';
      ctx.lineWidth = Math.max(2, r * 0.10);
      ctx.stroke();
    } else if (key === 'blind_spy') {
      drawCircleBadge('#3D0C26', '#EC4899');
      ctx.fillStyle = '#F9FAFB';
      ctx.fillRect(-r * 0.68, -r * 0.18, r * 1.36, r * 0.36);
    } else if (key === 'leader_crown') {
      ctx.beginPath();
      ctx.moveTo(-r * 0.78, r * 0.58);
      ctx.lineTo(-r * 0.86, -r * 0.40);
      ctx.lineTo(-r * 0.35, r * 0.05);
      ctx.lineTo(0, -r * 0.66);
      ctx.lineTo(r * 0.35, r * 0.05);
      ctx.lineTo(r * 0.86, -r * 0.40);
      ctx.lineTo(r * 0.78, r * 0.58);
      ctx.closePath();
      ctx.fillStyle = '#FACC15';
      ctx.fill();
      ctx.strokeStyle = '#FEF08A';
      ctx.lineWidth = Math.max(2, r * 0.08);
      ctx.stroke();
    } else {
      // skull_alert
      ctx.beginPath();
      ctx.moveTo(0, -r * 0.85);
      ctx.lineTo(r * 0.88, r * 0.75);
      ctx.lineTo(-r * 0.88, r * 0.75);
      ctx.closePath();
      ctx.fillStyle = '#450A0A';
      ctx.fill();
      ctx.strokeStyle = '#EF4444';
      ctx.lineWidth = Math.max(2, r * 0.12);
      ctx.stroke();
      ctx.fillStyle = '#FACC15';
      ctx.fillRect(-r * 0.1, -r * 0.28, r * 0.2, r * 0.55);
      ctx.fillRect(-r * 0.1, r * 0.40, r * 0.2, r * 0.18);
    }

    ctx.restore();
  }
}


// === src/render/ui-components.js ===



const VIRTUAL_KB_ROWS = Object.freeze([
  ['A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'],
  ['K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T'],
  ['U', 'V', 'W', 'X', 'Y', 'Z', 'Ç', 'Á', 'É', 'Ã'],
  ['0', '1', '2', '3', '4', '5', '6', '7', '8', '9'],
  ['ESPAÇO', 'APAGAR', 'LIMPAR', 'OK'],
]);

const IP_KB_ROWS = Object.freeze([
  ['1', '2', '3', '4', '5', '6', '7', '8', '9', '0'],
  ['.', ':', '/', '-', '192.168.', '10.0.'],
  ['APAGAR', 'LIMPAR', 'OK'],
]);

const HUD_HEADER_BOTTOM = 148;

// v1.1.4: Path2D em cache por geometria (limitado). Construir o path de
// novo a cada desenho cria objetos nativos mortos que o GC nao devolve
// (log real: +~70MiB por desenho completo). Geometria igual = mesmo path.
const roundedPathCache = new Map();
const ROUNDED_PATH_CACHE_MAX = 160;
let roundedPathBroken = false;

function roundedRectPath(x, y, w, h, radius) {
  if (roundedPathBroken || typeof Path2D === 'undefined') return null;
  const key = `${x}|${y}|${w}|${h}|${radius}`;
  let path = roundedPathCache.get(key);
  if (path) return path;
  try {
    path = new Path2D();
    path.moveTo(x + radius, y);
    path.lineTo(x + w - radius, y);
    path.quadraticCurveTo(x + w, y, x + w, y + radius);
    path.lineTo(x + w, y + h - radius);
    path.quadraticCurveTo(x + w, y + h, x + w - radius, y + h);
    path.lineTo(x + radius, y + h);
    path.quadraticCurveTo(x, y + h, x, y + h - radius);
    path.lineTo(x, y + radius);
    path.quadraticCurveTo(x, y, x + radius, y);
    path.closePath();
  } catch {
    return null;
  }
  if (roundedPathCache.size >= ROUNDED_PATH_CACHE_MAX) roundedPathCache.clear();
  roundedPathCache.set(key, path);
  return path;
}

function drawRoundedRect(ctx, x, y, w, h, r = 12, fill = null, stroke = null, lineWidth = 2) {
  backgroundStats.roundedRects++;
  const radius = Math.min(r, w / 2, h / 2);
  const path = roundedRectPath(x, y, w, h, radius);
  if (!path) {
    ctx.beginPath();
    ctx.moveTo(x + radius, y);
    ctx.lineTo(x + w - radius, y);
    ctx.quadraticCurveTo(x + w, y, x + w, y + radius);
    ctx.lineTo(x + w, y + h - radius);
    ctx.quadraticCurveTo(x + w, y + h, x + w - radius, y + h);
    ctx.lineTo(x + radius, y + h);
    ctx.quadraticCurveTo(x, y + h, x, y + h - radius);
    ctx.lineTo(x, y + radius);
    ctx.quadraticCurveTo(x, y, x + radius, y);
    ctx.closePath();
  }
  try {
    if (fill) {
      ctx.fillStyle = fill;
      if (path) ctx.fill(path); else ctx.fill();
    }
    if (stroke) {
      ctx.strokeStyle = stroke;
      ctx.lineWidth = lineWidth;
      if (path) ctx.stroke(path); else ctx.stroke();
    }
  } catch {
    // Motor sem fill(Path2D): desliga o cache de paths e desenha do
    // jeito classico, sem quebrar a tela.
    roundedPathBroken = true;
    roundedPathCache.clear();
    ctx.beginPath();
    ctx.moveTo(x + radius, y);
    ctx.lineTo(x + w - radius, y);
    ctx.quadraticCurveTo(x + w, y, x + w, y + radius);
    ctx.lineTo(x + w, y + h - radius);
    ctx.quadraticCurveTo(x + w, y + h, x + w - radius, y + h);
    ctx.lineTo(x + radius, y + h);
    ctx.quadraticCurveTo(x, y + h, x, y + h - radius);
    ctx.lineTo(x, y + radius);
    ctx.quadraticCurveTo(x, y, x + radius, y);
    ctx.closePath();
    if (fill) { ctx.fillStyle = fill; ctx.fill(); }
    if (stroke) { ctx.strokeStyle = stroke; ctx.lineWidth = lineWidth; ctx.stroke(); }
  }
}

// ---------------------------------------------------------------------------
// Performance (Switch/nx.js): caches de gradiente e do fundo estático.
// Gradientes são reutilizados por chave (geometria + cores); o fundo é
// pré-renderizado 1x num canvas offscreen e por frame vira só drawImage.
// ---------------------------------------------------------------------------

const CARD_GRADIENT_STOPS = Object.freeze({
  normal: Object.freeze([[0, THEME.COLORS.cardBgTop], [1, THEME.COLORS.cardBg]]),
  focused: Object.freeze([[0, '#1D2C46'], [1, '#121B2E']]),
  spy: Object.freeze([[0, '#4A101B'], [1, '#29070E']]),
  resistance: Object.freeze([[0, '#0E3556'], [1, '#061B2E']]),
});

// Contadores para o log de diagnóstico (v1.1.2): quantos gradientes /
// offscreens / pinturas de fundo já foram criados desde a abertura.
const backgroundStats = {
  gradientsCreated: 0,
  offscreenCreated: 0,
  bitmapDraws: 0,
  directPaints: 0,
  roundedRects: 0,
};

function getBackgroundStats() {
  return { ...backgroundStats };
}

// v1.1.4: cache por (ctx, chave) via WeakMap — com o pool de canvases do
// cache de telas, alternar de ctx nao recria gradiente a cada desenho.
const gradientsByCtx = new WeakMap();
function gradientCacheFor(ctx) {
  let cache = gradientsByCtx.get(ctx);
  if (!cache) {
    cache = new Map();
    gradientsByCtx.set(ctx, cache);
  }
  return cache;
}

function cachedLinearGradient(ctx, key, x0, y0, x1, y1, stops) {
  const cache = gradientCacheFor(ctx);
  const hit = cache.get(key);
  if (hit) return hit;
  const gradient = ctx.createLinearGradient(x0, y0, x1, y1);
  backgroundStats.gradientsCreated++;
  for (const [offset, color] of stops) gradient.addColorStop(offset, color);
  if (cache.size >= 64) cache.clear();
  cache.set(key, gradient);
  return gradient;
}

function cachedRadialGradient(ctx, key, x, y, r0, r1, stops) {
  const cache = gradientCacheFor(ctx);
  const hit = cache.get(key);
  if (hit) return hit;
  const gradient = ctx.createRadialGradient(x, y, r0, x, y, r1);
  backgroundStats.gradientsCreated++;
  for (const [offset, color] of stops) gradient.addColorStop(offset, color);
  if (cache.size >= 64) cache.clear();
  cache.set(key, gradient);
  return gradient;
}

// ---------------------------------------------------------------------------
// Modo economico (v1.1.4, Switch): cada desenho completo acumulava dezenas
// de MiB nativos permanentes. No console: fundo chapado (1 fillRect, sem
// gradiente/dot/faixa), glow unico (sem 3 fills empilhados) e fills solidos
// no lugar de gradientes em HUD/cards/barra. Preview web mantem o visual.
// ---------------------------------------------------------------------------
let economyRenderMode = false;
function setEconomyRenderMode(enabled) {
  economyRenderMode = !!enabled;
}
function isEconomyRenderMode() {
  return economyRenderMode;
}

// Glow de foco SEM blur de sombra (caríssimo no nx.js): retângulos
// arredondados alfa empilhados, visual equivalente ao brilho aprovado.
const FOCUS_GLOW_FILLS = Object.freeze([
  'rgba(250, 204, 21, 0.05)',
  'rgba(250, 204, 21, 0.09)',
  'rgba(250, 204, 21, 0.15)',
]);

function drawFocusGlowRect(ctx, x, y, w, h, r = 14, spread = 12) {
  if (economyRenderMode) {
    drawRoundedRect(ctx, x - 6, y - 6, w + 12, h + 12, r + 6, FOCUS_GLOW_FILLS[1], null, 0);
    return;
  }
  for (let i = 0; i < FOCUS_GLOW_FILLS.length; i++) {
    const pad = spread - (spread / FOCUS_GLOW_FILLS.length) * i;
    drawRoundedRect(
      ctx,
      x - pad,
      y - pad,
      w + pad * 2,
      h + pad * 2,
      r + pad,
      FOCUS_GLOW_FILLS[i],
      null,
      0,
    );
  }
}

function drawFocusGlowCircle(ctx, cx, cy, radius, spread = 10) {
  if (economyRenderMode) {
    ctx.beginPath();
    ctx.arc(cx, cy, radius + 6, 0, Math.PI * 2);
    ctx.fillStyle = FOCUS_GLOW_FILLS[1];
    ctx.fill();
    return;
  }
  for (let i = 0; i < FOCUS_GLOW_FILLS.length; i++) {
    const pad = spread - (spread / FOCUS_GLOW_FILLS.length) * i;
    ctx.beginPath();
    ctx.arc(cx, cy, radius + pad, 0, Math.PI * 2);
    ctx.fillStyle = FOCUS_GLOW_FILLS[i];
    ctx.fill();
  }
}

// Parte ESTÁTICA do fundo (gradientes + faixa diagonal). Os dots animados
// ficam fora daqui e são desenhados por frame sobre o fundo.
// v1.1.2: gradientes em cache (objetos reutilizados entre frames) para o
// modo direto no Switch não criar gradiente novo a cada desenho.
function paintStaticBackground(ctx, highQuality) {
  if (economyRenderMode) {
    // Fundo chapado: 1 fillRect solido, sem gradiente/dot/faixa diagonal.
    ctx.fillStyle = '#070B14';
    ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);
    return;
  }
  // Rich midnight obsidian gradient (no generic wireframe grid)
  const bgGrad = cachedLinearGradient(ctx, 'bg|main', 0, 0, 0, THEME.HEIGHT, [
    [0, '#070B14'],
    [0.55, '#05070D'],
    [1, '#090D18'],
  ]);
  ctx.fillStyle = bgGrad;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  // Subtle stage atmospheric lighting (Resistance Cyan Left / Spy Crimson Right)
  const gLeft = cachedRadialGradient(ctx, 'bg|left', 160, 110, 20, 420, [
    [0, 'rgba(14, 165, 233, 0.13)'],
    [1, 'rgba(14, 165, 233, 0)'],
  ]);
  ctx.fillStyle = gLeft;
  ctx.fillRect(0, 0, 620, 480);

  const gRight = cachedRadialGradient(ctx, 'bg|right', 1120, 110, 20, 420, [
    [0, 'rgba(239, 68, 68, 0.13)'],
    [1, 'rgba(239, 68, 68, 0)'],
  ]);
  ctx.fillStyle = gRight;
  ctx.fillRect(660, 0, 620, 480);

  // Diagonal espionage spotlight band (very subtle depth)
  if (highQuality) {
    ctx.fillStyle = 'rgba(255, 255, 255, 0.014)';
    ctx.beginPath();
    ctx.moveTo(460, 0);
    ctx.lineTo(840, 0);
    ctx.lineTo(620, THEME.HEIGHT);
    ctx.lineTo(240, THEME.HEIGHT);
    ctx.closePath();
    ctx.fill();
  }
}

const backgroundBitmapCache = new Map();

// v1.1.2 (anti-vazamento no Switch): no console o fundo é pintado DIRETO
// (gradientes em cache + fillRect), sem canvas offscreen de 1280x720 e sem
// drawImage de tela cheia por frame. O log real da v1.1.1 mostrou o heap
// nativo crescendo ~70 MiB por frame desenhado; a superfície offscreen e a
// cópia de tela cheia são as maiores alocações nativas por frame e objetos
// nativos mortos só são liberados quando o GC do V8 roda. No preview web o
// bitmap pré-renderizado continua (rápido e sem esse problema).
let backgroundDirectMode = false;

function setBackgroundDirectMode(enabled) {
  backgroundDirectMode = !!enabled;
}

function isBackgroundDirectMode() {
  return backgroundDirectMode;
}

function clearBackgroundCache() {
  backgroundBitmapCache.clear();
}

function createOffscreenCanvas(width, height) {
  try {
    if (typeof OffscreenCanvas !== 'undefined') {
      return new OffscreenCanvas(width, height);
    }
  } catch {
    // Cai para a próxima opção.
  }
  try {
    if (typeof document !== 'undefined' && document.createElement) {
      const canvas = document.createElement('canvas');
      canvas.width = width;
      canvas.height = height;
      return canvas;
    }
  } catch {
    // Sem canvas offscreen: desenha direto, como antes.
  }
  return null;
}

function drawBackground(ctx, animator, highQuality = true) {
  if (backgroundDirectMode) {
    backgroundStats.directPaints++;
    paintStaticBackground(ctx, highQuality);
    if (!economyRenderMode && highQuality && animator && animator.ambientDots) {
      drawAmbientDots(ctx, animator.ambientDots);
    }
    return;
  }
  const cacheKey = `${THEME.WIDTH}x${THEME.HEIGHT}|${highQuality ? 'hq' : 'lq'}`;
  let bitmap = backgroundBitmapCache.get(cacheKey);
  if (bitmap === undefined) {
    bitmap = null;
    const offscreen = createOffscreenCanvas(THEME.WIDTH, THEME.HEIGHT);
    if (offscreen) backgroundStats.offscreenCreated++;
    if (offscreen && typeof offscreen.getContext === 'function') {
      try {
        const offCtx = offscreen.getContext('2d');
        if (offCtx) {
          paintStaticBackground(offCtx, highQuality);
          bitmap = offscreen;
        }
      } catch {
        bitmap = null;
      }
    }
    // Guarda até o null: se não há offscreen, não tenta criar de novo
    // a cada frame. clearBackgroundCache() força nova tentativa.
    backgroundBitmapCache.set(cacheKey, bitmap);
  }

  if (bitmap) {
    try {
      backgroundStats.bitmapDraws++;
      ctx.drawImage(bitmap, 0, 0);
    } catch {
      // Plataforma aceitou criar o offscreen mas não desenhar dele:
      // invalida o cache e volta ao desenho direto, sem quebrar o frame.
      backgroundBitmapCache.set(cacheKey, null);
      backgroundStats.directPaints++;
      paintStaticBackground(ctx, highQuality);
    }
  } else {
    backgroundStats.directPaints++;
    paintStaticBackground(ctx, highQuality);
  }

  if (highQuality && animator && animator.ambientDots) {
    drawAmbientDots(ctx, animator.ambientDots);
  }
}

// v1.1.3: dots ambientes em 1 path por cor (2 fills) em vez de 20
// beginPath/arc/fill por frame — menos objetos nativos mortos por desenho.
function drawAmbientDots(ctx, dots) {
  // As cores alternam dot a dot, então são duas passadas (uma por cor).
  for (let pass = 0; pass < 2; pass++) {
    let started = false;
    for (let i = pass; i < dots.length; i += 2) {
      const dot = dots[i];
      if (!started) {
        started = true;
        ctx.fillStyle = dot.color;
        ctx.beginPath();
      }
      ctx.moveTo(dot.x + dot.r, dot.y);
      ctx.arc(dot.x, dot.y, dot.r, 0, Math.PI * 2);
    }
    if (started) ctx.fill();
  }
}

function computePlayerGridLayout(playerCount) {
  const safe = THEME.SAFE;
  const topY = 190;
  const availH = 418; // y: 190..608 strictly inside Safe Zone with zero overlap against ribbon (154..182)
  const gapX = 18;
  const gapY = 18;

  const topCount = Math.ceil(playerCount / 2);
  const bottomCount = playerCount - topCount;
  const maxCols = Math.max(topCount, bottomCount);

  const cardW = Math.min(212, Math.floor((safe.width - gapX * (maxCols - 1)) / maxCols));
  const cardH = Math.floor((availH - gapY) / 2); // 200px

  const rects = [];
  const rows = [
    { count: topCount, y: topY, rowIdx: 0 },
    { count: bottomCount, y: topY + cardH + gapY, rowIdx: 1 },
  ];

  for (const row of rows) {
    const rowWidth = row.count * cardW + (row.count - 1) * gapX;
    const startX = Math.floor(safe.left + (safe.width - rowWidth) / 2);
    for (let c = 0; c < row.count; c++) {
      rects.push({
        x: startX + c * (cardW + gapX),
        y: row.y,
        w: cardW,
        h: cardH,
        row: row.rowIdx,
        col: c,
      });
    }
  }
  return rects;
}

function drawHudHeader(ctx, gameState, animator, timerState, sprites) {
  const safe = THEME.SAFE;
  const y = safe.top;
  const h = HUD_HEADER_BOTTOM - y; // 112px (y: 36..148)

  const headerGrad = economyRenderMode ? '#0D1524' : cachedLinearGradient(ctx, `hud|${y}|${h}`, 0, y, 0, y + h, [
    [0, '#101828'],
    [1, '#0A0F1A'],
  ]);
  drawRoundedRect(ctx, safe.left, y, safe.width, h, 16, headerGrad, THEME.COLORS.cardBorder, 2);

  // Subtle top highlight rim
  ctx.fillStyle = THEME.COLORS.cardRim;
  ctx.fillRect(safe.left + 16, y + 1, safe.width - 32, 1.5);

  // Left score: Resistance
  drawRoundedRect(ctx, safe.left + 16, y + 12, 214, 54, 12, THEME.COLORS.resistanceDeep, THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.commander;
  setFont(ctx, displayFont(14, '800'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('RESISTÊNCIA', safe.left + 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(32, '900'));
  ctx.textAlign = 'right';
  ctx.fillText(String(gameState.resistanceScore), safe.left + 212, y + 40);

  // Right score: Spies
  const rightBoxX = safe.right - 230;
  drawRoundedRect(ctx, rightBoxX, y + 12, 214, 54, 12, THEME.COLORS.spyDeep, THEME.COLORS.spy, 2);
  ctx.fillStyle = '#FCA5A5';
  setFont(ctx, displayFont(14, '800'));
  ctx.textAlign = 'right';
  ctx.fillText('ESPIÕES', safe.right - 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(32, '900'));
  ctx.textAlign = 'left';
  ctx.fillText(String(gameState.spyScore), rightBoxX + 18, y + 40);

  // Center 5 Mission Medallions
  const count = gameState.players.length || gameState.config.playerCount;
  const tableRow = MISSION_TABLE[count] || MISSION_TABLE[8];
  const centerX = THEME.WIDTH / 2;
  const spacing = 112;
  const startX = centerX - spacing * 2;
  const medY = y + 42;

  ctx.strokeStyle = '#334155';
  ctx.lineWidth = 4;
  ctx.beginPath();
  ctx.moveTo(startX, medY);
  ctx.lineTo(startX + spacing * 4, medY);
  ctx.stroke();

  for (let i = 0; i < 5; i++) {
    const mx = startX + i * spacing;
    const res = gameState.missionResults[i];
    const isCurrent = i === gameState.missionIndex && !gameState.winner;
    const pulse = isCurrent ? 1 + Math.sin((animator?.time || 0) * 5) * 0.06 : 1;
    const rad = 25 * pulse;

    let fill = '#1A2436';
    let stroke = '#475569';
    if (res?.outcome === FACTIONS.RESISTANCE) {
      fill = THEME.COLORS.resistance;
      stroke = '#BAE6FD';
    } else if (res?.outcome === FACTIONS.SPY) {
      fill = THEME.COLORS.spy;
      stroke = '#FECACA';
    } else if (isCurrent) {
      fill = '#1F2937';
      stroke = THEME.COLORS.focus;
    }

    if (isCurrent) {
      drawFocusGlowCircle(ctx, mx, medY, rad, 10);
    }
    ctx.beginPath();
    ctx.arc(mx, medY, rad, 0, Math.PI * 2);
    ctx.fillStyle = fill;
    ctx.fill();
    ctx.lineWidth = isCurrent ? 3.5 : 2.5;
    ctx.strokeStyle = stroke;
    ctx.stroke();

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(22, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(String(tableRow.missions[i]), mx, medY + 1);

    if (tableRow.failsRequired[i] >= 2) {
      drawRoundedRect(ctx, mx - 46, y + 3, 92, 16, 5, '#7C2D12', '#F97316', 1.5);
      ctx.fillStyle = '#FFEDD5';
      setFont(ctx, font(9, '800'));
      ctx.fillText('2 SABOTAGENS', mx, y + 11);
    }
  }

  // Bottom sub-bar inside header: Rejections Track + Mode + Discussion Timer
  const trackY = y + 90;
  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(12, '700'));
  ctx.textAlign = 'left';
  ctx.fillText('REJEIÇÕES:', safe.left + 20, trackY);

  for (let r = 0; r < 5; r++) {
    const rx = safe.left + 116 + r * 28;
    const active = r < gameState.consecutiveRejections;
    const isFifth = r === 4;
    ctx.save();
    ctx.translate(rx, trackY);
    ctx.rotate(Math.PI / 4);
    ctx.fillStyle = active ? THEME.COLORS.spy : isFifth ? '#450A0A' : '#1E293B';
    ctx.strokeStyle = active || isFifth ? THEME.COLORS.spy : '#475569';
    ctx.lineWidth = 2;
    ctx.fillRect(-6, -6, 12, 12);
    ctx.strokeRect(-6, -6, 12, 12);
    ctx.restore();
  }
  if (sprites) {
    sprites.draw(ctx, 'skull_alert', safe.left + 250, trackY - 11, 22);
  }

  const modeText = gameState.config.mode === 'COMPLETE' ? 'MODO COMPLETO' : 'MODO CLÁSSICO';
  ctx.fillStyle = '#94A3B8';
  setFont(ctx, displayFont(14, '700'));
  ctx.textAlign = 'center';
  ctx.fillText(`${modeText}  •  MISSÃO ${gameState.missionIndex + 1} DE 5`, centerX, trackY);

  if (timerState && timerState.enabled) {
    const secs = Math.max(0, Math.ceil(timerState.remaining));
    const mm = String(Math.floor(secs / 60)).padStart(2, '0');
    const ss = String(secs % 60).padStart(2, '0');
    const urgent = secs <= 15 && secs > 0;
    const pillColor = timerState.paused ? '#1F2937' : urgent ? '#7F1D1D' : '#0F172A';
    const borderColor = timerState.paused ? '#64748B' : urgent ? '#EF4444' : '#38BDF8';
    drawRoundedRect(ctx, safe.right - 224, y + 76, 208, 28, 8, pillColor, borderColor, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(14, '800'));
    ctx.textAlign = 'center';
    const status = timerState.paused ? 'PAUSADO' : 'TEMPO';
    ctx.fillText(`${status}  ${mm}:${ss}`, safe.right - 120, y + 91);
  }
}

function drawPlayerCard(ctx, rect, player, opts = {}, sprites = null, animator = null) {
  const {
    focused = false,
    isLeader = false,
    selected = false,
    voteState = null,
    revealRole = false,
    targetable = true,
    crosshair = false,
    missionTrail = null, // Array(5) of null | 'RESISTANCE' | 'SPY'
    padBadge = null, // e.g. 'P1'..'P8' when multi-controller active
    highQuality = true,
  } = opts;

  ctx.save();
  const cx = rect.x + rect.w / 2;
  const cy = rect.y + rect.h / 2;
  const scale = focused ? 1.035 : 1.0;
  ctx.translate(cx, cy);
  ctx.scale(scale, scale);
  ctx.translate(-cx, -cy);

  if (!targetable) ctx.globalAlpha = 0.42;

  // Elevated layered card fill (gradiente em cache por y/h/variante:
  // os 10 cards da grade reutilizam os mesmos objetos entre frames)
  let cardVariant = 'normal';
  if (revealRole && player.role && ROLE_META[player.role]) {
    cardVariant = player.faction === FACTIONS.SPY ? 'spy' : 'resistance';
  } else if (focused) {
    cardVariant = 'focused';
  }
  const cardStops = CARD_GRADIENT_STOPS[cardVariant];
  const cardSolid = { normal: '#141E30', focused: '#18253D', spy: '#3A0D16', resistance: '#0A2947' }[cardVariant];
  const cardGrad = economyRenderMode ? cardSolid : cachedLinearGradient(
    ctx,
    `card|${rect.y}|${rect.h}|${cardVariant}`,
    0,
    rect.y,
    0,
    rect.y + rect.h,
    cardStops,
  );

  let stroke = focused ? THEME.COLORS.focus : selected ? THEME.COLORS.resistance : isLeader ? 'rgba(250, 204, 21, 0.55)' : THEME.COLORS.cardBorder;
  let lw = focused ? 3.5 : selected ? 3 : isLeader ? 2.5 : 1.5;

  if (voteState === true) {
    stroke = focused ? THEME.COLORS.focus : THEME.COLORS.approve;
    lw = focused ? 3.5 : 2.5;
  } else if (voteState === false) {
    stroke = focused ? THEME.COLORS.focus : THEME.COLORS.reject;
    lw = focused ? 3.5 : 2.5;
  }
  if (revealRole && player.role && ROLE_META[player.role] && !focused) {
    stroke = ROLE_META[player.role].color;
  }

  if (focused && highQuality) {
    drawFocusGlowRect(ctx, rect.x, rect.y, rect.w, rect.h, 14, 12);
  }
  drawRoundedRect(ctx, rect.x, rect.y, rect.w, rect.h, 14, cardGrad, stroke, lw);

  // Radiant golden top bar when this player is the Leader nominating
  if (isLeader) {
    drawRoundedRect(ctx, rect.x + 2, rect.y + 2, rect.w - 4, 6, 4, THEME.COLORS.focus, null, 0);
  } else {
    ctx.fillStyle = THEME.COLORS.cardRim;
    ctx.fillRect(rect.x + 14, rect.y + 1, rect.w - 28, 1.5);
  }

  // Avatar circle or Role sprite
  const avatarColor = THEME.AVATAR_COLORS[player.id % THEME.AVATAR_COLORS.length];
  const avY = rect.y + 66;
  if (revealRole && player.role && sprites) {
    sprites.draw(ctx, ROLE_META[player.role].spriteKey, cx - 32, avY - 32, 64);
  } else {
    ctx.beginPath();
    ctx.arc(cx, avY, 29, 0, Math.PI * 2);
    ctx.fillStyle = avatarColor;
    ctx.fill();
    ctx.lineWidth = 3;
    ctx.strokeStyle = isLeader ? THEME.COLORS.focus : 'rgba(255,255,255,0.22)';
    ctx.stroke();

    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(26, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const initial = (player.name || '?').trim().charAt(0).toUpperCase();
    ctx.fillText(initial, cx, avY + 1);
  }

  // Bot or Controller Pad badge (P1..P8)
  if (player.isBot) {
    drawRoundedRect(ctx, rect.x + 10, rect.y + 12, 42, 20, 6, '#1E293B', '#64748B', 1.5);
    ctx.fillStyle = '#CBD5E1';
    setFont(ctx, font(10, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('CPU', rect.x + 31, rect.y + 22);
  } else if (padBadge) {
    drawRoundedRect(ctx, rect.x + 10, rect.y + 12, 40, 20, 6, '#0F2A44', THEME.COLORS.commander, 1.5);
    ctx.fillStyle = THEME.COLORS.commander;
    setFont(ctx, font(10, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(padBadge, rect.x + 30, rect.y + 22);
  }

  // Leader Crown & "CONVOCA" badge
  if (isLeader) {
    if (sprites) {
      sprites.draw(ctx, 'leader_crown', cx - 16, rect.y + 8, 32);
    }
    drawRoundedRect(ctx, cx - 44, rect.y + 34, 88, 17, 5, '#422006', THEME.COLORS.focus, 1.5);
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(10, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('LÍDER', cx, rect.y + 43);
  }

  // Last vote badge (top right)
  if (player.lastVote !== null && voteState === null && !revealRole) {
    const vColor = player.lastVote ? THEME.COLORS.approve : THEME.COLORS.reject;
    ctx.beginPath();
    ctx.arc(rect.x + rect.w - 20, rect.y + 22, 12, 0, Math.PI * 2);
    ctx.fillStyle = vColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    setFont(ctx, font(13, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(player.lastVote ? '✓' : '✕', rect.x + rect.w - 20, rect.y + 23);
  }

  // Player Name
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(21, '800'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const displayName = (player.name || '').length > 12 ? `${player.name.slice(0, 11)}…` : player.name;
  ctx.fillText(displayName, cx, rect.y + 116);

  // Visual 5-Mission Participation Trail (M1..M5) — zero numbers/percentages, instant visual deduction!
  if (Array.isArray(missionTrail) && !revealRole) {
    const pillW = 24;
    const pillGap = 5;
    const totalW = 5 * pillW + 4 * pillGap;
    const startX = cx - totalW / 2;
    const trailY = rect.y + 135;

    for (let m = 0; m < 5; m++) {
      const outcome = missionTrail[m];
      const px = startX + m * (pillW + pillGap);
      let fill = '#0C1320';
      let border = '#243247';
      let txt = '#475569';
      if (outcome === FACTIONS.RESISTANCE) {
        fill = THEME.COLORS.resistance;
        border = '#BAE6FD';
        txt = '#05070C';
      } else if (outcome === FACTIONS.SPY) {
        fill = THEME.COLORS.spy;
        border = '#FECACA';
        txt = '#FFFFFF';
      }
      drawRoundedRect(ctx, px, trailY, pillW, 18, 5, fill, border, 1.2);
      ctx.fillStyle = txt;
      setFont(ctx, font(10, '900'));
      ctx.fillText(`M${m + 1}`, px + pillW / 2, trailY + 9.5);
    }
  }

  // Bottom status tag (selected on mission / active vote / revealed role)
  if (revealRole && player.role && ROLE_META[player.role]) {
    const meta = ROLE_META[player.role];
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, 'rgba(5,7,12,0.75)', meta.color, 1.5);
    ctx.fillStyle = meta.color;
    setFont(ctx, displayFont(13, '800'));
    ctx.fillText(meta.shortName.toUpperCase(), cx, rect.y + rect.h - 24);
  } else if (voteState !== null) {
    const bg = voteState ? '#14532D' : '#7F1D1D';
    const fg = voteState ? '#86EFAC' : '#FCA5A5';
    const label = voteState ? '✓ APROVAR' : '✕ REJEITAR';
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, bg, fg, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(13, '800'));
    ctx.fillText(label, cx, rect.y + rect.h - 24);
  } else if (selected) {
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, THEME.COLORS.resistance, '#BAE6FD', 1.5);
    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(13, '900'));
    ctx.fillText('★ NA MISSÃO', cx, rect.y + rect.h - 24);
  }

  // Assassination crosshair overlay
  if (crosshair && focused && sprites) {
    const pulse = 1 + Math.sin((animator?.time || 0) * 8) * 0.08;
    const sz = 54 * pulse;
    sprites.draw(ctx, 'assassin_crosshair', cx - sz / 2, avY - sz / 2, sz);
  }

  ctx.restore();
}

// v1.1.3: largura dos rotulos da barra em cache (measureText repetido
// por frame e suspeito no vazamento nativo; rotulo igual, largura igual).
const controlBarTextWidthCache = new Map();

function drawControlBar(ctx, hints = []) {
  const safe = THEME.SAFE;
  const barY = 626;
  const barH = 54;
  const grad = economyRenderMode ? '#0C1320' : cachedLinearGradient(ctx, `bar|${barY}|${barH}`, 0, barY, 0, barY + barH, [
    [0, '#101828'],
    [1, '#080C15'],
  ]);
  drawRoundedRect(ctx, safe.left, barY, safe.width, barH, 14, grad, THEME.COLORS.cardBorder, 2);

  ctx.fillStyle = THEME.COLORS.cardRim;
  ctx.fillRect(safe.left + 16, barY + 1, safe.width - 32, 1.5);

  let cursorX = safe.left + 20;
  const cy = barY + barH / 2;

  ctx.textBaseline = 'middle';
  for (const item of hints) {
    const btnText = String(item.button || '');
    const pillW = Math.max(30, btnText.length * 9.5 + 16);
    const pillColor = btnText === 'A'
      ? '#0EA5E9'
      : btnText === 'B'
        ? '#EF4444'
        : btnText === '+'
          ? '#22C55E'
          : btnText === 'Y'
            ? '#FACC15'
            : btnText === 'X'
              ? '#A855F7'
              : '#1E293B';

    drawRoundedRect(ctx, cursorX, cy - 14, pillW, 28, 14, pillColor, 'rgba(255,255,255,0.28)', 1.5);
    ctx.fillStyle = ['Y', '+', 'A'].includes(btnText) ? '#05070C' : '#F8FAFC';
    setFont(ctx, displayFont(13, '900'));
    ctx.textAlign = 'center';
    ctx.fillText(btnText, cursorX + pillW / 2, cy + 0.5);

    cursorX += pillW + 8;
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(14, '700'));
    ctx.textAlign = 'left';
    ctx.fillText(item.label, cursorX, cy + 0.5);

    let textW = controlBarTextWidthCache.get(item.label);
    if (textW === undefined) {
      textW = ((ctx.measureText(item.label) || {}).width || item.label.length * 8);
      if (controlBarTextWidthCache.size >= 64) controlBarTextWidthCache.clear();
      controlBarTextWidthCache.set(item.label, textW);
    }
    cursorX += textW + 20;
  }
}

function drawHoldRing(ctx, cx, cy, radius, progress, label, color = THEME.COLORS.focus) {
  const clamped = Math.max(0, Math.min(1, progress));
  ctx.save();
  ctx.beginPath();
  ctx.arc(cx, cy, radius, 0, Math.PI * 2);
  ctx.fillStyle = '#111827';
  ctx.fill();
  ctx.lineWidth = 8;
  ctx.strokeStyle = '#1F2937';
  ctx.stroke();

  if (clamped > 0) {
    ctx.beginPath();
    ctx.arc(cx, cy, radius, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * clamped);
    ctx.strokeStyle = color;
    ctx.lineWidth = 8;
    ctx.lineCap = 'round';
    ctx.stroke();
  }

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(30, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('A', cx, cy);

  if (label) {
    ctx.fillStyle = color;
    setFont(ctx, font(18, '700'));
    ctx.fillText(label, cx, cy + radius + 30);
  }
  ctx.restore();
}

function drawVirtualKeyboard(ctx, kbState, hitBoxes = null, onKeyTap = null) {
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  const isIpMode = kbState.mode === 'UPDATE_URL';
  const rows = isIpMode ? IP_KB_ROWS : VIRTUAL_KB_ROWS;
  const maxLen = isIpMode ? 32 : 14;
  const panelW = 860;
  const panelH = isIpMode ? 360 : 470;
  const px = (THEME.WIDTH - panelW) / 2;
  const py = (THEME.HEIGHT - panelH) / 2 - 12;

  drawRoundedRect(ctx, px, py, panelW, panelH, 18, '#0F172A', THEME.COLORS.focus, 3);

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, displayFont(16, '800'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(
    isIpMode ? 'IP DO COMPUTADOR (EX: 192.168.1.25:8787)' : `EDITAR NOME: ${kbState.targetName || ''}`,
    px + 30,
    py + 34,
  );

  drawRoundedRect(ctx, px + 30, py + 58, panelW - 60, 56, 12, '#05070C', THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(28, '800'));
  ctx.fillText(`${kbState.value || ''}_`, px + 48, py + 87);

  ctx.fillStyle = THEME.COLORS.textMuted;
  setFont(ctx, font(14, '600'));
  ctx.textAlign = 'right';
  ctx.fillText(`${(kbState.value || '').length}/${maxLen}`, px + panelW - 44, py + 87);

  const startY = py + 134;
  const rowH = 56;
  const gap = 8;

  for (let r = 0; r < rows.length; r++) {
    const row = rows[r];
    const keyW = Math.floor((panelW - 60 - gap * (row.length - 1)) / row.length);
    for (let c = 0; c < row.length; c++) {
      const kx = px + 30 + c * (keyW + gap);
      const ky = startY + r * (rowH + gap);
      const focused = kbState.row === r && kbState.col === c;
      const keyLabel = row[c];
      const isOk = keyLabel === 'OK';
      const fill = focused
        ? THEME.COLORS.focus
        : isOk
          ? '#166534'
          : '#1E293B';
      const stroke = focused ? '#FEF08A' : isOk ? '#22C55E' : '#334155';
      drawRoundedRect(ctx, kx, ky, keyW, rowH, 10, fill, stroke, focused ? 3 : 1.5);
      ctx.fillStyle = focused ? '#05070C' : THEME.COLORS.textPrimary;
      setFont(ctx, displayFont(keyLabel.length > 2 ? 15 : 22, '800'));
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(keyLabel, kx + keyW / 2, ky + rowH / 2 + 1);
      if (hitBoxes && onKeyTap) {
        hitBoxes.push({ x: kx, y: ky, w: keyW, h: rowH, onTap: () => onKeyTap(r, c, keyLabel) });
      }
    }
  }

  ctx.restore();
}


// === src/render/screens/title-setup.js ===





function renderTitleScreen(ctx, ui, sprites, animator, hitBoxes) {
  const cx = THEME.WIDTH / 2;

  const bob = Math.sin(animator.time * 2.4) * 5;
  sprites.draw(ctx, 'resistance_shield', cx - 230, 92 + bob, 122);
  sprites.draw(ctx, 'spy_mask', cx + 108, 92 - bob, 122);

  drawRoundedRect(ctx, cx - 36, 130, 72, 44, 12, '#111827', THEME.COLORS.focus, 2);
  ctx.fillStyle = THEME.COLORS.focus;
  setFont(ctx, displayFont(22, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VS', cx, 153);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(68, '900'));
  ctx.fillText('THE RESISTANCE', cx, 264);

  ctx.fillStyle = THEME.COLORS.commander;
  setFont(ctx, displayFont(19, '700'));
  ctx.fillText('EDIÇÃO NINTENDO SWITCH OLED  •  5 A 10 JOGADORES  •  30 FPS', cx, 312);

  const buttons = [];
  if (ui.hasSavedMatch) {
    buttons.push({
      id: 'resume',
      label: `CONTINUAR PARTIDA SALVA (${ui.savedMatchLabel || 'EM ANDAMENTO'})`,
      sub: 'Retoma exatamente de onde vocês pausaram (mesmos papéis e placar)',
      color: THEME.COLORS.approve,
    });
  }
  buttons.push(
    { id: 'play', label: 'NOVA PARTIDA', sub: 'Elenco da Família • Modo Clássico & Completo (Papéis Especiais)', color: THEME.COLORS.resistance },
    { id: 'rules', label: 'REGRAS E CONFIGURAÇÕES', sub: 'Guia rápido, controles (até 8 Joy-Cons), áudio e gráficos', color: '#334155' },
    { id: 'updates', label: `ATUALIZAÇÕES  •  v${ui.appVersion || '1.0.0'}`, sub: 'Baixe a versão nova direto do GitHub pelo Wi-Fi, sem PC ligado', color: '#0E7490' },
  );

  const bh = buttons.length >= 4 ? 66 : 78;
  const gap = buttons.length >= 4 ? 12 : 16;
  const startY = buttons.length >= 4 ? 326 : 344;

  buttons.forEach((btn, idx) => {
    const focused = ui.titleFocus === idx;
    const bw = 640;
    const bx = cx - bw / 2;
    const by = startY + idx * (bh + gap);

    if (focused) {
      drawFocusGlowRect(ctx, bx, by, bw, bh, 14, 12);
    }
    drawRoundedRect(
      ctx,
      bx,
      by,
      bw,
      bh,
      14,
      focused ? '#192842' : '#121A2A',
      focused ? THEME.COLORS.focus : btn.color,
      focused ? 3.5 : 2,
    );

    ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(buttons.length >= 4 ? 21 : 24, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(btn.label, cx, by + bh * 0.37);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(13, '600'));
    ctx.fillText(btn.sub, cx, by + bh * 0.73);

    hitBoxes.push({ x: bx, y: by, w: bw, h: bh, onTap: () => ui.onTitleTap(idx) });
  });

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Navegar' },
    { button: 'A', label: 'Confirmar' },
    { button: '+', label: 'Começar Rápido' },
    { button: '-', label: 'Config / Atualizações' },
  ]);
}

function renderSetupScreen(ctx, gameState, engine, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cfg = gameState.config;
  const tableRow = MISSION_TABLE[cfg.playerCount] || MISSION_TABLE[8];

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 72, 16, THEME.COLORS.headerBg, THEME.COLORS.cardBorder, 2);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(23, '900'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('PREPARAR MESA', safe.left + 22, safe.top + 36);

  const tabs = ['1. MODO & PAPÉIS', `2. PRIMOS (${cfg.playerCount}/10)`, '3. SALA & CONFIG'];
  tabs.forEach((label, idx) => {
    const active = ui.setupTab === idx;
    const tw = 224;
    const tx = safe.left + 264 + idx * (tw + 14);
    const ty = safe.top + 14;
    drawRoundedRect(
      ctx,
      tx,
      ty,
      tw,
      44,
      10,
      active ? THEME.COLORS.resistance : '#1A2436',
      active ? '#BAE6FD' : '#334155',
      2,
    );
    ctx.fillStyle = active ? '#05070C' : THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(15, '800'));
    ctx.textAlign = 'center';
    ctx.fillText(label, tx + tw / 2, ty + 23);
    hitBoxes.push({ x: tx, y: ty, w: tw, h: 44, onTap: () => ui.onSetupTabTap(idx) });
  });

  const startX = safe.right - 170;
  const startY = safe.top + 14;
  drawRoundedRect(ctx, startX, startY, 154, 44, 10, THEME.COLORS.approve, '#86EFAC', 2);
  ctx.fillStyle = '#05070C';
  setFont(ctx, displayFont(15, '900'));
  ctx.textAlign = 'center';
  ctx.fillText('(+) INICIAR', startX + 77, startY + 23);
  hitBoxes.push({ x: startX, y: startY, w: 154, h: 44, onTap: () => ui.onStartMatchTap() });

  const bodyY = safe.top + 84;
  const bodyH = 492;
  drawRoundedRect(ctx, safe.left, bodyY, safe.width, bodyH, 16, '#0B111E', THEME.COLORS.cardBorder, 2);

  if (ui.setupTab === 0) {
    renderSetupModeTab(ctx, cfg, tableRow, ui, sprites, hitBoxes, safe.left + 24, bodyY + 20, safe.width - 48);
  } else if (ui.setupTab === 1) {
    renderSetupFamilyTab(ctx, engine, ui, hitBoxes, safe.left + 24, bodyY + 16, safe.width - 48);
  } else {
    renderSetupRoomTab(ctx, cfg, ui, hitBoxes, safe.left + 24, bodyY + 18, safe.width - 48);
  }

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mover' },
    { button: 'A', label: ui.setupTab === 1 ? 'Colocar / Tirar da Mesa' : 'Alternar' },
    ...(ui.setupTab === 1
      ? [
          { button: 'Y', label: 'Renomear' },
          { button: 'X', label: 'Humano / Bot' },
        ]
      : []),
    { button: 'L/R', label: 'Trocar Aba' },
    { button: '+', label: 'Iniciar Partida' },
    { button: 'B', label: 'Voltar' },
  ]);
}

function renderSetupModeTab(ctx, cfg, tableRow, ui, sprites, hitBoxes, x, y, w) {
  const rows = [
    {
      label: 'NÚMERO DE JOGADORES',
      value: `◄   ${cfg.playerCount} JOGADORES   ►`,
      sub: `Resistência: ${tableRow.resistance} (Azuis)  •  Espiões: ${tableRow.spies} (Vermelhos)  •  Missões: ${tableRow.missions.join(' - ')}`,
      color: THEME.COLORS.commander,
    },
    {
      label: 'MODO DE JOGO',
      value: cfg.mode === MODES.COMPLETE ? 'MODO 2: COMPLETO (PAPÉIS ESPECIAIS)' : 'MODO 1: CLÁSSICO (SIMPLES)',
      sub: cfg.mode === MODES.COMPLETE
        ? 'Inclui Comandante (Resistência) + Assassino (Espião) e papéis opcionais abaixo.'
        : 'Blefe puro sem papéis especiais: apenas Resistência vs Espiões.',
      color: cfg.mode === MODES.COMPLETE ? THEME.COLORS.focus : THEME.COLORS.resistance,
    },
    {
      label: 'GUARDA-COSTAS ("SALVA-VIDAS")',
      value: cfg.roleOptions.bodyguard ? 'ATIVADO' : 'DESATIVADO',
      sub: ROLE_META[ROLES.BODYGUARD].summary,
      sprite: 'bodyguard_shield',
      disabled: cfg.mode !== MODES.COMPLETE,
      color: THEME.COLORS.bodyguard,
    },
    {
      label: 'FALSO COMANDANTE ("INTRUSO")',
      value: cfg.roleOptions.falseCommander ? 'ATIVADO' : 'DESATIVADO',
      sub: ROLE_META[ROLES.FALSE_COMMANDER].summary,
      sprite: 'false_commander',
      disabled: cfg.mode !== MODES.COMPLETE,
      color: THEME.COLORS.falseCommander,
    },
    {
      label: 'ESPIÃO INFILTRADO (INVISÍVEL AO COMANDANTE)',
      value: cfg.roleOptions.deepCover ? 'ATIVADO' : 'DESATIVADO',
      sub: ROLE_META[ROLES.DEEP_COVER].summary,
      sprite: 'deep_cover',
      disabled: cfg.mode !== MODES.COMPLETE,
      color: THEME.COLORS.deepCover,
    },
    {
      label: 'ESPIÃO CEGO (NÃO CONHECE ALIADOS)',
      value: cfg.roleOptions.blindSpy ? 'ATIVADO' : 'DESATIVADO',
      sub: ROLE_META[ROLES.BLIND_SPY].summary,
      sprite: 'blind_spy',
      disabled: cfg.mode !== MODES.COMPLETE,
      color: THEME.COLORS.blindSpy,
    },
  ];

  rows.forEach((row, idx) => {
    const ry = y + idx * 71;
    const rh = 62;
    const focused = ui.setupFocus === idx;
    ctx.save();
    if (row.disabled) ctx.globalAlpha = 0.4;
    drawRoundedRect(
      ctx,
      x,
      ry,
      w,
      rh,
      12,
      focused ? '#192842' : '#121A2A',
      focused ? THEME.COLORS.focus : '#243247',
      focused ? 3 : 1.5,
    );

    const textStartX = row.sprite ? x + 64 : x + 20;
    if (row.sprite) {
      sprites.draw(ctx, row.sprite, x + 14, ry + 11, 40);
    }

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(17, '800'));
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, textStartX, ry + 22);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(13, '500'));
    ctx.fillText(row.sub, textStartX, ry + 45);

    const badgeW = idx <= 1 ? 390 : 140;
    const bx = x + w - badgeW - 16;
    const isOn = row.value === 'ATIVADO' || idx <= 1;
    drawRoundedRect(
      ctx,
      bx,
      ry + 13,
      badgeW,
      36,
      8,
      isOn ? 'rgba(14,165,233,0.18)' : '#1E293B',
      isOn ? row.color : '#475569',
      1.5,
    );
    ctx.fillStyle = isOn ? THEME.COLORS.textPrimary : THEME.COLORS.textMuted;
    setFont(ctx, displayFont(15, '800'));
    ctx.textAlign = 'center';
    ctx.fillText(row.value, bx + badgeW / 2, ry + 32);
    ctx.restore();

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });

  if (cfg.roleWarnings && cfg.roleWarnings.length > 0) {
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(14, '700'));
    ctx.textAlign = 'left';
    ctx.fillText(`[!] ${cfg.roleWarnings[0]}`, x + 8, y + 446);
  }
}

function renderSetupFamilyTab(ctx, engine, ui, hitBoxes, x, y, w) {
  const family = engine.getFamilyPool();
  const selected = engine.getSelectedFamilyIndices();
  const cols = 3;
  const gapX = 14;
  const gapY = 10;
  const cardW = Math.floor((w - gapX * (cols - 1)) / cols);
  const cardH = 62;

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(14, '600'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(
    `ELENCO DA FAMÍLIA (${selected.length} selecionados — mín. 5, máx. 10)  •  (A) Na Mesa  •  (Y) Renomear  •  (X) Bot CPU`,
    x,
    y + 12,
  );

  family.forEach((member, famIdx) => {
    const col = famIdx % cols;
    const row = Math.floor(famIdx / cols);
    const px = x + col * (cardW + gapX);
    const py = y + 32 + row * (cardH + gapY);
    const seatPos = selected.indexOf(famIdx);
    const isSelected = seatPos >= 0;
    const focused = ui.setupFocus === famIdx;
    const avColor = THEME.AVATAR_COLORS[(isSelected ? seatPos : famIdx) % THEME.AVATAR_COLORS.length];

    drawRoundedRect(
      ctx,
      px,
      py,
      cardW,
      cardH,
      11,
      focused ? '#1B2B45' : isSelected ? '#112238' : '#0E1422',
      focused ? THEME.COLORS.focus : isSelected ? THEME.COLORS.resistance : '#1E293B',
      focused ? 3 : isSelected ? 2 : 1.2,
    );

    // Avatar dot
    ctx.save();
    if (!isSelected) ctx.globalAlpha = 0.45;
    ctx.beginPath();
    ctx.arc(px + 28, py + cardH / 2, 18, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(16, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText((member.name || '?').charAt(0).toUpperCase(), px + 28, py + cardH / 2 + 1);
    ctx.restore();

    ctx.fillStyle = isSelected ? THEME.COLORS.textPrimary : THEME.COLORS.textMuted;
    setFont(ctx, displayFont(19, '800'));
    ctx.textAlign = 'left';
    ctx.fillText(member.name, px + 56, py + 23);

    ctx.fillStyle = isSelected ? THEME.COLORS.commander : '#475569';
    setFont(ctx, font(12, '700'));
    ctx.fillText(isSelected ? `NA MESA (#${seatPos + 1})` : 'FORA DA RODADA', px + 56, py + 44);

    // Right compact badges: Bot toggle + Rename hint
    if (isSelected) {
      const botX = px + cardW - 92;
      const botY = py + 15;
      drawRoundedRect(
        ctx,
        botX,
        botY,
        80,
        32,
        7,
        member.isBot ? '#312E81' : '#064E3B',
        member.isBot ? '#818CF8' : '#22C55E',
        1.5,
      );
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, font(12, '800'));
      ctx.textAlign = 'center';
      ctx.fillText(member.isBot ? '[CPU]' : 'HUMANO', botX + 40, botY + 17);
      hitBoxes.push({ x: botX, y: botY, w: 80, h: 32, onTap: () => ui.onFamilyBotTap(famIdx) });
    }

    hitBoxes.push({ x: px, y: py, w: isSelected ? cardW - 96 : cardW, h: cardH, onTap: () => ui.onFamilyToggleTap(famIdx) });
  });
}

function renderSetupRoomTab(ctx, cfg, ui, hitBoxes, x, y, w) {
  const timerLabels = { 0: 'DESLIGADO', 120: '2 MINUTOS', 180: '3 MINUTOS', 300: '5 MINUTOS' };
  const controlLabels = {
    [CONTROL_MODES.SINGLE_CONTROLLER]: '1 CONTROLE (PASS-AND-PLAY)',
    [CONTROL_MODES.MULTI_CONTROLLER]: 'MULTI-CONTROLE (ATÉ 8 JOY-CONS)',
    [CONTROL_MODES.PAIRS_CONTROLLER]: 'DUPLAS (1 CONTROLE P/ 2 VOTOS)',
  };
  const volPct = Math.round((cfg.audioVolume ?? 0.8) * 100);

  const rows = [
    {
      label: 'REVELAÇÃO INICIAL DE PAPÉIS',
      value: cfg.revealMode === REVEAL_MODES.DIGITAL_PASS ? 'DIGITAL NA TV (PASSAR CONTROLE)' : 'RITUAL DA MESA (OLHOS FECHADOS)',
      sub: cfg.revealMode === REVEAL_MODES.DIGITAL_PASS
        ? 'Cada primo segura (A) e vê na tela seu papel + aliados/comandantes sem precisar levantar polegar.'
        : 'Narrador passo a passo ("Espiões abram os olhos", "Guarda-Costas veja os Comandantes") — ótimo c/ cartas físicas!',
    },
    {
      label: 'ESQUEMA DE CONTROLES NO SWITCH',
      value: controlLabels[cfg.controlMode] || controlLabels[CONTROL_MODES.SINGLE_CONTROLLER],
      sub: 'No Switch OLED cabem até 8 controles! Multi-Controle e Duplas permitem votar simultaneamente com (A)/(B).',
    },
    {
      label: 'MODO DE VOTAÇÃO DA EQUIPE',
      value: cfg.voteMode === VOTE_MODES.ROOM_QUICK ? 'MODO A: RÁPIDA NA SALA (JOINHA)' : 'MODO B: SECRETA NO CONTROLE',
      sub: 'Modo A faz contagem 3-2-1 na TV; Modo B passa o controle com voto oculto.',
    },
    {
      label: 'CRONÔMETRO DE DISCUSSÃO',
      value: timerLabels[cfg.discussionSeconds] || '3 MINUTOS',
      sub: 'Mantém o debate dinâmico. Pressione (X) para pausar ou (R) para reiniciar na rodada.',
    },
    {
      label: 'MODO MEDIADOR / GUIA DE MESA',
      value: cfg.mediatorMode ? 'ATIVADO (FRASES DE NARRAÇÃO)' : 'DESATIVADO',
      sub: 'Exibe orientações curtas para 1 pessoa de fora conduzir as regras e a mesa.',
    },
    {
      label: 'ÁUDIO E VIBRAÇÃO (RUMBLE)',
      value: `VOLUME ${volPct}%  •  VIBRAÇÃO ${cfg.rumbleEnabled ? 'ON' : 'OFF'}`,
      sub: 'Use ◄/► para ajustar o volume (0%, 40%, 70%, 100%) e (A) para alternar a vibração.',
    },
    {
      label: 'GRÁFICOS (30 FPS NO SWITCH)',
      value: cfg.graphicsQuality === 'HIGH' ? 'ALTO (BRILHOS + PARTÍCULAS)' : 'DESEMPENHO (ULTRA LEVE)',
      sub: 'Desenho limitado a 30 fps no Switch para não travar; modo Desempenho desliga brilhos extras.',
    },
  ];

  rows.forEach((row, idx) => {
    const ry = y + idx * 65;
    const rh = 58;
    const focused = ui.setupFocus === idx;
    drawRoundedRect(
      ctx,
      x,
      ry,
      w,
      rh,
      11,
      focused ? '#192842' : '#121A2A',
      focused ? THEME.COLORS.focus : '#243247',
      focused ? 3 : 1.5,
    );

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(16, '800'));
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, x + 18, ry + 20);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(12.5, '500'));
    ctx.fillText(row.sub, x + 18, ry + 41);

    drawRoundedRect(ctx, x + w - 384, ry + 11, 368, 36, 8, 'rgba(14,165,233,0.16)', THEME.COLORS.commander, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(13.5, '800'));
    ctx.textAlign = 'center';
    ctx.fillText(row.value, x + w - 200, ry + 30);

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });
}


// === src/render/screens/role-reveal.js ===





function renderRoleRevealScreen(ctx, gameState, player, knowledge, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;

  // Guided Classic Table Ritual ("Olhos Fechados / Polegares")
  if (gameState.nightNarration && gameState.nightNarration.active) {
    const nar = gameState.nightNarration;
    const step = nar.steps[nar.stepIndex] || nar.steps[0];
    if (!step) return;

    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#070B14', step.accent, 3);

    // Step indicator pill
    drawRoundedRect(ctx, cx - 180, safe.top + 28, 360, 36, 18, '#111827', step.accent, 2);
    ctx.fillStyle = step.accent;
    setFont(ctx, displayFont(15, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`${step.badge}  (${nar.stepIndex + 1}/${nar.steps.length})`, cx, safe.top + 47);

    // Emblem
    sprites.draw(ctx, step.spriteKey, cx - 68, safe.top + 88, 136);

    // Giant readable narration headline
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(34, '900'));
    ctx.fillText(step.title, cx, safe.top + 266);

    // Script box for mediator / host to read aloud
    drawRoundedRect(ctx, safe.left + 90, safe.top + 306, safe.width - 180, 120, 16, '#121A2A', '#243247', 2);
    ctx.fillStyle = '#E2E8F0';
    setFont(ctx, font(21, '600'));
    drawCenteredWrapped(ctx, step.script, cx, safe.top + 350, safe.width - 230, 30);

    // Progress dots
    const dotSpan = nar.steps.length * 26;
    const dotStartX = cx - dotSpan / 2 + 13;
    for (let i = 0; i < nar.steps.length; i++) {
      ctx.beginPath();
      ctx.arc(dotStartX + i * 26, safe.top + 462, i === nar.stepIndex ? 8 : 5, 0, Math.PI * 2);
      ctx.fillStyle = i < nar.stepIndex ? THEME.COLORS.approve : i === nar.stepIndex ? step.accent : '#334155';
      ctx.fill();
    }

    // Advance CTA (highlighted + safe button)
    const isLast = nar.stepIndex >= nar.steps.length - 1;
    const btnW = 460;
    const btnX = cx - btnW / 2;
    const btnY = safe.top + 494;
    drawRoundedRect(ctx, btnX, btnY, btnW, 54, 14, isLast ? THEME.COLORS.approve : THEME.COLORS.focus, '#F8FAFC', 2);
    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(19, '900'));
    ctx.fillText(isLast ? '(+) INICIAR MISSÃO 1!' : '(+) PRÓXIMO PASSO DO RITUAL', cx, btnY + 28);
    hitBoxes.push({ x: btnX, y: btnY, w: btnW, h: 54, onTap: () => ui.onAdvanceNightTap() });

    drawControlBar(ctx, [
      { button: '+', label: isLast ? 'Começar Missão 1' : 'Próximo Passo (Seguro)' },
      { button: 'A', label: 'Avançar' },
      { button: '-', label: 'Regras / Config' },
    ]);
    return;
  }

  if (!player) return;

  const avColor = THEME.AVATAR_COLORS[player.id % THEME.AVATAR_COLORS.length];
  const progressText = `AGENTE ${gameState.revealCursor + 1} DE ${gameState.revealQueue.length}`;

  if (!gameState.revealCardOpen) {
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#05070C', '#1F2937', 2);

    drawRoundedRect(ctx, cx - 120, safe.top + 28, 240, 34, 10, '#111827', '#334155', 1.5);
    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, displayFont(14, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(progressText, cx, safe.top + 46);

    ctx.beginPath();
    ctx.arc(cx, 168, 44, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(40, '900'));
    ctx.fillText(player.name.charAt(0).toUpperCase(), cx, 170);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, displayFont(20, '700'));
    const promptLine = gameState.config.mediatorMode
      ? 'MEDIADOR: ENTREGUE O CONTROLE APENAS PARA'
      : 'PASSE O CONTROLE PARA';
    ctx.fillText(promptLine, cx, 244);

    ctx.fillStyle = avColor;
    setFont(ctx, displayFont(56, '900'));
    ctx.fillText(player.name.toUpperCase(), cx, 304);

    drawRoundedRect(ctx, cx - 350, 346, 700, 48, 12, '#1F1215', '#EF4444', 1.5);
    ctx.fillStyle = '#FECACA';
    setFont(ctx, font(18, '700'));
    ctx.fillText('[!] TODOS OS OUTROS JOGADORES: FECHEM OS OLHOS / DESVIEM O OLHAR', cx, 371);

    const holdRatio = Math.min(1, ui.confirmHoldSeconds / 0.8);
    drawHoldRing(ctx, cx, 476, 50, holdRatio, 'Segure (A) por 0,8s para revelar seu papel', THEME.COLORS.focus);

    drawControlBar(ctx, [
      { button: 'A', label: 'Segure (0,8s) para Revelar' },
      { button: '-', label: 'Regras / Config' },
    ]);
    return;
  }

  const flipT = Math.min(1, ui.cardFlipTimer / 0.35);
  const scaleX = Math.max(0.05, easeOutBack(flipT));
  const meta = ROLE_META[player.role];
  const isSpy = player.faction === FACTIONS.SPY;
  const bgFill = isSpy ? THEME.COLORS.spyDeep : THEME.COLORS.resistanceDeep;
  const accent = meta.color;

  ctx.save();
  ctx.translate(cx, 322);
  ctx.scale(scaleX, 1);
  ctx.translate(-cx, -322);

  drawRoundedRect(ctx, safe.left + 76, safe.top + 8, safe.width - 152, 562, 22, bgFill, accent, 4);

  drawRoundedRect(ctx, cx - 170, safe.top + 32, 340, 36, 18, '#05070C', accent, 2);
  ctx.fillStyle = accent;
  setFont(ctx, displayFont(16, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(isSpy ? 'FACÇÃO: ESPIÕES (VERMELHO)' : 'FACÇÃO: A RESISTÊNCIA (AZUL)', cx, safe.top + 51);

  sprites.draw(ctx, meta.spriteKey, cx - 64, safe.top + 84, 128);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(42, '900'));
  ctx.fillText(meta.name.toUpperCase(), cx, safe.top + 244);

  ctx.fillStyle = '#E2E8F0';
  setFont(ctx, font(18, '600'));
  ctx.fillText(meta.summary, cx, safe.top + 284);

  const kX = safe.left + 120;
  const kY = safe.top + 318;
  const kW = safe.width - 240;
  const kH = 178;
  drawRoundedRect(ctx, kX, kY, kW, kH, 14, 'rgba(5, 7, 12, 0.78)', accent, 2);

  ctx.fillStyle = THEME.COLORS.focus;
  setFont(ctx, displayFont(15, '900'));
  ctx.fillText(knowledge.headline, cx, kY + 28);

  if (knowledge.knownPlayers.length > 0) {
    const chipW = Math.min(240, Math.floor((kW - 60) / knowledge.knownPlayers.length) - 12);
    const totalW = knowledge.knownPlayers.length * chipW + (knowledge.knownPlayers.length - 1) * 14;
    let startChipX = cx - totalW / 2;
    for (const kp of knowledge.knownPlayers) {
      drawRoundedRect(ctx, startChipX, kY + 52, chipW, 64, 10, '#111827', kp.color, 2);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, displayFont(22, '800'));
      ctx.fillText(kp.name, startChipX + chipW / 2, kY + 75);
      ctx.fillStyle = kp.color;
      setFont(ctx, font(11, '800'));
      ctx.fillText(kp.label, startChipX + chipW / 2, kY + 100);
      startChipX += chipW + 14;
    }
  } else {
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(20, '700'));
    ctx.fillText('Nenhum outro agente revelado para você.', cx, kY + 86);
  }

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(15, '600'));
  ctx.fillText(knowledge.note, cx, kY + 148);

  const btnW = 420;
  const btnX = cx - btnW / 2;
  const btnY = safe.top + 510;
  drawRoundedRect(ctx, btnX, btnY, btnW, 48, 12, THEME.COLORS.focus, '#FEF08A', 2);
  ctx.fillStyle = '#05070C';
  setFont(ctx, displayFont(18, '900'));
  ctx.fillText('(A) ENTENDI — OCULTAR E PASSAR CONTROLE', cx, btnY + 25);
  hitBoxes.push({ x: btnX, y: btnY, w: btnW, h: 48, onTap: () => ui.onConfirmRevealTap() });

  ctx.restore();

  drawControlBar(ctx, [
    { button: 'A', label: 'Ocultar Identidade (Trava Única)' },
  ]);
}

function drawCenteredWrapped(ctx, text, cx, y, maxWidth, lineHeight) {
  const words = text.split(' ');
  let line = '';
  let cy = y;
  for (const w of words) {
    const test = line ? `${line} ${w}` : w;
    if (((ctx.measureText(test) || {}).width || test.length * 10) > maxWidth && line) {
      ctx.fillText(line, cx, cy);
      line = w;
      cy += lineHeight;
    } else {
      line = test;
    }
  }
  if (line) ctx.fillText(line, cx, cy);
}


// === src/render/screens/board-vote.js ===




function renderTeamProposalScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const leader = gameState.players[gameState.leaderIndex];
  const highQuality = gameState.config.graphicsQuality !== 'PERFORMANCE';

  drawHudHeader(ctx, gameState, animator, ui.timer, sprites);

  const chosen = gameState.proposedTeam.length;
  const ready = chosen === ui.requiredTeamSize;

  const rects = computePlayerGridLayout(gameState.players.length);
  gameState.players.forEach((player, idx) => {
    const r = rects[idx];
    const selected = gameState.proposedTeam.includes(player.id);
    const focused = !leader.isBot && ui.boardFocus === idx;
    drawPlayerCard(ctx, r, player, {
      focused,
      isLeader: idx === gameState.leaderIndex,
      selected,
      missionTrail: getPlayerMissionBadges(player.id, gameState.missionResults),
      highQuality,
    }, sprites, animator);

    if (!leader.isBot) {
      hitBoxes.push({ x: r.x, y: r.y, w: r.w, h: r.h, onTap: () => ui.onBoardCardTap(idx) });
    }
  });

  // Floating status ribbon cleanly placed between HUD header (y<=148) and cards (y>=190)
  const bannerW = 860;
  const bannerX = (THEME.WIDTH - bannerW) / 2;
  const bannerY = 154;
  const bannerColor = leader.isBot
    ? '#312E81'
    : ready
      ? '#14532D'
      : '#101828';
  const bannerBorder = leader.isBot
    ? '#818CF8'
    : ready
      ? THEME.COLORS.approve
      : THEME.COLORS.focus;

  drawRoundedRect(ctx, bannerX, bannerY, bannerW, 28, 9, bannerColor, bannerBorder, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(14, '800'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const msg = leader.isBot
    ? `[CPU] CONVOCANDO: ${leader.name.toUpperCase()} ESTÁ ESCALANDO A EQUIPE...`
    : ready
      ? `✓ EQUIPE COMPLETA (${chosen}/${ui.requiredTeamSize}) — PRESSIONE (+) PARA IR À VOTAÇÃO!`
      : `★ CONVOCANDO AGORA: ${leader.name.toUpperCase()}  •  ESCOLHA ${ui.requiredTeamSize} AGENTES PARA A MISSÃO ${gameState.missionIndex + 1} (${chosen}/${ui.requiredTeamSize})`;
  ctx.fillText(msg, THEME.WIDTH / 2, bannerY + 15);

  if (ready && !leader.isBot) {
    hitBoxes.push({ x: bannerX, y: bannerY, w: bannerW, h: 28, onTap: () => ui.onConfirmTeamTap() });
  }

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mover' },
    { button: 'A', label: 'Escalar / Remover' },
    ...(ready && !leader.isBot ? [{ button: '+', label: 'Confirmar Equipe' }] : []),
    ...(ui.timer.enabled ? [{ button: 'X', label: ui.timer.paused ? 'Retomar Timer' : 'Pausar Timer' }] : []),
    ...(ui.timer.enabled ? [{ button: 'R', label: 'Zerar Timer' }] : []),
    { button: 'Y', label: 'Histórico' },
    { button: '-', label: 'Regras / Config' },
  ]);
}

function renderTeamVoteScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  const highQuality = gameState.config.graphicsQuality !== 'PERFORMANCE';
  drawHudHeader(ctx, gameState, animator, { enabled: false }, sprites);

  // Vote Result Banner (Approved or Rejected)
  if (gameState.voteBannerActive && gameState.lastVoteResult) {
    const res = gameState.lastVoteResult;
    const rects = computePlayerGridLayout(gameState.players.length);
    gameState.players.forEach((player, idx) => {
      drawPlayerCard(ctx, rects[idx], player, {
        isLeader: idx === gameState.leaderIndex,
        selected: gameState.proposedTeam.includes(player.id),
        voteState: res.approverIds.includes(player.id),
        missionTrail: getPlayerMissionBadges(player.id, gameState.missionResults),
        highQuality,
      }, sprites, animator);
    });

    const bw = 740;
    const bh = 160;
    const bx = cx - bw / 2;
    const by = 308;
    const accent = res.approved ? THEME.COLORS.approve : THEME.COLORS.reject;
    drawRoundedRect(ctx, bx, by, bw, bh, 18, 'rgba(5,7,12,0.95)', accent, 4);

    ctx.fillStyle = accent;
    setFont(ctx, displayFont(42, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(res.approved ? '✓ EQUIPE APROVADA!' : '✕ EQUIPE REJEITADA!', cx, by + 50);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(19, '700'));
    const detail = res.approved
      ? `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar — Hora da Missão!`
      : `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar (Empate rejeita) — Rejeições: ${gameState.consecutiveRejections}/5`;
    ctx.fillText(detail, cx, by + 98);

    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, displayFont(16, '800'));
    ctx.fillText('Pressione (+) ou (A) para continuar', cx, by + 134);
    hitBoxes.push({ x: bx, y: by, w: bw, h: bh, onTap: () => ui.onFinishVoteBannerTap() });

    drawControlBar(ctx, [
      { button: '+', label: 'Continuar' },
      { button: 'A', label: 'Continuar' },
      { button: 'Y', label: 'Histórico' },
    ]);
    return;
  }

  // Mode A: Room Quick Vote Countdown (3... 2... 1... VOTEM!)
  if (gameState.config.voteMode === VOTE_MODES.ROOM_QUICK && ui.voteCountdown > 0) {
    drawRoundedRect(ctx, safe.left + 110, 196, safe.width - 220, 390, 22, '#0B111E', THEME.COLORS.focus, 3);
    const num = Math.ceil(ui.voteCountdown);
    const pulse = 1 + (ui.voteCountdown - Math.floor(ui.voteCountdown)) * 0.25;

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, displayFont(22, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join('  •  ');
    ctx.fillText(`EQUIPE PROPOSTA: ${teamNames}`, cx, 246);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(24, '800'));
    ctx.fillText('PREPAREM O JOINHA: PARA CIMA (APROVAR) OU PARA BAIXO (REJEITAR)!', cx, 298);

    ctx.save();
    ctx.translate(cx, 424);
    ctx.scale(pulse, pulse);
    ctx.fillStyle = num <= 1 ? THEME.COLORS.approve : THEME.COLORS.focus;
    setFont(ctx, displayFont(132, '900'));
    ctx.fillText(String(num), 0, 0);
    ctx.restore();

    ctx.fillStyle = THEME.COLORS.textMuted;
    setFont(ctx, font(16, '600'));
    ctx.fillText('Pressione (A) ou (+) para pular a contagem', cx, 540);
    hitBoxes.push({ x: safe.left + 110, y: 196, w: safe.width - 220, h: 390, onTap: () => ui.onSkipCountdownTap() });

    drawControlBar(ctx, [{ button: 'A', label: 'Pular Contagem' }]);
    return;
  }

  // Mode A: Quick Tally Grid (supports 1 Controller, Multi-Controller up to 8 pads, and Pairs!)
  if (gameState.config.voteMode === VOTE_MODES.ROOM_QUICK) {
    const rects = computePlayerGridLayout(gameState.players.length);
    const cMode = gameState.config.controlMode;
    let approvals = 0;
    let rejections = 0;
    gameState.players.forEach((player, idx) => {
      const vote = Boolean(gameState.quickVotes[player.id]);
      if (vote) approvals++; else rejections++;
      const padBadge = cMode === CONTROL_MODES.MULTI_CONTROLLER && idx < 8
        ? `P${idx + 1}`
        : cMode === CONTROL_MODES.PAIRS_CONTROLLER && idx < 8
          ? `C${Math.floor(idx / 2) + 1}`
          : null;
      drawPlayerCard(ctx, rects[idx], player, {
        focused: ui.boardFocus === idx,
        isLeader: idx === gameState.leaderIndex,
        selected: gameState.proposedTeam.includes(player.id),
        voteState: vote,
        missionTrail: getPlayerMissionBadges(player.id, gameState.missionResults),
        padBadge,
        highQuality,
      }, sprites, animator);
      if (!player.isBot) {
        hitBoxes.push({ x: rects[idx].x, y: rects[idx].y, w: rects[idx].w, h: rects[idx].h, onTap: () => ui.onVoteCardTap(idx) });
      }
    });

    const willPass = approvals > rejections;
    const isMulti = cMode !== CONTROL_MODES.SINGLE_CONTROLLER;
    const bannerW = 1040;
    const bannerX = cx - bannerW / 2;
    drawRoundedRect(ctx, bannerX, 154, bannerW, 28, 9, willPass ? '#14532D' : '#7F1D1D', willPass ? THEME.COLORS.approve : THEME.COLORS.reject, 2);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(14, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const multiHint = isMulti
      ? `  •  CONTROLES (${ui.connectedGamepads || 0}/8): (A) APROVA / (B) REJEITA  •  (+) CONFIRMAR`
      : '  •  MARQUE QUEM REJEITOU E APERTE (+)';
    ctx.fillText(
      `VOTOS: ✓ ${approvals} APROVAR × ✕ ${rejections} REJEITAR (${willPass ? 'APROVADA' : 'REJEITADA'})${multiHint}`,
      cx,
      169,
    );
    hitBoxes.push({ x: bannerX, y: 154, w: bannerW, h: 28, onTap: () => ui.onConfirmVotesTap() });

    drawControlBar(ctx, [
      { button: 'D-Pad', label: 'Mover' },
      { button: 'A', label: 'Alternar Voto' },
      { button: '+', label: 'Confirmar Votos (Seguro)' },
      { button: 'Y', label: 'Histórico' },
      { button: '-', label: 'Regras / Config' },
    ]);
    return;
  }

  // Mode B: Secret Pass-and-Play Vote
  const voter = ui.currentSecretVoter;
  if (!voter) return;
  const avColor = THEME.AVATAR_COLORS[voter.id % THEME.AVATAR_COLORS.length];

  if (voter.isBot) {
    drawRoundedRect(ctx, safe.left + 120, 210, safe.width - 240, 340, 20, '#0B111E', '#818CF8', 2.5);
    ctx.fillStyle = '#818CF8';
    setFont(ctx, displayFont(20, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('VOTO SECRETO — AGENTE CPU', cx, 320);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(38, '900'));
    ctx.fillText(`[CPU] ${voter.name.toUpperCase()} ESTÁ VOTANDO...`, cx, 384);
    drawControlBar(ctx, [{ button: 'CPU', label: 'Registrando voto secreto...' }]);
    return;
  }

  drawRoundedRect(ctx, safe.left + 80, 186, safe.width - 160, 412, 20, '#05070C', THEME.COLORS.cardBorder, 2);
  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, displayFont(18, '700'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VOTO SECRETO NO CONTROLE — DEMAIS JOGADORES DESVIEM O OLHAR', cx, 224);

  if (!ui.secretVoteCurtainOpen) {
    ctx.fillStyle = avColor;
    setFont(ctx, displayFont(42, '900'));
    ctx.fillText(voter.name.toUpperCase(), cx, 300);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(20, '700'));
    ctx.fillText('Passe o controle para esta pessoa.', cx, 372);
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(18, '700'));
    const holdPct = Math.min(1, (ui.confirmHoldSeconds || 0) / 0.5);
    ctx.fillText(
      holdPct > 0 ? `Segurando (A)... ${Math.round(holdPct * 100)}%` : 'Segure (A) para abrir seu voto secreto',
      cx,
      430,
    );
    drawControlBar(ctx, [{ button: 'Segurar A', label: 'Abrir voto secreto' }]);
    return;
  }

  ctx.fillStyle = avColor;
  setFont(ctx, displayFont(42, '900'));
  ctx.fillText(voter.name.toUpperCase(), cx, 276);

  const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join(' • ');
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, font(18, '600'));
  ctx.fillText(`Equipe proposta: ${teamNames}`, cx, 322);

  const cards = [
    { side: 'left', approve: true, label: '✓ APROVAR', color: THEME.COLORS.approve, bg: '#14532D' },
    { side: 'right', approve: false, label: '✕ REJEITAR', color: THEME.COLORS.reject, bg: '#7F1D1D' },
  ];
  cards.forEach((c, idx) => {
    const cw = 320;
    const ch = 150;
    const cxCard = idx === 0 ? cx - cw - 30 : cx + 30;
    const cyCard = 368;
    const focused = ui.secretVoteChoice === c.approve;
    drawRoundedRect(ctx, cxCard, cyCard, cw, ch, 16, focused ? c.bg : '#121A2A', focused ? THEME.COLORS.focus : c.color, focused ? 4 : 2);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(28, '900'));
    ctx.fillText(c.label, cxCard + cw / 2, cyCard + ch / 2);
    hitBoxes.push({ x: cxCard, y: cyCard, w: cw, h: ch, onTap: () => ui.onSecretVoteTap(c.approve) });
  });

  ctx.fillStyle = THEME.COLORS.focus;
  setFont(ctx, font(16, '700'));
  ctx.fillText(
    ui.secretVoteChoice === null ? 'Use ← ou → para escolher e depois (A) para confirmar' : 'Pressione (A) novamente para confirmar seu voto secreto',
    cx,
    556,
  );

  drawControlBar(ctx, [
    { button: '←/→', label: 'Escolher Voto' },
    { button: 'A', label: 'Confirmar' },
  ]);
}


// === src/render/screens/mission-endgame.js ===





function renderMissionExecutionScreen(ctx, gameState, agent, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  if (!agent) return;
  const avColor = THEME.AVATAR_COLORS[agent.id % THEME.AVATAR_COLORS.length];
  const turn = gameState.missionTurn;

  if (agent.isBot) {
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#070B14', '#818CF8', 2.5);
    ctx.fillStyle = '#818CF8';
    setFont(ctx, font(20, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`MISSÃO ${gameState.missionIndex + 1}  •  AGENTE ${gameState.missionCursor + 1} DE ${gameState.missionQueue.length}`, cx, 260);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(40, '900'));
    ctx.fillText(`[CPU] ${agent.name.toUpperCase()} EXECUTANDO MISSÃO...`, cx, 330);
    drawControlBar(ctx, [{ button: 'CPU', label: 'Enviando decisão secreta...' }]);
    return;
  }

  if (!turn.terminalOpen) {
    // Anti-Leak Curtain before Mission Decision (requires Hold A — no instant tap bypass)
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#05070C', THEME.COLORS.resistance, 2);

    drawRoundedRect(ctx, cx - 220, safe.top + 28, 440, 36, 10, '#092B47', THEME.COLORS.resistance, 1.5);
    ctx.fillStyle = THEME.COLORS.commander;
    setFont(ctx, font(15, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`MISSÃO ${gameState.missionIndex + 1}  •  AGENTE ${gameState.missionCursor + 1} DE ${gameState.missionQueue.length}`, cx, safe.top + 47);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(20, '700'));
    ctx.fillText(
      gameState.config.mediatorMode ? 'MEDIADOR: PASSE O CONTROLE APENAS PARA' : 'PASSE O CONTROLE PARA O AGENTE ESCALADO',
      cx,
      166,
    );

    ctx.fillStyle = avColor;
    setFont(ctx, font(56, '900'));
    ctx.fillText(agent.name.toUpperCase(), cx, 232);

    drawRoundedRect(ctx, cx - 340, 286, 680, 48, 12, '#1F1215', '#EF4444', 1.5);
    ctx.fillStyle = '#FECACA';
    setFont(ctx, font(18, '700'));
    ctx.fillText('[!] DEMAIS JOGADORES: DESVIEM O OLHAR ENQUANTO O AGENTE VOTA', cx, 311);

    const ratio = Math.min(1, ui.confirmHoldSeconds / 0.5);
    drawHoldRing(ctx, cx, 434, 52, ratio, 'Segure (A) por 0,5s para abrir o terminal da missão', THEME.COLORS.focus);

    drawControlBar(ctx, [{ button: 'A', label: 'Segure (0,5s) para Abrir Terminal' }]);
    return;
  }

  // Private Anti-Leak Decision Terminal (randomized left/right sides, neutral center cursor!)
  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#070B14', '#334155', 2);

  ctx.fillStyle = avColor;
  setFont(ctx, font(28, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(`TERMINAL CONFIDENCIAL — ${agent.name.toUpperCase()}`, cx, safe.top + 42);

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(16, '600'));
  ctx.fillText('Use ← ou → para destacar sua carta e aperte (A) duas vezes para confirmar (lados sorteados anti-cola)', cx, safe.top + 78);

  const order = turn.cardOrder;
  const cw = 360;
  const ch = 310;
  const cardY = 166;

  order.forEach((cardType, idx) => {
    const isSuccess = cardType === MISSION_CARDS.SUCCESS;
    const cardX = idx === 0 ? cx - cw - 42 : cx + 42;
    const isSelected = turn.selectedCard === cardType;
    const isConfirming = isSelected && turn.awaitingConfirm;

    if (isSelected) {
      drawFocusGlowRect(ctx, cardX, cardY, cw, ch, 20, 16);
    }
    drawRoundedRect(
      ctx,
      cardX,
      cardY,
      cw,
      ch,
      20,
      isSuccess ? THEME.COLORS.resistanceDeep : THEME.COLORS.spyDeep,
      isSelected ? THEME.COLORS.focus : isSuccess ? THEME.COLORS.resistance : THEME.COLORS.spy,
      isSelected ? 5 : 2.5,
    );

    sprites.draw(ctx, isSuccess ? 'card_success' : 'card_sabotage', cardX + cw / 2 - 64, cardY + 34, 128);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(34, '900'));
    ctx.fillText(isSuccess ? 'SUCESSO' : 'SABOTAGEM', cardX + cw / 2, cardY + 206);

    ctx.fillStyle = isConfirming ? THEME.COLORS.focus : THEME.COLORS.textSecondary;
    setFont(ctx, font(16, '700'));
    ctx.fillText(
      isConfirming
        ? 'APERTE (A) NOVAMENTE PARA ENVIAR!'
        : isSelected
          ? 'SELECIONADA — APERTE (A)'
          : idx === 0
            ? '◄ APERTE ESQUERDA'
            : 'APERTE DIREITA ►',
      cardX + cw / 2,
      cardY + 258,
    );

    hitBoxes.push({ x: cardX, y: cardY, w: cw, h: ch, onTap: () => ui.onMissionCardTap(cardType) });
  });

  // Neutral center indicator or discreet Resistance warning
  if (turn.warning) {
    drawRoundedRect(ctx, cx - 360, 512, 720, 48, 12, '#092B47', THEME.COLORS.commander, 2);
    ctx.fillStyle = '#E0F2FE';
    setFont(ctx, font(16, '800'));
    ctx.fillText(`[!] ${turn.warning}`, cx, 537);
  } else if (!turn.selectedCard) {
    drawRoundedRect(ctx, cx - 220, 512, 440, 44, 12, '#111827', THEME.COLORS.focus, 2);
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(16, '800'));
    ctx.fillText('◄  ESCOLHA UM LADO PARA DESTACAR  ►', cx, 535);
  }

  drawControlBar(ctx, [
    { button: '←/→', label: 'Escolher Carta' },
    { button: 'A', label: turn.awaitingConfirm ? 'Confirmar Envio' : 'Selecionar' },
  ]);
}

function renderMissionRevealScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  const rev = gameState.missionReveal;
  const allRevealed = rev.revealedCount >= rev.cards.length;

  drawHudHeader(ctx, gameState, animator, { enabled: false }, sprites);
  drawRoundedRect(ctx, safe.left, 166, safe.width, 446, 18, '#0B101B', THEME.COLORS.cardBorder, 2);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, font(28, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(`RESULTADO DA MISSÃO ${gameState.missionIndex + 1} (CARTAS EMBARALHADAS)`, cx, 208);

  const count = rev.cards.length;
  const cardW = Math.min(186, Math.floor((safe.width - 120 - (count - 1) * 20) / count));
  const cardH = 236;
  const totalW = count * cardW + (count - 1) * 20;
  const startX = cx - totalW / 2;
  const cardY = 254;

  rev.cards.forEach((cardType, idx) => {
    const x = startX + idx * (cardW + 20);
    const revealed = idx < rev.revealedCount;
    const isSuccess = cardType === MISSION_CARDS.SUCCESS;

    if (!revealed) {
      drawRoundedRect(ctx, x, cardY, cardW, cardH, 16, '#1E293B', '#475569', 2);
      ctx.fillStyle = '#64748B';
      setFont(ctx, font(48, '900'));
      ctx.fillText('?', x + cardW / 2, cardY + cardH / 2);
    } else {
      drawRoundedRect(
        ctx,
        x,
        cardY,
        cardW,
        cardH,
        16,
        isSuccess ? THEME.COLORS.resistanceDeep : THEME.COLORS.spyDeep,
        isSuccess ? THEME.COLORS.resistance : THEME.COLORS.spy,
        3,
      );
      sprites.draw(ctx, isSuccess ? 'card_success' : 'card_sabotage', x + cardW / 2 - 48, cardY + 34, 96);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, font(20, '900'));
      ctx.fillText(isSuccess ? 'SUCESSO' : 'SABOTAGEM', x + cardW / 2, cardY + 178);
    }
  });

  if (allRevealed) {
    const winRes = rev.outcome === FACTIONS.RESISTANCE;
    const bannerColor = winRes ? THEME.COLORS.resistance : THEME.COLORS.spy;
    drawRoundedRect(ctx, cx - 350, 520, 700, 66, 14, winRes ? '#092B47' : '#3E0B14', bannerColor, 3);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(24, '900'));
    const title = winRes
      ? `✓ MISSÃO CUMPRIDA! (${rev.sabotageCount} sabotagem${rev.sabotageCount === 1 ? '' : 's'} / precisa ${rev.failsRequired})`
      : `✕ MISSÃO SABOTADA! (${rev.sabotageCount} sabotagem${rev.sabotageCount === 1 ? '' : 's'})`;
    ctx.fillText(title, cx, 554);
    hitBoxes.push({ x: cx - 350, y: 520, w: 700, h: 66, onTap: () => ui.onFinishMissionRevealTap() });
  } else {
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(18, '700'));
    ctx.fillText('Virando cartas...', cx, 550);
  }

  drawControlBar(ctx, [
    { button: 'A', label: allRevealed ? 'Continuar' : 'Revelar Próxima Carta' },
  ]);
}

function renderAssassinationScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const cx = THEME.WIDTH / 2;
  const assassin = gameState.players.find((p) => p.role === ROLES.ASSASSIN);
  drawHudHeader(ctx, gameState, animator, { enabled: false }, sprites);

  const rects = computePlayerGridLayout(gameState.players.length);
  gameState.players.forEach((player, idx) => {
    const isResistance = player.faction === FACTIONS.RESISTANCE;
    const focused = isResistance && ui.boardFocus === idx;
    drawPlayerCard(ctx, rects[idx], player, {
      focused,
      revealRole: !isResistance,
      targetable: isResistance,
      crosshair: isResistance,
    }, sprites, animator);

    if (isResistance && (!assassin || !assassin.isBot)) {
      hitBoxes.push({ x: rects[idx].x, y: rects[idx].y, w: rects[idx].w, h: rects[idx].h, onTap: () => ui.onAssassinationTap(idx) });
    }
  });

  const bannerW = 880;
  drawRoundedRect(ctx, cx - bannerW / 2, 154, bannerW, 28, 9, '#450A0A', THEME.COLORS.assassin, 2.5);
  ctx.fillStyle = '#FFE4E6';
  setFont(ctx, font(14, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const msg = assassin && assassin.isBot
    ? `[CPU] ASSASSINO ${assassin.name.toUpperCase()} ESTÁ ESCOLHENDO O ALVO...`
    : ui.assassinConfirmTarget !== null
      ? `[ALVO] CONFIRMAR TIRO EM ${gameState.players[ui.assassinConfirmTarget].name.toUpperCase()}? PRESSIONE (A) NOVAMENTE!`
      : `[ASSASSINATO] ${assassin ? assassin.name.toUpperCase() : 'ASSASSINO'}: ESCOLHA QUEM É O COMANDANTE!`;
  ctx.fillText(msg, cx, 169);

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mirar na Resistência' },
    { button: 'A', label: ui.assassinConfirmTarget !== null ? 'Confirmar Tiro' : 'Selecionar Alvo' },
    { button: 'Y', label: 'Histórico' },
  ]);
}

function renderGameOverScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  const resWon = gameState.winner === FACTIONS.RESISTANCE;
  const accent = resWon ? THEME.COLORS.resistance : THEME.COLORS.spy;

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 134, 18, resWon ? THEME.COLORS.resistanceDeep : THEME.COLORS.spyDeep, accent, 3);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, font(42, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(resWon ? '★ VITÓRIA DA RESISTÊNCIA! ★' : '✕ VITÓRIA DOS ESPIÕES! ✕', cx, safe.top + 48);

  const reasons = {
    THREE_SUCCESSFUL_MISSIONS: '3 Missões concluídas com sucesso!',
    THREE_SABOTAGED_MISSIONS: 'Os Espiões sabotaram 3 Missões!',
    FIVE_REJECTIONS: '5 equipes rejeitadas seguidas — os Espiões tomaram o controle!',
    COMMANDER_ASSASSINATED: `O Assassino eliminou o Comandante (${gameState.assassination.targetId !== null ? gameState.players[gameState.assassination.targetId].name : ''})!`,
    ASSASSINATION_MISSED: `O Assassino errou o tiro (${gameState.assassination.targetId !== null ? gameState.players[gameState.assassination.targetId].name : ''} não era o Comandante)!`,
  };
  ctx.fillStyle = '#E2E8F0';
  setFont(ctx, font(18, '700'));
  ctx.fillText(reasons[gameState.winReason] || '', cx, safe.top + 96);

  // Reveal all players' real roles in the grid
  const rects = computePlayerGridLayout(gameState.players.length);
  gameState.players.forEach((player, idx) => {
    drawPlayerCard(ctx, rects[idx], player, {
      revealRole: true,
      focused: false,
      isLeader: false,
    }, sprites, animator);
  });

  // Action bar + clickable shortcuts
  drawControlBar(ctx, [
    { button: 'A', label: 'Jogar Novamente (Mesmos Jogadores)' },
    { button: 'B', label: 'Voltar à Configuração' },
    { button: 'Y', label: 'Ver Histórico Completo' },
  ]);
  hitBoxes.push({ x: safe.left, y: 626, w: 430, h: 54, onTap: () => ui.onRematchTap() });
  hitBoxes.push({ x: safe.left + 440, y: 626, w: 330, h: 54, onTap: () => ui.onBackToSetupTap() });
}


// === src/render/screens/overlays.js ===





function renderHistoryOverlay(ctx, gameState, ui, hitBoxes) {
  const safe = THEME.SAFE;
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 576, 18, '#0B111E', THEME.COLORS.focus, 3);

  ctx.fillStyle = THEME.COLORS.focus;
  setFont(ctx, displayFont(26, '900'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('HISTÓRICO DE DEDUÇÃO E VOTOS', safe.left + 28, safe.top + 38);

  const perPage = 8;
  const totalPages = Math.max(1, Math.ceil(gameState.history.length / perPage));
  const page = Math.max(0, Math.min(ui.historyPage, totalPages - 1));

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(15, '700'));
  ctx.textAlign = 'right';
  ctx.fillText(`Página ${page + 1} / ${totalPages}`, safe.right - 28, safe.top + 38);

  const headerY = safe.top + 82;
  ctx.fillStyle = '#94A3B8';
  setFont(ctx, font(13, '800'));
  ctx.textAlign = 'left';
  ctx.fillText('MISSÃO', safe.left + 26, headerY);
  ctx.fillText('LÍDER', safe.left + 114, headerY);
  ctx.fillText('EQUIPE ESCALADA', safe.left + 244, headerY);
  ctx.fillText('APROVARAM (✓)', safe.left + 530, headerY);
  ctx.fillText('REJEITARAM (✕)', safe.left + 770, headerY);
  ctx.fillText('RESULTADO', safe.left + 1004, headerY);

  ctx.strokeStyle = '#1F2937';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.moveTo(safe.left + 20, headerY + 18);
  ctx.lineTo(safe.right - 20, headerY + 18);
  ctx.stroke();

  if (gameState.history.length === 0) {
    ctx.fillStyle = THEME.COLORS.textMuted;
    setFont(ctx, font(22, '700'));
    ctx.textAlign = 'center';
    ctx.fillText('Nenhuma votação registrada ainda nesta partida.', THEME.WIDTH / 2, 340);
  } else {
    const slice = gameState.history.slice(page * perPage, (page + 1) * perPage);
    const nameOf = (id) => (gameState.players[id] ? gameState.players[id].name.slice(0, 8) : '?');

    slice.forEach((entry, idx) => {
      const ry = headerY + 46 + idx * 54;
      drawRoundedRect(ctx, safe.left + 20, ry - 20, safe.width - 40, 44, 8, idx % 2 === 0 ? '#121A2A' : '#0E1525', '#243247', 1);

      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, font(14, '800'));
      ctx.textAlign = 'left';
      ctx.fillText(`M${entry.missionNumber}`, safe.left + 32, ry + 2);
      ctx.fillText(nameOf(entry.leaderId), safe.left + 114, ry + 2);

      ctx.fillStyle = THEME.COLORS.commander;
      setFont(ctx, font(13, '700'));
      ctx.fillText(entry.teamIds.map(nameOf).join(', ').slice(0, 32), safe.left + 244, ry + 2);

      ctx.fillStyle = '#86EFAC';
      ctx.fillText(entry.approverIds.map(nameOf).join(', ').slice(0, 26) || '—', safe.left + 530, ry + 2);

      ctx.fillStyle = '#FCA5A5';
      ctx.fillText(entry.rejecterIds.map(nameOf).join(', ').slice(0, 26) || '—', safe.left + 770, ry + 2);

      let resText = 'REJEITADA';
      let resColor = THEME.COLORS.reject;
      if (entry.approved) {
        if (entry.missionOutcome === FACTIONS.RESISTANCE) {
          resText = `SUCESSO (${entry.sabotageCount}✕)`;
          resColor = THEME.COLORS.resistance;
        } else if (entry.missionOutcome === FACTIONS.SPY) {
          resText = `SABOTADA (${entry.sabotageCount}✕)`;
          resColor = THEME.COLORS.spy;
        } else {
          resText = 'APROVADA';
          resColor = THEME.COLORS.approve;
        }
      }
      ctx.fillStyle = resColor;
      setFont(ctx, font(13, '900'));
      ctx.fillText(resText, safe.left + 1004, ry + 2);
    });
  }

  hitBoxes.push({ x: safe.left, y: 626, w: safe.width, h: 54, onTap: () => ui.onCloseOverlayTap() });
  drawControlBar(ctx, [
    { button: 'L/R', label: 'Mudar Página' },
    { button: 'B / Y', label: 'Fechar Histórico' },
  ]);
  ctx.restore();
}

function renderRulesOverlay(ctx, gameState, ui, sprites, sfx, hitBoxes) {
  const safe = THEME.SAFE;
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 576, 18, '#0B111E', THEME.COLORS.resistance, 3);

  const tabs = ['REGRAS', 'PAPÉIS', 'CONTROLES', 'PAUSA & CONFIG', 'ATUALIZAÇÕES'];
  tabs.forEach((label, idx) => {
    const active = ui.rulesTab === idx;
    const tw = 210;
    const tx = safe.left + 22 + idx * (tw + 14);
    const ty = safe.top + 18;
    const activeBg = idx === 4 ? '#0E7490' : THEME.COLORS.resistance;
    drawRoundedRect(ctx, tx, ty, tw, 44, 10, active ? activeBg : '#1A2436', active ? '#BAE6FD' : '#334155', 2);
    ctx.fillStyle = active && idx !== 4 ? '#05070C' : THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(14, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(label, tx + tw / 2, ty + 23);
    hitBoxes.push({ x: tx, y: ty, w: tw, h: 44, onTap: () => ui.onRulesTabTap(idx) });
  });

  const bodyX = safe.left + 32;
  const bodyY = safe.top + 86;
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';

  if (ui.rulesTab === 0) {
    const lines = [
      '• OBJETIVO: A Resistência (Azul) vence ao completar 3 de 5 missões. Os Espiões (Vermelho) vencem se sabotarem 3 missões ou causarem 5 rejeições seguidas de equipe.',
      '• TRILHA VISUAL NOS CARDS (M1..M5): Cada card mostra em Azul ou Vermelho quais missões aquele jogador participou — dedução imediata sem precisar abrir o histórico!',
      '• VOTAÇÃO DE EQUIPE: Maioria aprova (Aprovar > Rejeitar). Empate sempre REJEITA e passa o Líder no sentido horário.',
      '• MISSÃO 4 (7 A 10 JOGADORES): Exige 2 cartas de SABOTAGEM para falhar! Todas as outras missões falham com apenas 1 sabotagem.',
      '• PAUSA PARA ALMOÇO / DESCANSO: Aperte (-) a qualquer momento para pausar o cronômetro e salvar a partida automaticamente — depois continue da tela inicial!',
    ];
    lines.forEach((line, idx) => {
      drawRoundedRect(ctx, bodyX, bodyY + idx * 92, safe.width - 64, 78, 12, '#121A2A', '#243247', 1.5);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, font(16, '600'));
      drawWrappedText(ctx, line, bodyX + 20, bodyY + idx * 92 + 28, safe.width - 104, 24);
    });
  } else if (ui.rulesTab === 1) {
    const roleList = gameState.config.mode === MODES.COMPLETE
      ? [ROLES.COMMANDER, ROLES.BODYGUARD, ROLES.ASSASSIN, ROLES.FALSE_COMMANDER, ROLES.DEEP_COVER, ROLES.BLIND_SPY]
      : [ROLES.RESISTANCE, ROLES.SPY];
    roleList.forEach((rId, idx) => {
      const meta = ROLE_META[rId];
      const ry = bodyY + idx * 78;
      drawRoundedRect(ctx, bodyX, ry, safe.width - 64, 68, 12, '#121A2A', meta.color, 1.5);
      sprites.draw(ctx, meta.spriteKey, bodyX + 12, ry + 12, 44);
      ctx.fillStyle = meta.color;
      setFont(ctx, displayFont(17, '900'));
      ctx.fillText(meta.name.toUpperCase(), bodyX + 70, ry + 23);
      ctx.fillStyle = THEME.COLORS.textSecondary;
      setFont(ctx, font(14, '600'));
      ctx.fillText(meta.summary, bodyX + 70, ry + 48);
    });
  } else if (ui.rulesTab === 2) {
    const controls = [
      ['D-Pad / Analógico Esq. (Setas / WASD)', 'Navegar entre cards, opções e cartas (100% discreto)'],
      ['Botão (A) (Enter / Espaço)', 'Confirmar / Selecionar / Segurar para revelar papel'],
      ['Botão (B) (Esc / Backspace)', 'Voltar / Cancelar / Rejeitar voto (Multi-Controle)'],
      ['Botão (X) (tecla X)', 'Pausar Timer na partida / Alternar Bot CPU no Setup'],
      ['Botão (Y) (Y / H / Tab)', 'Histórico de Rodadas / Renomear Primo no Setup'],
      ['Botões (L / R) ou (SL / SR) (Q / E)', 'Trocar abas / Mudar páginas / Zerar Timer (R)'],
      ['Botão (+) (Shift / F)', 'Botão Seguro: Confirmar Equipe / Votos / Avançar Fase'],
      ['Botão (-) ou Clique no Stick (M / P)', 'Pausar & Salvar / Regras / Config / Atualizações'],
    ];
    controls.forEach(([k, v], idx) => {
      const ry = bodyY + idx * 56;
      drawRoundedRect(ctx, bodyX, ry, safe.width - 64, 48, 10, '#121A2A', '#243247', 1);
      ctx.fillStyle = THEME.COLORS.focus;
      setFont(ctx, displayFont(15, '800'));
      ctx.fillText(k, bodyX + 18, ry + 25);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, font(15, '600'));
      ctx.fillText(v, bodyX + 430, ry + 25);
    });
  } else if (ui.rulesTab === 3) {
    const cfg = gameState.config;
    const volPct = Math.round((sfx?.volume ?? 0.8) * 100);
    const controlText = cfg.controlMode === CONTROL_MODES.MULTI_CONTROLLER
      ? `MULTI-CONTROLE (${ui.connectedGamepads || 0}/8 CONECTADOS)`
      : cfg.controlMode === CONTROL_MODES.PAIRS_CONTROLLER
        ? `DUPLAS (${ui.connectedGamepads || 0}/4 CONECTADOS)`
        : '1 CONTROLE (PASS-AND-PLAY)';

    // Paused & auto-saved banner when mid-match
    if (ui.isMatchPaused) {
      drawRoundedRect(ctx, bodyX + 80, bodyY - 2, safe.width - 224, 34, 8, '#14532D', THEME.COLORS.approve, 1.5);
      ctx.fillStyle = '#DCFCE7';
      setFont(ctx, displayFont(14, '900'));
      ctx.textAlign = 'center';
      ctx.fillText('JOGO PAUSADO • PARTIDA SALVA AUTOMATICAMENTE (PODE ATÉ SAIR PARA ALMOÇAR!)', THEME.WIDTH / 2, bodyY + 15);
    }

    const actions = [
      { id: 'resume', label: '► RETOMAR PARTIDA' },
      { id: 'volume', label: `[ÁUDIO] VOLUME: ${sfx?.muted ? 'MUDO (0%)' : `${volPct}%`}  (A) ALTERNAR` },
      { id: 'rumble', label: `[VIBRAÇÃO] RUMBLE: ${sfx?.rumbleEnabled ? 'LIGADO' : 'DESLIGADO'}` },
      { id: 'graphics', label: `[GRÁFICOS] QUALIDADE: ${cfg.graphicsQuality === 'HIGH' ? 'ALTO (BRILHO)' : 'DESEMPENHO (LEVE)'}` },
      { id: 'controls', label: `[CONTROLES] MODO: ${controlText}` },
      { id: 'setup', label: '[MESA] VOLTAR PARA A CONFIGURAÇÃO' },
      { id: 'title', label: '[INÍCIO] SALVAR E IR PARA TELA INICIAL' },
    ];
    actions.forEach((act, idx) => {
      const ry = bodyY + 42 + idx * 61;
      const focused = ui.pauseFocus === idx;
      drawRoundedRect(ctx, bodyX + 100, ry, safe.width - 264, 52, 11, focused ? '#192842' : '#121A2A', focused ? THEME.COLORS.focus : '#334155', focused ? 3 : 1.5);
      ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
      setFont(ctx, displayFont(17, '800'));
      ctx.textAlign = 'center';
      ctx.fillText(act.label, THEME.WIDTH / 2, ry + 27);
      hitBoxes.push({ x: bodyX + 100, y: ry, w: safe.width - 264, h: 52, onTap: () => ui.onPauseActionTap(idx) });
    });
  } else {
    // Tab 4: ATUALIZAÇÕES (PC -> NINTENDO SWITCH OVER WI-FI)
    const upd = ui.updater;
    const cfg = gameState.config;
    const panelW = safe.width - 64;

    drawRoundedRect(ctx, bodyX, bodyY + 4, panelW, 92, 14, '#101C2E', THEME.COLORS.commander, 2);
    ctx.fillStyle = THEME.COLORS.commander;
    setFont(ctx, displayFont(20, '900'));
    ctx.textAlign = 'left';
    ctx.fillText(`ATUALIZAÇÕES  •  VERSÃO ATUAL: v${ui.appVersion || '1.0.0'}`, bodyX + 22, bodyY + 34);
    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(14, '600'));
    ctx.fillText('Um toque e o Switch baixa a versão nova direto do GitHub pelo Wi-Fi. Sem PC ligado!', bodyX + 22, bodyY + 66);

    const rows = [
      {
        label: upd.busy ? 'PROCURANDO NO GITHUB...' : 'VERIFICAR ATUALIZAÇÃO NO GITHUB',
        value: upd.checked ? (upd.hasUpdate ? `NOVA v${upd.remoteVersion}!` : 'JÁ ESTÁ ATUALIZADO') : 'VERIFICAR AGORA',
        hint: 'Precisa só do Wi-Fi do Switch conectado à internet',
        accent: THEME.COLORS.resistance,
      },
      {
        label: 'BAIXAR E INSTALAR NOVA VERSÃO',
        value: upd.hasUpdate ? `INSTALAR v${upd.remoteVersion}` : 'AGUARDANDO VERIFICAÇÃO',
        hint: 'Confere o arquivo, guarda backup da versão atual e só então troca',
        accent: upd.hasUpdate ? THEME.COLORS.approve : '#475569',
      },
      {
        label: 'PLANO B: ATUALIZAR PELO COMPUTADOR (IP)',
        value: cfg.updateServerUrl || '192.168.1.10:8787',
        hint: 'Só se o GitHub falhar: (A) edita o IP do PC com o servidor ligado',
        accent: THEME.COLORS.focus,
      },
    ];

    rows.forEach((row, idx) => {
      const ry = bodyY + 116 + idx * 82;
      const focused = ui.updateFocus === idx;
      drawRoundedRect(ctx, bodyX, ry, panelW, 70, 12, focused ? '#192842' : '#121A2A', focused ? THEME.COLORS.focus : row.accent, focused ? 3 : 1.5);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, displayFont(17, '800'));
      ctx.textAlign = 'left';
      ctx.fillText(row.label, bodyX + 20, ry + 24);
      ctx.fillStyle = THEME.COLORS.textSecondary;
      setFont(ctx, font(13, '600'));
      ctx.fillText(row.hint, bodyX + 20, ry + 48);

      drawRoundedRect(ctx, bodyX + panelW - 300, ry + 15, 282, 40, 8, 'rgba(14,165,233,0.16)', row.accent, 1.5);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, displayFont(15, '800'));
      ctx.textAlign = 'center';
      ctx.fillText(row.value, bodyX + panelW - 159, ry + 36);

      hitBoxes.push({ x: bodyX, y: ry, w: panelW, h: 70, onTap: () => ui.onUpdateRowTap(idx) });
    });

    // Status box
    const statusColor = upd.error ? THEME.COLORS.spy : upd.installed ? THEME.COLORS.approve : THEME.COLORS.commander;
    drawRoundedRect(ctx, bodyX, bodyY + 372, panelW, 92, 12, '#070B14', statusColor, 2);
    ctx.fillStyle = statusColor;
    setFont(ctx, displayFont(15, '900'));
    ctx.textAlign = 'left';
    ctx.fillText('STATUS DA ATUALIZAÇÃO:', bodyX + 20, bodyY + 398);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(15, '600'));
    drawWrappedText(ctx, upd.message || 'Pronto. Aperte (A) em "Verificar Atualização no GitHub".', bodyX + 20, bodyY + 428, panelW - 40, 22);
  }

  drawControlBar(ctx, [
    { button: 'L/R', label: 'Trocar Aba' },
    ...(ui.rulesTab >= 3 ? [{ button: 'A', label: 'Selecionar / Executar' }] : []),
    { button: 'B / -', label: 'Fechar' },
  ]);
  ctx.restore();
}

function drawWrappedText(ctx, text, x, y, maxWidth, lineHeight) {
  const words = text.split(' ');
  let line = '';
  let cy = y;
  for (const w of words) {
    const test = line ? `${line} ${w}` : w;
    if (((ctx.measureText(test) || {}).width || test.length * 8) > maxWidth && line) {
      ctx.fillText(line, x, cy);
      line = w;
      cy += lineHeight;
    } else {
      line = test;
    }
  }
  if (line) ctx.fillText(line, x, cy);
}


// === src/platform/diagnostics.js ===
// Diagnóstico automático (v1.1.1, reforçado na v1.1.2): log de heartbeat
// no cartão SD para descobrir por que o jogo congela/fecha no Switch real.
// Lógica pura e testável; quem escreve no SD é o switch-entry. Nunca pode
// travar o jogo: toda escrita é best-effort e limitada.
//
// v1.1.2: o log real da v1.1.1 provou vazamento nativo na tela TITLE —
// nativeHeapUsed 106 -> 853 -> 1613 -> 2317 -> 3014 MiB em 4s (~700 MiB/s,
// ~70 MiB por frame desenhado a 10 fps), até "Out of memory". Por isso o
// heartbeat agora é a cada 250ms nos primeiros 10s, com memória completa,
// delta por segundo, tempo de frame, GC, emergência e contadores de ops.

// v1.1.7: log (e erros) dentro da pasta única do jogo, 1 arquivo só.
const DIAG_LOG_PATH = 'sdmc:/switch/the-resistance/diagnostico.log';
const DIAG_HEARTBEAT_FAST_MS = 250; // primeiros 10s
const DIAG_HEARTBEAT_FAST_UNTIL_MS = 10000;
const DIAG_HEARTBEAT_MID_MS = 1000; // até 60s
const DIAG_HEARTBEAT_MID_UNTIL_MS = 60000;
const DIAG_HEARTBEAT_SLOW_MS = 10000; // depois a cada 10s
const DIAG_HEARTBEAT_MAX_MS = 600000; // até 10 minutos
// Compatibilidade com a API antiga (segundos).
const DIAG_HEARTBEAT_FAST_SECONDS = 60;
const DIAG_HEARTBEAT_SLOW_INTERVAL = 10;
const DIAG_HEARTBEAT_MAX_SECONDS = 600;

const DIAG_MIB = 1048576;

const ACTION_LABELS = Object.freeze({
  UP: 'Cima',
  DOWN: 'Baixo',
  LEFT: 'Esquerda',
  RIGHT: 'Direita',
  CONFIRM: 'A',
  BACK: 'B',
  ACTION_X: 'X',
  HISTORY: 'Y',
  PREV_TAB: 'L',
  NEXT_TAB: 'R',
  ADVANCE: '+',
  RULES_PAUSE: '-',
});

function diagActionLabel(action) {
  if (!action) return 'nenhum';
  return ACTION_LABELS[action] || String(action);
}

// Decide se um heartbeat deve ser gravado neste instante (ms desde a abertura).
function diagHeartbeatDueMs(elapsedMs, lastLoggedMs) {
  const ms = Math.floor(elapsedMs);
  if (!Number.isFinite(ms) || ms < 0 || ms > DIAG_HEARTBEAT_MAX_MS) return false;
  if (lastLoggedMs === undefined || lastLoggedMs === null || lastLoggedMs < 0) return true;
  const interval = ms <= DIAG_HEARTBEAT_FAST_UNTIL_MS
    ? DIAG_HEARTBEAT_FAST_MS
    : ms <= DIAG_HEARTBEAT_MID_UNTIL_MS
      ? DIAG_HEARTBEAT_MID_MS
      : DIAG_HEARTBEAT_SLOW_MS;
  return ms - lastLoggedMs >= interval;
}

// API antiga em segundos (mantida para compatibilidade).
function diagHeartbeatDue(elapsedSeconds, lastLoggedSecond) {
  return diagHeartbeatDueMs(
    Math.floor(elapsedSeconds) * 1000,
    lastLoggedSecond < 0 ? -1 : Math.floor(lastLoggedSecond) * 1000,
  );
}

// Todas as chaves numéricas de Switch.memoryUsage(), em MiB.
function formatMemoryUsage(usage) {
  if (!usage || typeof usage !== 'object') return null;
  const parts = [];
  for (const key of Object.keys(usage)) {
    const value = usage[key];
    if (typeof value === 'number' && Number.isFinite(value)) {
      parts.push(`${key}=${Math.round(value / DIAG_MIB)}MiB`);
    }
  }
  return parts.length > 0 ? parts.join(',') : null;
}

function formatDiagHeader({
  version, docked, nroPath, screenWidth, screenHeight, system = {},
} = {}) {
  const sys = system || {};
  const mib = (v) => (typeof v === 'number' && Number.isFinite(v) ? `${Math.round(v)}MiB` : 'desconhecido');
  return [
    '[the-resistance] diagnostico automatico (log + erros neste arquivo unico)',
    `versao=${version || '?'} modo=${docked ? 'dock/TV' : 'portatil'} tela=${screenWidth || '?'}x${screenHeight || '?'}`,
    `nro=${nroPath || 'desconhecido'} pasta=sdmc:/switch/the-resistance/`,
    // v1.1.7: sistema coletado na abertura (o que a API do motor expõe;
    // o resto fica 'desconhecido' em vez de inventado).
    `sistema: modo=${docked ? 'dock/TV' : 'portatil'} tela=${screenWidth || '?'}x${screenHeight || '?'} `
      + `regime=${sys.regime || 'desconhecido'} ramTotal=${mib(sys.ramTotalMiB)} ramLivre=${mib(sys.ramLivreMiB)} `
      + `motor=${sys.motor || 'desconhecido'} controles=${sys.controles ?? 'desconhecido'} `
      + `sdLivre=${sys.sdLivre || 'desconhecido'}`,
    `renderer=${sys.renderer || 'gpu'} gpu_cache=${sys.gpuCache || '32MiB'} jit=${sys.jit || 'off'} `
      + `heap_limit=${sys.heapLimit || '128MiB'} gc=exposto cache base+foco resolucao-cheia sob demanda (v1.1.8: foco e moldura, nao bitmap novo)`,
    'colunas: t=tempo aberto | tela | frames | fps | frameMs=media/max | botao | controles | erros | memoria completa | deltaMem | gc | emergencia | sprites | cache | ops acumuladas; notas desenho#N mostram delta de memoria por desenho e por camada (fundo/tela/overlay/diag)',
  ].join('\n');
}

function formatDiagSeconds(elapsedMs, elapsedSeconds) {
  if (typeof elapsedMs === 'number' && Number.isFinite(elapsedMs)) {
    return `${(Math.max(0, elapsedMs) / 1000).toFixed(2)}s`;
  }
  return `${Math.max(0, Math.floor(elapsedSeconds || 0))}s`;
}

function formatDiagLine(info = {}) {
  const {
    elapsedMs, elapsedSeconds, phase, overlay, frames, fps, frameMsAvg, frameMsMax,
    lastButton, gamepads, errors, memory, memoryDeltaMiBPerSec,
    gcCount, gcAvailable, gcFreedMiB, gcMsAvg, gcMsMax, emergency, spritesLoaded, cache, ops,
  } = info;
  const screen = overlay ? `${phase || '?'}+${overlay}` : (phase || '?');
  let line = `t=${formatDiagSeconds(elapsedMs, elapsedSeconds)} tela=${screen} frames=${frames || 0}`;
  if (typeof fps === 'number') line += ` fps=${fps.toFixed(1)}`;
  if (typeof frameMsAvg === 'number') {
    line += ` frameMs=${Math.round(frameMsAvg)}/${Math.round(frameMsMax || frameMsAvg)}`;
  }
  line += ` botao=${diagActionLabel(lastButton)} controles=${gamepads || 0} erros=${errors || 0}`;
  if (memory) line += ` memoria=${memory}`;
  if (typeof memoryDeltaMiBPerSec === 'number') {
    const delta = Math.round(memoryDeltaMiBPerSec);
    line += ` deltaMem=${delta >= 0 ? '+' : ''}${delta}MiB/s`;
  }
  if (typeof gcCount === 'number') line += ` gc=${gcCount}(${gcAvailable ? 'sim' : 'nao'})`;
  if (typeof gcFreedMiB === 'number') line += ` gcLiberou=${Math.round(gcFreedMiB)}MiB`;
  if (typeof gcMsAvg === 'number') line += ` gcMs=${Math.round(gcMsAvg)}/${Math.round(gcMsMax || gcMsAvg)}`;
  if (emergency !== undefined) line += ` emergencia=${emergency ? 'SIM' : 'nao'}`;
  if (typeof spritesLoaded === 'number') line += ` sprites=${spritesLoaded}`;
  if (cache) line += ` cache=${cache}`;
  if (ops) line += ` ops=${ops}`;
  return line;
}

// ---------------------------------------------------------------------------
// MemoryGuard: vigia o heap nativo e decide GC forçado + modo de emergência.
// Contexto (log real v1.1.1): superfícies/objetos nativos do canvas só são
// liberados quando o GC do V8 roda, e ele quase não roda sozinho — o heap
// nativo cresceu ~700 MiB/s até OOM em ~5s. Defesa: GC periódico quando
// cresce, e emergência (desenho mínimo) se passar do teto ou crescer rápido
// demais. Melhor degradar do que fechar.
// ---------------------------------------------------------------------------
const MEMORY_GUARD_CEILING_BYTES = 512 * DIAG_MIB; // v1.1.3: agir cedo
const MEMORY_GUARD_GROWTH_BYTES_PER_SEC = 150 * DIAG_MIB;
const MEMORY_GUARD_GC_GROWTH_BYTES = 24 * DIAG_MIB;
const MEMORY_GUARD_GC_INTERVAL_MS = 500;

class MemoryGuard {
  constructor({
    ceilingBytes = MEMORY_GUARD_CEILING_BYTES,
    growthBytesPerSec = MEMORY_GUARD_GROWTH_BYTES_PER_SEC,
    gcGrowthBytes = MEMORY_GUARD_GC_GROWTH_BYTES,
    gcIntervalMs = MEMORY_GUARD_GC_INTERVAL_MS,
  } = {}) {
    this._ceilingBytes = ceilingBytes;
    this._growthBytesPerSec = growthBytesPerSec;
    this._gcGrowthBytes = gcGrowthBytes;
    this._gcIntervalMs = gcIntervalMs;
    this._emergency = false;
    this._lastSampleMs = null;
    this._lastNativeBytes = null;
    this._lastGcMs = 0;
    this._nativeAtLastGc = null;
    this._growthMiBPerSec = 0;
    this.lastGcFreedMiB = null;
  }

  get emergency() {
    return this._emergency;
  }

  // Amostra o heap nativo. Retorna { emergency, shouldGc, growthMiBPerSec }.
  sample(nowMs, nativeBytes) {
    if (typeof nativeBytes !== 'number' || !Number.isFinite(nativeBytes)) {
      return { emergency: this._emergency, shouldGc: false, growthMiBPerSec: this._growthMiBPerSec };
    }
    if (this._lastSampleMs !== null && nowMs > this._lastSampleMs) {
      const dtSec = (nowMs - this._lastSampleMs) / 1000;
      this._growthMiBPerSec = (nativeBytes - this._lastNativeBytes) / DIAG_MIB / dtSec;
    }
    if (this._nativeAtLastGc === null) this._nativeAtLastGc = nativeBytes;
    this._lastSampleMs = nowMs;
    this._lastNativeBytes = nativeBytes;

    if (!this._emergency) {
      const overCeiling = nativeBytes >= this._ceilingBytes;
      const growingTooFast = this._growthMiBPerSec * DIAG_MIB >= this._growthBytesPerSec
        && nativeBytes >= 256 * DIAG_MIB;
      if (overCeiling || growingTooFast) this._emergency = true;
    }

    const grewSinceGc = nativeBytes - this._nativeAtLastGc;
    const shouldGc = grewSinceGc >= this._gcGrowthBytes
      || (nowMs - this._lastGcMs >= this._gcIntervalMs && grewSinceGc >= 8 * DIAG_MIB)
      || (this._emergency && grewSinceGc >= 12 * DIAG_MIB);
    return { emergency: this._emergency, shouldGc, growthMiBPerSec: this._growthMiBPerSec };
  }

  // v1.1.3: baseline = memória DEPOIS da coleta. Antes era o pico de
  // antes do GC, então cada ciclo exigia crescer acima do pico anterior
  // (catraca) e o heap subia até estourar mesmo com GC rodando.
  markGc(nowMs, beforeBytes, afterBytes) {
    this._lastGcMs = nowMs;
    const after = (typeof afterBytes === 'number' && Number.isFinite(afterBytes))
      ? afterBytes
      : beforeBytes;
    if (typeof after === 'number' && Number.isFinite(after)) {
      this._nativeAtLastGc = after;
    }
    if (typeof beforeBytes === 'number' && typeof afterBytes === 'number'
      && Number.isFinite(beforeBytes) && Number.isFinite(afterBytes)) {
      this.lastGcFreedMiB = Math.round((beforeBytes - afterBytes) / DIAG_MIB);
    }
  }
}

// Acumula linhas em memória e grava o arquivo inteiro a cada heartbeat
// (poucos KB). Log novo a cada abertura: a primeira escrita sobrescreve.
class DiagnosticLog {
  constructor({ write, header } = {}) {
    this._write = typeof write === 'function' ? write : null;
    this._lines = header ? [header] : [];
    this._lastLoggedMs = -1;
    this._notes = 0;
    this._disabled = !this._write;
  }

  get lines() {
    return this._lines.slice();
  }

  _flush() {
    this._write(`${this._lines.join('\n')}\n`);
  }

  // Passo de boot com timestamp (antes/depois de cada init).
  boot(elapsedMs, step, memory) {
    if (this._disabled) return false;
    try {
      let line = `boot t=${Math.max(0, Math.round(elapsedMs || 0))}ms ${String(step).slice(0, 120)}`;
      if (memory) line += ` memoria=${memory}`;
      this._lines.push(line);
      this._flush();
      return true;
    } catch {
      this._disabled = true;
      return false;
    }
  }

  // Heartbeat em ms. Retorna true se gravou neste tick. Nunca lança.
  tickMs(elapsedMs, info = {}) {
    if (this._disabled) return false;
    if (!diagHeartbeatDueMs(elapsedMs, this._lastLoggedMs)) return false;
    this._lastLoggedMs = Math.floor(elapsedMs);
    try {
      this._lines.push(formatDiagLine({ elapsedMs, ...info }));
      this._flush();
      return true;
    } catch {
      // SD indisponível/cheio: desliga o log para não insistir.
      this._disabled = true;
      return false;
    }
  }

  // API antiga em segundos.
  tick(elapsedSeconds, info = {}) {
    return this.tickMs(Math.floor(elapsedSeconds) * 1000, info);
  }

  // Registra um erro/evento fora do ritmo do heartbeat (com stack, limitado).
  note(text) {
    if (this._disabled || this._notes >= 90) return false; // v1.1.4: notas por desenho/camada
    this._notes++;
    try {
      const body = String(text).slice(0, 900);
      this._lines.push(`nota: ${body}`);
      this._flush();
      return true;
    } catch {
      this._disabled = true;
      return false;
    }
  }
}


// === src/platform/cache-store.js ===
// Pasta única do jogo no cartão SD (v1.1.7, pedido do dono: "tudo
// dentro dessa parte de resistência", 1-2 arquivos no máximo fora do
// cache, para ele mandar a pasta completa). Layout:
//   sdmc:/switch/the-resistance-switch.nro   (o jogo, único solto)
//   sdmc:/switch/the-resistance/diagnostico.log  (log + erros, 1 só)
//   sdmc:/switch/the-resistance/save.json
//   sdmc:/switch/the-resistance/backup.nro   (versão anterior)
//   sdmc:/switch/the-resistance/cache/v<versão>/manifest.json
// A pasta de cache é por versão: atualizou o jogo ou trocou o tema, a
// versão muda e o cache antigo é invalidado (manifest novo, sem
// reaproveitar nada velho). O conteúdo é pequeno (manifest de poucos
// KB); as telas guardadas vivem na RAM em bitmaps de resolução cheia.
// Tudo best-effort: se o SD falhar, o jogo abre do mesmo jeito.

const GAME_DIR = 'sdmc:/switch/the-resistance';
const SAVE_PATH = `${GAME_DIR}/save.json`;
const CACHE_BASE_DIR = `${GAME_DIR}/cache`;
const CACHE_FORMAT = 1;

// Cria a pasta do jogo + cache da versão, nível a nível (pasta já
// existente não é erro). Chamado ANTES do log nascer, para o log já
// gravar dentro da pasta. fs injetável para testar sem SD.
function ensureGameDirs(fs, { version } = {}) {
  const dirs = [GAME_DIR, CACHE_BASE_DIR, cacheDirForVersion(version)];
  try {
    if (fs && typeof fs.mkdirSync === 'function') {
      for (const dir of dirs) {
        try { fs.mkdirSync(dir); } catch { /* já existe */ }
      }
    }
  } catch { /* SD somente-leitura: segue sem pasta */ }
  return dirs;
}

function cacheDirForVersion(version) {
  const safe = String(version || '0.0.0').replace(/[^0-9A-Za-z.-]/g, '_');
  return `${CACHE_BASE_DIR}/v${safe}`;
}

function buildCacheManifest({ version, theme = 'padrao', prewarmed = [], scale = 1 } = {}) {
  return {
    format: CACHE_FORMAT,
    version: String(version || ''),
    theme: String(theme || 'padrao'),
    scale,
    prewarmed: Array.isArray(prewarmed) ? prewarmed.slice(0, 32) : [],
  };
}

// Manifest válido só se for exatamente desta versão/tema/formato.
// Qualquer divergência = cache invalidado (atualização ou tema novo).
function isCacheManifestValid(manifest, { version, theme = 'padrao' } = {}) {
  return !!manifest
    && manifest.format === CACHE_FORMAT
    && manifest.version === String(version || '')
    && manifest.theme === String(theme || 'padrao');
}

// Garante a pasta do cache e o manifest desta versão. fs injetável
// ({mkdirSync?, writeFileSync, readFileSync?}) para testar sem SD.
// Retorna {dir, reused} — reused=true se já existia manifest válido
// (segunda abertura: loading pode pular a preparação pesada).
function ensureVersionedCache(fs, { version, theme = 'padrao', prewarmed = [], scale = 1 } = {}) {
  const dir = cacheDirForVersion(version);
  const manifestPath = `${dir}/manifest.json`;
  let reused = false;
  try {
    if (fs && typeof fs.readFileSync === 'function') {
      const raw = fs.readFileSync(manifestPath);
      if (raw) {
        const text = typeof raw === 'string' ? raw : new TextDecoder().decode(raw);
        reused = isCacheManifestValid(JSON.parse(text), { version, theme });
      }
    }
  } catch {
    reused = false;
  }
  try {
    ensureGameDirs(fs, { version });
    if (fs && typeof fs.writeFileSync === 'function') {
      fs.writeFileSync(
        manifestPath,
        JSON.stringify(buildCacheManifest({ version, theme, prewarmed, scale })),
      );
    }
  } catch {
    // SD somente-leitura/cheio: cache é otimização, nunca trava o boot.
  }
  return { dir, manifestPath, reused };
}


// === src/platform/updater.js ===


const APP_VERSION = '1.1.8';
const DEFAULT_NRO_INSTALL_PATH = 'sdmc:/switch/the-resistance-switch.nro';

// Atualização direta pelo GitHub (botão dentro do jogo, sem PC ligado).
// O repositório do código é PRIVADO: o Switch não baixa dele sem credencial
// e token embutido no .nro é proibido (qualquer pessoa extrai do arquivo).
// Por isso o manifesto aponta para um repositório PÚBLICO só de downloads
// (sem código-fonte e sem nomes da família), que o dono precisa criar uma
// única vez. Enquanto ele não existir, o jogo mostra o erro e o Plano B
// (servidor no PC) continua funcionando.
const GITHUB_MANIFEST_URL =
  'https://raw.githubusercontent.com/tennuca-star/the-resistance-switch-downloads/main/manifest.json';

const ALLOWED_DOWNLOAD_HOSTS = new Set([
  'github.com',
  'raw.githubusercontent.com',
  'objects.githubusercontent.com',
  'release-assets.githubusercontent.com',
]);

function normalizeUpdateServerUrl(raw) {
  const cleaned = String(raw || '').trim().replace(/\/+$/, '');
  if (!cleaned) return null;
  if (/^https?:\/\//i.test(cleaned)) {
    // Sem porta explícita, assume a porta do servidor do PC.
    return /:\d+(\/|$)/.test(cleaned.replace(/^https?:\/\//i, ''))
      ? cleaned
      : `${cleaned}:8787`;
  }
  if (/:\d+$/.test(cleaned)) {
    return `http://${cleaned}`;
  }
  return `http://${cleaned}:8787`;
}

function compareSemver(a, b) {
  const pa = String(a || '0.0.0').replace(/^v/i, '').split('.').map((n) => parseInt(n, 10) || 0);
  const pb = String(b || '0.0.0').replace(/^v/i, '').split('.').map((n) => parseInt(n, 10) || 0);
  for (let i = 0; i < 3; i++) {
    const da = pa[i] || 0;
    const db = pb[i] || 0;
    if (da > db) return 1;
    if (da < db) return -1;
  }
  return 0;
}

// Progresso do download (v1.1.4): redesenhar a tela acumula memoria
// nativa no Switch, entao o progresso so e reportado a cada 500ms ou
// +5% (100% sempre). Quem chama decide a mensagem; aqui so o ritmo.
function shouldReportProgress(last, nowMs, pct) {
  if (!last) return true;
  if (typeof pct === 'number' && pct >= 100) return true;
  if (typeof pct === 'number' && typeof last.pct === 'number' && pct - last.pct >= 5) return true;
  return nowMs - last.atMs >= 500;
}

function isValidNroBuffer(arrayBuffer) {
  if (!arrayBuffer || arrayBuffer.byteLength < 32) return false;
  const view = new Uint8Array(arrayBuffer);
  // Nintendo Switch NRO format has ASCII "NRO0" magic at offset 0x10 (16).
  return view[16] === 0x4e && view[17] === 0x52 && view[18] === 0x4f && view[19] === 0x30;
}

// SHA-256 puro em JS: o nx.js pode não expor crypto.subtle em todo modo,
// e a conferência de integridade não pode depender disso.
const SHA256_K = [
  0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
  0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
  0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
  0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
  0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
  0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
  0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
  0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
];

function sha256Hex(bytes) {
  const data = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
  const bitLenHi = Math.floor(data.length / 0x20000000);
  const bitLenLo = (data.length << 3) >>> 0;
  const paddedLen = (((data.length + 9 + 63) >> 6) << 6);
  const msg = new Uint8Array(paddedLen);
  msg.set(data);
  msg[data.length] = 0x80;
  const view = new DataView(msg.buffer);
  view.setUint32(paddedLen - 4, bitLenLo);
  view.setUint32(paddedLen - 8, bitLenHi);

  let h0 = 0x6a09e667, h1 = 0xbb67ae85, h2 = 0x3c6ef372, h3 = 0xa54ff53a;
  let h4 = 0x510e527f, h5 = 0x9b05688c, h6 = 0x1f83d9ab, h7 = 0x5be0cd19;
  const w = new Uint32Array(64);
  const rotr = (x, n) => (x >>> n) | (x << (32 - n));

  for (let chunk = 0; chunk < paddedLen; chunk += 64) {
    for (let i = 0; i < 16; i++) w[i] = view.getUint32(chunk + i * 4);
    for (let i = 16; i < 64; i++) {
      const s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >>> 3);
      const s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >>> 10);
      w[i] = (w[i - 16] + s0 + w[i - 7] + s1) >>> 0;
    }
    let a = h0, b = h1, c = h2, d = h3, e = h4, f = h5, g = h6, h = h7;
    for (let i = 0; i < 64; i++) {
      const s1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
      const ch = (e & f) ^ (~e & g);
      const t1 = (h + s1 + ch + SHA256_K[i] + w[i]) >>> 0;
      const s0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
      const maj = (a & b) ^ (a & c) ^ (b & c);
      const t2 = (s0 + maj) >>> 0;
      h = g; g = f; f = e; e = (d + t1) >>> 0;
      d = c; c = b; b = a; a = (t1 + t2) >>> 0;
    }
    h0 = (h0 + a) >>> 0; h1 = (h1 + b) >>> 0; h2 = (h2 + c) >>> 0; h3 = (h3 + d) >>> 0;
    h4 = (h4 + e) >>> 0; h5 = (h5 + f) >>> 0; h6 = (h6 + g) >>> 0; h7 = (h7 + h) >>> 0;
  }
  return [h0, h1, h2, h3, h4, h5, h6, h7]
    .map((x) => x.toString(16).padStart(8, '0'))
    .join('');
}

async function fetchWithTimeout(fetchImpl, url, timeoutMs) {
  const opts = { cache: 'no-store' };
  let timer = null;
  let timedOut = false;
  if (typeof AbortController !== 'undefined' && timeoutMs > 0) {
    const controller = new AbortController();
    opts.signal = controller.signal;
    timer = setTimeout(() => {
      timedOut = true;
      try { controller.abort(); } catch { /* ignore */ }
    }, timeoutMs);
  }
  try {
    return await fetchImpl(url, opts);
  } catch (err) {
    // Timeout legível (v1.1.7): o dono via só "sem conexão" sem saber
    // se era Wi-Fi, DNS ou demora. O detalhe vai para tela e log.
    if (timedOut || (err && err.name === 'AbortError')) {
      throw new Error(`demorou demais (timeout de ${Math.round(timeoutMs / 1000)}s)`);
    }
    throw err;
  } finally {
    if (timer) clearTimeout(timer);
  }
}

// Cache-bust (v1.1.7): o raw do GitHub pode servir manifest velho em
// cache por minutos; o ?t= força leitura nova a cada tentativa.
function cacheBustUrl(url, nowMs = Date.now()) {
  return `${url}${String(url).includes('?') ? '&' : '?'}t=${nowMs}`;
}

function updaterSleep(ms) {
  return ms > 0 ? new Promise((resolve) => setTimeout(resolve, ms)) : Promise.resolve();
}

// Busca com retry (v1.1.7): 3 tentativas com espera crescente. O erro
// de conexão da v1.1.5 (manifest público estava certo) não pode ser
// definitivo na primeira falha de Wi-Fi/DNS. onEvent detalha no log.
async function fetchWithRetry({
  fetchImpl, url, timeoutMs, attempts = 3, retryDelayMs = 1500,
  cacheBust = false, onEvent = null, label = 'busca',
}) {
  const total = Math.max(1, attempts | 0);
  let lastError = null;
  let lastStatus = null;
  for (let attempt = 1; attempt <= total; attempt++) {
    const attemptUrl = cacheBust ? cacheBustUrl(url) : url;
    try {
      if (onEvent) onEvent(label, `tentativa ${attempt}/${total} GET ${attemptUrl}`);
      const res = await fetchWithTimeout(fetchImpl, attemptUrl, timeoutMs);
      if (res && res.ok) {
        if (onEvent) onEvent(label, `tentativa ${attempt}/${total} ok (HTTP ${res.status})`);
        return { res, attempts: attempt, url: attemptUrl };
      }
      lastStatus = res ? res.status : null;
      lastError = new Error(`HTTP ${lastStatus ?? '?'}`);
      if (onEvent) onEvent(label, `tentativa ${attempt}/${total} falhou: HTTP ${lastStatus ?? '?'}`);
      // 4xx não melhora com retry (404 = manifest/asset não existe).
      if (lastStatus >= 400 && lastStatus < 500) break;
    } catch (err) {
      lastError = err;
      if (onEvent) onEvent(label, `tentativa ${attempt}/${total} falhou: ${err?.message || err}`);
    }
    if (attempt < total) await updaterSleep(retryDelayMs * attempt);
  }
  const failure = lastError || new Error('falha de rede');
  failure.attempts = total;
  failure.status = lastStatus;
  failure.url = url;
  throw failure;
}

function validateManifest(manifest, { allowRelativePath }) {
  if (!manifest || typeof manifest !== 'object' || !manifest.version) {
    return 'Manifesto de atualização inválido.';
  }
  const size = Number(manifest.sizeBytes || 0);
  if (!Number.isFinite(size) || size < 0) return 'Manifesto com tamanho inválido.';
  if (manifest.sha256 && !/^[0-9a-f]{64}$/i.test(String(manifest.sha256))) {
    return 'Manifesto com SHA-256 inválido.';
  }
  const url = manifest.url || manifest.nroUrl || '';
  if (url) {
    let parsed;
    try {
      parsed = new URL(url);
    } catch {
      return 'Manifesto com endereço de download inválido.';
    }
    if (parsed.protocol !== 'https:' || !ALLOWED_DOWNLOAD_HOSTS.has(parsed.hostname)) {
      return 'Download recusado: endereço fora da lista permitida (GitHub).';
    }
  } else if (!allowRelativePath) {
    return 'Manifesto sem endereço de download.';
  }
  return null;
}

async function checkForUpdate({
  serverUrl = null,
  manifestUrl = null,
  currentVersion = APP_VERSION,
  fetchImpl = globalThis.fetch,
  timeoutMs = 15000,
  attempts = 3,
  retryDelayMs = 1500,
  onEvent = null,
} = {}) {
  if (typeof fetchImpl !== 'function') {
    return { ok: false, error: 'Rede indisponível neste ambiente.', attempts: 0 };
  }
  const useGithub = Boolean(manifestUrl) || !serverUrl;
  const base = useGithub ? null : normalizeUpdateServerUrl(serverUrl);
  if (!useGithub && !base) {
    return { ok: false, error: 'Informe o IP do seu PC (ex.: 192.168.1.15).', attempts: 0 };
  }
  const url = useGithub ? (manifestUrl || GITHUB_MANIFEST_URL) : `${base}/manifest.json`;
  try {
    const { res, attempts: usedAttempts } = await fetchWithRetry({
      fetchImpl, url, timeoutMs, attempts, retryDelayMs,
      cacheBust: true, onEvent, label: 'verificar',
    });
    const manifest = await res.json();
    const invalid = validateManifest(manifest, { allowRelativePath: !useGithub });
    if (invalid) {
      if (onEvent) onEvent('verificar', `manifest invalido: ${invalid}`);
      return { ok: false, error: invalid, attempts: usedAttempts, url };
    }
    const hasUpdate = compareSemver(manifest.version, currentVersion) > 0;
    if (onEvent) {
      onEvent('verificar', `manifest ok: versao=${manifest.version} atual=${currentVersion} temAtualizacao=${hasUpdate ? 'sim' : 'nao'}`);
    }
    return {
      ok: true,
      source: useGithub ? 'github' : 'pc',
      baseUrl: base,
      manifestUrl: useGithub ? url : null,
      hasUpdate,
      remoteVersion: manifest.version,
      buildDate: manifest.buildDate || manifest.publishedAt || '',
      changelog: manifest.changelog || 'Melhorias e correções.',
      nroPath: manifest.nroPath || '/the-resistance-switch.nro',
      sizeBytes: Number(manifest.sizeBytes || 0),
      manifest,
      attempts: usedAttempts,
      url,
    };
  } catch (err) {
    const usedAttempts = err?.attempts || attempts;
    const cause = err?.message || 'confira o Wi-Fi';
    if (onEvent) onEvent('verificar', `falhou apos ${usedAttempts} tentativas: ${cause} (${url})`);
    return {
      ok: false,
      attempts: usedAttempts,
      url,
      status: err?.status ?? null,
      cause,
      error: useGithub
        ? `Sem conexão com o GitHub após ${usedAttempts} tentativas (${cause}). Confira o Wi-Fi do Switch e tente de novo.`
        : `Não foi possível conectar ao PC após ${usedAttempts} tentativas (${cause}). Verifique Wi-Fi e IP.`,
    };
  }
}

// Instalação à prova de falha:
// 1. baixa e confere tamanho + cabeçalho NRO0 + SHA-256 (se o manifesto trouxer);
// 2. grava em arquivo temporário (.part), nunca por cima do jogo atual;
// 3. renomeia o atual para backup jogável e só então o temporário vira o jogo;
// 4. qualquer falha no meio mantém o jogo atual intacto (ou restaura o backup).
async function downloadAndInstallUpdate({
  serverUrl = null,
  manifest,
  targetPath = DEFAULT_NRO_INSTALL_PATH,
  fetchImpl = globalThis.fetch,
  writeBinary = null,
  renameSync = null,
  removeSync = null,
  timeoutMs = 120000,
  onProgress = null,
  attempts = 3,
  retryDelayMs = 1500,
  onEvent = null,
} = {}) {
  if (!manifest) {
    return { ok: false, error: 'Verifique a atualização antes de baixar.' };
  }
  if (typeof writeBinary !== 'function') {
    return { ok: false, error: 'Instalação direta no cartão SD disponível apenas rodando no Nintendo Switch.' };
  }
  const base = serverUrl ? normalizeUpdateServerUrl(serverUrl) : null;
  const invalid = validateManifest(manifest, { allowRelativePath: Boolean(base) });
  if (invalid) return { ok: false, error: invalid };

  let url = manifest.url || manifest.nroUrl || '';
  if (!url) {
    const nroPath = manifest.nroPath || '/the-resistance-switch.nro';
    if (/^https?:\/\//i.test(nroPath)) {
      // Manifesto do PC não pode redirecionar para outro servidor.
      return { ok: false, error: 'Download recusado: endereço externo não permitido.' };
    }
    if (!base) return { ok: false, error: 'Informe o IP do PC ou verifique pelo GitHub.' };
    url = `${base}${nroPath.startsWith('/') ? '' : '/'}${nroPath}`;
  }

  // v1.1.7: temporário e backup dentro da pasta única do jogo
  // (nada solto em sdmc:/switch/ além do .nro). Fora do SD (testes/PC),
  // mantém ao lado do alvo.
  const onSd = String(targetPath).startsWith('sdmc:/switch/');
  const tmpPath = onSd ? `${GAME_DIR}/update.part` : `${targetPath}.part`;
  const backupPath = onSd
    ? `${GAME_DIR}/backup.nro`
    : targetPath.replace(/\.nro$/i, '-backup.nro');
  const cleanupTmp = () => {
    if (typeof removeSync === 'function') {
      try { removeSync(tmpPath); } catch { /* ignore */ }
    }
  };

  try {
    if (onProgress) onProgress('baixando');
    if (onEvent) onEvent('baixar', `versao=${manifest.version} url=${url} destino=${targetPath} backup=${backupPath}`);
    let res;
    try {
      ({ res } = await fetchWithRetry({
        fetchImpl, url, timeoutMs, attempts, retryDelayMs,
        cacheBust: false, onEvent, label: 'baixar',
      }));
    } catch (err) {
      const cause = err?.message || 'falha de rede';
      if (onEvent) onEvent('baixar', `falhou apos ${err?.attempts || attempts} tentativas: ${cause}`);
      return {
        ok: false, attempts: err?.attempts || attempts, url, cause,
        error: `Falha ao baixar a atualização após ${err?.attempts || attempts} tentativas (${cause}). O jogo atual não foi mexido.`,
      };
    }
    // Download em fluxo com progresso limitado (v1.1.4): le em pedacos
    // para um buffer pre-alocado (sem copias extras do arquivo inteiro)
    // e reporta % no maximo a cada 500ms/5%. Sem stream, arrayBuffer.
    let buf = null;
    const expectedTotal = Number(manifest.sizeBytes || 0);
    if (res.body && typeof res.body.getReader === 'function' && expectedTotal > 0) {
      try {
        const reader = res.body.getReader();
        const data = new Uint8Array(expectedTotal);
        let received = 0;
        let lastReport = null;
        for (;;) {
          const { done, value } = await reader.read();
          if (done) break;
          if (value && value.length > 0) {
            const room = expectedTotal - received;
            if (room <= 0) break;
            data.set(value.subarray(0, room), received);
            received += Math.min(value.length, room);
            if (onProgress) {
              const pct = Math.floor((received / expectedTotal) * 100);
              const nowMs = Date.now();
              if (shouldReportProgress(lastReport, nowMs, pct)) {
                lastReport = { atMs: nowMs, pct };
                onProgress('baixando', pct);
              }
            }
          }
        }
        buf = data.buffer.slice(0, received);
      } catch {
        buf = null; // cai para arrayBuffer abaixo
      }
    }
    if (!buf) buf = await res.arrayBuffer();
    const expectedSize = Number(manifest.sizeBytes || 0);
    if (expectedSize > 0 && buf.byteLength !== expectedSize) {
      return {
        ok: false,
        error: `Download incompleto (${buf.byteLength} de ${expectedSize} bytes). O jogo atual não foi mexido. Tente de novo.`,
      };
    }
    if (!isValidNroBuffer(buf)) {
      return { ok: false, error: 'Arquivo baixado não é um .nro válido. Atualização cancelada; jogo atual intacto.' };
    }
    if (manifest.sha256) {
      if (onProgress) onProgress('conferindo');
      const digest = sha256Hex(new Uint8Array(buf));
      if (digest.toLowerCase() !== String(manifest.sha256).toLowerCase()) {
        return { ok: false, error: 'O arquivo baixado não confere (SHA-256 diferente). Atualização cancelada; jogo atual intacto.' };
      }
    }

    if (onProgress) onProgress('gravando');
    writeBinary(tmpPath, new Uint8Array(buf));

    if (typeof renameSync !== 'function') {
      // Sem rename não há troca segura: mantém o temporário e avisa,
      // em vez de sobrescrever o jogo em uso.
      return {
        ok: false,
        error: `Baixei e conferi a atualização, mas este ambiente não permite trocar o arquivo com segurança. Ela ficou em ${tmpPath}.`,
        tmpPath,
      };
    }

    // Troca com backup: atual -> backup, temporário -> atual.
    let backedUp = false;
    try {
      if (typeof removeSync === 'function') {
        try { removeSync(backupPath); } catch { /* backup antigo pode não existir */ }
      }
      try {
        renameSync(targetPath, backupPath);
        backedUp = true;
      } catch {
        backedUp = false; // primeira instalação: ainda não existe arquivo atual
      }
      renameSync(tmpPath, targetPath);
    } catch (err) {
      // Tenta restaurar o backup para o jogo nunca ficar sem arquivo.
      if (backedUp) {
        try { renameSync(backupPath, targetPath); } catch { /* ignore */ }
      }
      cleanupTmp();
      return {
        ok: false,
        error: `Falha ao trocar o arquivo no SD (${err?.message || 'erro de escrita'}). O jogo anterior foi mantido.`,
      };
    }

    if (onEvent) onEvent('instalar', `ok versao=${manifest.version} bytes=${buf.byteLength} destino=${targetPath}`);
    return {
      ok: true,
      version: manifest.version,
      bytes: buf.byteLength,
      targetPath,
      backupPath: backedUp ? backupPath : null,
    };
  } catch (err) {
    cleanupTmp();
    if (onEvent) onEvent('instalar', `falhou: ${err?.message || 'falha de rede/SD'} (${url})`);
    return {
      ok: false,
      url,
      cause: err?.message || 'falha de rede/SD',
      error: `Erro ao instalar atualização: ${err?.message || 'falha de rede/SD'}. O jogo atual não foi mexido.`,
    };
  }
}


// === src/app.js ===

















const TIMER_CHOICES = [0, 120, 180, 300];
const VOLUME_STEPS = [0, 0.4, 0.7, 1.0];
const CONTROL_ORDER = [
  CONTROL_MODES.SINGLE_CONTROLLER,
  CONTROL_MODES.MULTI_CONTROLLER,
  CONTROL_MODES.PAIRS_CONTROLLER,
];

class ResistanceApp {
  constructor({ platform, rng = Math.random } = {}) {
    this.platform = platform || {
      isDocked: () => false,
      loadStorage: () => null,
      saveStorage: () => {},
      spriteBaseUrl: '',
      embeddedSprites: null,
    };
    this.engine = new GameEngine({ rng });
    this.botAI = new BotAI(rng);
    this.input = new InputManager();
    this.sfx = new SoundFX();
    this.animator = new Animator();
    this.sprites = new SpriteBank();

    this.overlay = null; // null | 'HISTORY' | 'RULES'
    // Diagnóstico v1.1.1: tempo aberto, frames e último botão reconhecido.
    this._diagElapsedSeconds = 0;
    this._diagFrames = 0;
    this._diagLastButton = null;
    this._diagMemoryMiB = null;
    // Emergência de memória v1.1.2: desenho mínimo para não fechar.
    this._emergencyMode = false;
    // Cache de telas v1.1.4: bitmap reutilizável por estado de cena.
    // Revisitar um estado = 1 drawImage + contador, sem redesenho
    // completo (cada desenho completo acumulava dezenas de MiB).
    this._screenCacheEnabled = false;
    this._screenCacheMax = 6;
    // v1.1.6: bitmaps do cache em RESOLUCAO CHEIA (1280x720). A meia
    // resolucao da v1.1.5 ficou borrada no aparelho (rejeitada pelo dono).
    this._screenCacheScale = 1;
    this._prewarmedScenes = [];
    this._screenCache = new Map();
    this._screenCacheStats = { hits: 0, misses: 0, bypass: 0, drawImages: 0, fullRenders: 0 };
    this._sceneKeyCache = null;
    this._lastProgressReport = null;
    this._hitBoxes = [];
    this._lastPhase = null;
    this._fadeAlpha = 0;
    this._savedMatchSnapshot = null;

    this.ui = {
      appVersion: APP_VERSION,
      connectedGamepads: 0,
      hasSavedMatch: false,
      savedMatchLabel: '',
      isMatchPaused: false,
      titleFocus: 0,
      setupTab: 0,
      setupFocus: 0,
      boardFocus: 0,
      historyPage: 0,
      rulesTab: 0,
      pauseFocus: 0,
      updateFocus: 0,
      updater: {
        busy: false,
        checked: false,
        hasUpdate: false,
        remoteVersion: null,
        manifest: null,
        installed: false,
        error: false,
        message: '',
      },
      confirmHoldSeconds: 0,
      cardFlipTimer: 0,
      voteCountdown: 0,
      voteCountdownLastBeep: 4,
      secretVoteChoice: null,
      secretVoteCurtainOpen: false,
      secretVoteVoterId: null,
      missionRevealTimer: 0,
      botActionTimer: 0,
      botPlannedSabotages: 0,
      assassinConfirmTarget: null,
      timer: { enabled: false, remaining: 180, paused: false },
      keyboard: { open: false, mode: 'NAME', familyIndex: 0, targetName: '', value: '', row: 0, col: 0 },
      onTitleTap: (idx) => this._activateTitle(idx),
      onSetupTabTap: (idx) => { this.ui.setupTab = idx; this.ui.setupFocus = 0; this.sfx.play('move'); },
      onSetupRowTap: (idx) => { this.ui.setupFocus = idx; this._activateSetupRow(1, true); },
      onPlayerEditTap: (seatIdx) => {
        const p = this.engine.state.players[seatIdx];
        const famIdx = p && p.familyId !== undefined ? p.familyId : seatIdx;
        this.ui.setupFocus = famIdx;
        this._openVirtualKeyboard(famIdx);
      },
      onPlayerBotTap: (seatIdx) => {
        const p = this.engine.state.players[seatIdx];
        const famIdx = p && p.familyId !== undefined ? p.familyId : seatIdx;
        this._toggleFamilyBot(famIdx);
      },
      onFamilyToggleTap: (famIdx) => { this.ui.setupFocus = famIdx; this._toggleFamilySeat(famIdx); },
      onFamilyBotTap: (famIdx) => { this.ui.setupFocus = famIdx; this._toggleFamilyBot(famIdx); },
      onStartMatchTap: () => this._startMatch(),
      onAdvanceNightTap: () => this._advanceNightNarration(),
      onConfirmRevealTap: () => this._confirmRevealNow(),
      onBoardCardTap: (idx) => {
        const leader = this.engine.state.players[this.engine.state.leaderIndex];
        if (leader && leader.isBot) return;
        this.ui.boardFocus = idx;
        this._toggleProposalCard(idx);
      },
      onConfirmTeamTap: () => this._confirmProposedTeam(),
      onSkipCountdownTap: () => { this.ui.voteCountdown = 0; this.sfx.play('countdown_go'); },
      onVoteCardTap: (idx) => { this.ui.boardFocus = idx; this.engine.toggleQuickVote(idx); this.sfx.play('move'); },
      onConfirmVotesTap: () => this._confirmQuickVotes(),
      onFinishVoteBannerTap: () => this._finishVoteBanner(),
      onSecretVoteTap: (approve) => this._handleSecretVoteTap(approve),
      onMissionCardTap: (cardType) => this._handleMissionCardTap(cardType),
      onFinishMissionRevealTap: () => this._finishMissionReveal(),
      onAssassinationTap: (idx) => this._handleAssassinationSelect(idx),
      onRematchTap: () => this._rematch(),
      onBackToSetupTap: () => { this.engine.returnToSetup(); this.sfx.play('back'); },
      onCloseOverlayTap: () => { this._closeOverlay(); },
      onRulesTabTap: (idx) => { this.ui.rulesTab = idx; this.sfx.play('move'); },
      onPauseActionTap: (idx) => { this.ui.pauseFocus = idx; this._activatePauseAction(); },
      onUpdateRowTap: (idx) => { this.ui.updateFocus = idx; this._activateUpdateRow(); },
    };
  }

  init() {
    try {
      const saved = this.platform.loadStorage ? this.platform.loadStorage() : null;
      if (saved) {
        this.engine.loadSavedPreferences(saved);
        if (saved.savedMatch && Array.isArray(saved.savedMatch.players) && saved.savedMatch.players.length >= 5) {
          this._savedMatchSnapshot = saved.savedMatch;
          this._refreshSavedMatchLabel();
        }
      }
    } catch {
      // Ignore corrupt storage gracefully.
    }
    this._syncAudioFromConfig();
    // Sprites adiados: decodificar imagens junto com o primeiro desenho
    // pesado sufocava os primeiros segundos no Switch. O fallback vetorial
    // cobre a tela inicial até os sprites chegarem.
    const loadSprites = () => {
      if (this.platform.disableSprites) return;
      try {
        this.sprites.loadAll(this.platform.spriteBaseUrl || '', this.platform.embeddedSprites || null);
      } catch {
        // Fallback vetorial continua ativo.
      }
    };
    if (typeof setTimeout === 'function') setTimeout(loadSprites, 2500);
    else loadSprites();
  }

  _refreshSavedMatchLabel() {
    const snap = this._savedMatchSnapshot;
    if (!snap || !Array.isArray(snap.players) || snap.players.length < 5) {
      this.ui.hasSavedMatch = false;
      this.ui.savedMatchLabel = '';
      return;
    }
    this.ui.hasSavedMatch = true;
    this.ui.savedMatchLabel = `MISSÃO ${(snap.missionIndex || 0) + 1} • ${snap.resistanceScore || 0}x${snap.spyScore || 0} • ${snap.players.length}P`;
  }

  _isMidMatch() {
    return ![STATES.TITLE, STATES.SETUP, STATES.GAME_OVER].includes(this.engine.state.phase);
  }

  _saveCurrentMatchSnapshot() {
    if (!this._isMidMatch()) return;
    const snap = this.engine.exportMatchSnapshot();
    if (snap) {
      this._savedMatchSnapshot = snap;
      this._refreshSavedMatchLabel();
      this._persistPreferences();
    }
  }

  _clearSavedMatch() {
    if (!this._savedMatchSnapshot) return;
    this._savedMatchSnapshot = null;
    this._refreshSavedMatchLabel();
    this._persistPreferences();
  }

  _closeOverlay() {
    this.overlay = null;
    this.ui.isMatchPaused = false;
    this.sfx.play('back');
  }

  _syncAudioFromConfig() {
    const cfg = this.engine.state.config;
    this.sfx.setVolume(cfg.audioVolume ?? 0.8);
    this.sfx.setRumble(cfg.rumbleEnabled !== false);
  }

  _persistPreferences() {
    try {
      if (this.platform.saveStorage) {
        this.platform.saveStorage({
          ...this.engine.exportPreferences(),
          savedMatch: this._savedMatchSnapshot,
        });
      }
    } catch {
      // Ignore storage write errors cleanly.
    }
  }

  handlePointerTap(canvasX, canvasY) {
    this._invalidateFrameKey();
    this._diagLastButton = 'TOQUE';
    this.sfx.unlock();
    for (let i = this._hitBoxes.length - 1; i >= 0; i--) {
      const hb = this._hitBoxes[i];
      if (canvasX >= hb.x && canvasX <= hb.x + hb.w && canvasY >= hb.y && canvasY <= hb.y + hb.h) {
        hb.onTap();
        return true;
      }
    }
    return false;
  }

  handlePhysicalTextKey(key) {
    if (!this.ui.keyboard.open) return false;
    const isIpMode = this.ui.keyboard.mode === 'UPDATE_URL';
    const maxLen = isIpMode ? 32 : 14;
    if (key === 'Backspace') {
      this.ui.keyboard.value = this.ui.keyboard.value.slice(0, -1);
      this.sfx.play('back');
      return true;
    }
    if (key === 'Enter') {
      this._commitVirtualKeyboard();
      return true;
    }
    if (key === 'Escape') {
      this.ui.keyboard.open = false;
      this.sfx.play('back');
      return true;
    }
    const allowed = isIpMode
      ? /[a-zA-Z0-9.:/-]/
      : /[a-zA-Z0-9 çÇáéíóúÁÉÍÓÚãõÃÕâêôÂÊÔ.-]/;
    if (key.length === 1 && this.ui.keyboard.value.length < maxLen && allowed.test(key)) {
      this.ui.keyboard.value += key;
      this.sfx.play('move');
      return true;
    }
    return false;
  }

  _onPhaseChanged(nextPhase, { skipSave = false } = {}) {
    this._fadeAlpha = 0.32;
    this.ui.keyboard.open = false;
    this.input.resetConfirmHold();
    this.ui.confirmHoldSeconds = 0;

    if (nextPhase === STATES.ROLE_REVEAL) {
      this.ui.cardFlipTimer = 0;
    } else if (nextPhase === STATES.TEAM_PROPOSAL) {
      this.ui.boardFocus = this.engine.state.leaderIndex;
      this.ui.botActionTimer = 0.9;
      const sec = this.engine.state.config.discussionSeconds;
      this.ui.timer = { enabled: sec > 0, remaining: sec, paused: false };
    } else if (nextPhase === STATES.TEAM_VOTE) {
      this.ui.boardFocus = 0;
      this.ui.secretVoteChoice = null;
      this.ui.botActionTimer = 0.35;
      if (this.engine.state.config.voteMode === VOTE_MODES.ROOM_QUICK) {
        this._prefillBotQuickVotes();
        const hasHumans = this.engine.state.players.some((p) => !p.isBot);
        this.ui.voteCountdown = hasHumans ? 3.0 : 0;
        this.ui.voteCountdownLastBeep = 4;
      } else {
        this.ui.voteCountdown = 0;
      }
    } else if (nextPhase === STATES.MISSION_EXECUTION) {
      this.ui.botPlannedSabotages = 0;
      this.ui.botActionTimer = 0.35;
    } else if (nextPhase === STATES.MISSION_REVEAL) {
      this.ui.missionRevealTimer = 0.65;
    } else if (nextPhase === STATES.ASSASSINATION) {
      const firstRes = this.engine.state.players.findIndex((p) => p.faction === FACTIONS.RESISTANCE);
      this.ui.boardFocus = firstRes >= 0 ? firstRes : 0;
      this.ui.assassinConfirmTarget = null;
      this.ui.botActionTimer = 1.4;
      this.animator.triggerShake(10, 0.35);
      this.sfx.play('sabotage');
    } else if (nextPhase === STATES.GAME_OVER) {
      this._clearSavedMatch();
      const resWon = this.engine.state.winner === FACTIONS.RESISTANCE;
      this.animator.spawnVictoryBurst(resWon ? THEME.COLORS.resistance : THEME.COLORS.spy);
      this.sfx.play(resWon ? 'victory' : 'defeat');
    }

    if (this._isMidMatch() && !skipSave) {
      this._saveCurrentMatchSnapshot();
    }
  }

  _prefillBotQuickVotes() {
    for (const p of this.engine.state.players) {
      if (p.isBot) {
        this.engine.setQuickVote(p.id, this.botAI.voteTeam(p, this.engine.state));
      }
    }
  }

  update(dt, gamepads = []) {
    this._invalidateFrameKey();
    const step = Math.min(Math.max(dt || 0, 0), 0.05);
    this._diagElapsedSeconds += Math.min(Math.max(dt || 0, 0), 1);
    this.animator.update(step);
    if (this._fadeAlpha > 0) this._fadeAlpha = Math.max(0, this._fadeAlpha - step * 1.8);

    this.ui.connectedGamepads = Array.isArray(gamepads) ? gamepads.filter(Boolean).length : 0;

    const inState = this.input.update(step, gamepads);
    if (inState.pressed.size > 0) {
      this._diagLastButton = inState.pressed.values().next().value;
    }
    this.ui.confirmHoldSeconds = inState.confirmHoldSeconds;
    if (inState.pressed.size > 0) this.sfx.unlock();

    if (this.engine.state.phase !== this._lastPhase) {
      this._lastPhase = this.engine.state.phase;
      this._onPhaseChanged(this.engine.state.phase);
    }

    if (this.ui.keyboard.open) {
      this._updateVirtualKeyboard(inState.pressed);
      return;
    }

    const isPrivateOpen =
      (this.engine.state.phase === STATES.ROLE_REVEAL && this.engine.state.revealCardOpen) ||
      (this.engine.state.phase === STATES.MISSION_EXECUTION && this.engine.state.missionTurn.terminalOpen) ||
      (this.engine.state.phase === STATES.TEAM_VOTE && this.ui.secretVoteCurtainOpen);

    if (this.overlay) {
      this._updateOverlay(inState.pressed);
      return;
    }

    if (!isPrivateOpen) {
      if (inState.pressed.has(ACTIONS.RULES_PAUSE)) {
        this.ui.secretVoteChoice = null;
        this.ui.secretVoteCurtainOpen = false;
        this.overlay = 'RULES';
        const midMatch = this._isMidMatch();
        this.ui.isMatchPaused = midMatch;
        if (midMatch) {
          this._saveCurrentMatchSnapshot();
        }
        this.ui.rulesTab = this.engine.state.phase === STATES.TITLE ? 0 : 3;
        this.ui.pauseFocus = 0;
        this.sfx.play('confirm');
        return;
      }
      const canShowHistory = ![STATES.TITLE, STATES.SETUP, STATES.ROLE_REVEAL].includes(this.engine.state.phase);
      if (canShowHistory && inState.pressed.has(ACTIONS.HISTORY)) {
        this.ui.secretVoteChoice = null;
        this.ui.secretVoteCurtainOpen = false;
        this.overlay = 'HISTORY';
        this.ui.historyPage = Math.max(0, Math.ceil(this.engine.state.history.length / 8) - 1);
        this.sfx.play('confirm');
        return;
      }
    }

    const phase = this.engine.state.phase;
    if (phase === STATES.TITLE) this._updateTitle(inState.pressed);
    else if (phase === STATES.SETUP) this._updateSetup(inState.pressed);
    else if (phase === STATES.ROLE_REVEAL) this._updateRoleReveal(step, inState);
    else if (phase === STATES.TEAM_PROPOSAL) this._updateTeamProposal(step, inState.pressed);
    else if (phase === STATES.TEAM_VOTE) this._updateTeamVote(step, inState);
    else if (phase === STATES.MISSION_EXECUTION) this._updateMissionExecution(step, inState);
    else if (phase === STATES.MISSION_REVEAL) this._updateMissionReveal(step, inState.pressed);
    else if (phase === STATES.ASSASSINATION) this._updateAssassination(step, inState.pressed);
    else if (phase === STATES.GAME_OVER) this._updateGameOver(inState.pressed);

    if (this.engine.state.phase !== this._lastPhase) {
      this._lastPhase = this.engine.state.phase;
      this._onPhaseChanged(this.engine.state.phase);
    }
  }

  _updateOverlay(pressed) {
    if (pressed.has(ACTIONS.BACK) ||
      (this.overlay === 'HISTORY' && pressed.has(ACTIONS.HISTORY)) ||
      (this.overlay === 'RULES' && pressed.has(ACTIONS.RULES_PAUSE))) {
      this._closeOverlay();
      return;
    }

    if (this.overlay === 'HISTORY') {
      const totalPages = Math.max(1, Math.ceil(this.engine.state.history.length / 8));
      if (pressed.has(ACTIONS.PREV_TAB) || pressed.has(ACTIONS.LEFT)) {
        this.ui.historyPage = Math.max(0, this.ui.historyPage - 1);
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.NEXT_TAB) || pressed.has(ACTIONS.RIGHT)) {
        this.ui.historyPage = Math.min(totalPages - 1, this.ui.historyPage + 1);
        this.sfx.play('move');
      }
      return;
    }

    if (pressed.has(ACTIONS.PREV_TAB) || pressed.has(ACTIONS.LEFT)) {
      this.ui.rulesTab = (this.ui.rulesTab + 4) % 5;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.NEXT_TAB) || pressed.has(ACTIONS.RIGHT)) {
      this.ui.rulesTab = (this.ui.rulesTab + 1) % 5;
      this.sfx.play('move');
    }
    if (this.ui.rulesTab === 3) {
      const count = 7;
      if (pressed.has(ACTIONS.UP)) {
        this.ui.pauseFocus = (this.ui.pauseFocus + count - 1) % count;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.DOWN)) {
        this.ui.pauseFocus = (this.ui.pauseFocus + 1) % count;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.CONFIRM)) {
        this._activatePauseAction();
      }
    } else if (this.ui.rulesTab === 4) {
      const count = 3;
      if (pressed.has(ACTIONS.UP)) {
        this.ui.updateFocus = (this.ui.updateFocus + count - 1) % count;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.DOWN)) {
        this.ui.updateFocus = (this.ui.updateFocus + 1) % count;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.CONFIRM)) {
        this._activateUpdateRow();
      }
    }
  }

  _activateUpdateRow() {
    const idx = this.ui.updateFocus;
    if (idx === 0) {
      this._runCheckForUpdate('github');
    } else if (idx === 1) {
      this._runInstallUpdate();
    } else if (idx === 2) {
      this._openUpdateUrlKeyboard();
    }
  }

  async _runCheckForUpdate(source = 'github') {
    const upd = this.ui.updater;
    if (upd.busy) return;
    upd.busy = true;
    upd.error = false;
    upd.installed = false;
    upd.source = source;
    upd.message = source === 'github'
      ? 'Procurando atualização no GitHub pelo Wi-Fi...'
      : 'Conectando ao computador na rede Wi-Fi...';
    this._invalidateFrameKey();
    this.sfx.play('move');

    const onEvent = typeof this.platform.logNote === 'function'
      ? (stage, detail) => this.platform.logNote(`atualizador ${stage}: ${detail}`)
      : null;
    const res = await checkForUpdate(
      source === 'github'
        ? { currentVersion: APP_VERSION, onEvent }
        : { serverUrl: this.engine.state.config.updateServerUrl, currentVersion: APP_VERSION, onEvent },
    );
    upd.busy = false;
    this._invalidateFrameKey();
    if (!res.ok) {
      upd.checked = false;
      upd.hasUpdate = false;
      upd.manifest = null;
      upd.error = true;
      upd.message = res.error;
      this.sfx.play('back');
      return;
    }
    upd.checked = true;
    upd.hasUpdate = res.hasUpdate;
    upd.remoteVersion = res.remoteVersion;
    upd.manifest = res.manifest;
    upd.error = false;
    upd.message = res.hasUpdate
      ? `Nova versão v${res.remoteVersion} disponível! (${res.changelog}) Aperte (A) em "Baixar e Instalar".`
      : `Você já está na versão mais recente (v${APP_VERSION}).`;
    this._invalidateFrameKey();
    this.sfx.play(res.hasUpdate ? 'success' : 'confirm');
  }

  async _runInstallUpdate() {
    const upd = this.ui.updater;
    if (upd.busy) return;
    if (!upd.manifest || !upd.hasUpdate) {
      upd.error = true;
      upd.message = upd.checked
        ? 'Você já está na versão mais recente. Nada para instalar.'
        : 'Aperte primeiro em "Verificar Atualização".';
      this.sfx.play('back');
      return;
    }
    upd.busy = true;
    upd.error = false;
    upd.installed = false;
    upd.message = `Baixando v${upd.remoteVersion}... não desligue o Switch.`;
    this.sfx.play('move');

    const res = await downloadAndInstallUpdate({
      serverUrl: upd.source === 'pc' ? this.engine.state.config.updateServerUrl : null,
      manifest: upd.manifest,
      // Substitui exatamente o arquivo que o atalho/forwarder abre.
      targetPath: this.platform.nroPath || undefined,
      writeBinary: this.platform.writeBinary,
      renameSync: this.platform.renameSync,
      removeSync: this.platform.removeSync,
      onProgress: (stage, pct) => this._reportUpdateProgress(stage, pct),
      onEvent: typeof this.platform.logNote === 'function'
        ? (stage, detail) => this.platform.logNote(`atualizador ${stage}: ${detail}`)
        : null,
    });
    upd.busy = false;
    this._invalidateFrameKey();
    if (!res.ok) {
      upd.error = true;
      upd.message = res.error;
      this.sfx.play('sabotage');
      return;
    }
    upd.installed = true;
    upd.hasUpdate = false;
    upd.error = false;
    const kb = Math.round(res.bytes / 1024);
    upd.message = `SUCESSO! v${res.version} instalada (${kb} KB). Feche o jogo e abra de novo pelo seu atalho para jogar a versão nova!`;
    this.sfx.play('victory');
  }

  // Progresso do download sem redesenhar a tela a cada chunk (v1.1.4):
  // cada redesenho acumula memoria nativa, entao a mensagem so muda a
  // cada 500ms ou 5% (troca de etapa sempre mostra).
  _reportUpdateProgress(stage, pct) {
    const upd = this.ui.updater;
    const nowMs = Date.now();
    const last = this._lastProgressReport;
    const stageChanged = !last || last.stage !== stage;
    if (!stageChanged && !shouldReportProgress(last, nowMs, pct)) return;
    this._lastProgressReport = { atMs: nowMs, pct: typeof pct === 'number' ? pct : (last ? last.pct : 0), stage };
    if (stage === 'conferindo') {
      upd.message = 'Conferindo o arquivo baixado (integridade)...';
    } else if (stage === 'gravando') {
      upd.message = 'Gravando no cartão SD... não desligue o Switch.';
    } else if (typeof pct === 'number') {
      upd.message = `Baixando v${upd.remoteVersion}... ${Math.round(pct)}% — não desligue o Switch.`;
    }
    this._invalidateFrameKey();
  }

  _cycleVolume(dir = 1) {
    const cur = this.engine.state.config.audioVolume ?? 0.8;
    let idx = VOLUME_STEPS.findIndex((v) => Math.abs(v - cur) < 0.15);
    if (idx < 0) idx = 2;
    const next = VOLUME_STEPS[(idx + (dir < 0 ? VOLUME_STEPS.length - 1 : 1)) % VOLUME_STEPS.length];
    this.engine.updateConfig({ audioVolume: next });
    this._syncAudioFromConfig();
    this._persistPreferences();
  }

  _cycleControlMode(dir = 1) {
    const cur = this.engine.state.config.controlMode;
    const idx = Math.max(0, CONTROL_ORDER.indexOf(cur));
    const next = CONTROL_ORDER[(idx + (dir < 0 ? CONTROL_ORDER.length - 1 : 1)) % CONTROL_ORDER.length];
    this.engine.updateConfig({ controlMode: next });
    this._persistPreferences();
  }

  _activatePauseAction() {
    const idx = this.ui.pauseFocus;
    if (idx === 0) {
      this.overlay = null;
      this.ui.isMatchPaused = false;
      this.sfx.play('confirm');
    } else if (idx === 1) {
      this._cycleVolume(1);
      if (!this.sfx.muted) this.sfx.play('confirm');
    } else if (idx === 2) {
      this.engine.updateConfig({ rumbleEnabled: !this.engine.state.config.rumbleEnabled });
      this._syncAudioFromConfig();
      this._persistPreferences();
      this.sfx.play('confirm');
      this.sfx.vibrate(45);
    } else if (idx === 3) {
      const next = this.engine.state.config.graphicsQuality === 'HIGH' ? 'PERFORMANCE' : 'HIGH';
      this.engine.updateConfig({ graphicsQuality: next });
      this._persistPreferences();
      this.sfx.play('confirm');
    } else if (idx === 4) {
      this._cycleControlMode(1);
      this.sfx.play('confirm');
    } else if (idx === 5) {
      this._saveCurrentMatchSnapshot();
      this.overlay = null;
      this.ui.isMatchPaused = false;
      this.engine.returnToSetup();
      this.sfx.play('back');
    } else {
      this._saveCurrentMatchSnapshot();
      this.overlay = null;
      this.ui.isMatchPaused = false;
      this.engine.returnToTitle();
      this.ui.titleFocus = 0;
      this.sfx.play('back');
    }
  }

  _updateTitle(pressed) {
    const count = this.ui.hasSavedMatch ? 4 : 3;
    if (this.ui.titleFocus >= count) this.ui.titleFocus = 0;
    if (pressed.has(ACTIONS.UP)) {
      this.ui.titleFocus = (this.ui.titleFocus + count - 1) % count;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.DOWN)) {
      this.ui.titleFocus = (this.ui.titleFocus + 1) % count;
      this.sfx.play('move');
    }
    if (pressed.has(ACTIONS.CONFIRM) || pressed.has(ACTIONS.ADVANCE)) {
      this._activateTitle(this.ui.titleFocus);
    }
  }

  _activateTitle(idx) {
    this.ui.titleFocus = idx;
    this.sfx.play('confirm');
    const offset = this.ui.hasSavedMatch ? 1 : 0;
    if (this.ui.hasSavedMatch && idx === 0) {
      if (this.engine.resumeMatchSnapshot(this._savedMatchSnapshot)) {
        this._fadeAlpha = 0.25;
        this.ui.boardFocus = this.engine.state.leaderIndex || 0;
        // Inicializa a UI da fase retomada (timers, contadores) sem
        // sobrescrever o save, e reconstrói as sabotagens já planejadas
        // a partir das cartas já submetidas.
        this._onPhaseChanged(this.engine.state.phase, { skipSave: true });
        const submissions = this.engine.state.missionSubmissions || [];
        this.ui.botPlannedSabotages = submissions.filter((c) => c === MISSION_CARDS.SABOTAGE).length;
        this._lastPhase = this.engine.state.phase;
      } else {
        // Save inválido/corrompido: limpa para não oferecer "continuar" para sempre.
        this._clearSavedMatch();
        this.sfx.play('back');
      }
      return;
    }
    if (idx === offset) {
      this.engine.goToSetup();
      this.ui.setupTab = 0;
      this.ui.setupFocus = 0;
    } else if (idx === offset + 1) {
      this.overlay = 'RULES';
      this.ui.rulesTab = 0;
    } else {
      this.overlay = 'RULES';
      this.ui.rulesTab = 4;
      this.ui.updateFocus = 0;
    }
  }

  _updateSetup(pressed) {
    if (pressed.has(ACTIONS.BACK)) {
      this.engine.returnToTitle();
      this.sfx.play('back');
      return;
    }
    if (pressed.has(ACTIONS.ADVANCE)) {
      this._startMatch();
      return;
    }
    if (pressed.has(ACTIONS.PREV_TAB)) {
      this.ui.setupTab = (this.ui.setupTab + 2) % 3;
      this.ui.setupFocus = 0;
      this.sfx.play('move');
      return;
    }
    if (pressed.has(ACTIONS.NEXT_TAB)) {
      this.ui.setupTab = (this.ui.setupTab + 1) % 3;
      this.ui.setupFocus = 0;
      this.sfx.play('move');
      return;
    }

    if (this.ui.setupTab === 0) {
      const maxRows = this.engine.state.config.mode === MODES.COMPLETE ? 6 : 2;
      if (pressed.has(ACTIONS.UP)) {
        this.ui.setupFocus = (this.ui.setupFocus + maxRows - 1) % maxRows;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.DOWN)) {
        this.ui.setupFocus = (this.ui.setupFocus + 1) % maxRows;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.LEFT)) {
        this._activateSetupRow(-1, false);
      } else if (pressed.has(ACTIONS.RIGHT) || pressed.has(ACTIONS.CONFIRM)) {
        this._activateSetupRow(1, pressed.has(ACTIONS.CONFIRM));
      }
    } else if (this.ui.setupTab === 1) {
      const total = this.engine.getFamilyPool().length;
      const cols = 3;
      if (pressed.has(ACTIONS.LEFT)) {
        this.ui.setupFocus = (this.ui.setupFocus + total - 1) % total;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.RIGHT)) {
        this.ui.setupFocus = (this.ui.setupFocus + 1) % total;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.UP)) {
        this.ui.setupFocus = (this.ui.setupFocus - cols + total) % total;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.DOWN)) {
        this.ui.setupFocus = (this.ui.setupFocus + cols) % total;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.CONFIRM)) {
        this._toggleFamilySeat(this.ui.setupFocus);
      } else if (pressed.has(ACTIONS.HISTORY)) {
        this._openVirtualKeyboard(this.ui.setupFocus);
      } else if (pressed.has(ACTIONS.ACTION_X)) {
        this._toggleFamilyBot(this.ui.setupFocus);
      }
    } else {
      const maxRows = 7;
      if (pressed.has(ACTIONS.UP)) {
        this.ui.setupFocus = (this.ui.setupFocus + maxRows - 1) % maxRows;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.DOWN)) {
        this.ui.setupFocus = (this.ui.setupFocus + 1) % maxRows;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.LEFT)) {
        this._activateSetupRow(-1, false);
      } else if (pressed.has(ACTIONS.RIGHT) || pressed.has(ACTIONS.CONFIRM)) {
        this._activateSetupRow(1, pressed.has(ACTIONS.CONFIRM));
      }
    }
  }

  _activateSetupRow(dir, isConfirm) {
    const cfg = this.engine.state.config;
    if (this.ui.setupTab === 0) {
      if (this.ui.setupFocus === 0) {
        const next = cfg.playerCount + dir;
        this.engine.setPlayerCount(next < 5 ? 10 : next > 10 ? 5 : next);
      } else if (this.ui.setupFocus === 1) {
        this.engine.updateConfig({ mode: cfg.mode === MODES.COMPLETE ? MODES.CLASSIC : MODES.COMPLETE });
      } else if (cfg.mode === MODES.COMPLETE) {
        const keys = ['bodyguard', 'falseCommander', 'deepCover', 'blindSpy'];
        const key = keys[this.ui.setupFocus - 2];
        if (key) {
          const nextVal = !cfg.roleOptions[key];
          this.engine.updateConfig({ roleOptions: { [key]: nextVal } }, nextVal ? key : null);
        }
      }
    } else if (this.ui.setupTab === 2) {
      if (this.ui.setupFocus === 0) {
        this.engine.updateConfig({
          revealMode: cfg.revealMode === REVEAL_MODES.DIGITAL_PASS ? REVEAL_MODES.TABLE_EYES_CLOSED : REVEAL_MODES.DIGITAL_PASS,
        });
      } else if (this.ui.setupFocus === 1) {
        this._cycleControlMode(dir);
      } else if (this.ui.setupFocus === 2) {
        this.engine.updateConfig({
          voteMode: cfg.voteMode === VOTE_MODES.ROOM_QUICK ? VOTE_MODES.SECRET_PASS : VOTE_MODES.ROOM_QUICK,
        });
      } else if (this.ui.setupFocus === 3) {
        const idx = TIMER_CHOICES.indexOf(cfg.discussionSeconds);
        const nextIdx = (idx + (dir < 0 ? TIMER_CHOICES.length - 1 : 1)) % TIMER_CHOICES.length;
        this.engine.updateConfig({ discussionSeconds: TIMER_CHOICES[nextIdx] });
      } else if (this.ui.setupFocus === 4) {
        this.engine.updateConfig({ mediatorMode: !cfg.mediatorMode });
      } else if (this.ui.setupFocus === 5) {
        if (isConfirm) {
          this.engine.updateConfig({ rumbleEnabled: !cfg.rumbleEnabled });
          this._syncAudioFromConfig();
          this.sfx.vibrate(40);
        } else {
          this._cycleVolume(dir);
        }
      } else if (this.ui.setupFocus === 6) {
        this.engine.updateConfig({ graphicsQuality: cfg.graphicsQuality === 'HIGH' ? 'PERFORMANCE' : 'HIGH' });
      }
    }
    this._persistPreferences();
    this.sfx.play('confirm');
  }

  _toggleFamilySeat(famIdx) {
    if (this.engine.toggleFamilyMember(famIdx)) {
      this._persistPreferences();
      this.sfx.play('confirm');
    } else {
      this.sfx.play('back');
    }
  }

  _toggleFamilyBot(famIdx) {
    this.engine.toggleFamilyBot(famIdx);
    this._persistPreferences();
    this.sfx.play('confirm');
  }

  _openVirtualKeyboard(famIdx) {
    const member = this.engine.getFamilyPool()[famIdx];
    if (!member) return;
    this.ui.keyboard = {
      open: true,
      mode: 'NAME',
      familyIndex: famIdx,
      targetName: member.name,
      value: member.name,
      row: 0,
      col: 0,
    };
    this.sfx.play('confirm');
  }

  _openUpdateUrlKeyboard() {
    this.ui.keyboard = {
      open: true,
      mode: 'UPDATE_URL',
      familyIndex: -1,
      targetName: 'IP DO COMPUTADOR',
      value: this.engine.state.config.updateServerUrl || '192.168.1.10:8787',
      row: 0,
      col: 0,
    };
    this.sfx.play('confirm');
  }

  _applyVirtualKey(key) {
    const kb = this.ui.keyboard;
    const isIpMode = kb.mode === 'UPDATE_URL';
    const maxLen = isIpMode ? 32 : 14;
    if (key === 'OK') {
      this._commitVirtualKeyboard();
    } else if (key === 'APAGAR') {
      kb.value = kb.value.slice(0, -1);
      this.sfx.play('back');
    } else if (key === 'LIMPAR') {
      kb.value = '';
      this.sfx.play('back');
    } else if (key === 'ESPAÇO') {
      if (kb.value.length < maxLen && kb.value.length > 0) kb.value += ' ';
      this.sfx.play('move');
    } else if (kb.value.length + key.length <= maxLen) {
      if (isIpMode) {
        kb.value += key;
      } else {
        kb.value += kb.value.length === 0 || kb.value.endsWith(' ') ? key : key.toLowerCase();
      }
      this.sfx.play('move');
    }
  }

  _updateVirtualKeyboard(pressed) {
    const kb = this.ui.keyboard;
    const rows = kb.mode === 'UPDATE_URL' ? IP_KB_ROWS : VIRTUAL_KB_ROWS;
    if (pressed.has(ACTIONS.BACK)) {
      kb.open = false;
      this.sfx.play('back');
      return;
    }
    if (pressed.has(ACTIONS.ADVANCE)) {
      this._commitVirtualKeyboard();
      return;
    }
    if (pressed.has(ACTIONS.UP)) {
      kb.row = (kb.row + rows.length - 1) % rows.length;
      kb.col = Math.min(kb.col, rows[kb.row].length - 1);
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.DOWN)) {
      kb.row = (kb.row + 1) % rows.length;
      kb.col = Math.min(kb.col, rows[kb.row].length - 1);
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.LEFT)) {
      const len = rows[kb.row].length;
      kb.col = (kb.col + len - 1) % len;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.RIGHT)) {
      const len = rows[kb.row].length;
      kb.col = (kb.col + 1) % len;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.CONFIRM)) {
      const key = rows[kb.row][kb.col];
      this._applyVirtualKey(key);
    }
  }

  _commitVirtualKeyboard() {
    if (this.ui.keyboard.mode === 'UPDATE_URL') {
      const trimmed = String(this.ui.keyboard.value || '').trim();
      if (trimmed) {
        this.engine.updateConfig({ updateServerUrl: trimmed });
      }
    } else {
      this.engine.renameFamilyMember(this.ui.keyboard.familyIndex, this.ui.keyboard.value);
    }
    this.ui.keyboard.open = false;
    this._persistPreferences();
    this.sfx.play('confirm');
  }

  _startMatch() {
    this._clearSavedMatch();
    this._persistPreferences();
    this.engine.startMatch();
    this.sfx.play('confirm');
  }

  _advanceNightNarration() {
    if (this.engine.advanceNightNarration()) {
      this.sfx.play('confirm');
      this.sfx.vibrate(25);
    }
  }

  _openRevealCardNow() {
    if (this.engine.openRevealCard()) {
      this.ui.cardFlipTimer = 0;
      this.input.resetConfirmHold();
      this.sfx.play('flip');
      this.sfx.vibrate(35);
    }
  }

  _confirmRevealNow() {
    if (this.engine.confirmRevealSeen()) {
      this.input.resetConfirmHold();
      this.sfx.play('curtain_closed');
      this._saveCurrentMatchSnapshot();
    }
  }

  _updateRoleReveal(step, inState) {
    if (this.engine.state.nightNarration && this.engine.state.nightNarration.active) {
      if (inState.pressed.has(ACTIONS.ADVANCE) || inState.pressed.has(ACTIONS.CONFIRM)) {
        this._advanceNightNarration();
      }
      return;
    }

    if (!this.engine.state.revealCardOpen) {
      if (inState.confirmHoldSeconds >= 0.8) {
        this._openRevealCardNow();
      }
      return;
    }
    this.ui.cardFlipTimer += step;
    if (inState.pressed.has(ACTIONS.CONFIRM)) {
      this._confirmRevealNow();
    }
  }

  _moveGridFocus(pressed, count) {
    const topCount = Math.ceil(count / 2);
    let idx = this.ui.boardFocus;
    if (pressed.has(ACTIONS.LEFT)) {
      idx = (idx + count - 1) % count;
    } else if (pressed.has(ACTIONS.RIGHT)) {
      idx = (idx + 1) % count;
    } else if (pressed.has(ACTIONS.DOWN)) {
      if (idx < topCount) {
        idx = Math.min(count - 1, topCount + idx);
      } else {
        idx = Math.min(topCount - 1, idx - topCount);
      }
    } else if (pressed.has(ACTIONS.UP)) {
      if (idx >= topCount) {
        idx = Math.min(topCount - 1, idx - topCount);
      } else {
        idx = Math.min(count - 1, topCount + idx);
      }
    } else {
      return false;
    }
    this.ui.boardFocus = idx;
    this.sfx.play('move');
    return true;
  }

  _toggleProposalCard(idx) {
    if (this.engine.toggleTeamMember(idx)) {
      const rects = computePlayerGridLayout(this.engine.state.players.length);
      const r = rects[idx];
      if (r && this.engine.state.config.graphicsQuality !== 'PERFORMANCE') {
        this.animator.spawnPulseRing(r.x + r.w / 2, r.y + r.h / 2, THEME.COLORS.resistance, 90, 0.36);
      }
      this.sfx.play('confirm');
    } else {
      this.sfx.play('back');
    }
  }

  _confirmProposedTeam() {
    if (this.engine.submitProposedTeam()) {
      this.sfx.play('confirm');
    }
  }

  _updateTeamProposal(step, pressed) {
    const leader = this.engine.state.players[this.engine.state.leaderIndex];
    if (this.ui.timer.enabled && !this.ui.timer.paused && this.ui.timer.remaining > 0) {
      this.ui.timer.remaining = Math.max(0, this.ui.timer.remaining - step);
    }

    if (leader && leader.isBot) {
      this.ui.botActionTimer -= step;
      if (this.ui.botActionTimer <= 0) {
        // Limpa qualquer seleção anterior (toques durante a espera ou
        // snapshot retomado) para a equipe ser exatamente a do bot e
        // nunca ficar preso tentando submeter tamanho errado.
        for (const id of [...this.engine.state.proposedTeam]) {
          this.engine.toggleTeamMember(id);
        }
        const team = this.botAI.proposeTeam(leader, this.engine.state);
        for (const id of team) this.engine.toggleTeamMember(id);
        if (!this.engine.submitProposedTeam()) {
          this.ui.botActionTimer = 0.9;
        }
        this.sfx.play('confirm');
      }
      return;
    }

    if (pressed.has(ACTIONS.ACTION_X) && this.ui.timer.enabled) {
      this.ui.timer.paused = !this.ui.timer.paused;
      this.sfx.play('move');
    }
    if (pressed.has(ACTIONS.NEXT_TAB) && this.ui.timer.enabled) {
      this.ui.timer.remaining = this.engine.state.config.discussionSeconds;
      this.ui.timer.paused = false;
      this.sfx.play('move');
    }

    this._moveGridFocus(pressed, this.engine.state.players.length);

    if (pressed.has(ACTIONS.CONFIRM)) {
      this._toggleProposalCard(this.ui.boardFocus);
    }
    if (pressed.has(ACTIONS.ADVANCE)) {
      this._confirmProposedTeam();
    }
  }

  _confirmQuickVotes() {
    if (this.engine.submitQuickVotes()) {
      const ok = this.engine.state.lastVoteResult?.approved;
      this.sfx.play(ok ? 'success' : 'sabotage');
      if (!ok) this.animator.triggerShake(8, 0.25);
    }
  }

  _finishVoteBanner() {
    if (this.engine.finishVoteBanner()) {
      this.sfx.play('confirm');
    }
  }

  _handleSecretVoteTap(approve) {
    if (!this.ui.secretVoteCurtainOpen) return;
    if (this.ui.secretVoteChoice === approve) {
      this._submitSecretBallotWithFeedback(approve);
    } else {
      this.ui.secretVoteChoice = approve;
      this.sfx.play('move');
    }
  }

  _submitSecretBallotWithFeedback(approve) {
    this.engine.submitSecretVote(approve);
    this.ui.secretVoteChoice = null;
    this.ui.secretVoteCurtainOpen = false;
    this.ui.secretVoteVoterId = null;
    this.input.resetConfirmHold();
    this._saveCurrentMatchSnapshot();
    if (this.engine.state.voteBannerActive && this.engine.state.lastVoteResult) {
      const ok = this.engine.state.lastVoteResult.approved;
      this.sfx.play(ok ? 'success' : 'sabotage');
      if (!ok) this.animator.triggerShake(8, 0.25);
    } else {
      this.sfx.play('curtain_closed');
    }
  }

  _updateTeamVote(step, inState) {
    const pressed = inState.pressed;
    if (this.engine.state.voteBannerActive) {
      if (pressed.has(ACTIONS.CONFIRM) || pressed.has(ACTIONS.ADVANCE)) {
        this._finishVoteBanner();
      }
      return;
    }

    if (this.engine.state.config.voteMode === VOTE_MODES.ROOM_QUICK) {
      if (this.ui.voteCountdown > 0) {
        this.ui.voteCountdown = Math.max(0, this.ui.voteCountdown - step);
        const ceil = Math.ceil(this.ui.voteCountdown);
        if (ceil < this.ui.voteCountdownLastBeep && ceil > 0) {
          this.ui.voteCountdownLastBeep = ceil;
          this.sfx.play('countdown');
        }
        if (this.ui.voteCountdown === 0 || pressed.has(ACTIONS.CONFIRM) || pressed.has(ACTIONS.ADVANCE)) {
          this.ui.voteCountdown = 0;
          this.sfx.play('countdown_go');
        }
        return;
      }

      if (this.engine.state.players.every((p) => p.isBot)) {
        this.ui.botActionTimer -= step;
        if (this.ui.botActionTimer <= 0) this._confirmQuickVotes();
        return;
      }

      // Multi-Controller / Pairs: votação simultânea nos controles conectados.
      // Conta controles de verdade (slots vazios do getGamepads são null),
      // duplas votam individualmente (A/B = 1º da dupla, X/Y = 2º) e
      // assentos sem controle (9/10 jogadores) votam pela grade com o P1.
      const cMode = this.engine.state.config.controlMode;
      const perPad = inState.perPadPressed || [];
      const connectedPads = perPad.filter((padEdge) => padEdge !== null && padEdge !== undefined).length;
      const seatsWithPad = cMode === CONTROL_MODES.PAIRS_CONTROLLER
        ? connectedPads * 2
        : connectedPads;
      if (cMode !== CONTROL_MODES.SINGLE_CONTROLLER && connectedPads > 1) {
        perPad.forEach((padEdge, padIdx) => {
          if (!padEdge) return;
          const vote = (id, approve) => {
            const p = this.engine.state.players[id];
            if (p && !p.isBot) {
              this.engine.setQuickVote(id, approve);
              this.sfx.play('move');
            }
          };
          if (cMode === CONTROL_MODES.PAIRS_CONTROLLER) {
            if (padEdge.has(ACTIONS.CONFIRM)) vote(padIdx * 2, true);
            else if (padEdge.has(ACTIONS.BACK)) vote(padIdx * 2, false);
            if (padEdge.has(ACTIONS.ACTION_X)) vote(padIdx * 2 + 1, true);
            else if (padEdge.has(ACTIONS.HISTORY)) vote(padIdx * 2 + 1, false);
          } else if (padEdge.has(ACTIONS.CONFIRM)) {
            vote(padIdx, true);
          } else if (padEdge.has(ACTIONS.BACK)) {
            vote(padIdx, false);
          }
        });
        // Assentos sem controle: grade de reserva (foco + A alterna).
        if (seatsWithPad < this.engine.state.players.length) {
          this._moveGridFocus(pressed, this.engine.state.players.length);
          if (pressed.has(ACTIONS.CONFIRM) && this.ui.boardFocus >= seatsWithPad) {
            const p = this.engine.state.players[this.ui.boardFocus];
            if (p && !p.isBot) {
              this.engine.toggleQuickVote(p.id);
              this.sfx.play('move');
            }
          }
        }
      } else {
        this._moveGridFocus(pressed, this.engine.state.players.length);
        if (pressed.has(ACTIONS.CONFIRM)) {
          const p = this.engine.state.players[this.ui.boardFocus];
          if (p && !p.isBot) {
            this.engine.toggleQuickVote(p.id);
            this.sfx.play('move');
          }
        }
      }

      if (pressed.has(ACTIONS.ADVANCE)) {
        this._confirmQuickVotes();
      }
      return;
    }

    // Mode B: Secret pass-and-play vote, atrás de cortina como os outros
    // segredos: passe o controle e segure (A) para abrir a escolha.
    const voter = this.engine.getCurrentSecretVoter();
    if (!voter) return;
    if (voter.isBot) {
      this.ui.botActionTimer -= step;
      if (this.ui.botActionTimer <= 0) {
        this._submitSecretBallotWithFeedback(this.botAI.voteTeam(voter, this.engine.state));
        this.ui.botActionTimer = 0.25;
      }
      return;
    }
    if (this.ui.secretVoteVoterId !== voter.id) {
      this.ui.secretVoteVoterId = voter.id;
      this.ui.secretVoteCurtainOpen = false;
      this.ui.secretVoteChoice = null;
      this.input.resetConfirmHold();
    }
    if (!this.ui.secretVoteCurtainOpen) {
      if (inState.confirmHoldSeconds >= 0.5) {
        this.ui.secretVoteCurtainOpen = true;
        this.input.resetConfirmHold();
        this.sfx.play('flip');
      }
      return;
    }
    if (pressed.has(ACTIONS.LEFT)) {
      this.ui.secretVoteChoice = true;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.RIGHT)) {
      this.ui.secretVoteChoice = false;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.CONFIRM) && this.ui.secretVoteChoice !== null) {
      this._submitSecretBallotWithFeedback(this.ui.secretVoteChoice);
    }
  }

  _openMissionTerminalNow() {
    if (this.engine.openMissionTerminal()) {
      this.input.resetConfirmHold();
      this.sfx.play('flip');
    }
  }

  _handleMissionCardTap(cardType) {
    const turn = this.engine.state.missionTurn;
    if (!turn.terminalOpen) return;
    if (turn.selectedCard !== cardType) {
      this.engine.selectMissionCard(cardType);
      this.sfx.play('move');
    } else if (!turn.awaitingConfirm) {
      turn.awaitingConfirm = true;
      this.sfx.play('move');
    } else {
      const res = this.engine.confirmMissionCard();
      if (res.ok) {
        this.input.resetConfirmHold();
        this.sfx.play('curtain_closed');
        this._saveCurrentMatchSnapshot();
      } else {
        this.sfx.play('move');
      }
    }
  }

  _updateMissionExecution(step, inState) {
    const agent = this.engine.getCurrentMissionAgent();
    if (!agent) return;

    if (agent.isBot) {
      this.ui.botActionTimer -= step;
      if (this.ui.botActionTimer <= 0) {
        const submittedSabotages = (this.engine.state.missionSubmissions || [])
          .filter((c) => c === MISSION_CARDS.SABOTAGE).length;
        const card = this.botAI.executeMission(
          agent,
          this.engine.state,
          Math.max(this.ui.botPlannedSabotages, submittedSabotages),
        );
        if (card === MISSION_CARDS.SABOTAGE) this.ui.botPlannedSabotages += 1;
        this.engine.openMissionTerminal();
        this.engine.selectMissionCard(card);
        this.engine.confirmMissionCard();
        this.input.resetConfirmHold();
        this.ui.confirmHoldSeconds = 0;
        this.ui.botActionTimer = 0.25;
      }
      return;
    }

    const turn = this.engine.state.missionTurn;
    if (!turn.terminalOpen) {
      if (inState.confirmHoldSeconds >= 0.5) {
        this._openMissionTerminalNow();
      }
      return;
    }

    const order = turn.cardOrder;
    if (inState.pressed.has(ACTIONS.LEFT)) {
      this.engine.selectMissionCard(order[0]);
      this.sfx.play('move');
    } else if (inState.pressed.has(ACTIONS.RIGHT)) {
      this.engine.selectMissionCard(order[1]);
      this.sfx.play('move');
    } else if (inState.pressed.has(ACTIONS.CONFIRM) && turn.selectedCard) {
      if (!turn.awaitingConfirm) {
        turn.awaitingConfirm = true;
        this.sfx.play('move');
      } else {
        const res = this.engine.confirmMissionCard();
        if (res.ok) {
          this.input.resetConfirmHold();
          this.sfx.play('curtain_closed');
          this._saveCurrentMatchSnapshot();
        } else {
          this.sfx.play('move');
        }
      }
    }
  }

  _finishMissionReveal() {
    if (this.engine.finishMissionReveal()) {
      this.sfx.play('confirm');
    }
  }

  _updateMissionReveal(step, pressed) {
    const rev = this.engine.state.missionReveal;
    const allDone = rev.revealedCount >= rev.cards.length;

    if (!allDone) {
      this.ui.missionRevealTimer -= step;
      if (this.ui.missionRevealTimer <= 0 || pressed.has(ACTIONS.CONFIRM)) {
        const nextCard = rev.cards[rev.revealedCount];
        this.engine.advanceMissionReveal();
        this.ui.missionRevealTimer = 1.2;
        if (nextCard === MISSION_CARDS.SABOTAGE) {
          this.sfx.play('sabotage');
          this.animator.triggerShake(12, 0.3);
          this.animator.spawnPulseRing(THEME.WIDTH / 2, 370, THEME.COLORS.spy, 220, 0.5);
          this.sfx.vibrate(90);
        } else {
          this.sfx.play('success');
          this.animator.spawnPulseRing(THEME.WIDTH / 2, 370, THEME.COLORS.resistance, 190, 0.45);
        }
      }
      return;
    }

    if (pressed.has(ACTIONS.CONFIRM) || pressed.has(ACTIONS.ADVANCE)) {
      this._finishMissionReveal();
    }
  }

  _handleAssassinationSelect(idx) {
    const player = this.engine.state.players[idx];
    if (!player || player.faction !== FACTIONS.RESISTANCE) return;
    this.ui.boardFocus = idx;
    if (this.ui.assassinConfirmTarget === idx) {
      this.engine.submitAssassination(idx);
      this.ui.assassinConfirmTarget = null;
    } else {
      this.ui.assassinConfirmTarget = idx;
      this.sfx.play('move');
    }
  }

  _updateAssassination(step, pressed) {
    const assassin = this.engine.state.players.find((p) => p.role === ROLES.ASSASSIN);
    if (assassin && assassin.isBot) {
      this.ui.botActionTimer -= step;
      if (this.ui.botActionTimer <= 0) {
        const targetId = this.botAI.chooseAssassinationTarget(assassin, this.engine.state);
        this.engine.submitAssassination(targetId);
      }
      return;
    }

    const resIndices = this.engine.state.players
      .map((p, idx) => (p.faction === FACTIONS.RESISTANCE ? idx : -1))
      .filter((idx) => idx >= 0);

    if (resIndices.length === 0) return;
    if (!resIndices.includes(this.ui.boardFocus)) this.ui.boardFocus = resIndices[0];

    const pos = resIndices.indexOf(this.ui.boardFocus);
    if (pressed.has(ACTIONS.LEFT) || pressed.has(ACTIONS.UP)) {
      this.ui.boardFocus = resIndices[(pos + resIndices.length - 1) % resIndices.length];
      this.ui.assassinConfirmTarget = null;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.RIGHT) || pressed.has(ACTIONS.DOWN)) {
      this.ui.boardFocus = resIndices[(pos + 1) % resIndices.length];
      this.ui.assassinConfirmTarget = null;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.CONFIRM)) {
      this._handleAssassinationSelect(this.ui.boardFocus);
    } else if (pressed.has(ACTIONS.BACK)) {
      this.ui.assassinConfirmTarget = null;
      this.sfx.play('back');
    }
  }

  _rematch() {
    this.engine.rematchSamePlayers();
    this.sfx.play('confirm');
  }

  _updateGameOver(pressed) {
    if (pressed.has(ACTIONS.CONFIRM) || pressed.has(ACTIONS.ADVANCE)) {
      this._rematch();
    } else if (pressed.has(ACTIONS.BACK)) {
      this.engine.returnToSetup();
      this.sfx.play('back');
    }
  }

  // Emergência de memória (v1.1.2): o switch-entry liga quando o heap
  // nativo passa do teto ou cresce rápido demais. Desenho mínimo: sem
  // partículas/brilhos/dots, sprites vetoriais, sem fade de tela cheia.
  setEmergencyMode(enabled) {
    this._emergencyMode = !!enabled;
    this._invalidateFrameKey();
    if (this.sprites && typeof this.sprites.setVectorOnly === 'function') {
      this.sprites.setVectorOnly(this._emergencyMode);
    }
  }

  isEmergencyMode() {
    return this._emergencyMode;
  }

  setDiagMemoryMiB(miB) {
    this._diagMemoryMiB = typeof miB === 'number' && Number.isFinite(miB) ? Math.round(miB) : null;
  }

  _invalidateFrameKey() {
    this._sceneKeyCache = null;
  }

  _isTransientAnim() {
    const ui = this.ui;
    return this.animator.particles.length > 0
      || this.animator.rings.length > 0
      || this.animator.shakeTimer > 0
      || this._fadeAlpha > 0
      || (ui.cardFlipTimer || 0) > 0
      || (ui.confirmHoldSeconds || 0) > 0
      || (ui.voteCountdown || 0) > 0;
  }

  // Chave VISUAL da cena (cache de bitmap): so o que muda a imagem de
  // forma estavel — estado do jogo, foco, overlay/aba, teclado,
  // atualizador, audio. v1.1.7: FORA emergencia, contagem de controles
  // (exceto onde ela aparece escrita), contador de diagnostico e tempo.
  // O log real da v1.1.5 provou o estrago: hit=0 sempre, porque o
  // preparo era feito com emergencia=nao/controles=0 e o uso real com
  // emergencia=SIM/controles=1 — nenhum estado casava e cada clique
  // redesenhava tudo (+~100MiB por desenho). Bitmap guardado sem
  // emergencia continua otimo de exibir com emergencia (1 drawImage).
  _sceneKey() {
    // Sem cache entre chamadas: JSON.stringify e nativo e barato, e chave
    // velha mostraria tela errada. _invalidateFrameKey fica como marco
    // explicito nos pontos de mutacao assincrona.
    const ui = this.ui;
    // Controles so entram onde o numero aparece na tela (aba de config
    // das regras e rodape da votacao); no menu ele so quebrava o cache.
    const phase = this.engine.state.phase;
    const padsVisible = (this.overlay === 'RULES' && ui.rulesTab === 3)
      || phase === STATES.TEAM_VOTE;
    // Campo invisível na tela atual NÃO entra (v1.1.7): rulesTab=3 com
    // overlay fechado, foco do menu atrás das regras etc. só multiplicavam
    // estados e expulsavam bitmaps úteis do pool.
    const inRules = this.overlay === 'RULES';
    const inTitle = phase === STATES.TITLE && !this.overlay;
    const inSetup = phase === STATES.SETUP && !this.overlay;
    let key;
    try {
      key = JSON.stringify({
        s: this.engine.state,
        o: this.overlay,
        ui: {
          // v1.1.8: FOCO FORA da chave da base. Log v1.1.7: cada miss
          // +~114MiB permanentes; foco vira moldura pequena por cima
          // do bitmap (hit), nao bitmap fullscreen novo por foco.
          setupTab: inSetup ? ui.setupTab : 0,
          boardFocus: !this.overlay && phase !== STATES.TITLE && phase !== STATES.SETUP
            ? ui.boardFocus : 0,
          historyPage: this.overlay === 'HISTORY' ? ui.historyPage : 0,
          rulesTab: inRules ? ui.rulesTab : 0,
          hasSavedMatch: inTitle ? ui.hasSavedMatch : false,
          savedMatchLabel: inTitle ? ui.savedMatchLabel : '',
          isMatchPaused: inRules && ui.rulesTab === 3 ? ui.isMatchPaused : false,
          connectedGamepads: padsVisible ? ui.connectedGamepads : 0,
          secretVoteCurtainOpen: ui.secretVoteCurtainOpen,
          secretVoteChoice: ui.secretVoteChoice,
          assassinConfirmTarget: ui.assassinConfirmTarget,
          keyboard: ui.keyboard.open ? ui.keyboard : null,
          timer: ui.timer && ui.timer.enabled
            ? [Math.ceil(ui.timer.remaining), ui.timer.paused ? 1 : 0]
            : null,
          updater: inRules && ui.rulesTab === 4 ? {
            busy: ui.updater.busy, checked: ui.updater.checked,
            hasUpdate: ui.updater.hasUpdate, remoteVersion: ui.updater.remoteVersion,
            installed: ui.updater.installed, error: ui.updater.error,
            message: ui.updater.message,
          } : null,
        },
        audio: inRules && ui.rulesTab === 3
          ? [this.sfx.volume, this.sfx.muted ? 1 : 0, this.sfx.rumbleEnabled ? 1 : 0]
          : null,
      });
    } catch {
      key = `sem-chave|${Date.now()}|${Math.random()}`;
    }
    return key;
  }

  // Chave do frame: cena visual + passo de animacao transiente +
  // emergencia (para redesenhar 1 vez e mostrar o contador ao vivo por
  // cima do bitmap guardado — hit, sem desenho completo). Tela parada
  // nao redesenha (v1.1.3); animacao curta em passos de 200ms
  // (500ms na emergencia).
  renderFrameKey() {
    const animStepMs = this._emergencyMode ? 500 : 200;
    const animStep = this._isTransientAnim()
      ? Math.floor((this.animator.time * 1000) / animStepMs)
      : 0;
    const ui = this.ui;
    return `${this._sceneKey()}|anim=${animStep}|e=${this._emergencyMode ? 1 : 0}`
      + `|foco=${ui.titleFocus},${ui.setupFocus},${ui.pauseFocus},${ui.updateFocus},${ui.boardFocus}`;
  }

  setScreenCacheEnabled(enabled, maxEntries = 6, scale = 1) {
    this._screenCacheEnabled = !!enabled;
    this._screenCacheMax = Math.max(1, maxEntries | 0);
    this._screenCacheScale = scale > 0 && scale <= 1 ? scale : 1;
    if (!enabled) this._screenCache.clear();
  }

  // Loading (v1.1.5): pre-renderiza os estados frequentes do menu uma
  // unica vez, na abertura, para navegar depois ser so hit de cache
  // (1 drawImage em meia resolucao), sem acumular a cada clique.
  // Restaura foco/overlay ao estado original ao terminar.
  prewarmCommonScenes() {
    if (!this._screenCacheEnabled) return [];
    const savedFocus = this.ui.titleFocus;
    const savedOverlay = this.overlay;
    const savedRulesTab = this.ui.rulesTab;
    const prepared = [];
    const dummyCtx = {
      drawImage() {}, save() {}, restore() {}, scale() {},
      fillRect() {}, fillText() {},
      // Moldura de foco (v1.1.8) desenha por cima tambem no preparo.
      beginPath() {}, moveTo() {}, lineTo() {}, quadraticCurveTo() {},
      closePath() {}, arc() {}, fill() {}, stroke() {},
      set fillStyle(_v) {}, set strokeStyle(_v) {}, set lineWidth(_v) {},
      set textAlign(_v) {}, set textBaseline(_v) {},
      set font(_v) {},
    };
    try {
      // v1.1.8: prepara BASES (titulo + abas), nao focos — foco e
      // moldura por cima e nao precisa de bitmap proprio.
      this.overlay = null;
      this._invalidateFrameKey();
      this._renderCached(dummyCtx, null, null);
      prepared.push('title-base');
      this.overlay = 'RULES';
      for (let tab = 0; tab < 5; tab++) {
        this.ui.rulesTab = tab;
        this._invalidateFrameKey();
        this._renderCached(dummyCtx, null, null);
        prepared.push(`regras-aba-${tab}`);
      }
    } catch {
      // Preparo e otimizacao: se falhar, navega desenhando na hora.
    } finally {
      this.ui.titleFocus = savedFocus;
      this.overlay = savedOverlay;
      this.ui.rulesTab = savedRulesTab;
      this._invalidateFrameKey();
    }
    this._prewarmedScenes = prepared;
    return prepared;
  }

  getScreenCacheStats() {
    return {
      ...this._screenCacheStats,
      size: this._screenCache.size,
      enabled: this._screenCacheEnabled,
    };
  }

  // Estado para o log automático (switch-entry) e para o contador na tela.
  getDiagnostics() {
    const cache = this.getScreenCacheStats();
    return {
      elapsedSeconds: this._diagElapsedSeconds,
      phase: this.engine.state.phase,
      overlay: this.overlay,
      frames: this._diagFrames,
      lastButton: this._diagLastButton,
      gamepads: this.ui.connectedGamepads,
      emergency: this._emergencyMode,
      spritesLoaded: this.sprites && typeof this.sprites.loadedCount === 'function'
        ? this.sprites.loadedCount()
        : 0,
      cache: `hit=${cache.hits},miss=${cache.misses},drawImg=${cache.drawImages},completo=${cache.fullRenders},tam=${cache.size},escala=${this._screenCacheScale},preparo=${this._prewarmedScenes.length}`,
    };
  }

  _drawDiagCounter(ctx) {
    const sec = Math.floor(this._diagElapsedSeconds);
    const mem = this._diagMemoryMiB === null ? '' : ` mem=${this._diagMemoryMiB}MiB`;
    const emerg = this._emergencyMode ? ' EMERGENCIA' : '';
    const label = `diag ${sec}s${mem} botao: ${diagActionLabel(this._diagLastButton)}${emerg}`;
    setFont(ctx, font(15, '700'));
    const x = THEME.SAFE.left;
    const y = THEME.SAFE.top;
    ctx.fillStyle = 'rgba(5, 8, 15, 0.72)';
    ctx.fillRect(x, y, 360, 28);
    ctx.fillStyle = '#FDE68A';
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(label, x + 12, y + 15);
  }

  _wantsDiagCounter() {
    return this.engine.state.phase === STATES.TITLE || this.overlay === 'RULES';
  }

  // Desenho completo da cena. hooks.onLayer(nome) e chamado entre as
  // camadas (fundo/tela/overlay/diag) para a bissecao de memoria no log.
  _renderScene(ctx, hooks, includeDiag) {
    this._screenCacheStats.fullRenders++;
    this._hitBoxes = [];
    const state = this.engine.state;
    const highQuality = !this._emergencyMode && state.config.graphicsQuality !== 'PERFORMANCE';
    const shake = this._emergencyMode ? { x: 0, y: 0 } : this.animator.getShakeOffset();
    const onLayer = hooks && typeof hooks.onLayer === 'function' ? hooks.onLayer : null;

    ctx.save();
    ctx.translate(shake.x, shake.y);
    drawBackground(ctx, this.animator, highQuality);
    if (onLayer) onLayer('fundo');

    this.ui.requiredTeamSize = this.engine.getCurrentMissionConfig().teamSize;
    this.ui.currentSecretVoter = this.engine.getCurrentSecretVoter();

    if (state.phase === STATES.TITLE) {
      renderTitleScreen(ctx, this.ui, this.sprites, this.animator, this._hitBoxes);
    } else if (state.phase === STATES.SETUP) {
      renderSetupScreen(ctx, state, this.engine, this.ui, this.sprites, this._hitBoxes);
    } else if (state.phase === STATES.ROLE_REVEAL) {
      renderRoleRevealScreen(
        ctx,
        state,
        this.engine.getCurrentRevealPlayer(),
        this.engine.getCurrentRevealKnowledge(),
        this.ui,
        this.sprites,
        this._hitBoxes,
      );
    } else if (state.phase === STATES.TEAM_PROPOSAL) {
      renderTeamProposalScreen(ctx, state, this.ui, this.sprites, this.animator, this._hitBoxes);
    } else if (state.phase === STATES.TEAM_VOTE) {
      renderTeamVoteScreen(ctx, state, this.ui, this.sprites, this.animator, this._hitBoxes);
    } else if (state.phase === STATES.MISSION_EXECUTION) {
      renderMissionExecutionScreen(ctx, state, this.engine.getCurrentMissionAgent(), this.ui, this.sprites, this._hitBoxes);
    } else if (state.phase === STATES.MISSION_REVEAL) {
      renderMissionRevealScreen(ctx, state, this.ui, this.sprites, this.animator, this._hitBoxes);
    } else if (state.phase === STATES.ASSASSINATION) {
      renderAssassinationScreen(ctx, state, this.ui, this.sprites, this.animator, this._hitBoxes);
    } else if (state.phase === STATES.GAME_OVER) {
      renderGameOverScreen(ctx, state, this.ui, this.sprites, this.animator, this._hitBoxes);
    }
    if (onLayer) onLayer('tela');

    if (!this._emergencyMode) this.animator.renderParticles(ctx);

    if (this.overlay === 'HISTORY') {
      this._hitBoxes.length = 0;
      this._hitBoxes.push({ x: 0, y: 0, w: THEME.WIDTH, h: THEME.HEIGHT, onTap: () => {} });
      renderHistoryOverlay(ctx, state, this.ui, this._hitBoxes);
    } else if (this.overlay === 'RULES') {
      this._hitBoxes.length = 0;
      this._hitBoxes.push({ x: 0, y: 0, w: THEME.WIDTH, h: THEME.HEIGHT, onTap: () => {} });
      renderRulesOverlay(ctx, state, this.ui, this.sprites, this.sfx, this._hitBoxes);
    }

    if (this.ui.keyboard.open) {
      this._hitBoxes.length = 0;
      this._hitBoxes.push({ x: 0, y: 0, w: THEME.WIDTH, h: THEME.HEIGHT, onTap: () => {} });
      drawVirtualKeyboard(ctx, this.ui.keyboard, this._hitBoxes, (r, c, key) => {
        this.ui.keyboard.row = r;
        this.ui.keyboard.col = c;
        this._applyVirtualKey(key);
      });
    }
    if (onLayer) onLayer('overlay');

    if (includeDiag && this._wantsDiagCounter()) {
      this._drawDiagCounter(ctx);
    }

    if (!this._emergencyMode && this._fadeAlpha > 0) {
      ctx.fillStyle = `rgba(5, 7, 12, ${this._fadeAlpha.toFixed(3)})`;
      ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);
    }
    if (onLayer) onLayer('diag');

    ctx.restore();
  }

  _acquireCacheCanvas() {
    // Pool limitado: ao encher, evicta o estado menos recente e REUTILIZA
    // o canvas dele (superficie nova a cada estado tambem acumularia).
    if (this._screenCache.size >= this._screenCacheMax) {
      const oldestKey = this._screenCache.keys().next().value;
      const oldest = this._screenCache.get(oldestKey);
      this._screenCache.delete(oldestKey);
      if (oldest && oldest.canvas) return oldest.canvas;
    }
    if (typeof OffscreenCanvas === 'undefined') return null;
    try {
      return new OffscreenCanvas(
        Math.round(THEME.WIDTH * this._screenCacheScale),
        Math.round(THEME.HEIGHT * this._screenCacheScale),
      );
    } catch {
      return null;
    }
  }

  render(ctx, hooks = null) {
    this._diagFrames++;
    const onLayer = hooks && typeof hooks.onLayer === 'function' ? hooks.onLayer : null;

    // Cache de telas (v1.1.4): estado ja desenhado = 1 drawImage +
    // contador ao vivo. Animacao transiente desenha direto (duracao
    // curta). Sem OffscreenCanvas, cai para o desenho direto de sempre.
    if (this._screenCacheEnabled && !this._isTransientAnim()) {
      try {
        if (this._renderCached(ctx, hooks, onLayer)) return;
      } catch {
        // OffscreenCanvas/drawImage falhou neste motor: desliga o cache
        // e desenha direto, sem congelar a tela.
        this._screenCacheEnabled = false;
        this._screenCache.clear();
      }
    } else if (this._screenCacheEnabled) {
      this._screenCacheStats.bypass++;
    }
    this._renderScene(ctx, hooks, true);
  }


  // v1.1.8: indice da hitbox focada nas telas de base+foco (menu,
  // regras/config/atualizacoes, setup). null = sem moldura (aba ativa
  // ja esta na base; teclado aberto cobre a tela).
  _focusHitIndex() {
    const ui = this.ui;
    if (ui.keyboard.open) return null;
    const phase = this.engine.state.phase;
    if (this.overlay === 'RULES') {
      if (ui.rulesTab === 3) return 5 + ui.pauseFocus;
      if (ui.rulesTab === 4) return 5 + ui.updateFocus;
      return null;
    }
    if (this.overlay) return null;
    if (phase === STATES.TITLE) return ui.titleFocus;
    if (phase === STATES.SETUP) {
      if (ui.setupTab !== 1) return 4 + ui.setupFocus;
      // Aba de primos: hitboxes = 3 abas + iniciar + (badge CPU se na
      // mesa) + card, por primo. Conta ate o card focado.
      const family = this.engine.getFamilyPool();
      const selected = this.engine.getSelectedFamilyIndices();
      let idx = 4;
      for (let i = 0; i < family.length; i++) {
        if (selected.includes(i)) idx++; // badge HUMANO/CPU
        if (i === ui.setupFocus) return idx;
        idx++; // card
      }
      return null;
    }
    return null;
  }

  // Moldura de foco: regiao pequena por cima da base reaproveitada
  // (glow + tinta + borda). Poucas operacoes, sem texto nem bitmap
  // novo — trocar de foco nao pode custar um desenho completo.
  _drawFocusOverlay(ctx, hitBoxes) {
    const idx = this._focusHitIndex();
    if (idx === null || !hitBoxes || !hitBoxes[idx]) return;
    const box = hitBoxes[idx];
    if (!(box.w > 0 && box.h > 0) || box.w >= THEME.WIDTH) return;
    drawFocusGlowRect(ctx, box.x, box.y, box.w, box.h, 14, 12);
    drawRoundedRect(ctx, box.x, box.y, box.w, box.h, 14,
      'rgba(250, 204, 21, 0.10)', THEME.COLORS.focus, 3.5);
  }

  // Retorna true se desenhou via cache (hit ou miss); false se nao ha
  // offscreen utilizavel (quem chama desenha direto).
  _renderCached(ctx, hooks, onLayer) {
      const key = this._sceneKey();
      const entry = this._screenCache.get(key);
      if (entry) {
        this._screenCache.delete(key);
        this._screenCache.set(key, entry); // LRU: vira o mais recente
        this._screenCacheStats.hits++;
        this._screenCacheStats.drawImages++;
        // v1.1.6: resolucao cheia = copia 1:1 sem escalar (nitido e sem
        // alocacao de reamostragem); escala so se um dia voltar < 1.
        if (this._screenCacheScale === 1) ctx.drawImage(entry.canvas, 0, 0);
        else ctx.drawImage(entry.canvas, 0, 0, THEME.WIDTH, THEME.HEIGHT);
        this._hitBoxes = entry.hitBoxes.slice();
        this._drawFocusOverlay(ctx, entry.hitBoxes);
        if (onLayer) onLayer('cache-hit');
        if (this._wantsDiagCounter()) this._drawDiagCounter(ctx);
        if (onLayer) onLayer('diag');
        return true;
      }
      const canvas = this._acquireCacheCanvas();
      const offCtx = canvas && typeof canvas.getContext === 'function'
        ? canvas.getContext('2d')
        : null;
      if (canvas && offCtx) {
        this._screenCacheStats.misses++;
        // Base NEUTRA: foco desligado no bitmap guardado; a moldura do
        // foco atual e desenhada por cima, na tela, a cada hit/miss.
        const ui = this.ui;
        const savedFocus = [ui.titleFocus, ui.setupFocus, ui.pauseFocus, ui.updateFocus];
        ui.titleFocus = -1; ui.setupFocus = -1; ui.pauseFocus = -1; ui.updateFocus = -1;
        try {
          if (this._screenCacheScale !== 1 && typeof offCtx.scale === 'function') {
            offCtx.save();
            offCtx.scale(this._screenCacheScale, this._screenCacheScale);
            try { this._renderScene(offCtx, hooks, false); } finally { offCtx.restore(); }
          } else {
            this._renderScene(offCtx, hooks, false);
          }
        } finally {
          [ui.titleFocus, ui.setupFocus, ui.pauseFocus, ui.updateFocus] = savedFocus;
        }
        const hitBoxes = this._hitBoxes.slice();
        this._screenCache.set(key, { canvas, hitBoxes });
        this._screenCacheStats.drawImages++;
        if (this._screenCacheScale === 1) ctx.drawImage(canvas, 0, 0);
        else ctx.drawImage(canvas, 0, 0, THEME.WIDTH, THEME.HEIGHT);
        this._hitBoxes = hitBoxes.slice();
        this._drawFocusOverlay(ctx, hitBoxes);
        if (this._wantsDiagCounter()) this._drawDiagCounter(ctx);
        return true;
      }
      // Sem offscreen neste ambiente: desliga o cache e desenha direto.
      this._screenCacheEnabled = false;
      this._screenCache.clear();
      return false;
  }
}


// === src/platform/switch-entry.js ===







// v1.1.2 anti-vazamento: fundo pintado direto no Switch (sem canvas
// offscreen 1280x720 nem drawImage de tela cheia por frame).
setBackgroundDirectMode(true);
// v1.1.3: sem familia de fonte inexistente no console (fallback por frame).
setSwitchFontMode(true);
// v1.1.4: render economico (fundo chapado, sem gradiente/glow empilhado)
// + cache de telas em bitmap: cada desenho completo acumulava dezenas de
// MiB permanentes; revisitar estado vira 1 drawImage + contador.
setEconomyRenderMode(true);

const bootStartedAt = performance.now();
function bootElapsedMs() {
  return performance.now() - bootStartedAt;
}

// v1.1.7: tudo dentro da pasta única (GAME_DIR) — save, log+erros,
// backup e cache. Os caminhos antigos soltos só são lidos para migrar
// e depois removidos, para não sobrar arquivo fora da pasta.
const LEGACY_SAVE_PATH = 'sdmc:/switch/the-resistance-save.json';
const LEGACY_LOG_PATHS = [
  'sdmc:/switch/the-resistance-diagnostico.log',
  'sdmc:/switch/the-resistance-erro.log',
];
const MAX_CONSECUTIVE_RENDER_ERRORS = 120;

function switchFs() {
  if (typeof Switch === 'undefined') return null;
  return {
    mkdirSync: typeof Switch.mkdirSync === 'function' ? Switch.mkdirSync.bind(Switch) : undefined,
    writeFileSync: typeof Switch.writeFileSync === 'function' ? Switch.writeFileSync.bind(Switch) : undefined,
    readFileSync: typeof Switch.readFileSync === 'function' ? Switch.readFileSync.bind(Switch) : undefined,
    removeSync: typeof Switch.removeSync === 'function'
      ? Switch.removeSync.bind(Switch)
      : (typeof Switch.unlinkSync === 'function' ? Switch.unlinkSync.bind(Switch) : undefined),
  };
}

// Pasta do jogo criada antes de qualquer escrita (log/save/cache).
ensureGameDirs(switchFs(), { version: APP_VERSION });
// Logs antigos soltos: removidos (o novo log único fica na pasta).
try {
  const fs = switchFs();
  if (fs && fs.removeSync) {
    for (const legacy of LEGACY_LOG_PATHS) {
      try { fs.removeSync(legacy); } catch { /* não existia */ }
    }
  }
} catch { /* best-effort */ }

let isDocked = typeof screen !== 'undefined' && screen.mode === 'docked';
if (typeof addEventListener === 'function') {
  addEventListener('screenmodechange', () => {
    isDocked = typeof screen !== 'undefined' && screen.mode === 'docked';
  });
}

// Caminho real do .nro aberto (o que o atalho/forwarder executa).
// Switch.argv[0] no nx.js; null fora do Switch ou se não for .nro.
function detectNroPath() {
  try {
    if (typeof Switch !== 'undefined' && Array.isArray(Switch.argv)) {
      const argv0 = Switch.argv[0];
      if (typeof argv0 === 'string' && /\.nro$/i.test(argv0)) {
        return argv0;
      }
    }
  } catch {
    // Sem argv acessível: atualizador usa o caminho padrão.
  }
  return null;
}

function switchFsFn(names, label) {
  if (typeof Switch !== 'undefined') {
    for (const name of names) {
      if (typeof Switch[name] === 'function') return Switch[name].bind(Switch);
    }
  }
  throw new Error(`Switch.${label} indisponível neste ambiente.`);
}

let diagLogRef = null;
const platform = {
  isDocked: () => isDocked,
  // Detalhe do atualizador (tentativas/URL/erro) no log único.
  logNote: (text) => {
    try { if (diagLogRef) diagLogRef.note(String(text)); } catch { /* best-effort */ }
  },
  loadStorage: () => {
    try {
      if (typeof Switch !== 'undefined' && Switch.readFileSync) {
        let raw = null;
        try { raw = Switch.readFileSync(SAVE_PATH); } catch { raw = null; }
        if (!raw) {
          // Migração v1.1.7: save antigo solto em sdmc:/switch/ é lido,
          // gravado na pasta do jogo e o solto é removido.
          try { raw = Switch.readFileSync(LEGACY_SAVE_PATH); } catch { raw = null; }
          if (raw) {
            try {
              if (Switch.writeFileSync) Switch.writeFileSync(SAVE_PATH, raw);
              const fs = switchFs();
              if (fs && fs.removeSync) fs.removeSync(LEGACY_SAVE_PATH);
            } catch { /* mantém o antigo se a cópia falhar */ }
          }
        }
        if (raw) {
          const text = typeof raw === 'string' ? raw : new TextDecoder().decode(raw);
          return JSON.parse(text);
        }
      }
    } catch {
      // First launch or no save file yet.
    }
    return null;
  },
  saveStorage: (data) => {
    try {
      if (typeof Switch !== 'undefined' && Switch.writeFileSync) {
        ensureGameDirs(switchFs(), { version: APP_VERSION });
        Switch.writeFileSync(SAVE_PATH, JSON.stringify(data));
      }
    } catch {
      // Ignore write failures in read-only or sandboxed environments.
    }
  },
  writeBinary: (filePath, uint8Array) => {
    if (typeof Switch === 'undefined' || !Switch.writeFileSync) {
      throw new Error('Switch filesystem indisponível.');
    }
    Switch.writeFileSync(filePath, uint8Array);
  },
  // --- Atualizador à prova de falha (temporário + backup + rename) ---
  nroPath: detectNroPath(),
  renameSync: (from, to) => {
    switchFsFn(['renameSync', 'rename'], 'renameSync')(from, to);
  },
  removeSync: (filePath) => {
    switchFsFn(['removeSync', 'unlinkSync', 'remove', 'unlink'], 'removeSync')(filePath);
  },
  // Retorna o tamanho em bytes, ou null se o arquivo não existe.
  // Lança erro claro só se a API de filesystem estiver indisponível.
  statSync: (filePath) => {
    const statFn = switchFsFn(['statSync', 'stat'], 'statSync');
    let info;
    try {
      info = statFn(filePath);
    } catch {
      return null;
    }
    if (info === null || info === undefined) return null;
    if (typeof info === 'number') return info;
    if (typeof info.size === 'number') return info.size;
    return null;
  },
  // v1.1.4: sprites PNG desligados no console (decode + drawImage tambem
  // alocam nativo); icones vetoriais cobrem tudo.
  disableSprites: true,
  spriteBaseUrl: 'romfs:/sprites',
  embeddedSprites: null,
};

const ctx = screen.getContext('2d');

// Sistema coletado na abertura (v1.1.7, pedido do dono: adaptar o jogo
// ao aparelho dele). Só o que a API expõe; o resto 'desconhecido' —
// nunca inventar número de hardware.
function collectSystemInfo() {
  const info = {
    renderer: 'gpu', gpuCache: '32MiB', jit: 'off', heapLimit: '128MiB',
    regime: 'desconhecido', ramTotalMiB: null, ramLivreMiB: null,
    motor: 'nx.js (versao nao exposta)', controles: 'desconhecido',
    sdLivre: 'desconhecido',
  };
  try {
    if (typeof Switch !== 'undefined') {
      const version = Switch.version || Switch.nxjsVersion || Switch.runtimeVersion;
      if (version) info.motor = `nx.js ${version}`;
      if (typeof Switch.memoryUsage === 'function') {
        const m = Switch.memoryUsage();
        if (m && typeof m.nativeHeapTotal === 'number') {
          info.ramTotalMiB = m.nativeHeapTotal / 1048576;
          // Modo aplicação ~3GiB para o jogo; applet ~380MiB (docs nx.js).
          info.regime = info.ramTotalMiB > 1024
            ? 'aplicacao (inferido pela RAM)'
            : 'applet (inferido pela RAM)';
        }
        if (m && typeof m.nativeHeapFree === 'number' && typeof m.nativeHeapTotal === 'number'
          && typeof m.nativeHeapUsed === 'number') {
          info.ramLivreMiB = (m.nativeHeapTotal - m.nativeHeapUsed) / 1048576;
        }
      }
      for (const name of ['getFreeSpace', 'freeSpace', 'statvfsSync', 'getStorageInfo']) {
        if (typeof Switch[name] === 'function') {
          try {
            const value = Switch[name]('sdmc:/');
            if (typeof value === 'number' && Number.isFinite(value)) {
              info.sdLivre = `${Math.round(value / 1048576)}MiB`;
            } else if (value && typeof value.free === 'number') {
              info.sdLivre = `${Math.round(value.free / 1048576)}MiB`;
            }
          } catch { /* API existe mas não respondeu */ }
          break;
        }
      }
    }
  } catch { /* coleta é best-effort */ }
  try {
    if (typeof navigator !== 'undefined' && navigator.getGamepads) {
      const pads = navigator.getGamepads() || [];
      info.controles = Array.from(pads).filter(Boolean).length;
    }
  } catch { /* best-effort */ }
  return info;
}

// Log automático de diagnóstico (pedido do dono): heartbeat no SD para
// descobrir onde o jogo congela/fecha. Novo a cada abertura, best-effort.
// v1.1.2: criado ANTES do init para registrar o boot passo a passo.
// v1.1.7: arquivo único na pasta do jogo (log + erros + atualizador).
const diagLog = new DiagnosticLog({
  write: (typeof Switch !== 'undefined' && Switch.writeFileSync)
    ? (text) => Switch.writeFileSync(DIAG_LOG_PATH, text)
    : null,
  header: formatDiagHeader({
    version: APP_VERSION,
    docked: isDocked,
    nroPath: platform.nroPath,
    screenWidth: screen.width,
    screenHeight: screen.height,
    system: collectSystemInfo(),
  }),
});
diagLogRef = diagLog;
let diagErrorCount = 0;
function diagMemoryUsage() {
  try {
    if (typeof Switch !== 'undefined' && typeof Switch.memoryUsage === 'function') {
      const m = Switch.memoryUsage();
      if (m && typeof m === 'object') return m;
    }
  } catch {
    // Memória é opcional no log.
  }
  return null;
}
function diagMemoryText() {
  return formatMemoryUsage(diagMemoryUsage());
}
diagLog.boot(bootElapsedMs(), 'entry iniciado, ctx obtido', diagMemoryText());
diagLog.boot(
  bootElapsedMs(),
  `gc exposto: ${typeof globalThis.gc === 'function' ? 'sim' : 'NAO'} | fundo chapado | fonte do sistema | tela parada nao redesenha | cache de telas: sim | sprites: vetoriais`,
  null,
);

const app = new ResistanceApp({ platform });
// v1.1.6: resolucao CHEIA 1280x720 (meia-resolucao borrou e foi
// rejeitada). v1.1.8: pool de 12 BASES (titulo + 5 abas + 3 setup +
// folga); foco e moldura pequena por cima, sem bitmap por foco —
// log v1.1.7: hit=288 delta=0, mas cada miss +~114MiB permanentes.
app.setScreenCacheEnabled(true, 12, 1);
if (app.sprites && typeof app.sprites.setVectorOnly === 'function') {
  app.sprites.setVectorOnly(true);
}
diagLog.boot(bootElapsedMs(), 'app criado (engine/input/audio/animator/sprites)', diagMemoryText());
app.init();
diagLog.boot(bootElapsedMs(), 'app.init concluido (save lido, sprites agendados p/ 2,5s)', diagMemoryText());

// Loading + cache versionado (v1.1.5, pedido do dono): tela simples
// desenhada uma vez, prepara os estados frequentes do menu e registra
// o cache em sdmc:/switch/the-resistance/cache/v<versao>/ (invalidado
// a cada atualizacao/tema). Depois disso navegar e so hit de cache.
try {
  ctx.fillStyle = '#0B1220';
  ctx.fillRect(0, 0, screen.width || 1280, screen.height || 720);
  ctx.fillStyle = '#FDE68A';
  ctx.font = '700 34px sans-serif';
  ctx.textAlign = 'center';
  ctx.fillText('THE RESISTANCE', (screen.width || 1280) / 2, (screen.height || 720) / 2 - 20);
  ctx.font = '400 22px sans-serif';
  ctx.fillStyle = '#CBD5E1';
  ctx.fillText('Carregando...', (screen.width || 1280) / 2, (screen.height || 720) / 2 + 24);
} catch { /* loading e cosmetico */ }
// v1.1.6: SEM pre-render no loading — cada desenho completo vazava
// dezenas de MiB, entao preparar 8 estados ja nascia com a sacola cheia.
// Estados sao guardados sob demanda na primeira visita; revisitar = hit.
const prewarmed = [];
const cacheInfo = ensureVersionedCache(
  switchFs(),
  { version: APP_VERSION, prewarmed, scale: 1 },
);
diagLog.boot(
  bootElapsedMs(),
  `loading concluido: cache base+foco sob demanda em resolucao cheia | cache=${cacheInfo.dir} reaproveitado=${cacheInfo.reused ? 'sim' : 'nao'}`,
  diagMemoryText(),
);

// Contadores de operações de desenho (v1.1.2): embrulha os métodos do ctx
// uma única vez para o log mostrar o que cada frame aloca nativamente.
const ctxOpStats = {
  drawImage: 0, fillText: 0, measureText: 0, beginPath: 0,
  fill: 0, stroke: 0, fillRect: 0, gradients: 0,
};
for (const method of ['drawImage', 'fillText', 'measureText', 'beginPath', 'fill', 'stroke', 'fillRect']) {
  const original = ctx[method];
  if (typeof original === 'function') {
    ctx[method] = function countedCtxOp(...args) {
      ctxOpStats[method]++;
      return original.apply(ctx, args);
    };
  }
}
for (const method of ['createLinearGradient', 'createRadialGradient']) {
  const original = ctx[method];
  if (typeof original === 'function') {
    ctx[method] = function countedGradient(...args) {
      ctxOpStats.gradients++;
      return original.apply(ctx, args);
    };
  }
}
function diagOpsText() {
  const bg = getBackgroundStats();
  const spr = app.sprites && app.sprites.stats ? app.sprites.stats : { imageDraws: 0, vectorDraws: 0 };
  return `img=${ctxOpStats.drawImage},txt=${ctxOpStats.fillText},medir=${ctxOpStats.measureText},`
    + `path=${ctxOpStats.beginPath},fill=${ctxOpStats.fill},stroke=${ctxOpStats.stroke},`
    + `rect=${ctxOpStats.fillRect},grad=${ctxOpStats.gradients},off=${bg.offscreenCreated},`
    + `fundoDireto=${bg.directPaints},fundoBitmap=${bg.bitmapDraws},`
    + `spriteImg=${spr.imageDraws},spriteVetor=${spr.vectorDraws}`;
}

// Guarda de memória (v1.1.2): GC forçado periódico + emergência.
// O log real mostrou ~700 MiB/s de heap nativo até OOM; objetos nativos
// mortos só caem quando o GC roda, então forçamos a coleta quando cresce.
const memoryGuard = new MemoryGuard();
let gcCount = 0;
let gcMsSum = 0;
let gcMsMax = 0;
let emergencyAnnounced = false;
// v1.1.3: mede a memória antes/depois de cada GC. Se gcLiberou ficar
// perto de zero no log, o GC não está liberando o heap nativo e a fonte
// é outra; se liberar bem, o heap fica estável em serra (sobe e cai).
function forceGc(nowMs, nativeBytes) {
  if (typeof globalThis.gc !== 'function') return false;
  try {
    const beforeBytes = (typeof nativeBytes === 'number' && Number.isFinite(nativeBytes))
      ? nativeBytes
      : null;
    const gcStartedAt = performance.now();
    globalThis.gc();
    const gcMs = performance.now() - gcStartedAt;
    gcCount++;
    gcMsSum += gcMs;
    if (gcMs > gcMsMax) gcMsMax = gcMs;
    const afterUsage = diagMemoryUsage();
    const afterBytes = afterUsage && typeof afterUsage.nativeHeapUsed === 'number'
      ? afterUsage.nativeHeapUsed
      : null;
    memoryGuard.markGc(nowMs, beforeBytes, afterBytes);
    if (gcCount <= 3 && beforeBytes !== null && afterBytes !== null) {
      diagLog.note(
        `gc#${gcCount} t=${Math.round(nowMs)}ms antes=${Math.round(beforeBytes / 1048576)}MiB `
        + `depois=${Math.round(afterBytes / 1048576)}MiB liberou=${memoryGuard.lastGcFreedMiB}MiB `
        + `duracao=${Math.round(gcMs)}ms`,
      );
    }
    return true;
  } catch {
    return false;
  }
}

// Tempo de frame (média/máx na janela desde o último heartbeat gravado).
let frameMsSum = 0;
let frameMsMax = 0;
let frameMsCount = 0;
let lastDiagSampleMs = -Infinity;
let lastHeartbeatFrames = 0;
let lastHeartbeatMs = 0;

function diagTick() {
  try {
    const nowMs = bootElapsedMs();
    if (nowMs - lastDiagSampleMs < 100) return;
    lastDiagSampleMs = nowMs;
    const usage = diagMemoryUsage();
    const nativeBytes = usage && typeof usage.nativeHeapUsed === 'number'
      ? usage.nativeHeapUsed
      : null;
    const guard = memoryGuard.sample(nowMs, nativeBytes);
    if (nativeBytes !== null) app.setDiagMemoryMiB(nativeBytes / 1048576);
    if (guard.shouldGc) forceGc(nowMs, nativeBytes);
    if (guard.emergency && !emergencyAnnounced) {
      emergencyAnnounced = true;
      app.setEmergencyMode(true);
      forceGc(nowMs, nativeBytes);
      diagLog.note(
        `EMERGENCIA DE MEMORIA ligada t=${Math.round(nowMs)}ms `
        + `nativeHeapUsed=${nativeBytes === null ? '?' : Math.round(nativeBytes / 1048576)}MiB `
        + `crescimento=${Math.round(guard.growthMiBPerSec)}MiB/s gc=${gcCount} `
        + '(desenho minimo: sem particulas/brilhos, sprites vetoriais)',
      );
    }
    const info = app.getDiagnostics();
    const windowMs = nowMs - lastHeartbeatMs;
    const fps = windowMs > 0 ? ((info.frames - lastHeartbeatFrames) / windowMs) * 1000 : 0;
    const wrote = diagLog.tickMs(nowMs, {
      ...info,
      errors: diagErrorCount,
      memory: formatMemoryUsage(usage),
      memoryDeltaMiBPerSec: guard.growthMiBPerSec,
      fps,
      frameMsAvg: frameMsCount > 0 ? frameMsSum / frameMsCount : 0,
      frameMsMax,
      gcCount,
      gcAvailable: typeof globalThis.gc === 'function',
      gcFreedMiB: memoryGuard.lastGcFreedMiB,
      gcMsAvg: gcCount > 0 ? gcMsSum / gcCount : 0,
      gcMsMax,
      ops: diagOpsText(),
    });
    if (wrote) {
      lastHeartbeatFrames = info.frames;
      lastHeartbeatMs = nowMs;
      frameMsSum = 0;
      frameMsMax = 0;
      frameMsCount = 0;
    }
  } catch {
    // Diagnóstico nunca pode derrubar o loop.
  }
}
diagTick();

if (typeof addEventListener === 'function') {
  addEventListener('touchstart', (e) => {
    try {
      const touch = e.touches && e.touches[0];
      if (!touch) return;
      const cx = (touch.clientX / (screen.width || 1280)) * 1280;
      const cy = (touch.clientY / (screen.height || 720)) * 720;
      app.handlePointerTap(cx, cy);
    } catch (err) {
      logLoopErrorOnce('touch', err);
    }
  });
}

// ---------------------------------------------------------------------------
// Loop blindado: um erro em update/render NUNCA mata o jogo (antes, qualquer
// exceção impedia o reagendamento do rAF e a tela congelava/fechava).
// - try/catch separados em update e render; rAF sempre reagendado (finally).
// - Após 120 erros de render seguidos (~2s), para de renderizar mas mantém
//   update/input rodando (dá para sair pelo HOME sem travar o console).
// - Erros vão para o MESMO log único na pasta do jogo (v1.1.7).
// ---------------------------------------------------------------------------
function logLoopErrorOnce(phase, err) {
  diagErrorCount++;
  try {
    const stack = err && err.stack ? String(err.stack).split('\n').slice(0, 6).join('\n') : '';
    diagLog.note(`erro em ${phase}: ${err && err.message ? err.message : err}${stack ? `\n${stack}` : ''}`);
  } catch { /* best-effort: log nunca derruba o loop */ }
}

let lastTs = performance.now();
let consecutiveRenderErrors = 0;
let renderDisabled = false;
// Teto de desenho de ~30 fps no Switch (decisão do dono, 26/12/2026):
// é um jogo de tabuleiro com pouca animação; desenhar a 60 fps só saturava
// o raster e travava o aparelho. O input/update continua a cada frame do
// rAF (controle responsivo) e as animações continuam existindo — só são
// desenhadas 30 vezes por segundo. Tolerância de 2ms para casar com o
// vsync de 60 Hz (frames em 0/16,7/33,3ms) sem pular para 20 fps.
const TARGET_RENDER_FPS = 30;
const RENDER_INTERVAL_MS = 1000 / TARGET_RENDER_FPS;
let lastRenderAt = -Infinity;

// Array de pads reutilizado entre frames (sem Array.from/filter por frame).
const padsBuffer = [];
function readPads() {
  try {
    if (typeof navigator === 'undefined' || !navigator.getGamepads) {
      padsBuffer.length = 0;
      return padsBuffer;
    }
    const raw = navigator.getGamepads();
    if (!raw) {
      padsBuffer.length = 0;
      return padsBuffer;
    }
    padsBuffer.length = raw.length;
    for (let i = 0; i < raw.length; i++) {
      padsBuffer[i] = raw[i];
    }
    return padsBuffer;
  } catch {
    padsBuffer.length = 0;
    return padsBuffer;
  }
}

let cachedScreenW = 0;
let cachedScreenH = 0;
let cachedScaleX = 1;
let cachedScaleY = 1;
// Desenho sob demanda (v1.1.2): só redesenha quando a chave do frame muda
// (animação quantizada a 100ms; 250ms na emergência). Frame idêntico não
// aloca nada nativo — era ~70 MiB por frame repetido no log real.
let lastRenderedFrameKey = null;
let firstFrameLogged = false;
// Bissecao por camada (v1.1.4): nos primeiros desenhos e no primeiro de
// cada tela, amostra a memoria entre fundo/tela/overlay/diag para o log
// apontar qual camada acumula. Depois disso, so o heartbeat.
let drawCount = 0;
let lastFullRenders = 0;
let lastGcHitCount = 0;
const layerLoggedScreens = new Set();
function nativeHeapMiB() {
  const usage = diagMemoryUsage();
  return usage && typeof usage.nativeHeapUsed === 'number'
    ? usage.nativeHeapUsed / 1048576
    : null;
}
function fmtDeltaMiB(delta) {
  if (delta === null || !Number.isFinite(delta)) return '?';
  const rounded = Math.round(delta * 10) / 10;
  return `${rounded >= 0 ? '+' : ''}${rounded}MiB`;
}

function loop(now) {
  try {
    const rawDt = (now - lastTs) / 1000;
    lastTs = now;
    const dt = Number.isFinite(rawDt) ? Math.min(Math.max(rawDt, 0), 0.1) : 0.016;
    try {
      app.update(dt, readPads());
    } catch (err) {
      logLoopErrorOnce('update', err);
    }
    diagTick();

    const frameKey = renderDisabled ? null : app.renderFrameKey();
    if (!renderDisabled && frameKey !== lastRenderedFrameKey
      && now - lastRenderAt >= RENDER_INTERVAL_MS - 2) {
      lastRenderAt = now;
      lastRenderedFrameKey = frameKey;
      const screenW = screen.width || 1280;
      const screenH = screen.height || 720;
      if (screenW !== cachedScreenW || screenH !== cachedScreenH) {
        cachedScreenW = screenW;
        cachedScreenH = screenH;
        cachedScaleX = screenW / 1280;
        cachedScaleY = screenH / 720;
      }
      const renderStartedAt = performance.now();
      drawCount++;
      const drawInfo = app.getDiagnostics();
      const screenName = drawInfo.overlay
        ? `${drawInfo.phase}+${drawInfo.overlay}`
        : drawInfo.phase;
      const wantLayers = drawCount <= 24 || !layerLoggedScreens.has(screenName);
      const drawStartMiB = wantLayers ? nativeHeapMiB() : null;
      let layerLastMiB = drawStartMiB;
      const layerParts = [];
      const renderHooks = wantLayers
        ? {
          onLayer: (name) => {
            const nowMiB = nativeHeapMiB();
            if (nowMiB !== null && layerLastMiB !== null) {
              layerParts.push(`${name}=${fmtDeltaMiB(nowMiB - layerLastMiB)}`);
            }
            layerLastMiB = nowMiB;
          },
        }
        : null;
      try {
        ctx.save();
        try {
          ctx.scale(cachedScaleX, cachedScaleY);
          app.render(ctx, renderHooks);
        } finally {
          ctx.restore();
        }
        if (wantLayers) {
          layerLoggedScreens.add(screenName);
          const drawEndMiB = nativeHeapMiB();
          diagLog.note(
            `desenho#${drawCount} tela=${screenName} `
            + `delta=${drawStartMiB !== null && drawEndMiB !== null ? fmtDeltaMiB(drawEndMiB - drawStartMiB) : '?'} `
            + `camadas ${layerParts.join(' ') || '(sem amostra)'} `
            + `cache=${app.getDiagnostics().cache}`,
          );
        }
        consecutiveRenderErrors = 0;
        // v1.1.6: GC logo apos cada desenho completo (miss do cache) e a
        // cada 20 hits — objetos nativos mortos so caem na coleta.
        const cacheStats = app.getScreenCacheStats();
        if (cacheStats.fullRenders !== lastFullRenders
          || cacheStats.hits - lastGcHitCount >= 20) {
          lastFullRenders = cacheStats.fullRenders;
          lastGcHitCount = cacheStats.hits;
          forceGc(now, nativeHeapMiB() === null ? null : nativeHeapMiB() * 1048576);
        }
        if (!firstFrameLogged) {
          firstFrameLogged = true;
          diagLog.boot(bootElapsedMs(), 'primeiro frame desenhado', diagMemoryText());
        }
      } catch (err) {
        consecutiveRenderErrors++;
        logLoopErrorOnce('render', err);
        if (consecutiveRenderErrors >= MAX_CONSECUTIVE_RENDER_ERRORS) {
          renderDisabled = true;
        }
      } finally {
        const renderMs = performance.now() - renderStartedAt;
        frameMsSum += renderMs;
        if (renderMs > frameMsMax) frameMsMax = renderMs;
        frameMsCount++;
      }
    }
  } finally {
    requestAnimationFrame(loop);
  }
}

requestAnimationFrame(loop);

})();
