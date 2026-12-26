import { THEME, font } from '../theme.js';
import { drawRoundedRect, drawControlBar, drawVirtualKeyboard } from '../ui-components.js';
import { MODES, MISSION_TABLE, ROLE_META, ROLES } from '../../core/rules.js';
import { VOTE_MODES } from '../../core/game-engine.js';

export function renderTitleScreen(ctx, ui, sprites, animator, hitBoxes) {
  const safe = THEME.SAFE;
  const cx = THEME.WIDTH / 2;

  // Dual emblem hero
  const bob = Math.sin(animator.time * 2.4) * 5;
  sprites.draw(ctx, 'resistance_shield', cx - 220, 96 + bob, 118);
  sprites.draw(ctx, 'spy_mask', cx + 102, 96 - bob, 118);

  // Center VS badge
  drawRoundedRect(ctx, cx - 34, 132, 68, 42, 12, '#111827', THEME.COLORS.focus, 2);
  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = font(20, '900');
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VS', cx, 154);

  // Title
  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(64, '900');
  ctx.fillText('THE RESISTANCE', cx, 266);

  ctx.fillStyle = THEME.COLORS.commander;
  ctx.font = font(20, '700');
  ctx.fillText('EDIÇÃO NINTENDO SWITCH OLED  •  5 A 10 JOGADORES  •  1 CONTROLE', cx, 314);

  // Buttons
  const buttons = [
    { id: 'play', label: 'NOVA PARTIDA', sub: 'Modo Clássico & Completo (Papéis Especiais)', color: THEME.COLORS.resistance },
    { id: 'rules', label: 'GUIA RÁPIDO DE REGRAS', sub: 'Entenda as missões, papéis e controles na sala', color: '#334155' },
  ];

  buttons.forEach((btn, idx) => {
    const focused = ui.titleFocus === idx;
    const bw = 540;
    const bh = 86;
    const bx = cx - bw / 2;
    const by = 372 + idx * 108;

    ctx.save();
    if (focused) {
      ctx.shadowColor = THEME.COLORS.focusGlow;
      ctx.shadowBlur = 20;
    }
    drawRoundedRect(
      ctx,
      bx,
      by,
      bw,
      bh,
      16,
      focused ? '#17253B' : '#111827',
      focused ? THEME.COLORS.focus : btn.color,
      focused ? 4 : 2,
    );
    ctx.restore();

    ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
    ctx.font = font(26, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(btn.label, cx, by + 32);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(15, '600');
    ctx.fillText(btn.sub, cx, by + 62);

    hitBoxes.push({ x: bx, y: by, w: bw, h: bh, onTap: () => ui.onTitleTap(idx) });
  });

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Navegar' },
    { button: 'A', label: 'Confirmar' },
    { button: '-', label: 'Regras / Áudio' },
  ]);
}

export function renderSetupScreen(ctx, gameState, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cfg = gameState.config;
  const tableRow = MISSION_TABLE[cfg.playerCount] || MISSION_TABLE[8];

  // Top Header + Tabs
  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 76, 16, THEME.COLORS.headerBg, THEME.COLORS.cardBorder, 2);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  ctx.font = font(24, '900');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('CONFIGURAR PARTIDA', safe.left + 24, safe.top + 38);

  const tabs = ['1. MODO & PAPÉIS', '2. JOGADORES', '3. SALA & TIMER'];
  tabs.forEach((label, idx) => {
    const active = ui.setupTab === idx;
    const tw = 210;
    const tx = safe.left + 350 + idx * (tw + 14);
    const ty = safe.top + 16;
    drawRoundedRect(
      ctx,
      tx,
      ty,
      tw,
      44,
      10,
      active ? THEME.COLORS.resistance : '#1E293B',
      active ? '#BAE6FD' : '#334155',
      2,
    );
    ctx.fillStyle = active ? '#05070C' : THEME.COLORS.textPrimary;
    ctx.font = font(15, '800');
    ctx.textAlign = 'center';
    ctx.fillText(label, tx + tw / 2, ty + 23);
    hitBoxes.push({ x: tx, y: ty, w: tw, h: 44, onTap: () => ui.onSetupTabTap(idx) });
  });

  // Start match button top right
  const startX = safe.right - 166;
  const startY = safe.top + 16;
  drawRoundedRect(ctx, startX, startY, 150, 44, 10, THEME.COLORS.approve, '#86EFAC', 2);
  ctx.fillStyle = '#05070C';
  ctx.font = font(15, '900');
  ctx.textAlign = 'center';
  ctx.fillText('(+) INICIAR', startX + 75, startY + 23);
  hitBoxes.push({ x: startX, y: startY, w: 150, h: 44, onTap: () => ui.onStartMatchTap() });

  // Main body panel
  const bodyY = safe.top + 90;
  const bodyH = 484;
  drawRoundedRect(ctx, safe.left, bodyY, safe.width, bodyH, 16, '#0B101B', THEME.COLORS.cardBorder, 2);

  if (ui.setupTab === 0) {
    renderSetupModeTab(ctx, cfg, tableRow, ui, sprites, hitBoxes, safe.left + 26, bodyY + 24, safe.width - 52);
  } else if (ui.setupTab === 1) {
    renderSetupPlayersTab(ctx, gameState, ui, hitBoxes, safe.left + 26, bodyY + 20, safe.width - 52);
  } else {
    renderSetupRoomTab(ctx, cfg, ui, hitBoxes, safe.left + 26, bodyY + 24, safe.width - 52);
  }

  // Bottom bar
  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mover / Ajustar' },
    { button: 'A', label: ui.setupTab === 1 ? 'Editar Nome' : 'Alternar' },
    ...(ui.setupTab === 1 ? [{ button: 'X', label: 'Humano / Bot CPU' }] : []),
    { button: 'L/R', label: 'Trocar Aba' },
    { button: '+', label: 'Começar Jogo' },
    { button: 'B', label: 'Voltar' },
  ]);

  if (ui.keyboard.open) {
    hitBoxes.length = 0;
    hitBoxes.push({ x: 0, y: 0, w: THEME.WIDTH, h: THEME.HEIGHT, onTap: () => {} });
    drawVirtualKeyboard(ctx, ui.keyboard);
  }
}

function renderSetupModeTab(ctx, cfg, tableRow, ui, sprites, hitBoxes, x, y, w) {
  const rows = [
    {
      label: 'NÚMERO DE JOGADORES',
      value: `◄   ${cfg.playerCount} JOGADORES   ►`,
      sub: `Resistência: ${tableRow.resistance} (Azuis)  •  Espiões: ${tableRow.spies} (Vermelhos)  •  Missões: ${tableRow.missions.join(' - ')}`,
      color: THEME.COLORS.commander,
    },
    {
      label: 'MODO DE JOGO',
      value: cfg.mode === MODES.COMPLETE ? 'MODO 2: COMPLETO (PAPÉIS ESPECIAIS)' : 'MODO 1: CLÁSSICO (SIMPLES)',
      sub: cfg.mode === MODES.COMPLETE
        ? 'Inclui Comandante (Resistência) + Assassino (Espião) e papéis opcionais abaixo.'
        : 'Blefe puro sem papéis especiais: apenas Resistência vs Espiões.',
      color: cfg.mode === MODES.COMPLETE ? THEME.COLORS.focus : THEME.COLORS.resistance,
    },
    {
      label: 'GUARDA-COSTAS ("SALVA-VIDAS")',
      value: cfg.roleOptions.bodyguard ? 'ATIVADO' : 'DESATIVADO',
      sub: ROLE_META[ROLES.BODYGUARD].summary,
      sprite: 'bodyguard_shield',
      disabled: cfg.mode !== MODES.COMPLETE,
      color: THEME.COLORS.bodyguard,
    },
    {
      label: 'FALSO COMANDANTE ("INTRUSO")',
      value: cfg.roleOptions.falseCommander ? 'ATIVADO' : 'DESATIVADO',
      sub: ROLE_META[ROLES.FALSE_COMMANDER].summary,
      sprite: 'false_commander',
      disabled: cfg.mode !== MODES.COMPLETE,
      color: THEME.COLORS.falseCommander,
    },
    {
      label: 'ESPIÃO OCULTO (INVISÍVEL AO COMANDANTE)',
      value: cfg.roleOptions.deepCover ? 'ATIVADO' : 'DESATIVADO',
      sub: ROLE_META[ROLES.DEEP_COVER].summary,
      sprite: 'deep_cover',
      disabled: cfg.mode !== MODES.COMPLETE,
      color: THEME.COLORS.deepCover,
    },
    {
      label: 'ESPIÃO CEGO (NÃO CONHECE ALIADOS)',
      value: cfg.roleOptions.blindSpy ? 'ATIVADO' : 'DESATIVADO',
      sub: ROLE_META[ROLES.BLIND_SPY].summary,
      sprite: 'blind_spy',
      disabled: cfg.mode !== MODES.COMPLETE,
      color: THEME.COLORS.blindSpy,
    },
  ];

  rows.forEach((row, idx) => {
    const ry = y + idx * 70;
    const rh = 62;
    const focused = ui.setupFocus === idx;
    ctx.save();
    if (row.disabled) ctx.globalAlpha = 0.4;
    drawRoundedRect(
      ctx,
      x,
      ry,
      w,
      rh,
      12,
      focused ? '#17253B' : '#111827',
      focused ? THEME.COLORS.focus : '#1F2937',
      focused ? 3 : 1.5,
    );

    const textStartX = row.sprite ? x + 64 : x + 20;
    if (row.sprite) {
      sprites.draw(ctx, row.sprite, x + 14, ry + 11, 40);
    }

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(17, '800');
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, textStartX, ry + 22);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(13, '500');
    ctx.fillText(row.sub, textStartX, ry + 45);

    const badgeW = idx <= 1 ? 390 : 140;
    const bx = x + w - badgeW - 16;
    const isOn = row.value === 'ATIVADO' || idx <= 1;
    drawRoundedRect(
      ctx,
      bx,
      ry + 13,
      badgeW,
      36,
      8,
      isOn ? 'rgba(14,165,233,0.18)' : '#1E293B',
      isOn ? row.color : '#475569',
      1.5,
    );
    ctx.fillStyle = isOn ? THEME.COLORS.textPrimary : THEME.COLORS.textMuted;
    ctx.font = font(15, '800');
    ctx.textAlign = 'center';
    ctx.fillText(row.value, bx + badgeW / 2, ry + 32);
    ctx.restore();

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });

  if (cfg.roleWarnings && cfg.roleWarnings.length > 0) {
    ctx.fillStyle = THEME.COLORS.focus;
    ctx.font = font(14, '700');
    ctx.textAlign = 'left';
    ctx.fillText(`[!] ${cfg.roleWarnings[0]}`, x + 8, y + 436);
  }
}

function renderSetupPlayersTab(ctx, gameState, ui, hitBoxes, x, y, w) {
  const players = gameState.players;
  const cols = 2;
  const gapX = 20;
  const gapY = 12;
  const cardW = Math.floor((w - gapX) / cols);
  const cardH = 78;

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(15, '600');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('Pressione (A) para editar o nome  •  Pressione (X) para alternar entre HUMANO e BOT CPU', x, y + 12);

  players.forEach((p, idx) => {
    const col = idx % 2;
    const row = Math.floor(idx / 2);
    const px = x + col * (cardW + gapX);
    const py = y + 34 + row * (cardH + gapY);
    const focused = ui.setupFocus === idx;
    const avColor = THEME.AVATAR_COLORS[idx % THEME.AVATAR_COLORS.length];

    drawRoundedRect(
      ctx,
      px,
      py,
      cardW,
      cardH,
      12,
      focused ? '#17253B' : '#111827',
      focused ? THEME.COLORS.focus : '#1F2937',
      focused ? 3 : 1.5,
    );

    ctx.beginPath();
    ctx.arc(px + 38, py + cardH / 2, 24, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    ctx.font = font(20, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText((p.name || '?').charAt(0).toUpperCase(), px + 38, py + cardH / 2 + 1);

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(21, '800');
    ctx.textAlign = 'left';
    ctx.fillText(p.name, px + 76, py + 29);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(13, '600');
    ctx.fillText(`Assento #${idx + 1}`, px + 76, py + 54);

    // Human / Bot pill
    const pillX = px + cardW - 140;
    const pillY = py + 21;
    drawRoundedRect(
      ctx,
      pillX,
      pillY,
      122,
      36,
      8,
      p.isBot ? '#312E81' : '#064E3B',
      p.isBot ? '#818CF8' : '#22C55E',
      1.5,
    );
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(14, '800');
    ctx.textAlign = 'center';
    ctx.fillText(p.isBot ? '[CPU] BOT' : 'HUMANO', pillX + 61, pillY + 19);

    hitBoxes.push({ x: px, y: py, w: cardW - 146, h: cardH, onTap: () => ui.onPlayerEditTap(idx) });
    hitBoxes.push({ x: pillX, y: pillY, w: 122, h: 36, onTap: () => ui.onPlayerBotTap(idx) });
  });
}

function renderSetupRoomTab(ctx, cfg, ui, hitBoxes, x, y, w) {
  const timerLabels = { 0: 'DESLIGADO', 120: '2 MINUTOS', 180: '3 MINUTOS (PADRÃO)', 300: '5 MINUTOS' };
  const rows = [
    {
      label: 'MODO DE VOTAÇÃO DA EQUIPE',
      value: cfg.voteMode === VOTE_MODES.ROOM_QUICK ? 'MODO A: RÁPIDA NA SALA (JOINHA)' : 'MODO B: VOTO SECRETO NO CONTROLE',
      sub: cfg.voteMode === VOTE_MODES.ROOM_QUICK
        ? 'Contagem 3-2-1 na TV, todos fazem joinha (aprovar/rejeitar) e quem segura o controle marca só quem rejeitou.'
        : 'Passa o controle um por um com voto secreto antes de revelar tudo junto.',
    },
    {
      label: 'CRONÔMETRO DE DISCUSSÃO',
      value: timerLabels[cfg.discussionSeconds] || '3 MINUTOS',
      sub: 'Ajuda a manter o ritmo na sala. Você pode pausar (X) ou pular a qualquer momento.',
    },
    {
      label: 'MODO MEDIADOR / NARRADOR',
      value: cfg.mediatorMode ? 'ATIVADO (COM DICAS DE NARRAÇÃO)' : 'DESATIVADO (PASSAR CONTROLE)',
      sub: 'Exibe frases curtas extras nas telas para uma pessoa fora do jogo conduzir a mesa.',
    },
  ];

  rows.forEach((row, idx) => {
    const ry = y + idx * 114;
    const rh = 96;
    const focused = ui.setupFocus === idx;
    drawRoundedRect(
      ctx,
      x,
      ry,
      w,
      rh,
      14,
      focused ? '#17253B' : '#111827',
      focused ? THEME.COLORS.focus : '#1F2937',
      focused ? 3 : 1.5,
    );

    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(20, '800');
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, x + 24, ry + 32);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    ctx.font = font(15, '500');
    ctx.fillText(row.sub, x + 24, ry + 66);

    drawRoundedRect(ctx, x + w - 404, ry + 26, 384, 44, 10, 'rgba(14,165,233,0.18)', THEME.COLORS.commander, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    ctx.font = font(15, '800');
    ctx.textAlign = 'center';
    ctx.fillText(row.value, x + w - 212, ry + 49);

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });
}
