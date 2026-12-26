import test from 'node:test';
import assert from 'node:assert/strict';
import { GameEngine, STATES, CONTROL_MODES, MISSION_CARDS } from '../src/core/game-engine.js';
import { ResistanceApp } from '../src/app.js';
import {
  APP_VERSION,
  normalizeUpdateServerUrl,
  compareSemver,
  checkForUpdate,
  downloadAndInstallUpdate,
} from '../src/platform/updater.js';

test('GameEngine exports and restores full mid-match pause snapshot (lunch break pause/resume)', () => {
  const engine = new GameEngine({ rng: () => 0.25 });
  engine.goToSetup();
  engine.setPlayerCount(8);
  engine.startMatch();
  while (engine.state.phase === STATES.ROLE_REVEAL) {
    engine.openRevealCard();
    engine.confirmRevealSeen();
  }
  // Complete Mission 1
  engine.toggleTeamMember(0);
  engine.toggleTeamMember(1);
  engine.toggleTeamMember(2);
  engine.submitProposedTeam();
  engine.submitQuickVotes();
  engine.finishVoteBanner();
  while (engine.state.phase === STATES.MISSION_EXECUTION) {
    engine.openMissionTerminal();
    engine.selectMissionCard(MISSION_CARDS.SUCCESS);
    engine.confirmMissionCard();
  }
  while (engine.state.missionReveal.revealedCount < engine.state.missionReveal.cards.length) {
    engine.advanceMissionReveal();
  }
  engine.finishMissionReveal();
  assert.equal(engine.state.missionIndex, 1);
  assert.equal(engine.state.resistanceScore, 1);

  const snapshot = engine.exportMatchSnapshot();
  assert.ok(snapshot && snapshot.missionIndex === 1 && snapshot.players.length === 8);

  const restored = new GameEngine();
  assert.equal(restored.resumeMatchSnapshot(snapshot), true);
  assert.equal(restored.state.phase, STATES.TEAM_PROPOSAL);
  assert.equal(restored.state.missionIndex, 1);
  assert.equal(restored.state.resistanceScore, 1);
  assert.equal(restored.state.players[0].role, engine.state.players[0].role);
  assert.equal(restored.state.history.length, engine.state.history.length);
});

test('updater normalizes PC IP, compares semver, checks manifest, and verifies NRO0 magic before writing to SD', async () => {
  assert.equal(normalizeUpdateServerUrl('192.168.1.25'), 'http://192.168.1.25:8787');
  assert.equal(normalizeUpdateServerUrl('http://192.168.1.25:9000/'), 'http://192.168.1.25:9000');
  assert.equal(normalizeUpdateServerUrl(''), null);

  assert.equal(compareSemver('1.1.0', '1.0.0'), 1);
  assert.equal(compareSemver('1.0.0', '1.0.0'), 0);
  assert.equal(compareSemver('1.0.0', '1.2.0'), -1);

  const mockManifest = {
    version: '1.2.0',
    buildDate: '2026-12-27',
    changelog: 'Tema Natalino + ajustes visuais',
    nroPath: '/the-resistance-switch.nro',
    sizeBytes: 64,
  };
  const check = await checkForUpdate({
    serverUrl: '192.168.1.25',
    currentVersion: APP_VERSION,
    fetchImpl: async () => ({ ok: true, json: async () => mockManifest }),
  });
  assert.equal(check.ok, true);
  assert.equal(check.hasUpdate, true);
  assert.equal(check.remoteVersion, '1.2.0');

  // Rejects corrupted / non-NRO binary so SD card app is never bricked!
  const badBuf = new Uint8Array(64);
  const badInstall = await downloadAndInstallUpdate({
    serverUrl: 'http://192.168.1.25:8787',
    manifest: mockManifest,
    fetchImpl: async () => ({ ok: true, arrayBuffer: async () => badBuf.buffer }),
    writeBinary: () => { throw new Error('Should not write invalid NRO'); },
  });
  assert.equal(badInstall.ok, false);

  // Accepts valid NRO0 magic at byte offset 16 (standard Switch NRO header!)
  const validBuf = new Uint8Array(64);
  validBuf[16] = 0x4e; // 'N'
  validBuf[17] = 0x52; // 'R'
  validBuf[18] = 0x4f; // 'O'
  validBuf[19] = 0x30; // '0'
  let writtenBytes = 0;
  const sdFiles = new Map([['sdmc:/switch/the-resistance-switch.nro', new Uint8Array(32)]]);
  const goodInstall = await downloadAndInstallUpdate({
    serverUrl: 'http://192.168.1.25:8787',
    manifest: mockManifest,
    fetchImpl: async () => ({ ok: true, arrayBuffer: async () => validBuf.buffer }),
    writeBinary: (path, bytes) => { writtenBytes = bytes.byteLength; sdFiles.set(path, bytes); },
    renameSync: (from, to) => {
      if (!sdFiles.has(from)) throw new Error('ENOENT');
      sdFiles.set(to, sdFiles.get(from));
      sdFiles.delete(from);
    },
    removeSync: (path) => {
      if (!sdFiles.delete(path)) throw new Error('ENOENT');
    },
  });
  assert.equal(goodInstall.ok, true);
  assert.equal(writtenBytes, 64);
  assert.equal(sdFiles.get('sdmc:/switch/the-resistance-switch.nro').byteLength, 64);
  assert.ok(sdFiles.has('sdmc:/switch/the-resistance-switch-backup.nro'), 'backup da versão anterior');
});

test('8 connected Switch controllers cast simultaneous individual votes in MULTI_CONTROLLER mode', () => {
  const app = new ResistanceApp({
    platform: {
      isDocked: () => true,
      loadStorage: () => null,
      saveStorage: () => {},
      spriteBaseUrl: '',
      embeddedSprites: null,
    },
    rng: () => 0.2,
  });
  app.init();
  app.engine.goToSetup();
  app.engine.updateConfig({ controlMode: CONTROL_MODES.MULTI_CONTROLLER });
  app.engine.setPlayerCount(8);
  app.engine.startMatch();
  while (app.engine.state.phase === STATES.ROLE_REVEAL) {
    app.engine.openRevealCard();
    app.engine.confirmRevealSeen();
  }
  app.update(0.016, []);
  app.engine.toggleTeamMember(0);
  app.engine.toggleTeamMember(1);
  app.engine.toggleTeamMember(2);
  app.engine.submitProposedTeam();
  app.update(0.016, []);
  app.ui.voteCountdown = 0;

  // Build 8 gamepads: pads 0..4 press A (Approve, button 1), pads 5..7 press B (Reject, button 0)
  const makePad = (btnIdx) => {
    const buttons = Array.from({ length: 16 }, () => ({ pressed: false }));
    buttons[btnIdx] = { pressed: true };
    return { buttons, axes: [0, 0, 0, 0] };
  };
  const pads = [
    makePad(1), makePad(1), makePad(1), makePad(1), makePad(1),
    makePad(0), makePad(0), makePad(0),
  ];
  app.update(0.016, pads);
  assert.equal(app.ui.connectedGamepads, 8);
  for (let i = 0; i < 5; i++) assert.equal(app.engine.state.quickVotes[i], true);
  for (let i = 5; i < 8; i++) assert.equal(app.engine.state.quickVotes[i], false);
});
