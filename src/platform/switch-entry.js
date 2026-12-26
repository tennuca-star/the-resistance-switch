import { ResistanceApp } from '../app.js';
import { APP_VERSION } from './updater.js';
import { DiagnosticLog, DIAG_LOG_PATH, formatDiagHeader } from './diagnostics.js';

const SAVE_PATH = 'sdmc:/switch/the-resistance-save.json';
const ERROR_LOG_PATH = 'sdmc:/switch/the-resistance-erro.log';
const MAX_CONSECUTIVE_RENDER_ERRORS = 120;

let isDocked = typeof screen !== 'undefined' && screen.mode === 'docked';
if (typeof addEventListener === 'function') {
  addEventListener('screenmodechange', () => {
    isDocked = typeof screen !== 'undefined' && screen.mode === 'docked';
  });
}

// Caminho real do .nro aberto (o que o atalho/forwarder executa).
// Switch.argv[0] no nx.js; null fora do Switch ou se não for .nro.
function detectNroPath() {
  try {
    if (typeof Switch !== 'undefined' && Array.isArray(Switch.argv)) {
      const argv0 = Switch.argv[0];
      if (typeof argv0 === 'string' && /\.nro$/i.test(argv0)) {
        return argv0;
      }
    }
  } catch {
    // Sem argv acessível: atualizador usa o caminho padrão.
  }
  return null;
}

function switchFsFn(names, label) {
  if (typeof Switch !== 'undefined') {
    for (const name of names) {
      if (typeof Switch[name] === 'function') return Switch[name].bind(Switch);
    }
  }
  throw new Error(`Switch.${label} indisponível neste ambiente.`);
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
  // --- Atualizador à prova de falha (temporário + backup + rename) ---
  nroPath: detectNroPath(),
  renameSync: (from, to) => {
    switchFsFn(['renameSync', 'rename'], 'renameSync')(from, to);
  },
  removeSync: (filePath) => {
    switchFsFn(['removeSync', 'unlinkSync', 'remove', 'unlink'], 'removeSync')(filePath);
  },
  // Retorna o tamanho em bytes, ou null se o arquivo não existe.
  // Lança erro claro só se a API de filesystem estiver indisponível.
  statSync: (filePath) => {
    const statFn = switchFsFn(['statSync', 'stat'], 'statSync');
    let info;
    try {
      info = statFn(filePath);
    } catch {
      return null;
    }
    if (info === null || info === undefined) return null;
    if (typeof info === 'number') return info;
    if (typeof info.size === 'number') return info.size;
    return null;
  },
  spriteBaseUrl: 'romfs:/sprites',
  embeddedSprites: null,
};

const ctx = screen.getContext('2d');
const app = new ResistanceApp({ platform });
app.init();

// Log automático de diagnóstico (pedido do dono): heartbeat no SD para
// descobrir onde o jogo congela/fecha. Novo a cada abertura, best-effort.
const diagLog = new DiagnosticLog({
  write: (typeof Switch !== 'undefined' && Switch.writeFileSync)
    ? (text) => Switch.writeFileSync(DIAG_LOG_PATH, text)
    : null,
  header: formatDiagHeader({
    version: APP_VERSION,
    docked: isDocked,
    nroPath: platform.nroPath,
    screenWidth: screen.width,
    screenHeight: screen.height,
  }),
});
let diagErrorCount = 0;
function diagMemoryText() {
  try {
    if (typeof Switch !== 'undefined' && typeof Switch.memoryUsage === 'function') {
      const m = Switch.memoryUsage();
      if (m && typeof m === 'object') {
        const parts = [];
        for (const key of ['heapUsed', 'heapTotal', 'externalMemory', 'nativeHeapUsed']) {
          if (typeof m[key] === 'number') parts.push(`${key}=${Math.round(m[key] / 1048576)}MiB`);
        }
        if (parts.length > 0) return parts.join(',');
      }
    }
  } catch {
    // Memória é opcional no log.
  }
  return null;
}
function diagTick() {
  try {
    const info = app.getDiagnostics();
    diagLog.tick(info.elapsedSeconds, { ...info, errors: diagErrorCount, memory: diagMemoryText() });
  } catch {
    // Diagnóstico nunca pode derrubar o loop.
  }
}
diagTick();

if (typeof addEventListener === 'function') {
  addEventListener('touchstart', (e) => {
    try {
      const touch = e.touches && e.touches[0];
      if (!touch) return;
      const cx = (touch.clientX / (screen.width || 1280)) * 1280;
      const cy = (touch.clientY / (screen.height || 720)) * 720;
      app.handlePointerTap(cx, cy);
    } catch (err) {
      logLoopErrorOnce('touch', err);
    }
  });
}

// ---------------------------------------------------------------------------
// Loop blindado: um erro em update/render NUNCA mata o jogo (antes, qualquer
// exceção impedia o reagendamento do rAF e a tela congelava/fechava).
// - try/catch separados em update e render; rAF sempre reagendado (finally).
// - Após 120 erros de render seguidos (~2s), para de renderizar mas mantém
//   update/input rodando (dá para sair pelo HOME sem travar o console).
// - Log de erro limitado a UMA escrita no SD para diagnóstico.
// ---------------------------------------------------------------------------
let errorLogWritten = false;
function logLoopErrorOnce(phase, err) {
  diagErrorCount++;
  try { diagLog.note(`erro em ${phase}: ${err && err.message ? err.message : err}`); } catch { /* best-effort */ }
  if (errorLogWritten) return;
  errorLogWritten = true;
  try {
    if (typeof Switch !== 'undefined' && Switch.writeFileSync) {
      const detail = err && err.stack ? String(err.stack) : String(err);
      Switch.writeFileSync(
        ERROR_LOG_PATH,
        `[the-resistance] erro em ${phase}\n${detail}\n`,
      );
    }
  } catch {
    // Log é best-effort: nunca pode derrubar o loop.
  }
}

let lastTs = performance.now();
let consecutiveRenderErrors = 0;
let renderDisabled = false;
// Teto de desenho de ~30 fps no Switch (decisão do dono, 26/12/2026):
// é um jogo de tabuleiro com pouca animação; desenhar a 60 fps só saturava
// o raster e travava o aparelho. O input/update continua a cada frame do
// rAF (controle responsivo) e as animações continuam existindo — só são
// desenhadas 30 vezes por segundo. Tolerância de 2ms para casar com o
// vsync de 60 Hz (frames em 0/16,7/33,3ms) sem pular para 20 fps.
const TARGET_RENDER_FPS = 30;
const RENDER_INTERVAL_MS = 1000 / TARGET_RENDER_FPS;
let lastRenderAt = -Infinity;

// Array de pads reutilizado entre frames (sem Array.from/filter por frame).
const padsBuffer = [];
function readPads() {
  try {
    if (typeof navigator === 'undefined' || !navigator.getGamepads) {
      padsBuffer.length = 0;
      return padsBuffer;
    }
    const raw = navigator.getGamepads();
    if (!raw) {
      padsBuffer.length = 0;
      return padsBuffer;
    }
    padsBuffer.length = raw.length;
    for (let i = 0; i < raw.length; i++) {
      padsBuffer[i] = raw[i];
    }
    return padsBuffer;
  } catch {
    padsBuffer.length = 0;
    return padsBuffer;
  }
}

let cachedScreenW = 0;
let cachedScreenH = 0;
let cachedScaleX = 1;
let cachedScaleY = 1;

function loop(now) {
  try {
    const rawDt = (now - lastTs) / 1000;
    lastTs = now;
    const dt = Number.isFinite(rawDt) ? Math.min(Math.max(rawDt, 0), 0.1) : 0.016;
    try {
      app.update(dt, readPads());
    } catch (err) {
      logLoopErrorOnce('update', err);
    }
    diagTick();

    if (!renderDisabled && now - lastRenderAt >= RENDER_INTERVAL_MS - 2) {
      lastRenderAt = now;
      const screenW = screen.width || 1280;
      const screenH = screen.height || 720;
      if (screenW !== cachedScreenW || screenH !== cachedScreenH) {
        cachedScreenW = screenW;
        cachedScreenH = screenH;
        cachedScaleX = screenW / 1280;
        cachedScaleY = screenH / 720;
      }
      try {
        ctx.save();
        try {
          ctx.scale(cachedScaleX, cachedScaleY);
          app.render(ctx);
        } finally {
          ctx.restore();
        }
        consecutiveRenderErrors = 0;
      } catch (err) {
        consecutiveRenderErrors++;
        logLoopErrorOnce('render', err);
        if (consecutiveRenderErrors >= MAX_CONSECUTIVE_RENDER_ERRORS) {
          renderDisabled = true;
        }
      }
    }
  } finally {
    requestAnimationFrame(loop);
  }
}

requestAnimationFrame(loop);
