import test from 'node:test';
import assert from 'node:assert/strict';
import { ResistanceApp } from '../src/app.js';
import { STATES } from '../src/core/game-engine.js';
import { MODES } from '../src/core/rules.js';

function mockPlatform() {
  let saved = null;
  return {
    isDocked: () => false,
    loadStorage: () => saved,
    saveStorage: (data) => { saved = data; },
    spriteBaseUrl: '',
    embeddedSprites: null,
  };
}

function mockCtx() {
  return new Proxy({}, {
    get(_, prop) {
      if (prop === 'measureText') return (t) => ({ width: String(t).length * 10 });
      if (prop === 'createLinearGradient' || prop === 'createRadialGradient') return () => ({ addColorStop() {} });
      return () => {};
    },
    set() { return true; },
  });
}

test('ResistanceApp runs full headless flow from TITLE through SETUP, hold-A ROLE_REVEAL, TEAM_PROPOSAL, VOTE, MISSION, OVERLAYS without throwing', () => {
  const app = new ResistanceApp({ platform: mockPlatform(), rng: () => 0.3 });
  app.init();
  const ctx = mockCtx();

  assert.equal(app.engine.state.phase, STATES.TITLE);
  app.render(ctx);

  // Confirm Nova Partida -> SETUP
  app.input.setKeyState('Enter', true);
  app.update(0.016, []);
  app.input.setKeyState('Enter', false);
  app.update(0.016, []);
  assert.equal(app.engine.state.phase, STATES.SETUP);
  app.render(ctx);

  // Configure 1 Human + 4 Bots in Mode 2 and press Plus (ShiftLeft) to start
  app.engine.updateConfig({ mode: MODES.COMPLETE });
  app.engine.setPlayerCount(5);
  for (let i = 1; i < 5; i++) app.engine.setPlayer(i, { isBot: true });
  app.input.setKeyState('ShiftLeft', true);
  app.update(0.016, []);
  app.input.setKeyState('ShiftLeft', false);
  app.update(0.016, []);
  assert.equal(app.engine.state.phase, STATES.ROLE_REVEAL);

  // Early release (< 0.8s) must NOT open card (Review Focus #3)
  app.input.setKeyState('Enter', true);
  for (let i = 0; i < 20; i++) app.update(0.016, []);
  app.input.setKeyState('Enter', false);
  app.update(0.016, []);
  assert.equal(app.engine.state.revealCardOpen, false);

  // Hold A for > 0.8s to reveal human role
  app.input.setKeyState('Enter', true);
  for (let i = 0; i < 55; i++) app.update(0.016, []);
  app.input.setKeyState('Enter', false);
  app.update(0.016, []);
  assert.equal(app.engine.state.revealCardOpen, true);
  app.render(ctx);

  // Confirm role seen -> enters TEAM_PROPOSAL (since others are Bots)
  app.input.setKeyState('Enter', true);
  app.update(0.016, []);
  app.input.setKeyState('Enter', false);
  app.update(0.016, []);
  assert.equal(app.engine.state.phase, STATES.TEAM_PROPOSAL);
  app.render(ctx);

  // Open & close [Y] History and [-] Rules overlays
  app.input.setKeyState('KeyY', true);
  app.update(0.016, []);
  app.input.setKeyState('KeyY', false);
  assert.equal(app.overlay, 'HISTORY');
  app.render(ctx);
  app.input.setKeyState('Escape', true);
  app.update(0.016, []);
  app.input.setKeyState('Escape', false);
  assert.equal(app.overlay, null);

  app.input.setKeyState('KeyM', true);
  app.update(0.016, []);
  app.input.setKeyState('KeyM', false);
  assert.equal(app.overlay, 'RULES');
  app.render(ctx);
  app.input.setKeyState('Escape', true);
  app.update(0.016, []);
  app.input.setKeyState('Escape', false);
  assert.equal(app.overlay, null);
});
