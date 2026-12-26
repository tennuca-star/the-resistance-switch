import { THEME, font, displayFont, setFont } from '../theme.js';
import { drawRoundedRect, drawControlBar, drawVirtualKeyboard, drawFocusGlowRect } from '../ui-components.js';
import { MODES, MISSION_TABLE, ROLE_META, ROLES } from '../../core/rules.js';
import { VOTE_MODES, REVEAL_MODES, CONTROL_MODES } from '../../core/game-engine.js';

export function renderTitleScreen(ctx, ui, sprites, animator, hitBoxes) {
  const cx = THEME.WIDTH / 2;

  const bob = Math.sin(animator.time * 2.4) * 5;
  sprites.draw(ctx, 'resistance_shield', cx - 230, 92 + bob, 122);
  sprites.draw(ctx, 'spy_mask', cx + 108, 92 - bob, 122);

  drawRoundedRect(ctx, cx - 36, 130, 72, 44, 12, '#111827', THEME.COLORS.focus, 2);
  ctx.fillStyle = THEME.COLORS.focus;
  setFont(ctx, displayFont(22, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('VS', cx, 153);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(68, '900'));
  ctx.fillText('THE RESISTANCE', cx, 264);

  ctx.fillStyle = THEME.COLORS.commander;
  setFont(ctx, displayFont(19, '700'));
  ctx.fillText('EDIÇÃO NINTENDO SWITCH OLED  •  5 A 10 JOGADORES  •  30 FPS', cx, 312);

  const buttons = [];
  if (ui.hasSavedMatch) {
    buttons.push({
      id: 'resume',
      label: `CONTINUAR PARTIDA SALVA (${ui.savedMatchLabel || 'EM ANDAMENTO'})`,
      sub: 'Retoma exatamente de onde vocês pausaram (mesmos papéis e placar)',
      color: THEME.COLORS.approve,
    });
  }
  buttons.push(
    { id: 'play', label: 'NOVA PARTIDA', sub: 'Elenco da Família • Modo Clássico & Completo (Papéis Especiais)', color: THEME.COLORS.resistance },
    { id: 'rules', label: 'REGRAS E CONFIGURAÇÕES', sub: 'Guia rápido, controles (até 8 Joy-Cons), áudio e gráficos', color: '#334155' },
    { id: 'updates', label: `ATUALIZAÇÕES  •  v${ui.appVersion || '1.0.0'}`, sub: 'Baixe a versão nova direto do GitHub pelo Wi-Fi, sem PC ligado', color: '#0E7490' },
  );

  const bh = buttons.length >= 4 ? 66 : 78;
  const gap = buttons.length >= 4 ? 12 : 16;
  const startY = buttons.length >= 4 ? 326 : 344;

  buttons.forEach((btn, idx) => {
    const focused = ui.titleFocus === idx;
    const bw = 640;
    const bx = cx - bw / 2;
    const by = startY + idx * (bh + gap);

    if (focused) {
      drawFocusGlowRect(ctx, bx, by, bw, bh, 14, 12);
    }
    drawRoundedRect(
      ctx,
      bx,
      by,
      bw,
      bh,
      14,
      focused ? '#192842' : '#121A2A',
      focused ? THEME.COLORS.focus : btn.color,
      focused ? 3.5 : 2,
    );

    ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(buttons.length >= 4 ? 21 : 24, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(btn.label, cx, by + bh * 0.37);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(13, '600'));
    ctx.fillText(btn.sub, cx, by + bh * 0.73);

    hitBoxes.push({ x: bx, y: by, w: bw, h: bh, onTap: () => ui.onTitleTap(idx) });
  });

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Navegar' },
    { button: 'A', label: 'Confirmar' },
    { button: '+', label: 'Começar Rápido' },
    { button: '-', label: 'Config / Atualizações' },
  ]);
}

export function renderSetupScreen(ctx, gameState, engine, ui, sprites, hitBoxes) {
  const safe = THEME.SAFE;
  const cfg = gameState.config;
  const tableRow = MISSION_TABLE[cfg.playerCount] || MISSION_TABLE[8];

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 72, 16, THEME.COLORS.headerBg, THEME.COLORS.cardBorder, 2);

  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(23, '900'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('PREPARAR MESA', safe.left + 22, safe.top + 36);

  const tabs = ['1. MODO & PAPÉIS', `2. PRIMOS (${cfg.playerCount}/10)`, '3. SALA & CONFIG'];
  tabs.forEach((label, idx) => {
    const active = ui.setupTab === idx;
    const tw = 224;
    const tx = safe.left + 264 + idx * (tw + 14);
    const ty = safe.top + 14;
    drawRoundedRect(
      ctx,
      tx,
      ty,
      tw,
      44,
      10,
      active ? THEME.COLORS.resistance : '#1A2436',
      active ? '#BAE6FD' : '#334155',
      2,
    );
    ctx.fillStyle = active ? '#05070C' : THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(15, '800'));
    ctx.textAlign = 'center';
    ctx.fillText(label, tx + tw / 2, ty + 23);
    hitBoxes.push({ x: tx, y: ty, w: tw, h: 44, onTap: () => ui.onSetupTabTap(idx) });
  });

  const startX = safe.right - 170;
  const startY = safe.top + 14;
  drawRoundedRect(ctx, startX, startY, 154, 44, 10, THEME.COLORS.approve, '#86EFAC', 2);
  ctx.fillStyle = '#05070C';
  setFont(ctx, displayFont(15, '900'));
  ctx.textAlign = 'center';
  ctx.fillText('(+) INICIAR', startX + 77, startY + 23);
  hitBoxes.push({ x: startX, y: startY, w: 154, h: 44, onTap: () => ui.onStartMatchTap() });

  const bodyY = safe.top + 84;
  const bodyH = 492;
  drawRoundedRect(ctx, safe.left, bodyY, safe.width, bodyH, 16, '#0B111E', THEME.COLORS.cardBorder, 2);

  if (ui.setupTab === 0) {
    renderSetupModeTab(ctx, cfg, tableRow, ui, sprites, hitBoxes, safe.left + 24, bodyY + 20, safe.width - 48);
  } else if (ui.setupTab === 1) {
    renderSetupFamilyTab(ctx, engine, ui, hitBoxes, safe.left + 24, bodyY + 16, safe.width - 48);
  } else {
    renderSetupRoomTab(ctx, cfg, ui, hitBoxes, safe.left + 24, bodyY + 18, safe.width - 48);
  }

  drawControlBar(ctx, [
    { button: 'D-Pad', label: 'Mover' },
    { button: 'A', label: ui.setupTab === 1 ? 'Colocar / Tirar da Mesa' : 'Alternar' },
    ...(ui.setupTab === 1
      ? [
          { button: 'Y', label: 'Renomear' },
          { button: 'X', label: 'Humano / Bot' },
        ]
      : []),
    { button: 'L/R', label: 'Trocar Aba' },
    { button: '+', label: 'Iniciar Partida' },
    { button: 'B', label: 'Voltar' },
  ]);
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
      label: 'ESPIÃO INFILTRADO (INVISÍVEL AO COMANDANTE)',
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
    const ry = y + idx * 71;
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
      focused ? '#192842' : '#121A2A',
      focused ? THEME.COLORS.focus : '#243247',
      focused ? 3 : 1.5,
    );

    const textStartX = row.sprite ? x + 64 : x + 20;
    if (row.sprite) {
      sprites.draw(ctx, row.sprite, x + 14, ry + 11, 40);
    }

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(17, '800'));
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, textStartX, ry + 22);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(13, '500'));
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
    setFont(ctx, displayFont(15, '800'));
    ctx.textAlign = 'center';
    ctx.fillText(row.value, bx + badgeW / 2, ry + 32);
    ctx.restore();

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });

  if (cfg.roleWarnings && cfg.roleWarnings.length > 0) {
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(14, '700'));
    ctx.textAlign = 'left';
    ctx.fillText(`[!] ${cfg.roleWarnings[0]}`, x + 8, y + 446);
  }
}

function renderSetupFamilyTab(ctx, engine, ui, hitBoxes, x, y, w) {
  const family = engine.getFamilyPool();
  const selected = engine.getSelectedFamilyIndices();
  const cols = 3;
  const gapX = 14;
  const gapY = 10;
  const cardW = Math.floor((w - gapX * (cols - 1)) / cols);
  const cardH = 62;

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(14, '600'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(
    `ELENCO DA FAMÍLIA (${selected.length} selecionados — mín. 5, máx. 10)  •  (A) Na Mesa  •  (Y) Renomear  •  (X) Bot CPU`,
    x,
    y + 12,
  );

  family.forEach((member, famIdx) => {
    const col = famIdx % cols;
    const row = Math.floor(famIdx / cols);
    const px = x + col * (cardW + gapX);
    const py = y + 32 + row * (cardH + gapY);
    const seatPos = selected.indexOf(famIdx);
    const isSelected = seatPos >= 0;
    const focused = ui.setupFocus === famIdx;
    const avColor = THEME.AVATAR_COLORS[(isSelected ? seatPos : famIdx) % THEME.AVATAR_COLORS.length];

    drawRoundedRect(
      ctx,
      px,
      py,
      cardW,
      cardH,
      11,
      focused ? '#1B2B45' : isSelected ? '#112238' : '#0E1422',
      focused ? THEME.COLORS.focus : isSelected ? THEME.COLORS.resistance : '#1E293B',
      focused ? 3 : isSelected ? 2 : 1.2,
    );

    // Avatar dot
    ctx.save();
    if (!isSelected) ctx.globalAlpha = 0.45;
    ctx.beginPath();
    ctx.arc(px + 28, py + cardH / 2, 18, 0, Math.PI * 2);
    ctx.fillStyle = avColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(16, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText((member.name || '?').charAt(0).toUpperCase(), px + 28, py + cardH / 2 + 1);
    ctx.restore();

    ctx.fillStyle = isSelected ? THEME.COLORS.textPrimary : THEME.COLORS.textMuted;
    setFont(ctx, displayFont(19, '800'));
    ctx.textAlign = 'left';
    ctx.fillText(member.name, px + 56, py + 23);

    ctx.fillStyle = isSelected ? THEME.COLORS.commander : '#475569';
    setFont(ctx, font(12, '700'));
    ctx.fillText(isSelected ? `NA MESA (#${seatPos + 1})` : 'FORA DA RODADA', px + 56, py + 44);

    // Right compact badges: Bot toggle + Rename hint
    if (isSelected) {
      const botX = px + cardW - 92;
      const botY = py + 15;
      drawRoundedRect(
        ctx,
        botX,
        botY,
        80,
        32,
        7,
        member.isBot ? '#312E81' : '#064E3B',
        member.isBot ? '#818CF8' : '#22C55E',
        1.5,
      );
      ctx.fillStyle = THEME.COLORS.textPrimary;
      setFont(ctx, font(12, '800'));
      ctx.textAlign = 'center';
      ctx.fillText(member.isBot ? '[CPU]' : 'HUMANO', botX + 40, botY + 17);
      hitBoxes.push({ x: botX, y: botY, w: 80, h: 32, onTap: () => ui.onFamilyBotTap(famIdx) });
    }

    hitBoxes.push({ x: px, y: py, w: isSelected ? cardW - 96 : cardW, h: cardH, onTap: () => ui.onFamilyToggleTap(famIdx) });
  });
}

function renderSetupRoomTab(ctx, cfg, ui, hitBoxes, x, y, w) {
  const timerLabels = { 0: 'DESLIGADO', 120: '2 MINUTOS', 180: '3 MINUTOS', 300: '5 MINUTOS' };
  const controlLabels = {
    [CONTROL_MODES.SINGLE_CONTROLLER]: '1 CONTROLE (PASS-AND-PLAY)',
    [CONTROL_MODES.MULTI_CONTROLLER]: 'MULTI-CONTROLE (ATÉ 8 JOY-CONS)',
    [CONTROL_MODES.PAIRS_CONTROLLER]: 'DUPLAS (1 CONTROLE P/ 2 VOTOS)',
  };
  const volPct = Math.round((cfg.audioVolume ?? 0.8) * 100);

  const rows = [
    {
      label: 'REVELAÇÃO INICIAL DE PAPÉIS',
      value: cfg.revealMode === REVEAL_MODES.DIGITAL_PASS ? 'DIGITAL NA TV (PASSAR CONTROLE)' : 'RITUAL DA MESA (OLHOS FECHADOS)',
      sub: cfg.revealMode === REVEAL_MODES.DIGITAL_PASS
        ? 'Cada primo segura (A) e vê na tela seu papel + aliados/comandantes sem precisar levantar polegar.'
        : 'Narrador passo a passo ("Espiões abram os olhos", "Guarda-Costas veja os Comandantes") — ótimo c/ cartas físicas!',
    },
    {
      label: 'ESQUEMA DE CONTROLES NO SWITCH',
      value: controlLabels[cfg.controlMode] || controlLabels[CONTROL_MODES.SINGLE_CONTROLLER],
      sub: 'No Switch OLED cabem até 8 controles! Multi-Controle e Duplas permitem votar simultaneamente com (A)/(B).',
    },
    {
      label: 'MODO DE VOTAÇÃO DA EQUIPE',
      value: cfg.voteMode === VOTE_MODES.ROOM_QUICK ? 'MODO A: RÁPIDA NA SALA (JOINHA)' : 'MODO B: SECRETA NO CONTROLE',
      sub: 'Modo A faz contagem 3-2-1 na TV; Modo B passa o controle com voto oculto.',
    },
    {
      label: 'CRONÔMETRO DE DISCUSSÃO',
      value: timerLabels[cfg.discussionSeconds] || '3 MINUTOS',
      sub: 'Mantém o debate dinâmico. Pressione (X) para pausar ou (R) para reiniciar na rodada.',
    },
    {
      label: 'MODO MEDIADOR / GUIA DE MESA',
      value: cfg.mediatorMode ? 'ATIVADO (FRASES DE NARRAÇÃO)' : 'DESATIVADO',
      sub: 'Exibe orientações curtas para 1 pessoa de fora conduzir as regras e a mesa.',
    },
    {
      label: 'ÁUDIO E VIBRAÇÃO (RUMBLE)',
      value: `VOLUME ${volPct}%  •  VIBRAÇÃO ${cfg.rumbleEnabled ? 'ON' : 'OFF'}`,
      sub: 'Use ◄/► para ajustar o volume (0%, 40%, 70%, 100%) e (A) para alternar a vibração.',
    },
    {
      label: 'GRÁFICOS (30 FPS NO SWITCH)',
      value: cfg.graphicsQuality === 'HIGH' ? 'ALTO (BRILHOS + PARTÍCULAS)' : 'DESEMPENHO (ULTRA LEVE)',
      sub: 'Desenho limitado a 30 fps no Switch para não travar; modo Desempenho desliga brilhos extras.',
    },
  ];

  rows.forEach((row, idx) => {
    const ry = y + idx * 65;
    const rh = 58;
    const focused = ui.setupFocus === idx;
    drawRoundedRect(
      ctx,
      x,
      ry,
      w,
      rh,
      11,
      focused ? '#192842' : '#121A2A',
      focused ? THEME.COLORS.focus : '#243247',
      focused ? 3 : 1.5,
    );

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(16, '800'));
    ctx.textAlign = 'left';
    ctx.textBaseline = 'middle';
    ctx.fillText(row.label, x + 18, ry + 20);

    ctx.fillStyle = THEME.COLORS.textSecondary;
    setFont(ctx, font(12.5, '500'));
    ctx.fillText(row.sub, x + 18, ry + 41);

    drawRoundedRect(ctx, x + w - 384, ry + 11, 368, 36, 8, 'rgba(14,165,233,0.16)', THEME.COLORS.commander, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(13.5, '800'));
    ctx.textAlign = 'center';
    ctx.fillText(row.value, x + w - 200, ry + 30);

    hitBoxes.push({ x, y: ry, w, h: rh, onTap: () => ui.onSetupRowTap(idx) });
  });
}
