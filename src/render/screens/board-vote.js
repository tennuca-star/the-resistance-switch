import { THEME, font, displayFont, setFont } from '../theme.js';
import {
  computePlayerGridLayout,
  drawHudHeader,
  drawPlayerCard,
  drawControlBar,
  drawRoundedRect,
} from '../ui-components.js';
import { VOTE_MODES, CONTROL_MODES, getPlayerMissionBadges } from '../../core/game-engine.js';

export function renderTeamProposalScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const leader = gameState.players[gameState.leaderIndex];
  const highQuality = gameState.config.graphicsQuality !== 'PERFORMANCE';

  drawHudHeader(ctx, gameState, animator, ui.timer, sprites);

  const chosen = gameState.proposedTeam.length;
  const ready = chosen === ui.requiredTeamSize;

  const rects = computePlayerGridLayout(gameState.players.length);
  gameState.players.forEach((player, idx) => {
    const r = rects[idx];
    const selected = gameState.proposedTeam.includes(player.id);
    const focused = !leader.isBot && ui.boardFocus === idx;
    drawPlayerCard(ctx, r, player, {
      focused,
      isLeader: idx === gameState.leaderIndex,
      selected,
      missionTrail: getPlayerMissionBadges(player.id, gameState.missionResults),
      highQuality,
    }, sprites, animator);

    if (!leader.isBot) {
      hitBoxes.push({ x: r.x, y: r.y, w: r.w, h: r.h, onTap: () => ui.onBoardCardTap(idx) });
    }
  });

  // Floating status ribbon cleanly placed between HUD header (y<=148) and cards (y>=190)
  const bannerW = 860;
  const bannerX = (THEME.WIDTH - bannerW) / 2;
  const bannerY = 154;
  const bannerColor = leader.isBot
    ? '#312E81'
    : ready
      ? '#14532D'
      : '#101828';
  const bannerBorder = leader.isBot
    ? '#818CF8'
    : ready
      ? THEME.COLORS.approve
      : THEME.COLORS.focus;

  drawRoundedRect(ctx, bannerX, bannerY, bannerW, 28, 9, bannerColor, bannerBorder, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(14, '800'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const msg = leader.isBot
    ? `[CPU] CONVOCANDO: ${leader.name.toUpperCase()} ESTÁ ESCALANDO A EQUIPE...`
    : ready
      ? `✓ EQUIPE COMPLETA (${chosen}/${ui.requiredTeamSize}) — PRESSIONE (+) PARA IR À VOTAÇÃO!`
      : `★ CONVOCANDO AGORA: ${leader.name.toUpperCase()}  •  ESCOLHA ${ui.requiredTeamSize} AGENTES PARA A MISSÃO ${gameState.missionIndex + 1} (${chosen}/${ui.requiredTeamSize})`;
  ctx.fillText(msg, THEME.WIDTH / 2, bannerY + 15);

  if (ready && !leader.isBot) {
    hitBoxes.push({ x: bannerX, y: bannerY, w: bannerW, h: 28, onTap: () => ui.onConfirmTeamTap() });
  }

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mover' },
    { button: 'A', label: 'Escalar / Remover' },
    ...(ready && !leader.isBot ? [{ button: '+', label: 'Confirmar Equipe' }] : []),
    ...(ui.timer.enabled ? [{ button: 'X', label: ui.timer.paused ? 'Retomar Timer' : 'Pausar Timer' }] : []),
    ...(ui.timer.enabled ? [{ button: 'R', label: 'Zerar Timer' }] : []),
    { button: 'Y', label: 'Histórico' },
    { button: '-', label: 'Regras / Config' },
  ]);
}

export function renderTeamVoteScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  const highQuality = gameState.config.graphicsQuality !== 'PERFORMANCE';
  drawHudHeader(ctx, gameState, animator, { enabled: false }, sprites);

  // Vote Result Banner (Approved or Rejected)
  if (gameState.voteBannerActive && gameState.lastVoteResult) {
    const res = gameState.lastVoteResult;
    const rects = computePlayerGridLayout(gameState.players.length);
    gameState.players.forEach((player, idx) => {
      drawPlayerCard(ctx, rects[idx], player, {
        isLeader: idx === gameState.leaderIndex,
        selected: gameState.proposedTeam.includes(player.id),
        voteState: res.approverIds.includes(player.id),
        missionTrail: getPlayerMissionBadges(player.id, gameState.missionResults),
        highQuality,
      }, sprites, animator);
    });

    const bw = 740;
    const bh = 160;
    const bx = cx - bw / 2;
    const by = 308;
    const accent = res.approved ? THEME.COLORS.approve : THEME.COLORS.reject;
    drawRoundedRect(ctx, bx, by, bw, bh, 18, 'rgba(5,7,12,0.95)', accent, 4);

    ctx.fillStyle = accent;
    setFont(ctx, displayFont(42, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(res.approved ? '✓ EQUIPE APROVADA!' : '✕ EQUIPE REJEITADA!', cx, by + 50);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(19, '700'));
    const detail = res.approved
      ? `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar — Hora da Missão!`
      : `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar (Empate rejeita) — Rejeições: ${gameState.consecutiveRejections}/5`;
    ctx.fillText(detail, cx, by + 98);

    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, displayFont(16, '800'));
    ctx.fillText('Pressione (+) ou (A) para continuar', cx, by + 134);
    hitBoxes.push({ x: bx, y: by, w: bw, h: bh, onTap: () => ui.onFinishVoteBannerTap() });

    drawControlBar(ctx, [
      { button: '+', label: 'Continuar' },
      { button: 'A', label: 'Continuar' },
      { button: 'Y', label: 'Histórico' },
    ]);
    return;
  }

  // Mode A: Room Quick Vote Countdown (3... 2... 1... VOTEM!)
  if (gameState.config.voteMode === VOTE_MODES.ROOM_QUICK && ui.voteCountdown > 0) {
    drawRoundedRect(ctx, safe.left + 110, 196, safe.width - 220, 390, 22, '#0B111E', THEME.COLORS.focus, 3);
    const num = Math.ceil(ui.voteCountdown);
    const pulse = 1 + (ui.voteCountdown - Math.floor(ui.voteCountdown)) * 0.25;

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, displayFont(22, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join('  •  ');
    ctx.fillText(`EQUIPE PROPOSTA: ${teamNames}`, cx, 246);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(24, '800'));
    ctx.fillText('PREPAREM O JOINHA: PARA CIMA (APROVAR) OU PARA BAIXO (REJEITAR)!', cx, 298);

    ctx.save();
    ctx.translate(cx, 424);
    ctx.scale(pulse, pulse);
    ctx.fillStyle = num <= 1 ? THEME.COLORS.approve : THEME.COLORS.focus;
    setFont(ctx, displayFont(132, '900'));
    ctx.fillText(String(num), 0, 0);
    ctx.restore();

    ctx.fillStyle = THEME.COLORS.textMuted;
    setFont(ctx, font(16, '600'));
    ctx.fillText('Pressione (A) ou (+) para pular a contagem', cx, 540);
    hitBoxes.push({ x: safe.left + 110, y: 196, w: safe.width - 220, h: 390, onTap: () => ui.onSkipCountdownTap() });

    drawControlBar(ctx, [{ button: 'A', label: 'Pular Contagem' }]);
    return;
  }

  // Mode A: Quick Tally Grid (supports 1 Controller, Multi-Controller up to 8 pads, and Pairs!)
  if (gameState.config.voteMode === VOTE_MODES.ROOM_QUICK) {
    const rects = computePlayerGridLayout(gameState.players.length);
    const cMode = gameState.config.controlMode;
    let approvals = 0;
    let rejections = 0;
    gameState.players.forEach((player, idx) => {
      const vote = Boolean(gameState.quickVotes[player.id]);
      if (vote) approvals++; else rejections++;
      const padBadge = cMode === CONTROL_MODES.MULTI_CONTROLLER && idx < 8
        ? `P${idx + 1}`
        : cMode === CONTROL_MODES.PAIRS_CONTROLLER && idx < 8
          ? `C${Math.floor(idx / 2) + 1}`
          : null;
      drawPlayerCard(ctx, rects[idx], player, {
        focused: ui.boardFocus === idx,
        isLeader: idx === gameState.leaderIndex,
        selected: gameState.proposedTeam.includes(player.id),
        voteState: vote,
        missionTrail: getPlayerMissionBadges(player.id, gameState.missionResults),
        padBadge,
        highQuality,
      }, sprites, animator);
      if (!player.isBot) {
        hitBoxes.push({ x: rects[idx].x, y: rects[idx].y, w: rects[idx].w, h: rects[idx].h, onTap: () => ui.onVoteCardTap(idx) });
      }
    });

    const willPass = approvals > rejections;
    const isMulti = cMode !== CONTROL_MODES.SINGLE_CONTROLLER;
    const bannerW = 1040;
    const bannerX = cx - bannerW / 2;
    drawRoundedRect(ctx, bannerX, 154, bannerW, 28, 9, willPass ? '#14532D' : '#7F1D1D', willPass ? THEME.COLORS.approve : THEME.COLORS.reject, 2);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(14, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const multiHint = isMulti
      ? `  •  CONTROLES (${ui.connectedGamepads || 0}/8): (A) APROVA / (B) REJEITA  •  (+) CONFIRMAR`
      : '  •  MARQUE QUEM REJEITOU E APERTE (+)';
    ctx.fillText(
      `VOTOS: ✓ ${approvals} APROVAR × ✕ ${rejections} REJEITAR (${willPass ? 'APROVADA' : 'REJEITADA'})${multiHint}`,
      cx,
      169,
    );
    hitBoxes.push({ x: bannerX, y: 154, w: bannerW, h: 28, onTap: () => ui.onConfirmVotesTap() });

    drawControlBar(ctx, [
      { button: 'D-Pad', label: 'Mover' },
      { button: 'A', label: 'Alternar Voto' },
      { button: '+', label: 'Confirmar Votos (Seguro)' },
      { button: 'Y', label: 'Histórico' },
      { button: '-', label: 'Regras / Config' },
    ]);
    return;
  }

  // Mode B: Secret Pass-and-Play Vote
  const voter = ui.currentSecretVoter;
  if (!voter) return;
  const avColor = THEME.AVATAR_COLORS[voter.id % THEME.AVATAR_COLORS.length];

  if (voter.isBot) {
    drawRoundedRect(ctx, safe.left + 120, 210, safe.width - 240, 340, 20, '#0B111E', '#818CF8', 2.5);
    ctx.fillStyle = '#818CF8';
    setFont(ctx, displayFont(20, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('VOTO SECRETO — AGENTE CPU', cx, 320);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(38, '900'));
    ctx.fillText(`[CPU] ${voter.name.toUpperCase()} ESTÁ VOTANDO...`, cx, 384);
    drawControlBar(ctx, [{ button: 'CPU', label: 'Registrando voto secreto...' }]);
    return;
  }

  drawRoundedRect(ctx, safe.left + 80, 186, safe.width - 160, 412, 20, '#05070C', THEME.COLORS.cardBorder, 2);
  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, displayFont(18, '700'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VOTO SECRETO NO CONTROLE — DEMAIS JOGADORES DESVIEM O OLHAR', cx, 224);

  if (!ui.secretVoteCurtainOpen) {
    ctx.fillStyle = avColor;
    setFont(ctx, displayFont(42, '900'));
    ctx.fillText(voter.name.toUpperCase(), cx, 300);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(20, '700'));
    ctx.fillText('Passe o controle para esta pessoa.', cx, 372);
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(18, '700'));
    const holdPct = Math.min(1, (ui.confirmHoldSeconds || 0) / 0.5);
    ctx.fillText(
      holdPct > 0 ? `Segurando (A)... ${Math.round(holdPct * 100)}%` : 'Segure (A) para abrir seu voto secreto',
      cx,
      430,
    );
    drawControlBar(ctx, [{ button: 'Segurar A', label: 'Abrir voto secreto' }]);
    return;
  }

  ctx.fillStyle = avColor;
  setFont(ctx, displayFont(42, '900'));
  ctx.fillText(voter.name.toUpperCase(), cx, 276);

  const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join(' • ');
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, font(18, '600'));
  ctx.fillText(`Equipe proposta: ${teamNames}`, cx, 322);

  const cards = [
    { side: 'left', approve: true, label: '✓ APROVAR', color: THEME.COLORS.approve, bg: '#14532D' },
    { side: 'right', approve: false, label: '✕ REJEITAR', color: THEME.COLORS.reject, bg: '#7F1D1D' },
  ];
  cards.forEach((c, idx) => {
    const cw = 320;
    const ch = 150;
    const cxCard = idx === 0 ? cx - cw - 30 : cx + 30;
    const cyCard = 368;
    const focused = ui.secretVoteChoice === c.approve;
    drawRoundedRect(ctx, cxCard, cyCard, cw, ch, 16, focused ? c.bg : '#121A2A', focused ? THEME.COLORS.focus : c.color, focused ? 4 : 2);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(28, '900'));
    ctx.fillText(c.label, cxCard + cw / 2, cyCard + ch / 2);
    hitBoxes.push({ x: cxCard, y: cyCard, w: cw, h: ch, onTap: () => ui.onSecretVoteTap(c.approve) });
  });

  ctx.fillStyle = THEME.COLORS.focus;
  setFont(ctx, font(16, '700'));
  ctx.fillText(
    ui.secretVoteChoice === null ? 'Use ← ou → para escolher e depois (A) para confirmar' : 'Pressione (A) novamente para confirmar seu voto secreto',
    cx,
    556,
  );

  drawControlBar(ctx, [
    { button: '←/→', label: 'Escolher Voto' },
    { button: 'A', label: 'Confirmar' },
  ]);
}
