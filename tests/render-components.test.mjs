import test from 'node:test';
import assert from 'node:assert/strict';
import { THEME } from '../src/render/theme.js';
import {
  computePlayerGridLayout,
  drawBackground,
  drawHudHeader,
  drawPlayerCard,
  drawControlBar,
  drawHoldRing,
  drawVirtualKeyboard,
  VIRTUAL_KB_ROWS,
} from '../src/render/ui-components.js';
import { SpriteBank } from '../src/render/sprites.js';
import { Animator } from '../src/render/animator.js';
import { GameEngine } from '../src/core/game-engine.js';

function createMockCtx() {
  const calls = [];
  return new Proxy({ calls }, {
    get(target, prop) {
      if (prop === 'calls') return target.calls;
      if (prop === 'measureText') return (t) => ({ width: String(t).length * 10 });
      if (prop === 'createLinearGradient' || prop === 'createRadialGradient') {
        return () => ({ addColorStop() {} });
      }
      return (...args) => { target.calls.push(prop); };
    },
    set() { return true; },
  });
}

test('computePlayerGridLayout keeps every card strictly inside 5% Safe Zone with zero overlap for 5..10 players (Review Focus #5)', () => {
  for (let count = 5; count <= 10; count++) {
    const rects = computePlayerGridLayout(count);
    assert.equal(rects.length, count);
    for (let i = 0; i < rects.length; i++) {
      const r = rects[i];
      assert.ok(r.x >= THEME.SAFE.left, `count=${count} i=${i} x=${r.x}`);
      assert.ok(r.x + r.w <= THEME.SAFE.right, `count=${count} i=${i} right=${r.x + r.w}`);
      assert.ok(r.y >= 172 && r.y + r.h <= 612, `count=${count} i=${i} y=${r.y}..${r.y + r.h}`);
      for (let j = i + 1; j < rects.length; j++) {
        const o = rects[j];
        const overlaps = r.x < o.x + o.w && r.x + r.w > o.x && r.y < o.y + o.h && r.y + r.h > o.y;
        assert.equal(overlaps, false, `overlap count=${count} ${i} vs ${j}`);
      }
    }
  }
});

test('SpriteBank vector fallbacks, Animator, and UI components render cleanly on mock Canvas 2D context', () => {
  const ctx = createMockCtx();
  const sprites = new SpriteBank();
  const animator = new Animator();
  animator.triggerShake(8, 0.25);
  animator.spawnVictoryBurst('#0EA5E9');
  animator.update(0.016);
  assert.ok(animator.particles.length > 0);

  assert.doesNotThrow(() => drawBackground(ctx, animator, true));
  for (const key of [
    'resistance_shield', 'spy_mask', 'commander_star', 'bodyguard_shield',
    'false_commander', 'assassin_crosshair', 'deep_cover', 'blind_spy',
    'leader_crown', 'card_success', 'card_sabotage', 'skull_alert',
  ]) {
    assert.doesNotThrow(() => sprites.draw(ctx, key, 100, 100, 64));
  }

  const engine = new GameEngine({ rng: () => 0.2 });
  engine.setPlayerCount(8);
  engine.startMatch();
  const rects = computePlayerGridLayout(8);
  assert.doesNotThrow(() => drawHudHeader(ctx, engine.state, animator, { enabled: true, remaining: 145, paused: false }, sprites));
  assert.doesNotThrow(() => drawPlayerCard(ctx, rects[0], engine.state.players[0], { focused: true, isLeader: true, selected: true }, sprites, animator));
  assert.doesNotThrow(() => drawControlBar(ctx, [{ button: 'A', label: 'Selecionar' }, { button: 'Y', label: 'Histórico' }]));
  assert.doesNotThrow(() => drawHoldRing(ctx, 640, 420, 52, 0.5, 'Segure A', '#FACC15'));
  assert.doesNotThrow(() => drawVirtualKeyboard(ctx, { value: 'LUCAS', row: 0, col: 0, targetName: 'Jogador 1' }));
  assert.ok(VIRTUAL_KB_ROWS.length >= 4);
});
