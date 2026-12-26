import test from 'node:test';
import assert from 'node:assert/strict';
import {
  GameEngine,
  STATES,
  REVEAL_MODES,
  CONTROL_MODES,
  MISSION_CARDS,
  validateMatchSnapshot,
} from '../src/core/game-engine.js';
import { BotAI } from '../src/core/bot-ai.js';
import { FACTIONS, MODES, ROLES } from '../src/core/rules.js';

// RNG determinístico (mulberry32) para simulações reproduzíveis.
function seededRng(seed) {
  let a = seed >>> 0;
  return () => {
    a |= 0; a = (a + 0x6D2B79F5) | 0;
    let t = Math.imul(a ^ (a >>> 15), 1 | a);
    t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
    return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
  };
}

function revealAllHumans(engine) {
  let guard = 0;
  while (engine.state.phase === STATES.ROLE_REVEAL
    && !engine.state.nightNarration.active && guard < 30) {
    guard++;
    assert.equal(engine.openRevealCard(), true);
    assert.equal(engine.confirmRevealSeen(), true);
  }
}

test('updateConfig no meio da partida preserva papéis/elenco e aceita volume/vibração/gráficos/controles/IP', () => {
  const engine = new GameEngine({ rng: seededRng(42) });
  engine.goToSetup();
  engine.setPlayerCount(8);
  engine.updateConfig({ mode: MODES.COMPLETE });
  engine.startMatch();
  revealAllHumans(engine);
  assert.equal(engine.state.phase, STATES.TEAM_PROPOSAL);

  const playersBefore = JSON.parse(JSON.stringify(engine.state.players));
  const selectedBefore = engine.getSelectedFamilyIndices();
  assert.ok(playersBefore.every((p) => p.role && p.faction));

  // Pausa → volume (o bug crítico) junto de tentativas de mudar a partida.
  engine.updateConfig({
    audioVolume: 0.2,
    rumbleEnabled: false,
    graphicsQuality: 'PERFORMANCE',
    controlMode: CONTROL_MODES.MULTI_CONTROLLER,
    updateServerUrl: '192.168.0.99:8787',
    mode: MODES.CLASSIC,
    playerCount: 5,
    roleOptions: { bodyguard: false, blindSpy: true },
    revealMode: REVEAL_MODES.TABLE_EYES_CLOSED,
    discussionSeconds: 0,
    mediatorMode: true,
  });

  // Preferências seguras aplicadas…
  assert.equal(engine.state.config.audioVolume, 0.2);
  assert.equal(engine.state.config.rumbleEnabled, false);
  assert.equal(engine.state.config.graphicsQuality, 'PERFORMANCE');
  assert.equal(engine.state.config.controlMode, CONTROL_MODES.MULTI_CONTROLLER);
  assert.equal(engine.state.config.updateServerUrl, '192.168.0.99:8787');
  // …configuração da partida e elenco intactos.
  assert.equal(engine.state.config.mode, MODES.COMPLETE);
  assert.equal(engine.state.config.playerCount, 8);
  assert.equal(engine.state.config.revealMode, REVEAL_MODES.DIGITAL_PASS);
  assert.equal(engine.state.config.discussionSeconds, 180);
  assert.equal(engine.state.config.mediatorMode, false);
  assert.deepEqual(engine.state.players, playersBefore);
  assert.deepEqual(engine.getSelectedFamilyIndices(), selectedBefore);

  // Também durante a revelação de papéis e no GAME_OVER nada é apagado.
  const engine2 = new GameEngine({ rng: seededRng(7) });
  engine2.goToSetup();
  engine2.setPlayerCount(5);
  engine2.startMatch();
  const roles2 = engine2.state.players.map((p) => p.role);
  engine2.updateConfig({ audioVolume: 0.5, playerCount: 10, mode: MODES.CLASSIC });
  assert.deepEqual(engine2.state.players.map((p) => p.role), roles2);
  assert.equal(engine2.state.config.playerCount, 5);
  assert.equal(engine2.toggleFamilyMember(9), false);

  // Em SETUP continua funcionando normalmente.
  engine2.returnToSetup();
  engine2.updateConfig({ playerCount: 6, mode: MODES.CLASSIC });
  assert.equal(engine2.state.config.playerCount, 6);
  assert.equal(engine2.state.config.mode, MODES.CLASSIC);
  assert.equal(engine2.state.players.length, 6);
});

test('ritual TABLE_EYES_CLOSED mantém a revelação digital e só depois roda a narração', () => {
  const engine = new GameEngine({ rng: seededRng(3) });
  engine.goToSetup();
  engine.setPlayerCount(6);
  engine.updateConfig({ mode: MODES.COMPLETE, revealMode: REVEAL_MODES.TABLE_EYES_CLOSED });
  engine.startMatch();

  assert.equal(engine.state.phase, STATES.ROLE_REVEAL);
  assert.equal(engine.state.nightNarration.pending, true);
  assert.equal(engine.state.nightNarration.active, false);
  assert.ok(engine.state.players.every((p) => p.hasSeenRole === false));
  assert.ok(engine.getCurrentRevealPlayer());
  // Avançar a narração não pula a revelação digital.
  assert.equal(engine.advanceNightNarration(), false);

  revealAllHumans(engine);

  // Todos viram o papel; agora o ritual, ainda em ROLE_REVEAL.
  assert.ok(engine.state.players.every((p) => p.hasSeenRole === true));
  assert.equal(engine.state.phase, STATES.ROLE_REVEAL);
  assert.equal(engine.state.nightNarration.pending, false);
  assert.equal(engine.state.nightNarration.active, true);
  assert.equal(engine.state.nightNarration.stepIndex, 0);
  assert.equal(engine.getCurrentRevealPlayer(), null);
  assert.equal(engine.openRevealCard(), false);

  let guard = 0;
  while (engine.state.phase === STATES.ROLE_REVEAL && guard < 20) {
    guard++;
    assert.equal(engine.advanceNightNarration(), true);
  }
  assert.equal(engine.state.phase, STATES.TEAM_PROPOSAL);
  assert.equal(engine.state.nightNarration.active, false);

  // Modo digital: sem ritual pendente, vai direto para a proposta.
  const digital = new GameEngine({ rng: seededRng(3) });
  digital.goToSetup();
  digital.setPlayerCount(6);
  digital.updateConfig({ revealMode: REVEAL_MODES.DIGITAL_PASS });
  digital.startMatch();
  assert.equal(digital.state.nightNarration.pending, false);
  revealAllHumans(digital);
  assert.equal(digital.state.phase, STATES.TEAM_PROPOSAL);
});

function startedEngineInProposal() {
  const engine = new GameEngine({ rng: seededRng(11) });
  engine.goToSetup();
  engine.setPlayerCount(7);
  engine.updateConfig({ mode: MODES.COMPLETE });
  engine.startMatch();
  revealAllHumans(engine);
  assert.equal(engine.state.phase, STATES.TEAM_PROPOSAL);
  return engine;
}

test('snapshot inválido é rejeitado inteiro, sem crash e sem tocar no estado atual', () => {
  const engine = startedEngineInProposal();
  const valid = engine.exportMatchSnapshot();
  assert.equal(validateMatchSnapshot(valid), true);
  assert.equal(new GameEngine().resumeMatchSnapshot(JSON.parse(JSON.stringify(valid))), true);

  const mutations = [
    ['null', () => null],
    ['string', () => 'save'],
    ['array', () => []],
    ['fase GAME_OVER', (s) => { s.phase = STATES.GAME_OVER; }],
    ['fase SETUP', (s) => { s.phase = STATES.SETUP; }],
    ['missionIndex 5', (s) => { s.missionIndex = 5; }],
    ['missionIndex -1', (s) => { s.missionIndex = -1; }],
    ['missionIndex fracionário', (s) => { s.missionIndex = 1.5; }],
    ['playerCount != players.length', (s) => { s.config.playerCount = 8; }],
    ['id duplicado', (s) => { s.players[1].id = s.players[0].id; }],
    ['familyId duplicado', (s) => { s.players[1].familyId = s.players[0].familyId; }],
    ['familyId fora do elenco', (s) => { s.players[0].familyId = 99; }],
    ['papel inválido', (s) => { s.players[0].role = 'REI'; }],
    ['facção não bate com papel', (s) => {
      s.players[0].faction = s.players[0].faction === FACTIONS.SPY ? FACTIONS.RESISTANCE : FACTIONS.SPY;
    }],
    ['contagem de papéis errada', (s) => {
      const res = s.players.find((p) => p.role === ROLES.RESISTANCE);
      res.role = ROLES.SPY; res.faction = FACTIONS.SPY;
    }],
    ['dois Comandantes', (s) => {
      const res = s.players.find((p) => p.role === ROLES.RESISTANCE);
      res.role = ROLES.COMMANDER;
    }],
    ['placar 4', (s) => { s.resistanceScore = 4; }],
    ['placar incoerente com resultados', (s) => { s.spyScore = 1; }],
    ['leaderIndex fora', (s) => { s.leaderIndex = 7; }],
    ['proposedTeam duplicada', (s) => { s.proposedTeam = [0, 0]; }],
    ['proposedTeam id inválido', (s) => { s.proposedTeam = [99]; }],
    ['revealCursor fora da fila', (s) => { s.revealCursor = 99; }],
    ['revealQueue incoerente', (s) => { s.revealQueue = [0, 1]; }],
    ['hasSeenRole incoerente', (s) => { s.players[0].hasSeenRole = false; }],
    ['modo inválido', (s) => { s.config.mode = 'HARDCORE'; }],
    ['volume inválido', (s) => { s.config.audioVolume = 2; }],
    ['missionResults curto', (s) => { s.missionResults = [null, null]; }],
    ['resultado futuro preenchido', (s) => {
      s.missionResults[2] = { missionNumber: 3, teamIds: [0, 1, 2], sabotageCount: 0, outcome: FACTIONS.RESISTANCE };
    }],
    ['winner preenchido no meio', (s) => { s.winner = FACTIONS.SPY; }],
    ['histórico malformado', (s) => { s.history = [{ type: 'VOTE' }]; }],
    ['nightNarration malformada', (s) => { s.nightNarration = { active: true, pending: true, steps: [], stepIndex: 0 }; }],
  ];

  for (const [label, mutate] of mutations) {
    const snap = JSON.parse(JSON.stringify(valid));
    const replacement = mutate(snap);
    const candidate = replacement === undefined ? snap : replacement;
    const target = startedEngineInProposal();
    const before = JSON.parse(JSON.stringify(target.state));
    assert.equal(validateMatchSnapshot(candidate), false, label);
    assert.equal(target.resumeMatchSnapshot(candidate), false, label);
    assert.deepEqual(JSON.parse(JSON.stringify(target.state)), before, label);
  }

  // Estrutura circular não pode derrubar o resume.
  const circular = JSON.parse(JSON.stringify(valid));
  circular.self = circular;
  assert.equal(new GameEngine().resumeMatchSnapshot(circular), false);
});

test('snapshot em fases avançadas valida e retoma (votação, execução, revelação, assassinato)', () => {
  const engine = startedEngineInProposal();
  const teamSize = engine.getCurrentMissionConfig().teamSize;
  for (let i = 0; i < teamSize; i++) engine.toggleTeamMember(i);
  engine.submitProposedTeam();
  assert.equal(validateMatchSnapshot(engine.exportMatchSnapshot()), true);
  engine.submitQuickVotes();
  assert.equal(engine.state.voteBannerActive, true);
  assert.equal(validateMatchSnapshot(engine.exportMatchSnapshot()), true);
  engine.finishVoteBanner();
  assert.equal(engine.state.phase, STATES.MISSION_EXECUTION);
  engine.openMissionTerminal();
  engine.selectMissionCard(MISSION_CARDS.SUCCESS);
  engine.confirmMissionCard();
  const midMission = engine.exportMatchSnapshot();
  assert.equal(validateMatchSnapshot(midMission), true);
  const resumed = new GameEngine();
  assert.equal(resumed.resumeMatchSnapshot(midMission), true);
  assert.equal(resumed.state.phase, STATES.MISSION_EXECUTION);
  assert.equal(resumed.state.missionTurn.terminalOpen, false);

  // Snapshot com fila de missão incoerente com a fase é rejeitado.
  const broken = JSON.parse(JSON.stringify(midMission));
  broken.missionQueue = [0];
  assert.equal(validateMatchSnapshot(broken), false);
  const broken2 = JSON.parse(JSON.stringify(midMission));
  broken2.missionSubmissions = [];
  assert.equal(validateMatchSnapshot(broken2), false);
});

test('retomar snapshot sincroniza elenco/pool e a revanche mantém o mesmo elenco', () => {
  const engine = new GameEngine({ rng: seededRng(5) });
  engine.goToSetup();
  while (engine.state.config.playerCount > 5) {
    const ids = engine.getSelectedFamilyIndices();
    engine.toggleFamilyMember(ids[ids.length - 1]);
  }
  engine.toggleFamilyMember(9); // entra Fernanda (6 jogadores)
  engine.toggleFamilyMember(0); // sai Thiago (volta a 5)
  engine.renameFamilyMember(9, 'Nanda');
  engine.toggleFamilyBot(9); // Fernanda vira bot
  const selected = engine.getSelectedFamilyIndices();
  assert.deepEqual(selected, [1, 2, 3, 4, 9]);

  engine.startMatch();
  revealAllHumans(engine);
  const snapshot = engine.exportMatchSnapshot();
  const names = snapshot.players.map((p) => p.name);
  const bots = snapshot.players.map((p) => p.isBot);

  // Aparelho "novo": elenco padrão de 8, sem renomes.
  const fresh = new GameEngine({ rng: seededRng(9) });
  assert.equal(fresh.state.config.playerCount, 8);
  assert.equal(fresh.resumeMatchSnapshot(snapshot), true);
  assert.deepEqual(fresh.getSelectedFamilyIndices(), selected);
  assert.equal(fresh.state.config.playerCount, 5);
  assert.equal(fresh.getFamilyPool()[9].name, 'Nanda');
  assert.equal(fresh.getFamilyPool()[9].isBot, true);

  fresh.rematchSamePlayers();
  assert.deepEqual(fresh.state.players.map((p) => p.familyId), selected);
  assert.deepEqual(fresh.state.players.map((p) => p.name), names);
  assert.deepEqual(fresh.state.players.map((p) => p.isBot), bots);
  assert.ok(fresh.state.players.every((p) => p.role && p.faction));
});

test('líder espião na missão 4 (7 jogadores, 2 sabotagens) às vezes leva um aliado', () => {
  const engine = new GameEngine({ rng: seededRng(21) });
  engine.goToSetup();
  engine.setPlayerCount(7);
  engine.updateConfig({ mode: MODES.COMPLETE });
  engine.startMatch();
  revealAllHumans(engine);
  engine.state.missionIndex = 3; // missão 4: equipe de 4, exige 2 sabotagens
  const spyLeader = engine.state.players.find((p) => p.faction === FACTIONS.SPY);
  const spyIds = new Set(engine.state.players.filter((p) => p.faction === FACTIONS.SPY).map((p) => p.id));

  const ai = new BotAI(seededRng(1234));
  let withAlly = 0;
  const runs = 500;
  for (let i = 0; i < runs; i++) {
    const team = ai.proposeTeam(spyLeader, engine.state);
    assert.equal(team.length, 4);
    assert.equal(new Set(team).size, 4);
    assert.ok(team.includes(spyLeader.id));
    if (team.filter((id) => spyIds.has(id)).length >= 2) withAlly++;
  }
  // Antes da correção era 0/2000; agora a maioria leva aliado, sem ser sempre.
  assert.ok(withAlly > runs * 0.5, `com aliado: ${withAlly}/${runs}`);
  assert.ok(withAlly < runs, `com aliado: ${withAlly}/${runs}`);
});

test('sabotagem coordenada conta sabotagem já submetida por humano', () => {
  const engine = new GameEngine({ rng: seededRng(31) });
  engine.goToSetup();
  engine.setPlayerCount(7);
  engine.updateConfig({ mode: MODES.COMPLETE });
  engine.startMatch();
  revealAllHumans(engine);
  const spyBot = engine.state.players.find((p) => p.faction === FACTIONS.SPY);
  const ai = new BotAI(() => 0.9); // sem furtividade de missão 1

  // Missão 2 (1 sabotagem basta): humano já sabotou → bot joga Sucesso.
  engine.state.phase = STATES.MISSION_EXECUTION;
  engine.state.missionIndex = 1;
  engine.state.missionSubmissions = [MISSION_CARDS.SABOTAGE];
  assert.equal(ai.executeMission(spyBot, engine.state, 0), MISSION_CARDS.SUCCESS);
  // Formas explícitas da API (objeto no 3º ou 4º argumento).
  assert.equal(
    ai.executeMission(spyBot, engine.state, { missionSubmissions: [MISSION_CARDS.SABOTAGE] }),
    MISSION_CARDS.SUCCESS,
  );
  assert.equal(
    ai.executeMission(spyBot, engine.state, 0, { submittedSabotages: 1 }),
    MISSION_CARDS.SUCCESS,
  );
  // Sem sabotagem submetida, o bot sabota.
  engine.state.missionSubmissions = [MISSION_CARDS.SUCCESS];
  assert.equal(ai.executeMission(spyBot, engine.state, 0), MISSION_CARDS.SABOTAGE);

  // Missão 4 (exige 2): 1 sabotagem humana → bot completa a segunda;
  // 2 já submetidas → bot joga Sucesso. planned+submitted não soma em dobro.
  engine.state.missionIndex = 3;
  engine.state.missionSubmissions = [MISSION_CARDS.SABOTAGE];
  assert.equal(ai.executeMission(spyBot, engine.state, 0), MISSION_CARDS.SABOTAGE);
  engine.state.missionSubmissions = [MISSION_CARDS.SABOTAGE, MISSION_CARDS.SABOTAGE];
  assert.equal(ai.executeMission(spyBot, engine.state, 0), MISSION_CARDS.SUCCESS);
  engine.state.missionSubmissions = [MISSION_CARDS.SABOTAGE];
  assert.equal(ai.executeMission(spyBot, engine.state, 1), MISSION_CARDS.SABOTAGE);
});

test('conhecimento do Comandante bot não decai com missões de sucesso', () => {
  const engine = new GameEngine({ rng: seededRng(41) });
  engine.goToSetup();
  engine.setPlayerCount(8);
  engine.updateConfig({ mode: MODES.COMPLETE });
  engine.startMatch();
  revealAllHumans(engine);
  const commander = engine.state.players.find((p) => p.role === ROLES.COMMANDER);
  const knownSpy = engine.state.players.find(
    (p) => p.faction === FACTIONS.SPY && p.role !== ROLES.DEEP_COVER,
  );
  const others = engine.state.players.filter((p) => p.id !== knownSpy.id).map((p) => p.id);

  // Cinco missões de sucesso com o espião conhecido na equipe.
  engine.state.history = Array.from({ length: 5 }, () => ({
    type: 'VOTE',
    missionNumber: 2,
    leaderId: others[0],
    teamIds: [knownSpy.id, others[0], others[1]],
    approverIds: others,
    rejecterIds: [knownSpy.id],
    approved: true,
    missionOutcome: FACTIONS.RESISTANCE,
    sabotageCount: 0,
  }));

  const ai = new BotAI(() => 0.5);
  const scores = ai.computeSuspicionScores(commander, engine.state);
  assert.ok(scores.get(knownSpy.id) >= 0.9, `suspeita: ${scores.get(knownSpy.id)}`);

  engine.state.missionIndex = 2;
  engine.state.proposedTeam = [knownSpy.id, others[0], others[1]];
  assert.equal(ai.voteTeam(commander, engine.state), false);
});

test('Assassino bot não usa o Espião Cego como sinal de Comandante', () => {
  const engine = new GameEngine({ rng: seededRng(51) });
  engine.goToSetup();
  engine.setPlayerCount(8);
  engine.updateConfig({
    mode: MODES.COMPLETE,
    roleOptions: { bodyguard: false, falseCommander: false, deepCover: false, blindSpy: true },
  });
  engine.startMatch();
  revealAllHumans(engine);
  const assassin = engine.state.players.find((p) => p.role === ROLES.ASSASSIN);
  const blindSpy = engine.state.players.find((p) => p.role === ROLES.BLIND_SPY);
  const knownSpy = engine.state.players.find(
    (p) => p.faction === FACTIONS.SPY && p.id !== assassin.id && p.id !== blindSpy.id,
  );
  assert.ok(assassin && blindSpy && knownSpy);
  const resistance = engine.state.players.filter((p) => p.faction === FACTIONS.RESISTANCE);
  const [playerA, playerB, playerC, playerD] = resistance;

  const entry = (teamIds, rejecterIds, approverIds) => ({
    type: 'VOTE',
    missionNumber: 1,
    leaderId: teamIds[0],
    teamIds,
    approverIds,
    rejecterIds,
    approved: approverIds.length > rejecterIds.length,
    missionOutcome: null,
    sabotageCount: null,
  });
  engine.state.history = [
    // A rejeitou 3 equipes que só tinham o Espião Cego (desconhecido do
    // Assassino): isso NÃO pode virar sinal contra A.
    entry([blindSpy.id, playerC.id, playerD.id], [playerA.id], [assassin.id, knownSpy.id]),
    entry([blindSpy.id, playerC.id, playerD.id], [playerA.id], [assassin.id, knownSpy.id]),
    entry([blindSpy.id, playerC.id, playerD.id], [playerA.id], [assassin.id, knownSpy.id]),
    // B rejeitou 1 equipe com espião conhecido: sinal de verdade.
    entry([knownSpy.id, playerC.id, playerD.id], [playerB.id], [assassin.id, blindSpy.id]),
  ];

  const ai = new BotAI(() => 0);
  assert.equal(ai.chooseAssassinationTarget(assassin, engine.state), playerB.id);
});
