import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { ResistanceApp } from '../src/app.js';
import { STATES, VOTE_MODES } from '../src/core/game-engine.js';
import { MODES, reconcileRoleOptions } from '../src/core/rules.js';
import { computePlayerGridLayout, HUD_HEADER_BOTTOM } from '../src/render/ui-components.js';

function mockPlatform() {
  return {
    isDocked: () => false,
    loadStorage: () => null,
    saveStorage: () => {},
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

test('Fix #1 (Critical): overlays and virtual keyboard block click-through to underlying screen hitboxes', () => {
  const app = new ResistanceApp({ platform: mockPlatform(), rng: () => 0.25 });
  app.init();
  const ctx = mockCtx();

  app.engine.goToSetup();
  app.engine.setPlayerCount(5);
  app.ui.setupTab = 1;
  app.render(ctx);
  // Open virtual keyboard on player 0
  app.ui.onPlayerEditTap(0);
  assert.equal(app.ui.keyboard.open, true);
  app.render(ctx);

  // Tapping (+) INICIAR position (1120, 70) while keyboard is open must NOT start the match!
  app.handlePointerTap(1120, 70);
  assert.equal(app.engine.state.phase, STATES.SETUP);
  assert.equal(app.ui.keyboard.open, true);

  // Close keyboard, start match -> ROLE_REVEAL
  app.ui.keyboard.open = false;
  app.engine.startMatch();
  app.update(0.016, []);
  app.overlay = 'RULES';
  app.ui.rulesTab = 0;
  app.render(ctx);

  // Tapping the underlying role-reveal center (640, 476) behind RULES overlay must NOT open role card
  app.handlePointerTap(640, 476);
  assert.equal(app.engine.state.revealCardOpen, false);
});

test('Fix #2 (Critical): single tap on ROLE_REVEAL or MISSION_EXECUTION curtain cannot bypass Hold-(A)', () => {
  const app = new ResistanceApp({ platform: mockPlatform(), rng: () => 0.25 });
  app.init();
  const ctx = mockCtx();

  app.engine.goToSetup();
  app.engine.setPlayerCount(5);
  app.engine.startMatch();
  app.update(0.016, []);
  app.render(ctx);

  // Single tap on hold ring center must NOT open secret role card
  app.handlePointerTap(640, 476);
  assert.equal(app.engine.state.revealCardOpen, false);

  // Finish role reveals properly
  while (app.engine.state.phase === STATES.ROLE_REVEAL) {
    app.engine.openRevealCard();
    app.engine.confirmRevealSeen();
  }
  app.update(0.016, []);

  // Propose and approve team to enter MISSION_EXECUTION
  app.engine.toggleTeamMember(0);
  app.engine.toggleTeamMember(1);
  app.engine.submitProposedTeam();
  app.engine.submitQuickVotes();
  app.engine.finishVoteBanner();
  app.update(0.016, []);
  app.render(ctx);

  // Single tap on mission hold ring must NOT open mission terminal
  app.handlePointerTap(640, 434);
  assert.equal(app.engine.state.missionTurn.terminalOpen, false);
});

test('Fix #3 (Important): 5-player Mode 2 Bodyguard allows direct toggle from False Commander to Deep Cover', () => {
  const res = reconcileRoleOptions(
    5,
    MODES.COMPLETE,
    { bodyguard: true, falseCommander: true, deepCover: true, blindSpy: false },
    'deepCover',
  );
  assert.equal(res.options.bodyguard, true);
  assert.equal(res.options.deepCover, true);
  assert.equal(res.options.falseCommander, false);
  assert.equal(res.options.blindSpy, false);
});

test('Fix #4 (Important): Bot turns render zero human tap hitboxes and reset confirm hold before next Human agent', () => {
  const app = new ResistanceApp({ platform: mockPlatform(), rng: () => 0.2 });
  app.init();
  const ctx = mockCtx();

  app.engine.goToSetup();
  app.engine.updateConfig({ voteMode: VOTE_MODES.SECRET_PASS });
  app.engine.setPlayerCount(5);
  app.engine.setPlayer(0, { isBot: true });
  app.engine.setPlayer(1, { isBot: false });
  app.engine.setPlayer(2, { isBot: true });
  app.engine.setPlayer(3, { isBot: true });
  app.engine.setPlayer(4, { isBot: true });
  app.engine.startMatch();

  // Complete human reveal
  app.engine.openRevealCard();
  app.engine.confirmRevealSeen();
  app.update(0.016, []);

  // Propose team [0 (Bot), 1 (Human)] and enter SECRET_PASS vote where player 0 (Bot) is first voter
  app.engine.state.leaderIndex = 1;
  app.engine.toggleTeamMember(0);
  app.engine.toggleTeamMember(1);
  app.engine.submitProposedTeam();
  app.update(0.016, []);
  assert.equal(app.engine.getCurrentSecretVoter().isBot, true);
  app.render(ctx);

  // Tapping approve/reject coordinates during Bot secret vote must NOT cast Bot's vote
  const beforeCursor = app.engine.state.secretVoteCursor;
  app.handlePointerTap(450, 440);
  app.handlePointerTap(450, 440);
  assert.equal(app.engine.state.secretVoteCursor, beforeCursor);

  // Enter MISSION_EXECUTION with team [0 (Bot), 1 (Human)] while holding A across Bot's turn
  app.engine.state.phase = STATES.MISSION_EXECUTION;
  app.engine.state.missionQueue = [0, 1];
  app.engine.state.missionCursor = 0;
  app.engine.state.missionSubmissions = [];
  app.engine._prepareNextMissionTurn();
  app._lastPhase = STATES.MISSION_EXECUTION;
  app.ui.botActionTimer = 0.25;

  // Hold A for 0.6s while Bot completes its mission turn at 0.25s
  app.input.setKeyState('Enter', true);
  for (let i = 0; i < 20; i++) app.update(0.02, []); // 0.40s total -> bot submitted at 0.25s
  // Human agent (1) is now active, and hold timer must have reset so terminal is NOT opened yet!
  assert.equal(app.engine.getCurrentMissionAgent().id, 1);
  assert.equal(app.engine.state.missionTurn.terminalOpen, false);
  app.input.setKeyState('Enter', false);
});

test('Fix #5 (Important): switch-entry.js scales 1280x720 canvas for 1080p Docked framebuffers', () => {
  const code = fs.readFileSync(path.resolve('src/platform/switch-entry.js'), 'utf8');
  assert.match(code, /ctx\.scale\(/);
  assert.match(code, /1280/);
  assert.match(code, /720/);
});

test('Fix #6 (Important): HUD header bottom, status ribbon, and Row-0 focused cards have zero overlap', () => {
  assert.ok(HUD_HEADER_BOTTOM <= 148, `HUD_HEADER_BOTTOM=${HUD_HEADER_BOTTOM} overlaps ribbon`);
  for (let count = 5; count <= 10; count++) {
    const rects = computePlayerGridLayout(count);
    const row0 = rects[0];
    // Focused card scales by 1.04 around center -> top shifts up by 0.02 * h
    const focusedTop = row0.y - row0.h * 0.02;
    assert.ok(focusedTop >= 184, `count=${count} focusedTop=${focusedTop} overlaps ribbon ending at 182`);
  }
});

test('Fix #8 (Important): no color Unicode emojis in Canvas 2D render files (Switch system font safety)', () => {
  const renderDir = path.resolve('src/render');
  const files = [];
  const walk = (dir) => {
    for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
      const full = path.join(dir, entry.name);
      if (entry.isDirectory()) walk(full);
      else if (entry.name.endsWith('.js')) files.push(full);
    }
  };
  walk(renderDir);
  const emojiRe = /\p{Extended_Pictographic}/u;
  for (const file of files) {
    const content = fs.readFileSync(file, 'utf8');
    assert.equal(emojiRe.test(content), false, `Color emoji found in ${path.relative(process.cwd(), file)}`);
  }
});
