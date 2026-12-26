import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { ResistanceApp } from '../src/app.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');

// v1.1.6: meia resolucao borrou no aparelho (rejeitada) e RAM seguiu alta.
// Correcoes: cache em resolucao cheia com copia 1:1, SEM pre-render de 8
// estados no loading, renderer GPU com gpu_cache=32 (CPU raster acumulava),
// GC apos desenho completo.

test('v116 resolucao cheia: canvas 1280x720 e drawImage 1:1 sem escalar', () => {
  const created = [];
  class FakeOffscreenCanvas {
    constructor(w, h) { this.width = w; this.height = h; created.push(this); }
    getContext() {
      return new Proxy({}, {
        get: (_t, prop) => prop === 'measureText'
          ? (s) => ({ width: String(s).length * 8 })
          : (prop === 'createLinearGradient' || prop === 'createRadialGradient')
            ? () => ({ addColorStop() {} })
            : () => {},
        set: () => true,
      });
    }
  }
  const previous = globalThis.OffscreenCanvas;
  globalThis.OffscreenCanvas = FakeOffscreenCanvas;
  try {
    const app = new ResistanceApp({});
    app.setScreenCacheEnabled(true, 12, 1);
    const drawArgs = [];
    const ctx = new Proxy({}, {
      get: (_t, prop) => (...args) => { if (prop === 'drawImage') drawArgs.push(args); },
      set: () => true,
    });
    app.render(ctx);
    app.render(ctx); // hit
    assert.equal(created[0].width, 1280);
    assert.equal(created[0].height, 720);
    assert.equal(drawArgs.length, 2);
    for (const args of drawArgs) assert.equal(args.length, 3, 'copia 1:1, sem destino escalado');
    assert.equal(app.getScreenCacheStats().hits, 1);
  } finally { globalThis.OffscreenCanvas = previous; }
});

test('v116 entry/ini: sem prewarm, pool 12 escala 1, GPU com cache 32, GC pos-desenho', () => {
  const entry = readRoot('src/platform/switch-entry.js');
  assert.match(entry, /setScreenCacheEnabled\(true, 12, 1\)/);
  assert.doesNotMatch(entry, /app\.prewarmCommonScenes\(\)/);
  assert.match(entry, /ensureVersionedCache/);
  assert.match(entry, /scale: 1/);
  assert.match(entry, /lastFullRenders/);
  const ini = readRoot('nxjs.ini');
  assert.match(ini, /^mode=gpu$/m);
  assert.match(ini, /^gpu_cache=32$/m);
  assert.match(ini, /^jit=off$/m);
  assert.match(readRoot('scripts/build-switch.mjs'), /mode\[ \\t\]\*=\[ \\t\]\*gpu/);
});
