import test from 'node:test';
import assert from 'node:assert/strict';
import {
  FACTIONS, MODES, ROLES, ROLE_META, MISSION_TABLE, DEFAULT_COMPLETE_ROLES,
  getMissionConfig, reconcileRoleOptions, buildRoleDeck, assignRoles, computeRoleKnowledge,
} from '../src/core/rules.js';

test('MISSION_TABLE matches official 5-10 player counts and Mission 4 two-sabotage rule', () => {
  assert.deepEqual(MISSION_TABLE[5], { resistance: 3, spies: 2, missions: [2, 3, 2, 3, 3], failsRequired: [1, 1, 1, 1, 1] });
  assert.deepEqual(MISSION_TABLE[6], { resistance: 4, spies: 2, missions: [2, 3, 4, 3, 4], failsRequired: [1, 1, 1, 1, 1] });
  assert.deepEqual(MISSION_TABLE[7], { resistance: 4, spies: 3, missions: [2, 3, 3, 4, 4], failsRequired: [1, 1, 1, 2, 1] });
  assert.deepEqual(MISSION_TABLE[8], { resistance: 5, spies: 3, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] });
  assert.deepEqual(MISSION_TABLE[9], { resistance: 6, spies: 3, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] });
  assert.deepEqual(MISSION_TABLE[10], { resistance: 6, spies: 4, missions: [3, 4, 4, 5, 5], failsRequired: [1, 1, 1, 2, 1] });
  assert.deepEqual(getMissionConfig(8, 3), { teamSize: 5, failsRequired: 2 });
  assert.deepEqual(getMissionConfig(6, 3), { teamSize: 3, failsRequired: 1 });
  assert.throws(() => getMissionConfig(4, 0));
  assert.throws(() => getMissionConfig(11, 0));
});

test('reconcileRoleOptions enforces faction caps and 5-player Bodyguard balance (Review Focus #1)', () => {
  const capped = reconcileRoleOptions(5, MODES.COMPLETE, {
    bodyguard: true, falseCommander: true, deepCover: true, blindSpy: true,
  });
  const extraSpies = [capped.options.falseCommander, capped.options.deepCover, capped.options.blindSpy].filter(Boolean).length;
  assert.equal(extraSpies, 1);
  assert.equal(buildRoleDeck(5, MODES.COMPLETE, capped.options).length, 5);

  const balanced = reconcileRoleOptions(5, MODES.COMPLETE, {
    bodyguard: true, falseCommander: false, deepCover: false, blindSpy: false,
  });
  assert.equal(balanced.options.falseCommander || balanced.options.deepCover, true);

  // Classic mode ignores special role toggles
  const classicDeck = buildRoleDeck(8, MODES.CLASSIC, DEFAULT_COMPLETE_ROLES);
  assert.equal(classicDeck.filter((r) => r === ROLES.RESISTANCE).length, 5);
  assert.equal(classicDeck.filter((r) => r === ROLES.SPY).length, 3);
});

test('assignRoles assigns exact faction counts and metadata', () => {
  const basePlayers = Array.from({ length: 8 }, (_, i) => ({ id: i, name: `P${i + 1}`, isBot: false }));
  const assigned = assignRoles(basePlayers, MODES.COMPLETE, DEFAULT_COMPLETE_ROLES, () => 0.5);
  assert.equal(assigned.length, 8);
  assert.equal(assigned.filter((p) => p.faction === FACTIONS.RESISTANCE).length, 5);
  assert.equal(assigned.filter((p) => p.faction === FACTIONS.SPY).length, 3);
  assert.equal(assigned.some((p) => p.role === ROLES.COMMANDER), true);
  assert.equal(assigned.some((p) => p.role === ROLES.ASSASSIN), true);
  assert.equal(assigned.some((p) => p.role === ROLES.BODYGUARD), true);
  assert.equal(assigned.some((p) => p.role === ROLES.FALSE_COMMANDER), true);
  for (const roleId of Object.values(ROLES)) {
    assert.ok(ROLE_META[roleId].name && ROLE_META[roleId].color && ROLE_META[roleId].spriteKey);
  }
});

test('computeRoleKnowledge obeys all Mode 2 visibility rules (Commander, Bodyguard, Deep Cover, Blind Spy)', () => {
  const players = [
    { id: 0, name: 'Ana', role: ROLES.COMMANDER, faction: FACTIONS.RESISTANCE },
    { id: 1, name: 'Beto', role: ROLES.BODYGUARD, faction: FACTIONS.RESISTANCE },
    { id: 2, name: 'Caio', role: ROLES.RESISTANCE, faction: FACTIONS.RESISTANCE },
    { id: 3, name: 'Dani', role: ROLES.ASSASSIN, faction: FACTIONS.SPY },
    { id: 4, name: 'Edu', role: ROLES.FALSE_COMMANDER, faction: FACTIONS.SPY },
    { id: 5, name: 'Fabi', role: ROLES.DEEP_COVER, faction: FACTIONS.SPY },
    { id: 6, name: 'Guga', role: ROLES.BLIND_SPY, faction: FACTIONS.SPY },
  ];

  const cmdKnows = computeRoleKnowledge(players[0], players).knownPlayers.map((p) => p.id).sort((a, b) => a - b);
  assert.deepEqual(cmdKnows, [3, 4, 6]); // sees Assassin, False Commander, Blind Spy; NOT Deep Cover

  const bgInfo = computeRoleKnowledge(players[1], players);
  assert.deepEqual(bgInfo.knownPlayers.map((p) => p.id).sort((a, b) => a - b), [0, 4]);
  // Labels must be identical so Bodyguard cannot tell Commander from False Commander
  assert.equal(bgInfo.knownPlayers[0].label, bgInfo.knownPlayers[1].label);

  const resKnows = computeRoleKnowledge(players[2], players).knownPlayers;
  assert.deepEqual(resKnows, []);

  const spyKnows = computeRoleKnowledge(players[3], players).knownPlayers.map((p) => p.id).sort((a, b) => a - b);
  assert.deepEqual(spyKnows, [4, 5]); // sees other Spies except Blind Spy and self

  const blindKnows = computeRoleKnowledge(players[6], players).knownPlayers;
  assert.deepEqual(blindKnows, []); // Blind Spy sees nobody
});
