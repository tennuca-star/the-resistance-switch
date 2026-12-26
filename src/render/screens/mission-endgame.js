import { THEME, font, setFont } from '../theme.js';
import {
  computePlayerGridLayout,
  drawHudHeader,
  drawPlayerCard,
  drawControlBar,
  drawHoldRing,
  drawRoundedRect,
  drawFocusGlowRect,
} from '../ui-components.js';
import { FACTIONS, ROLES, ROLE_META } from '../../core/rules.js';
import { MISSION_CARDS } from '../../core/game-engine.js';

export function renderMissionExecutionScreen(ctx, gameState, agent, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  if (!agent) return;
  const avColor = THEME.AVATAR_COLORS[agent.id % THEME.AVATAR_COLORS.length];
  const turn = gameState.missionTurn;

  if (agent.isBot) {
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#070B14', '#818CF8', 2.5);
    ctx.fillStyle = '#818CF8';
    setFont(ctx, font(20, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`MISSÃO ${gameState.missionIndex + 1}  •  AGENTE ${gameState.missionCursor + 1} DE ${gameState.missionQueue.length}`, cx, 260);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(40, '900'));
    ctx.fillText(`[CPU] ${agent.name.toUpperCase()} EXECUTANDO MISSÃO...`, cx, 330);
    drawControlBar(ctx, [{ button: 'CPU', label: 'Enviando decisão secreta...' }]);
    return;
  }

  if (!turn.terminalOpen) {
    // Anti-Leak Curtain before Mission Decision (requires Hold A — no instant tap bypass)
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#05070C', THEME.COLORS.resistance, 2);

    drawRoundedRect(ctx, cx - 220, safe.top + 28, 440, 36, 10, '#092B47', THEME.COLORS.resistance, 1.5);
    ctx.fillStyle = THEME.COLORS.commander;
    setFont(ctx, font(15, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`MISSÃO ${gameState.missionIndex + 1}  •  AGENTE ${gameState.missionCursor + 1} DE ${gameState.missionQueue.length}`, cx, safe.top + 47);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(20, '700'));
    ctx.fillText(
      gameState.config.mediatorMode ? 'MEDIADOR: PASSE O CONTROLE APENAS PARA' : 'PASSE O CONTROLE PARA O AGENTE ESCALADO',
      cx,
      166,
    );

    ctx.fillStyle = avColor;
    setFont(ctx, font(56, '900'));
    ctx.fillText(agent.name.toUpperCase(), cx, 232);

    drawRoundedRect(ctx, cx - 340, 286, 680, 48, 12, '#1F1215', '#EF4444', 1.5);
    ctx.fillStyle = '#FECACA';
    setFont(ctx, font(18, '700'));
    ctx.fillText('[!] DEMAIS JOGADORES: DESVIEM O OLHAR ENQUANTO O AGENTE VOTA', cx, 311);

    const ratio = Math.min(1, ui.confirmHoldSeconds / 0.5);
    drawHoldRing(ctx, cx, 434, 52, ratio, 'Segure (A) por 0,5s para abrir o terminal da missão', THEME.COLORS.focus);

    drawControlBar(ctx, [{ button: 'A', label: 'Segure (0,5s) para Abrir Terminal' }]);
    return;
  }

  // Private Anti-Leak Decision Terminal (randomized left/right sides, neutral center cursor!)
  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#070B14', '#334155', 2);

  ctx.fillStyle = avColor;
  setFont(ctx, font(28, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(`TERMINAL CONFIDENCIAL — ${agent.name.toUpperCase()}`, cx, safe.top + 42);

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(16, '600'));
  ctx.fillText('Use ← ou → para destacar sua carta e aperte (A) duas vezes para confirmar (lados sorteados anti-cola)', cx, safe.top + 78);

  const order = turn.cardOrder;
  const cw = 360;
  const ch = 310;
  const cardY = 166;

  order.forEach((cardType, idx) => {
    const isSuccess = cardType === MISSION_CARDS.SUCCESS;
    const cardX = idx === 0 ? cx - cw - 42 : cx + 42;
    const isSelected = turn.selectedCard === cardType;
    const isConfirming = isSelected && turn.awaitingConfirm;

    if (isSelected) {
      drawFocusGlowRect(ctx, cardX, cardY, cw, ch, 20, 16);
    }
    drawRoundedRect(
      ctx,
      cardX,
      cardY,
      cw,
      ch,
      20,
      isSuccess ? THEME.COLORS.resistanceDeep : THEME.COLORS.spyDeep,
      isSelected ? THEME.COLORS.focus : isSuccess ? THEME.COLORS.resistance : THEME.COLORS.spy,
      isSelected ? 5 : 2.5,
    );

    sprites.draw(ctx, isSuccess ? 'card_success' : 'card_sabotage', cardX + cw / 2 - 64, cardY + 34, 128);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(34, '900'));
    ctx.fillText(isSuccess ? 'SUCESSO' : 'SABOTAGEM', cardX + cw / 2, cardY + 206);

    ctx.fillStyle = isConfirming ? THEME.COLORS.focus : THEME.COLORS.textSecondary;
    setFont(ctx, font(16, '700'));
    ctx.fillText(
      isConfirming
        ? 'APERTE (A) NOVAMENTE PARA ENVIAR!'
        : isSelected
          ? 'SELECIONADA — APERTE (A)'
          : idx === 0
            ? '◄ APERTE ESQUERDA'
            : 'APERTE DIREITA ►',
      cardX + cw / 2,
      cardY + 258,
    );

    hitBoxes.push({ x: cardX, y: cardY, w: cw, h: ch, onTap: () => ui.onMissionCardTap(cardType) });
  });

  // Neutral center indicator or discreet Resistance warning
  if (turn.warning) {
    drawRoundedRect(ctx, cx - 360, 512, 720, 48, 12, '#092B47', THEME.COLORS.commander, 2);
    ctx.fillStyle = '#E0F2FE';
    setFont(ctx, font(16, '800'));
    ctx.fillText(`[!] ${turn.warning}`, cx, 537);
  } else if (!turn.selectedCard) {
    drawRoundedRect(ctx, cx - 220, 512, 440, 44, 12, '#111827', THEME.COLORS.focus, 2);
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(16, '800'));
    ctx.fillText('◄  ESCOLHA UM LADO PARA DESTACAR  ►', cx, 535);
  }

  drawControlBar(ctx, [
    { button: '←/→', label: 'Escolher Carta' },
    { button: 'A', label: turn.awaitingConfirm ? 'Confirmar Envio' : 'Selecionar' },
  ]);
}

export function renderMissionRevealScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  const rev = gameState.missionReveal;
  const allRevealed = rev.revealedCount >= rev.cards.length;

  drawHudHeader(ctx, gameState, animator, { enabled: false }, sprites);
  drawRoundedRect(ctx, safe.left, 166, safe.width, 446, 18, '#0B101B', THEME.COLORS.cardBorder, 2);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, font(28, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(`RESULTADO DA MISSÃO ${gameState.missionIndex + 1} (CARTAS EMBARALHADAS)`, cx, 208);

  const count = rev.cards.length;
  const cardW = Math.min(186, Math.floor((safe.width - 120 - (count - 1) * 20) / count));
  const cardH = 236;
  const totalW = count * cardW + (count - 1) * 20;
  const startX = cx - totalW / 2;
  const cardY = 254;

  rev.cards.forEach((cardType, idx) => {
    const x = startX + idx * (cardW + 20);
    const revealed = idx < rev.revealedCount;
    const isSuccess = cardType === MISSION_CARDS.SUCCESS;

    if (!revealed) {
      drawRoundedRect(ctx, x, cardY, cardW, cardH, 16, '#1E293B', '#475569', 2);
      ctx.fillStyle = '#64748B';
      setFont(ctx, font(48, '900'));
      ctx.fillText('?', x + cardW / 2, cardY + cardH / 2);
    } else {
      drawRoundedRect(
        ctx,
        x,
        cardY,
        cardW,
        cardH,
        16,
        isSuccess ? THEME.COLORS.resistanceDeep : THEME.COLORS.spyDeep,
        isSuccess ? THEME.COLORS.resistance : THEME.COLORS.spy,
        3,
      );
      sprites.draw(ctx, isSuccess ? 'card_success' : 'card_sabotage', x + cardW / 2 - 48, cardY + 34, 96);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, font(20, '900'));
      ctx.fillText(isSuccess ? 'SUCESSO' : 'SABOTAGEM', x + cardW / 2, cardY + 178);
    }
  });

  if (allRevealed) {
    const winRes = rev.outcome === FACTIONS.RESISTANCE;
    const bannerColor = winRes ? THEME.COLORS.resistance : THEME.COLORS.spy;
    drawRoundedRect(ctx, cx - 350, 520, 700, 66, 14, winRes ? '#092B47' : '#3E0B14', bannerColor, 3);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(24, '900'));
    const title = winRes
      ? `✓ MISSÃO CUMPRIDA! (${rev.sabotageCount} sabotagem${rev.sabotageCount === 1 ? '' : 's'} / precisa ${rev.failsRequired})`
      : `✕ MISSÃO SABOTADA! (${rev.sabotageCount} sabotagem${rev.sabotageCount === 1 ? '' : 's'})`;
    ctx.fillText(title, cx, 554);
    hitBoxes.push({ x: cx - 350, y: 520, w: 700, h: 66, onTap: () => ui.onFinishMissionRevealTap() });
  } else {
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(18, '700'));
    ctx.fillText('Virando cartas...', cx, 550);
  }

  drawControlBar(ctx, [
    { button: 'A', label: allRevealed ? 'Continuar' : 'Revelar Próxima Carta' },
  ]);
}

export function renderAssassinationScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const cx = THEME.WIDTH / 2;
  const assassin = gameState.players.find((p) => p.role === ROLES.ASSASSIN);
  drawHudHeader(ctx, gameState, animator, { enabled: false }, sprites);

  const rects = computePlayerGridLayout(gameState.players.length);
  gameState.players.forEach((player, idx) => {
    const isResistance = player.faction === FACTIONS.RESISTANCE;
    const focused = isResistance && ui.boardFocus === idx;
    drawPlayerCard(ctx, rects[idx], player, {
      focused,
      revealRole: !isResistance,
      targetable: isResistance,
      crosshair: isResistance,
    }, sprites, animator);

    if (isResistance && (!assassin || !assassin.isBot)) {
      hitBoxes.push({ x: rects[idx].x, y: rects[idx].y, w: rects[idx].w, h: rects[idx].h, onTap: () => ui.onAssassinationTap(idx) });
    }
  });

  const bannerW = 880;
  drawRoundedRect(ctx, cx - bannerW / 2, 154, bannerW, 28, 9, '#450A0A', THEME.COLORS.assassin, 2.5);
  ctx.fillStyle = '#FFE4E6';
  setFont(ctx, font(14, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const msg = assassin && assassin.isBot
    ? `[CPU] ASSASSINO ${assassin.name.toUpperCase()} ESTÁ ESCOLHENDO O ALVO...`
    : ui.assassinConfirmTarget !== null
      ? `[ALVO] CONFIRMAR TIRO EM ${gameState.players[ui.assassinConfirmTarget].name.toUpperCase()}? PRESSIONE (A) NOVAMENTE!`
      : `[ASSASSINATO] ${assassin ? assassin.name.toUpperCase() : 'ASSASSINO'}: ESCOLHA QUEM É O COMANDANTE!`;
  ctx.fillText(msg, cx, 169);

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mirar na Resistência' },
    { button: 'A', label: ui.assassinConfirmTarget !== null ? 'Confirmar Tiro' : 'Selecionar Alvo' },
    { button: 'Y', label: 'Histórico' },
  ]);
}

export function renderGameOverScreen(ctx, gameState, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  const resWon = gameState.winner === FACTIONS.RESISTANCE;
  const accent = resWon ? THEME.COLORS.resistance : THEME.COLORS.spy;

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 134, 18, resWon ? THEME.COLORS.resistanceDeep : THEME.COLORS.spyDeep, accent, 3);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, font(42, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(resWon ? '★ VITÓRIA DA RESISTÊNCIA! ★' : '✕ VITÓRIA DOS ESPIÕES! ✕', cx, safe.top + 48);

  const reasons = {
    THREE_SUCCESSFUL_MISSIONS: '3 Missões concluídas com sucesso!',
    THREE_SABOTAGED_MISSIONS: 'Os Espiões sabotaram 3 Missões!',
    FIVE_REJECTIONS: '5 equipes rejeitadas seguidas — os Espiões tomaram o controle!',
    COMMANDER_ASSASSINATED: `O Assassino eliminou o Comandante (${gameState.assassination.targetId !== null ? gameState.players[gameState.assassination.targetId].name : ''})!`,
    ASSASSINATION_MISSED: `O Assassino errou o tiro (${gameState.assassination.targetId !== null ? gameState.players[gameState.assassination.targetId].name : ''} não era o Comandante)!`,
  };
  ctx.fillStyle = '#E2E8F0';
  setFont(ctx, font(18, '700'));
  ctx.fillText(reasons[gameState.winReason] || '', cx, safe.top + 96);

  // Reveal all players' real roles in the grid
  const rects = computePlayerGridLayout(gameState.players.length);
  gameState.players.forEach((player, idx) => {
    drawPlayerCard(ctx, rects[idx], player, {
      revealRole: true,
      focused: false,
      isLeader: false,
    }, sprites, animator);
  });

  // Action bar + clickable shortcuts
  drawControlBar(ctx, [
    { button: 'A', label: 'Jogar Novamente (Mesmos Jogadores)' },
    { button: 'B', label: 'Voltar à Configuração' },
    { button: 'Y', label: 'Ver Histórico Completo' },
  ]);
  hitBoxes.push({ x: safe.left, y: 626, w: 430, h: 54, onTap: () => ui.onRematchTap() });
  hitBoxes.push({ x: safe.left + 440, y: 626, w: 330, h: 54, onTap: () => ui.onBackToSetupTap() });
}
