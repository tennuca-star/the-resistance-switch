import { ResistanceApp } from '../app.js';

const SAVE_PATH = 'sdmc:/switch/the-resistance-save.json';

let isDocked = typeof screen !== 'undefined' && screen.mode === 'docked';
if (typeof addEventListener === 'function') {
  addEventListener('screenmodechange', () => {
    isDocked = typeof screen !== 'undefined' && screen.mode === 'docked';
  });
}

const platform = {
  isDocked: () => isDocked,
  loadStorage: () => {
    try {
      if (typeof Switch !== 'undefined' && Switch.readFileSync) {
        const raw = Switch.readFileSync(SAVE_PATH);
        if (raw) {
          const text = new TextDecoder().decode(raw);
          return JSON.parse(text);
        }
      }
    } catch {
      // First launch or no save file yet.
    }
    return null;
  },
  saveStorage: (data) => {
    try {
      if (typeof Switch !== 'undefined' && Switch.writeFileSync) {
        Switch.writeFileSync(SAVE_PATH, JSON.stringify(data));
      }
    } catch {
      // Ignore write failures in read-only or sandboxed environments.
    }
  },
  writeBinary: (filePath, uint8Array) => {
    if (typeof Switch === 'undefined' || !Switch.writeFileSync) {
      throw new Error('Switch filesystem indisponível.');
    }
    Switch.writeFileSync(filePath, uint8Array);
  },
  spriteBaseUrl: 'romfs:/sprites',
  embeddedSprites: null,
};

const ctx = screen.getContext('2d');
const app = new ResistanceApp({ platform });
app.init();

if (typeof addEventListener === 'function') {
  addEventListener('touchstart', (e) => {
    const touch = e.touches && e.touches[0];
    if (!touch) return;
    const cx = (touch.clientX / (screen.width || 1280)) * 1280;
    const cy = (touch.clientY / (screen.height || 720)) * 720;
    app.handlePointerTap(cx, cy);
  });
}

let lastTs = performance.now();

function loop(now) {
  const dt = (now - lastTs) / 1000;
  lastTs = now;
  const pads = typeof navigator !== 'undefined' && navigator.getGamepads
    ? Array.from(navigator.getGamepads())
    : [];
  app.update(dt, pads);
  const sx = (screen.width || 1280) / 1280;
  const sy = (screen.height || 720) / 720;
  ctx.save();
  ctx.scale(sx, sy);
  app.render(ctx);
  ctx.restore();
  requestAnimationFrame(loop);
}

requestAnimationFrame(loop);
