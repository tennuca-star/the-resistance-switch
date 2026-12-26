import test from 'node:test';
import assert from 'node:assert/strict';
import { ResistanceApp } from '../src/app.js';
import { STATES, VOTE_MODES, CONTROL_MODES } from '../src/core/game-engine.js';

function makeApp(rng = () => 0.2) {
  const app = new ResistanceApp({
    platform: {
      isDocked: () => false,
      loadStorage: () => null,
      saveStorage: () => {},
      spriteBaseUrl: '',
      embeddedSprites: null,
    },
    rng,
  });
  app.init();
  return app;
}

function pad(pressedIdx = []) {
  return {
    buttons: Array.from({ length: 17 }, (_, i) => ({ pressed: pressedIdx.includes(i) })),
    axes: [0, 0],
  };
}

test('voto secreto fica atrás de cortina até segurar (A)', () => {
  const app = makeApp();
  app.engine.goToSetup();
  app.engine.updateConfig({ voteMode: VOTE_MODES.SECRET_PASS });
  app.engine.setPlayerCount(5);
  app.engine.startMatch();
  // Pula revelação: marca todos como vistos e avança para proposta/votação
  app.engine.state.players.forEach((p) => { p.hasSeenRole = true; p.isBot = false; });
  app.engine.state.phase = STATES.TEAM_PROPOSAL;
  app.engine.state.proposedTeam = [0, 1];
  app.engine.submitProposedTeam();
  assert.equal(app.engine.state.phase, STATES.TEAM_VOTE);

  // Sem segurar A, setas não escolhem voto
  app.update(0.016, [pad([14])]); // esquerda
  app.update(0.016, [pad([])]);
  assert.equal(app.ui.secretVoteChoice, null);
  assert.equal(app.ui.secretVoteCurtainOpen, false);

  // Segurar A (botão 0) por 0,5s abre a cortina
  for (let i = 0; i < 40; i++) app.update(0.016, [pad([1])]); // botão A
  assert.equal(app.ui.secretVoteCurtainOpen, true);
  app.update(0.016, [pad([])]);

  // Agora a seta escolhe
  app.update(0.016, [pad([14])]);
  assert.equal(app.ui.secretVoteChoice, true);
});

test('multi-controle com 1 controle só usa a grade (slots null não travam)', () => {
  const app = makeApp();
  app.engine.goToSetup();
  app.engine.updateConfig({ controlMode: CONTROL_MODES.MULTI_CONTROLLER, voteMode: VOTE_MODES.ROOM_QUICK });
  app.engine.setPlayerCount(5);
  app.engine.startMatch();
  app.engine.state.players.forEach((p) => { p.isBot = false; });
  app.engine.state.phase = STATES.TEAM_VOTE;
  app._lastPhase = STATES.TEAM_VOTE;
  app.engine.state.voteBannerActive = false;
  app.engine.state.quickVotes = { 0: true, 1: true, 2: true, 3: true, 4: true };
  app.ui.voteCountdown = 0;
  app.ui.boardFocus = 2;
  const before = app.engine.state.quickVotes[2];
  // 1 controle conectado + slots null (como getGamepads retorna)
  app.update(0.016, [pad([1]), null, null, null]); // botão A + slots vazios
  assert.notEqual(app.engine.state.quickVotes[2], before, 'grade alternou o voto do assento focado');
});

test('líder bot: toque durante a espera não adultera a equipe nem trava', () => {
  const app = makeApp(() => 0.42);
  app.engine.goToSetup();
  app.engine.setPlayerCount(5);
  app.engine.startMatch();
  app.engine.state.players.forEach((p, i) => { p.isBot = i === app.engine.state.leaderIndex; });
  app.engine.state.phase = STATES.TEAM_PROPOSAL;
  app._lastPhase = STATES.TEAM_PROPOSAL;
  app.ui.botActionTimer = 0.01;
  // Toque tentando selecionar alguém antes do bot agir
  app.ui.onBoardCardTap(4);
  assert.deepEqual(app.engine.state.proposedTeam, []);
  // Bot age e submete equipe do tamanho certo
  app.update(0.05, [pad([])]);
  assert.equal(app.engine.state.phase, STATES.TEAM_VOTE);
});
