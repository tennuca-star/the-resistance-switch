> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# The Resistance (Nintendo Switch OLED & Preview Web) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build a complete, 60 fps, 5–10 player local party + optional CPU/Bot digital version of *The Resistance* (Mode 1 Classic + Mode 2 Complete / Assassin Module) that runs 100% offline in the browser inside a Switch OLED handheld preview (`1280×720`) and packages directly to Nintendo Switch `.nro` (and optional `.nsp`) via `nx.js` using the exact same Canvas 2D + JavaScript codebase.

**Architecture:** Strictly decoupled 4-layer ES module architecture inside `/home/antigravity/the-resistance-switch`: (1) platform-agnostic `src/core/` (rules, deterministic state machine, Bots), (2) Canvas 2D 60 fps renderer `src/render/` + discrete focus `src/input/` + PCM Web Audio `src/audio/`, and (3) thin platform adapters `src/platform/browser-entry.js` (offline PC preview with Switch handheld bezel + fullscreen) and `src/platform/switch-entry.js` (`nx.js` v1 runtime with `romfs:/` assets and `.nro`/`.nsp` packaging).

**Tech Stack:** Vanilla JavaScript (ES Modules, Node 22 built-in `node --test`), HTML5 Canvas 2D (`1280×720`, 60 fps), Web Audio API (`AudioBufferSourceNode` + `GainNode` PCM synthesis), Python 3 Pillow (`PIL`) for deterministic `256×256` RGBA PNG sprite & `icon.jpg` generation, `esbuild` + `@nx.js/nro` / `@nx.js/nsp` for Switch packaging.

**Spec:** [2026-12-26-the-resistance-switch-design.md](file:///home/antigravity/docs/superpowers/specs/2026-12-26-the-resistance-switch-design.md)

## Global Constraints

- Logical canvas resolution is fixed at `1280×720` (16:9) at 60 fps (`dt` clamped to `<= 0.05s`), with all UI strictly inside the 5% Safe Zone (`x: 64..1216`, `y: 36..684`).
- Zero HTML/CSS DOM rendering inside the game screen: 100% of game UI, cards, overlays, and virtual keyboard render via Canvas 2D (`ctx`) for 1:1 Browser ↔ `nx.js` parity.
- Controls are 100% discrete focus navigation (D-Pad / analog stick `deadzone = 0.45`, initial repeat `300ms`, repeat `120ms`, buttons `A`, `B`, `X`, `Y`, `L`/`R` or `SL`/`SR`, `+`, `-`). No analog mouse pointer and no motion/gyro controls.
- Audio must use pure PCM buffers (`Float32Array` → `AudioContext.createBuffer()` → `AudioBufferSourceNode` + `GainNode`), never `OscillatorNode`, with graceful silent/rumble fallback.
- Browser preview must work 100% offline (including `file://` double-click via bundled single-file HTML and Canvas 2D vector fallbacks for every sprite).
- All user-facing text is in clear, idiomatic Brazilian Portuguese (`pt-BR`) matching the spec's exact terminology (Resistência, Espiões, Comandante, Guarda-Costas, Falso Comandante, Assassino, Espião Infiltrado, Espião Cego, Sucesso, Sabotagem).
- Keep memory lightweight (< 150 MB RAM) and target `.nro --fat` as the primary self-contained Switch deliverable (no `prod.keys` required), with `.nsp` script + `icon.jpg` (`256×256`) + NACP metadata ready for local signing if the user supplies `prod.keys`.

## Review Focus

1. **Setup role cap & 5-player Bodyguard balance:** Reducing player count (e.g., 10 → 5) while extra Spy roles are toggled ON, or enabling Bodyguard at 5 players without False Commander / Deep Cover, must automatically reconcile valid roles instead of throwing or dealing excess Spies.
2. **Voting edge cases (tie = reject & 5th consecutive rejection):** An exact tie (`4 vs 4`) must reject, advance rejections by `+1`, and rotate Leader clockwise; reaching `5` consecutive rejections must end the game immediately as a Spy victory; approving a team must reset consecutive rejections to `0`.
3. **Anti-leak & private-screen safety:** Releasing `A` early before `0.8s` (`ROLE_REVEAL`) or `0.5s` (`MISSION_EXECUTION`) must never reveal the secret; pressing `A` while mission cursor is neutral (`null`) must do nothing; a Resistance member selecting Sabotage must receive only an inline discrete warning without emitting a Fail card or advancing the turn; `hasSeenRole` must block re-opening a role.
4. **Mixed Human + Bot / All-Bot execution & Mode 2 Assassination:** Games with Bots (1–4 Humans + Bots or 10 Bots) must auto-skip secret curtains for Bots, never deadlock, never emit Sabotage from a Resistance Bot, and restrict Assassination targets exclusively to Resistance players.
5. **Safe Zone bounds & analog stick deadzone discipline:** For every player count `5..10`, computed card and HUD rects must stay inside `x: 64..1216, y: 36..684` with zero overlap, and stick values within `[-0.45, 0.45]` must never trigger focus movement.

---

### Task 1: Project Scaffolding, Official Rules & Role Knowledge (`src/core/rules.js`)

**Files:**
- Create: `/home/antigravity/the-resistance-switch/package.json`
- Create: `/home/antigravity/the-resistance-switch/.gitignore`
- Create: `/home/antigravity/the-resistance-switch/src/core/rules.js`
- Test: `/home/antigravity/the-resistance-switch/tests/rules.test.mjs`

**Interfaces:**
- Consumes: None (foundation module).
- Produces (`src/core/rules.js`):
  - `FACTIONS`: `{ RESISTANCE: 'RESISTANCE', SPY: 'SPY' }`
  - `MODES`: `{ CLASSIC: 'CLASSIC', COMPLETE: 'COMPLETE' }`
  - `ROLES`: `{ RESISTANCE, SPY, COMMANDER, BODYGUARD, ASSASSIN, FALSE_COMMANDER, DEEP_COVER, BLIND_SPY }`
  - `ROLE_META`: map of role ID → `{ id, name, shortName, faction, color, spriteKey, summary }`
  - `MISSION_TABLE`: map `5..10` → `{ resistance, spies, missions: [n1,n2,n3,n4,n5], failsRequired: [f1,f2,f3,f4,f5] }`
  - `DEFAULT_COMPLETE_ROLES`: `{ bodyguard: true, falseCommander: true, deepCover: false, blindSpy: false }`
  - `getMissionConfig(playerCount, missionIndex)` → `{ teamSize, failsRequired }`
  - `reconcileRoleOptions(playerCount, mode, roleOptions)` → `{ options, warnings }`
  - `buildRoleDeck(playerCount, mode, roleOptions)` → `RoleId[]`
  - `assignRoles(players, mode, roleOptions, rng)` → `PlayerWithRole[]`
  - `computeRoleKnowledge(player, allPlayers)` → `{ headline, knownPlayers: [{ id, name, label, color }], note }`

- [ ] **Step 1: Initialize project workspace and git repo**

Create `/home/antigravity/the-resistance-switch/package.json` with `"type": "module"`, `"name": "the-resistance-switch"`, `"version": "1.0.0"`, NACP metadata (`title: "The Resistance"`, `author: "Resistance Party"`), and `"scripts": { "test": "node --test tests/*.test.mjs" }`. Create `.gitignore` ignoring `node_modules/`, `dist/`, `*.nro`, `*.nsp`. Initialize git inside `/home/antigravity/the-resistance-switch`.

- [ ] **Step 2: Write the failing tests in `tests/rules.test.mjs`**

```javascript
import test from 'node:test';
import assert from 'node:assert/strict';
import {
  FACTIONS, MODES, ROLES, MISSION_TABLE,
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
  const cmdKnows = computeRoleKnowledge(players[0], players).knownPlayers.map((p) => p.id).sort();
  assert.deepEqual(cmdKnows, [3, 4, 6]); // sees Assassin, False Commander, Blind Spy; NOT Deep Cover

  const bgKnows = computeRoleKnowledge(players[1], players).knownPlayers.map((p) => p.id).sort();
  assert.deepEqual(bgKnows, [0, 4]); // sees Commander & False Commander with identical neutral label

  const spyKnows = computeRoleKnowledge(players[3], players).knownPlayers.map((p) => p.id).sort();
  assert.deepEqual(spyKnows, [4, 5]); // sees other Spies except Blind Spy and self

  const blindKnows = computeRoleKnowledge(players[6], players).knownPlayers;
  assert.deepEqual(blindKnows, []); // Blind Spy sees nobody
});
```

- [ ] **Step 3: Run tests to verify they fail**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: FAIL with module not found (`../src/core/rules.js`).

- [ ] **Step 4: Implement `src/core/rules.js`**

Implement all exported constants and functions matching the exact signatures above, using Fisher-Yates shuffling with injectable `rng = Math.random`, Portuguese `ROLE_META` labels/colors matching Spec Section 8.1, neutral alphabetical/shuffled ordering for Bodyguard candidates so position never leaks which candidate is the true Commander, and exact faction-cap reconciliation.

- [ ] **Step 5: Run tests to verify they pass and commit**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: PASS (all tests green).

```bash
git add package.json .gitignore src/core/rules.js tests/rules.test.mjs
git commit -m "feat: add official Resistance rules, Mode 2 roles, and knowledge visibility"
```

---

### Task 2: Deterministic Game Engine State Machine (`src/core/game-engine.js`)

**Files:**
- Create: `/home/antigravity/the-resistance-switch/src/core/game-engine.js`
- Test: `/home/antigravity/the-resistance-switch/tests/game-engine.test.mjs`

**Interfaces:**
- Consumes (`src/core/rules.js`): `FACTIONS`, `MODES`, `ROLES`, `ROLE_META`, `DEFAULT_COMPLETE_ROLES`, `getMissionConfig`, `reconcileRoleOptions`, `assignRoles`, `computeRoleKnowledge`.
- Produces (`src/core/game-engine.js`):
  - `STATES`: `{ TITLE, SETUP, ROLE_REVEAL, TEAM_PROPOSAL, TEAM_VOTE, MISSION_EXECUTION, MISSION_REVEAL, ASSASSINATION, GAME_OVER }`
  - `VOTE_MODES`: `{ ROOM_QUICK: 'ROOM_QUICK', SECRET_PASS: 'SECRET_PASS' }`
  - `MISSION_CARDS`: `{ SUCCESS: 'SUCCESS', SABOTAGE: 'SABOTAGE' }`
  - `class GameEngine(options = { rng: Math.random })`:
    - `state` (includes `phase`, `players`, `leaderIndex`, `missionIndex`, `missionResults`, `consecutiveRejections`, `proposedTeam`, `revealCardOpen`, `voteBannerActive`, `lastVoteResult`, `missionTurn`, `missionReveal`, `history`, `winner`, `winReason`)
    - `getCurrentMissionConfig()` → `{ teamSize, failsRequired }`
    - `goToSetup()`, `updateConfig(patch)`, `setPlayerCount(count)`, `setPlayer(index, { name, isBot })`, `startMatch()`
    - `getCurrentRevealPlayer()`, `openRevealCard()`, `confirmRevealSeen()`
    - `toggleTeamMember(playerId)`, `submitProposedTeam()`
    - `toggleQuickVote(playerId)`, `submitQuickVotes()`, `getCurrentSecretVoter()`, `submitSecretVote(approve)`, `finishVoteBanner()`
    - `getCurrentMissionAgent()`, `getMissionCardOrder()`, `openMissionTerminal()`, `selectMissionCard(card)`, `confirmMissionCard()` → `{ ok, blockedReason? }`
    - `advanceMissionReveal()`, `finishMissionReveal()`
    - `submitAssassination(targetPlayerId)`
    - `rematchSamePlayers()`, `returnToSetup()`, `returnToTitle()`

- [ ] **Step 1: Write the failing tests in `tests/game-engine.test.mjs`**

```javascript
import test from 'node:test';
import assert from 'node:assert/strict';
import { GameEngine, STATES, VOTE_MODES, MISSION_CARDS } from '../src/core/game-engine.js';
import { FACTIONS, MODES, ROLES } from '../src/core/rules.js';

test('tie vote rejects, rotates leader clockwise, 5 consecutive rejections trigger Spy win, approval resets counter (Review Focus #2)', () => {
  const engine = new GameEngine({ rng: () => 0.42 });
  engine.goToSetup();
  engine.setPlayerCount(8);
  engine.startMatch();
  while (engine.state.phase === STATES.ROLE_REVEAL) {
    engine.openRevealCard();
    engine.confirmRevealSeen();
  }
  assert.equal(engine.state.phase, STATES.TEAM_PROPOSAL);
  const startLeader = engine.state.leaderIndex;

  for (let r = 1; r <= 4; r++) {
    engine.toggleTeamMember(0);
    engine.toggleTeamMember(1);
    engine.toggleTeamMember(2);
    engine.submitProposedTeam();
    assert.equal(engine.state.phase, STATES.TEAM_VOTE);
    // 4 reject, 4 approve => exact tie must REJECT
    for (let id = 0; id < 4; id++) engine.toggleQuickVote(id);
    engine.submitQuickVotes();
    assert.equal(engine.state.lastVoteResult.approved, false);
    assert.equal(engine.state.consecutiveRejections, r);
    engine.finishVoteBanner();
    assert.equal(engine.state.leaderIndex, (startLeader + r) % 8);
  }

  // 5th consecutive rejection => immediate Spy victory
  engine.toggleTeamMember(0);
  engine.toggleTeamMember(1);
  engine.toggleTeamMember(2);
  engine.submitProposedTeam();
  for (let id = 0; id < 4; id++) engine.toggleQuickVote(id);
  engine.submitQuickVotes();
  assert.equal(engine.state.phase, STATES.GAME_OVER);
  assert.equal(engine.state.winner, FACTIONS.SPY);
  assert.equal(engine.state.winReason, 'FIVE_REJECTIONS');
});

test('hasSeenRole blocks re-viewing and Resistance cannot submit Sabotage (Review Focus #3)', () => {
  const engine = new GameEngine({ rng: () => 0.1 });
  engine.goToSetup();
  engine.setPlayerCount(5);
  engine.startMatch();

  const first = engine.getCurrentRevealPlayer();
  engine.openRevealCard();
  engine.confirmRevealSeen();
  assert.equal(engine.state.players[first.id].hasSeenRole, true);

  while (engine.state.phase === STATES.ROLE_REVEAL) {
    engine.openRevealCard();
    engine.confirmRevealSeen();
  }

  const resPlayer = engine.state.players.find((p) => p.faction === FACTIONS.RESISTANCE);
  const other = engine.state.players.find((p) => p.id !== resPlayer.id);
  engine.toggleTeamMember(resPlayer.id);
  engine.toggleTeamMember(other.id);
  engine.submitProposedTeam();
  engine.submitQuickVotes(); // all approve by default
  engine.finishVoteBanner();
  assert.equal(engine.state.phase, STATES.MISSION_EXECUTION);

  // Advance to resPlayer's turn if needed
  if (engine.getCurrentMissionAgent().id !== resPlayer.id) {
    engine.openMissionTerminal();
    engine.selectMissionCard(MISSION_CARDS.SUCCESS);
    engine.confirmMissionCard();
  }
  assert.equal(engine.getCurrentMissionAgent().id, resPlayer.id);
  engine.openMissionTerminal();
  assert.equal(engine.state.missionTurn.selectedCard, null); // neutral center start
  assert.deepEqual(engine.getMissionCardOrder().slice().sort(), [MISSION_CARDS.SABOTAGE, MISSION_CARDS.SUCCESS]);

  // Confirm while neutral does nothing
  assert.equal(engine.confirmMissionCard().ok, false);
  // Resistance attempting Sabotage is blocked discreetly without advancing turn
  engine.selectMissionCard(MISSION_CARDS.SABOTAGE);
  const blocked = engine.confirmMissionCard();
  assert.equal(blocked.ok, false);
  assert.equal(blocked.blockedReason, 'RESISTANCE_ONLY_SUCCESS');
  assert.equal(engine.getCurrentMissionAgent().id, resPlayer.id);

  // Selecting Success works
  engine.selectMissionCard(MISSION_CARDS.SUCCESS);
  assert.equal(engine.confirmMissionCard().ok, true);
});

test('Mode 2 enters ASSASSINATION after 3 Resistance wins and only allows targeting Resistance', () => {
  const engine = new GameEngine({ rng: () => 0.25 });
  engine.goToSetup();
  engine.updateConfig({ mode: MODES.COMPLETE });
  engine.setPlayerCount(5);
  engine.startMatch();
  while (engine.state.phase === STATES.ROLE_REVEAL) {
    engine.openRevealCard();
    engine.confirmRevealSeen();
  }
  const resistanceIds = engine.state.players.filter((p) => p.faction === FACTIONS.RESISTANCE).map((p) => p.id);
  const spy = engine.state.players.find((p) => p.faction === FACTIONS.SPY);
  const commander = engine.state.players.find((p) => p.role === ROLES.COMMANDER);

  for (let m = 0; m < 3; m++) {
    const needed = engine.getCurrentMissionConfig().teamSize;
    for (let i = 0; i < needed; i++) engine.toggleTeamMember(resistanceIds[i]);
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
  }

  assert.equal(engine.state.phase, STATES.ASSASSINATION);
  assert.throws(() => engine.submitAssassination(spy.id));
  engine.submitAssassination(commander.id);
  assert.equal(engine.state.phase, STATES.GAME_OVER);
  assert.equal(engine.state.winner, FACTIONS.SPY);
  assert.equal(engine.state.winReason, 'COMMANDER_ASSASSINATED');
});
```

- [ ] **Step 2: Run tests to verify they fail**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: FAIL with module not found (`../src/core/game-engine.js`).

- [ ] **Step 3: Implement `src/core/game-engine.js`**

Implement `GameEngine` with exact state transitions, Bot-skipping on `ROLE_REVEAL`, `VOTE_MODES.ROOM_QUICK` and `VOTE_MODES.SECRET_PASS`, per-turn randomized `[SUCCESS, SABOTAGE]` order with `selectedCard: null` neutral start, Fisher-Yates shuffled `missionReveal.cards`, `history` records for every proposal/vote/mission, `rematchSamePlayers()` preserving names/bots/options, and `lastVotes` tracked on each player for card badges.

- [ ] **Step 4: Run tests to verify they pass and commit**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: PASS (all tests green).

```bash
git add src/core/game-engine.js tests/game-engine.test.mjs
git commit -m "feat: implement deterministic Resistance game engine state machine"
```

---

### Task 3: Unified `PlayerController` & Heuristic Bots (`src/core/bot-ai.js`)

**Files:**
- Create: `/home/antigravity/the-resistance-switch/src/core/bot-ai.js`
- Test: `/home/antigravity/the-resistance-switch/tests/bot-ai.test.mjs`

**Interfaces:**
- Consumes (`src/core/rules.js`, `src/core/game-engine.js`): `FACTIONS`, `ROLES`, `MISSION_CARDS`, `computeRoleKnowledge`.
- Produces (`src/core/bot-ai.js`):
  - `class BotAI(rng = Math.random)`:
    - `computeSuspicionScores(botPlayer, gameState)` → `Map<number, number>` (`0.0..1.0`)
    - `proposeTeam(botPlayer, gameState)` → `number[]` (exact `teamSize` unique valid player IDs)
    - `voteTeam(botPlayer, gameState)` → `boolean` (`true` = approve, `false` = reject)
    - `executeMission(botPlayer, gameState, alreadyPlannedSabotages = 0)` → `'SUCCESS' | 'SABOTAGE'`
    - `chooseAssassinationTarget(botPlayer, gameState)` → `number` (always a valid Resistance player ID)

- [ ] **Step 1: Write the failing tests in `tests/bot-ai.test.mjs`**

```javascript
import test from 'node:test';
import assert from 'node:assert/strict';
import { BotAI } from '../src/core/bot-ai.js';
import { GameEngine, STATES, VOTE_MODES, MISSION_CARDS } from '../src/core/game-engine.js';
import { FACTIONS, MODES } from '../src/core/rules.js';

test('all-Bot full games for 5-10 players in Mode 1 and Mode 2 always terminate cleanly without Resistance sabotages (Review Focus #4)', () => {
  const ai = new BotAI(() => 0.37);
  for (const mode of [MODES.CLASSIC, MODES.COMPLETE]) {
    for (const count of [5, 7, 10]) {
      const engine = new GameEngine({ rng: () => 0.37 });
      engine.goToSetup();
      engine.updateConfig({ mode, voteMode: VOTE_MODES.SECRET_PASS });
      engine.setPlayerCount(count);
      for (let i = 0; i < count; i++) engine.setPlayer(i, { isBot: true });
      engine.startMatch();

      let steps = 0;
      while (engine.state.phase !== STATES.GAME_OVER && steps < 200) {
        steps++;
        if (engine.state.phase === STATES.TEAM_PROPOSAL) {
          const leader = engine.state.players[engine.state.leaderIndex];
          const team = ai.proposeTeam(leader, engine.state);
          assert.equal(team.length, engine.getCurrentMissionConfig().teamSize);
          team.forEach((id) => engine.toggleTeamMember(id));
          engine.submitProposedTeam();
        } else if (engine.state.phase === STATES.TEAM_VOTE) {
          const voter = engine.getCurrentSecretVoter();
          engine.submitSecretVote(ai.voteTeam(voter, engine.state));
          if (engine.state.voteBannerActive) engine.finishVoteBanner();
        } else if (engine.state.phase === STATES.MISSION_EXECUTION) {
          let planned = 0;
          while (engine.state.phase === STATES.MISSION_EXECUTION) {
            const agent = engine.getCurrentMissionAgent();
            const card = ai.executeMission(agent, engine.state, planned);
            if (agent.faction === FACTIONS.RESISTANCE) assert.equal(card, MISSION_CARDS.SUCCESS);
            if (card === MISSION_CARDS.SABOTAGE) planned++;
            engine.openMissionTerminal();
            engine.selectMissionCard(card);
            assert.equal(engine.confirmMissionCard().ok, true);
          }
        } else if (engine.state.phase === STATES.MISSION_REVEAL) {
          while (engine.state.missionReveal.revealedCount < engine.state.missionReveal.cards.length) {
            engine.advanceMissionReveal();
          }
          engine.finishMissionReveal();
        } else if (engine.state.phase === STATES.ASSASSINATION) {
          const assassin = engine.state.players.find((p) => p.role === 'ASSASSIN');
          const targetId = ai.chooseAssassinationTarget(assassin, engine.state);
          assert.equal(engine.state.players[targetId].faction, FACTIONS.RESISTANCE);
          engine.submitAssassination(targetId);
        }
      }
      assert.equal(engine.state.phase, STATES.GAME_OVER);
    }
  }
});
```

- [ ] **Step 2: Run tests to verify they fail**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: FAIL with module not found (`../src/core/bot-ai.js`).

- [ ] **Step 3: Implement `src/core/bot-ai.js`**

Implement `BotAI` with suspicion scoring (`+1 / teamSize` per failed mission on team members), Commander/Bodyguard knowledge-aware team & vote choices, Spy Mission-1 50% stealth play, coordinated sabotage respecting `failsRequired` (1 vs 2 on Mission 4 for 7+p), 4th-rejection forced reject behavior for Spies, and Assassin heuristic targeting the highest-signal Resistance player.

- [ ] **Step 4: Run tests to verify they pass and commit**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: PASS (all tests green).

```bash
git add src/core/bot-ai.js tests/bot-ai.test.mjs
git commit -m "feat: add heuristic BotAI supporting all Mode 1 and Mode 2 roles"
```

---

### Task 4: Discrete Input Manager, PCM Web Audio SFX & Sprite/Icon Generator

**Files:**
- Create: `/home/antigravity/the-resistance-switch/src/input/input-manager.js`
- Create: `/home/antigravity/the-resistance-switch/src/audio/sound-fx.js`
- Create: `/home/antigravity/the-resistance-switch/scripts/generate-sprites.py`
- Generated Assets: `/home/antigravity/the-resistance-switch/assets/sprites/*.png` (12 sprites, `256×256`), `/home/antigravity/the-resistance-switch/romfs/sprites/*.png`, `/home/antigravity/the-resistance-switch/icon.jpg` (`256×256`)
- Test: `/home/antigravity/the-resistance-switch/tests/input-audio-sprites.test.mjs`

**Interfaces:**
- Consumes: Standard Web Gamepad button layout (`B=0, A=1, Y=2, X=3, L=4, R=5, ZL=6, ZR=7, Minus=8, Plus=9, Up=12, Down=13, Left=14, Right=15`) + keyboard event map.
- Produces:
  - `ACTIONS` (`src/input/input-manager.js`): `{ UP, DOWN, LEFT, RIGHT, CONFIRM, BACK, ACTION_X, HISTORY, PREV_TAB, NEXT_TAB, ADVANCE, RULES_PAUSE }`
  - `class InputManager()`:
    - `setKeyState(code, isDown)`
    - `update(dt, gamepads = [])` → `{ pressed: Set<string>, held: Set<string>, confirmHoldSeconds: number }`
    - `resetConfirmHold()`
  - `class SoundFX()`:
    - `muted` (boolean), `setMuted(flag)`
    - `unlock()`, `play(name)` (`'move' | 'confirm' | 'back' | 'hold_tick' | 'curtain_closed' | 'countdown' | 'countdown_go' | 'flip' | 'success' | 'sabotage' | 'victory' | 'defeat'`), `vibrate(ms)`

- [ ] **Step 1: Write the failing tests in `tests/input-audio-sprites.test.mjs`**

```javascript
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
});

test('SoundFX degrades safely without AudioContext and never throws', () => {
  const sfx = new SoundFX();
  assert.doesNotThrow(() => sfx.play('confirm'));
  assert.doesNotThrow(() => sfx.play('curtain_closed'));
  sfx.setMuted(true);
  assert.equal(sfx.muted, true);
});

test('all 12 sprite PNGs and Switch icon.jpg exist at 256x256', () => {
  const names = [
    'resistance_shield', 'spy_mask', 'commander_star', 'bodyguard_shield',
    'false_commander', 'assassin_crosshair', 'deep_cover', 'blind_spy',
    'leader_crown', 'card_success', 'card_sabotage', 'skull_alert',
  ];
  for (const name of names) {
    const file = path.resolve('assets/sprites', `${name}.png`);
    assert.equal(fs.existsSync(file), true, `Missing sprite ${name}.png`);
    const buf = fs.readFileSync(file);
    assert.equal(buf.readUInt32BE(16), 256);
    assert.equal(buf.readUInt32BE(20), 256);
  }
  assert.equal(fs.existsSync(path.resolve('icon.jpg')), true);
});
```

- [ ] **Step 2: Run tests to verify they fail**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: FAIL with missing modules and missing sprites.

- [ ] **Step 3: Implement `src/input/input-manager.js`, `src/audio/sound-fx.js`, and `scripts/generate-sprites.py`**

- `src/input/input-manager.js`: exact keyboard + Gamepad mapping from Spec Section 7 (`deadzone = 0.45`, repeat delay `0.30s`, repeat rate `0.12s`), clean edge-trigger `pressed` set and continuous `confirmHoldSeconds` with `resetConfirmHold()`.
- `src/audio/sound-fx.js`: pure PCM waveform generator filling `AudioContext.createBuffer(1, length, sampleRate)` and playing strictly via `AudioBufferSourceNode` → `GainNode` → `destination` (zero `OscillatorNode`), caching buffers lazily after `unlock()`, plus safe no-op if `AudioContext` is absent.
- `scripts/generate-sprites.py`: uses Python Pillow (`PIL.Image`, `PIL.ImageDraw`, `PIL.ImageFilter`) at 2× supersampling (`512×512` downsampled with `LANCZOS` to `256×256`) to draw crisp, high-contrast "Espionagem Tática OLED" emblems for all 12 sprites + `icon.jpg` (`256×256` RGB JPEG) and copies sprites into `romfs/sprites/`. Run `python3 scripts/generate-sprites.py`.

- [ ] **Step 4: Run tests to verify they pass and commit**

Run: `python3 scripts/generate-sprites.py && npm test` in `/home/antigravity/the-resistance-switch`
Expected: PASS (all tests green).

```bash
git add src/input/input-manager.js src/audio/sound-fx.js scripts/generate-sprites.py assets/ romfs/sprites/ icon.jpg tests/input-audio-sprites.test.mjs
git commit -m "feat: add discrete Switch input manager, PCM audio SFX, and 256x256 sprites"
```

---

### Task 5: Canvas 2D Theme, Animator, Sprite Loader & UI Components

**Files:**
- Create: `/home/antigravity/the-resistance-switch/src/render/theme.js`
- Create: `/home/antigravity/the-resistance-switch/src/render/animator.js`
- Create: `/home/antigravity/the-resistance-switch/src/render/sprites.js`
- Create: `/home/antigravity/the-resistance-switch/src/render/ui-components.js`
- Test: `/home/antigravity/the-resistance-switch/tests/render-components.test.mjs`

**Interfaces:**
- Consumes (`src/core/rules.js`): `FACTIONS`, `ROLE_META`, `MISSION_TABLE`.
- Produces:
  - `THEME` (`src/render/theme.js`): `WIDTH: 1280`, `HEIGHT: 720`, `SAFE: { left: 64, right: 1216, top: 36, bottom: 684, width: 1152, height: 648 }`, exact OLED color tokens and `AVATAR_COLORS[0..9]`, font helpers.
  - `class Animator()` (`src/render/animator.js`): `time`, `shakeTimer`, `particles`, `update(dt)`, `triggerShake(intensity, duration)`, `spawnVictoryBurst(color)`, `getShakeOffset()`, `renderParticles(ctx)`.
  - `class SpriteBank()` (`src/render/sprites.js`): `loadAll(baseUrl, dataUrlMap?)`, `draw(ctx, key, x, y, size, tint?)` (draws loaded PNG or crisp Canvas 2D vector fallback).
  - `src/render/ui-components.js`:
    - `computePlayerGridLayout(playerCount)` → `Array<{ x, y, w, h, row, col }>`
    - `drawBackground(ctx, animator, dockedPolish)`
    - `drawRoundedRect(ctx, x, y, w, h, r, fill, stroke, lineWidth)`
    - `drawHudHeader(ctx, gameState, animator, timerState, sprites)`
    - `drawPlayerCard(ctx, rect, player, opts, sprites, animator)`
    - `drawControlBar(ctx, hints)` (Switch-style circular `(A)`, `(B)`, `(X)`, `(Y)`, `(L/R)`, `(+)`, `(-)` badges)
    - `drawHoldRing(ctx, cx, cy, radius, progress, label, color)`
    - `drawVirtualKeyboard(ctx, kbState)` + `VIRTUAL_KB_ROWS`

- [ ] **Step 1: Write the failing tests in `tests/render-components.test.mjs`**

```javascript
import test from 'node:test';
import assert from 'node:assert/strict';
import { THEME } from '../src/render/theme.js';
import { computePlayerGridLayout, drawHudHeader, drawPlayerCard, drawControlBar, VIRTUAL_KB_ROWS } from '../src/render/ui-components.js';
import { SpriteBank } from '../src/render/sprites.js';
import { Animator } from '../src/render/animator.js';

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

test('SpriteBank vector fallbacks and UI components render cleanly on mock Canvas 2D context', () => {
  const ctx = createMockCtx();
  const sprites = new SpriteBank();
  const animator = new Animator();
  animator.update(0.016);
  for (const key of ['resistance_shield', 'spy_mask', 'commander_star', 'bodyguard_shield', 'false_commander', 'assassin_crosshair', 'deep_cover', 'blind_spy', 'leader_crown', 'card_success', 'card_sabotage', 'skull_alert']) {
    assert.doesNotThrow(() => sprites.draw(ctx, key, 100, 100, 64));
  }
  assert.doesNotThrow(() => drawControlBar(ctx, [{ button: 'A', label: 'Selecionar' }, { button: 'Y', label: 'Histórico' }]));
  assert.ok(VIRTUAL_KB_ROWS.length >= 4);
});
```

- [ ] **Step 2: Run tests to verify they fail**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: FAIL with missing render modules.

- [ ] **Step 3: Implement `theme.js`, `animator.js`, `sprites.js`, and `ui-components.js`**

Implement all four modules with zero DOM references, exact OLED palette from Spec Section 8.1, `computePlayerGridLayout` supporting 2 centered rows for 5–10 players strictly inside `y: 172..612` and `x: 64..1216`, Switch circular button icons, responsive mission medallions with `"2 SABOTAGENS"` tag on Mission 4 for 7+ players, 5 rejection diamonds with skull icon on 5th, discussion timer pill, and full Canvas virtual keyboard (A–Z, accents/digits, Backspace, Space, OK).

- [ ] **Step 4: Run tests to verify they pass and commit**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: PASS (all tests green).

```bash
git add src/render/theme.js src/render/animator.js src/render/sprites.js src/render/ui-components.js tests/render-components.test.mjs
git commit -m "feat: add OLED Canvas 2D theme, animator, sprite fallbacks, and UI components"
```

---

### Task 6: Game Screens, Overlays & Main App Controller (`src/render/screens/*.js`, `src/app.js`)

**Files:**
- Create: `/home/antigravity/the-resistance-switch/src/render/screens/title-setup.js`
- Create: `/home/antigravity/the-resistance-switch/src/render/screens/role-reveal.js`
- Create: `/home/antigravity/the-resistance-switch/src/render/screens/board-vote.js`
- Create: `/home/antigravity/the-resistance-switch/src/render/screens/mission-endgame.js`
- Create: `/home/antigravity/the-resistance-switch/src/render/screens/overlays.js`
- Create: `/home/antigravity/the-resistance-switch/src/app.js`
- Test: `/home/antigravity/the-resistance-switch/tests/app-integration.test.mjs`

**Interfaces:**
- Consumes: `GameEngine`, `BotAI`, `InputManager`, `SoundFX`, `Animator`, `SpriteBank`, `ui-components`, `THEME`.
- Produces (`src/app.js`):
  - `class ResistanceApp({ platform, rng })`:
    - `init()` (loads persisted names/settings + sprites)
    - `update(dt, gamepads)` (handles input, hold-to-reveal `0.8s`/`0.5s`, discussion countdown timer, Bot turn pacing, animations, clickable hit-boxes)
    - `render(ctx)` (renders current screen + active overlay `[Y]` History / `[-]` Rules & Pause + fade transition at `1280×720`)
    - `handlePointerTap(canvasX, canvasY)` (optional touch/mouse convenience routed to hit-boxes)
    - `handlePhysicalTextKey(key)` (convenience when editing a player name on PC keyboard)
    - `engine`, `input`, `sfx`, `overlay` (exposed for tests and platform wrappers)

- [ ] **Step 1: Write the failing integration test in `tests/app-integration.test.mjs`**

```javascript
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

  // Configure 1 Human + 4 Bots in Mode 2 and press Plus (Shift) to start
  app.engine.updateConfig({ mode: MODES.COMPLETE });
  app.engine.setPlayerCount(5);
  for (let i = 1; i < 5; i++) app.engine.setPlayer(i, { isBot: true });
  app.input.setKeyState('ShiftLeft', true);
  app.update(0.016, []);
  app.input.setKeyState('ShiftLeft', false);
  app.update(0.016, []);
  assert.equal(app.engine.state.phase, STATES.ROLE_REVEAL);

  // Hold A for 0.85s to reveal human role
  app.input.setKeyState('Enter', true);
  for (let i = 0; i < 60; i++) app.update(0.016, []);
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
});
```

- [ ] **Step 2: Run tests to verify they fail**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: FAIL with module not found (`../src/app.js`).

- [ ] **Step 3: Implement all 5 screen modules and `src/app.js`**

- `title-setup.js`: Title hero screen + clean 3-tab Setup (`MODO & PAPÉIS`, `JOGADORES (5-10)`, `REGRAS DA SALA`) with Mediator toggle, Timer selector, Vote Mode A/B, Human/Bot toggle `(X)`, and Canvas virtual keyboard modal for editing player names.
- `role-reveal.js`: OLED curtain with avatar color, mediator-aware prompt, `0.8s` hold-`(A)` ring, 2.5D card flip revealing role emblem + confidential ally/intel block, and single-view lock with `curtain_closed` sound cue.
- `board-vote.js`: `TEAM_PROPOSAL` with live discussion timer (`(X)` pause/resume, `(R)` reset), Leader crown, focus zoom, Bot visual selection pacing (`~1.2s`), plus `TEAM_VOTE` Mode A (`3... 2... 1... VOTEM!` countdown + green/red quick toggle grid + live tally) and Mode B (secret pass-and-play cards) + animated Approved/Rejected banner.
- `mission-endgame.js`: `MISSION_EXECUTION` with `0.5s` hold-`(A)` curtain, randomized left/right Success & Sabotage cards, neutral center focus requiring `←`/`→` + `(A)` + `(A)`, discreet Resistance warning; `MISSION_REVEAL` with 1.2s staggered 2.5D flips + shake on Sabotage; `ASSASSINATION` with animated red crosshair restricted strictly to Resistance cards; `GAME_OVER` full-roster role reveal + confetti particles + Rematch/Setup actions.
- `overlays.js`: `[Y]` paginated Round History table (`L`/`R` page change) and `[-]` tabbed Quick Rules / Active Roles Cheat Sheet / Controls / Pause & Audio Mute menu (`L`/`R` tab switch).
- `src/app.js`: wires everything cleanly, persists names/settings via `platform.saveStorage()`, and records clickable hit-boxes per frame for optional touch/mouse convenience.

- [ ] **Step 4: Run tests to verify they pass and commit**

Run: `npm test` in `/home/antigravity/the-resistance-switch`
Expected: PASS (all tests green).

```bash
git add src/render/screens/ src/app.js tests/app-integration.test.mjs
git commit -m "feat: implement all game screens, overlays, and ResistanceApp controller"
```

---

### Task 7: Browser Handheld Preview, Offline Single-File HTML Build & `nx.js` Switch Packaging (`.nro` / `.nsp`)

**Files:**
- Create: `/home/antigravity/the-resistance-switch/src/platform/browser-entry.js`
- Create: `/home/antigravity/the-resistance-switch/index.html`
- Create: `/home/antigravity/the-resistance-switch/src/platform/switch-entry.js`
- Create: `/home/antigravity/the-resistance-switch/nxjs.ini`
- Create: `/home/antigravity/the-resistance-switch/scripts/build-offline-html.mjs`
- Create: `/home/antigravity/the-resistance-switch/SWITCH_INSTALL.md`
- Modify: `/home/antigravity/the-resistance-switch/package.json` (add build/preview/nro/nsp scripts)
- Artifact Preview: `<Artifact Directory Path>/the-resistance-switch-preview.html` (`UserFacing: true`)

**Interfaces:**
- Consumes: `ResistanceApp` (`src/app.js`), `assets/sprites/*.png`, `romfs/sprites/*.png`, `icon.jpg`.
- Produces:
  - `index.html` + `src/platform/browser-entry.js` (Switch OLED handheld bezel around `1280×720` `<canvas>`, button to toggle Handheld Bezel ↔ Fullscreen TV, keyboard + Gamepad + click/touch support, `localStorage` persistence).
  - `dist/the-resistance-offline.html` (100% self-contained single-file offline HTML with embedded sprites and JS — opens directly on double-click via `file://`).
  - `src/platform/switch-entry.js` + `romfs/main.js` (`nx.js` v1 runtime entrypoint using `screen.getContext('2d')`, `navigator.getGamepads()`, `screen.mode` / `screenmodechange`, `romfs:/sprites/`, `sdmc:/switch/the-resistance-save.json`) + `npm run nro:fat`, `npm run nro`, `npm run nsp`.
  - `SWITCH_INSTALL.md` (clear Portuguese guide: copying `.nro` to `sdmc:/switch/`, launching with Title Override `R`, and optional `.nsp` signing with user's `prod.keys`).

- [ ] **Step 1: Implement `src/platform/browser-entry.js` and `index.html`**

Build the Nintendo Switch OLED handheld bezel (sleek matte black console body + subtle Neon Blue/Red Joy-Con side rails on desktop screens, auto-scaling `1280×720` canvas cleanly, toggle button for **Modo Portátil / Tela Cheia TV** + compact keyboard cheat bar below bezel that hides in fullscreen). Wire keyboard events, `navigator.getGamepads()`, canvas pointer tap coordinates, and `localStorage` persistence.

- [ ] **Step 2: Implement `src/platform/switch-entry.js` and `nxjs.ini`**

Implement the `nx.js` v1 entrypoint: acquires `screen.getContext('2d')`, listens to `screenmodechange` (`screen.mode === 'docked'`), loads sprites from `romfs:/sprites/*.png`, reads/writes `sdmc:/switch/the-resistance-save.json` safely with `try/catch`, reads `navigator.getGamepads()` and `touchstart` events, and runs the 60 fps `requestAnimationFrame` loop. Add `nxjs.ini` with applet-safe defaults.

- [ ] **Step 3: Implement `scripts/build-offline-html.mjs` and Switch build scripts in `package.json`**

Write `scripts/build-offline-html.mjs` (zero external dependencies or using `esbuild` if installed, falling back to clean ESM concatenation) that embeds all 12 `assets/sprites/*.png` as base64 data URLs + bundles all JS modules into a single self-contained `dist/the-resistance-offline.html` that works 100% offline via `file://` AND copy it to the conversation artifact preview (`the-resistance-switch-preview.html`) so the user can test it live right away.
Configure `package.json` scripts (`sprites`, `build:web`, `build:switch`, `nro:fat`, `nro`, `nsp`) and attempt installing `esbuild` + `@nx.js/nro` (if network access allows in the VM, run `npm run build:switch && npm run nro:fat` to produce and verify the real `the-resistance.nro`!). Write `SWITCH_INSTALL.md`.

- [ ] **Step 4: Run full test suite and build verification**

Run: `npm test && node scripts/build-offline-html.mjs` in `/home/antigravity/the-resistance-switch`
Expected: All unit + integration tests PASS, `dist/the-resistance-offline.html` generated and verified non-empty, plus Switch bundle/NRO build status verified with exact output.

- [ ] **Step 5: Final commit**

```bash
git add index.html nxjs.ini SWITCH_INSTALL.md package.json scripts/build-offline-html.mjs src/platform/
git commit -m "feat: add Switch handheld browser preview, offline HTML bundle, and nx.js NRO/NSP packaging"
```
