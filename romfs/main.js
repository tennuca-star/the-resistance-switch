'use strict';
(function() {
// === src/core/rules.js ===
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
    name: 'Espião Infiltrado',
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
    name: 'Espião Oculto',
    shortName: 'Esp. Oculto',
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

const MISSION_CARDS = Object.freeze({
  SUCCESS: 'SUCCESS',
  SABOTAGE: 'SABOTAGE',
});

const DEFAULT_NAMES = [
  'Jogador 1', 'Jogador 2', 'Jogador 3', 'Jogador 4', 'Jogador 5',
  'Jogador 6', 'Jogador 7', 'Jogador 8', 'Jogador 9', 'Jogador 10',
];

class GameEngine {
  constructor(options = {}) {
    this._rng = options.rng || Math.random;
    this._roster = DEFAULT_NAMES.map((name, i) => ({
      id: i,
      name,
      isBot: false,
    }));

    this.state = {
      phase: STATES.TITLE,
      config: {
        playerCount: 8,
        mode: MODES.COMPLETE,
        roleOptions: { ...DEFAULT_COMPLETE_ROLES },
        roleWarnings: [],
        voteMode: VOTE_MODES.ROOM_QUICK,
        discussionSeconds: 180,
        mediatorMode: false,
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

  _syncSetupPlayers(preferredRoleKey = null) {
    const count = this.state.config.playerCount;
    const reconciled = reconcileRoleOptions(count, this.state.config.mode, this.state.config.roleOptions, preferredRoleKey);
    this.state.config.roleOptions = reconciled.options;
    this.state.config.roleWarnings = reconciled.warnings;
    this.state.players = this._roster.slice(0, count).map((p, idx) => ({
      id: idx,
      name: p.name,
      isBot: p.isBot,
      role: null,
      faction: null,
      hasSeenRole: false,
      lastVote: null,
    }));
  }

  getSetupRoster() {
    return this._roster.slice(0, this.state.config.playerCount);
  }

  loadSavedPreferences(saved) {
    if (!saved || typeof saved !== 'object') return;
    if (Array.isArray(saved.names)) {
      saved.names.slice(0, 10).forEach((name, idx) => {
        if (typeof name === 'string' && name.trim()) {
          this._roster[idx].name = name.trim().slice(0, 14);
        }
      });
    }
    if (Array.isArray(saved.bots)) {
      saved.bots.slice(0, 10).forEach((flag, idx) => {
        this._roster[idx].isBot = Boolean(flag);
      });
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
    if ([0, 120, 180, 300].includes(saved.discussionSeconds)) {
      patch.discussionSeconds = saved.discussionSeconds;
    }
    if (typeof saved.mediatorMode === 'boolean') {
      patch.mediatorMode = saved.mediatorMode;
    }
    this.updateConfig(patch);
  }

  exportPreferences() {
    return {
      names: this._roster.map((p) => p.name),
      bots: this._roster.map((p) => p.isBot),
      playerCount: this.state.config.playerCount,
      mode: this.state.config.mode,
      roleOptions: { ...this.state.config.roleOptions },
      voteMode: this.state.config.voteMode,
      discussionSeconds: this.state.config.discussionSeconds,
      mediatorMode: this.state.config.mediatorMode,
    };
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
      cfg.playerCount = Math.max(5, Math.min(10, Math.round(patch.playerCount)));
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
    if (patch.discussionSeconds !== undefined) {
      cfg.discussionSeconds = patch.discussionSeconds;
    }
    if (patch.mediatorMode !== undefined) {
      cfg.mediatorMode = Boolean(patch.mediatorMode);
    }
    this._syncSetupPlayers(preferredRoleKey);
  }

  setPlayerCount(count) {
    this.updateConfig({ playerCount: count });
  }

  setPlayer(index, patch = {}) {
    if (index < 0 || index >= this._roster.length) return;
    if (typeof patch.name === 'string') {
      const cleaned = patch.name.trim().slice(0, 14);
      this._roster[index].name = cleaned || DEFAULT_NAMES[index];
    }
    if (typeof patch.isBot === 'boolean') {
      this._roster[index].isBot = patch.isBot;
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

    const basePlayers = this._roster.slice(0, cfg.playerCount).map((p, idx) => ({
      id: idx,
      name: p.name,
      isBot: p.isBot,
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

    // Only human players pass through secret role reveal; bots mark seen automatically.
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

    if (humanIds.length === 0) {
      this.state.phase = STATES.TEAM_PROPOSAL;
    } else {
      this.state.phase = STATES.ROLE_REVEAL;
    }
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

  _collectHeldActions(gamepads) {
    const held = new Set();

    for (const code of this._keysDown) {
      const action = KEY_TO_ACTION[code];
      if (action) held.add(action);
    }

    if (Array.isArray(gamepads)) {
      for (const pad of gamepads) {
        if (!pad) continue;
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
      }
    }

    return held;
  }

  update(dt, gamepads = []) {
    const clampedDt = Math.min(Math.max(dt || 0, 0), 0.5);
    const held = this._collectHeldActions(gamepads);
    const pressed = new Set();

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
    this._ctx = null;
    this._buffers = new Map();
  }

  setMuted(flag) {
    this.muted = Boolean(flag);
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
    if (this.muted) return;
    if (!this._ctx) this.unlock();
    const buffer = this._getBuffer(name);
    if (!buffer || !this._ctx) return;
    try {
      const src = this._ctx.createBufferSource();
      const gain = this._ctx.createGain();
      gain.gain.value = 0.8;
      src.buffer = buffer;
      src.connect(gain);
      gain.connect(this._ctx.destination);
      src.start(0);
    } catch {
      // Graceful silent fallback if audio output is restricted.
    }
  }

  vibrate(ms = 40) {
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
    bg: '#05070C',
    bgGrid: '#0B1220',
    headerBg: '#0B0F1A',
    cardBg: '#111827',
    cardBgHover: '#172235',
    cardBorder: '#1F2937',
    focus: '#FACC15',
    focusGlow: 'rgba(250, 204, 21, 0.35)',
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
    textPrimary: '#F9FAFB',
    textSecondary: '#9CA3AF',
    textMuted: '#6B7280',
    overlayBg: 'rgba(5, 7, 12, 0.90)',
  }),
  AVATAR_COLORS: Object.freeze([
    '#38BDF8', '#F472B6', '#34D399', '#FBBF24', '#A78BFA',
    '#FB7185', '#2DD4BF', '#FB923C', '#818CF8', '#A3E635',
  ]),
  FONT_FAMILY: 'system-ui, -apple-system, "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif',
});

function font(size, weight = '700') {
  return `${weight} ${size}px ${THEME.FONT_FAMILY}`;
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
    this.ambientDots = Array.from({ length: 24 }, (_, i) => ({
      x: ((i * 197) % 1280),
      y: ((i * 131) % 720),
      r: 1.5 + (i % 3),
      speed: 8 + (i % 5) * 4,
      color: i % 2 === 0 ? 'rgba(14, 165, 233, 0.16)' : 'rgba(239, 68, 68, 0.14)',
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
    for (let i = 0; i < 60; i++) {
      const angle = (Math.PI * 2 * i) / 60 + (i % 5) * 0.07;
      const speed = 150 + (i % 7) * 55;
      this.particles.push({
        x: 640 + ((i % 9) - 4) * 28,
        y: 260 + ((i % 5) - 2) * 18,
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

function drawBackground(ctx, animator, dockedPolish = false) {
  ctx.fillStyle = THEME.COLORS.bg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  // Subtle tactical grid
  ctx.save();
  ctx.strokeStyle = THEME.COLORS.bgGrid;
  ctx.lineWidth = 1;
  for (let x = 0; x <= THEME.WIDTH; x += 64) {
    ctx.beginPath();
    ctx.moveTo(x, 0);
    ctx.lineTo(x, THEME.HEIGHT);
    ctx.stroke();
  }
  for (let y = 0; y <= THEME.HEIGHT; y += 64) {
    ctx.beginPath();
    ctx.moveTo(0, y);
    ctx.lineTo(THEME.WIDTH, y);
    ctx.stroke();
  }

  // Subtle dual-faction top corner glows
  const gLeft = ctx.createRadialGradient(140, 80, 10, 140, 80, 320);
  gLeft.addColorStop(0, 'rgba(14, 165, 233, 0.14)');
  gLeft.addColorStop(1, 'rgba(14, 165, 233, 0)');
  ctx.fillStyle = gLeft;
  ctx.fillRect(0, 0, 500, 360);

  const gRight = ctx.createRadialGradient(1140, 80, 10, 1140, 80, 320);
  gRight.addColorStop(0, 'rgba(239, 68, 68, 0.14)');
  gRight.addColorStop(1, 'rgba(239, 68, 68, 0)');
  ctx.fillStyle = gRight;
  ctx.fillRect(780, 0, 500, 360);

  if (dockedPolish && animator && animator.ambientDots) {
    for (const dot of animator.ambientDots) {
      ctx.fillStyle = dot.color;
      ctx.beginPath();
      ctx.arc(dot.x, dot.y, dot.r, 0, Math.PI * 2);
      ctx.fill();
    }
  }
  ctx.restore();
}

const HUD_HEADER_BOTTOM = 148;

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
  drawRoundedRect(ctx, safe.left, y, safe.width, h, 16, THEME.COLORS.headerBg, THEME.COLORS.cardBorder, 2);

  // Left score: Resistance
  drawRoundedRect(ctx, safe.left + 16, y + 12, 214, 54, 12, THEME.COLORS.resistanceDeep, THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.commander;
  ctx.font = font(13, '700');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('RESISTÊNCIA', safe.left + 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(28, '800');
  ctx.textAlign = 'right';
  ctx.fillText(String(gameState.resistanceScore), safe.left + 214, y + 40);

  // Right score: Spies
  const rightBoxX = safe.right - 230;
  drawRoundedRect(ctx, rightBoxX, y + 12, 214, 54, 12, THEME.COLORS.spyDeep, THEME.COLORS.spy, 2);
  ctx.fillStyle = '#FCA5A5';
  ctx.font = font(13, '700');
  ctx.textAlign = 'right';
  ctx.fillText('ESPIÕES', safe.right - 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(28, '800');
  ctx.textAlign = 'left';
  ctx.fillText(String(gameState.spyScore), rightBoxX + 16, y + 40);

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

    let fill = '#1E293B';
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
    ctx.lineWidth = isCurrent ? 4 : 3;
    ctx.strokeStyle = stroke;
    ctx.stroke();
    ctx.restore();

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(21, '800');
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
  ctx.font = font(13, '700');
  ctx.textAlign = 'center';
  ctx.fillText(`${modeText}  •  MISSÃO ${gameState.missionIndex + 1}/5`, centerX, trackY);

  if (timerState && timerState.enabled) {
    const secs = Math.max(0, Math.ceil(timerState.remaining));
    const mm = String(Math.floor(secs / 60)).padStart(2, '0');
    const ss = String(secs % 60).padStart(2, '0');
    const urgent = secs <= 15 && secs > 0;
    const pillColor = timerState.paused ? '#1F2937' : urgent ? '#7F1D1D' : '#0F172A';
    const borderColor = timerState.paused ? '#64748B' : urgent ? '#EF4444' : '#38BDF8';
    drawRoundedRect(ctx, safe.right - 224, y + 76, 208, 28, 8, pillColor, borderColor, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(13, '800');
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
    voteState = null, // true = APPROVE, false = REJECT, null = none
    revealRole = false,
    targetable = true,
    crosshair = false,
  } = opts;

  ctx.save();
  const cx = rect.x + rect.w / 2;
  const cy = rect.y + rect.h / 2;
  const scale = focused ? 1.04 : 1.0;
  ctx.translate(cx, cy);
  ctx.scale(scale, scale);
  ctx.translate(-cx, -cy);

  if (!targetable) ctx.globalAlpha = 0.45;

  let fill = focused ? THEME.COLORS.cardBgHover : THEME.COLORS.cardBg;
  let stroke = focused ? THEME.COLORS.focus : selected ? THEME.COLORS.resistance : THEME.COLORS.cardBorder;
  let lw = focused ? 4 : selected ? 3 : 2;

  if (voteState === true) {
    stroke = focused ? THEME.COLORS.focus : THEME.COLORS.approve;
    lw = focused ? 4 : 3;
  } else if (voteState === false) {
    stroke = focused ? THEME.COLORS.focus : THEME.COLORS.reject;
    lw = focused ? 4 : 3;
  }

  if (revealRole && player.role && ROLE_META[player.role]) {
    fill = player.faction === FACTIONS.SPY ? THEME.COLORS.spyDeep : THEME.COLORS.resistanceDeep;
    if (!focused) stroke = ROLE_META[player.role].color;
  }

  if (focused) {
    ctx.shadowColor = THEME.COLORS.focusGlow;
    ctx.shadowBlur = 18;
  }
  drawRoundedRect(ctx, rect.x, rect.y, rect.w, rect.h, 14, fill, stroke, lw);
  ctx.shadowBlur = 0;

  // Avatar circle or Role sprite
  const avatarColor = THEME.AVATAR_COLORS[player.id % THEME.AVATAR_COLORS.length];
  const avY = rect.y + 72;
  if (revealRole && player.role && sprites) {
    sprites.draw(ctx, ROLE_META[player.role].spriteKey, cx - 34, avY - 34, 68);
  } else {
    ctx.beginPath();
    ctx.arc(cx, avY, 32, 0, Math.PI * 2);
    ctx.fillStyle = avatarColor;
    ctx.fill();
    ctx.lineWidth = 3;
    ctx.strokeStyle = 'rgba(255,255,255,0.22)';
    ctx.stroke();

    ctx.fillStyle = '#05070C';
    ctx.font = font(28, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const initial = (player.name || '?').trim().charAt(0).toUpperCase();
    ctx.fillText(initial, cx, avY + 1);
  }

  // Bot badge
  if (player.isBot) {
    drawRoundedRect(ctx, rect.x + 10, rect.y + 10, 44, 22, 6, '#1E293B', '#64748B', 1.5);
    ctx.fillStyle = '#CBD5E1';
    ctx.font = font(11, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('CPU', rect.x + 32, rect.y + 21);
  }

  // Leader Crown
  if (isLeader) {
    if (sprites) {
      sprites.draw(ctx, 'leader_crown', cx - 18, rect.y + 4, 36);
    }
    drawRoundedRect(ctx, cx - 38, rect.y + 34, 76, 18, 5, '#422006', THEME.COLORS.focus, 1.5);
    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(10, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('LÍDER', cx, rect.y + 43);
  }

  // Last vote badge (top right)
  if (player.lastVote !== null && voteState === null && !revealRole) {
    const vColor = player.lastVote ? THEME.COLORS.approve : THEME.COLORS.reject;
    ctx.beginPath();
    ctx.arc(rect.x + rect.w - 22, rect.y + 22, 13, 0, Math.PI * 2);
    ctx.fillStyle = vColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    ctx.font = font(14, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(player.lastVote ? '✓' : '✕', rect.x + rect.w - 22, rect.y + 23);
  }

  // Player Name (large legible font)
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(22, '800');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const displayName = (player.name || '').length > 12 ? `${player.name.slice(0, 11)}…` : player.name;
  ctx.fillText(displayName, cx, rect.y + 130);

  // Bottom tag (selected on mission / active vote / revealed role)
  if (revealRole && player.role && ROLE_META[player.role]) {
    const meta = ROLE_META[player.role];
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 42, rect.w - 24, 30, 8, 'rgba(5,7,12,0.7)', meta.color, 1.5);
    ctx.fillStyle = meta.color;
    ctx.font = font(13, '800');
    ctx.fillText(meta.shortName.toUpperCase(), cx, rect.y + rect.h - 27);
  } else if (voteState !== null) {
    const bg = voteState ? '#14532D' : '#7F1D1D';
    const fg = voteState ? '#86EFAC' : '#FCA5A5';
    const label = voteState ? '✓ APROVAR' : '✕ REJEITAR';
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 42, rect.w - 24, 30, 8, bg, fg, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(13, '800');
    ctx.fillText(label, cx, rect.y + rect.h - 27);
  } else if (selected) {
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 42, rect.w - 24, 30, 8, THEME.COLORS.resistance, '#BAE6FD', 1.5);
    ctx.fillStyle = '#05070C';
    ctx.font = font(13, '900');
    ctx.fillText('★ NA MISSÃO', cx, rect.y + rect.h - 27);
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
  drawRoundedRect(ctx, safe.left, barY, safe.width, barH, 14, THEME.COLORS.headerBg, THEME.COLORS.cardBorder, 2);

  let cursorX = safe.left + 22;
  const cy = barY + barH / 2;

  ctx.textBaseline = 'middle';
  for (const item of hints) {
    const btnText = String(item.button || '');
    const pillW = Math.max(30, btnText.length * 10 + 16);
    const pillColor = btnText === 'A'
      ? '#0EA5E9'
      : btnText === 'B'
        ? '#EF4444'
        : btnText === '+'
          ? '#22C55E'
          : btnText === 'Y'
            ? '#FACC15'
            : '#334155';

    drawRoundedRect(ctx, cursorX, cy - 14, pillW, 28, 14, pillColor, 'rgba(255,255,255,0.25)', 1.5);
    ctx.fillStyle = btnText === 'Y' || btnText === '+' || btnText === 'A' ? '#05070C' : '#F9FAFB';
    ctx.font = font(13, '900');
    ctx.textAlign = 'center';
    ctx.fillText(btnText, cursorX + pillW / 2, cy + 1);

    cursorX += pillW + 8;
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(15, '600');
    ctx.textAlign = 'left';
    ctx.fillText(item.label, cursorX, cy + 1);

    const textW = ctx.measureText(item.label).width || item.label.length * 8;
    cursorX += textW + 24;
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
  ctx.font = font(28, '900');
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

function drawVirtualKeyboard(ctx, kbState) {
  const safe = THEME.SAFE;
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  const panelW = 860;
  const panelH = 470;
  const px = (THEME.WIDTH - panelW) / 2;
  const py = (THEME.HEIGHT - panelH) / 2 - 12;

  drawRoundedRect(ctx, px, py, panelW, panelH, 18, '#0F172A', THEME.COLORS.focus, 3);

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(16, '700');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(`EDITAR NOME: ${kbState.targetName || ''}`, px + 30, py + 34);

  // Text box
  drawRoundedRect(ctx, px + 30, py + 58, panelW - 60, 56, 12, '#05070C', THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(28, '800');
  ctx.fillText(`${kbState.value || ''}_`, px + 48, py + 87);

  ctx.fillStyle = THEME.COLORS.textMuted;
  ctx.font = font(14, '600');
  ctx.textAlign = 'right';
  ctx.fillText(`${(kbState.value || '').length}/14`, px + panelW - 44, py + 87);

  // Keys grid
  const startY = py + 134;
  const rowH = 56;
  const gap = 8;

  for (let r = 0; r < VIRTUAL_KB_ROWS.length; r++) {
    const row = VIRTUAL_KB_ROWS[r];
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
      ctx.font = font(keyLabel.length > 2 ? 16 : 22, '800');
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(keyLabel, kx + keyW / 2, ky + rowH / 2 + 1);
    }
  }

  ctx.restore();
}


// === src/render/screens/title-setup.js ===




function renderTitleScreen(ctx, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;

  // Dual emblem hero
  const bob = Math.sin(animator.time * 2.4) * 5;
  sprites.draw(ctx, 'resistance_shield', cx - 220, 96 + bob, 118);
  sprites.draw(ctx, 'spy_mask', cx + 102, 96 - bob, 118);

  // Center VS badge
  drawRoundedRect(ctx, cx - 34, 132, 68, 42, 12, '#111827', THEME.COLORS.focus, 2);
  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = font(20, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VS', cx, 154);

  // Title
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(64, '900');
  ctx.fillText('THE RESISTANCE', cx, 266);

  ctx.fillStyle = THEME.COLORS.commander;
  ctx.font = font(20, '700');
  ctx.fillText('EDIÇÃO NINTENDO SWITCH OLED  •  5 A 10 JOGADORES  •  1 CONTROLE', cx, 314);

  // Buttons
  const buttons = [
    { id: 'play', label: 'NOVA PARTIDA', sub: 'Modo Clássico & Completo (Papéis Especiais)', color: THEME.COLORS.resistance },
    { id: 'rules', label: 'GUIA RÁPIDO DE REGRAS', sub: 'Entenda as missões, papéis e controles na sala', color: '#334155' },
  ];

  buttons.forEach((btn, idx) => {
    const focused = ui.titleFocus === idx;
    const bw = 540;
    const bh = 86;
    const bx = cx - bw / 2;
    const by = 372 + idx * 108;

    ctx.save();
    if (focused) {
      ctx.shadowColor = THEME.COLORS.focusGlow;
      ctx.shadowBlur = 20;
    }
    drawRoundedRect(
      ctx,
      bx,
      by,
      bw,
      bh,
      16,
      focused ? '#17253B' : '#111827',
      focused ? THEME.COLORS.focus : btn.color,
      focused ? 4 : 2,
    );
    ctx.restore();

    ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
    ctx.font = font(26, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(btn.label, cx, by + 32);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(15, '600');
    ctx.fillText(btn.sub, cx, by + 62);

    hitBoxes.push({ x: bx, y: by, w: bw, h: bh, onTap: () => ui.onTitleTap(idx) });
  });

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Navegar' },
    { button: 'A', label: 'Confirmar' },
    { button: '-', label: 'Regras / Áudio' },
  ]);
}

function renderSetupScreen(ctx, gameState, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cfg = gameState.config;
  const tableRow = MISSION_TABLE[cfg.playerCount] || MISSION_TABLE[8];

  // Top Header + Tabs
  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 76, 16, THEME.COLORS.headerBg, THEME.COLORS.cardBorder, 2);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(24, '900');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('CONFIGURAR PARTIDA', safe.left + 24, safe.top + 38);

  const tabs = ['1. MODO & PAPÉIS', '2. JOGADORES', '3. SALA & TIMER'];
  tabs.forEach((label, idx) => {
    const active = ui.setupTab === idx;
    const tw = 210;
    const tx = safe.left + 350 + idx * (tw + 14);
    const ty = safe.top + 16;
    drawRoundedRect(
      ctx,
      tx,
      ty,
      tw,
      44,
      10,
      active ? THEME.COLORS.resistance : '#1E293B',
      active ? '#BAE6FD' : '#334155',
      2,
    );
    ctx.fillStyle = active ? '#05070C' : THEME.COLORS.textPrimary;
    ctx.font = font(15, '800');
    ctx.textAlign = 'center';
    ctx.fillText(label, tx + tw / 2, ty + 23);
    hitBoxes.push({ x: tx, y: ty, w: tw, h: 44, onTap: () => ui.onSetupTabTap(idx) });
  });

  // Start match button top right
  const startX = safe.right - 166;
  const startY = safe.top + 16;
  drawRoundedRect(ctx, startX, startY, 150, 44, 10, THEME.COLORS.approve, '#86EFAC', 2);
  ctx.fillStyle = '#05070C';
  ctx.font = font(15, '900');
  ctx.textAlign = 'center';
  ctx.fillText('(+) INICIAR', startX + 75, startY + 23);
  hitBoxes.push({ x: startX, y: startY, w: 150, h: 44, onTap: () => ui.onStartMatchTap() });

  // Main body panel
  const bodyY = safe.top + 90;
  const bodyH = 484;
  drawRoundedRect(ctx, safe.left, bodyY, safe.width, bodyH, 16, '#0B101B', THEME.COLORS.cardBorder, 2);

  if (ui.setupTab === 0) {
    renderSetupModeTab(ctx, cfg, tableRow, ui, sprites, hitBoxes, safe.left + 26, bodyY + 24, safe.width - 52);
  } else if (ui.setupTab === 1) {
    renderSetupPlayersTab(ctx, gameState, ui, hitBoxes, safe.left + 26, bodyY + 20, safe.width - 52);
  } else {
    renderSetupRoomTab(ctx, cfg, ui, hitBoxes, safe.left + 26, bodyY + 24, safe.width - 52);
  }

  // Bottom bar
  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mover / Ajustar' },
    { button: 'A', label: ui.setupTab === 1 ? 'Editar Nome' : 'Alternar' },
    ...(ui.setupTab === 1 ? [{ button: 'X', label: 'Humano / Bot CPU' }] : []),
    { button: 'L/R', label: 'Trocar Aba' },
    { button: '+', label: 'Começar Jogo' },
    { button: 'B', label: 'Voltar' },
  ]);

  if (ui.keyboard.open) {
    hitBoxes.length = 0;
    hitBoxes.push({ x: 0, y: 0, w: THEME.WIDTH, h: THEME.HEIGHT, onTap: () => {} });
    drawVirtualKeyboard(ctx, ui.keyboard);
  }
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
      label: 'ESPIÃO OCULTO (INVISÍVEL AO COMANDANTE)',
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
    const ry = y + idx * 70;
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
      focused ? '#17253B' : '#111827',
      focused ? THEME.COLORS.focus : '#1F2937',
      focused ? 3 : 1.5,
    );

    const textStartX = row.sprite ? x + 64 : x + 20;
    if (row.sprite) {
      sprites.draw(ctx, row.sprite, x + 14, ry + 11, 40);
    }

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(17, '800');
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
    ctx.font = font(15, '800');
    ctx.textAlign = 'center';
    ctx.fillText(row.value, bx + badgeW / 2, ry + 32);
    ctx.restore();

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });

  if (cfg.roleWarnings && cfg.roleWarnings.length > 0) {
    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(14, '700');
    ctx.textAlign = 'left';
    ctx.fillText(`[!] ${cfg.roleWarnings[0]}`, x + 8, y + 436);
  }
}

function renderSetupPlayersTab(ctx, gameState, ui, hitBoxes, x, y, w) {
  const players = gameState.players;
  const cols = 2;
  const gapX = 20;
  const gapY = 12;
  const cardW = Math.floor((w - gapX) / cols);
  const cardH = 78;

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(15, '600');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('Pressione (A) para editar o nome  •  Pressione (X) para alternar entre HUMANO e BOT CPU', x, y + 12);

  players.forEach((p, idx) => {
    const col = idx % 2;
    const row = Math.floor(idx / 2);
    const px = x + col * (cardW + gapX);
    const py = y + 34 + row * (cardH + gapY);
    const focused = ui.setupFocus === idx;
    const avColor = THEME.AVATAR_COLORS[idx % THEME.AVATAR_COLORS.length];

    drawRoundedRect(
      ctx,
      px,
      py,
      cardW,
      cardH,
      12,
      focused ? '#17253B' : '#111827',
      focused ? THEME.COLORS.focus : '#1F2937',
      focused ? 3 : 1.5,
    );

    ctx.beginPath();
    ctx.arc(px + 38, py + cardH / 2, 24, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    ctx.font = font(20, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText((p.name || '?').charAt(0).toUpperCase(), px + 38, py + cardH / 2 + 1);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(21, '800');
    ctx.textAlign = 'left';
    ctx.fillText(p.name, px + 76, py + 29);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(13, '600');
    ctx.fillText(`Assento #${idx + 1}`, px + 76, py + 54);

    // Human / Bot pill
    const pillX = px + cardW - 140;
    const pillY = py + 21;
    drawRoundedRect(
      ctx,
      pillX,
      pillY,
      122,
      36,
      8,
      p.isBot ? '#312E81' : '#064E3B',
      p.isBot ? '#818CF8' : '#22C55E',
      1.5,
    );
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(14, '800');
    ctx.textAlign = 'center';
    ctx.fillText(p.isBot ? '[CPU] BOT' : 'HUMANO', pillX + 61, pillY + 19);

    hitBoxes.push({ x: px, y: py, w: cardW - 146, h: cardH, onTap: () => ui.onPlayerEditTap(idx) });
    hitBoxes.push({ x: pillX, y: pillY, w: 122, h: 36, onTap: () => ui.onPlayerBotTap(idx) });
  });
}

function renderSetupRoomTab(ctx, cfg, ui, hitBoxes, x, y, w) {
  const timerLabels = { 0: 'DESLIGADO', 120: '2 MINUTOS', 180: '3 MINUTOS (PADRÃO)', 300: '5 MINUTOS' };
  const rows = [
    {
      label: 'MODO DE VOTAÇÃO DA EQUIPE',
      value: cfg.voteMode === VOTE_MODES.ROOM_QUICK ? 'MODO A: RÁPIDA NA SALA (JOINHA)' : 'MODO B: VOTO SECRETO NO CONTROLE',
      sub: cfg.voteMode === VOTE_MODES.ROOM_QUICK
        ? 'Contagem 3-2-1 na TV, todos fazem joinha (aprovar/rejeitar) e quem segura o controle marca só quem rejeitou.'
        : 'Passa o controle um por um com voto secreto antes de revelar tudo junto.',
    },
    {
      label: 'CRONÔMETRO DE DISCUSSÃO',
      value: timerLabels[cfg.discussionSeconds] || '3 MINUTOS',
      sub: 'Ajuda a manter o ritmo na sala. Você pode pausar (X) ou pular a qualquer momento.',
    },
    {
      label: 'MODO MEDIADOR / NARRADOR',
      value: cfg.mediatorMode ? 'ATIVADO (COM DICAS DE NARRAÇÃO)' : 'DESATIVADO (PASSAR CONTROLE)',
      sub: 'Exibe frases curtas extras nas telas para uma pessoa fora do jogo conduzir a mesa.',
    },
  ];

  rows.forEach((row, idx) => {
    const ry = y + idx * 114;
    const rh = 96;
    const focused = ui.setupFocus === idx;
    drawRoundedRect(
      ctx,
      x,
      ry,
      w,
      rh,
      14,
      focused ? '#17253B' : '#111827',
      focused ? THEME.COLORS.focus : '#1F2937',
      focused ? 3 : 1.5,
    );

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(20, '800');
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, x + 24, ry + 32);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(15, '500');
    ctx.fillText(row.sub, x + 24, ry + 66);

    drawRoundedRect(ctx, x + w - 404, ry + 26, 384, 44, 10, 'rgba(14,165,233,0.18)', THEME.COLORS.commander, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(15, '800');
    ctx.textAlign = 'center';
    ctx.fillText(row.value, x + w - 212, ry + 49);

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });
}


// === src/render/screens/role-reveal.js ===




function renderRoleRevealScreen(ctx, gameState, player, knowledge, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  if (!player) return;

  const avColor = THEME.AVATAR_COLORS[player.id % THEME.AVATAR_COLORS.length];
  const progressText = `AGENTE ${gameState.revealCursor + 1} DE ${gameState.revealQueue.length}`;

  if (!gameState.revealCardOpen) {
    // OLED Black Curtain — Anti-Leak Private Screen
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#05070C', '#1F2937', 2);

    drawRoundedRect(ctx, cx - 120, safe.top + 28, 240, 34, 10, '#111827', '#334155', 1.5);
    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(14, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(progressText, cx, safe.top + 46);

    // Avatar badge
    ctx.beginPath();
    ctx.arc(cx, 168, 44, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    ctx.font = font(40, '900');
    ctx.fillText(player.name.charAt(0).toUpperCase(), cx, 170);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(20, '700');
    const promptLine = gameState.config.mediatorMode
      ? 'MEDIADOR: ENTREGUE O CONTROLE APENAS PARA'
      : 'PASSE O CONTROLE PARA';
    ctx.fillText(promptLine, cx, 244);

    ctx.fillStyle = avColor;
    ctx.font = font(56, '900');
    ctx.fillText(player.name.toUpperCase(), cx, 304);

    drawRoundedRect(ctx, cx - 340, 346, 680, 48, 12, '#1F1215', '#EF4444', 1.5);
    ctx.fillStyle = '#FECACA';
    ctx.font = font(18, '700');
    ctx.fillText('[!] TODOS OS OUTROS JOGADORES: FECHEM OS OLHOS / DESVIEM O OLHAR', cx, 371);

    const holdRatio = Math.min(1, ui.confirmHoldSeconds / 0.8);
    drawHoldRing(ctx, cx, 476, 50, holdRatio, 'Segure (A) por 0,8s para revelar seu papel', THEME.COLORS.focus);

    drawControlBar(ctx, [
      { button: 'A', label: 'Segure (0,8s) para Revelar' },
      { button: '-', label: 'Regras / Áudio' },
    ]);
    return;
  }

  // Revealed Role Card with 2.5D flip animation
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

  // Header faction pill
  drawRoundedRect(ctx, cx - 170, safe.top + 32, 340, 36, 18, '#05070C', accent, 2);
  ctx.fillStyle = accent;
  ctx.font = font(16, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(isSpy ? 'FACÇÃO: ESPIÕES (VERMELHO)' : 'FACÇÃO: A RESISTÊNCIA (AZUL)', cx, safe.top + 51);

  // Role Emblem
  sprites.draw(ctx, meta.spriteKey, cx - 64, safe.top + 84, 128);

  // Role Name & Summary
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(42, '900');
  ctx.fillText(meta.name.toUpperCase(), cx, safe.top + 244);

  ctx.fillStyle = '#E2E8F0';
  ctx.font = font(18, '600');
  ctx.fillText(meta.summary, cx, safe.top + 284);

  // Confidential Knowledge Panel
  const kX = safe.left + 120;
  const kY = safe.top + 318;
  const kW = safe.width - 240;
  const kH = 178;
  drawRoundedRect(ctx, kX, kY, kW, kH, 14, 'rgba(5, 7, 12, 0.78)', accent, 2);

  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = font(15, '900');
  ctx.fillText(knowledge.headline, cx, kY + 28);

  if (knowledge.knownPlayers.length > 0) {
    const chipW = Math.min(240, Math.floor((kW - 60) / knowledge.knownPlayers.length) - 12);
    const totalW = knowledge.knownPlayers.length * chipW + (knowledge.knownPlayers.length - 1) * 14;
    let startChipX = cx - totalW / 2;
    for (const kp of knowledge.knownPlayers) {
      drawRoundedRect(ctx, startChipX, kY + 52, chipW, 64, 10, '#111827', kp.color, 2);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = font(22, '800');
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

  // Confirm button
  const btnW = 420;
  const btnX = cx - btnW / 2;
  const btnY = safe.top + 510;
  drawRoundedRect(ctx, btnX, btnY, btnW, 48, 12, THEME.COLORS.focus, '#FEF08A', 2);
  ctx.fillStyle = '#05070C';
  ctx.font = font(18, '900');
  ctx.fillText('(A) ENTENDI — OCULTAR E PASSAR CONTROLE', cx, btnY + 25);
  hitBoxes.push({ x: btnX, y: btnY, w: btnW, h: 48, onTap: () => ui.onConfirmRevealTap() });

  ctx.restore();

  drawControlBar(ctx, [
    { button: 'A', label: 'Ocultar Identidade (Trava Única)' },
  ]);
}


// === src/render/screens/board-vote.js ===



function renderTeamProposalScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cfg = gameState.getCurrentMissionConfig
    ? gameState.getCurrentMissionConfig()
    : { teamSize: gameState.proposedTeam.length };
  const leader = gameState.players[gameState.leaderIndex];

  drawHudHeader(ctx, gameState, animator, ui.timer, sprites);

  // Phase banner strip above grid? Put sleek banner cleanly inside header gap or overlay notice
  const chosen = gameState.proposedTeam.length;
  const ready = chosen === ui.requiredTeamSize;

  // Compact banner inside the top of the player grid area? Keep cards in y:178..606 and place status pill in bottom bar + top-center overlay
  const rects = computePlayerGridLayout(gameState.players.length);
  gameState.players.forEach((player, idx) => {
    const r = rects[idx];
    const selected = gameState.proposedTeam.includes(player.id);
    const focused = !leader.isBot && ui.boardFocus === idx;
    drawPlayerCard(ctx, r, player, {
      focused,
      isLeader: idx === gameState.leaderIndex,
      selected,
    }, sprites, animator);

    if (!leader.isBot) {
      hitBoxes.push({ x: r.x, y: r.y, w: r.w, h: r.h, onTap: () => ui.onBoardCardTap(idx) });
    }
  });

  // Floating status ribbon cleanly placed between HUD header (y<=148) and cards (y>=190)
  const bannerW = 780;
  const bannerX = (THEME.WIDTH - bannerW) / 2;
  const bannerY = 154;
  const bannerColor = leader.isBot
    ? '#312E81'
    : ready
      ? '#14532D'
      : '#0F172A';
  const bannerBorder = leader.isBot
    ? '#818CF8'
    : ready
      ? THEME.COLORS.approve
      : THEME.COLORS.focus;

  drawRoundedRect(ctx, bannerX, bannerY, bannerW, 28, 9, bannerColor, bannerBorder, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(14, '800');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const msg = leader.isBot
    ? `[CPU] LÍDER ${leader.name.toUpperCase()} ESTÁ ESCALANDO A EQUIPE...`
    : ready
      ? `✓ EQUIPE COMPLETA (${chosen}/${ui.requiredTeamSize}) — PRESSIONE (+) PARA VOTAR!`
      : `★ LÍDER ${leader.name.toUpperCase()}: ESCALE ${ui.requiredTeamSize} AGENTES PARA A MISSÃO ${gameState.missionIndex + 1} (${chosen}/${ui.requiredTeamSize})`;
  ctx.fillText(msg, THEME.WIDTH / 2, bannerY + 15);

  if (ready && !leader.isBot) {
    hitBoxes.push({ x: bannerX, y: bannerY, w: bannerW, h: 28, onTap: () => ui.onConfirmTeamTap() });
  }

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mover' },
    { button: 'A', label: 'Escalar / Remover' },
    ...(ready && !leader.isBot ? [{ button: '+', label: 'Confirmar Equipe' }] : []),
    ...(ui.timer.enabled ? [{ button: 'X', label: ui.timer.paused ? 'Retomar Timer' : 'Pausar Timer' }] : []),
    { button: 'Y', label: 'Histórico' },
    { button: '-', label: 'Regras' },
  ]);
}

function renderTeamVoteScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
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
      }, sprites, animator);
    });

    const bw = 720;
    const bh = 156;
    const bx = cx - bw / 2;
    const by = 310;
    const accent = res.approved ? THEME.COLORS.approve : THEME.COLORS.reject;
    drawRoundedRect(ctx, bx, by, bw, bh, 18, 'rgba(5,7,12,0.95)', accent, 4);

    ctx.fillStyle = accent;
    ctx.font = font(40, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(res.approved ? '✓ EQUIPE APROVADA!' : '✕ EQUIPE REJEITADA!', cx, by + 50);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(20, '700');
    const detail = res.approved
      ? `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar — Hora da Missão!`
      : `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar (Empate rejeita) — Rejeições: ${gameState.consecutiveRejections}/5`;
    ctx.fillText(detail, cx, by + 96);

    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(16, '800');
    ctx.fillText('Pressione (A) ou (+) para continuar', cx, by + 132);
    hitBoxes.push({ x: bx, y: by, w: bw, h: bh, onTap: () => ui.onFinishVoteBannerTap() });

    drawControlBar(ctx, [
      { button: 'A', label: 'Continuar' },
      { button: 'Y', label: 'Histórico' },
    ]);
    return;
  }

  // Mode A: Room Quick Vote Countdown (3... 2... 1... VOTEM!)
  if (gameState.config.voteMode === VOTE_MODES.ROOM_QUICK && ui.voteCountdown > 0) {
    drawRoundedRect(ctx, safe.left + 120, 198, safe.width - 240, 386, 22, '#0B101B', THEME.COLORS.focus, 3);
    const num = Math.ceil(ui.voteCountdown);
    const pulse = 1 + (ui.voteCountdown - Math.floor(ui.voteCountdown)) * 0.25;

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(24, '700');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join('  •  ');
    ctx.fillText(`EQUIPE PROPOSTA: ${teamNames}`, cx, 248);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(24, '800');
    ctx.fillText('PREPAREM O JOINHA: PARA CIMA (APROVAR) OU PARA BAIXO (REJEITAR)!', cx, 300);

    ctx.save();
    ctx.translate(cx, 424);
    ctx.scale(pulse, pulse);
    ctx.fillStyle = num <= 1 ? THEME.COLORS.approve : THEME.COLORS.focus;
    ctx.font = font(128, '900');
    ctx.fillText(String(num), 0, 0);
    ctx.restore();

    ctx.fillStyle = THEME.COLORS.textMuted;
    ctx.font = font(16, '600');
    ctx.fillText('Pressione (A) para pular a contagem', cx, 540);
    hitBoxes.push({ x: safe.left + 120, y: 198, w: safe.width - 240, h: 386, onTap: () => ui.onSkipCountdownTap() });

    drawControlBar(ctx, [{ button: 'A', label: 'Pular Contagem' }]);
    return;
  }

  // Mode A: Quick Tally Grid
  if (gameState.config.voteMode === VOTE_MODES.ROOM_QUICK) {
    const rects = computePlayerGridLayout(gameState.players.length);
    let approvals = 0;
    let rejections = 0;
    gameState.players.forEach((player, idx) => {
      const vote = Boolean(gameState.quickVotes[player.id]);
      if (vote) approvals++; else rejections++;
      drawPlayerCard(ctx, rects[idx], player, {
        focused: ui.boardFocus === idx,
        isLeader: idx === gameState.leaderIndex,
        selected: gameState.proposedTeam.includes(player.id),
        voteState: vote,
      }, sprites, animator);
      if (!player.isBot) {
        hitBoxes.push({ x: rects[idx].x, y: rects[idx].y, w: rects[idx].w, h: rects[idx].h, onTap: () => ui.onVoteCardTap(idx) });
      }
    });

    const willPass = approvals > rejections;
    const bannerW = 920;
    const bannerX = cx - bannerW / 2;
    drawRoundedRect(ctx, bannerX, 154, bannerW, 28, 9, willPass ? '#14532D' : '#7F1D1D', willPass ? THEME.COLORS.approve : THEME.COLORS.reject, 2);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(14, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(
      `VOTOS: ✓ ${approvals} APROVAR × ✕ ${rejections} REJEITAR (${willPass ? 'APROVADA' : 'REJEITADA'})  •  MARQUE QUEM REJEITOU E APERTE (+)`,
      cx,
      169,
    );
    hitBoxes.push({ x: bannerX, y: 154, w: bannerW, h: 28, onTap: () => ui.onConfirmVotesTap() });

    drawControlBar(ctx, [
      { button: 'D-Pad', label: 'Mover' },
      { button: 'A', label: 'Alternar Aprovar / Rejeitar' },
      { button: '+', label: 'Confirmar Votos' },
      { button: 'Y', label: 'Histórico' },
    ]);
    return;
  }

  // Mode B: Secret Pass-and-Play Vote
  const voter = ui.currentSecretVoter;
  if (!voter) return;
  const avColor = THEME.AVATAR_COLORS[voter.id % THEME.AVATAR_COLORS.length];

  if (voter.isBot) {
    drawRoundedRect(ctx, safe.left + 120, 210, safe.width - 240, 340, 20, '#0B101B', '#818CF8', 2.5);
    ctx.fillStyle = '#818CF8';
    ctx.font = font(20, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('VOTO SECRETO — AGENTE CPU', cx, 320);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(38, '900');
    ctx.fillText(`[CPU] ${voter.name.toUpperCase()} ESTÁ VOTANDO...`, cx, 384);
    drawControlBar(ctx, [{ button: 'CPU', label: 'Registrando voto secreto...' }]);
    return;
  }

  drawRoundedRect(ctx, safe.left + 80, 186, safe.width - 160, 412, 20, '#05070C', THEME.COLORS.cardBorder, 2);
  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(18, '700');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VOTO SECRETO NO CONTROLE — DEMAIS JOGADORES DESVIEM O OLHAR', cx, 224);

  ctx.fillStyle = avColor;
  ctx.font = font(42, '900');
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
    drawRoundedRect(ctx, cxCard, cyCard, cw, ch, 16, focused ? c.bg : '#111827', focused ? THEME.COLORS.focus : c.color, focused ? 4 : 2);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(28, '900');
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

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 576, 18, '#0B101B', THEME.COLORS.focus, 3);

  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = font(26, '900');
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

  // Column headers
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
      drawRoundedRect(ctx, safe.left + 20, ry - 20, safe.width - 40, 44, 8, idx % 2 === 0 ? '#111827' : '#0E1525', '#1F2937', 1);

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

function renderRulesOverlay(ctx, gameState, ui, sprites, sfxMuted, hitBoxes) {
  const safe = THEME.SAFE;
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 576, 18, '#0B101B', THEME.COLORS.resistance, 3);

  const tabs = ['REGRAS RÁPIDAS', 'PAPÉIS', 'CONTROLES', 'OPÇÕES / PAUSA'];
  tabs.forEach((label, idx) => {
    const active = ui.rulesTab === idx;
    const tw = 248;
    const tx = safe.left + 24 + idx * (tw + 16);
    const ty = safe.top + 20;
    drawRoundedRect(ctx, tx, ty, tw, 44, 10, active ? THEME.COLORS.resistance : '#1E293B', active ? '#BAE6FD' : '#334155', 2);
    ctx.fillStyle = active ? '#05070C' : THEME.COLORS.textPrimary;
    ctx.font = font(14, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(label, tx + tw / 2, ty + 23);
    hitBoxes.push({ x: tx, y: ty, w: tw, h: 44, onTap: () => ui.onRulesTabTap(idx) });
  });

  const bodyX = safe.left + 32;
  const bodyY = safe.top + 92;
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';

  if (ui.rulesTab === 0) {
    const lines = [
      '• OBJETIVO: A Resistência (Azul) vence ao completar 3 de 5 missões. Os Espiões (Vermelho) vencem se sabotarem 3 missões ou causarem 5 rejeições consecutivas de equipe.',
      '• VOTAÇÃO DE EQUIPE: Maioria aprova (Aprovar > Rejeitar). Empate sempre REJEITA e passa o Líder no sentido horário.',
      '• MISSÃO 4 (7 A 10 JOGADORES): Exige 2 cartas de SABOTAGEM para falhar! Todas as outras missões falham com apenas 1 sabotagem.',
      '• ANTI-COLA NA MISSÃO: Todos os agentes veem as duas cartas (em lados sorteados). Resistência só pode enviar SUCESSO; Espiões podem escolher SUCESSO ou SABOTAGEM.',
      '• MODO COMPLETO (ASSASSINATO): Se a Resistência fizer 3 pontos, os Espiões se revelam e o Assassino tem 1 chute para matar o Comandante e roubar a vitória!',
    ];
    lines.forEach((line, idx) => {
      drawRoundedRect(ctx, bodyX, bodyY + idx * 92, safe.width - 64, 78, 12, '#111827', '#1F2937', 1.5);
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
      drawRoundedRect(ctx, bodyX, ry, safe.width - 64, 68, 12, '#111827', meta.color, 1.5);
      sprites.draw(ctx, meta.spriteKey, bodyX + 12, ry + 12, 44);
      ctx.fillStyle = meta.color;
      ctx.font = font(17, '900');
      ctx.fillText(meta.name.toUpperCase(), bodyX + 70, ry + 23);
      ctx.fillStyle = THEME.COLORS.textSecondary;
      ctx.font = font(14, '600');
      ctx.fillText(meta.summary, bodyX + 70, ry + 48);
    });
  } else if (ui.rulesTab === 2) {
    const controls = [
      ['D-Pad / Analógico Esq. (ou Setas / WASD)', 'Navegar entre cards, opções e cartas (100% discreto)'],
      ['Botão (A) (ou Enter / Espaço)', 'Confirmar / Selecionar / Segurar para revelar papel'],
      ['Botão (B) (ou Esc / Backspace)', 'Voltar / Cancelar / Fechar janela'],
      ['Botão (X) (ou tecla X)', 'Pausar Timer na partida / Alternar Bot CPU no Setup'],
      ['Botão (Y) (ou Y / H / Tab)', 'Abrir ou fechar Histórico de Rodadas e Votos'],
      ['Botões (L / R) ou (SL / SR) (ou Q / E)', 'Trocar abas / Mudar páginas'],
      ['Botão (+) (ou Shift / F)', 'Confirmar Equipe / Confirmar Votos / Iniciar Partida'],
      ['Botão (-) (ou M / P)', 'Abrir ou fechar este Guia Rápido & Menu de Pausa'],
    ];
    controls.forEach(([k, v], idx) => {
      const ry = bodyY + idx * 56;
      drawRoundedRect(ctx, bodyX, ry, safe.width - 64, 48, 10, '#111827', '#1F2937', 1);
      ctx.fillStyle = THEME.COLORS.focus;
      ctx.font = font(15, '800');
      ctx.fillText(k, bodyX + 18, ry + 25);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = font(15, '600');
      ctx.fillText(v, bodyX + 430, ry + 25);
    });
  } else {
    const actions = [
      { id: 'resume', label: '► RETOMAR JOGO' },
      { id: 'mute', label: sfxMuted ? '[SOM OFF] EFEITOS SONOROS: DESLIGADOS (ATIVAR)' : '[SOM ON] EFEITOS SONOROS: LIGADOS (SILENCIAR)' },
      { id: 'setup', label: '[CONFIG] VOLTAR PARA A CONFIGURAÇÃO' },
      { id: 'title', label: '[INÍCIO] VOLTAR PARA A TELA INICIAL' },
    ];
    actions.forEach((act, idx) => {
      const ry = bodyY + 24 + idx * 92;
      const focused = ui.pauseFocus === idx;
      drawRoundedRect(ctx, bodyX + 160, ry, safe.width - 384, 72, 14, focused ? '#17253B' : '#111827', focused ? THEME.COLORS.focus : '#334155', focused ? 3 : 1.5);
      ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
      ctx.font = font(21, '800');
      ctx.textAlign = 'center';
      ctx.fillText(act.label, THEME.WIDTH / 2, ry + 37);
      hitBoxes.push({ x: bodyX + 160, y: ry, w: safe.width - 384, h: 72, onTap: () => ui.onPauseActionTap(idx) });
    });
  }

  drawControlBar(ctx, [
    { button: 'L/R', label: 'Trocar Aba' },
    ...(ui.rulesTab === 3 ? [{ button: 'A', label: 'Executar' }] : []),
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


// === src/app.js ===














const TIMER_CHOICES = [0, 120, 180, 300];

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

    this.ui = {
      titleFocus: 0,
      setupTab: 0,
      setupFocus: 0,
      boardFocus: 0,
      historyPage: 0,
      rulesTab: 0,
      pauseFocus: 0,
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
      keyboard: { open: false, playerIndex: 0, targetName: '', value: '', row: 0, col: 0 },
      // Tap callbacks filled in bind
      onTitleTap: (idx) => this._activateTitle(idx),
      onSetupTabTap: (idx) => { this.ui.setupTab = idx; this.ui.setupFocus = 0; this.sfx.play('move'); },
      onSetupRowTap: (idx) => { this.ui.setupFocus = idx; this._activateSetupRow(1); },
      onPlayerEditTap: (idx) => { this.ui.setupFocus = idx; this._openVirtualKeyboard(idx); },
      onPlayerBotTap: (idx) => { this.ui.setupFocus = idx; this._togglePlayerBot(idx); },
      onStartMatchTap: () => this._startMatch(),
      onQuickRevealTap: () => this._openRevealCardNow(),
      onConfirmRevealTap: () => this._confirmRevealNow(),
      onBoardCardTap: (idx) => { this.ui.boardFocus = idx; this._toggleProposalCard(idx); },
      onConfirmTeamTap: () => this._confirmProposedTeam(),
      onSkipCountdownTap: () => { this.ui.voteCountdown = 0; this.sfx.play('countdown_go'); },
      onVoteCardTap: (idx) => { this.ui.boardFocus = idx; this.engine.toggleQuickVote(idx); this.sfx.play('move'); },
      onConfirmVotesTap: () => this._confirmQuickVotes(),
      onFinishVoteBannerTap: () => this._finishVoteBanner(),
      onSecretVoteTap: (approve) => this._handleSecretVoteTap(approve),
      onQuickMissionOpenTap: () => this._openMissionTerminalNow(),
      onMissionCardTap: (cardType) => this._handleMissionCardTap(cardType),
      onFinishMissionRevealTap: () => this._finishMissionReveal(),
      onAssassinationTap: (idx) => this._handleAssassinationSelect(idx),
      onRematchTap: () => this._rematch(),
      onBackToSetupTap: () => { this.engine.returnToSetup(); this.sfx.play('back'); },
      onCloseOverlayTap: () => { this.overlay = null; this.sfx.play('back'); },
      onRulesTabTap: (idx) => { this.ui.rulesTab = idx; this.sfx.play('move'); },
      onPauseActionTap: (idx) => { this.ui.pauseFocus = idx; this._activatePauseAction(); },
    };
  }

  init() {
    try {
      const saved = this.platform.loadStorage ? this.platform.loadStorage() : null;
      if (saved) this.engine.loadSavedPreferences(saved);
    } catch {
      // Ignore corrupt storage gracefully.
    }
    this.sprites.loadAll(this.platform.spriteBaseUrl || '', this.platform.embeddedSprites || null);
  }

  _persistPreferences() {
    try {
      if (this.platform.saveStorage) {
        this.platform.saveStorage(this.engine.exportPreferences());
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
    if (key.length === 1 && this.ui.keyboard.value.length < 14 && /[a-zA-Z0-9 çÇáéíóúÁÉÍÓÚãõÃÕâêôÂÊÔ-]/.test(key)) {
      this.ui.keyboard.value += key;
      this.sfx.play('move');
      return true;
    }
    return false;
  }

  _onPhaseChanged(nextPhase) {
    this._fadeAlpha = 0.35;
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
      const resWon = this.engine.state.winner === FACTIONS.RESISTANCE;
      this.animator.spawnVictoryBurst(resWon ? THEME.COLORS.resistance : THEME.COLORS.spy);
      this.sfx.play(resWon ? 'victory' : 'defeat');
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

    const inState = this.input.update(step, gamepads);
    this.ui.confirmHoldSeconds = inState.confirmHoldSeconds;
    if (inState.pressed.size > 0) this.sfx.unlock();

    if (this.engine.state.phase !== this._lastPhase) {
      this._lastPhase = this.engine.state.phase;
      this._onPhaseChanged(this.engine.state.phase);
    }

    // Virtual keyboard modal intercepts all inputs
    if (this.ui.keyboard.open) {
      this._updateVirtualKeyboard(inState.pressed);
      return;
    }

    // Global overlays [Y] History and [-] Rules/Pause (disabled during private open cards)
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

    // Dispatch per phase
    const phase = this.engine.state.phase;
    if (phase === STATES.TITLE) this._updateTitle(inState.pressed);
    else if (phase === STATES.SETUP) this._updateSetup(inState.pressed);
    else if (phase === STATES.ROLE_REVEAL) this._updateRoleReveal(step, inState);
    else if (phase === STATES.TEAM_PROPOSAL) this._updateTeamProposal(step, inState.pressed);
    else if (phase === STATES.TEAM_VOTE) this._updateTeamVote(step, inState.pressed);
    else if (phase === STATES.MISSION_EXECUTION) this._updateMissionExecution(step, inState);
    else if (phase === STATES.MISSION_REVEAL) this._updateMissionReveal(step, inState.pressed);
    else if (phase === STATES.ASSASSINATION) this._updateAssassination(step, inState.pressed);
    else if (phase === STATES.GAME_OVER) this._updateGameOver(inState.pressed);

    // Check phase change immediately for crisp transitions
    if (this.engine.state.phase !== this._lastPhase) {
      this._lastPhase = this.engine.state.phase;
      this._onPhaseChanged(this.engine.state.phase);
    }
  }

  _updateOverlay(pressed) {
    if (pressed.has(ACTIONS.BACK) ||
      (this.overlay === 'HISTORY' && pressed.has(ACTIONS.HISTORY)) ||
      (this.overlay === 'RULES' && pressed.has(ACTIONS.RULES_PAUSE))) {
      this.overlay = null;
      this.sfx.play('back');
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

    // RULES / PAUSE overlay
    if (pressed.has(ACTIONS.PREV_TAB) || pressed.has(ACTIONS.LEFT)) {
      this.ui.rulesTab = (this.ui.rulesTab + 3) % 4;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.NEXT_TAB) || pressed.has(ACTIONS.RIGHT)) {
      this.ui.rulesTab = (this.ui.rulesTab + 1) % 4;
      this.sfx.play('move');
    }
    if (this.ui.rulesTab === 3) {
      if (pressed.has(ACTIONS.UP)) {
        this.ui.pauseFocus = (this.ui.pauseFocus + 3) % 4;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.DOWN)) {
        this.ui.pauseFocus = (this.ui.pauseFocus + 1) % 4;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.CONFIRM)) {
        this._activatePauseAction();
      }
    }
  }

  _activatePauseAction() {
    if (this.ui.pauseFocus === 0) {
      this.overlay = null;
      this.sfx.play('confirm');
    } else if (this.ui.pauseFocus === 1) {
      this.sfx.setMuted(!this.sfx.muted);
      if (!this.sfx.muted) this.sfx.play('confirm');
    } else if (this.ui.pauseFocus === 2) {
      this.overlay = null;
      this.engine.returnToSetup();
      this.sfx.play('back');
    } else {
      this.overlay = null;
      this.engine.returnToTitle();
      this.sfx.play('back');
    }
  }

  _updateTitle(pressed) {
    if (pressed.has(ACTIONS.UP) || pressed.has(ACTIONS.DOWN)) {
      this.ui.titleFocus = 1 - this.ui.titleFocus;
      this.sfx.play('move');
    }
    if (pressed.has(ACTIONS.CONFIRM) || pressed.has(ACTIONS.ADVANCE)) {
      this._activateTitle(this.ui.titleFocus);
    }
  }

  _activateTitle(idx) {
    this.ui.titleFocus = idx;
    this.sfx.play('confirm');
    if (idx === 0) {
      this.engine.goToSetup();
      this.ui.setupTab = 0;
      this.ui.setupFocus = 0;
    } else {
      this.overlay = 'RULES';
      this.ui.rulesTab = 0;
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
        this._activateSetupRow(-1);
      } else if (pressed.has(ACTIONS.RIGHT) || pressed.has(ACTIONS.CONFIRM)) {
        this._activateSetupRow(1);
      }
    } else if (this.ui.setupTab === 1) {
      const count = this.engine.state.players.length;
      if (pressed.has(ACTIONS.LEFT) || pressed.has(ACTIONS.RIGHT)) {
        const next = this.ui.setupFocus % 2 === 0 ? this.ui.setupFocus + 1 : this.ui.setupFocus - 1;
        if (next >= 0 && next < count) {
          this.ui.setupFocus = next;
          this.sfx.play('move');
        }
      } else if (pressed.has(ACTIONS.UP)) {
        this.ui.setupFocus = this.ui.setupFocus - 2 >= 0 ? this.ui.setupFocus - 2 : Math.max(0, count - 1);
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.DOWN)) {
        this.ui.setupFocus = this.ui.setupFocus + 2 < count ? this.ui.setupFocus + 2 : this.ui.setupFocus % 2;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.CONFIRM)) {
        this._openVirtualKeyboard(this.ui.setupFocus);
      } else if (pressed.has(ACTIONS.ACTION_X)) {
        this._togglePlayerBot(this.ui.setupFocus);
      }
    } else {
      const maxRows = 3;
      if (pressed.has(ACTIONS.UP)) {
        this.ui.setupFocus = (this.ui.setupFocus + maxRows - 1) % maxRows;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.DOWN)) {
        this.ui.setupFocus = (this.ui.setupFocus + 1) % maxRows;
        this.sfx.play('move');
      } else if (pressed.has(ACTIONS.LEFT)) {
        this._activateSetupRow(-1);
      } else if (pressed.has(ACTIONS.RIGHT) || pressed.has(ACTIONS.CONFIRM)) {
        this._activateSetupRow(1);
      }
    }
  }

  _activateSetupRow(dir) {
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
          voteMode: cfg.voteMode === VOTE_MODES.ROOM_QUICK ? VOTE_MODES.SECRET_PASS : VOTE_MODES.ROOM_QUICK,
        });
      } else if (this.ui.setupFocus === 1) {
        const idx = TIMER_CHOICES.indexOf(cfg.discussionSeconds);
        const nextIdx = (idx + (dir < 0 ? TIMER_CHOICES.length - 1 : 1)) % TIMER_CHOICES.length;
        this.engine.updateConfig({ discussionSeconds: TIMER_CHOICES[nextIdx] });
      } else if (this.ui.setupFocus === 2) {
        this.engine.updateConfig({ mediatorMode: !cfg.mediatorMode });
      }
    }
    this._persistPreferences();
    this.sfx.play('confirm');
  }

  _togglePlayerBot(idx) {
    const player = this.engine.state.players[idx];
    if (!player) return;
    this.engine.setPlayer(idx, { isBot: !player.isBot });
    this._persistPreferences();
    this.sfx.play('confirm');
  }

  _openVirtualKeyboard(idx) {
    const player = this.engine.state.players[idx];
    if (!player) return;
    this.ui.keyboard = {
      open: true,
      playerIndex: idx,
      targetName: `Assento #${idx + 1}`,
      value: player.name,
      row: 0,
      col: 0,
    };
    this.sfx.play('confirm');
  }

  _updateVirtualKeyboard(pressed) {
    const kb = this.ui.keyboard;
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
      kb.row = (kb.row + VIRTUAL_KB_ROWS.length - 1) % VIRTUAL_KB_ROWS.length;
      kb.col = Math.min(kb.col, VIRTUAL_KB_ROWS[kb.row].length - 1);
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.DOWN)) {
      kb.row = (kb.row + 1) % VIRTUAL_KB_ROWS.length;
      kb.col = Math.min(kb.col, VIRTUAL_KB_ROWS[kb.row].length - 1);
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.LEFT)) {
      const len = VIRTUAL_KB_ROWS[kb.row].length;
      kb.col = (kb.col + len - 1) % len;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.RIGHT)) {
      const len = VIRTUAL_KB_ROWS[kb.row].length;
      kb.col = (kb.col + 1) % len;
      this.sfx.play('move');
    } else if (pressed.has(ACTIONS.CONFIRM)) {
      const key = VIRTUAL_KB_ROWS[kb.row][kb.col];
      if (key === 'OK') {
        this._commitVirtualKeyboard();
      } else if (key === 'APAGAR') {
        kb.value = kb.value.slice(0, -1);
        this.sfx.play('back');
      } else if (key === 'LIMPAR') {
        kb.value = '';
        this.sfx.play('back');
      } else if (key === 'ESPAÇO') {
        if (kb.value.length < 14 && kb.value.length > 0) kb.value += ' ';
        this.sfx.play('move');
      } else if (kb.value.length < 14) {
        kb.value += kb.value.length === 0 || kb.value.endsWith(' ') ? key : key.toLowerCase();
        this.sfx.play('move');
      }
    }
  }

  _commitVirtualKeyboard() {
    this.engine.setPlayer(this.ui.keyboard.playerIndex, { name: this.ui.keyboard.value });
    this.ui.keyboard.open = false;
    this._persistPreferences();
    this.sfx.play('confirm');
  }

  _startMatch() {
    this._persistPreferences();
    this.engine.startMatch();
    this.sfx.play('confirm');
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
      this.engine.submitSecretVote(approve);
      this.ui.secretVoteChoice = null;
      this.sfx.play('curtain_closed');
    } else {
      this.ui.secretVoteChoice = approve;
      this.sfx.play('move');
    }
  }

  _updateTeamVote(step, pressed) {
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
        if (this.ui.voteCountdown === 0 || pressed.has(ACTIONS.CONFIRM)) {
          this.ui.voteCountdown = 0;
          this.sfx.play('countdown_go');
        }
        return;
      }

      // If all players are Bots, auto-submit quick votes smoothly
      if (this.engine.state.players.every((p) => p.isBot)) {
        this.ui.botActionTimer -= step;
        if (this.ui.botActionTimer <= 0) this._confirmQuickVotes();
        return;
      }

      this._moveGridFocus(pressed, this.engine.state.players.length);
      if (pressed.has(ACTIONS.CONFIRM)) {
        const p = this.engine.state.players[this.ui.boardFocus];
        if (p && !p.isBot) {
          this.engine.toggleQuickVote(p.id);
          this.sfx.play('move');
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
        this.engine.submitSecretVote(this.botAI.voteTeam(voter, this.engine.state));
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
      this.engine.submitSecretVote(this.ui.secretVoteChoice);
      this.ui.secretVoteChoice = null;
      this.sfx.play('curtain_closed');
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
        // Keep identical neutral sound to prevent audible leak!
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
          // Neutral sound on Resistance block to guarantee anti-leak parity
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
          this.sfx.vibrate(90);
        } else {
          this.sfx.play('success');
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
    const docked = Boolean(this.platform.isDocked && this.platform.isDocked());
    const shake = this.animator.getShakeOffset();

    ctx.save();
    ctx.translate(shake.x, shake.y);
    drawBackground(ctx, this.animator, docked);

    const state = this.engine.state;
    this.ui.requiredTeamSize = this.engine.getCurrentMissionConfig().teamSize;
    this.ui.currentSecretVoter = this.engine.getCurrentSecretVoter();

    if (state.phase === STATES.TITLE) {
      renderTitleScreen(ctx, this.ui, this.sprites, this.animator, this._hitBoxes);
    } else if (state.phase === STATES.SETUP) {
      renderSetupScreen(ctx, state, this.ui, this.sprites, this._hitBoxes);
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
      renderRulesOverlay(ctx, state, this.ui, this.sprites, this.sfx.muted, this._hitBoxes);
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
