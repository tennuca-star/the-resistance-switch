import { THEME, font } from '../theme.js';
import { drawRoundedRect, drawControlBar, drawHoldRing } from '../ui-components.js';
import { FACTIONS, ROLE_META } from '../../core/rules.js';
import { easeOutBack } from '../animator.js';

export function renderRoleRevealScreen(ctx, gameState, player, knowledge, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;
  if (!player) return;

  const avColor = THEME.AVATAR_COLORS[player.id % THEME.AVATAR_COLORS.length];
  const progressText = `AGENTE ${gameState.revealCursor + 1} DE ${gameState.revealQueue.length}`;

  if (!gameState.revealCardOpen) {
    // OLED Black Curtain — Anti-Leak Private Screen
    drawRoundedRect(ctx, safe.left, safe.top, safe.width, 574, 20, '#05070C', '#1F2937', 2);

    drawRoundedRect(ctx, cx - 120, safe.top + 28, 240, 34, 10, '#111827', '#334155', 1.5);
    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(14, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(progressText, cx, safe.top + 46);

    // Avatar badge
    ctx.beginPath();
    ctx.arc(cx, 168, 44, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    ctx.font = font(40, '900');
    ctx.fillText(player.name.charAt(0).toUpperCase(), cx, 170);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(20, '700');
    const promptLine = gameState.config.mediatorMode
      ? 'MEDIADOR: ENTREGUE O CONTROLE APENAS PARA'
      : 'PASSE O CONTROLE PARA';
    ctx.fillText(promptLine, cx, 244);

    ctx.fillStyle = avColor;
    ctx.font = font(56, '900');
    ctx.fillText(player.name.toUpperCase(), cx, 304);

    drawRoundedRect(ctx, cx - 340, 346, 680, 48, 12, '#1F1215', '#EF4444', 1.5);
    ctx.fillStyle = '#FECACA';
    ctx.font = font(18, '700');
    ctx.fillText('🙈  TODOS OS OUTROS JOGADORES: FECHEM OS OLHOS / DESVIEM O OLHAR', cx, 371);

    const holdRatio = Math.min(1, ui.confirmHoldSeconds / 0.8);
    drawHoldRing(ctx, cx, 476, 50, holdRatio, 'Segure (A) por 0,8s para revelar seu papel', THEME.COLORS.focus);

    // Allow touch/mouse tap on ring as fallback on PC preview
    hitBoxes.push({ x: cx - 70, y: 416, w: 140, h: 120, onTap: () => ui.onQuickRevealTap() });

    drawControlBar(ctx, [
      { button: 'A', label: 'Segure (0,8s) para Revelar' },
      { button: '-', label: 'Regras / Áudio' },
    ]);
    return;
  }

  // Revealed Role Card with 2.5D flip animation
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

  // Header faction pill
  drawRoundedRect(ctx, cx - 170, safe.top + 32, 340, 36, 18, '#05070C', accent, 2);
  ctx.fillStyle = accent;
  ctx.font = font(16, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText(isSpy ? 'FACÇÃO: ESPIÕES (VERMELHO)' : 'FACÇÃO: A RESISTÊNCIA (AZUL)', cx, safe.top + 51);

  // Role Emblem
  sprites.draw(ctx, meta.spriteKey, cx - 64, safe.top + 84, 128);

  // Role Name & Summary
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(42, '900');
  ctx.fillText(meta.name.toUpperCase(), cx, safe.top + 244);

  ctx.fillStyle = '#E2E8F0';
  ctx.font = font(18, '600');
  ctx.fillText(meta.summary, cx, safe.top + 284);

  // Confidential Knowledge Panel
  const kX = safe.left + 120;
  const kY = safe.top + 318;
  const kW = safe.width - 240;
  const kH = 178;
  drawRoundedRect(ctx, kX, kY, kW, kH, 14, 'rgba(5, 7, 12, 0.78)', accent, 2);

  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = font(15, '900');
  ctx.fillText(knowledge.headline, cx, kY + 28);

  if (knowledge.knownPlayers.length > 0) {
    const chipW = Math.min(240, Math.floor((kW - 60) / knowledge.knownPlayers.length) - 12);
    const totalW = knowledge.knownPlayers.length * chipW + (knowledge.knownPlayers.length - 1) * 14;
    let startChipX = cx - totalW / 2;
    for (const kp of knowledge.knownPlayers) {
      drawRoundedRect(ctx, startChipX, kY + 52, chipW, 64, 10, '#111827', kp.color, 2);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = font(22, '800');
      ctx.fillText(kp.name, startChipX + chipW / 2, kY + 75);
      ctx.fillStyle = kp.color;
      ctx.font = font(11, '800');
      ctx.fillText(kp.label, startChipX + chipW / 2, kY + 100);
      startChipX += chipW + 14;
    }
  } else {
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(20, '700');
    ctx.fillText('Nenhum outro agente revelado para você.', cx, kY + 86);
  }

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(15, '600');
  ctx.fillText(knowledge.note, cx, kY + 148);

  // Confirm button
  const btnW = 420;
  const btnX = cx - btnW / 2;
  const btnY = safe.top + 510;
  drawRoundedRect(ctx, btnX, btnY, btnW, 48, 12, THEME.COLORS.focus, '#FEF08A', 2);
  ctx.fillStyle = '#05070C';
  ctx.font = font(18, '900');
  ctx.fillText('(A) ENTENDI — OCULTAR E PASSAR CONTROLE', cx, btnY + 25);
  hitBoxes.push({ x: btnX, y: btnY, w: btnW, h: 48, onTap: () => ui.onConfirmRevealTap() });

  ctx.restore();

  drawControlBar(ctx, [
    { button: 'A', label: 'Ocultar Identidade (Trava Única)' },
  ]);
}
