import test from 'node:test';
import assert from 'node:assert/strict';
import { FAMILY_ROSTER, MODES, ROLES, FACTIONS, buildNightNarrationSteps } from '../src/core/rules.js';
import { GameEngine, STATES, REVEAL_MODES, CONTROL_MODES, getPlayerMissionBadges } from '../src/core/game-engine.js';
import { InputManager, ACTIONS } from '../src/input/input-manager.js';
import { SoundFX } from '../src/audio/sound-fx.js';

test('FAMILY_ROSTER contains all 18 requested cousins including Bruna 1 and Bruna 2', () => {
  const expected = [
    'Thiago', 'Bruna 1', 'Bruna 2', 'Yasmin', 'Caio', 'Jennifer',
    'Letícia', 'Mateus', 'João', 'Fernanda', 'Lara', 'Israel',
    'Juliane', 'Louro', 'Nana', 'Igor', 'Luana', 'Luan',
  ];
  assert.deepEqual(FAMILY_ROSTER, expected);
});

test('GameEngine toggles cousins from family roster into active seats and respects 5..10 limits', () => {
  const engine = new GameEngine({ rng: () => 0.3 });
  engine.goToSetup();
  assert.equal(engine.state.players[0].name, 'Thiago');

  // Toggle a cousin who is not yet in the first 8 (e.g., Fernanda at index 9)
  assert.equal(engine.toggleFamilyMember(9), true);
  assert.equal(engine.state.config.playerCount, 9);
  assert.equal(engine.state.players.some((p) => p.name === 'Fernanda'), true);

  // Removing down to 5 works, cannot remove below 5
  while (engine.state.config.playerCount > 5) {
    const activeIds = engine.getSelectedFamilyIndices();
    engine.toggleFamilyMember(activeIds[activeIds.length - 1]);
  }
  assert.equal(engine.state.config.playerCount, 5);
  assert.equal(engine.toggleFamilyMember(engine.getSelectedFamilyIndices()[0]), false);
});

test('buildNightNarrationSteps generates exact Mode 2 eyes-closed ritual based on active roles', () => {
  const steps = buildNightNarrationSteps(MODES.COMPLETE, {
    bodyguard: true, falseCommander: true, deepCover: false, blindSpy: false,
  });
  assert.ok(steps.length >= 5);
  assert.ok(steps.some((s) => /olhos/i.test(s.title)));
  assert.ok(steps.some((s) => /Comandante/i.test(s.title)));
  assert.ok(steps.some((s) => /Guarda-Costas/i.test(s.title)));

  const classicSteps = buildNightNarrationSteps(MODES.CLASSIC, {});
  assert.equal(classicSteps.some((s) => /Guarda-Costas/i.test(s.title)), false);
  assert.ok(classicSteps.some((s) => /Espiões/i.test(s.title)));
});

test('TABLE_EYES_CLOSED reveal mode runs guided narration steps cleanly before TEAM_PROPOSAL', () => {
  const engine = new GameEngine({ rng: () => 0.3 });
  engine.goToSetup();
  engine.updateConfig({
    mode: MODES.COMPLETE,
    revealMode: REVEAL_MODES.TABLE_EYES_CLOSED,
    controlMode: CONTROL_MODES.MULTI_CONTROLLER,
    graphicsQuality: 'HIGH',
  });
  engine.startMatch();
  assert.equal(engine.state.phase, STATES.ROLE_REVEAL);
  // Revelação digital primeiro (cada um sabe o próprio papel);
  // o ritual de olhos fechados vem depois.
  assert.equal(engine.state.nightNarration.pending, true);
  assert.equal(engine.state.nightNarration.active, false);

  let guard = 0;
  while (!engine.state.nightNarration.active && guard < 30) {
    guard++;
    if (!engine.state.revealCardOpen) engine.openRevealCard();
    engine.confirmRevealSeen();
  }
  assert.equal(engine.state.nightNarration.active, true);
  assert.equal(engine.state.nightNarration.stepIndex, 0);

  guard = 0;
  while (engine.state.phase === STATES.ROLE_REVEAL && guard < 20) {
    guard++;
    engine.advanceNightNarration();
  }
  assert.equal(engine.state.phase, STATES.TEAM_PROPOSAL);
});

test('getPlayerMissionBadges returns per-mission visual trail (null, RESISTANCE, or SPY) without numbers/percentages', () => {
  const missionResults = [
    { missionNumber: 1, teamIds: [0, 1, 2], sabotageCount: 1, outcome: FACTIONS.SPY },
    { missionNumber: 2, teamIds: [1, 3, 4], sabotageCount: 0, outcome: FACTIONS.RESISTANCE },
    null,
    null,
    null,
  ];
  assert.deepEqual(getPlayerMissionBadges(0, missionResults), [FACTIONS.SPY, null, null, null, null]);
  assert.deepEqual(getPlayerMissionBadges(1, missionResults), [FACTIONS.SPY, FACTIONS.RESISTANCE, null, null, null]);
  assert.deepEqual(getPlayerMissionBadges(5, missionResults), [null, null, null, null, null]);
});

test('InputManager tracks per-gamepad presses for multi-controller voting and SoundFX supports volume & rumble settings', () => {
  const input = new InputManager();
  const pad0Btns = Array.from({ length: 16 }, () => ({ pressed: false }));
  const pad1Btns = Array.from({ length: 16 }, () => ({ pressed: false }));
  pad0Btns[1] = { pressed: true }; // Pad 0 presses A (Approve)
  pad1Btns[0] = { pressed: true }; // Pad 1 presses B (Reject)

  const state = input.update(0.016, [
    { buttons: pad0Btns, axes: [0, 0, 0, 0] },
    { buttons: pad1Btns, axes: [0, 0, 0, 0] },
  ]);
  assert.equal(state.perPadPressed[0].has(ACTIONS.CONFIRM), true);
  assert.equal(state.perPadPressed[1].has(ACTIONS.BACK), true);

  const sfx = new SoundFX();
  sfx.setVolume(0.5);
  sfx.setRumble(false);
  assert.equal(sfx.volume, 0.5);
  assert.equal(sfx.rumbleEnabled, false);
});
