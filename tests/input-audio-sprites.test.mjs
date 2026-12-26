import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { InputManager, ACTIONS } from '../src/input/input-manager.js';
import { SoundFX } from '../src/audio/sound-fx.js';

test('InputManager ignores stick jitter inside deadzone 0.45 and resets hold cleanly on early release (Review Focus #3 & #5)', () => {
  const input = new InputManager();
  const jitterPad = { buttons: Array(16).fill({ pressed: false }), axes: [0.35, -0.44, 0, 0] };
  const frame1 = input.update(0.016, [jitterPad]);
  assert.equal(frame1.pressed.size, 0);

  // Hold A for 0.5s (< 0.8s) then release => resets to 0
  input.setKeyState('Enter', true);
  let state = input.update(0.5, []);
  assert.ok(state.confirmHoldSeconds >= 0.49 && state.confirmHoldSeconds < 0.8);
  input.setKeyState('Enter', false);
  state = input.update(0.016, []);
  assert.equal(state.confirmHoldSeconds, 0);

  // D-Pad repeat: initial press, wait 0.25s (no repeat), wait 0.10s (past 0.30s => repeat!)
  input.setKeyState('ArrowRight', true);
  assert.equal(input.update(0.016, []).pressed.has(ACTIONS.RIGHT), true);
  assert.equal(input.update(0.25, []).pressed.has(ACTIONS.RIGHT), false);
  assert.equal(input.update(0.10, []).pressed.has(ACTIONS.RIGHT), true);
  input.setKeyState('ArrowRight', false);
  input.update(0.016, []);

  // Switch gamepad A button (index 1 in standard Switch position layout, or button 0/1 check)
  const btns = Array.from({ length: 16 }, () => ({ pressed: false }));
  btns[1] = { pressed: true }; // Switch A (right face button)
  const padState = input.update(0.016, [{ buttons: btns, axes: [0, 0, 0, 0] }]);
  assert.equal(padState.pressed.has(ACTIONS.CONFIRM), true);
});

test('SoundFX degrades safely without AudioContext and never throws', () => {
  const sfx = new SoundFX();
  assert.doesNotThrow(() => sfx.play('confirm'));
  assert.doesNotThrow(() => sfx.play('curtain_closed'));
  assert.doesNotThrow(() => sfx.play('victory'));
  sfx.setMuted(true);
  assert.equal(sfx.muted, true);
});

test('all 12 sprite PNGs and Switch icon.jpg exist at 256x256 in assets and romfs', () => {
  const names = [
    'resistance_shield', 'spy_mask', 'commander_star', 'bodyguard_shield',
    'false_commander', 'assassin_crosshair', 'deep_cover', 'blind_spy',
    'leader_crown', 'card_success', 'card_sabotage', 'skull_alert',
  ];
  for (const name of names) {
    for (const dir of ['assets/sprites', 'romfs/sprites']) {
      const file = path.resolve(dir, `${name}.png`);
      assert.equal(fs.existsSync(file), true, `Missing sprite ${file}`);
      const buf = fs.readFileSync(file);
      assert.equal(buf.readUInt32BE(16), 256);
      assert.equal(buf.readUInt32BE(20), 256);
    }
  }
  const icon = path.resolve('icon.jpg');
  assert.equal(fs.existsSync(icon), true);
  assert.ok(fs.statSync(icon).size > 2000);
});
