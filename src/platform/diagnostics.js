// Diagnóstico automático (v1.1.1): log de heartbeat no cartão SD para
// descobrir por que o jogo congela/fecha no Switch real. Lógica pura e
// testável; quem escreve no SD é o switch-entry. Nunca pode travar o jogo:
// toda escrita é best-effort e limitada (máx. ~115 linhas por abertura).

export const DIAG_LOG_PATH = 'sdmc:/switch/the-resistance-diagnostico.log';
export const DIAG_HEARTBEAT_FAST_SECONDS = 60; // 1x/s no primeiro minuto
export const DIAG_HEARTBEAT_SLOW_INTERVAL = 10; // depois a cada 10s
export const DIAG_HEARTBEAT_MAX_SECONDS = 600; // até 10 minutos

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

// Decide se um heartbeat deve ser gravado neste segundo (inteiro).
export function diagHeartbeatDue(elapsedSeconds, lastLoggedSecond) {
  const sec = Math.floor(elapsedSeconds);
  if (!Number.isFinite(sec) || sec < 0 || sec > DIAG_HEARTBEAT_MAX_SECONDS) return false;
  if (sec === lastLoggedSecond) return false;
  if (sec <= DIAG_HEARTBEAT_FAST_SECONDS) return true;
  return sec % DIAG_HEARTBEAT_SLOW_INTERVAL === 0;
}

export function formatDiagHeader({ version, docked, nroPath, screenWidth, screenHeight } = {}) {
  return [
    '[the-resistance] diagnostico automatico',
    `versao=${version || '?'} modo=${docked ? 'dock/TV' : 'portatil'} tela=${screenWidth || '?'}x${screenHeight || '?'}`,
    `nro=${nroPath || 'desconhecido'}`,
    'renderer=cpu jit=off (modo seguro v1.1.1)',
    'colunas: t=segundos aberto | tela | frames desenhados | ultimo botao | controles | erros',
  ].join('\n');
}

export function formatDiagLine({ elapsedSeconds, phase, overlay, frames, lastButton, gamepads, errors, memory } = {}) {
  const sec = Math.max(0, Math.floor(elapsedSeconds || 0));
  const screen = overlay ? `${phase || '?'}+${overlay}` : (phase || '?');
  let line = `t=${sec}s tela=${screen} frames=${frames || 0} botao=${diagActionLabel(lastButton)} controles=${gamepads || 0} erros=${errors || 0}`;
  if (memory) line += ` memoria=${memory}`;
  return line;
}

// Acumula linhas em memória e grava o arquivo inteiro a cada heartbeat
// (poucos KB, 1x/s no máximo). Log novo a cada abertura: a primeira
// escrita sobrescreve o arquivo anterior.
export class DiagnosticLog {
  constructor({ write, header } = {}) {
    this._write = typeof write === 'function' ? write : null;
    this._lines = header ? [header] : [];
    this._lastLoggedSecond = -1;
    this._disabled = !this._write;
  }

  get lines() {
    return this._lines.slice();
  }

  // Retorna true se gravou neste tick. Nunca lança.
  tick(elapsedSeconds, info = {}) {
    if (this._disabled) return false;
    if (!diagHeartbeatDue(elapsedSeconds, this._lastLoggedSecond)) return false;
    this._lastLoggedSecond = Math.floor(elapsedSeconds);
    try {
      this._lines.push(formatDiagLine({ elapsedSeconds, ...info }));
      this._write(`${this._lines.join('\n')}\n`);
      return true;
    } catch {
      // SD indisponível/cheio: desliga o log para não insistir a cada segundo.
      this._disabled = true;
      return false;
    }
  }

  // Registra um erro fora do ritmo do heartbeat (limitado a poucas linhas).
  note(text) {
    if (this._disabled) return false;
    try {
      this._lines.push(`nota: ${String(text).slice(0, 200)}`);
      this._write(`${this._lines.join('\n')}\n`);
      return true;
    } catch {
      this._disabled = true;
      return false;
    }
  }
}
