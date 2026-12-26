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

  // Test approval reset on a separate match before 5th rejection
  const engine2 = new GameEngine({ rng: () => 0.42 });
  engine2.goToSetup();
  engine2.setPlayerCount(8);
  engine2.startMatch();
  while (engine2.state.phase === STATES.ROLE_REVEAL) {
    engine2.openRevealCard();
    engine2.confirmRevealSeen();
  }
  engine2.toggleTeamMember(0);
  engine2.toggleTeamMember(1);
  engine2.toggleTeamMember(2);
  engine2.submitProposedTeam();
  for (let id = 0; id < 4; id++) engine2.toggleQuickVote(id);
  engine2.submitQuickVotes();
  assert.equal(engine2.state.consecutiveRejections, 1);
  engine2.finishVoteBanner();
  engine2.toggleTeamMember(0);
  engine2.toggleTeamMember(1);
  engine2.toggleTeamMember(2);
  engine2.submitProposedTeam();
  engine2.submitQuickVotes(); // all approve
  assert.equal(engine2.state.consecutiveRejections, 0);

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
  engine.submitQuickVotes();
  engine.finishVoteBanner();
  assert.equal(engine.state.phase, STATES.MISSION_EXECUTION);

  if (engine.getCurrentMissionAgent().id !== resPlayer.id) {
    engine.openMissionTerminal();
    engine.selectMissionCard(MISSION_CARDS.SUCCESS);
    engine.confirmMissionCard();
  }
  assert.equal(engine.getCurrentMissionAgent().id, resPlayer.id);
  engine.openMissionTerminal();
  assert.equal(engine.state.missionTurn.selectedCard, null);
  assert.deepEqual(engine.getMissionCardOrder().slice().sort(), [MISSION_CARDS.SABOTAGE, MISSION_CARDS.SUCCESS]);

  assert.equal(engine.confirmMissionCard().ok, false);
  engine.selectMissionCard(MISSION_CARDS.SABOTAGE);
  const blocked = engine.confirmMissionCard();
  assert.equal(blocked.ok, false);
  assert.equal(blocked.blockedReason, 'RESISTANCE_ONLY_SUCCESS');
  assert.equal(engine.getCurrentMissionAgent().id, resPlayer.id);

  engine.selectMissionCard(MISSION_CARDS.SUCCESS);
  assert.equal(engine.confirmMissionCard().ok, true);
});

test('Mission 4 with 7 players requires 2 sabotages to fail (1 sabotage succeeds)', () => {
  const engine = new GameEngine({ rng: () => 0.2 });
  engine.goToSetup();
  engine.setPlayerCount(7);
  engine.startMatch();
  while (engine.state.phase === STATES.ROLE_REVEAL) {
    engine.openRevealCard();
    engine.confirmRevealSeen();
  }
  const spy = engine.state.players.find((p) => p.faction === FACTIONS.SPY);
  const resIds = engine.state.players.filter((p) => p.faction === FACTIONS.RESISTANCE).map((p) => p.id);

  // Mission 1: Success, Mission 2: Fail, Mission 3: Fail -> score 1-2, now Mission 4 (needs 2 fails)
  const playMission = (sabotageCount) => {
    const cfg = engine.getCurrentMissionConfig();
    const team = [spy.id, ...resIds.slice(0, cfg.teamSize - 1)];
    if (sabotageCount > 1) {
      const spy2 = engine.state.players.find((p) => p.faction === FACTIONS.SPY && p.id !== spy.id);
      team[1] = spy2.id;
    }
    team.forEach((id) => engine.toggleTeamMember(id));
    engine.submitProposedTeam();
    engine.submitQuickVotes();
    engine.finishVoteBanner();
    let sabsLeft = sabotageCount;
    while (engine.state.phase === STATES.MISSION_EXECUTION) {
      const agent = engine.getCurrentMissionAgent();
      engine.openMissionTerminal();
      const card = agent.faction === FACTIONS.SPY && sabsLeft > 0 ? MISSION_CARDS.SABOTAGE : MISSION_CARDS.SUCCESS;
      if (card === MISSION_CARDS.SABOTAGE) sabsLeft--;
      engine.selectMissionCard(card);
      engine.confirmMissionCard();
    }
    while (engine.state.missionReveal.revealedCount < engine.state.missionReveal.cards.length) {
      engine.advanceMissionReveal();
    }
    engine.finishMissionReveal();
  };

  playMission(0); // M1 Resistance (1-0)
  playMission(1); // M2 Spy (1-1)
  playMission(1); // M3 Spy (1-2)
  playMission(1); // M4 with 1 sabotage MUST SUCCEED for Resistance (2-2)!
  assert.equal(engine.state.missionResults[3].outcome, FACTIONS.RESISTANCE);
  assert.equal(engine.state.missionResults[3].sabotageCount, 1);
  assert.equal(engine.state.phase, STATES.TEAM_PROPOSAL);
});

test('Mode 2 enters ASSASSINATION after 3 Resistance wins, blocks targeting Spies, and rematch preserves players', () => {
  const engine = new GameEngine({ rng: () => 0.25 });
  engine.goToSetup();
  engine.updateConfig({ mode: MODES.COMPLETE });
  engine.setPlayerCount(5);
  engine.setPlayer(0, { name: 'Lucas' });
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

  engine.rematchSamePlayers();
  assert.equal(engine.state.players[0].name, 'Lucas');
  assert.equal(engine.state.phase, STATES.ROLE_REVEAL);
});
