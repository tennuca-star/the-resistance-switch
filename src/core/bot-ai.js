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

    // Conhecimento de papel NÃO decai: missão de sucesso com um espião
    // conhecido na equipe não pode "limpar" quem o Comandante já identificou
    // (nem um aliado que o espião conhece). Reaplica o piso após o histórico.
    if (botPlayer.role === ROLES.COMMANDER) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, Math.max(scores.get(known.id) ?? 0, 0.98));
      }
    } else if (botPlayer.faction === FACTIONS.SPY) {
      for (const known of knowledge.knownPlayers) {
        scores.set(known.id, Math.max(scores.get(known.id) ?? 0, 0.95));
      }
    }

    return scores;
  }

  proposeTeam(botPlayer, gameState) {
    const { teamSize } = getMissionConfig(gameState.players.length, gameState.missionIndex);
    const scores = this.computeSuspicionScores(botPlayer, gameState);

    if (botPlayer.faction === FACTIONS.SPY) {
      const { failsRequired } = getMissionConfig(gameState.players.length, gameState.missionIndex);
      const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
      const knownAllies = new Set(knowledge.knownPlayers.map((k) => k.id));
      const picked = [botPlayer.id];

      // Missão 4 com 7+ jogadores exige 2 sabotagens: sozinho o líder
      // espião NUNCA derruba a missão, então ele leva um aliado conhecido
      // na maioria das vezes (não sempre, para não virar padrão óbvio).
      // Espião Cego não conhece aliados, então não tem quem levar.
      if (failsRequired > 1 && knownAllies.size > 0 && teamSize > 1 && this._rng() < 0.9) {
        const ally = [...knownAllies]
          .map((id) => ({ id, jitter: this._rng() }))
          .sort((a, b) => a.jitter - b.jitter)[0];
        picked.push(ally.id);
      }

      const others = gameState.players
        .filter((p) => p.id !== botPlayer.id && !picked.includes(p.id))
        .map((p) => {
          const isAlly = knownAllies.has(p.id);
          // Para aliado, a suspeita "interna" (0.95) não é a suspeita da
          // mesa; usa a base pública para ele poder entrar às vezes também
          // nas missões de 1 sabotagem, sem lotar a equipe de espiões.
          const publicSuspicion = isAlly ? 0.25 : (scores.get(p.id) ?? 0.25);
          return {
            id: p.id,
            weight: (isAlly ? 0.45 : 0.2) + publicSuspicion * 0.4 + this._rng() * 0.25,
          };
        })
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
      const knownSpiesOnTeam = team.filter((id) => spyTeamIds.has(id)).length;
      if (knownSpiesOnTeam > 0) {
        // Missão que exige 2 sabotagens com só 1 espião conhecido na equipe
        // não cai: o espião costuma rejeitar para tentar uma equipe melhor.
        const { failsRequired } = getMissionConfig(gameState.players.length, gameState.missionIndex);
        if (failsRequired > 1 && knownSpiesOnTeam < failsRequired) {
          return this._rng() < 0.3;
        }
        return true;
      }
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

  // Assinaturas aceitas (compatível com a chamada antiga do app):
  //   executeMission(bot, state, alreadyPlannedSabotages)
  //   executeMission(bot, state, { alreadyPlannedSabotages, missionSubmissions })
  //   executeMission(bot, state, alreadyPlannedSabotages, { missionSubmissions })
  //   executeMission(bot, state, alreadyPlannedSabotages, { submittedSabotages })
  // missionSubmissions = cartas já submetidas nesta missão (humanos + bots);
  // submittedSabotages = quantas sabotagens já foram submetidas. Sem contexto
  // explícito, lê gameState.missionSubmissions durante MISSION_EXECUTION.
  // Sabotagens já submetidas por HUMANOS contam: se um humano espião já
  // sabotou o suficiente, o bot joga Sucesso em vez de se entregar à toa.
  executeMission(botPlayer, gameState, alreadyPlannedSabotages = 0, context = null) {
    if (botPlayer.faction === FACTIONS.RESISTANCE) {
      return MISSION_CARDS.SUCCESS;
    }

    const { failsRequired } = getMissionConfig(gameState.players.length, gameState.missionIndex);

    let planned = 0;
    let submitted = null;
    const readContext = (ctx) => {
      if (!ctx || typeof ctx !== 'object') return;
      if (Number.isFinite(ctx.alreadyPlannedSabotages)) {
        planned = Math.max(planned, ctx.alreadyPlannedSabotages);
      }
      if (Array.isArray(ctx.missionSubmissions)) {
        submitted = ctx.missionSubmissions.filter((c) => c === MISSION_CARDS.SABOTAGE).length;
      } else if (Number.isFinite(ctx.submittedSabotages)) {
        submitted = ctx.submittedSabotages;
      }
    };
    if (typeof alreadyPlannedSabotages === 'number' && Number.isFinite(alreadyPlannedSabotages)) {
      planned = alreadyPlannedSabotages;
    } else {
      readContext(alreadyPlannedSabotages);
    }
    readContext(context);
    if (submitted === null && gameState.phase === 'MISSION_EXECUTION'
      && Array.isArray(gameState.missionSubmissions)) {
      submitted = gameState.missionSubmissions
        .filter((c) => c === MISSION_CARDS.SABOTAGE).length;
    }
    // planned (bots) e submitted (humanos+bots) se sobrepõem: usa o maior,
    // nunca a soma, para não contar a mesma sabotagem duas vezes.
    const coveredSabotages = Math.max(planned, submitted ?? 0);

    // If the required sabotages are already covered, play Success to avoid revealing extra spies
    if (coveredSabotages >= failsRequired) {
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

    // Score which Resistance player most consistently rejected Spy-tainted teams.
    // Só contam os espiões que o Assassino CONHECE (ele mesmo + aliados da
    // revelação): o Espião Cego é desconhecido para ele, então rejeitar uma
    // equipe que só tinha o Cego não é sinal de Comandante.
    const knowledge = computeRoleKnowledge(botPlayer, gameState.players);
    const spyIds = new Set([botPlayer.id, ...knowledge.knownPlayers.map((k) => k.id)]);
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
