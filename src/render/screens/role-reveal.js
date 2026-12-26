import { THEME, font, displayFont, setFont } from '../theme.js';
import { drawRoundedRect, drawControlBar, drawHoldRing } from '../ui-components.js';
import { FACTIONS, ROLE_META } from '../../core/rules.js';
import { easeOutBack } from '../animator.js';

export function renderRoleRevealScreen(ctx, gameState, player, knowledge, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;

  // Guided Classic Table Ritual ("Olhos Fechados / Polegares")
  if (gameState.nightNarration && gameState.nightNarration.active) {
    const nar = gameState.nightNarration;
    const step = nar.steps[nar.stepIndex] || nar.steps[0];
    if (!step) return;

    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#070B14', step.accent, 3);

    // Step indicator pill
    drawRoundedRect(ctx, cx - 180, safe.top + 28, 360, 36, 18, '#111827', step.accent, 2);
    ctx.fillStyle = step.accent;
    setFont(ctx, displayFont(15, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(`${step.badge}  (${nar.stepIndex + 1}/${nar.steps.length})`, cx, safe.top + 47);

    // Emblem
    sprites.draw(ctx, step.spriteKey, cx - 68, safe.top + 88, 136);

    // Giant readable narration headline
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(34, '900'));
    ctx.fillText(step.title, cx, safe.top + 266);

    // Script box for mediator / host to read aloud
    drawRoundedRect(ctx, safe.left + 90, safe.top + 306, safe.width - 180, 120, 16, '#121A2A', '#243247', 2);
    ctx.fillStyle = '#E2E8F0';
    setFont(ctx, font(21, '600'));
    drawCenteredWrapped(ctx, step.script, cx, safe.top + 350, safe.width - 230, 30);

    // Progress dots
    const dotSpan = nar.steps.length * 26;
    const dotStartX = cx - dotSpan / 2 + 13;
    for (let i = 0; i < nar.steps.length; i++) {
      ctx.beginPath();
      ctx.arc(dotStartX + i * 26, safe.top + 462, i === nar.stepIndex ? 8 : 5, 0, Math.PI * 2);
      ctx.fillStyle = i < nar.stepIndex ? THEME.COLORS.approve : i === nar.stepIndex ? step.accent : '#334155';
      ctx.fill();
    }

    // Advance CTA (highlighted + safe button)
    const isLast = nar.stepIndex >= nar.steps.length - 1;
    const btnW = 460;
    const btnX = cx - btnW / 2;
    const btnY = safe.top + 494;
    drawRoundedRect(ctx, btnX, btnY, btnW, 54, 14, isLast ? THEME.COLORS.approve : THEME.COLORS.focus, '#F8FAFC', 2);
    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(19, '900'));
    ctx.fillText(isLast ? '(+) INICIAR MISSÃO 1!' : '(+) PRÓXIMO PASSO DO RITUAL', cx, btnY + 28);
    hitBoxes.push({ x: btnX, y: btnY, w: btnW, h: 54, onTap: () => ui.onAdvanceNightTap() });

    drawControlBar(ctx, [
      { button: '+', label: isLast ? 'Começar Missão 1' : 'Próximo Passo (Seguro)' },
      { button: 'A', label: 'Avançar' },
      { button: '-', label: 'Regras / Config' },
    ]);
    return;
  }

  if (!player) return;

  const avColor = THEME.AVATAR_COLORS[player.id % THEME.AVATAR_COLORS.length];
  const progressText = `AGENTE ${gameState.revealCursor + 1} DE ${gameState.revealQueue.length}`;

  if (!gameState.revealCardOpen) {
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#05070C', '#1F2937', 2);

    drawRoundedRect(ctx, cx - 120, safe.top + 28, 240, 34, 10, '#111827', '#334155', 1.5);
    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, displayFont(14, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(progressText, cx, safe.top + 46);

    ctx.beginPath();
    ctx.arc(cx, 168, 44, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(40, '900'));
    ctx.fillText(player.name.charAt(0).toUpperCase(), cx, 170);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, displayFont(20, '700'));
    const promptLine = gameState.config.mediatorMode
      ? 'MEDIADOR: ENTREGUE O CONTROLE APENAS PARA'
      : 'PASSE O CONTROLE PARA';
    ctx.fillText(promptLine, cx, 244);

    ctx.fillStyle = avColor;
    setFont(ctx, displayFont(56, '900'));
    ctx.fillText(player.name.toUpperCase(), cx, 304);

    drawRoundedRect(ctx, cx - 350, 346, 700, 48, 12, '#1F1215', '#EF4444', 1.5);
    ctx.fillStyle = '#FECACA';
    setFont(ctx, font(18, '700'));
    ctx.fillText('[!] TODOS OS OUTROS JOGADORES: FECHEM OS OLHOS / DESVIEM O OLHAR', cx, 371);

    const holdRatio = Math.min(1, ui.confirmHoldSeconds / 0.8);
    drawHoldRing(ctx, cx, 476, 50, holdRatio, 'Segure (A) por 0,8s para revelar seu papel', THEME.COLORS.focus);

    drawControlBar(ctx, [
      { button: 'A', label: 'Segure (0,8s) para Revelar' },
      { button: '-', label: 'Regras / Config' },
    ]);
    return;
  }

  const flipT = Math.min(1, ui.cardFlipTimer / 0.35);
  const scaleX = Math.max(0.05, easeOutBack(flipT));
  const meta = ROLE_META[player.role];
  const isSpy = player.faction === FACTIONS.SPY;
  const bgFill = isSpy ? THEME.COLORS.spyDeep : THEME.COLORS.resistanceDeep;
  const accent = meta.color;

  ctx.save();
  ctx.translate(cx, 322);
  ctx.scale(scaleX, 1);
  ctx.translate(-cx, -322);

  drawRoundedRect(ctx, safe.left + 76, safe.top + 8, safe.width - 152, 562, 22, bgFill, accent, 4);

  drawRoundedRect(ctx, cx - 170, safe.top + 32, 340, 36, 18, '#05070C', accent, 2);
  ctx.fillStyle = accent;
  setFont(ctx, displayFont(16, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(isSpy ? 'FACÇÃO: ESPIÕES (VERMELHO)' : 'FACÇÃO: A RESISTÊNCIA (AZUL)', cx, safe.top + 51);

  sprites.draw(ctx, meta.spriteKey, cx - 64, safe.top + 84, 128);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(42, '900'));
  ctx.fillText(meta.name.toUpperCase(), cx, safe.top + 244);

  ctx.fillStyle = '#E2E8F0';
  setFont(ctx, font(18, '600'));
  ctx.fillText(meta.summary, cx, safe.top + 284);

  const kX = safe.left + 120;
  const kY = safe.top + 318;
  const kW = safe.width - 240;
  const kH = 178;
  drawRoundedRect(ctx, kX, kY, kW, kH, 14, 'rgba(5, 7, 12, 0.78)', accent, 2);

  ctx.fillStyle = THEME.COLORS.focus;
  setFont(ctx, displayFont(15, '900'));
  ctx.fillText(knowledge.headline, cx, kY + 28);

  if (knowledge.knownPlayers.length > 0) {
    const chipW = Math.min(240, Math.floor((kW - 60) / knowledge.knownPlayers.length) - 12);
    const totalW = knowledge.knownPlayers.length * chipW + (knowledge.knownPlayers.length - 1) * 14;
    let startChipX = cx - totalW / 2;
    for (const kp of knowledge.knownPlayers) {
      drawRoundedRect(ctx, startChipX, kY + 52, chipW, 64, 10, '#111827', kp.color, 2);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, displayFont(22, '800'));
      ctx.fillText(kp.name, startChipX + chipW / 2, kY + 75);
      ctx.fillStyle = kp.color;
      setFont(ctx, font(11, '800'));
      ctx.fillText(kp.label, startChipX + chipW / 2, kY + 100);
      startChipX += chipW + 14;
    }
  } else {
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(20, '700'));
    ctx.fillText('Nenhum outro agente revelado para você.', cx, kY + 86);
  }

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(15, '600'));
  ctx.fillText(knowledge.note, cx, kY + 148);

  const btnW = 420;
  const btnX = cx - btnW / 2;
  const btnY = safe.top + 510;
  drawRoundedRect(ctx, btnX, btnY, btnW, 48, 12, THEME.COLORS.focus, '#FEF08A', 2);
  ctx.fillStyle = '#05070C';
  setFont(ctx, displayFont(18, '900'));
  ctx.fillText('(A) ENTENDI — OCULTAR E PASSAR CONTROLE', cx, btnY + 25);
  hitBoxes.push({ x: btnX, y: btnY, w: btnW, h: 48, onTap: () => ui.onConfirmRevealTap() });

  ctx.restore();

  drawControlBar(ctx, [
    { button: 'A', label: 'Ocultar Identidade (Trava Única)' },
  ]);
}

function drawCenteredWrapped(ctx, text, cx, y, maxWidth, lineHeight) {
  const words = text.split(' ');
  let line = '';
  let cy = y;
  for (const w of words) {
    const test = line ? `${line} ${w}` : w;
    if (((ctx.measureText(test) || {}).width || test.length * 10) > maxWidth && line) {
      ctx.fillText(line, cx, cy);
      line = w;
      cy += lineHeight;
    } else {
      line = test;
    }
  }
  if (line) ctx.fillText(line, cx, cy);
}
