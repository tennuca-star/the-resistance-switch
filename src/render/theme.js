export const THEME = Object.freeze({
  WIDTH: 1280,
  HEIGHT: 720,
  SAFE: Object.freeze({
    left: 64,
    right: 1216,
    top: 36,
    bottom: 684,
    width: 1152,
    height: 648,
  }),
  COLORS: Object.freeze({
    bg: '#060911',
    bgElevated: '#0C1220',
    headerBg: '#0B111E',
    cardBg: '#121A2A',
    cardBgTop: '#182236',
    cardBgHover: '#19263D',
    cardBorder: '#243247',
    cardRim: 'rgba(255, 255, 255, 0.08)',
    focus: '#FACC15',
    focusGlow: 'rgba(250, 204, 21, 0.36)',
    resistance: '#0EA5E9',
    resistanceDeep: '#092B47',
    commander: '#38BDF8',
    bodyguard: '#14B8A6',
    spy: '#EF4444',
    spyDeep: '#3E0B14',
    assassin: '#F43F5E',
    falseCommander: '#A855F7',
    deepCover: '#F97316',
    blindSpy: '#EC4899',
    approve: '#22C55E',
    reject: '#EF4444',
    textPrimary: '#F8FAFC',
    textSecondary: '#94A3B8',
    textMuted: '#64748B',
    overlayBg: 'rgba(5, 8, 15, 0.92)',
  }),
  AVATAR_COLORS: Object.freeze([
    '#38BDF8', '#F472B6', '#34D399', '#FBBF24', '#A78BFA',
    '#FB7185', '#2DD4BF', '#FB923C', '#818CF8', '#A3E635',
  ]),
  // Famílias curtas de propósito: no Switch nenhuma fonte nomeada longa
  // existe e o parser de fonte roda a cada atribuição de ctx.font.
  // "Bahnschrift" mantém o visual aprovado no preview web; no console
  // cai direto no sans-serif do sistema.
  DISPLAY_FONT: '"Bahnschrift", sans-serif',
  FONT_FAMILY: 'sans-serif',
});

// Cache das strings de fonte por peso+tamanho: sem isso cada frame
// recriava ~100 strings idênticas (85-102x/frame medido na auditoria).
const fontStringCache = new Map();
const displayFontStringCache = new Map();

export function font(size, weight = '700') {
  const key = `${weight}|${size}`;
  let cached = fontStringCache.get(key);
  if (cached === undefined) {
    cached = `${weight} ${size}px ${THEME.FONT_FAMILY}`;
    fontStringCache.set(key, cached);
  }
  return cached;
}

// v1.1.3 (log real v1.1.2): cada frame desenhado somava ~70MiB ao arena
// nativo e GC nao devolvia. Suspeito: "Bahnschrift" nao existe no Switch e
// o fallback de fonte pode recriar typeface/cache a cada fillText. No
// console a fonte de display vira so sans-serif (a do sistema); o preview
// web mantem Bahnschrift e o visual aprovado.
let displayFontFamily = THEME.DISPLAY_FONT;
export function setSwitchFontMode(enabled) {
  displayFontFamily = enabled ? THEME.FONT_FAMILY : THEME.DISPLAY_FONT;
  displayFontStringCache.clear();
}
export function getDisplayFontFamily() {
  return displayFontFamily;
}

export function displayFont(size, weight = '800') {
  const key = `${weight}|${size}`;
  let cached = displayFontStringCache.get(key);
  if (cached === undefined) {
    cached = `${weight} ${size}px ${displayFontFamily}`;
    displayFontStringCache.set(key, cached);
  }
  return cached;
}

// v1.1.4: atribuir ctx.font reparseia a string e pode recriar typeface no
// motor nativo; textos seguidos com a mesma fonte nao reatribuem. WeakMap
// por ctx (tela + canvases do cache) sem vazar referencia.
const lastFontByCtx = new WeakMap();
export function setFont(ctx, value) {
  if (!ctx) return;
  if (lastFontByCtx.get(ctx) === value) return;
  lastFontByCtx.set(ctx, value);
  ctx.font = value;
}
