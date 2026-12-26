import { ResistanceApp } from '../app.js';
import { APP_VERSION } from './updater.js';
import {
  DiagnosticLog,
  DIAG_LOG_PATH,
  MemoryGuard,
  formatDiagHeader,
  formatMemoryUsage,
} from './diagnostics.js';
import { setBackgroundDirectMode, setEconomyRenderMode, getBackgroundStats } from '../render/ui-components.js';
import { setSwitchFontMode } from '../render/theme.js';
import { ensureVersionedCache, ensureGameDirs, GAME_DIR, SAVE_PATH } from './cache-store.js';

// v1.1.2 anti-vazamento: fundo pintado direto no Switch (sem canvas
// offscreen 1280x720 nem drawImage de tela cheia por frame).
setBackgroundDirectMode(true);
// v1.1.3: sem familia de fonte inexistente no console (fallback por frame).
setSwitchFontMode(true);
// v1.1.4: render economico (fundo chapado, sem gradiente/glow empilhado)
// + cache de telas em bitmap: cada desenho completo acumulava dezenas de
// MiB permanentes; revisitar estado vira 1 drawImage + contador.
setEconomyRenderMode(true);

const bootStartedAt = performance.now();
function bootElapsedMs() {
  return performance.now() - bootStartedAt;
}

// v1.1.7: tudo dentro da pasta única (GAME_DIR) — save, log+erros,
// backup e cache. Os caminhos antigos soltos só são lidos para migrar
// e depois removidos, para não sobrar arquivo fora da pasta.
const LEGACY_SAVE_PATH = 'sdmc:/switch/the-resistance-save.json';
const LEGACY_LOG_PATHS = [
  'sdmc:/switch/the-resistance-diagnostico.log',
  'sdmc:/switch/the-resistance-erro.log',
];
const MAX_CONSECUTIVE_RENDER_ERRORS = 120;

function switchFs() {
  if (typeof Switch === 'undefined') return null;
  return {
    mkdirSync: typeof Switch.mkdirSync === 'function' ? Switch.mkdirSync.bind(Switch) : undefined,
    writeFileSync: typeof Switch.writeFileSync === 'function' ? Switch.writeFileSync.bind(Switch) : undefined,
    readFileSync: typeof Switch.readFileSync === 'function' ? Switch.readFileSync.bind(Switch) : undefined,
    removeSync: typeof Switch.removeSync === 'function'
      ? Switch.removeSync.bind(Switch)
      : (typeof Switch.unlinkSync === 'function' ? Switch.unlinkSync.bind(Switch) : undefined),
  };
}

// Pasta do jogo criada antes de qualquer escrita (log/save/cache).
ensureGameDirs(switchFs(), { version: APP_VERSION });
// Logs antigos soltos: removidos (o novo log único fica na pasta).
try {
  const fs = switchFs();
  if (fs && fs.removeSync) {
    for (const legacy of LEGACY_LOG_PATHS) {
      try { fs.removeSync(legacy); } catch { /* não existia */ }
    }
  }
} catch { /* best-effort */ }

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

let diagLogRef = null;
const platform = {
  isDocked: () => isDocked,
  // Detalhe do atualizador (tentativas/URL/erro) no log único.
  logNote: (text) => {
    try { if (diagLogRef) diagLogRef.note(String(text)); } catch { /* best-effort */ }
  },
  loadStorage: () => {
    try {
      if (typeof Switch !== 'undefined' && Switch.readFileSync) {
        let raw = null;
        try { raw = Switch.readFileSync(SAVE_PATH); } catch { raw = null; }
        if (!raw) {
          // Migração v1.1.7: save antigo solto em sdmc:/switch/ é lido,
          // gravado na pasta do jogo e o solto é removido.
          try { raw = Switch.readFileSync(LEGACY_SAVE_PATH); } catch { raw = null; }
          if (raw) {
            try {
              if (Switch.writeFileSync) Switch.writeFileSync(SAVE_PATH, raw);
              const fs = switchFs();
              if (fs && fs.removeSync) fs.removeSync(LEGACY_SAVE_PATH);
            } catch { /* mantém o antigo se a cópia falhar */ }
          }
        }
        if (raw) {
          const text = typeof raw === 'string' ? raw : new TextDecoder().decode(raw);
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
        ensureGameDirs(switchFs(), { version: APP_VERSION });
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
  // v1.1.4: sprites PNG desligados no console (decode + drawImage tambem
  // alocam nativo); icones vetoriais cobrem tudo.
  disableSprites: true,
  spriteBaseUrl: 'romfs:/sprites',
  embeddedSprites: null,
};

const ctx = screen.getContext('2d');

// Sistema coletado na abertura (v1.1.7, pedido do dono: adaptar o jogo
// ao aparelho dele). Só o que a API expõe; o resto 'desconhecido' —
// nunca inventar número de hardware.
function collectSystemInfo() {
  const info = {
    renderer: 'gpu', gpuCache: '32MiB', jit: 'off', heapLimit: '128MiB',
    regime: 'desconhecido', ramTotalMiB: null, ramLivreMiB: null,
    motor: 'nx.js (versao nao exposta)', controles: 'desconhecido',
    sdLivre: 'desconhecido',
  };
  try {
    if (typeof Switch !== 'undefined') {
      const version = Switch.version || Switch.nxjsVersion || Switch.runtimeVersion;
      if (version) info.motor = `nx.js ${version}`;
      if (typeof Switch.memoryUsage === 'function') {
        const m = Switch.memoryUsage();
        if (m && typeof m.nativeHeapTotal === 'number') {
          info.ramTotalMiB = m.nativeHeapTotal / 1048576;
          // Modo aplicação ~3GiB para o jogo; applet ~380MiB (docs nx.js).
          info.regime = info.ramTotalMiB > 1024
            ? 'aplicacao (inferido pela RAM)'
            : 'applet (inferido pela RAM)';
        }
        if (m && typeof m.nativeHeapFree === 'number' && typeof m.nativeHeapTotal === 'number'
          && typeof m.nativeHeapUsed === 'number') {
          info.ramLivreMiB = (m.nativeHeapTotal - m.nativeHeapUsed) / 1048576;
        }
      }
      for (const name of ['getFreeSpace', 'freeSpace', 'statvfsSync', 'getStorageInfo']) {
        if (typeof Switch[name] === 'function') {
          try {
            const value = Switch[name]('sdmc:/');
            if (typeof value === 'number' && Number.isFinite(value)) {
              info.sdLivre = `${Math.round(value / 1048576)}MiB`;
            } else if (value && typeof value.free === 'number') {
              info.sdLivre = `${Math.round(value.free / 1048576)}MiB`;
            }
          } catch { /* API existe mas não respondeu */ }
          break;
        }
      }
    }
  } catch { /* coleta é best-effort */ }
  try {
    if (typeof navigator !== 'undefined' && navigator.getGamepads) {
      const pads = navigator.getGamepads() || [];
      info.controles = Array.from(pads).filter(Boolean).length;
    }
  } catch { /* best-effort */ }
  return info;
}

// Log automático de diagnóstico (pedido do dono): heartbeat no SD para
// descobrir onde o jogo congela/fecha. Novo a cada abertura, best-effort.
// v1.1.2: criado ANTES do init para registrar o boot passo a passo.
// v1.1.7: arquivo único na pasta do jogo (log + erros + atualizador).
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
    system: collectSystemInfo(),
  }),
});
diagLogRef = diagLog;
let diagErrorCount = 0;
function diagMemoryUsage() {
  try {
    if (typeof Switch !== 'undefined' && typeof Switch.memoryUsage === 'function') {
      const m = Switch.memoryUsage();
      if (m && typeof m === 'object') return m;
    }
  } catch {
    // Memória é opcional no log.
  }
  return null;
}
function diagMemoryText() {
  return formatMemoryUsage(diagMemoryUsage());
}
diagLog.boot(bootElapsedMs(), 'entry iniciado, ctx obtido', diagMemoryText());
diagLog.boot(
  bootElapsedMs(),
  `gc exposto: ${typeof globalThis.gc === 'function' ? 'sim' : 'NAO'} | fundo chapado | fonte do sistema | tela parada nao redesenha | cache de telas: sim | sprites: vetoriais`,
  null,
);

const app = new ResistanceApp({ platform });
// v1.1.6: resolucao CHEIA 1280x720 (meia-resolucao borrou e foi
// rejeitada). v1.1.8: pool de 12 BASES (titulo + 5 abas + 3 setup +
// folga); foco e moldura pequena por cima, sem bitmap por foco —
// log v1.1.7: hit=288 delta=0, mas cada miss +~114MiB permanentes.
app.setScreenCacheEnabled(true, 12, 1);
if (app.sprites && typeof app.sprites.setVectorOnly === 'function') {
  app.sprites.setVectorOnly(true);
}
diagLog.boot(bootElapsedMs(), 'app criado (engine/input/audio/animator/sprites)', diagMemoryText());
app.init();
diagLog.boot(bootElapsedMs(), 'app.init concluido (save lido, sprites agendados p/ 2,5s)', diagMemoryText());

// Loading + cache versionado (v1.1.5, pedido do dono): tela simples
// desenhada uma vez, prepara os estados frequentes do menu e registra
// o cache em sdmc:/switch/the-resistance/cache/v<versao>/ (invalidado
// a cada atualizacao/tema). Depois disso navegar e so hit de cache.
try {
  ctx.fillStyle = '#0B1220';
  ctx.fillRect(0, 0, screen.width || 1280, screen.height || 720);
  ctx.fillStyle = '#FDE68A';
  ctx.font = '700 34px sans-serif';
  ctx.textAlign = 'center';
  ctx.fillText('THE RESISTANCE', (screen.width || 1280) / 2, (screen.height || 720) / 2 - 20);
  ctx.font = '400 22px sans-serif';
  ctx.fillStyle = '#CBD5E1';
  ctx.fillText('Carregando...', (screen.width || 1280) / 2, (screen.height || 720) / 2 + 24);
} catch { /* loading e cosmetico */ }
// v1.1.6: SEM pre-render no loading — cada desenho completo vazava
// dezenas de MiB, entao preparar 8 estados ja nascia com a sacola cheia.
// Estados sao guardados sob demanda na primeira visita; revisitar = hit.
const prewarmed = [];
const cacheInfo = ensureVersionedCache(
  switchFs(),
  { version: APP_VERSION, prewarmed, scale: 1 },
);
diagLog.boot(
  bootElapsedMs(),
  `loading concluido: cache base+foco sob demanda em resolucao cheia | cache=${cacheInfo.dir} reaproveitado=${cacheInfo.reused ? 'sim' : 'nao'}`,
  diagMemoryText(),
);

// Contadores de operações de desenho (v1.1.2): embrulha os métodos do ctx
// uma única vez para o log mostrar o que cada frame aloca nativamente.
const ctxOpStats = {
  drawImage: 0, fillText: 0, measureText: 0, beginPath: 0,
  fill: 0, stroke: 0, fillRect: 0, gradients: 0,
};
for (const method of ['drawImage', 'fillText', 'measureText', 'beginPath', 'fill', 'stroke', 'fillRect']) {
  const original = ctx[method];
  if (typeof original === 'function') {
    ctx[method] = function countedCtxOp(...args) {
      ctxOpStats[method]++;
      return original.apply(ctx, args);
    };
  }
}
for (const method of ['createLinearGradient', 'createRadialGradient']) {
  const original = ctx[method];
  if (typeof original === 'function') {
    ctx[method] = function countedGradient(...args) {
      ctxOpStats.gradients++;
      return original.apply(ctx, args);
    };
  }
}
function diagOpsText() {
  const bg = getBackgroundStats();
  const spr = app.sprites && app.sprites.stats ? app.sprites.stats : { imageDraws: 0, vectorDraws: 0 };
  return `img=${ctxOpStats.drawImage},txt=${ctxOpStats.fillText},medir=${ctxOpStats.measureText},`
    + `path=${ctxOpStats.beginPath},fill=${ctxOpStats.fill},stroke=${ctxOpStats.stroke},`
    + `rect=${ctxOpStats.fillRect},grad=${ctxOpStats.gradients},off=${bg.offscreenCreated},`
    + `fundoDireto=${bg.directPaints},fundoBitmap=${bg.bitmapDraws},`
    + `spriteImg=${spr.imageDraws},spriteVetor=${spr.vectorDraws}`;
}

// Guarda de memória (v1.1.2): GC forçado periódico + emergência.
// O log real mostrou ~700 MiB/s de heap nativo até OOM; objetos nativos
// mortos só caem quando o GC roda, então forçamos a coleta quando cresce.
const memoryGuard = new MemoryGuard();
let gcCount = 0;
let gcMsSum = 0;
let gcMsMax = 0;
let emergencyAnnounced = false;
// v1.1.3: mede a memória antes/depois de cada GC. Se gcLiberou ficar
// perto de zero no log, o GC não está liberando o heap nativo e a fonte
// é outra; se liberar bem, o heap fica estável em serra (sobe e cai).
function forceGc(nowMs, nativeBytes) {
  if (typeof globalThis.gc !== 'function') return false;
  try {
    const beforeBytes = (typeof nativeBytes === 'number' && Number.isFinite(nativeBytes))
      ? nativeBytes
      : null;
    const gcStartedAt = performance.now();
    globalThis.gc();
    const gcMs = performance.now() - gcStartedAt;
    gcCount++;
    gcMsSum += gcMs;
    if (gcMs > gcMsMax) gcMsMax = gcMs;
    const afterUsage = diagMemoryUsage();
    const afterBytes = afterUsage && typeof afterUsage.nativeHeapUsed === 'number'
      ? afterUsage.nativeHeapUsed
      : null;
    memoryGuard.markGc(nowMs, beforeBytes, afterBytes);
    if (gcCount <= 3 && beforeBytes !== null && afterBytes !== null) {
      diagLog.note(
        `gc#${gcCount} t=${Math.round(nowMs)}ms antes=${Math.round(beforeBytes / 1048576)}MiB `
        + `depois=${Math.round(afterBytes / 1048576)}MiB liberou=${memoryGuard.lastGcFreedMiB}MiB `
        + `duracao=${Math.round(gcMs)}ms`,
      );
    }
    return true;
  } catch {
    return false;
  }
}

// Tempo de frame (média/máx na janela desde o último heartbeat gravado).
let frameMsSum = 0;
let frameMsMax = 0;
let frameMsCount = 0;
let lastDiagSampleMs = -Infinity;
let lastHeartbeatFrames = 0;
let lastHeartbeatMs = 0;

function diagTick() {
  try {
    const nowMs = bootElapsedMs();
    if (nowMs - lastDiagSampleMs < 100) return;
    lastDiagSampleMs = nowMs;
    const usage = diagMemoryUsage();
    const nativeBytes = usage && typeof usage.nativeHeapUsed === 'number'
      ? usage.nativeHeapUsed
      : null;
    const guard = memoryGuard.sample(nowMs, nativeBytes);
    if (nativeBytes !== null) app.setDiagMemoryMiB(nativeBytes / 1048576);
    if (guard.shouldGc) forceGc(nowMs, nativeBytes);
    if (guard.emergency && !emergencyAnnounced) {
      emergencyAnnounced = true;
      app.setEmergencyMode(true);
      forceGc(nowMs, nativeBytes);
      diagLog.note(
        `EMERGENCIA DE MEMORIA ligada t=${Math.round(nowMs)}ms `
        + `nativeHeapUsed=${nativeBytes === null ? '?' : Math.round(nativeBytes / 1048576)}MiB `
        + `crescimento=${Math.round(guard.growthMiBPerSec)}MiB/s gc=${gcCount} `
        + '(desenho minimo: sem particulas/brilhos, sprites vetoriais)',
      );
    }
    const info = app.getDiagnostics();
    const windowMs = nowMs - lastHeartbeatMs;
    const fps = windowMs > 0 ? ((info.frames - lastHeartbeatFrames) / windowMs) * 1000 : 0;
    const wrote = diagLog.tickMs(nowMs, {
      ...info,
      errors: diagErrorCount,
      memory: formatMemoryUsage(usage),
      memoryDeltaMiBPerSec: guard.growthMiBPerSec,
      fps,
      frameMsAvg: frameMsCount > 0 ? frameMsSum / frameMsCount : 0,
      frameMsMax,
      gcCount,
      gcAvailable: typeof globalThis.gc === 'function',
      gcFreedMiB: memoryGuard.lastGcFreedMiB,
      gcMsAvg: gcCount > 0 ? gcMsSum / gcCount : 0,
      gcMsMax,
      ops: diagOpsText(),
    });
    if (wrote) {
      lastHeartbeatFrames = info.frames;
      lastHeartbeatMs = nowMs;
      frameMsSum = 0;
      frameMsMax = 0;
      frameMsCount = 0;
    }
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
// - Erros vão para o MESMO log único na pasta do jogo (v1.1.7).
// ---------------------------------------------------------------------------
function logLoopErrorOnce(phase, err) {
  diagErrorCount++;
  try {
    const stack = err && err.stack ? String(err.stack).split('\n').slice(0, 6).join('\n') : '';
    diagLog.note(`erro em ${phase}: ${err && err.message ? err.message : err}${stack ? `\n${stack}` : ''}`);
  } catch { /* best-effort: log nunca derruba o loop */ }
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
// Desenho sob demanda (v1.1.2): só redesenha quando a chave do frame muda
// (animação quantizada a 100ms; 250ms na emergência). Frame idêntico não
// aloca nada nativo — era ~70 MiB por frame repetido no log real.
let lastRenderedFrameKey = null;
let firstFrameLogged = false;
// Bissecao por camada (v1.1.4): nos primeiros desenhos e no primeiro de
// cada tela, amostra a memoria entre fundo/tela/overlay/diag para o log
// apontar qual camada acumula. Depois disso, so o heartbeat.
let drawCount = 0;
let lastFullRenders = 0;
let lastGcHitCount = 0;
const layerLoggedScreens = new Set();
function nativeHeapMiB() {
  const usage = diagMemoryUsage();
  return usage && typeof usage.nativeHeapUsed === 'number'
    ? usage.nativeHeapUsed / 1048576
    : null;
}
function fmtDeltaMiB(delta) {
  if (delta === null || !Number.isFinite(delta)) return '?';
  const rounded = Math.round(delta * 10) / 10;
  return `${rounded >= 0 ? '+' : ''}${rounded}MiB`;
}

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

    const frameKey = renderDisabled ? null : app.renderFrameKey();
    if (!renderDisabled && frameKey !== lastRenderedFrameKey
      && now - lastRenderAt >= RENDER_INTERVAL_MS - 2) {
      lastRenderAt = now;
      lastRenderedFrameKey = frameKey;
      const screenW = screen.width || 1280;
      const screenH = screen.height || 720;
      if (screenW !== cachedScreenW || screenH !== cachedScreenH) {
        cachedScreenW = screenW;
        cachedScreenH = screenH;
        cachedScaleX = screenW / 1280;
        cachedScaleY = screenH / 720;
      }
      const renderStartedAt = performance.now();
      drawCount++;
      const drawInfo = app.getDiagnostics();
      const screenName = drawInfo.overlay
        ? `${drawInfo.phase}+${drawInfo.overlay}`
        : drawInfo.phase;
      const wantLayers = drawCount <= 24 || !layerLoggedScreens.has(screenName);
      const drawStartMiB = wantLayers ? nativeHeapMiB() : null;
      let layerLastMiB = drawStartMiB;
      const layerParts = [];
      const renderHooks = wantLayers
        ? {
          onLayer: (name) => {
            const nowMiB = nativeHeapMiB();
            if (nowMiB !== null && layerLastMiB !== null) {
              layerParts.push(`${name}=${fmtDeltaMiB(nowMiB - layerLastMiB)}`);
            }
            layerLastMiB = nowMiB;
          },
        }
        : null;
      try {
        ctx.save();
        try {
          ctx.scale(cachedScaleX, cachedScaleY);
          app.render(ctx, renderHooks);
        } finally {
          ctx.restore();
        }
        if (wantLayers) {
          layerLoggedScreens.add(screenName);
          const drawEndMiB = nativeHeapMiB();
          diagLog.note(
            `desenho#${drawCount} tela=${screenName} `
            + `delta=${drawStartMiB !== null && drawEndMiB !== null ? fmtDeltaMiB(drawEndMiB - drawStartMiB) : '?'} `
            + `camadas ${layerParts.join(' ') || '(sem amostra)'} `
            + `cache=${app.getDiagnostics().cache}`,
          );
        }
        consecutiveRenderErrors = 0;
        // v1.1.6: GC logo apos cada desenho completo (miss do cache) e a
        // cada 20 hits — objetos nativos mortos so caem na coleta.
        const cacheStats = app.getScreenCacheStats();
        if (cacheStats.fullRenders !== lastFullRenders
          || cacheStats.hits - lastGcHitCount >= 20) {
          lastFullRenders = cacheStats.fullRenders;
          lastGcHitCount = cacheStats.hits;
          forceGc(now, nativeHeapMiB() === null ? null : nativeHeapMiB() * 1048576);
        }
        if (!firstFrameLogged) {
          firstFrameLogged = true;
          diagLog.boot(bootElapsedMs(), 'primeiro frame desenhado', diagMemoryText());
        }
      } catch (err) {
        consecutiveRenderErrors++;
        logLoopErrorOnce('render', err);
        if (consecutiveRenderErrors >= MAX_CONSECUTIVE_RENDER_ERRORS) {
          renderDisabled = true;
        }
      } finally {
        const renderMs = performance.now() - renderStartedAt;
        frameMsSum += renderMs;
        if (renderMs > frameMsMax) frameMsMax = renderMs;
        frameMsCount++;
      }
    }
  } finally {
    requestAnimationFrame(loop);
  }
}

requestAnimationFrame(loop);
