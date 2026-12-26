import { FACTIONS, ROLES, getMissionConfig, computeRoleKnowledge } from './rules.js';
import { MISSION_CARDS } from './game-engine.js';

export class BotAI {
  constructor(rng = Math.random) {
    this._rng = rng;
  }

  computeSuspicionScores(botPlayer, gameState) {
    const scores = new Map();
    for (const p of gameState.players) {
      scores.set(p.id, p.id === botPlayer.id ? 0 : 0.25);
    }

    const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
    if (botPlayer.role === ROLES.COMMANDER) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, 0.98);
      }
    } else if (botPlayer.role === ROLES.BODYGUARD) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, 0.12);
      }
    } else if (botPlayer.faction === FACTIONS.SPY) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, 0.95);
      }
    }

    // Update from failed and successful missions in history
    for (const entry of gameState.history) {
      if (!entry.approved || !entry.missionOutcome) continue;
      const n = Math.max(1, entry.teamIds.length);
      if (entry.missionOutcome === FACTIONS.SPY) {
        const delta = (entry.sabotageCount || 1) / n;
        for (const id of entry.teamIds) {
          if (id === botPlayer.id) continue;
          const prev = scores.get(id) ?? 0.25;
          scores.set(id, Math.min(1, prev + delta * 0.6));
        }
        // Slight suspicion on players who approved a failed mission
        for (const id of entry.approverIds) {
          if (id === botPlayer.id) continue;
          const prev = scores.get(id) ?? 0.25;
          scores.set(id, Math.min(1, prev + 0.06));
        }
      } else {
        for (const id of entry.teamIds) {
          if (id === botPlayer.id) continue;
          const prev = scores.get(id) ?? 0.25;
          scores.set(id, Math.max(0.02, prev - 0.12));
        }
      }
    }

    return scores;
  }

  proposeTeam(botPlayer, gameState) {
    const { teamSize } = getMissionConfig(gameState.players.length, gameState.missionIndex);
    const scores = this.computeSuspicionScores(botPlayer, gameState);

    if (botPlayer.faction === FACTIONS.SPY) {
      const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
      const knownAllies = new Set(knowledge.knownPlayers.map((k) => k.id));
      const picked = [botPlayer.id];
      const others = gameState.players
        .filter((p) => p.id !== botPlayer.id)
        .map((p) => ({
          id: p.id,
          // Prefer low-suspicion resistance teammates so the team passes vote, plus at most 1 ally when 2 fails needed
          weight: (knownAllies.has(p.id) ? 0.65 : 0.2) + (scores.get(p.id) ?? 0.25) * 0.4 + this._rng() * 0.25,
        }))
        .sort((a, b) => a.weight - b.weight);

      for (const item of others) {
        if (picked.length >= teamSize) break;
        picked.push(item.id);
      }
      return picked.slice(0, teamSize);
    }

    // Resistance (including Commander & Bodyguard): pick self + lowest-suspicion players
    const ranked = gameState.players
      .filter((p) => p.id !== botPlayer.id)
      .map((p) => ({
        id: p.id,
        score: (scores.get(p.id) ?? 0.25) + this._rng() * 0.08,
      }))
      .sort((a, b) => a.score - b.score);

    const team = [botPlayer.id];
    for (const item of ranked) {
      if (team.length >= teamSize) break;
      team.push(item.id);
    }
    return team.slice(0, teamSize);
  }

  voteTeam(botPlayer, gameState) {
    const team = gameState.proposedTeam;
    const isLastChance = gameState.consecutiveRejections >= 4;

    if (botPlayer.faction === FACTIONS.SPY) {
      if (isLastChance) return false; // Try to force 5th consecutive rejection win!
      const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
      const spyTeamIds = new Set([botPlayer.id, ...knowledge.knownPlayers.map((k) => k.id)]);
      const hasSpyOnTeam = team.some((id) => spyTeamIds.has(id));
      if (hasSpyOnTeam) return true;
      // Occasional bluff approval on Mission 1
      return gameState.missionIndex === 0 && this._rng() < 0.35;
    }

    // Resistance must approve on 5th proposal (4 rejections already) to avoid automatic Spy win
    if (isLastChance) return true;

    const scores = this.computeSuspicionScores(botPlayer, gameState);
    const maxSuspicion = Math.max(...team.map((id) => scores.get(id) ?? 0.25));

    if (botPlayer.role === ROLES.COMMANDER) {
      // Commander strongly rejects teams with known spies, with small stealth noise on M1
      if (maxSuspicion >= 0.9) return gameState.missionIndex === 0 && this._rng() < 0.1;
      return true;
    }

    if (gameState.missionIndex === 0) {
      return team.includes(botPlayer.id) || this._rng() < 0.65;
    }
    return maxSuspicion < 0.55;
  }

  executeMission(botPlayer, gameState, alreadyPlannedSabotages = 0) {
    if (botPlayer.faction === FACTIONS.RESISTANCE) {
      return MISSION_CARDS.SUCCESS;
    }

    const { failsRequired } = getMissionConfig(gameState.players.length, gameState.missionIndex);

    // If another spy already covered the required sabotages, play Success to avoid revealing both spies
    if (alreadyPlannedSabotages >= failsRequired) {
      return MISSION_CARDS.SUCCESS;
    }

    // Mission 1 stealth rule (50% chance to build trust if spies aren't close to losing)
    if (gameState.missionIndex === 0 && gameState.resistanceScore < 2 && this._rng() < 0.5) {
      return MISSION_CARDS.SUCCESS;
    }

    return MISSION_CARDS.SABOTAGE;
  }

  chooseAssassinationTarget(botPlayer, gameState) {
    const resistancePlayers = gameState.players.filter((p) => p.faction === FACTIONS.RESISTANCE);
    if (resistancePlayers.length === 0) return 0;

    // Score which Resistance player most consistently rejected Spy-tainted teams
    const spyIds = new Set(gameState.players.filter((p) => p.faction === FACTIONS.SPY).map((p) => p.id));
    const signal = new Map();
    for (const p of resistancePlayers) signal.set(p.id, this._rng() * 0.2);

    for (const entry of gameState.history) {
      const teamHasSpy = entry.teamIds.some((id) => spyIds.has(id));
      for (const id of entry.rejecterIds) {
        if (signal.has(id) && teamHasSpy) signal.set(id, signal.get(id) + 1.0);
      }
      for (const id of entry.approverIds) {
        if (signal.has(id) && !teamHasSpy) signal.set(id, signal.get(id) + 0.5);
      }
    }

    resistancePlayers.sort((a, b) => (signal.get(b.id) ?? 0) - (signal.get(a.id) ?? 0));
    return resistancePlayers[0].id;
  }
}
