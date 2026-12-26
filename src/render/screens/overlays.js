import { THEME, font, displayFont } from '../theme.js';
import { drawRoundedRect, drawControlBar } from '../ui-components.js';
import { FACTIONS, MODES, ROLE_META, ROLES } from '../../core/rules.js';
import { CONTROL_MODES } from '../../core/game-engine.js';

export function renderHistoryOverlay(ctx, gameState, ui, hitBoxes) {
  const safe = THEME.SAFE;
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 576, 18, '#0B111E', THEME.COLORS.focus, 3);

  ctx.fillStyle = THEME.COLORS.focus;
  ctx.font = displayFont(26, '900');
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('HISTÓRICO DE DEDUÇÃO E VOTOS', safe.left + 28, safe.top + 38);

  const perPage = 8;
  const totalPages = Math.max(1, Math.ceil(gameState.history.length / perPage));
  const page = Math.max(0, Math.min(ui.historyPage, totalPages - 1));

  ctx.fillStyle = THEME.COLORS.textSecondary;
  ctx.font = font(15, '700');
  ctx.textAlign = 'right';
  ctx.fillText(`Página ${page + 1} / ${totalPages}`, safe.right - 28, safe.top + 38);

  const headerY = safe.top + 82;
  ctx.fillStyle = '#94A3B8';
  ctx.font = font(13, '800');
  ctx.textAlign = 'left';
  ctx.fillText('MISSÃO', safe.left + 26, headerY);
  ctx.fillText('LÍDER', safe.left + 114, headerY);
  ctx.fillText('EQUIPE ESCALADA', safe.left + 244, headerY);
  ctx.fillText('APROVARAM (✓)', safe.left + 530, headerY);
  ctx.fillText('REJEITARAM (✕)', safe.left + 770, headerY);
  ctx.fillText('RESULTADO', safe.left + 1004, headerY);

  ctx.strokeStyle = '#1F2937';
  ctx.lineWidth = 2;
  ctx.beginPath();
  ctx.moveTo(safe.left + 20, headerY + 18);
  ctx.lineTo(safe.right - 20, headerY + 18);
  ctx.stroke();

  if (gameState.history.length === 0) {
    ctx.fillStyle = THEME.COLORS.textMuted;
    ctx.font = font(22, '700');
    ctx.textAlign = 'center';
    ctx.fillText('Nenhuma votação registrada ainda nesta partida.', THEME.WIDTH / 2, 340);
  } else {
    const slice = gameState.history.slice(page * perPage, (page + 1) * perPage);
    const nameOf = (id) => (gameState.players[id] ? gameState.players[id].name.slice(0, 8) : '?');

    slice.forEach((entry, idx) => {
      const ry = headerY + 46 + idx * 54;
      drawRoundedRect(ctx, safe.left + 20, ry - 20, safe.width - 40, 44, 8, idx % 2 === 0 ? '#121A2A' : '#0E1525', '#243247', 1);

      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = font(14, '800');
      ctx.textAlign = 'left';
      ctx.fillText(`M${entry.missionNumber}`, safe.left + 32, ry + 2);
      ctx.fillText(nameOf(entry.leaderId), safe.left + 114, ry + 2);

      ctx.fillStyle = THEME.COLORS.commander;
      ctx.font = font(13, '700');
      ctx.fillText(entry.teamIds.map(nameOf).join(', ').slice(0, 32), safe.left + 244, ry + 2);

      ctx.fillStyle = '#86EFAC';
      ctx.fillText(entry.approverIds.map(nameOf).join(', ').slice(0, 26) || '—', safe.left + 530, ry + 2);

      ctx.fillStyle = '#FCA5A5';
      ctx.fillText(entry.rejecterIds.map(nameOf).join(', ').slice(0, 26) || '—', safe.left + 770, ry + 2);

      let resText = 'REJEITADA';
      let resColor = THEME.COLORS.reject;
      if (entry.approved) {
        if (entry.missionOutcome === FACTIONS.RESISTANCE) {
          resText = `SUCESSO (${entry.sabotageCount}✕)`;
          resColor = THEME.COLORS.resistance;
        } else if (entry.missionOutcome === FACTIONS.SPY) {
          resText = `SABOTADA (${entry.sabotageCount}✕)`;
          resColor = THEME.COLORS.spy;
        } else {
          resText = 'APROVADA';
          resColor = THEME.COLORS.approve;
        }
      }
      ctx.fillStyle = resColor;
      ctx.font = font(13, '900');
      ctx.fillText(resText, safe.left + 1004, ry + 2);
    });
  }

  hitBoxes.push({ x: safe.left, y: 626, w: safe.width, h: 54, onTap: () => ui.onCloseOverlayTap() });
  drawControlBar(ctx, [
    { button: 'L/R', label: 'Mudar Página' },
    { button: 'B / Y', label: 'Fechar Histórico' },
  ]);
  ctx.restore();
}

export function renderRulesOverlay(ctx, gameState, ui, sprites, sfx, hitBoxes) {
  const safe = THEME.SAFE;
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  drawRoundedRect(ctx, safe.left, safe.top, safe.width, 576, 18, '#0B111E', THEME.COLORS.resistance, 3);

  const tabs = ['REGRAS RÁPIDAS', 'PAPÉIS', 'CONTROLES', 'CONFIG & PAUSA'];
  tabs.forEach((label, idx) => {
    const active = ui.rulesTab === idx;
    const tw = 248;
    const tx = safe.left + 24 + idx * (tw + 16);
    const ty = safe.top + 20;
    drawRoundedRect(ctx, tx, ty, tw, 44, 10, active ? THEME.COLORS.resistance : '#1A2436', active ? '#BAE6FD' : '#334155', 2);
    ctx.fillStyle = active ? '#05070C' : THEME.COLORS.textPrimary;
    ctx.font = displayFont(14, '900');
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(label, tx + tw / 2, ty + 23);
    hitBoxes.push({ x: tx, y: ty, w: tw, h: 44, onTap: () => ui.onRulesTabTap(idx) });
  });

  const bodyX = safe.left + 32;
  const bodyY = safe.top + 92;
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';

  if (ui.rulesTab === 0) {
    const lines = [
      '• OBJETIVO: A Resistência (Azul) vence ao completar 3 de 5 missões. Os Espiões (Vermelho) vencem se sabotarem 3 missões ou causarem 5 rejeições seguidas de equipe.',
      '• TRILHA VISUAL NOS CARDS (M1..M5): Cada card mostra em Azul ou Vermelho quais missões aquele jogador participou — dedução imediata sem precisar abrir o histórico!',
      '• VOTAÇÃO DE EQUIPE: Maioria aprova (Aprovar > Rejeitar). Empate sempre REJEITA e passa o Líder no sentido horário.',
      '• MISSÃO 4 (7 A 10 JOGADORES): Exige 2 cartas de SABOTAGEM para falhar! Todas as outras missões falham com apenas 1 sabotagem.',
      '• MODO COMPLETO (ASSASSINATO): Se a Resistência fizer 3 pontos, os Espiões se revelam e o Assassino tem 1 chute para matar o Comandante e roubar a vitória!',
    ];
    lines.forEach((line, idx) => {
      drawRoundedRect(ctx, bodyX, bodyY + idx * 92, safe.width - 64, 78, 12, '#121A2A', '#243247', 1.5);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = font(16, '600');
      drawWrappedText(ctx, line, bodyX + 20, bodyY + idx * 92 + 28, safe.width - 104, 24);
    });
  } else if (ui.rulesTab === 1) {
    const roleList = gameState.config.mode === MODES.COMPLETE
      ? [ROLES.COMMANDER, ROLES.BODYGUARD, ROLES.ASSASSIN, ROLES.FALSE_COMMANDER, ROLES.DEEP_COVER, ROLES.BLIND_SPY]
      : [ROLES.RESISTANCE, ROLES.SPY];
    roleList.forEach((rId, idx) => {
      const meta = ROLE_META[rId];
      const ry = bodyY + idx * 78;
      drawRoundedRect(ctx, bodyX, ry, safe.width - 64, 68, 12, '#121A2A', meta.color, 1.5);
      sprites.draw(ctx, meta.spriteKey, bodyX + 12, ry + 12, 44);
      ctx.fillStyle = meta.color;
      ctx.font = displayFont(17, '900');
      ctx.fillText(meta.name.toUpperCase(), bodyX + 70, ry + 23);
      ctx.fillStyle = THEME.COLORS.textSecondary;
      ctx.font = font(14, '600');
      ctx.fillText(meta.summary, bodyX + 70, ry + 48);
    });
  } else if (ui.rulesTab === 2) {
    const controls = [
      ['D-Pad / Analógico Esq. (Setas / WASD)', 'Navegar entre cards, opções e cartas (100% discreto)'],
      ['Botão (A) (Enter / Espaço)', 'Confirmar / Selecionar / Segurar para revelar papel'],
      ['Botão (B) (Esc / Backspace)', 'Voltar / Cancelar / Fechar janela'],
      ['Botão (X) (tecla X)', 'Pausar Timer na partida / Alternar Bot CPU no Setup'],
      ['Botão (Y) (Y / H / Tab)', 'Histórico de Rodadas / Renomear Primo no Setup'],
      ['Botões (L / R) ou (SL / SR) (Q / E)', 'Trocar abas / Mudar páginas / Zerar Timer (R)'],
      ['Botão (+) (Shift / F)', 'Botão Seguro: Confirmar Equipe / Votos / Avançar Fase'],
      ['Botão (-) ou Clique no Stick (M / P)', 'Abrir ou fechar Regras, Áudio, Gráficos & Controles'],
    ];
    controls.forEach(([k, v], idx) => {
      const ry = bodyY + idx * 56;
      drawRoundedRect(ctx, bodyX, ry, safe.width - 64, 48, 10, '#121A2A', '#243247', 1);
      ctx.fillStyle = THEME.COLORS.focus;
      ctx.font = displayFont(15, '800');
      ctx.fillText(k, bodyX + 18, ry + 25);
      ctx.fillStyle = THEME.COLORS.textPrimary;
      ctx.font = font(15, '600');
      ctx.fillText(v, bodyX + 430, ry + 25);
    });
  } else {
    const cfg = gameState.config;
    const volPct = Math.round((sfx?.volume ?? 0.8) * 100);
    const controlText = cfg.controlMode === CONTROL_MODES.MULTI_CONTROLLER
      ? 'MULTI-CONTROLE (ATÉ 8)'
      : cfg.controlMode === CONTROL_MODES.PAIRS_CONTROLLER
        ? 'DUPLAS (1 P/ 2)'
        : '1 CONTROLE';
    const actions = [
      { id: 'resume', label: '► RETOMAR PARTIDA' },
      { id: 'volume', label: `[ÁUDIO] VOLUME: ${sfx?.muted ? 'MUDO (0%)' : `${volPct}%`}  (A) ALTERNAR` },
      { id: 'rumble', label: `[VIBRAÇÃO] RUMBLE DO CONTROLE: ${sfx?.rumbleEnabled ? 'LIGADO' : 'DESLIGADO'}` },
      { id: 'graphics', label: `[GRÁFICOS] QUALIDADE: ${cfg.graphicsQuality === 'HIGH' ? 'ALTO (60 FPS + BRILHO)' : 'DESEMPENHO (LEVE)'}` },
      { id: 'controls', label: `[CONTROLES] MODO: ${controlText}` },
      { id: 'setup', label: '[MESA] VOLTAR PARA A CONFIGURAÇÃO' },
      { id: 'title', label: '[INÍCIO] VOLTAR PARA A TELA INICIAL' },
    ];
    actions.forEach((act, idx) => {
      const ry = bodyY + 4 + idx * 66;
      const focused = ui.pauseFocus === idx;
      drawRoundedRect(ctx, bodyX + 120, ry, safe.width - 304, 56, 12, focused ? '#192842' : '#121A2A', focused ? THEME.COLORS.focus : '#334155', focused ? 3 : 1.5);
      ctx.fillStyle = focused ? THEME.COLORS.focus : THEME.COLORS.textPrimary;
      ctx.font = displayFont(18, '800');
      ctx.textAlign = 'center';
      ctx.fillText(act.label, THEME.WIDTH / 2, ry + 29);
      hitBoxes.push({ x: bodyX + 120, y: ry, w: safe.width - 304, h: 56, onTap: () => ui.onPauseActionTap(idx) });
    });
  }

  drawControlBar(ctx, [
    { button: 'L/R', label: 'Trocar Aba' },
    ...(ui.rulesTab === 3 ? [{ button: 'A', label: 'Alterar / Executar' }] : []),
    { button: 'B / -', label: 'Fechar' },
  ]);
  ctx.restore();
}

function drawWrappedText(ctx, text, x, y, maxWidth, lineHeight) {
  const words = text.split(' ');
  let line = '';
  let cy = y;
  for (const w of words) {
    const test = line ? `${line} ${w}` : w;
    if ((ctx.measureText(test).width || test.length * 8) > maxWidth && line) {
      ctx.fillText(line, x, cy);
      line = w;
      cy += lineHeight;
    } else {
      line = test;
    }
  }
  if (line) ctx.fillText(line, x, cy);
}
