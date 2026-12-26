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
  DISPLAY_FONT: '"Bahnschrift", "DIN Alternate", "Rajdhani", "Liberation Sans", "DejaVu Sans", system-ui, sans-serif',
  FONT_FAMILY: '"Segoe UI", "Inter", "Liberation Sans", "DejaVu Sans", system-ui, -apple-system, sans-serif',
});

export function font(size, weight = '700') {
  return `${weight} ${size}px ${THEME.FONT_FAMILY}`;
}

export function displayFont(size, weight = '800') {
  return `${weight} ${size}px ${THEME.DISPLAY_FONT}`;
}
