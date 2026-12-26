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

  toggleFamilyMember(familyIdx) {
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
    if (familyIdx < 0 || familyIdx >= this._familyPool.length) return;
    const cleaned = String(name || '').trim().slice(0, 14);
    this._familyPool[familyIdx].name = cleaned || FAMILY_ROSTER[familyIdx] || `Primo ${familyIdx + 1}`;
    if (this.state.phase === STATES.SETUP || this.state.phase === STATES.TITLE) {
      this._syncSetupPlayers();
    }
  }

  toggleFamilyBot(familyIdx) {
    if (familyIdx < 0 || familyIdx >= this._familyPool.length) return;
    this._familyPool[familyIdx].isBot = !this._familyPool[familyIdx].isBot;
    if (this.state.phase === STATES.SETUP || this.state.phase === STATES.TITLE) {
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
    if (Array.isArray(saved.familyNames)) {
      saved.familyNames.slice(0, this._familyPool.length).forEach((name, idx) => {
        if (typeof name === 'string' && name.trim()) {
          this._familyPool[idx].name = name.trim().slice(0, 14);
        }
      });
    } else if (Array.isArray(saved.names)) {
      saved.names.slice(0, 10).forEach((name, idx) => {
        if (typeof name === 'string' && name.trim() && this._familyPool[idx]) {
          this._familyPool[idx].name = name.trim().slice(0, 14);
        }
      });
    }
    if (Array.isArray(saved.familyBots)) {
      saved.familyBots.slice(0, this._familyPool.length).forEach((flag, idx) => {
        this._familyPool[idx].isBot = Boolean(flag);
      });
    } else if (Array.isArray(saved.bots)) {
      saved.bots.slice(0, 10).forEach((flag, idx) => {
        if (this._familyPool[idx]) this._familyPool[idx].isBot = Boolean(flag);
      });
    }
    if (Array.isArray(saved.selectedFamilyIndices)) {
      const valid = saved.selectedFamilyIndices
        .filter((i) => Number.isInteger(i) && i >= 0 && i < this._familyPool.length);
      if (valid.length >= 5 && valid.length <= 10) {
        this._selectedFamilyIndices = Array.from(new Set(valid));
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
    if (!snapshot || typeof snapshot !== 'object') return false;
    if (!Array.isArray(snapshot.players) || snapshot.players.length < 5 || snapshot.players.length > 10) return false;
    if (!Object.values(STATES).includes(snapshot.phase)) return false;
    const restored = JSON.parse(JSON.stringify(snapshot));
    restored.revealCardOpen = false;
    if (restored.missionTurn) {
      restored.missionTurn.terminalOpen = false;
      restored.missionTurn.selectedCard = null;
      restored.missionTurn.awaitingConfirm = false;
    }
    this.state = {
      ...this.state,
      ...restored,
      config: { ...this.state.config, ...(restored.config || {}) },
    };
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
    const cfg = this.state.config;
    if (patch.playerCount !== undefined) {
      this._adjustSelectedIndicesToCount(patch.playerCount);
    }
    if (patch.mode === MODES.CLASSIC || patch.mode === MODES.COMPLETE) {
      cfg.mode = patch.mode;
    }
    if (patch.roleOptions) {
      cfg.roleOptions = { ...cfg.roleOptions, ...patch.roleOptions };
    }
    if (patch.voteMode === VOTE_MODES.ROOM_QUICK || patch.voteMode === VOTE_MODES.SECRET_PASS) {
      cfg.voteMode = patch.voteMode;
    }
    if (patch.revealMode === REVEAL_MODES.DIGITAL_PASS || patch.revealMode === REVEAL_MODES.TABLE_EYES_CLOSED) {
      cfg.revealMode = patch.revealMode;
    }
    if (Object.values(CONTROL_MODES).includes(patch.controlMode)) {
      cfg.controlMode = patch.controlMode;
    }
    if (patch.discussionSeconds !== undefined) {
      cfg.discussionSeconds = patch.discussionSeconds;
    }
    if (patch.mediatorMode !== undefined) {
      cfg.mediatorMode = Boolean(patch.mediatorMode);
    }
    if (patch.graphicsQuality === 'HIGH' || patch.graphicsQuality === 'PERFORMANCE') {
      cfg.graphicsQuality = patch.graphicsQuality;
    }
    if (typeof patch.audioVolume === 'number') {
      cfg.audioVolume = Math.max(0, Math.min(1, patch.audioVolume));
    }
    if (patch.rumbleEnabled !== undefined) {
      cfg.rumbleEnabled = Boolean(patch.rumbleEnabled);
    }
    if (typeof patch.updateServerUrl === 'string') {
      cfg.updateServerUrl = patch.updateServerUrl.trim().slice(0, 64);
    }
    this._syncSetupPlayers(preferredRoleKey);
  }

  setPlayerCount(count) {
    this.updateConfig({ playerCount: count });
  }

  setPlayer(seatIndex, patch = {}) {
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
    if (this.state.phase === STATES.SETUP || this.state.phase === STATES.TITLE) {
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

    const assigned = assignRoles(basePlayers, cfg.mode, cfg.roleOptions, this._rng);
    const firstLeader = Math.floor(this._rng() * assigned.length);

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
    this.state.nightNarration = {
      active: false,
      steps: buildNightNarrationSteps(cfg.mode, cfg.roleOptions),
      stepIndex: 0,
    };

    if (cfg.revealMode === REVEAL_MODES.TABLE_EYES_CLOSED && humanIds.length > 0) {
      // Guided classic table ritual (great with physical cards or post-reveal)
      for (const p of assigned) p.hasSeenRole = true;
      this.state.nightNarration.active = true;
      this.state.phase = STATES.ROLE_REVEAL;
    } else if (humanIds.length === 0) {
      this.state.phase = STATES.TEAM_PROPOSAL;
    } else {
      this.state.phase = STATES.ROLE_REVEAL;
    }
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
      this.state.phase = STATES.TEAM_PROPOSAL;
      this.state.proposedTeam = [];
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

    return scores;
  }

  proposeTeam(botPlayer, gameState) {
    const { teamSize } = getMissionConfig(gameState.players.length, gameState.missionIndex);
    const scores = this.computeSuspicionScores(botPlayer, gameState);

    if (botPlayer.faction === FACTIONS.SPY) {
      const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
      const knownAllies = new Set(knowledge.knownPlayers.map((k) => k.id));
      const picked = [botPlayer.id];
      const others = gameState.players
        .filter((p) => p.id !== botPlayer.id)
        .map((p) => ({
          id: p.id,
          // Prefer low-suspicion resistance teammates so the team passes vote, plus at most 1 ally when 2 fails needed
          weight: (knownAllies.has(p.id) ? 0.65 : 0.2) + (scores.get(p.id) ?? 0.25) * 0.4 + this._rng() * 0.25,
        }))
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
      const hasSpyOnTeam = team.some((id) => spyTeamIds.has(id));
      if (hasSpyOnTeam) return true;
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

  executeMission(botPlayer, gameState, alreadyPlannedSabotages = 0) {
    if (botPlayer.faction === FACTIONS.RESISTANCE) {
      return MISSION_CARDS.SUCCESS;
    }

    const { failsRequired } = getMissionConfig(gameState.players.length, gameState.missionIndex);

    // If another spy already covered the required sabotages, play Success to avoid revealing both spies
    if (alreadyPlannedSabotages >= failsRequired) {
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

    // Score which Resistance player most consistently rejected Spy-tainted teams
    const spyIds = new Set(gameState.players.filter((p) => p.faction === FACTIONS.SPY).map((p) => p.id));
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

  unlock() {
    if (this._ctx) {
      if (this._ctx.state === 'suspended' && typeof this._ctx.resume === 'function') {
        this._ctx.resume().catch(() => {});
      }
      return;
    }
    const AudioCtx = globalThis.AudioContext || globalThis.webkitAudioContext;
    if (!AudioCtx) return;
    try {
      this._ctx = new AudioCtx();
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
    try {
      const src = this._ctx.createBufferSource();
      const gain = this._ctx.createGain();
      gain.gain.value = this.volume;
      src.buffer = buffer;
      src.connect(gain);
      gain.connect(this._ctx.destination);
      src.start(0);
    } catch {
      // Graceful silent fallback if audio output is restricted.
    }
  }

  vibrate(ms = 40) {
    if (!this.rumbleEnabled) return;
    try {
      const pads = typeof navigator !== 'undefined' && navigator.getGamepads ? navigator.getGamepads() : [];
      for (const pad of pads || []) {
        if (pad && pad.vibrationActuator && typeof pad.vibrationActuator.playEffect === 'function') {
          pad.vibrationActuator.playEffect('dual-rumble', {
            duration: ms,
            strongMagnitude: 0.35,
            weakMagnitude: 0.25,
          }).catch(() => {});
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
  DISPLAY_FONT: '"Bahnschrift", "DIN Alternate", "Rajdhani", "Liberation Sans", "DejaVu Sans", system-ui, sans-serif',
  FONT_FAMILY: '"Segoe UI", "Inter", "Liberation Sans", "DejaVu Sans", system-ui, -apple-system, sans-serif',
});

function font(size, weight = '700') {
  return `${weight} ${size}px ${THEME.FONT_FAMILY}`;
}

function displayFont(size, weight = '800') {
  return `${weight} ${size}px ${THEME.DISPLAY_FONT}`;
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
    if (this.shakeTimer <= 0) return { x: 0, y: 0 };
    const ratio = this.shakeTimer / this.shakeDuration;
    const amp = this.shakeIntensity * ratio;
    return {
      x: Math.sin(this.time * 75) * amp,
      y: Math.cos(this.time * 63) * amp * 0.7,
    };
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
    for (const ring of this.rings) {
      const t = easeOutCubic(ring.age / ring.duration);
      ctx.save();
      ctx.globalAlpha = Math.max(0, (1 - t) * 0.65);
      ctx.strokeStyle = ring.color;
      ctx.lineWidth = Math.max(1.5, 5 * (1 - t));
      ctx.beginPath();
      ctx.arc(ring.x, ring.y, 18 + ring.maxRadius * t, 0, Math.PI * 2);
      ctx.stroke();
      ctx.restore();
    }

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
  }

  loadAll(baseUrl = '', dataUrlMap = null) {
    if (typeof globalThis.Image === 'undefined') return;
    for (const key of SPRITE_KEYS) {
      const src = dataUrlMap && dataUrlMap[key]
        ? dataUrlMap[key]
        : baseUrl
          ? `${baseUrl.replace(/\/$/, '')}/${key}.png`
          : null;
      if (!src) continue;
      try {
        const img = new globalThis.Image();
        img.onload = () => {
          this._images.set(key, img);
        };
        img.onerror = () => {
          // Vector fallback stays active seamlessly.
        };
        img.src = src;
      } catch {
        // Ignore and keep vector fallback.
      }
    }
  }

  draw(ctx, key, x, y, size) {
    const img = this._images.get(key);
    if (img && img.width > 0) {
      ctx.drawImage(img, x, y, size, size);
      return;
    }
    this._drawVectorFallback(ctx, key, x + size / 2, y + size / 2, size * 0.44);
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

function drawRoundedRect(ctx, x, y, w, h, r = 12, fill = null, stroke = null, lineWidth = 2) {
  const radius = Math.min(r, w / 2, h / 2);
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
  if (fill) {
    ctx.fillStyle = fill;
    ctx.fill();
  }
  if (stroke) {
    ctx.strokeStyle = stroke;
    ctx.lineWidth = lineWidth;
    ctx.stroke();
  }
}

function drawBackground(ctx, animator, highQuality = true) {
  // Rich midnight obsidian gradient (no generic wireframe grid)
  const bgGrad = ctx.createLinearGradient(0, 0, 0, THEME.HEIGHT);
  bgGrad.addColorStop(0, '#070B14');
  bgGrad.addColorStop(0.55, '#05070D');
  bgGrad.addColorStop(1, '#090D18');
  ctx.fillStyle = bgGrad;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  ctx.save();
  // Subtle stage atmospheric lighting (Resistance Cyan Left / Spy Crimson Right)
  const gLeft = ctx.createRadialGradient(160, 110, 20, 160, 110, 420);
  gLeft.addColorStop(0, 'rgba(14, 165, 233, 0.13)');
  gLeft.addColorStop(1, 'rgba(14, 165, 233, 0)');
  ctx.fillStyle = gLeft;
  ctx.fillRect(0, 0, 620, 480);

  const gRight = ctx.createRadialGradient(1120, 110, 20, 1120, 110, 420);
  gRight.addColorStop(0, 'rgba(239, 68, 68, 0.13)');
  gRight.addColorStop(1, 'rgba(239, 68, 68, 0)');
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

    if (animator && animator.ambientDots) {
      for (const dot of animator.ambientDots) {
        ctx.fillStyle = dot.color;
        ctx.beginPath();
        ctx.arc(dot.x, dot.y, dot.r, 0, Math.PI * 2);
        ctx.fill();
      }
    }
  }
  ctx.restore();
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

  const headerGrad = ctx.createLinearGradient(0, y, 0, y + h);
  headerGrad.addColorStop(0, '#101828');
  headerGrad.addColorStop(1, '#0A0F1A');
  drawRoundedRect(ctx, safe.left, y, safe.width, h, 16, headerGrad, THEME.COLORS.cardBorder, 2);

  // Subtle top highlight rim
  ctx.fillStyle = THEME.COLORS.cardRim;
  ctx.fillRect(safe.left + 16, y + 1, safe.width - 32, 1.5);

  // Left score: Resistance
  drawRoundedRect(ctx, safe.left + 16, y + 12, 214, 54, 12, THEME.COLORS.resistanceDeep, THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.commander;
  ctx.font = displayFont(14, '800');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('RESISTÊNCIA', safe.left + 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = displayFont(32, '900');
  ctx.textAlign = 'right';
  ctx.fillText(String(gameState.resistanceScore), safe.left + 212, y + 40);

  // Right score: Spies
  const rightBoxX = safe.right - 230;
  drawRoundedRect(ctx, rightBoxX, y + 12, 214, 54, 12, THEME.COLORS.spyDeep, THEME.COLORS.spy, 2);
  ctx.fillStyle = '#FCA5A5';
  ctx.font = displayFont(14, '800');
  ctx.textAlign = 'right';
  ctx.fillText('ESPIÕES', safe.right - 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = displayFont(32, '900');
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

    ctx.save();
    if (isCurrent) {
      ctx.shadowColor = THEME.COLORS.focus;
      ctx.shadowBlur = 14;
    }
    ctx.beginPath();
    ctx.arc(mx, medY, rad, 0, Math.PI * 2);
    ctx.fillStyle = fill;
    ctx.fill();
    ctx.lineWidth = isCurrent ? 3.5 : 2.5;
    ctx.strokeStyle = stroke;
    ctx.stroke();
    ctx.restore();

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = displayFont(22, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(String(tableRow.missions[i]), mx, medY + 1);

    if (tableRow.failsRequired[i] >= 2) {
      drawRoundedRect(ctx, mx - 46, y + 3, 92, 16, 5, '#7C2D12', '#F97316', 1.5);
      ctx.fillStyle = '#FFEDD5';
      ctx.font = font(9, '800');
      ctx.fillText('2 SABOTAGENS', mx, y + 11);
    }
  }

  // Bottom sub-bar inside header: Rejections Track + Mode + Discussion Timer
  const trackY = y + 90;
  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(12, '700');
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
  ctx.font = displayFont(14, '700');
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
    ctx.font = displayFont(14, '800');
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

  // Elevated layered card fill
  const cardGrad = ctx.createLinearGradient(0, rect.y, 0, rect.y + rect.h);
  if (revealRole && player.role && ROLE_META[player.role]) {
    cardGrad.addColorStop(0, player.faction === FACTIONS.SPY ? '#4A101B' : '#0E3556');
    cardGrad.addColorStop(1, player.faction === FACTIONS.SPY ? '#29070E' : '#061B2E');
  } else if (focused) {
    cardGrad.addColorStop(0, '#1D2C46');
    cardGrad.addColorStop(1, '#121B2E');
  } else {
    cardGrad.addColorStop(0, THEME.COLORS.cardBgTop);
    cardGrad.addColorStop(1, THEME.COLORS.cardBg);
  }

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
    ctx.shadowColor = THEME.COLORS.focusGlow;
    ctx.shadowBlur = 18;
  }
  drawRoundedRect(ctx, rect.x, rect.y, rect.w, rect.h, 14, cardGrad, stroke, lw);
  ctx.shadowBlur = 0;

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
    ctx.font = displayFont(26, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const initial = (player.name || '?').trim().charAt(0).toUpperCase();
    ctx.fillText(initial, cx, avY + 1);
  }

  // Bot or Controller Pad badge (P1..P8)
  if (player.isBot) {
    drawRoundedRect(ctx, rect.x + 10, rect.y + 12, 42, 20, 6, '#1E293B', '#64748B', 1.5);
    ctx.fillStyle = '#CBD5E1';
    ctx.font = font(10, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('CPU', rect.x + 31, rect.y + 22);
  } else if (padBadge) {
    drawRoundedRect(ctx, rect.x + 10, rect.y + 12, 40, 20, 6, '#0F2A44', THEME.COLORS.commander, 1.5);
    ctx.fillStyle = THEME.COLORS.commander;
    ctx.font = font(10, '900');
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
    ctx.font = font(10, '900');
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
    ctx.font = font(13, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(player.lastVote ? '✓' : '✕', rect.x + rect.w - 20, rect.y + 23);
  }

  // Player Name
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = displayFont(21, '800');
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
      ctx.font = font(10, '900');
      ctx.fillText(`M${m + 1}`, px + pillW / 2, trailY + 9.5);
    }
  }

  // Bottom status tag (selected on mission / active vote / revealed role)
  if (revealRole && player.role && ROLE_META[player.role]) {
    const meta = ROLE_META[player.role];
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, 'rgba(5,7,12,0.75)', meta.color, 1.5);
    ctx.fillStyle = meta.color;
    ctx.font = displayFont(13, '800');
    ctx.fillText(meta.shortName.toUpperCase(), cx, rect.y + rect.h - 24);
  } else if (voteState !== null) {
    const bg = voteState ? '#14532D' : '#7F1D1D';
    const fg = voteState ? '#86EFAC' : '#FCA5A5';
    const label = voteState ? '✓ APROVAR' : '✕ REJEITAR';
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, bg, fg, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = displayFont(13, '800');
    ctx.fillText(label, cx, rect.y + rect.h - 24);
  } else if (selected) {
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, THEME.COLORS.resistance, '#BAE6FD', 1.5);
    ctx.fillStyle = '#05070C';
    ctx.font = displayFont(13, '900');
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

function drawControlBar(ctx, hints = []) {
  const safe = THEME.SAFE;
  const barY = 626;
  const barH = 54;
  const grad = ctx.createLinearGradient(0, barY, 0, barY + barH);
  grad.addColorStop(0, '#101828');
  grad.addColorStop(1, '#080C15');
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
    ctx.font = displayFont(13, '900');
    ctx.textAlign = 'center';
    ctx.fillText(btnText, cursorX + pillW / 2, cy + 0.5);

    cursorX += pillW + 8;
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(14, '700');
    ctx.textAlign = 'left';
    ctx.fillText(item.label, cursorX, cy + 0.5);

    const textW = ctx.measureText(item.label).width || item.label.length * 8;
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
  ctx.font = displayFont(30, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('A', cx, cy);

  if (label) {
    ctx.fillStyle = color;
    ctx.font = font(18, '700');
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
  ctx.font = displayFont(16, '800');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(
    isIpMode ? 'IP DO COMPUTADOR (EX: 192.168.1.25:8787)' : `EDITAR NOME: ${kbState.targetName || ''}`,
    px + 30,
    py + 34,
  );

  drawRoundedRect(ctx, px + 30, py + 58, panelW - 60, 56, 12, '#05070C', THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = displayFont(28, '800');
  ctx.fillText(`${kbState.value || ''}_`, px + 48, py + 87);

  ctx.fillStyle = THEME.COLORS.textMuted;
  ctx.font = font(14, '600');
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
      ctx.font = displayFont(keyLabel.length > 2 ? 15 : 22, '800');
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
  ctx.font = displayFont(22, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VS', cx, 153);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = displayFont(68, '900');
  ctx.fillText('THE RESISTANCE', cx, 264);

  ctx.fillStyle = THEME.COLORS.commander;
  ctx.font = displayFont(19, '700');
  ctx.fillText('EDIÇÃO NINTENDO SWITCH OLED  •  5 A 10 JOGADORES  •  60 FPS', cx, 312);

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
    { id: 'updates', label: `ATUALIZAÇÕES (PC -> SWITCH)  •  v${ui.appVersion || '1.0.0'}`, sub: 'Baixe novas versões e temas direto do seu computador pelo Wi-Fi', color: '#0E7490' },
  );

  const bh = buttons.length >= 4 ? 66 : 78;
  const gap = buttons.length >= 4 ? 12 : 16;
  const startY = buttons.length >= 4 ? 326 : 344;

  buttons.forEach((btn, idx) => {
    const focused = ui.titleFocus === idx;
    const bw = 640;
    const bx = cx - bw / 2;
    const by = startY + idx * (bh + gap);

    ctx.save();
    if (focused) {
      ctx.shadowColor = THEME.COLORS.focusGlow;
      ctx.shadowBlur = 18;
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
    ctx.restore();

    ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
    ctx.font = displayFont(buttons.length >= 4 ? 21 : 24, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(btn.label, cx, by + bh * 0.37);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(13, '600');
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
  ctx.font = displayFont(23, '900');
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
    ctx.font = displayFont(15, '800');
    ctx.textAlign = 'center';
    ctx.fillText(label, tx + tw / 2, ty + 23);
    hitBoxes.push({ x: tx, y: ty, w: tw, h: 44, onTap: () => ui.onSetupTabTap(idx) });
  });

  const startX = safe.right - 170;
  const startY = safe.top + 14;
  drawRoundedRect(ctx, startX, startY, 154, 44, 10, THEME.COLORS.approve, '#86EFAC', 2);
  ctx.fillStyle = '#05070C';
  ctx.font = displayFont(15, '900');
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
    ctx.font = displayFont(17, '800');
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, textStartX, ry + 22);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(13, '500');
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
    ctx.font = displayFont(15, '800');
    ctx.textAlign = 'center';
    ctx.fillText(row.value, bx + badgeW / 2, ry + 32);
    ctx.restore();

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });

  if (cfg.roleWarnings && cfg.roleWarnings.length > 0) {
    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(14, '700');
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
  ctx.font = font(14, '600');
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
    ctx.font = displayFont(16, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText((member.name || '?').charAt(0).toUpperCase(), px + 28, py + cardH / 2 + 1);
    ctx.restore();

    ctx.fillStyle = isSelected ? THEME.COLORS.textPrimary : THEME.COLORS.textMuted;
    ctx.font = displayFont(19, '800');
    ctx.textAlign = 'left';
    ctx.fillText(member.name, px + 56, py + 23);

    ctx.fillStyle = isSelected ? THEME.COLORS.commander : '#475569';
    ctx.font = font(12, '700');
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
      ctx.font = font(12, '800');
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
      label: 'GRÁFICOS (60 FPS SWITCH 1 & OLED)',
      value: cfg.graphicsQuality === 'HIGH' ? 'ALTO (BRILHOS + PARTÍCULAS)' : 'DESEMPENHO (ULTRA LEVE)',
      sub: 'Ambos rodam a 60 fps cravados; modo Desempenho desliga brilhos extras no Switch V1/Applet.',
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
    ctx.font = displayFont(16, '800');
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, x + 18, ry + 20);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(12.5, '500');
    ctx.fillText(row.sub, x + 18, ry + 41);

    drawRoundedRect(ctx, x + w - 384, ry + 11, 368, 36, 8, 'rgba(14,165,233,0.16)', THEME.COLORS.commander, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = displayFont(13.5, '800');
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
    ctx.font = displayFont(15, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`${step.badge}  (${nar.stepIndex + 1}/${nar.steps.length})`, cx, safe.top + 47);

    // Emblem
    sprites.draw(ctx, step.spriteKey, cx - 68, safe.top + 88, 136);

    // Giant readable narration headline
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = displayFont(34, '900');
    ctx.fillText(step.title, cx, safe.top + 266);

    // Script box for mediator / host to read aloud
    drawRoundedRect(ctx, safe.left + 90, safe.top + 306, safe.width - 180, 120, 16, '#121A2A', '#243247', 2);
    ctx.fillStyle = '#E2E8F0';
    ctx.font = font(21, '600');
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
    ctx.font = displayFont(19, '900');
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
    ctx.font = displayFont(14, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(progressText, cx, safe.top + 46);

    ctx.beginPath();
    ctx.arc(cx, 168, 44, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    ctx.font = displayFont(40, '900');
    ctx.fillText(player.name.charAt(0).toUpperCase(), cx, 170);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = displayFont(20, '700');
    const promptLine = gameState.config.mediatorMode
      ? 'MEDIADOR: ENTREGUE O CONTROLE APENAS PARA'
      : 'PASSE O CONTROLE PARA';
    ctx.fillText(promptLine, cx, 244);

    ctx.fillStyle = avColor;
    ctx.font = displayFont(56, '900');
    ctx.fillText(player.name.toUpperCase(), cx, 304);

    drawRoundedRect(ctx, cx - 350, 346, 700, 48, 12, '#1F1215', '#EF4444', 1.5);
    ctx.fillStyle = '#FECACA';
    ctx.font = font(18, '700');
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
  ctx.font = displayFont(16, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(isSpy ? 'FACÇÃO: ESPIÕES (VERMELHO)' : 'FACÇÃO: A RESISTÊNCIA (AZUL)', cx, safe.top + 51);

  sprites.draw(ctx, meta.spriteKey, cx - 64, safe.top + 84, 128);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = displayFont(42, '900');
  ctx.fillText(meta.name.toUpperCase(), cx, safe.top + 244);

  ctx.fillStyle = '#E2E8F0';
  ctx.font = font(18, '600');
  ctx.fillText(meta.summary, cx, safe.top + 284);

  const kX = safe.left + 120;
  const kY = safe.top + 318;
  const kW = safe.width - 240;
  const kH = 178;
  drawRoundedRect(ctx, kX, kY, kW, kH, 14, 'rgba(5, 7, 12, 0.78)', accent, 2);

  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = displayFont(15, '900');
  ctx.fillText(knowledge.headline, cx, kY + 28);

  if (knowledge.knownPlayers.length > 0) {
    const chipW = Math.min(240, Math.floor((kW - 60) / knowledge.knownPlayers.length) - 12);
    const totalW = knowledge.knownPlayers.length * chipW + (knowledge.knownPlayers.length - 1) * 14;
    let startChipX = cx - totalW / 2;
    for (const kp of knowledge.knownPlayers) {
      drawRoundedRect(ctx, startChipX, kY + 52, chipW, 64, 10, '#111827', kp.color, 2);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = displayFont(22, '800');
      ctx.fillText(kp.name, startChipX + chipW / 2, kY + 75);
      ctx.fillStyle = kp.color;
      ctx.font = font(11, '800');
      ctx.fillText(kp.label, startChipX + chipW / 2, kY + 100);
      startChipX += chipW + 14;
    }
  } else {
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(20, '700');
    ctx.fillText('Nenhum outro agente revelado para você.', cx, kY + 86);
  }

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(15, '600');
  ctx.fillText(knowledge.note, cx, kY + 148);

  const btnW = 420;
  const btnX = cx - btnW / 2;
  const btnY = safe.top + 510;
  drawRoundedRect(ctx, btnX, btnY, btnW, 48, 12, THEME.COLORS.focus, '#FEF08A', 2);
  ctx.fillStyle = '#05070C';
  ctx.font = displayFont(18, '900');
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
    if ((ctx.measureText(test).width || test.length * 10) > maxWidth && line) {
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
  ctx.font = displayFont(14, '800');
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
    ctx.font = displayFont(42, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(res.approved ? '✓ EQUIPE APROVADA!' : '✕ EQUIPE REJEITADA!', cx, by + 50);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(19, '700');
    const detail = res.approved
      ? `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar — Hora da Missão!`
      : `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar (Empate rejeita) — Rejeições: ${gameState.consecutiveRejections}/5`;
    ctx.fillText(detail, cx, by + 98);

    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = displayFont(16, '800');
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
    ctx.font = displayFont(22, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join('  •  ');
    ctx.fillText(`EQUIPE PROPOSTA: ${teamNames}`, cx, 246);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = displayFont(24, '800');
    ctx.fillText('PREPAREM O JOINHA: PARA CIMA (APROVAR) OU PARA BAIXO (REJEITAR)!', cx, 298);

    ctx.save();
    ctx.translate(cx, 424);
    ctx.scale(pulse, pulse);
    ctx.fillStyle = num <= 1 ? THEME.COLORS.approve : THEME.COLORS.focus;
    ctx.font = displayFont(132, '900');
    ctx.fillText(String(num), 0, 0);
    ctx.restore();

    ctx.fillStyle = THEME.COLORS.textMuted;
    ctx.font = font(16, '600');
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
    ctx.font = displayFont(14, '800');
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
    ctx.font = displayFont(20, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('VOTO SECRETO — AGENTE CPU', cx, 320);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = displayFont(38, '900');
    ctx.fillText(`[CPU] ${voter.name.toUpperCase()} ESTÁ VOTANDO...`, cx, 384);
    drawControlBar(ctx, [{ button: 'CPU', label: 'Registrando voto secreto...' }]);
    return;
  }

  drawRoundedRect(ctx, safe.left + 80, 186, safe.width - 160, 412, 20, '#05070C', THEME.COLORS.cardBorder, 2);
  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = displayFont(18, '700');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VOTO SECRETO NO CONTROLE — DEMAIS JOGADORES DESVIEM O OLHAR', cx, 224);

  ctx.fillStyle = avColor;
  ctx.font = displayFont(42, '900');
  ctx.fillText(voter.name.toUpperCase(), cx, 276);

  const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join(' • ');
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(18, '600');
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
    ctx.font = displayFont(28, '900');
    ctx.fillText(c.label, cxCard + cw / 2, cyCard + ch / 2);
    hitBoxes.push({ x: cxCard, y: cyCard, w: cw, h: ch, onTap: () => ui.onSecretVoteTap(c.approve) });
  });

  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = font(16, '700');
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
    ctx.font = font(20, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`MISSÃO ${gameState.missionIndex + 1}  •  AGENTE ${gameState.missionCursor + 1} DE ${gameState.missionQueue.length}`, cx, 260);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(40, '900');
    ctx.fillText(`[CPU] ${agent.name.toUpperCase()} EXECUTANDO MISSÃO...`, cx, 330);
    drawControlBar(ctx, [{ button: 'CPU', label: 'Enviando decisão secreta...' }]);
    return;
  }

  if (!turn.terminalOpen) {
    // Anti-Leak Curtain before Mission Decision (requires Hold A — no instant tap bypass)
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#05070C', THEME.COLORS.resistance, 2);

    drawRoundedRect(ctx, cx - 220, safe.top + 28, 440, 36, 10, '#092B47', THEME.COLORS.resistance, 1.5);
    ctx.fillStyle = THEME.COLORS.commander;
    ctx.font = font(15, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`MISSÃO ${gameState.missionIndex + 1}  •  AGENTE ${gameState.missionCursor + 1} DE ${gameState.missionQueue.length}`, cx, safe.top + 47);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(20, '700');
    ctx.fillText(
      gameState.config.mediatorMode ? 'MEDIADOR: PASSE O CONTROLE APENAS PARA' : 'PASSE O CONTROLE PARA O AGENTE ESCALADO',
      cx,
      166,
    );

    ctx.fillStyle = avColor;
    ctx.font = font(56, '900');
    ctx.fillText(agent.name.toUpperCase(), cx, 232);

    drawRoundedRect(ctx, cx - 340, 286, 680, 48, 12, '#1F1215', '#EF4444', 1.5);
    ctx.fillStyle = '#FECACA';
    ctx.font = font(18, '700');
    ctx.fillText('[!] DEMAIS JOGADORES: DESVIEM O OLHAR ENQUANTO O AGENTE VOTA', cx, 311);

    const ratio = Math.min(1, ui.confirmHoldSeconds / 0.5);
    drawHoldRing(ctx, cx, 434, 52, ratio, 'Segure (A) por 0,5s para abrir o terminal da missão', THEME.COLORS.focus);

    drawControlBar(ctx, [{ button: 'A', label: 'Segure (0,5s) para Abrir Terminal' }]);
    return;
  }

  // Private Anti-Leak Decision Terminal (randomized left/right sides, neutral center cursor!)
  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#070B14', '#334155', 2);

  ctx.fillStyle = avColor;
  ctx.font = font(28, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(`TERMINAL CONFIDENCIAL — ${agent.name.toUpperCase()}`, cx, safe.top + 42);

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(16, '600');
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

    ctx.save();
    if (isSelected) {
      ctx.shadowColor = THEME.COLORS.focusGlow;
      ctx.shadowBlur = 24;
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
    ctx.restore();

    sprites.draw(ctx, isSuccess ? 'card_success' : 'card_sabotage', cardX + cw / 2 - 64, cardY + 34, 128);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(34, '900');
    ctx.fillText(isSuccess ? 'SUCESSO' : 'SABOTAGEM', cardX + cw / 2, cardY + 206);

    ctx.fillStyle = isConfirming ? THEME.COLORS.focus : THEME.COLORS.textSecondary;
    ctx.font = font(16, '700');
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
    ctx.font = font(16, '800');
    ctx.fillText(`[!] ${turn.warning}`, cx, 537);
  } else if (!turn.selectedCard) {
    drawRoundedRect(ctx, cx - 220, 512, 440, 44, 12, '#111827', THEME.COLORS.focus, 2);
    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(16, '800');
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
  ctx.font = font(28, '900');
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
      ctx.font = font(48, '900');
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
      ctx.font = font(20, '900');
      ctx.fillText(isSuccess ? 'SUCESSO' : 'SABOTAGEM', x + cardW / 2, cardY + 178);
    }
  });

  if (allRevealed) {
    const winRes = rev.outcome === FACTIONS.RESISTANCE;
    const bannerColor = winRes ? THEME.COLORS.resistance : THEME.COLORS.spy;
    drawRoundedRect(ctx, cx - 350, 520, 700, 66, 14, winRes ? '#092B47' : '#3E0B14', bannerColor, 3);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(24, '900');
    const title = winRes
      ? `✓ MISSÃO CUMPRIDA! (${rev.sabotageCount} sabotagem${rev.sabotageCount === 1 ? '' : 's'} / precisa ${rev.failsRequired})`
      : `✕ MISSÃO SABOTADA! (${rev.sabotageCount} sabotagem${rev.sabotageCount === 1 ? '' : 's'})`;
    ctx.fillText(title, cx, 554);
    hitBoxes.push({ x: cx - 350, y: 520, w: 700, h: 66, onTap: () => ui.onFinishMissionRevealTap() });
  } else {
    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(18, '700');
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
  ctx.font = font(14, '900');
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
  ctx.font = font(42, '900');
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
  ctx.font = font(18, '700');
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
  ctx.font = displayFont(26, '900');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('HISTÓRICO DE DEDUÇÃO E VOTOS', safe.left + 28, safe.top + 38);

  const perPage = 8;
  const totalPages = Math.max(1, Math.ceil(gameState.history.length / perPage));
  const page = Math.max(0, Math.min(ui.historyPage, totalPages - 1));

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(15, '700');
  ctx.textAlign = 'right';
  ctx.fillText(`Página ${page + 1} / ${totalPages}`, safe.right - 28, safe.top + 38);

  const headerY = safe.top + 82;
  ctx.fillStyle = '#94A3B8';
  ctx.font = font(13, '800');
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
    ctx.font = font(22, '700');
    ctx.textAlign = 'center';
    ctx.fillText('Nenhuma votação registrada ainda nesta partida.', THEME.WIDTH / 2, 340);
  } else {
    const slice = gameState.history.slice(page * perPage, (page + 1) * perPage);
    const nameOf = (id) => (gameState.players[id] ? gameState.players[id].name.slice(0, 8) : '?');

    slice.forEach((entry, idx) => {
      const ry = headerY + 46 + idx * 54;
      drawRoundedRect(ctx, safe.left + 20, ry - 20, safe.width - 40, 44, 8, idx % 2 === 0 ? '#121A2A' : '#0E1525', '#243247', 1);

      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = font(14, '800');
      ctx.textAlign = 'left';
      ctx.fillText(`M${entry.missionNumber}`, safe.left + 32, ry + 2);
      ctx.fillText(nameOf(entry.leaderId), safe.left + 114, ry + 2);

      ctx.fillStyle = THEME.COLORS.commander;
      ctx.font = font(13, '700');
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
      ctx.font = font(13, '900');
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
    ctx.font = displayFont(14, '900');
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
      ctx.font = font(16, '600');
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
      ctx.font = displayFont(17, '900');
      ctx.fillText(meta.name.toUpperCase(), bodyX + 70, ry + 23);
      ctx.fillStyle = THEME.COLORS.textSecondary;
      ctx.font = font(14, '600');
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
      ctx.font = displayFont(15, '800');
      ctx.fillText(k, bodyX + 18, ry + 25);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = font(15, '600');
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
      ctx.font = displayFont(14, '900');
      ctx.textAlign = 'center';
      ctx.fillText('JOGO PAUSADO • PARTIDA SALVA AUTOMATICAMENTE (PODE ATÉ SAIR PARA ALMOÇAR!)', THEME.WIDTH / 2, bodyY + 15);
    }

    const actions = [
      { id: 'resume', label: '► RETOMAR PARTIDA' },
      { id: 'volume', label: `[ÁUDIO] VOLUME: ${sfx?.muted ? 'MUDO (0%)' : `${volPct}%`}  (A) ALTERNAR` },
      { id: 'rumble', label: `[VIBRAÇÃO] RUMBLE: ${sfx?.rumbleEnabled ? 'LIGADO' : 'DESLIGADO'}` },
      { id: 'graphics', label: `[GRÁFICOS] QUALIDADE: ${cfg.graphicsQuality === 'HIGH' ? 'ALTO (60 FPS + BRILHO)' : 'DESEMPENHO (LEVE)'}` },
      { id: 'controls', label: `[CONTROLES] MODO: ${controlText}` },
      { id: 'setup', label: '[MESA] VOLTAR PARA A CONFIGURAÇÃO' },
      { id: 'title', label: '[INÍCIO] SALVAR E IR PARA TELA INICIAL' },
    ];
    actions.forEach((act, idx) => {
      const ry = bodyY + 42 + idx * 61;
      const focused = ui.pauseFocus === idx;
      drawRoundedRect(ctx, bodyX + 100, ry, safe.width - 264, 52, 11, focused ? '#192842' : '#121A2A', focused ? THEME.COLORS.focus : '#334155', focused ? 3 : 1.5);
      ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
      ctx.font = displayFont(17, '800');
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
    ctx.font = displayFont(20, '900');
    ctx.textAlign = 'left';
    ctx.fillText(`CENTRAL DE ATUALIZAÇÕES (PC -> SWITCH)  •  VERSÃO ATUAL: v${ui.appVersion || '1.0.0'}`, bodyX + 22, bodyY + 34);
    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(14, '600');
    ctx.fillText('No PC, rode "npm run update-server" na pasta do jogo, digite o IP exibido abaixo e atualize pelo Wi-Fi!', bodyX + 22, bodyY + 66);

    const rows = [
      {
        label: 'ENDEREÇO IP DO COMPUTADOR (WI-FI LOCAL)',
        value: cfg.updateServerUrl || '192.168.1.10:8787',
        hint: 'Pressione (A) para editar o IP do seu PC',
        accent: THEME.COLORS.focus,
      },
      {
        label: upd.busy ? 'CONECTANDO AO COMPUTADOR...' : 'VERIFICAR ATUALIZAÇÃO NO COMPUTADOR',
        value: upd.checked ? (upd.hasUpdate ? `NOVA v${upd.remoteVersion}!` : 'JÁ ESTÁ ATUALIZADO') : 'VERIFICAR AGORA',
        hint: 'Consulta http://<IP>/manifest.json na sua rede Wi-Fi',
        accent: THEME.COLORS.resistance,
      },
      {
        label: 'BAIXAR E INSTALAR NOVA VERSÃO NO SWITCH (.NRO)',
        value: upd.hasUpdate ? `INSTALAR v${upd.remoteVersion}` : 'AGUARDANDO VERIFICAÇÃO',
        hint: 'Valida cabeçalho NRO0 e grava direto em sdmc:/switch/the-resistance-switch.nro',
        accent: upd.hasUpdate ? THEME.COLORS.approve : '#475569',
      },
    ];

    rows.forEach((row, idx) => {
      const ry = bodyY + 116 + idx * 82;
      const focused = ui.updateFocus === idx;
      drawRoundedRect(ctx, bodyX, ry, panelW, 70, 12, focused ? '#192842' : '#121A2A', focused ? THEME.COLORS.focus : row.accent, focused ? 3 : 1.5);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = displayFont(17, '800');
      ctx.textAlign = 'left';
      ctx.fillText(row.label, bodyX + 20, ry + 24);
      ctx.fillStyle = THEME.COLORS.textSecondary;
      ctx.font = font(13, '600');
      ctx.fillText(row.hint, bodyX + 20, ry + 48);

      drawRoundedRect(ctx, bodyX + panelW - 300, ry + 15, 282, 40, 8, 'rgba(14,165,233,0.16)', row.accent, 1.5);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = displayFont(15, '800');
      ctx.textAlign = 'center';
      ctx.fillText(row.value, bodyX + panelW - 159, ry + 36);

      hitBoxes.push({ x: bodyX, y: ry, w: panelW, h: 70, onTap: () => ui.onUpdateRowTap(idx) });
    });

    // Status box
    const statusColor = upd.error ? THEME.COLORS.spy : upd.installed ? THEME.COLORS.approve : THEME.COLORS.commander;
    drawRoundedRect(ctx, bodyX, bodyY + 372, panelW, 92, 12, '#070B14', statusColor, 2);
    ctx.fillStyle = statusColor;
    ctx.font = displayFont(15, '900');
    ctx.textAlign = 'left';
    ctx.fillText('STATUS DA ATUALIZAÇÃO:', bodyX + 20, bodyY + 398);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(15, '600');
    drawWrappedText(ctx, upd.message || 'Pronto. Inicie o servidor de atualização no PC e clique em "Verificar".', bodyX + 20, bodyY + 428, panelW - 40, 22);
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
    if ((ctx.measureText(test).width || test.length * 8) > maxWidth && line) {
      ctx.fillText(line, x, cy);
      line = w;
      cy += lineHeight;
    } else {
      line = test;
    }
  }
  if (line) ctx.fillText(line, x, cy);
}


// === src/platform/updater.js ===
const APP_VERSION = '1.0.0';
const DEFAULT_NRO_INSTALL_PATH = 'sdmc:/switch/the-resistance-switch.nro';

function normalizeUpdateServerUrl(raw) {
  const cleaned = String(raw || '').trim().replace(/\/+$/, '');
  if (!cleaned) return null;
  if (/^https?:\/\//i.test(cleaned)) {
    return cleaned;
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

function isValidNroBuffer(arrayBuffer) {
  if (!arrayBuffer || arrayBuffer.byteLength < 32) return false;
  const view = new Uint8Array(arrayBuffer);
  // Nintendo Switch NRO format has ASCII "NRO0" magic at offset 0x10 (16).
  return view[16] === 0x4e && view[17] === 0x52 && view[18] === 0x4f && view[19] === 0x30;
}

async function checkForUpdate({ serverUrl, currentVersion = APP_VERSION, fetchImpl = globalThis.fetch } = {}) {
  const base = normalizeUpdateServerUrl(serverUrl);
  if (!base) {
    return { ok: false, error: 'Informe o IP do seu PC (ex.: 192.168.1.15).' };
  }
  if (typeof fetchImpl !== 'function') {
    return { ok: false, error: 'Rede indisponível neste ambiente.' };
  }
  try {
    const res = await fetchImpl(`${base}/manifest.json`, { cache: 'no-store' });
    if (!res || !res.ok) {
      return { ok: false, error: `Servidor do PC não respondeu (HTTP ${res ? res.status : '?'}).` };
    }
    const manifest = await res.json();
    if (!manifest || !manifest.version) {
      return { ok: false, error: 'Manifesto inválido recebido do PC.' };
    }
    const hasUpdate = compareSemver(manifest.version, currentVersion) > 0;
    return {
      ok: true,
      baseUrl: base,
      hasUpdate,
      remoteVersion: manifest.version,
      buildDate: manifest.buildDate || '',
      changelog: manifest.changelog || 'Melhorias e correções.',
      nroPath: manifest.nroPath || '/the-resistance-switch.nro',
      sizeBytes: manifest.sizeBytes || 0,
      manifest,
    };
  } catch (err) {
    return { ok: false, error: `Não foi possível conectar ao PC (${err?.message || 'verifique Wi-Fi e IP'}).` };
  }
}

async function downloadAndInstallUpdate({
  serverUrl,
  manifest,
  targetPath = DEFAULT_NRO_INSTALL_PATH,
  fetchImpl = globalThis.fetch,
  writeBinary = null,
} = {}) {
  const base = normalizeUpdateServerUrl(serverUrl);
  if (!base || !manifest) {
    return { ok: false, error: 'Verifique a atualização antes de baixar.' };
  }
  if (typeof writeBinary !== 'function') {
    return { ok: false, error: 'Instalação direta no cartão SD disponível apenas rodando no Nintendo Switch.' };
  }
  const nroPath = manifest.nroPath || '/the-resistance-switch.nro';
  const url = nroPath.startsWith('http') ? nroPath : `${base}${nroPath.startsWith('/') ? '' : '/'}${nroPath}`;
  try {
    const res = await fetchImpl(url, { cache: 'no-store' });
    if (!res || !res.ok) {
      return { ok: false, error: `Falha ao baixar .nro do PC (HTTP ${res ? res.status : '?'}).` };
    }
    const buf = await res.arrayBuffer();
    if (!isValidNroBuffer(buf)) {
      return { ok: false, error: 'Arquivo baixado não é um .nro válido (cabeçalho NRO0 ausente). Atualização cancelada.' };
    }
    writeBinary(targetPath, new Uint8Array(buf));
    return {
      ok: true,
      version: manifest.version,
      bytes: buf.byteLength,
      targetPath,
    };
  } catch (err) {
    return { ok: false, error: `Erro ao instalar atualização: ${err?.message || 'falha de rede/SD'}` };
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
      onBoardCardTap: (idx) => { this.ui.boardFocus = idx; this._toggleProposalCard(idx); },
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
    this.sprites.loadAll(this.platform.spriteBaseUrl || '', this.platform.embeddedSprites || null);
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

  _onPhaseChanged(nextPhase) {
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

    if (this._isMidMatch()) {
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
    const step = Math.min(Math.max(dt || 0, 0), 0.05);
    this.animator.update(step);
    if (this._fadeAlpha > 0) this._fadeAlpha = Math.max(0, this._fadeAlpha - step * 1.8);

    this.ui.connectedGamepads = Array.isArray(gamepads) ? gamepads.filter(Boolean).length : 0;

    const inState = this.input.update(step, gamepads);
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
      (this.engine.state.phase === STATES.MISSION_EXECUTION && this.engine.state.missionTurn.terminalOpen);

    if (this.overlay) {
      this._updateOverlay(inState.pressed);
      return;
    }

    if (!isPrivateOpen) {
      if (inState.pressed.has(ACTIONS.RULES_PAUSE)) {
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
      this._openUpdateUrlKeyboard();
    } else if (idx === 1) {
      this._runCheckForUpdate();
    } else if (idx === 2) {
      this._runInstallUpdate();
    }
  }

  async _runCheckForUpdate() {
    const upd = this.ui.updater;
    if (upd.busy) return;
    upd.busy = true;
    upd.error = false;
    upd.installed = false;
    upd.message = 'Conectando ao computador na rede Wi-Fi...';
    this.sfx.play('move');

    const res = await checkForUpdate({
      serverUrl: this.engine.state.config.updateServerUrl,
      currentVersion: APP_VERSION,
    });
    upd.busy = false;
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
      ? `Nova versão v${res.remoteVersion} disponível! (${res.changelog}) Pressione (A) em "Baixar e Instalar".`
      : `Seu Switch já está na versão mais recente (v${res.remoteVersion}).`;
    this.sfx.play(res.hasUpdate ? 'success' : 'confirm');
  }

  async _runInstallUpdate() {
    const upd = this.ui.updater;
    if (upd.busy) return;
    if (!upd.manifest) {
      upd.error = true;
      upd.message = 'Clique primeiro em "Verificar Atualização no Computador".';
      this.sfx.play('back');
      return;
    }
    upd.busy = true;
    upd.error = false;
    upd.installed = false;
    upd.message = `Baixando e validando v${upd.remoteVersion} (.nro)...`;
    this.sfx.play('move');

    const res = await downloadAndInstallUpdate({
      serverUrl: this.engine.state.config.updateServerUrl,
      manifest: upd.manifest,
      writeBinary: this.platform.writeBinary,
    });
    upd.busy = false;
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
    upd.message = `SUCESSO! v${res.version} instalada em ${res.targetPath} (${kb} KB). Feche e abra o jogo no Homebrew Menu para jogar a nova versão!`;
    this.sfx.play('victory');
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
        this._lastPhase = this.engine.state.phase;
        this._fadeAlpha = 0.25;
        this.ui.boardFocus = this.engine.state.leaderIndex || 0;
        const sec = this.engine.state.config.discussionSeconds;
        this.ui.timer = { enabled: sec > 0, remaining: sec, paused: false };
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
        const team = this.botAI.proposeTeam(leader, this.engine.state);
        for (const id of team) this.engine.toggleTeamMember(id);
        this.engine.submitProposedTeam();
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

      // Multi-Controller / Pairs direct simultaneous voting via connected pads (A = Approve, B = Reject)
      const cMode = this.engine.state.config.controlMode;
      const perPad = inState.perPadPressed || [];
      if (cMode !== CONTROL_MODES.SINGLE_CONTROLLER && perPad.length > 1) {
        perPad.forEach((padEdge, padIdx) => {
          if (!padEdge) return;
          const seats = cMode === CONTROL_MODES.PAIRS_CONTROLLER
            ? [padIdx * 2, padIdx * 2 + 1]
            : [padIdx];
          if (padEdge.has(ACTIONS.CONFIRM)) {
            seats.forEach((id) => {
              const p = this.engine.state.players[id];
              if (p && !p.isBot) this.engine.setQuickVote(id, true);
            });
            this.sfx.play('move');
          } else if (padEdge.has(ACTIONS.BACK)) {
            seats.forEach((id) => {
              const p = this.engine.state.players[id];
              if (p && !p.isBot) this.engine.setQuickVote(id, false);
            });
            this.sfx.play('move');
          }
        });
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

    // Mode B: Secret pass-and-play vote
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
        const card = this.botAI.executeMission(agent, this.engine.state, this.ui.botPlannedSabotages);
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

  render(ctx) {
    this._hitBoxes = [];
    const state = this.engine.state;
    const highQuality = state.config.graphicsQuality !== 'PERFORMANCE';
    const shake = this.animator.getShakeOffset();

    ctx.save();
    ctx.translate(shake.x, shake.y);
    drawBackground(ctx, this.animator, highQuality);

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

    this.animator.renderParticles(ctx);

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

    if (this._fadeAlpha > 0) {
      ctx.fillStyle = `rgba(5, 7, 12, ${this._fadeAlpha.toFixed(3)})`;
      ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);
    }

    ctx.restore();
  }
}


// === src/platform/switch-entry.js ===

const SAVE_PATH = 'sdmc:/switch/the-resistance-save.json';

let isDocked = typeof screen !== 'undefined' && screen.mode === 'docked';
if (typeof addEventListener === 'function') {
  addEventListener('screenmodechange', () => {
    isDocked = typeof screen !== 'undefined' && screen.mode === 'docked';
  });
}

const platform = {
  isDocked: () => isDocked,
  loadStorage: () => {
    try {
      if (typeof Switch !== 'undefined' && Switch.readFileSync) {
        const raw = Switch.readFileSync(SAVE_PATH);
        if (raw) {
          const text = new TextDecoder().decode(raw);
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
  spriteBaseUrl: 'romfs:/sprites',
  embeddedSprites: null,
};

const ctx = screen.getContext('2d');
const app = new ResistanceApp({ platform });
app.init();

if (typeof addEventListener === 'function') {
  addEventListener('touchstart', (e) => {
    const touch = e.touches && e.touches[0];
    if (!touch) return;
    const cx = (touch.clientX / (screen.width || 1280)) * 1280;
    const cy = (touch.clientY / (screen.height || 720)) * 720;
    app.handlePointerTap(cx, cy);
  });
}

let lastTs = performance.now();

function loop(now) {
  const dt = (now - lastTs) / 1000;
  lastTs = now;
  const pads = typeof navigator !== 'undefined' && navigator.getGamepads
    ? Array.from(navigator.getGamepads())
    : [];
  app.update(dt, pads);
  const sx = (screen.width || 1280) / 1280;
  const sy = (screen.height || 720) / 720;
  ctx.save();
  ctx.scale(sx, sy);
  app.render(ctx);
  ctx.restore();
  requestAnimationFrame(loop);
}

requestAnimationFrame(loop);

})();
