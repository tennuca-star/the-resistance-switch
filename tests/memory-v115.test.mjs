import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

import { ResistanceApp } from '../src/app.js';
import {
  cacheDirForVersion,
  buildCacheManifest,
  isCacheManifestValid,
  ensureVersionedCache,
} from '../src/platform/cache-store.js';
import { setBackgroundDirectMode } from '../src/render/ui-components.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');

// v1.1.5: v1.1.4 ainda acumulou 1835MiB em 100+ cliques. Arquitetura:
// loading prepara estados frequentes, cache de telas em meia resolucao
// com pool maior, pasta de cache versionada no SD (invalidada por
// versao/tema) e gpu_cache limitado no nxjs.ini.

function countingCtx(counter) {
  return new Proxy({}, {
    get(_t, prop) {
      if (prop === 'measureText') return (t) => ({ width: String(t).length * 8 });
      if (prop === 'createLinearGradient' || prop === 'createRadialGradient') {
        return () => { counter.gradients++; return { addColorStop() {} }; };
      }
      return (...args) => { counter[prop] = (counter[prop] || 0) + 1; counter.lastArgs = args; if (prop === 'drawImage') counter.drawImageArgs = args; };
    },
    set() { return true; },
  });
}

function installFakeOffscreen() {
  const created = [];
  class FakeOffscreenCanvas {
    constructor(w, h) {
      this.width = w; this.height = h;
      this.counter = { gradients: 0 };
      this.ctx = countingCtx(this.counter);
      created.push(this);
    }
    getContext() { return this.ctx; }
  }
  const previous = globalThis.OffscreenCanvas;
  globalThis.OffscreenCanvas = FakeOffscreenCanvas;
  return { created, restore: () => { globalThis.OffscreenCanvas = previous; } };
}

test('v115 cache-store: pasta versionada e manifest invalidado por versao/tema', () => {
  assert.equal(cacheDirForVersion('1.1.5'), 'sdmc:/switch/the-resistance/cache/v1.1.5');
  const manifest = buildCacheManifest({ version: '1.1.5', prewarmed: ['title-foco-0'], scale: 0.5 });
  assert.equal(isCacheManifestValid(manifest, { version: '1.1.5' }), true);
  assert.equal(isCacheManifestValid(manifest, { version: '1.1.6' }), false, 'atualizou: invalida');
  assert.equal(isCacheManifestValid(manifest, { version: '1.1.5', theme: 'novo' }), false, 'tema novo: invalida');
});

test('v115 cache-store: ensure cria pastas/manifest e detecta reaproveitamento', () => {
  const files = new Map();
  const dirs = [];
  const fakeFs = {
    mkdirSync: (d) => { dirs.push(d); },
    writeFileSync: (p, text) => { files.set(p, text); },
    readFileSync: (p) => {
      if (!files.has(p)) throw new Error('nao existe');
      return new TextEncoder().encode(files.get(p));
    },
  };
  const first = ensureVersionedCache(fakeFs, { version: '1.1.5', prewarmed: ['a'], scale: 0.5 });
  assert.equal(first.reused, false);
  assert.ok(dirs.includes('sdmc:/switch/the-resistance/cache/v1.1.5'));
  assert.ok(files.has('sdmc:/switch/the-resistance/cache/v1.1.5/manifest.json'));
  const second = ensureVersionedCache(fakeFs, { version: '1.1.5', prewarmed: ['a'], scale: 0.5 });
  assert.equal(second.reused, true, 'segunda abertura reaproveita');
  const third = ensureVersionedCache(fakeFs, { version: '1.1.6', prewarmed: [], scale: 0.5 });
  assert.equal(third.reused, false, 'versao nova nao reaproveita cache velho');
  // SD falhando nao trava o boot.
  assert.doesNotThrow(() => ensureVersionedCache(null, { version: '1.1.5' }));
});

test('v115 meia resolucao: canvas do cache 640x360 e drawImage escalado', () => {
  const fake = installFakeOffscreen();
  try {
    setBackgroundDirectMode(true);
    const app = new ResistanceApp({});
    app.init();
    app.setScreenCacheEnabled(true, 18, 0.5);
    const screen = { gradients: 0 };
    app.render(countingCtx(screen));
    assert.equal(fake.created[0].width, 640);
    assert.equal(fake.created[0].height, 360);
    assert.deepEqual(screen.drawImageArgs.slice(1), [0, 0, 1280, 720], 'drawImage cobre a tela');
  } finally {
    setBackgroundDirectMode(false);
    fake.restore();
  }
});

test('v115 loading: prewarm prepara menu/regras e navegar vira hit', () => {
  const fake = installFakeOffscreen();
  try {
    setBackgroundDirectMode(true);
    const app = new ResistanceApp({});
    app.init();
    app.setScreenCacheEnabled(true, 18, 0.5);
    const prepared = app.prewarmCommonScenes();
    assert.equal(prepared.length, 8, '5 focos do titulo + 3 abas de regras');
    assert.equal(app.ui.titleFocus, 0, 'foco restaurado');
    assert.equal(app.overlay, null, 'overlay restaurado');
    const missesAfterWarm = app.getScreenCacheStats().misses;
    // Navegar entre estados preparados nao pode gerar miss novo.
    for (const focus of [1, 2, 3, 4, 0, 2, 0]) {
      app.ui.titleFocus = focus;
      app._invalidateFrameKey();
      app.render(countingCtx({ gradients: 0 }));
    }
    assert.equal(app.getScreenCacheStats().misses, missesAfterWarm, 'so hits depois do loading');
    assert.ok(app.getScreenCacheStats().hits >= 7);
    assert.match(app.getDiagnostics().cache, /escala=0\.5,preparo=8/);
  } finally {
    setBackgroundDirectMode(false);
    fake.restore();
  }
});

test('v115 entry/ini: loading, cache versionado, pool 18 meia-res e gpu_cache=32', () => {
  const entry = readRoot('src/platform/switch-entry.js');
  assert.match(entry, /setScreenCacheEnabled\(true, 18, 0\.5\)/);
  assert.match(entry, /prewarmCommonScenes\(\)/);
  assert.match(entry, /ensureVersionedCache/);
  assert.match(entry, /Carregando/);
  const ini = readRoot('nxjs.ini');
  assert.match(ini, /gpu_cache=32/);
  assert.match(ini, /mode=cpu/);
  for (const build of ['scripts/build-offline-html.mjs', 'scripts/build-switch.mjs']) {
    assert.match(readRoot(build), /cache-store\.js/, `${build} inclui cache-store em MODULE_ORDER`);
  }
});
