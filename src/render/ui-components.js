import { THEME, font, displayFont, setFont } from './theme.js';
import { FACTIONS, MISSION_TABLE, ROLE_META } from '../core/rules.js';

export const VIRTUAL_KB_ROWS = Object.freeze([
  ['A', 'B', 'C', 'D', 'E', 'F', 'G', 'H', 'I', 'J'],
  ['K', 'L', 'M', 'N', 'O', 'P', 'Q', 'R', 'S', 'T'],
  ['U', 'V', 'W', 'X', 'Y', 'Z', 'Ç', 'Á', 'É', 'Ã'],
  ['0', '1', '2', '3', '4', '5', '6', '7', '8', '9'],
  ['ESPAÇO', 'APAGAR', 'LIMPAR', 'OK'],
]);

export const IP_KB_ROWS = Object.freeze([
  ['1', '2', '3', '4', '5', '6', '7', '8', '9', '0'],
  ['.', ':', '/', '-', '192.168.', '10.0.'],
  ['APAGAR', 'LIMPAR', 'OK'],
]);

export const HUD_HEADER_BOTTOM = 148;

// v1.1.4: Path2D em cache por geometria (limitado). Construir o path de
// novo a cada desenho cria objetos nativos mortos que o GC nao devolve
// (log real: +~70MiB por desenho completo). Geometria igual = mesmo path.
const roundedPathCache = new Map();
const ROUNDED_PATH_CACHE_MAX = 160;
let roundedPathBroken = false;

function roundedRectPath(x, y, w, h, radius) {
  if (roundedPathBroken || typeof Path2D === 'undefined') return null;
  const key = `${x}|${y}|${w}|${h}|${radius}`;
  let path = roundedPathCache.get(key);
  if (path) return path;
  try {
    path = new Path2D();
    path.moveTo(x + radius, y);
    path.lineTo(x + w - radius, y);
    path.quadraticCurveTo(x + w, y, x + w, y + radius);
    path.lineTo(x + w, y + h - radius);
    path.quadraticCurveTo(x + w, y + h, x + w - radius, y + h);
    path.lineTo(x + radius, y + h);
    path.quadraticCurveTo(x, y + h, x, y + h - radius);
    path.lineTo(x, y + radius);
    path.quadraticCurveTo(x, y, x + radius, y);
    path.closePath();
  } catch {
    return null;
  }
  if (roundedPathCache.size >= ROUNDED_PATH_CACHE_MAX) roundedPathCache.clear();
  roundedPathCache.set(key, path);
  return path;
}

export function drawRoundedRect(ctx, x, y, w, h, r = 12, fill = null, stroke = null, lineWidth = 2) {
  backgroundStats.roundedRects++;
  const radius = Math.min(r, w / 2, h / 2);
  const path = roundedRectPath(x, y, w, h, radius);
  if (!path) {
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
  }
  try {
    if (fill) {
      ctx.fillStyle = fill;
      if (path) ctx.fill(path); else ctx.fill();
    }
    if (stroke) {
      ctx.strokeStyle = stroke;
      ctx.lineWidth = lineWidth;
      if (path) ctx.stroke(path); else ctx.stroke();
    }
  } catch {
    // Motor sem fill(Path2D): desliga o cache de paths e desenha do
    // jeito classico, sem quebrar a tela.
    roundedPathBroken = true;
    roundedPathCache.clear();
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
    if (fill) { ctx.fillStyle = fill; ctx.fill(); }
    if (stroke) { ctx.strokeStyle = stroke; ctx.lineWidth = lineWidth; ctx.stroke(); }
  }
}

// ---------------------------------------------------------------------------
// Performance (Switch/nx.js): caches de gradiente e do fundo estático.
// Gradientes são reutilizados por chave (geometria + cores); o fundo é
// pré-renderizado 1x num canvas offscreen e por frame vira só drawImage.
// ---------------------------------------------------------------------------

const CARD_GRADIENT_STOPS = Object.freeze({
  normal: Object.freeze([[0, THEME.COLORS.cardBgTop], [1, THEME.COLORS.cardBg]]),
  focused: Object.freeze([[0, '#1D2C46'], [1, '#121B2E']]),
  spy: Object.freeze([[0, '#4A101B'], [1, '#29070E']]),
  resistance: Object.freeze([[0, '#0E3556'], [1, '#061B2E']]),
});

// Contadores para o log de diagnóstico (v1.1.2): quantos gradientes /
// offscreens / pinturas de fundo já foram criados desde a abertura.
const backgroundStats = {
  gradientsCreated: 0,
  offscreenCreated: 0,
  bitmapDraws: 0,
  directPaints: 0,
  roundedRects: 0,
};

export function getBackgroundStats() {
  return { ...backgroundStats };
}

// v1.1.4: cache por (ctx, chave) via WeakMap — com o pool de canvases do
// cache de telas, alternar de ctx nao recria gradiente a cada desenho.
const gradientsByCtx = new WeakMap();
function gradientCacheFor(ctx) {
  let cache = gradientsByCtx.get(ctx);
  if (!cache) {
    cache = new Map();
    gradientsByCtx.set(ctx, cache);
  }
  return cache;
}

function cachedLinearGradient(ctx, key, x0, y0, x1, y1, stops) {
  const cache = gradientCacheFor(ctx);
  const hit = cache.get(key);
  if (hit) return hit;
  const gradient = ctx.createLinearGradient(x0, y0, x1, y1);
  backgroundStats.gradientsCreated++;
  for (const [offset, color] of stops) gradient.addColorStop(offset, color);
  if (cache.size >= 64) cache.clear();
  cache.set(key, gradient);
  return gradient;
}

function cachedRadialGradient(ctx, key, x, y, r0, r1, stops) {
  const cache = gradientCacheFor(ctx);
  const hit = cache.get(key);
  if (hit) return hit;
  const gradient = ctx.createRadialGradient(x, y, r0, x, y, r1);
  backgroundStats.gradientsCreated++;
  for (const [offset, color] of stops) gradient.addColorStop(offset, color);
  if (cache.size >= 64) cache.clear();
  cache.set(key, gradient);
  return gradient;
}

// ---------------------------------------------------------------------------
// Modo economico (v1.1.4, Switch): cada desenho completo acumulava dezenas
// de MiB nativos permanentes. No console: fundo chapado (1 fillRect, sem
// gradiente/dot/faixa), glow unico (sem 3 fills empilhados) e fills solidos
// no lugar de gradientes em HUD/cards/barra. Preview web mantem o visual.
// ---------------------------------------------------------------------------
let economyRenderMode = false;
export function setEconomyRenderMode(enabled) {
  economyRenderMode = !!enabled;
}
export function isEconomyRenderMode() {
  return economyRenderMode;
}

// Glow de foco SEM blur de sombra (caríssimo no nx.js): retângulos
// arredondados alfa empilhados, visual equivalente ao brilho aprovado.
const FOCUS_GLOW_FILLS = Object.freeze([
  'rgba(250, 204, 21, 0.05)',
  'rgba(250, 204, 21, 0.09)',
  'rgba(250, 204, 21, 0.15)',
]);

export function drawFocusGlowRect(ctx, x, y, w, h, r = 14, spread = 12) {
  if (economyRenderMode) {
    drawRoundedRect(ctx, x - 6, y - 6, w + 12, h + 12, r + 6, FOCUS_GLOW_FILLS[1], null, 0);
    return;
  }
  for (let i = 0; i < FOCUS_GLOW_FILLS.length; i++) {
    const pad = spread - (spread / FOCUS_GLOW_FILLS.length) * i;
    drawRoundedRect(
      ctx,
      x - pad,
      y - pad,
      w + pad * 2,
      h + pad * 2,
      r + pad,
      FOCUS_GLOW_FILLS[i],
      null,
      0,
    );
  }
}

export function drawFocusGlowCircle(ctx, cx, cy, radius, spread = 10) {
  if (economyRenderMode) {
    ctx.beginPath();
    ctx.arc(cx, cy, radius + 6, 0, Math.PI * 2);
    ctx.fillStyle = FOCUS_GLOW_FILLS[1];
    ctx.fill();
    return;
  }
  for (let i = 0; i < FOCUS_GLOW_FILLS.length; i++) {
    const pad = spread - (spread / FOCUS_GLOW_FILLS.length) * i;
    ctx.beginPath();
    ctx.arc(cx, cy, radius + pad, 0, Math.PI * 2);
    ctx.fillStyle = FOCUS_GLOW_FILLS[i];
    ctx.fill();
  }
}

// Parte ESTÁTICA do fundo (gradientes + faixa diagonal). Os dots animados
// ficam fora daqui e são desenhados por frame sobre o fundo.
// v1.1.2: gradientes em cache (objetos reutilizados entre frames) para o
// modo direto no Switch não criar gradiente novo a cada desenho.
function paintStaticBackground(ctx, highQuality) {
  if (economyRenderMode) {
    // Fundo chapado: 1 fillRect solido, sem gradiente/dot/faixa diagonal.
    ctx.fillStyle = '#070B14';
    ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);
    return;
  }
  // Rich midnight obsidian gradient (no generic wireframe grid)
  const bgGrad = cachedLinearGradient(ctx, 'bg|main', 0, 0, 0, THEME.HEIGHT, [
    [0, '#070B14'],
    [0.55, '#05070D'],
    [1, '#090D18'],
  ]);
  ctx.fillStyle = bgGrad;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  // Subtle stage atmospheric lighting (Resistance Cyan Left / Spy Crimson Right)
  const gLeft = cachedRadialGradient(ctx, 'bg|left', 160, 110, 20, 420, [
    [0, 'rgba(14, 165, 233, 0.13)'],
    [1, 'rgba(14, 165, 233, 0)'],
  ]);
  ctx.fillStyle = gLeft;
  ctx.fillRect(0, 0, 620, 480);

  const gRight = cachedRadialGradient(ctx, 'bg|right', 1120, 110, 20, 420, [
    [0, 'rgba(239, 68, 68, 0.13)'],
    [1, 'rgba(239, 68, 68, 0)'],
  ]);
  ctx.fillStyle = gRight;
  ctx.fillRect(660, 0, 620, 480);

  // Diagonal espionage spotlight band (very subtle depth)
  if (highQuality) {
    ctx.fillStyle = 'rgba(255, 255, 255, 0.014)';
    ctx.beginPath();
    ctx.moveTo(460, 0);
    ctx.lineTo(840, 0);
    ctx.lineTo(620, THEME.HEIGHT);
    ctx.lineTo(240, THEME.HEIGHT);
    ctx.closePath();
    ctx.fill();
  }
}

const backgroundBitmapCache = new Map();

// v1.1.2 (anti-vazamento no Switch): no console o fundo é pintado DIRETO
// (gradientes em cache + fillRect), sem canvas offscreen de 1280x720 e sem
// drawImage de tela cheia por frame. O log real da v1.1.1 mostrou o heap
// nativo crescendo ~70 MiB por frame desenhado; a superfície offscreen e a
// cópia de tela cheia são as maiores alocações nativas por frame e objetos
// nativos mortos só são liberados quando o GC do V8 roda. No preview web o
// bitmap pré-renderizado continua (rápido e sem esse problema).
let backgroundDirectMode = false;

export function setBackgroundDirectMode(enabled) {
  backgroundDirectMode = !!enabled;
}

export function isBackgroundDirectMode() {
  return backgroundDirectMode;
}

export function clearBackgroundCache() {
  backgroundBitmapCache.clear();
}

function createOffscreenCanvas(width, height) {
  try {
    if (typeof OffscreenCanvas !== 'undefined') {
      return new OffscreenCanvas(width, height);
    }
  } catch {
    // Cai para a próxima opção.
  }
  try {
    if (typeof document !== 'undefined' && document.createElement) {
      const canvas = document.createElement('canvas');
      canvas.width = width;
      canvas.height = height;
      return canvas;
    }
  } catch {
    // Sem canvas offscreen: desenha direto, como antes.
  }
  return null;
}

export function drawBackground(ctx, animator, highQuality = true) {
  if (backgroundDirectMode) {
    backgroundStats.directPaints++;
    paintStaticBackground(ctx, highQuality);
    if (!economyRenderMode && highQuality && animator && animator.ambientDots) {
      drawAmbientDots(ctx, animator.ambientDots);
    }
    return;
  }
  const cacheKey = `${THEME.WIDTH}x${THEME.HEIGHT}|${highQuality ? 'hq' : 'lq'}`;
  let bitmap = backgroundBitmapCache.get(cacheKey);
  if (bitmap === undefined) {
    bitmap = null;
    const offscreen = createOffscreenCanvas(THEME.WIDTH, THEME.HEIGHT);
    if (offscreen) backgroundStats.offscreenCreated++;
    if (offscreen && typeof offscreen.getContext === 'function') {
      try {
        const offCtx = offscreen.getContext('2d');
        if (offCtx) {
          paintStaticBackground(offCtx, highQuality);
          bitmap = offscreen;
        }
      } catch {
        bitmap = null;
      }
    }
    // Guarda até o null: se não há offscreen, não tenta criar de novo
    // a cada frame. clearBackgroundCache() força nova tentativa.
    backgroundBitmapCache.set(cacheKey, bitmap);
  }

  if (bitmap) {
    try {
      backgroundStats.bitmapDraws++;
      ctx.drawImage(bitmap, 0, 0);
    } catch {
      // Plataforma aceitou criar o offscreen mas não desenhar dele:
      // invalida o cache e volta ao desenho direto, sem quebrar o frame.
      backgroundBitmapCache.set(cacheKey, null);
      backgroundStats.directPaints++;
      paintStaticBackground(ctx, highQuality);
    }
  } else {
    backgroundStats.directPaints++;
    paintStaticBackground(ctx, highQuality);
  }

  if (highQuality && animator && animator.ambientDots) {
    drawAmbientDots(ctx, animator.ambientDots);
  }
}

// v1.1.3: dots ambientes em 1 path por cor (2 fills) em vez de 20
// beginPath/arc/fill por frame — menos objetos nativos mortos por desenho.
function drawAmbientDots(ctx, dots) {
  // As cores alternam dot a dot, então são duas passadas (uma por cor).
  for (let pass = 0; pass < 2; pass++) {
    let started = false;
    for (let i = pass; i < dots.length; i += 2) {
      const dot = dots[i];
      if (!started) {
        started = true;
        ctx.fillStyle = dot.color;
        ctx.beginPath();
      }
      ctx.moveTo(dot.x + dot.r, dot.y);
      ctx.arc(dot.x, dot.y, dot.r, 0, Math.PI * 2);
    }
    if (started) ctx.fill();
  }
}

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

  const headerGrad = economyRenderMode ? '#0D1524' : cachedLinearGradient(ctx, `hud|${y}|${h}`, 0, y, 0, y + h, [
    [0, '#101828'],
    [1, '#0A0F1A'],
  ]);
  drawRoundedRect(ctx, safe.left, y, safe.width, h, 16, headerGrad, THEME.COLORS.cardBorder, 2);

  // Subtle top highlight rim
  ctx.fillStyle = THEME.COLORS.cardRim;
  ctx.fillRect(safe.left + 16, y + 1, safe.width - 32, 1.5);

  // Left score: Resistance
  drawRoundedRect(ctx, safe.left + 16, y + 12, 214, 54, 12, THEME.COLORS.resistanceDeep, THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.commander;
  setFont(ctx, displayFont(14, '800'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText('RESISTÊNCIA', safe.left + 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(32, '900'));
  ctx.textAlign = 'right';
  ctx.fillText(String(gameState.resistanceScore), safe.left + 212, y + 40);

  // Right score: Spies
  const rightBoxX = safe.right - 230;
  drawRoundedRect(ctx, rightBoxX, y + 12, 214, 54, 12, THEME.COLORS.spyDeep, THEME.COLORS.spy, 2);
  ctx.fillStyle = '#FCA5A5';
  setFont(ctx, displayFont(14, '800'));
  ctx.textAlign = 'right';
  ctx.fillText('ESPIÕES', safe.right - 30, y + 39);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(32, '900'));
  ctx.textAlign = 'left';
  ctx.fillText(String(gameState.spyScore), rightBoxX + 18, y + 40);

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

    let fill = '#1A2436';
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

    if (isCurrent) {
      drawFocusGlowCircle(ctx, mx, medY, rad, 10);
    }
    ctx.beginPath();
    ctx.arc(mx, medY, rad, 0, Math.PI * 2);
    ctx.fillStyle = fill;
    ctx.fill();
    ctx.lineWidth = isCurrent ? 3.5 : 2.5;
    ctx.strokeStyle = stroke;
    ctx.stroke();

    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(22, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(String(tableRow.missions[i]), mx, medY + 1);

    if (tableRow.failsRequired[i] >= 2) {
      drawRoundedRect(ctx, mx - 46, y + 3, 92, 16, 5, '#7C2D12', '#F97316', 1.5);
      ctx.fillStyle = '#FFEDD5';
      setFont(ctx, font(9, '800'));
      ctx.fillText('2 SABOTAGENS', mx, y + 11);
    }
  }

  // Bottom sub-bar inside header: Rejections Track + Mode + Discussion Timer
  const trackY = y + 90;
  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, font(12, '700'));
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
  setFont(ctx, displayFont(14, '700'));
  ctx.textAlign = 'center';
  ctx.fillText(`${modeText}  •  MISSÃO ${gameState.missionIndex + 1} DE 5`, centerX, trackY);

  if (timerState && timerState.enabled) {
    const secs = Math.max(0, Math.ceil(timerState.remaining));
    const mm = String(Math.floor(secs / 60)).padStart(2, '0');
    const ss = String(secs % 60).padStart(2, '0');
    const urgent = secs <= 15 && secs > 0;
    const pillColor = timerState.paused ? '#1F2937' : urgent ? '#7F1D1D' : '#0F172A';
    const borderColor = timerState.paused ? '#64748B' : urgent ? '#EF4444' : '#38BDF8';
    drawRoundedRect(ctx, safe.right - 224, y + 76, 208, 28, 8, pillColor, borderColor, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(14, '800'));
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
    voteState = null,
    revealRole = false,
    targetable = true,
    crosshair = false,
    missionTrail = null, // Array(5) of null | 'RESISTANCE' | 'SPY'
    padBadge = null, // e.g. 'P1'..'P8' when multi-controller active
    highQuality = true,
  } = opts;

  ctx.save();
  const cx = rect.x + rect.w / 2;
  const cy = rect.y + rect.h / 2;
  const scale = focused ? 1.035 : 1.0;
  ctx.translate(cx, cy);
  ctx.scale(scale, scale);
  ctx.translate(-cx, -cy);

  if (!targetable) ctx.globalAlpha = 0.42;

  // Elevated layered card fill (gradiente em cache por y/h/variante:
  // os 10 cards da grade reutilizam os mesmos objetos entre frames)
  let cardVariant = 'normal';
  if (revealRole && player.role && ROLE_META[player.role]) {
    cardVariant = player.faction === FACTIONS.SPY ? 'spy' : 'resistance';
  } else if (focused) {
    cardVariant = 'focused';
  }
  const cardStops = CARD_GRADIENT_STOPS[cardVariant];
  const cardSolid = { normal: '#141E30', focused: '#18253D', spy: '#3A0D16', resistance: '#0A2947' }[cardVariant];
  const cardGrad = economyRenderMode ? cardSolid : cachedLinearGradient(
    ctx,
    `card|${rect.y}|${rect.h}|${cardVariant}`,
    0,
    rect.y,
    0,
    rect.y + rect.h,
    cardStops,
  );

  let stroke = focused ? THEME.COLORS.focus : selected ? THEME.COLORS.resistance : isLeader ? 'rgba(250, 204, 21, 0.55)' : THEME.COLORS.cardBorder;
  let lw = focused ? 3.5 : selected ? 3 : isLeader ? 2.5 : 1.5;

  if (voteState === true) {
    stroke = focused ? THEME.COLORS.focus : THEME.COLORS.approve;
    lw = focused ? 3.5 : 2.5;
  } else if (voteState === false) {
    stroke = focused ? THEME.COLORS.focus : THEME.COLORS.reject;
    lw = focused ? 3.5 : 2.5;
  }
  if (revealRole && player.role && ROLE_META[player.role] && !focused) {
    stroke = ROLE_META[player.role].color;
  }

  if (focused && highQuality) {
    drawFocusGlowRect(ctx, rect.x, rect.y, rect.w, rect.h, 14, 12);
  }
  drawRoundedRect(ctx, rect.x, rect.y, rect.w, rect.h, 14, cardGrad, stroke, lw);

  // Radiant golden top bar when this player is the Leader nominating
  if (isLeader) {
    drawRoundedRect(ctx, rect.x + 2, rect.y + 2, rect.w - 4, 6, 4, THEME.COLORS.focus, null, 0);
  } else {
    ctx.fillStyle = THEME.COLORS.cardRim;
    ctx.fillRect(rect.x + 14, rect.y + 1, rect.w - 28, 1.5);
  }

  // Avatar circle or Role sprite
  const avatarColor = THEME.AVATAR_COLORS[player.id % THEME.AVATAR_COLORS.length];
  const avY = rect.y + 66;
  if (revealRole && player.role && sprites) {
    sprites.draw(ctx, ROLE_META[player.role].spriteKey, cx - 32, avY - 32, 64);
  } else {
    ctx.beginPath();
    ctx.arc(cx, avY, 29, 0, Math.PI * 2);
    ctx.fillStyle = avatarColor;
    ctx.fill();
    ctx.lineWidth = 3;
    ctx.strokeStyle = isLeader ? THEME.COLORS.focus : 'rgba(255,255,255,0.22)';
    ctx.stroke();

    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(26, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    const initial = (player.name || '?').trim().charAt(0).toUpperCase();
    ctx.fillText(initial, cx, avY + 1);
  }

  // Bot or Controller Pad badge (P1..P8)
  if (player.isBot) {
    drawRoundedRect(ctx, rect.x + 10, rect.y + 12, 42, 20, 6, '#1E293B', '#64748B', 1.5);
    ctx.fillStyle = '#CBD5E1';
    setFont(ctx, font(10, '800'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('CPU', rect.x + 31, rect.y + 22);
  } else if (padBadge) {
    drawRoundedRect(ctx, rect.x + 10, rect.y + 12, 40, 20, 6, '#0F2A44', THEME.COLORS.commander, 1.5);
    ctx.fillStyle = THEME.COLORS.commander;
    setFont(ctx, font(10, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(padBadge, rect.x + 30, rect.y + 22);
  }

  // Leader Crown & "CONVOCA" badge
  if (isLeader) {
    if (sprites) {
      sprites.draw(ctx, 'leader_crown', cx - 16, rect.y + 8, 32);
    }
    drawRoundedRect(ctx, cx - 44, rect.y + 34, 88, 17, 5, '#422006', THEME.COLORS.focus, 1.5);
    ctx.fillStyle = THEME.COLORS.focus;
    setFont(ctx, font(10, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('LÍDER', cx, rect.y + 43);
  }

  // Last vote badge (top right)
  if (player.lastVote !== null && voteState === null && !revealRole) {
    const vColor = player.lastVote ? THEME.COLORS.approve : THEME.COLORS.reject;
    ctx.beginPath();
    ctx.arc(rect.x + rect.w - 20, rect.y + 22, 12, 0, Math.PI * 2);
    ctx.fillStyle = vColor;
    ctx.fill();
    ctx.fillStyle = '#05070C';
    setFont(ctx, font(13, '900'));
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(player.lastVote ? '✓' : '✕', rect.x + rect.w - 20, rect.y + 23);
  }

  // Player Name
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(21, '800'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  const displayName = (player.name || '').length > 12 ? `${player.name.slice(0, 11)}…` : player.name;
  ctx.fillText(displayName, cx, rect.y + 116);

  // Visual 5-Mission Participation Trail (M1..M5) — zero numbers/percentages, instant visual deduction!
  if (Array.isArray(missionTrail) && !revealRole) {
    const pillW = 24;
    const pillGap = 5;
    const totalW = 5 * pillW + 4 * pillGap;
    const startX = cx - totalW / 2;
    const trailY = rect.y + 135;

    for (let m = 0; m < 5; m++) {
      const outcome = missionTrail[m];
      const px = startX + m * (pillW + pillGap);
      let fill = '#0C1320';
      let border = '#243247';
      let txt = '#475569';
      if (outcome === FACTIONS.RESISTANCE) {
        fill = THEME.COLORS.resistance;
        border = '#BAE6FD';
        txt = '#05070C';
      } else if (outcome === FACTIONS.SPY) {
        fill = THEME.COLORS.spy;
        border = '#FECACA';
        txt = '#FFFFFF';
      }
      drawRoundedRect(ctx, px, trailY, pillW, 18, 5, fill, border, 1.2);
      ctx.fillStyle = txt;
      setFont(ctx, font(10, '900'));
      ctx.fillText(`M${m + 1}`, px + pillW / 2, trailY + 9.5);
    }
  }

  // Bottom status tag (selected on mission / active vote / revealed role)
  if (revealRole && player.role && ROLE_META[player.role]) {
    const meta = ROLE_META[player.role];
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, 'rgba(5,7,12,0.75)', meta.color, 1.5);
    ctx.fillStyle = meta.color;
    setFont(ctx, displayFont(13, '800'));
    ctx.fillText(meta.shortName.toUpperCase(), cx, rect.y + rect.h - 24);
  } else if (voteState !== null) {
    const bg = voteState ? '#14532D' : '#7F1D1D';
    const fg = voteState ? '#86EFAC' : '#FCA5A5';
    const label = voteState ? '✓ APROVAR' : '✕ REJEITAR';
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, bg, fg, 1.5);
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, displayFont(13, '800'));
    ctx.fillText(label, cx, rect.y + rect.h - 24);
  } else if (selected) {
    drawRoundedRect(ctx, rect.x + 12, rect.y + rect.h - 38, rect.w - 24, 28, 8, THEME.COLORS.resistance, '#BAE6FD', 1.5);
    ctx.fillStyle = '#05070C';
    setFont(ctx, displayFont(13, '900'));
    ctx.fillText('★ NA MISSÃO', cx, rect.y + rect.h - 24);
  }

  // Assassination crosshair overlay
  if (crosshair && focused && sprites) {
    const pulse = 1 + Math.sin((animator?.time || 0) * 8) * 0.08;
    const sz = 54 * pulse;
    sprites.draw(ctx, 'assassin_crosshair', cx - sz / 2, avY - sz / 2, sz);
  }

  ctx.restore();
}

// v1.1.3: largura dos rotulos da barra em cache (measureText repetido
// por frame e suspeito no vazamento nativo; rotulo igual, largura igual).
const controlBarTextWidthCache = new Map();

export function drawControlBar(ctx, hints = []) {
  const safe = THEME.SAFE;
  const barY = 626;
  const barH = 54;
  const grad = economyRenderMode ? '#0C1320' : cachedLinearGradient(ctx, `bar|${barY}|${barH}`, 0, barY, 0, barY + barH, [
    [0, '#101828'],
    [1, '#080C15'],
  ]);
  drawRoundedRect(ctx, safe.left, barY, safe.width, barH, 14, grad, THEME.COLORS.cardBorder, 2);

  ctx.fillStyle = THEME.COLORS.cardRim;
  ctx.fillRect(safe.left + 16, barY + 1, safe.width - 32, 1.5);

  let cursorX = safe.left + 20;
  const cy = barY + barH / 2;

  ctx.textBaseline = 'middle';
  for (const item of hints) {
    const btnText = String(item.button || '');
    const pillW = Math.max(30, btnText.length * 9.5 + 16);
    const pillColor = btnText === 'A'
      ? '#0EA5E9'
      : btnText === 'B'
        ? '#EF4444'
        : btnText === '+'
          ? '#22C55E'
          : btnText === 'Y'
            ? '#FACC15'
            : btnText === 'X'
              ? '#A855F7'
              : '#1E293B';

    drawRoundedRect(ctx, cursorX, cy - 14, pillW, 28, 14, pillColor, 'rgba(255,255,255,0.28)', 1.5);
    ctx.fillStyle = ['Y', '+', 'A'].includes(btnText) ? '#05070C' : '#F8FAFC';
    setFont(ctx, displayFont(13, '900'));
    ctx.textAlign = 'center';
    ctx.fillText(btnText, cursorX + pillW / 2, cy + 0.5);

    cursorX += pillW + 8;
    ctx.fillStyle = THEME.COLORS.textPrimary;
    setFont(ctx, font(14, '700'));
    ctx.textAlign = 'left';
    ctx.fillText(item.label, cursorX, cy + 0.5);

    let textW = controlBarTextWidthCache.get(item.label);
    if (textW === undefined) {
      textW = ((ctx.measureText(item.label) || {}).width || item.label.length * 8);
      if (controlBarTextWidthCache.size >= 64) controlBarTextWidthCache.clear();
      controlBarTextWidthCache.set(item.label, textW);
    }
    cursorX += textW + 20;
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
  setFont(ctx, displayFont(30, '900'));
  ctx.textAlign = 'center';
  ctx.textBaseline = 'middle';
  ctx.fillText('A', cx, cy);

  if (label) {
    ctx.fillStyle = color;
    setFont(ctx, font(18, '700'));
    ctx.fillText(label, cx, cy + radius + 30);
  }
  ctx.restore();
}

export function drawVirtualKeyboard(ctx, kbState, hitBoxes = null, onKeyTap = null) {
  ctx.save();
  ctx.fillStyle = THEME.COLORS.overlayBg;
  ctx.fillRect(0, 0, THEME.WIDTH, THEME.HEIGHT);

  const isIpMode = kbState.mode === 'UPDATE_URL';
  const rows = isIpMode ? IP_KB_ROWS : VIRTUAL_KB_ROWS;
  const maxLen = isIpMode ? 32 : 14;
  const panelW = 860;
  const panelH = isIpMode ? 360 : 470;
  const px = (THEME.WIDTH - panelW) / 2;
  const py = (THEME.HEIGHT - panelH) / 2 - 12;

  drawRoundedRect(ctx, px, py, panelW, panelH, 18, '#0F172A', THEME.COLORS.focus, 3);

  ctx.fillStyle = THEME.COLORS.textSecondary;
  setFont(ctx, displayFont(16, '800'));
  ctx.textAlign = 'left';
  ctx.textBaseline = 'middle';
  ctx.fillText(
    isIpMode ? 'IP DO COMPUTADOR (EX: 192.168.1.25:8787)' : `EDITAR NOME: ${kbState.targetName || ''}`,
    px + 30,
    py + 34,
  );

  drawRoundedRect(ctx, px + 30, py + 58, panelW - 60, 56, 12, '#05070C', THEME.COLORS.resistance, 2);
  ctx.fillStyle = THEME.COLORS.textPrimary;
  setFont(ctx, displayFont(28, '800'));
  ctx.fillText(`${kbState.value || ''}_`, px + 48, py + 87);

  ctx.fillStyle = THEME.COLORS.textMuted;
  setFont(ctx, font(14, '600'));
  ctx.textAlign = 'right';
  ctx.fillText(`${(kbState.value || '').length}/${maxLen}`, px + panelW - 44, py + 87);

  const startY = py + 134;
  const rowH = 56;
  const gap = 8;

  for (let r = 0; r < rows.length; r++) {
    const row = rows[r];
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
      setFont(ctx, displayFont(keyLabel.length > 2 ? 15 : 22, '800'));
      ctx.textAlign = 'center';
      ctx.textBaseline = 'middle';
      ctx.fillText(keyLabel, kx + keyW / 2, ky + rowH / 2 + 1);
      if (hitBoxes && onKeyTap) {
        hitBoxes.push({ x: kx, y: ky, w: keyW, h: rowH, onTap: () => onKeyTap(r, c, keyLabel) });
      }
    }
  }

  ctx.restore();
}
