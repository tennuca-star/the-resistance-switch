import { THEME, font } from '../theme.js';
import {
  computePlayerGridLayout,
  drawHudHeader,
  drawPlayerCard,
  drawControlBar,
  drawRoundedRect,
} from '../ui-components.js';
import { VOTE_MODES } from '../../core/game-engine.js';

export function renderTeamProposalScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cfg = gameState.getCurrentMissionConfig
    ? gameState.getCurrentMissionConfig()
    : { teamSize: gameState.proposedTeam.length };
  const leader = gameState.players[gameState.leaderIndex];

  drawHudHeader(ctx, gameState, animator, ui.timer, sprites);

  // Phase banner strip above grid? Put sleek banner cleanly inside header gap or overlay notice
  const chosen = gameState.proposedTeam.length;
  const ready = chosen === ui.requiredTeamSize;

  // Compact banner inside the top of the player grid area? Keep cards in y:178..606 and place status pill in bottom bar + top-center overlay
  const rects = computePlayerGridLayout(gameState.players.length);
  gameState.players.forEach((player, idx) => {
    const r = rects[idx];
    const selected = gameState.proposedTeam.includes(player.id);
    const focused = !leader.isBot && ui.boardFocus === idx;
    drawPlayerCard(ctx, r, player, {
      focused,
      isLeader: idx === gameState.leaderIndex,
      selected,
    }, sprites, animator);

    if (!leader.isBot) {
      hitBoxes.push({ x: r.x, y: r.y, w: r.w, h: r.h, onTap: () => ui.onBoardCardTap(idx) });
    }
  });

  // Floating status ribbon cleanly placed between HUD header (y<=148) and cards (y>=190)
  const bannerW = 780;
  const bannerX = (THEME.WIDTH - bannerW) / 2;
  const bannerY = 154;
  const bannerColor = leader.isBot
    ? '#312E81'
    : ready
      ? '#14532D'
      : '#0F172A';
  const bannerBorder = leader.isBot
    ? '#818CF8'
    : ready
      ? THEME.COLORS.approve
      : THEME.COLORS.focus;

  drawRoundedRect(ctx, bannerX, bannerY, bannerW, 28, 9, bannerColor, bannerBorder, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(14, '800');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const msg = leader.isBot
    ? `[CPU] LÍDER ${leader.name.toUpperCase()} ESTÁ ESCALANDO A EQUIPE...`
    : ready
      ? `✓ EQUIPE COMPLETA (${chosen}/${ui.requiredTeamSize}) — PRESSIONE (+) PARA VOTAR!`
      : `★ LÍDER ${leader.name.toUpperCase()}: ESCALE ${ui.requiredTeamSize} AGENTES PARA A MISSÃO ${gameState.missionIndex + 1} (${chosen}/${ui.requiredTeamSize})`;
  ctx.fillText(msg, THEME.WIDTH / 2, bannerY + 15);

  if (ready && !leader.isBot) {
    hitBoxes.push({ x: bannerX, y: bannerY, w: bannerW, h: 28, onTap: () => ui.onConfirmTeamTap() });
  }

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mover' },
    { button: 'A', label: 'Escalar / Remover' },
    ...(ready && !leader.isBot ? [{ button: '+', label: 'Confirmar Equipe' }] : []),
    ...(ui.timer.enabled ? [{ button: 'X', label: ui.timer.paused ? 'Retomar Timer' : 'Pausar Timer' }] : []),
    { button: 'Y', label: 'Histórico' },
    { button: '-', label: 'Regras' },
  ]);
}

export function renderTeamVoteScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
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
      }, sprites, animator);
    });

    const bw = 720;
    const bh = 156;
    const bx = cx - bw / 2;
    const by = 310;
    const accent = res.approved ? THEME.COLORS.approve : THEME.COLORS.reject;
    drawRoundedRect(ctx, bx, by, bw, bh, 18, 'rgba(5,7,12,0.95)', accent, 4);

    ctx.fillStyle = accent;
    ctx.font = font(40, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(res.approved ? '✓ EQUIPE APROVADA!' : '✕ EQUIPE REJEITADA!', cx, by + 50);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(20, '700');
    const detail = res.approved
      ? `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar — Hora da Missão!`
      : `Votos: ${res.approvals} Aprovar × ${res.rejections} Rejeitar (Empate rejeita) — Rejeições: ${gameState.consecutiveRejections}/5`;
    ctx.fillText(detail, cx, by + 96);

    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(16, '800');
    ctx.fillText('Pressione (A) ou (+) para continuar', cx, by + 132);
    hitBoxes.push({ x: bx, y: by, w: bw, h: bh, onTap: () => ui.onFinishVoteBannerTap() });

    drawControlBar(ctx, [
      { button: 'A', label: 'Continuar' },
      { button: 'Y', label: 'Histórico' },
    ]);
    return;
  }

  // Mode A: Room Quick Vote Countdown (3... 2... 1... VOTEM!)
  if (gameState.config.voteMode === VOTE_MODES.ROOM_QUICK && ui.voteCountdown > 0) {
    drawRoundedRect(ctx, safe.left + 120, 198, safe.width - 240, 386, 22, '#0B101B', THEME.COLORS.focus, 3);
    const num = Math.ceil(ui.voteCountdown);
    const pulse = 1 + (ui.voteCountdown - Math.floor(ui.voteCountdown)) * 0.25;

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(24, '700');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join('  •  ');
    ctx.fillText(`EQUIPE PROPOSTA: ${teamNames}`, cx, 248);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(24, '800');
    ctx.fillText('PREPAREM O JOINHA: PARA CIMA (APROVAR) OU PARA BAIXO (REJEITAR)!', cx, 300);

    ctx.save();
    ctx.translate(cx, 424);
    ctx.scale(pulse, pulse);
    ctx.fillStyle = num <= 1 ? THEME.COLORS.approve : THEME.COLORS.focus;
    ctx.font = font(128, '900');
    ctx.fillText(String(num), 0, 0);
    ctx.restore();

    ctx.fillStyle = THEME.COLORS.textMuted;
    ctx.font = font(16, '600');
    ctx.fillText('Pressione (A) para pular a contagem', cx, 540);
    hitBoxes.push({ x: safe.left + 120, y: 198, w: safe.width - 240, h: 386, onTap: () => ui.onSkipCountdownTap() });

    drawControlBar(ctx, [{ button: 'A', label: 'Pular Contagem' }]);
    return;
  }

  // Mode A: Quick Tally Grid
  if (gameState.config.voteMode === VOTE_MODES.ROOM_QUICK) {
    const rects = computePlayerGridLayout(gameState.players.length);
    let approvals = 0;
    let rejections = 0;
    gameState.players.forEach((player, idx) => {
      const vote = Boolean(gameState.quickVotes[player.id]);
      if (vote) approvals++; else rejections++;
      drawPlayerCard(ctx, rects[idx], player, {
        focused: ui.boardFocus === idx,
        isLeader: idx === gameState.leaderIndex,
        selected: gameState.proposedTeam.includes(player.id),
        voteState: vote,
      }, sprites, animator);
      if (!player.isBot) {
        hitBoxes.push({ x: rects[idx].x, y: rects[idx].y, w: rects[idx].w, h: rects[idx].h, onTap: () => ui.onVoteCardTap(idx) });
      }
    });

    const willPass = approvals > rejections;
    const bannerW = 920;
    const bannerX = cx - bannerW / 2;
    drawRoundedRect(ctx, bannerX, 154, bannerW, 28, 9, willPass ? '#14532D' : '#7F1D1D', willPass ? THEME.COLORS.approve : THEME.COLORS.reject, 2);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(14, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(
      `VOTOS: ✓ ${approvals} APROVAR × ✕ ${rejections} REJEITAR (${willPass ? 'APROVADA' : 'REJEITADA'})  •  MARQUE QUEM REJEITOU E APERTE (+)`,
      cx,
      169,
    );
    hitBoxes.push({ x: bannerX, y: 154, w: bannerW, h: 28, onTap: () => ui.onConfirmVotesTap() });

    drawControlBar(ctx, [
      { button: 'D-Pad', label: 'Mover' },
      { button: 'A', label: 'Alternar Aprovar / Rejeitar' },
      { button: '+', label: 'Confirmar Votos' },
      { button: 'Y', label: 'Histórico' },
    ]);
    return;
  }

  // Mode B: Secret Pass-and-Play Vote
  const voter = ui.currentSecretVoter;
  if (!voter) return;
  const avColor = THEME.AVATAR_COLORS[voter.id % THEME.AVATAR_COLORS.length];

  if (voter.isBot) {
    drawRoundedRect(ctx, safe.left + 120, 210, safe.width - 240, 340, 20, '#0B101B', '#818CF8', 2.5);
    ctx.fillStyle = '#818CF8';
    ctx.font = font(20, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('VOTO SECRETO — AGENTE CPU', cx, 320);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(38, '900');
    ctx.fillText(`[CPU] ${voter.name.toUpperCase()} ESTÁ VOTANDO...`, cx, 384);
    drawControlBar(ctx, [{ button: 'CPU', label: 'Registrando voto secreto...' }]);
    return;
  }

  drawRoundedRect(ctx, safe.left + 80, 186, safe.width - 160, 412, 20, '#05070C', THEME.COLORS.cardBorder, 2);
  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(18, '700');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VOTO SECRETO NO CONTROLE — DEMAIS JOGADORES DESVIEM O OLHAR', cx, 224);

  ctx.fillStyle = avColor;
  ctx.font = font(42, '900');
  ctx.fillText(voter.name.toUpperCase(), cx, 276);

  const teamNames = gameState.proposedTeam.map((id) => gameState.players[id].name).join(' • ');
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(18, '600');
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
    drawRoundedRect(ctx, cxCard, cyCard, cw, ch, 16, focused ? c.bg : '#111827', focused ? THEME.COLORS.focus : c.color, focused ? 4 : 2);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(28, '900');
    ctx.fillText(c.label, cxCard + cw / 2, cyCard + ch / 2);
    hitBoxes.push({ x: cxCard, y: cyCard, w: cw, h: ch, onTap: () => ui.onSecretVoteTap(c.approve) });
  });

  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = font(16, '700');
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
