import {
  FAMILY_ROSTER,
  FACTIONS,
  MODES,
  ROLES,
  ROLE_META,
  DEFAULT_COMPLETE_ROLES,
  getMissionConfig,
  reconcileRoleOptions,
  buildRoleDeck,
  assignRoles,
  computeRoleKnowledge,
  buildNightNarrationSteps,
  shuffle,
} from './rules.js';

export const STATES = Object.freeze({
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

export const VOTE_MODES = Object.freeze({
  ROOM_QUICK: 'ROOM_QUICK',
  SECRET_PASS: 'SECRET_PASS',
});

export const REVEAL_MODES = Object.freeze({
  DIGITAL_PASS: 'DIGITAL_PASS',
  TABLE_EYES_CLOSED: 'TABLE_EYES_CLOSED',
});

export const CONTROL_MODES = Object.freeze({
  SINGLE_CONTROLLER: 'SINGLE_CONTROLLER',
  MULTI_CONTROLLER: 'MULTI_CONTROLLER',
  PAIRS_CONTROLLER: 'PAIRS_CONTROLLER',
});

export const MISSION_CARDS = Object.freeze({
  SUCCESS: 'SUCCESS',
  SABOTAGE: 'SABOTAGE',
});

export function getPlayerMissionBadges(playerId, missionResults = []) {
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

export function validateMatchSnapshot(snapshot) {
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

export class GameEngine {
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
