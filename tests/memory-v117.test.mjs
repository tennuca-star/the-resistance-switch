import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { ResistanceApp } from '../src/app.js';
import {
  GAME_DIR, SAVE_PATH, cacheDirForVersion, ensureGameDirs,
} from '../src/platform/cache-store.js';
import { DIAG_LOG_PATH, formatDiagHeader } from '../src/platform/diagnostics.js';
import { checkForUpdate, downloadAndInstallUpdate } from '../src/platform/updater.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');

// v1.1.7: log real da v1.1.5 provou hit=0 SEMPRE (pool 8->13, 1,8GiB em
// 17s). Causa: a chave do cache incluia emergencia e controles conectados
// — o preparo do loading era feito com emergencia=nao/controles=0 e o uso
// real com emergencia=SIM/controles=1, entao NENHUM estado preparado
// casava e cada clique redesenhava tudo (+~100MiB por desenho em CPU).
// Alem disso: pasta unica do jogo, log com sistema, atualizador com retry.

function fakeCanvasHarness() {
  const created = [];
  class FakeOffscreenCanvas {
    constructor(w, h) { this.width = w; this.height = h; created.push(this); }
    getContext() {
      return new Proxy({}, {
        get: (_t, prop) => (prop === 'measureText'
          ? (s) => ({ width: String(s).length * 8 })
          : (prop === 'createLinearGradient' || prop === 'createRadialGradient')
            ? () => ({ addColorStop() {} })
            : () => {}),
        set: () => true,
      });
    }
  }
  const ctx = new Proxy({}, { get: () => () => {}, set: () => true });
  return { created, FakeOffscreenCanvas, ctx };
}

test('v117 cache acerta na revisita mesmo com emergencia/controles mudando', () => {
  const { FakeOffscreenCanvas, ctx } = fakeCanvasHarness();
  const previous = globalThis.OffscreenCanvas;
  globalThis.OffscreenCanvas = FakeOffscreenCanvas;
  try {
    const app = new ResistanceApp({});
    app.setScreenCacheEnabled(true, 12, 1);
    // Preparo (como o loading fazia): emergencia nao, 0 controles.
    app.ui.connectedGamepads = 0;
    app.setEmergencyMode(false);
    for (let focus = 0; focus < 5; focus++) {
      app.ui.titleFocus = focus;
      app.render(ctx);
    }
    // Uso real: emergencia ligada (RAM alta) e 1 controle conectado.
    app.setEmergencyMode(true);
    app.ui.connectedGamepads = 1;
    app.setDiagMemoryMiB(1500);
    for (let focus = 0; focus < 5; focus++) {
      app.ui.titleFocus = focus;
      app.render(ctx);
    }
    // Navegar de ida e volta entre focos e regras tambem acerta.
    app.overlay = 'RULES';
    for (let tab = 0; tab < 4; tab++) { app.ui.rulesTab = tab; app.render(ctx); }
    for (let tab = 0; tab < 4; tab++) { app.ui.rulesTab = tab; app.render(ctx); }
    app.overlay = null;
    app.ui.titleFocus = 0;
    app.render(ctx);

    const stats = app.getScreenCacheStats();
    assert.equal(stats.misses, 5, 'v118: 1 base do titulo + 4 abas; foco nao desenha');
    assert.ok(stats.hits >= 10, `revisitas devem acertar (hits=${stats.hits})`);
    assert.equal(stats.size, 5);
  } finally { globalThis.OffscreenCanvas = previous; }
});

test('v117 pool limitado despeja de verdade e reutiliza canvas', () => {
  const { created, FakeOffscreenCanvas, ctx } = fakeCanvasHarness();
  const previous = globalThis.OffscreenCanvas;
  globalThis.OffscreenCanvas = FakeOffscreenCanvas;
  try {
    const app = new ResistanceApp({});
    app.setScreenCacheEnabled(true, 4, 1);
    for (let focus = 0; focus < 5; focus++) {
      app.ui.titleFocus = focus;
      app.render(ctx);
    }
    app.overlay = 'RULES';
    for (let tab = 0; tab < 4; tab++) { app.ui.rulesTab = tab; app.render(ctx); }
    const stats = app.getScreenCacheStats();
    assert.ok(stats.size <= 4, `pool nao passa do teto (tam=${stats.size})`);
    assert.equal(created.length, 4, 'canvas despejado e reutilizado, sem superficie nova');
  } finally { globalThis.OffscreenCanvas = previous; }
});

test('v117 pasta unica: log, save e cache dentro de the-resistance/', () => {
  assert.equal(GAME_DIR, 'sdmc:/switch/the-resistance');
  assert.equal(DIAG_LOG_PATH, 'sdmc:/switch/the-resistance/diagnostico.log');
  assert.equal(SAVE_PATH, 'sdmc:/switch/the-resistance/save.json');
  assert.equal(cacheDirForVersion('1.1.7'), 'sdmc:/switch/the-resistance/cache/v1.1.7');
  const dirs = [];
  ensureGameDirs({ mkdirSync: (d) => dirs.push(d) }, { version: '1.1.7' });
  assert.deepEqual(dirs, [
    'sdmc:/switch/the-resistance',
    'sdmc:/switch/the-resistance/cache',
    'sdmc:/switch/the-resistance/cache/v1.1.7',
  ]);
  const entry = readRoot('src/platform/switch-entry.js');
  assert.doesNotMatch(entry, /ERROR_LOG_PATH/, 'erro vai no mesmo log, sem arquivo solto');
  assert.doesNotMatch(entry, /^const SAVE_PATH = 'sdmc:\/switch\/the-resistance-save/m);
  assert.match(entry, /ensureGameDirs/);
});

test('v117 cabecalho do log traz o sistema coletado', () => {
  const header = formatDiagHeader({
    version: '1.1.7', docked: false, nroPath: 'sdmc:/switch/the-resistance-switch.nro',
    screenWidth: 1280, screenHeight: 720,
    system: {
      regime: 'aplicacao (inferido pela RAM)', ramTotalMiB: 3110, ramLivreMiB: 3000,
      motor: 'nx.js desconhecido', controles: 1, sdLivre: 'desconhecido',
      renderer: 'gpu', jit: 'off', heapLimit: '128MiB', gpuCache: '32MiB',
    },
  });
  assert.match(header, /sistema: modo=portatil tela=1280x720 regime=aplicacao/);
  assert.match(header, /ramTotal=3110MiB ramLivre=3000MiB/);
  assert.match(header, /renderer=gpu gpu_cache=32MiB jit=off heap_limit=128MiB/);
  assert.match(header, /controles=1 sdLivre=desconhecido/);
  assert.match(header, /pasta=sdmc:\/switch\/the-resistance\//);
});

test('v117 atualizador: retry com cache-bust e detalhe do erro', async () => {
  const urls = [];
  const events = [];
  let calls = 0;
  const fetchImpl = async (url) => {
    urls.push(url);
    calls++;
    if (calls < 3) throw new Error('fetch failed');
    return {
      ok: true, status: 200,
      json: async () => ({
        version: '1.1.7', sizeBytes: 64, sha256: 'a'.repeat(64),
        url: 'https://github.com/tennuca-star/the-resistance-switch-downloads/releases/download/v1.1.7/the-resistance-switch.nro',
      }),
    };
  };
  const res = await checkForUpdate({
    currentVersion: '1.1.5', fetchImpl, retryDelayMs: 0,
    onEvent: (stage, detail) => events.push(`${stage}:${detail}`),
  });
  assert.equal(res.ok, true);
  assert.equal(res.hasUpdate, true);
  assert.equal(res.remoteVersion, '1.1.7');
  assert.equal(res.attempts, 3);
  assert.ok(urls.every((u) => u.includes('manifest.json?t=')), 'cache-bust em toda tentativa');
  assert.ok(events.some((e) => e.includes('tentativa 1')), 'log detalha as tentativas');

  const fail = await checkForUpdate({
    currentVersion: '1.1.5', retryDelayMs: 0,
    fetchImpl: async () => { throw new Error('dns error'); },
  });
  assert.equal(fail.ok, false);
  assert.equal(fail.attempts, 3);
  assert.match(fail.error, /3 tentativas/);
  assert.match(fail.error, /dns error/);
});

test('v117 instalacao: backup e temporario dentro da pasta do jogo', async () => {
  const files = new Map();
  const nro = new Uint8Array(64);
  nro.set([0x4e, 0x52, 0x4f, 0x30], 16); // NRO0
  files.set('sdmc:/switch/the-resistance-switch.nro', new Uint8Array(32));
  const res = await downloadAndInstallUpdate({
    manifest: {
      version: '1.1.7', sizeBytes: 64,
      url: 'https://github.com/tennuca-star/the-resistance-switch-downloads/releases/download/v1.1.7/the-resistance-switch.nro',
    },
    targetPath: 'sdmc:/switch/the-resistance-switch.nro',
    fetchImpl: async () => ({ ok: true, status: 200, arrayBuffer: async () => nro.buffer }),
    writeBinary: (p, data) => files.set(p, data),
    renameSync: (from, to) => { files.set(to, files.get(from)); files.delete(from); },
    removeSync: (p) => files.delete(p),
    retryDelayMs: 0,
  });
  assert.equal(res.ok, true);
  assert.equal(res.backupPath, 'sdmc:/switch/the-resistance/backup.nro');
  assert.ok(files.has('sdmc:/switch/the-resistance/backup.nro'));
  assert.equal(files.has('sdmc:/switch/the-resistance-switch-backup.nro'), false);
  assert.equal(files.has('sdmc:/switch/the-resistance-switch.nro.part'), false);
});
