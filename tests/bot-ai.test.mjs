import test from 'node:test';
import assert from 'node:assert/strict';
import { BotAI } from '../src/core/bot-ai.js';
import { GameEngine, STATES, VOTE_MODES, MISSION_CARDS } from '../src/core/game-engine.js';
import { FACTIONS, MODES, ROLES } from '../src/core/rules.js';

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

      // All-bot match skips ROLE_REVEAL automatically
      assert.equal(engine.state.phase, STATES.TEAM_PROPOSAL);

      let steps = 0;
      while (engine.state.phase !== STATES.GAME_OVER && steps < 200) {
        steps++;
        if (engine.state.phase === STATES.TEAM_PROPOSAL) {
          const leader = engine.state.players[engine.state.leaderIndex];
          const team = ai.proposeTeam(leader, engine.state);
          assert.equal(team.length, engine.getCurrentMissionConfig().teamSize);
          assert.equal(new Set(team).size, team.length);
          team.forEach((id) => engine.toggleTeamMember(id));
          assert.equal(engine.submitProposedTeam(), true);
        } else if (engine.state.phase === STATES.TEAM_VOTE) {
          const voter = engine.getCurrentSecretVoter();
          engine.submitSecretVote(ai.voteTeam(voter, engine.state));
          if (engine.state.voteBannerActive) engine.finishVoteBanner();
        } else if (engine.state.phase === STATES.MISSION_EXECUTION) {
          let planned = 0;
          while (engine.state.phase === STATES.MISSION_EXECUTION) {
            const agent = engine.getCurrentMissionAgent();
            const card = ai.executeMission(agent, engine.state, planned);
            if (agent.faction === FACTIONS.RESISTANCE) {
              assert.equal(card, MISSION_CARDS.SUCCESS);
            }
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
          const assassin = engine.state.players.find((p) => p.role === ROLES.ASSASSIN);
          const targetId = ai.chooseAssassinationTarget(assassin, engine.state);
          assert.equal(engine.state.players[targetId].faction, FACTIONS.RESISTANCE);
          engine.submitAssassination(targetId);
        }
      }
      assert.equal(engine.state.phase, STATES.GAME_OVER);
    }
  }
});

test('Spy bots coordinate to avoid unnecessary double sabotage when only 1 fail is required', () => {
  const ai = new BotAI(() => 0.9);
  const engine = new GameEngine({ rng: () => 0.2 });
  engine.goToSetup();
  engine.setPlayerCount(6);
  engine.startMatch();
  const spies = engine.state.players.filter((p) => p.faction === FACTIONS.SPY);
  engine.state.missionIndex = 1; // Mission 2 (1 fail needed)
  engine.state.proposedTeam = [spies[0].id, spies[1].id, 0];

  const firstChoice = ai.executeMission(spies[0], engine.state, 0);
  assert.equal(firstChoice, MISSION_CARDS.SABOTAGE);
  const secondChoice = ai.executeMission(spies[1], engine.state, 1);
  assert.equal(secondChoice, MISSION_CARDS.SUCCESS);
});
