import { THEME, font } from './theme.js';
import { FACTIONS, MISSION_TABLE, ROLE_META } from '../core/rules.js';

export const VIRTUAL_KB_ROWS = Object.freeze([
  ['A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'],
  ['K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T'],
  ['U', 'V', 'W', 'X', 'Y', 'Z', 'Ç', 'Á', 'É', 'Ã'],
  ['0', '1', '2', '3', '4', '5', '6', '7', '8', '9'],
  ['ESPAÇO', 'APAGAR', 'LIMPAR', 'OK'],
]);

export function drawRoundedRect(ctx, x, y, w, h, r = 12, fill = null, stroke = null, lineWidth = 2) {
  const radius = Math.min(r, w / 2, h / 2);
  ctx.beginPath();
  ctx.moveTo(x + radius, y);
  ctx.lineTo(x + w - radius, y);
  ctx.quadraticCurveTo(x + w, y, x + w, y + radius);
  ctx.lineTo(x + w, y + h - radius);
  ctx.quadraticCurveTo(x + w, y + h, x + w - radius, y + h);
  ctx.lineTo(x + radius, y + h);
  ctx.quadraticCurveTo(x, y + h, x, y + h - radius);
  ctx.lineTo(x, y + radius);
  ctx.quadraticCurveTo(x, y, x + radius, y);
  ctx.closePath();
  if (fill) {
    ctx.fillStyle = fill;
    ctx.fill();
  }
  if (stroke) {
    ctx.strokeStyle = stroke;
    ctx.lineWidth = lineWidth;
    ctx.stroke();
  }
}

export function drawBackground(ctx, animator, dockedPolish = false) {
  ctx.fillStyle = THEME.COLORS.bg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  // Subtle tactical grid
  ctx.save();
  ctx.strokeStyle = THEME.COLORS.bgGrid;
  ctx.lineWidth = 1;
  for (let x = 0; x <= THEME.WIDTH; x += 64) {
    ctx.beginPath();
    ctx.moveTo(x, 0);
    ctx.lineTo(x, THEME.HEIGHT);
    ctx.stroke();
  }
  for (let y = 0; y <= THEME.HEIGHT; y += 64) {
    ctx.beginPath();
    ctx.moveTo(0, y);
    ctx.lineTo(THEME.WIDTH, y);
    ctx.stroke();
  }

  // Subtle dual-faction top corner glows
  const gLeft = ctx.createRadialGradient(140, 80, 10, 140, 80, 320);
  gLeft.addColorStop(0, 'rgba(14, 165, 233, 0.14)');
  gLeft.addColorStop(1, 'rgba(14, 165, 233, 0)');
  ctx.fillStyle = gLeft;
  ctx.fillRect(0, 0, 500, 360);

  const gRight = ctx.createRadialGradient(1140, 80, 10, 1140, 80, 320);
  gRight.addColorStop(0, 'rgba(239, 68, 68, 0.14)');
  gRight.addColorStop(1, 'rgba(239, 68, 68, 0)');
  ctx.fillStyle = gRight;
  ctx.fillRect(780, 0, 500, 360);

  if (dockedPolish && animator && animator.ambientDots) {
    for (const dot of animator.ambientDots) {
      ctx.fillStyle = dot.color;
      ctx.beginPath();
      ctx.arc(dot.x, dot.y, dot.r, 0, Math.PI * 2);
      ctx.fill();
    }
  }
  ctx.restore();
}

export const HUD_HEADER_BOTTOM = 148;

export function computePlayerGridLayout(playerCount) {
  const safe = THEME.SAFE;
  const topY = 190;
  const availH = 418; // y: 190..608 strictly inside Safe Zone with zero overlap against ribbon (154..182)
  const gapX = 18;
  const gapY = 18;

  const topCount = Math.ceil(playerCount / 2);
  const bottomCount = playerCount - topCount;
  const maxCols = Math.max(topCount, bottomCount);

  const cardW = Math.min(212, Math.floor((safe.width - gapX * (maxCols - 1)) / maxCols));
  const cardH = Math.floor((availH - gapY) / 2); // 200px

  const rects = [];
  const rows = [
    { count: topCount, y: topY, rowIdx: 0 },
    { count: bottomCount, y: topY + cardH + gapY, rowIdx: 1 },
  ];

  for (const row of rows) {
    const rowWidth = row.count * cardW + (row.count - 1) * gapX;
    const startX = Math.floor(safe.left + (safe.width - rowWidth) / 2);
    for (let c = 0; c < row.count; c++) {
      rects.push({
        x: startX + c * (cardW + gapX),
        y: row.y,
        w: cardW,
        h: cardH,
        row: row.rowIdx,
        col: c,
      });
    }
  }
  return rects;
}

export function drawHudHeader(ctx, gameState, animator, timerState, sprites) {
  const safe = THEME.SAFE;
  const y = safe.top;
  const h = HUD_HEADER_BOTTOM - y; // 112px (y: 36..148)
  drawRoundedRect(ctx, safe.left, y, safe.width, h, 16, THEME.COLORS.headerBg, THEME.COLORS.cardBorder, 2);

  // Left score: Resistance
  drawRoundedRect(ctx, safe.left + 16, y + 12, 214, 54, 12, THEME.COLORS.resistanceDeep, THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.commander;
  ctx.font = font(13, '700');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('RESISTÊNCIA', safe.left + 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(28, '800');
  ctx.textAlign = 'right';
  ctx.fillText(String(gameState.resistanceScore), safe.left + 214, y + 40);

  // Right score: Spies
  const rightBoxX = safe.right - 230;
  drawRoundedRect(ctx, rightBoxX, y + 12, 214, 54, 12, THEME.COLORS.spyDeep, THEME.COLORS.spy, 2);
  ctx.fillStyle = '#FCA5A5';
  ctx.font = font(13, '700');
  ctx.textAlign = 'right';
  ctx.fillText('ESPIÕES', safe.right - 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(28, '800');
  ctx.textAlign = 'left';
  ctx.fillText(String(gameState.spyScore), rightBoxX + 16, y + 40);

  // Center 5 Mission Medallions
  const count = gameState.players.length || gameState.config.playerCount;
  const tableRow = MISSION_TABLE[count] || MISSION_TABLE[8];
  const centerX = THEME.WIDTH / 2;
  const spacing = 112;
  const startX = centerX - spacing * 2;
  const medY = y + 42;

  ctx.strokeStyle = '#334155';
  ctx.lineWidth = 4;
  ctx.beginPath();
  ctx.moveTo(startX, medY);
  ctx.lineTo(startX + spacing * 4, medY);
  ctx.stroke();

  for (let i = 0; i < 5; i++) {
    const mx = startX + i * spacing;
    const res = gameState.missionResults[i];
    const isCurrent = i === gameState.missionIndex && !gameState.winner;
    const pulse = isCurrent ? 1 + Math.sin((animator?.time || 0) * 5) * 0.06 : 1;
    const rad = 25 * pulse;

    let fill = '#1E293B';
    let stroke = '#475569';
    if (res?.outcome === FACTIONS.RESISTANCE) {
      fill = THEME.COLORS.resistance;
      stroke = '#BAE6FD';
    } else if (res?.outcome === FACTIONS.SPY) {
      fill = THEME.COLORS.spy;
      stroke = '#FECACA';
    } else if (isCurrent) {
      fill = '#1F2937';
      stroke = THEME.COLORS.focus;
    }

    ctx.save();
    if (isCurrent) {
      ctx.shadowColor = THEME.COLORS.focus;
      ctx.shadowBlur = 14;
    }
    ctx.beginPath();
    ctx.arc(mx, medY, rad, 0, Math.PI * 2);
    ctx.fillStyle = fill;
    ctx.fill();
    ctx.lineWidth = isCurrent ? 4 : 3;
    ctx.strokeStyle = stroke;
    ctx.stroke();
    ctx.restore();

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(21, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(String(tableRow.missions[i]), mx, medY + 1);

    if (tableRow.failsRequired[i] >= 2) {
      drawRoundedRect(ctx, mx - 46, y + 3, 92, 16, 5, '#7C2D12', '#F97316', 1.5);
      ctx.fillStyle = '#FFEDD5';
      ctx.font = font(9, '800');
      ctx.fillText('2 SABOTAGENS', mx, y + 11);
    }
  }

  // Bottom sub-bar inside header: Rejections Track + Mode + Discussion Timer
  const trackY = y + 90;
  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(12, '700');
  ctx.textAlign = 'left';
  ctx.fillText('REJEIÇÕES:', safe.left + 20, trackY);

  for (let r = 0; r < 5; r++) {
    const rx = safe.left + 116 + r * 28;
    const active = r < gameState.consecutiveRejections;
    const isFifth = r === 4;
    ctx.save();
    ctx.translate(rx, trackY);
    ctx.rotate(Math.PI / 4);
    ctx.fillStyle = active ? THEME.COLORS.spy : isFifth ? '#450A0A' : '#1E293B';
    ctx.strokeStyle = active || isFifth ? THEME.COLORS.spy : '#475569';
    ctx.lineWidth = 2;
    ctx.fillRect(-6, -6, 12, 12);
    ctx.strokeRect(-6, -6, 12, 12);
    ctx.restore();
  }
  if (sprites) {
    sprites.draw(ctx, 'skull_alert', safe.left + 250, trackY - 11, 22);
  }

  const modeText = gameState.config.mode === 'COMPLETE' ? 'MODO COMPLETO' : 'MODO CLÁSSICO';
  ctx.fillStyle = '#94A3B8';
  ctx.font = font(13, '700');
  ctx.textAlign = 'center';
  ctx.fillText(`${modeText}  •  MISSÃO ${gameState.missionIndex + 1}/5`, centerX, trackY);

  if (timerState && timerState.enabled) {
    const secs = Math.max(0, Math.ceil(timerState.remaining));
    const mm = String(Math.floor(secs / 60)).padStart(2, '0');
    const ss = String(secs % 60).padStart(2, '0');
    const urgent = secs <= 15 && secs > 0;
    const pillColor = timerState.paused ? '#1F2937' : urgent ? '#7F1D1D' : '#0F172A';
    const borderColor = timerState.paused ? '#64748B' : urgent ? '#EF4444' : '#38BDF8';
    drawRoundedRect(ctx, safe.right - 224, y + 76, 208, 28, 8, pillColor, borderColor, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(13, '800');
    ctx.textAlign = 'center';
    const status = timerState.paused ? 'PAUSADO' : 'TEMPO';
    ctx.fillText(`${status}  ${mm}:${ss}`, safe.right - 120, y + 91);
  }
}

export function drawPlayerCard(ctx, rect, player, opts = {}, sprites = null, animator = null) {
  const {
    focused = false,
    isLeader = false,
    selected = false,
    voteState = null, // true = APPROVE, false = REJECT, null = none
    revealRole = false,
    targetable = true,
    crosshair = false,
  } = opts;

  ctx.save();
  const cx = rect.x + rect.w / 2;
  const cy = rect.y + rect.h / 2;
  const scale = focused ? 1.04 : 1.0;
  ctx.translate(cx, cy);
  ctx.scale(scale, scale);
  ctx.translate(-cx, -cy);

  if (!targetable) ctx.globalAlpha = 0.45;

  let fill = focused ? THEME.COLORS.cardBgHover : THEME.COLORS.cardBg;
  let stroke = focused ? THEME.COLORS.focus : selected ? THEME.COLORS.resistance : THEME.COLORS.cardBorder;
  let lw = focused ? 4 : selected ? 3 : 2;

  if (voteState === true) {
    stroke = focused ? THEME.COLORS.focus : THEME.COLORS.approve;
    lw = focused ? 4 : 3;
  } else if (voteState === false) {
    stroke = focused ? THEME.COLORS.focus : THEME.COLORS.reject;
    lw = focused ? 4 : 3;
  }

  if (revealRole && player.role && ROLE_META[player.role]) {
    fill = player.faction === FACTIONS.SPY ? THEME.COLORS.spyDeep : THEME.COLORS.resistanceDeep;
    if (!focused) stroke = ROLE_META[player.role].color;
  }

  if (focused) {
    ctx.shadowColor = THEME.COLORS.focusGlow;
    ctx.shadowBlur = 18;
  }
  drawRoundedRect(ctx, rect.x, rect.y, rect.w, rect.h, 14, fill, stroke, lw);
  ctx.shadowBlur = 0;

  // Avatar circle or Role sprite
  const avatarColor = THEME.AVATAR_COLORS[player.id % THEME.AVATAR_COLORS.length];
  const avY = rect.y + 72;
  if (revealRole && player.role && sprites) {
    sprites.draw(ctx, ROLE_META[player.role].spriteKey, cx - 34, avY - 34, 68);
  } else {
    ctx.beginPath();
    ctx.arc(cx, avY, 32, 0, Math.PI * 2);
    ctx.fillStyle = avatarColor;
    ctx.fill();
    ctx.lineWidth = 3;
    ctx.strokeStyle = 'rgba(255,255,255,0.22)';
    ctx.stroke();

    ctx.fillStyle = '#05070C';
    ctx.font = font(28, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const initial = (player.name || '?').trim().charAt(0).toUpperCase();
    ctx.fillText(initial, cx, avY + 1);
  }

  // Bot badge
  if (player.isBot) {
    drawRoundedRect(ctx, rect.x + 10, rect.y + 10, 44, 22, 6, '#1E293B', '#64748B', 1.5);
    ctx.fillStyle = '#CBD5E1';
    ctx.font = font(11, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('CPU', rect.x + 32, rect.y + 21);
  }

  // Leader Crown
  if (isLeader) {
    if (sprites) {
      sprites.draw(ctx, 'leader_crown', cx - 18, rect.y + 4, 36);
    }
    drawRoundedRect(ctx, cx - 38, rect.y + 34, 76, 18, 5, '#422006', THEME.COLORS.focus, 1.5);
    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(10, '800');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('LÍDER', cx, rect.y + 43);
  }

  // Last vote badge (top right)
  if (player.lastVote !== null && voteState === null && !revealRole) {
    const vColor = player.lastVote ? THEME.COLORS.approve : THEME.COLORS.reject;
    ctx.beginPath();
    ctx.arc(rect.x + rect.w - 22, rect.y + 22, 13, 0, Math.PI * 2);
    ctx.fillStyle = vColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    ctx.font = font(14, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(player.lastVote ? '✓' : '✕', rect.x + rect.w - 22, rect.y + 23);
  }

  // Player Name (large legible font)
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(22, '800');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const displayName = (player.name || '').length > 12 ? `${player.name.slice(0, 11)}…` : player.name;
  ctx.fillText(displayName, cx, rect.y + 130);

  // Bottom tag (selected on mission / active vote / revealed role)
  if (revealRole && player.role && ROLE_META[player.role]) {
    const meta = ROLE_META[player.role];
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 42, rect.w - 24, 30, 8, 'rgba(5,7,12,0.7)', meta.color, 1.5);
    ctx.fillStyle = meta.color;
    ctx.font = font(13, '800');
    ctx.fillText(meta.shortName.toUpperCase(), cx, rect.y + rect.h - 27);
  } else if (voteState !== null) {
    const bg = voteState ? '#14532D' : '#7F1D1D';
    const fg = voteState ? '#86EFAC' : '#FCA5A5';
    const label = voteState ? '✓ APROVAR' : '✕ REJEITAR';
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 42, rect.w - 24, 30, 8, bg, fg, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(13, '800');
    ctx.fillText(label, cx, rect.y + rect.h - 27);
  } else if (selected) {
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 42, rect.w - 24, 30, 8, THEME.COLORS.resistance, '#BAE6FD', 1.5);
    ctx.fillStyle = '#05070C';
    ctx.font = font(13, '900');
    ctx.fillText('★ NA MISSÃO', cx, rect.y + rect.h - 27);
  }

  // Assassination crosshair overlay
  if (crosshair && focused && sprites) {
    const pulse = 1 + Math.sin((animator?.time || 0) * 8) * 0.08;
    const sz = 54 * pulse;
    sprites.draw(ctx, 'assassin_crosshair', cx - sz / 2, avY - sz / 2, sz);
  }

  ctx.restore();
}

export function drawControlBar(ctx, hints = []) {
  const safe = THEME.SAFE;
  const barY = 626;
  const barH = 54;
  drawRoundedRect(ctx, safe.left, barY, safe.width, barH, 14, THEME.COLORS.headerBg, THEME.COLORS.cardBorder, 2);

  let cursorX = safe.left + 22;
  const cy = barY + barH / 2;

  ctx.textBaseline = 'middle';
  for (const item of hints) {
    const btnText = String(item.button || '');
    const pillW = Math.max(30, btnText.length * 10 + 16);
    const pillColor = btnText === 'A'
      ? '#0EA5E9'
      : btnText === 'B'
        ? '#EF4444'
        : btnText === '+'
          ? '#22C55E'
          : btnText === 'Y'
            ? '#FACC15'
            : '#334155';

    drawRoundedRect(ctx, cursorX, cy - 14, pillW, 28, 14, pillColor, 'rgba(255,255,255,0.25)', 1.5);
    ctx.fillStyle = btnText === 'Y' || btnText === '+' || btnText === 'A' ? '#05070C' : '#F9FAFB';
    ctx.font = font(13, '900');
    ctx.textAlign = 'center';
    ctx.fillText(btnText, cursorX + pillW / 2, cy + 1);

    cursorX += pillW + 8;
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(15, '600');
    ctx.textAlign = 'left';
    ctx.fillText(item.label, cursorX, cy + 1);

    const textW = ctx.measureText(item.label).width || item.label.length * 8;
    cursorX += textW + 24;
  }
}

export function drawHoldRing(ctx, cx, cy, radius, progress, label, color = THEME.COLORS.focus) {
  const clamped = Math.max(0, Math.min(1, progress));
  ctx.save();
  ctx.beginPath();
  ctx.arc(cx, cy, radius, 0, Math.PI * 2);
  ctx.fillStyle = '#111827';
  ctx.fill();
  ctx.lineWidth = 8;
  ctx.strokeStyle = '#1F2937';
  ctx.stroke();

  if (clamped > 0) {
    ctx.beginPath();
    ctx.arc(cx, cy, radius, -Math.PI / 2, -Math.PI / 2 + Math.PI * 2 * clamped);
    ctx.strokeStyle = color;
    ctx.lineWidth = 8;
    ctx.lineCap = 'round';
    ctx.stroke();
  }

  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(28, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('A', cx, cy);

  if (label) {
    ctx.fillStyle = color;
    ctx.font = font(18, '700');
    ctx.fillText(label, cx, cy + radius + 30);
  }
  ctx.restore();
}

export function drawVirtualKeyboard(ctx, kbState) {
  const safe = THEME.SAFE;
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  const panelW = 860;
  const panelH = 470;
  const px = (THEME.WIDTH - panelW) / 2;
  const py = (THEME.HEIGHT - panelH) / 2 - 12;

  drawRoundedRect(ctx, px, py, panelW, panelH, 18, '#0F172A', THEME.COLORS.focus, 3);

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(16, '700');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(`EDITAR NOME: ${kbState.targetName || ''}`, px + 30, py + 34);

  // Text box
  drawRoundedRect(ctx, px + 30, py + 58, panelW - 60, 56, 12, '#05070C', THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(28, '800');
  ctx.fillText(`${kbState.value || ''}_`, px + 48, py + 87);

  ctx.fillStyle = THEME.COLORS.textMuted;
  ctx.font = font(14, '600');
  ctx.textAlign = 'right';
  ctx.fillText(`${(kbState.value || '').length}/14`, px + panelW - 44, py + 87);

  // Keys grid
  const startY = py + 134;
  const rowH = 56;
  const gap = 8;

  for (let r = 0; r < VIRTUAL_KB_ROWS.length; r++) {
    const row = VIRTUAL_KB_ROWS[r];
    const keyW = Math.floor((panelW - 60 - gap * (row.length - 1)) / row.length);
    for (let c = 0; c < row.length; c++) {
      const kx = px + 30 + c * (keyW + gap);
      const ky = startY + r * (rowH + gap);
      const focused = kbState.row === r && kbState.col === c;
      const keyLabel = row[c];
      const isOk = keyLabel === 'OK';
      const fill = focused
        ? THEME.COLORS.focus
        : isOk
          ? '#166534'
          : '#1E293B';
      const stroke = focused ? '#FEF08A' : isOk ? '#22C55E' : '#334155';
      drawRoundedRect(ctx, kx, ky, keyW, rowH, 10, fill, stroke, focused ? 3 : 1.5);
      ctx.fillStyle = focused ? '#05070C' : THEME.COLORS.textPrimary;
      ctx.font = font(keyLabel.length > 2 ? 16 : 22, '800');
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(keyLabel, kx + keyW / 2, ky + rowH / 2 + 1);
    }
  }

  ctx.restore();
}
