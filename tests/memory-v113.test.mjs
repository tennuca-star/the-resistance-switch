import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

import {
  MemoryGuard,
  MEMORY_GUARD_CEILING_BYTES,
  MEMORY_GUARD_GC_GROWTH_BYTES,
  formatDiagHeader,
  formatDiagLine,
} from '../src/platform/diagnostics.js';
import { ResistanceApp } from '../src/app.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');
const MiB = 1048576;

// v1.1.3: a v1.1.2 aguentou ~12s (antes ~6s) com ~290MiB no contador e
// ainda fechou. Pesquisa (docs nx.js + yttd-nx): heap do V8 limitado via
// [memory] heap_limit força GC por pressão; GC forçado precisa ser bem
// mais frequente que o crescimento; emergência bem antes de 1,2GiB.

test('v113 ini: heap_limit pequeno força GC por pressão + threadpool enxuto', () => {
  const ini = readRoot('nxjs.ini');
  assert.match(ini, /^\[memory\]$/m);
  assert.match(ini, /^heap_limit=128MiB$/m);
  assert.match(ini, /^\[threadpool\]$/m);
  assert.match(ini, /^size=2$/m);
  assert.match(ini, /^jit=off$/m);
  assert.match(ini, /^mode=cpu$/m);
  assert.match(ini, /^flags=.*--expose-gc/m);
});

test('v113 guard: teto de emergência bem antes de 1,2GiB', () => {
  assert.ok(MEMORY_GUARD_CEILING_BYTES <= 512 * MiB);
  const guard = new MemoryGuard();
  assert.equal(guard.sample(0, 200 * MiB).emergency, false);
  assert.equal(guard.sample(10000, 520 * MiB).emergency, true, 'passou de ~512MiB = emergência');
});

test('v113 guard: GC bem mais frequente (crescimento pequeno já coleta)', () => {
  assert.ok(MEMORY_GUARD_GC_GROWTH_BYTES <= 24 * MiB);
  const guard = new MemoryGuard();
  guard.sample(0, 150 * MiB);
  assert.equal(guard.sample(200, 180 * MiB).shouldGc, true, '+30MiB já pede GC');
});

test('v113 guard: baseline pós-GC usa a memória DEPOIS da coleta (sem catraca)', () => {
  const guard = new MemoryGuard();
  guard.sample(0, 150 * MiB);
  assert.equal(guard.sample(200, 185 * MiB).shouldGc, true);
  // GC liberou de 185 para 160MiB: a próxima coleta é a partir de 160,
  // não do pico de 185 (senão o teto sobe a cada ciclo até estourar).
  guard.markGc(200, 185 * MiB, 160 * MiB);
  assert.equal(guard.sample(400, 180 * MiB).shouldGc, false, '+20MiB sobre o pós-GC ainda não');
  assert.equal(guard.sample(600, 200 * MiB).shouldGc, true, '+40MiB sobre o pós-GC coleta de novo');
  assert.equal(guard.lastGcFreedMiB, 25);
});

test('v113 guard: crescimento rápido aciona emergência cedo', () => {
  const guard = new MemoryGuard();
  guard.sample(0, 150 * MiB);
  const r = guard.sample(1000, 350 * MiB); // +200MiB/s
  assert.equal(r.emergency, true);
  assert.equal(r.shouldGc, true);
});

test('v113 diag: linha mostra GC liberado/tempo e cabeçalho cita heap_limit', () => {
  const line = formatDiagLine({
    elapsedMs: 12000, phase: 'TITLE', frames: 60, lastButton: null,
    gamepads: 1, errors: 0, memory: 'nativeHeapUsed=290MiB',
    gcCount: 40, gcAvailable: true, gcFreedMiB: 85, gcMsAvg: 6, gcMsMax: 21,
    emergency: false, spritesLoaded: 12,
  });
  assert.match(line, /gc=40\(sim\) gcLiberou=85MiB gcMs=6\/21/);
  const header = formatDiagHeader({ version: '1.1.3', docked: false, nroPath: 'x.nro', screenWidth: 1280, screenHeight: 720 });
  assert.match(header, /heap_limit=128MiB/);
});

test('v113 app: animação quantizada a 200ms (metade dos redesenhos)', () => {
  const app = new ResistanceApp({});
  app.init();
  const k1 = app.renderFrameKey();
  app.animator.time += 0.15;
  assert.equal(app.renderFrameKey(), k1, '150ms não redesenha');
  app.animator.time += 0.1;
  assert.notEqual(app.renderFrameKey(), k1, 'passo de 200ms redesenha');
  const k2 = app.renderFrameKey();
  app.ui.titleFocus = 1;
  assert.notEqual(app.renderFrameKey(), k2, 'foco redesenha na hora');
});

test('v113 entry: GC mede antes/depois e registra no log', () => {
  const entry = readRoot('src/platform/switch-entry.js');
  assert.match(entry, /gcLiberou|lastGcFreedMiB/);
  assert.match(entry, /markGc\(nowMs, beforeBytes, afterBytes\)/);
});
