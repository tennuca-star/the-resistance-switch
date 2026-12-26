import {
  FAMILY_ROSTER,
  FACTIONS,
  MODES,
  ROLES,
  DEFAULT_COMPLETE_ROLES,
  getMissionConfig,
  reconcileRoleOptions,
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
