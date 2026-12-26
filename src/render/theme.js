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
    bg: '#05070C',
    bgGrid: '#0B1220',
    headerBg: '#0B0F1A',
    cardBg: '#111827',
    cardBgHover: '#172235',
    cardBorder: '#1F2937',
    focus: '#FACC15',
    focusGlow: 'rgba(250, 204, 21, 0.35)',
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
    textPrimary: '#F9FAFB',
    textSecondary: '#9CA3AF',
    textMuted: '#6B7280',
    overlayBg: 'rgba(5, 7, 12, 0.90)',
  }),
  AVATAR_COLORS: Object.freeze([
    '#38BDF8', '#F472B6', '#34D399', '#FBBF24', '#A78BFA',
    '#FB7185', '#2DD4BF', '#FB923C', '#818CF8', '#A3E635',
  ]),
  FONT_FAMILY: 'system-ui, -apple-system, "Segoe UI", Roboto, "Helvetica Neue", Arial, sans-serif',
});

export function font(size, weight = '700') {
  return `${weight} ${size}px ${THEME.FONT_FAMILY}`;
}
