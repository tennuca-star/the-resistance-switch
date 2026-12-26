// Diagnóstico automático (v1.1.1, reforçado na v1.1.2): log de heartbeat
// no cartão SD para descobrir por que o jogo congela/fecha no Switch real.
// Lógica pura e testável; quem escreve no SD é o switch-entry. Nunca pode
// travar o jogo: toda escrita é best-effort e limitada.
//
// v1.1.2: o log real da v1.1.1 provou vazamento nativo na tela TITLE —
// nativeHeapUsed 106 -> 853 -> 1613 -> 2317 -> 3014 MiB em 4s (~700 MiB/s,
// ~70 MiB por frame desenhado a 10 fps), até "Out of memory". Por isso o
// heartbeat agora é a cada 250ms nos primeiros 10s, com memória completa,
// delta por segundo, tempo de frame, GC, emergência e contadores de ops.

// v1.1.7: log (e erros) dentro da pasta única do jogo, 1 arquivo só.
export const DIAG_LOG_PATH = 'sdmc:/switch/the-resistance/diagnostico.log';
export const DIAG_HEARTBEAT_FAST_MS = 250; // primeiros 10s
export const DIAG_HEARTBEAT_FAST_UNTIL_MS = 10000;
export const DIAG_HEARTBEAT_MID_MS = 1000; // até 60s
export const DIAG_HEARTBEAT_MID_UNTIL_MS = 60000;
export const DIAG_HEARTBEAT_SLOW_MS = 10000; // depois a cada 10s
export const DIAG_HEARTBEAT_MAX_MS = 600000; // até 10 minutos
// Compatibilidade com a API antiga (segundos).
export const DIAG_HEARTBEAT_FAST_SECONDS = 60;
export const DIAG_HEARTBEAT_SLOW_INTERVAL = 10;
export const DIAG_HEARTBEAT_MAX_SECONDS = 600;

const DIAG_MIB = 1048576;

const ACTION_LABELS = Object.freeze({
  UP: 'Cima',
  DOWN: 'Baixo',
  LEFT: 'Esquerda',
  RIGHT: 'Direita',
  CONFIRM: 'A',
  BACK: 'B',
  ACTION_X: 'X',
  HISTORY: 'Y',
  PREV_TAB: 'L',
  NEXT_TAB: 'R',
  ADVANCE: '+',
  RULES_PAUSE: '-',
});

export function diagActionLabel(action) {
  if (!action) return 'nenhum';
  return ACTION_LABELS[action] || String(action);
}

// Decide se um heartbeat deve ser gravado neste instante (ms desde a abertura).
export function diagHeartbeatDueMs(elapsedMs, lastLoggedMs) {
  const ms = Math.floor(elapsedMs);
  if (!Number.isFinite(ms) || ms < 0 || ms > DIAG_HEARTBEAT_MAX_MS) return false;
  if (lastLoggedMs === undefined || lastLoggedMs === null || lastLoggedMs < 0) return true;
  const interval = ms <= DIAG_HEARTBEAT_FAST_UNTIL_MS
    ? DIAG_HEARTBEAT_FAST_MS
    : ms <= DIAG_HEARTBEAT_MID_UNTIL_MS
      ? DIAG_HEARTBEAT_MID_MS
      : DIAG_HEARTBEAT_SLOW_MS;
  return ms - lastLoggedMs >= interval;
}

// API antiga em segundos (mantida para compatibilidade).
export function diagHeartbeatDue(elapsedSeconds, lastLoggedSecond) {
  return diagHeartbeatDueMs(
    Math.floor(elapsedSeconds) * 1000,
    lastLoggedSecond < 0 ? -1 : Math.floor(lastLoggedSecond) * 1000,
  );
}

// Todas as chaves numéricas de Switch.memoryUsage(), em MiB.
export function formatMemoryUsage(usage) {
  if (!usage || typeof usage !== 'object') return null;
  const parts = [];
  for (const key of Object.keys(usage)) {
    const value = usage[key];
    if (typeof value === 'number' && Number.isFinite(value)) {
      parts.push(`${key}=${Math.round(value / DIAG_MIB)}MiB`);
    }
  }
  return parts.length > 0 ? parts.join(',') : null;
}

export function formatDiagHeader({
  version, docked, nroPath, screenWidth, screenHeight, system = {},
} = {}) {
  const sys = system || {};
  const mib = (v) => (typeof v === 'number' && Number.isFinite(v) ? `${Math.round(v)}MiB` : 'desconhecido');
  return [
    '[the-resistance] diagnostico automatico (log + erros neste arquivo unico)',
    `versao=${version || '?'} modo=${docked ? 'dock/TV' : 'portatil'} tela=${screenWidth || '?'}x${screenHeight || '?'}`,
    `nro=${nroPath || 'desconhecido'} pasta=sdmc:/switch/the-resistance/`,
    // v1.1.7: sistema coletado na abertura (o que a API do motor expõe;
    // o resto fica 'desconhecido' em vez de inventado).
    `sistema: modo=${docked ? 'dock/TV' : 'portatil'} tela=${screenWidth || '?'}x${screenHeight || '?'} `
      + `regime=${sys.regime || 'desconhecido'} ramTotal=${mib(sys.ramTotalMiB)} ramLivre=${mib(sys.ramLivreMiB)} `
      + `motor=${sys.motor || 'desconhecido'} controles=${sys.controles ?? 'desconhecido'} `
      + `sdLivre=${sys.sdLivre || 'desconhecido'}`,
    `renderer=${sys.renderer || 'gpu'} gpu_cache=${sys.gpuCache || '32MiB'} jit=${sys.jit || 'off'} `
      + `heap_limit=${sys.heapLimit || '128MiB'} gc=exposto cache base+foco resolucao-cheia sob demanda (v1.1.8: foco e moldura, nao bitmap novo)`,
    'colunas: t=tempo aberto | tela | frames | fps | frameMs=media/max | botao | controles | erros | memoria completa | deltaMem | gc | emergencia | sprites | cache | ops acumuladas; notas desenho#N mostram delta de memoria por desenho e por camada (fundo/tela/overlay/diag)',
  ].join('\n');
}

function formatDiagSeconds(elapsedMs, elapsedSeconds) {
  if (typeof elapsedMs === 'number' && Number.isFinite(elapsedMs)) {
    return `${(Math.max(0, elapsedMs) / 1000).toFixed(2)}s`;
  }
  return `${Math.max(0, Math.floor(elapsedSeconds || 0))}s`;
}

export function formatDiagLine(info = {}) {
  const {
    elapsedMs, elapsedSeconds, phase, overlay, frames, fps, frameMsAvg, frameMsMax,
    lastButton, gamepads, errors, memory, memoryDeltaMiBPerSec,
    gcCount, gcAvailable, gcFreedMiB, gcMsAvg, gcMsMax, emergency, spritesLoaded, cache, ops,
  } = info;
  const screen = overlay ? `${phase || '?'}+${overlay}` : (phase || '?');
  let line = `t=${formatDiagSeconds(elapsedMs, elapsedSeconds)} tela=${screen} frames=${frames || 0}`;
  if (typeof fps === 'number') line += ` fps=${fps.toFixed(1)}`;
  if (typeof frameMsAvg === 'number') {
    line += ` frameMs=${Math.round(frameMsAvg)}/${Math.round(frameMsMax || frameMsAvg)}`;
  }
  line += ` botao=${diagActionLabel(lastButton)} controles=${gamepads || 0} erros=${errors || 0}`;
  if (memory) line += ` memoria=${memory}`;
  if (typeof memoryDeltaMiBPerSec === 'number') {
    const delta = Math.round(memoryDeltaMiBPerSec);
    line += ` deltaMem=${delta >= 0 ? '+' : ''}${delta}MiB/s`;
  }
  if (typeof gcCount === 'number') line += ` gc=${gcCount}(${gcAvailable ? 'sim' : 'nao'})`;
  if (typeof gcFreedMiB === 'number') line += ` gcLiberou=${Math.round(gcFreedMiB)}MiB`;
  if (typeof gcMsAvg === 'number') line += ` gcMs=${Math.round(gcMsAvg)}/${Math.round(gcMsMax || gcMsAvg)}`;
  if (emergency !== undefined) line += ` emergencia=${emergency ? 'SIM' : 'nao'}`;
  if (typeof spritesLoaded === 'number') line += ` sprites=${spritesLoaded}`;
  if (cache) line += ` cache=${cache}`;
  if (ops) line += ` ops=${ops}`;
  return line;
}

// ---------------------------------------------------------------------------
// MemoryGuard: vigia o heap nativo e decide GC forçado + modo de emergência.
// Contexto (log real v1.1.1): superfícies/objetos nativos do canvas só são
// liberados quando o GC do V8 roda, e ele quase não roda sozinho — o heap
// nativo cresceu ~700 MiB/s até OOM em ~5s. Defesa: GC periódico quando
// cresce, e emergência (desenho mínimo) se passar do teto ou crescer rápido
// demais. Melhor degradar do que fechar.
// ---------------------------------------------------------------------------
export const MEMORY_GUARD_CEILING_BYTES = 512 * DIAG_MIB; // v1.1.3: agir cedo
export const MEMORY_GUARD_GROWTH_BYTES_PER_SEC = 150 * DIAG_MIB;
export const MEMORY_GUARD_GC_GROWTH_BYTES = 24 * DIAG_MIB;
export const MEMORY_GUARD_GC_INTERVAL_MS = 500;

export class MemoryGuard {
  constructor({
    ceilingBytes = MEMORY_GUARD_CEILING_BYTES,
    growthBytesPerSec = MEMORY_GUARD_GROWTH_BYTES_PER_SEC,
    gcGrowthBytes = MEMORY_GUARD_GC_GROWTH_BYTES,
    gcIntervalMs = MEMORY_GUARD_GC_INTERVAL_MS,
  } = {}) {
    this._ceilingBytes = ceilingBytes;
    this._growthBytesPerSec = growthBytesPerSec;
    this._gcGrowthBytes = gcGrowthBytes;
    this._gcIntervalMs = gcIntervalMs;
    this._emergency = false;
    this._lastSampleMs = null;
    this._lastNativeBytes = null;
    this._lastGcMs = 0;
    this._nativeAtLastGc = null;
    this._growthMiBPerSec = 0;
    this.lastGcFreedMiB = null;
  }

  get emergency() {
    return this._emergency;
  }

  // Amostra o heap nativo. Retorna { emergency, shouldGc, growthMiBPerSec }.
  sample(nowMs, nativeBytes) {
    if (typeof nativeBytes !== 'number' || !Number.isFinite(nativeBytes)) {
      return { emergency: this._emergency, shouldGc: false, growthMiBPerSec: this._growthMiBPerSec };
    }
    if (this._lastSampleMs !== null && nowMs > this._lastSampleMs) {
      const dtSec = (nowMs - this._lastSampleMs) / 1000;
      this._growthMiBPerSec = (nativeBytes - this._lastNativeBytes) / DIAG_MIB / dtSec;
    }
    if (this._nativeAtLastGc === null) this._nativeAtLastGc = nativeBytes;
    this._lastSampleMs = nowMs;
    this._lastNativeBytes = nativeBytes;

    if (!this._emergency) {
      const overCeiling = nativeBytes >= this._ceilingBytes;
      const growingTooFast = this._growthMiBPerSec * DIAG_MIB >= this._growthBytesPerSec
        && nativeBytes >= 256 * DIAG_MIB;
      if (overCeiling || growingTooFast) this._emergency = true;
    }

    const grewSinceGc = nativeBytes - this._nativeAtLastGc;
    const shouldGc = grewSinceGc >= this._gcGrowthBytes
      || (nowMs - this._lastGcMs >= this._gcIntervalMs && grewSinceGc >= 8 * DIAG_MIB)
      || (this._emergency && grewSinceGc >= 12 * DIAG_MIB);
    return { emergency: this._emergency, shouldGc, growthMiBPerSec: this._growthMiBPerSec };
  }

  // v1.1.3: baseline = memória DEPOIS da coleta. Antes era o pico de
  // antes do GC, então cada ciclo exigia crescer acima do pico anterior
  // (catraca) e o heap subia até estourar mesmo com GC rodando.
  markGc(nowMs, beforeBytes, afterBytes) {
    this._lastGcMs = nowMs;
    const after = (typeof afterBytes === 'number' && Number.isFinite(afterBytes))
      ? afterBytes
      : beforeBytes;
    if (typeof after === 'number' && Number.isFinite(after)) {
      this._nativeAtLastGc = after;
    }
    if (typeof beforeBytes === 'number' && typeof afterBytes === 'number'
      && Number.isFinite(beforeBytes) && Number.isFinite(afterBytes)) {
      this.lastGcFreedMiB = Math.round((beforeBytes - afterBytes) / DIAG_MIB);
    }
  }
}

// Acumula linhas em memória e grava o arquivo inteiro a cada heartbeat
// (poucos KB). Log novo a cada abertura: a primeira escrita sobrescreve.
export class DiagnosticLog {
  constructor({ write, header } = {}) {
    this._write = typeof write === 'function' ? write : null;
    this._lines = header ? [header] : [];
    this._lastLoggedMs = -1;
    this._notes = 0;
    this._disabled = !this._write;
  }

  get lines() {
    return this._lines.slice();
  }

  _flush() {
    this._write(`${this._lines.join('\n')}\n`);
  }

  // Passo de boot com timestamp (antes/depois de cada init).
  boot(elapsedMs, step, memory) {
    if (this._disabled) return false;
    try {
      let line = `boot t=${Math.max(0, Math.round(elapsedMs || 0))}ms ${String(step).slice(0, 120)}`;
      if (memory) line += ` memoria=${memory}`;
      this._lines.push(line);
      this._flush();
      return true;
    } catch {
      this._disabled = true;
      return false;
    }
  }

  // Heartbeat em ms. Retorna true se gravou neste tick. Nunca lança.
  tickMs(elapsedMs, info = {}) {
    if (this._disabled) return false;
    if (!diagHeartbeatDueMs(elapsedMs, this._lastLoggedMs)) return false;
    this._lastLoggedMs = Math.floor(elapsedMs);
    try {
      this._lines.push(formatDiagLine({ elapsedMs, ...info }));
      this._flush();
      return true;
    } catch {
      // SD indisponível/cheio: desliga o log para não insistir.
      this._disabled = true;
      return false;
    }
  }

  // API antiga em segundos.
  tick(elapsedSeconds, info = {}) {
    return this.tickMs(Math.floor(elapsedSeconds) * 1000, info);
  }

  // Registra um erro/evento fora do ritmo do heartbeat (com stack, limitado).
  note(text) {
    if (this._disabled || this._notes >= 90) return false; // v1.1.4: notas por desenho/camada
    this._notes++;
    try {
      const body = String(text).slice(0, 900);
      this._lines.push(`nota: ${body}`);
      this._flush();
      return true;
    } catch {
      this._disabled = true;
      return false;
    }
  }
}
