const SAMPLE_RATE = 22050;

function synthNotes(segments) {
  const totalSec = segments.reduce((acc, s) => Math.max(acc, (s.start || 0) + s.dur), 0);
  const length = Math.max(1, Math.ceil(totalSec * SAMPLE_RATE));
  const data = new Float32Array(length);

  for (const seg of segments) {
    const startIdx = Math.floor((seg.start || 0) * SAMPLE_RATE);
    const segLen = Math.floor(seg.dur * SAMPLE_RATE);
    const vol = seg.vol ?? 0.25;
    const wave = seg.wave || 'sine';
    const f0 = seg.freq;
    const f1 = seg.freqEnd ?? seg.freq;

    let phase = 0;
    for (let i = 0; i < segLen; i++) {
      const idx = startIdx + i;
      if (idx >= length) break;
      const t = i / Math.max(1, segLen - 1);
      const freq = f0 + (f1 - f0) * t;
      phase += (2 * Math.PI * freq) / SAMPLE_RATE;

      let sample = 0;
      if (wave === 'square') {
        sample = Math.sin(phase) >= 0 ? 0.65 : -0.65;
      } else if (wave === 'triangle') {
        sample = (2 / Math.PI) * Math.asin(Math.sin(phase));
      } else {
        sample = Math.sin(phase);
      }

      const attack = Math.min(1, i / Math.max(1, SAMPLE_RATE * 0.008));
      const release = Math.min(1, (segLen - i) / Math.max(1, SAMPLE_RATE * 0.03));
      const env = attack * release * (1 - t * 0.35);
      data[idx] = Math.max(-1, Math.min(1, data[idx] + sample * vol * env));
    }
  }
  return data;
}

const SOUND_RECIPES = {
  move: () => synthNotes([{ freq: 520, freqEnd: 620, dur: 0.045, vol: 0.14, wave: 'triangle' }]),
  confirm: () => synthNotes([
    { start: 0, freq: 523.25, dur: 0.06, vol: 0.20, wave: 'triangle' },
    { start: 0.055, freq: 783.99, dur: 0.10, vol: 0.22, wave: 'triangle' },
  ]),
  back: () => synthNotes([
    { start: 0, freq: 440, freqEnd: 290, dur: 0.09, vol: 0.18, wave: 'triangle' },
  ]),
  hold_tick: () => synthNotes([{ freq: 680, dur: 0.03, vol: 0.08, wave: 'sine' }]),
  curtain_closed: () => synthNotes([
    { start: 0, freq: 392, dur: 0.07, vol: 0.22, wave: 'sine' },
    { start: 0.08, freq: 523.25, dur: 0.12, vol: 0.24, wave: 'sine' },
  ]),
  countdown: () => synthNotes([{ freq: 660, dur: 0.11, vol: 0.24, wave: 'triangle' }]),
  countdown_go: () => synthNotes([
    { start: 0, freq: 880, dur: 0.22, vol: 0.28, wave: 'triangle' },
    { start: 0.02, freq: 1174.66, dur: 0.20, vol: 0.16, wave: 'sine' },
  ]),
  flip: () => synthNotes([{ freq: 300, freqEnd: 740, dur: 0.11, vol: 0.18, wave: 'triangle' }]),
  success: () => synthNotes([
    { start: 0, freq: 523.25, dur: 0.12, vol: 0.22, wave: 'triangle' },
    { start: 0.10, freq: 659.25, dur: 0.12, vol: 0.22, wave: 'triangle' },
    { start: 0.20, freq: 783.99, dur: 0.24, vol: 0.25, wave: 'sine' },
  ]),
  sabotage: () => synthNotes([
    { start: 0, freq: 240, freqEnd: 170, dur: 0.18, vol: 0.26, wave: 'square' },
    { start: 0.17, freq: 185, freqEnd: 110, dur: 0.26, vol: 0.28, wave: 'square' },
  ]),
  victory: () => synthNotes([
    { start: 0, freq: 523.25, dur: 0.12, vol: 0.24, wave: 'triangle' },
    { start: 0.11, freq: 659.25, dur: 0.12, vol: 0.24, wave: 'triangle' },
    { start: 0.22, freq: 783.99, dur: 0.14, vol: 0.24, wave: 'triangle' },
    { start: 0.35, freq: 1046.5, dur: 0.36, vol: 0.28, wave: 'sine' },
  ]),
  defeat: () => synthNotes([
    { start: 0, freq: 330, dur: 0.16, vol: 0.24, wave: 'square' },
    { start: 0.16, freq: 261.63, dur: 0.18, vol: 0.24, wave: 'square' },
    { start: 0.34, freq: 196, freqEnd: 150, dur: 0.35, vol: 0.26, wave: 'square' },
  ]),
};

export class SoundFX {
  constructor() {
    this.muted = false;
    this.volume = 0.8;
    this.rumbleEnabled = true;
    this._ctx = null;
    this._buffers = new Map();
  }

  setMuted(flag) {
    this.muted = Boolean(flag);
  }

  setVolume(val) {
    const v = Number(val);
    if (!Number.isNaN(v)) {
      this.volume = Math.max(0, Math.min(1, v));
      this.muted = this.volume === 0;
    }
  }

  setRumble(flag) {
    this.rumbleEnabled = Boolean(flag);
  }

  // resume() pode não retornar Promise (nx.js) ou até lançar: nunca
  // assume .catch nem deixa exceção escapar.
  _resumeCtx() {
    try {
      if (this._ctx && this._ctx.state === 'suspended' && typeof this._ctx.resume === 'function') {
        const result = this._ctx.resume();
        if (result && typeof result.catch === 'function') {
          result.catch(() => {});
        }
      }
    } catch {
      // Áudio é opcional: segue mudo sem quebrar o jogo.
    }
  }

  unlock() {
    // Idempotente e sem throw: pode ser chamado a cada input.
    try {
      if (this._ctx) {
        this._resumeCtx();
        return;
      }
      const AudioCtx = globalThis.AudioContext || globalThis.webkitAudioContext;
      if (!AudioCtx) return;
      this._ctx = new AudioCtx();
      this._resumeCtx();
    } catch {
      this._ctx = null;
    }
  }

  _getBuffer(name) {
    if (!this._ctx || !SOUND_RECIPES[name]) return null;
    if (this._buffers.has(name)) return this._buffers.get(name);
    try {
      const pcm = SOUND_RECIPES[name]();
      const buffer = this._ctx.createBuffer(1, pcm.length, SAMPLE_RATE);
      buffer.getChannelData(0).set(pcm);
      this._buffers.set(name, buffer);
      return buffer;
    } catch {
      return null;
    }
  }

  play(name) {
    if (this.muted || this.volume <= 0) return;
    if (!this._ctx) this.unlock();
    const buffer = this._getBuffer(name);
    if (!buffer || !this._ctx) return;
    let src = null;
    let gain = null;
    try {
      src = this._ctx.createBufferSource();
      gain = this._ctx.createGain();
      gain.gain.value = this.volume;
      src.buffer = buffer;
      src.connect(gain);
      gain.connect(this._ctx.destination);
      // Desconecta os nós ao terminar para não acumular grafo de áudio.
      src.onended = () => {
        try { src.disconnect(); } catch { /* já desconectado */ }
        try { gain.disconnect(); } catch { /* já desconectado */ }
        src.onended = null;
      };
      src.start(0);
    } catch {
      try { if (src) src.disconnect(); } catch { /* ignora */ }
      try { if (gain) gain.disconnect(); } catch { /* ignora */ }
      // Graceful silent fallback if audio output is restricted.
    }
  }

  vibrate(ms = 40) {
    if (!this.rumbleEnabled) return;
    try {
      const pads = typeof navigator !== 'undefined' && navigator.getGamepads ? navigator.getGamepads() : [];
      for (const pad of pads || []) {
        if (pad && pad.vibrationActuator && typeof pad.vibrationActuator.playEffect === 'function') {
          const result = pad.vibrationActuator.playEffect('dual-rumble', {
            duration: ms,
            strongMagnitude: 0.35,
            weakMagnitude: 0.25,
          });
          if (result && typeof result.catch === 'function') {
            result.catch(() => {});
          }
          break;
        }
      }
    } catch {
      // Rumble is strictly optional.
    }
  }
}
