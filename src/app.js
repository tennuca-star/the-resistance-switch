import {
  GameEngine,
  STATES,
  VOTE_MODES,
  REVEAL_MODES,
  CONTROL_MODES,
  MISSION_CARDS,
} from './core/game-engine.js';
import { BotAI } from './core/bot-ai.js';
import { FACTIONS, MODES, ROLES } from './core/rules.js';
import { InputManager, ACTIONS } from './input/input-manager.js';
import { SoundFX } from './audio/sound-fx.js';
import { Animator } from './render/animator.js';
import { SpriteBank } from './render/sprites.js';
import { THEME, font, setFont } from './render/theme.js';
import { diagActionLabel } from './platform/diagnostics.js';
import { drawBackground, drawRoundedRect, drawFocusGlowRect, VIRTUAL_KB_ROWS, IP_KB_ROWS, drawVirtualKeyboard, computePlayerGridLayout } from './render/ui-components.js';
import { renderTitleScreen, renderSetupScreen } from './render/screens/title-setup.js';
import { renderRoleRevealScreen } from './render/screens/role-reveal.js';
import { renderTeamProposalScreen, renderTeamVoteScreen } from './render/screens/board-vote.js';
import {
  renderMissionExecutionScreen,
  renderMissionRevealScreen,
  renderAssassinationScreen,
  renderGameOverScreen,
} from './render/screens/mission-endgame.js';
import { renderHistoryOverlay, renderRulesOverlay } from './render/screens/overlays.js';
import {
  APP_VERSION,
  checkForUpdate,
  downloadAndInstallUpdate,
  shouldReportProgress,
} from './platform/updater.js';

const TIMER_CHOICES = [0, 120, 180, 300];
const VOLUME_STEPS = [0, 0.4, 0.7, 1.0];
const CONTROL_ORDER = [
  CONTROL_MODES.SINGLE_CONTROLLER,
  CONTROL_MODES.MULTI_CONTROLLER,
  CONTROL_MODES.PAIRS_CONTROLLER,
];

export class ResistanceApp {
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
