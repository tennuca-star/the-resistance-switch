import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

import {
  DiagnosticLog,
  MemoryGuard,
  diagHeartbeatDueMs,
  formatDiagHeader,
  formatDiagLine,
  formatMemoryUsage,
} from '../src/platform/diagnostics.js';
import {
  drawBackground,
  clearBackgroundCache,
  setBackgroundDirectMode,
  getBackgroundStats,
} from '../src/render/ui-components.js';
import { SpriteBank } from '../src/render/sprites.js';
import { ResistanceApp } from '../src/app.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');
const MiB = 1048576;

test('v112 diag: heartbeat a cada 250ms nos primeiros 10s, 1s até 60s, 10s até 600s', () => {
  assert.equal(diagHeartbeatDueMs(0, -1), true);
  assert.equal(diagHeartbeatDueMs(100, 0), false);
  assert.equal(diagHeartbeatDueMs(250, 0), true);
  assert.equal(diagHeartbeatDueMs(10000, 9750), true);
  assert.equal(diagHeartbeatDueMs(10250, 10000), false);
  assert.equal(diagHeartbeatDueMs(11000, 10000), true);
  assert.equal(diagHeartbeatDueMs(60000, 59000), true);
  assert.equal(diagHeartbeatDueMs(61000, 60000), false);
  assert.equal(diagHeartbeatDueMs(70000, 60000), true);
  assert.equal(diagHeartbeatDueMs(600000, 590000), true);
  assert.equal(diagHeartbeatDueMs(601000, 600000), false);
});

test('v112 diag: linha rica com fps, tempo de frame, delta de memória, GC, emergência e ops', () => {
  const line = formatDiagLine({
    elapsedMs: 4250,
    phase: 'TITLE',
    frames: 40,
    fps: 9.4,
    frameMsAvg: 88.2,
    frameMsMax: 141,
    lastButton: 'DOWN',
    gamepads: 1,
    errors: 0,
    memory: 'nativeHeapUsed=3014MiB',
    memoryDeltaMiBPerSec: 697,
    gcCount: 3,
    gcAvailable: true,
    emergency: true,
    spritesLoaded: 2,
    ops: 'img=40,txt=720,path=1440,grad=4,off=1',
  });
  assert.match(line, /^t=4\.25s tela=TITLE frames=40 fps=9\.4 frameMs=88\/141 botao=Baixo controles=1 erros=0/);
  assert.match(line, /memoria=nativeHeapUsed=3014MiB deltaMem=\+697MiB\/s gc=3\(sim\) emergencia=SIM sprites=2 ops=img=40,txt=720,path=1440,grad=4,off=1$/);
});

test('v112 diag: formatMemoryUsage lista todas as chaves numéricas', () => {
  const text = formatMemoryUsage({
    heapUsed: 20 * MiB,
    externalMemory: 72 * MiB,
    nativeHeapUsed: 853 * MiB,
    nativeHeapFree: 100 * MiB,
    rotulo: 'ignorar',
  });
  assert.equal(
    text,
    'heapUsed=20MiB,externalMemory=72MiB,nativeHeapUsed=853MiB,nativeHeapFree=100MiB',
  );
  assert.equal(formatMemoryUsage(null), null);
  assert.equal(formatMemoryUsage({}), null);
});

test('v112 diag: boot passo a passo e nota com stack entram no log', () => {
  const writes = [];
  const log = new DiagnosticLog({
    write: (t) => writes.push(t),
    header: formatDiagHeader({ version: '1.1.2', docked: false, nroPath: 'sdmc:/switch/the-resistance-switch.nro', screenWidth: 1280, screenHeight: 720 }),
  });
  log.boot(12, 'ctx obtido', 'nativeHeapUsed=90MiB');
  log.boot(40, 'app.init concluido', 'nativeHeapUsed=106MiB');
  assert.equal(log.tickMs(0, { phase: 'TITLE', frames: 0 }), true);
  assert.equal(log.tickMs(100, { phase: 'TITLE', frames: 1 }), false);
  assert.equal(log.tickMs(250, { phase: 'TITLE', frames: 3 }), true);
  log.note('erro em render: Out of memory\n    at render (main.js:1)\n    at loop (main.js:2)');
  const text = writes[writes.length - 1];
  assert.match(text, /boot t=12ms ctx obtido memoria=nativeHeapUsed=90MiB/);
  assert.match(text, /boot t=40ms app\.init concluido/);
  assert.match(text, /t=0\.25s tela=TITLE frames=3/);
  assert.match(text, /nota: erro em render: Out of memory/);
  assert.match(text, /at loop \(main\.js:2\)/);
});

test('v112 guard: crescimento de ~700MiB/s aciona emergência e pede GC', () => {
  const guard = new MemoryGuard();
  let r = guard.sample(0, 106 * MiB);
  assert.equal(r.emergency, false);
  r = guard.sample(1000, 853 * MiB);
  assert.equal(r.emergency, true, 'crescimento rápido demais = emergência');
  assert.equal(r.shouldGc, true);
  assert.ok(r.growthMiBPerSec > 600);
  // Emergência é trava (latch): mesmo se a memória cair, não volta sozinho.
  guard.markGc(1000, 853 * MiB);
  r = guard.sample(2000, 200 * MiB);
  assert.equal(r.emergency, true);
});

test('v112 guard: teto absoluto aciona emergência; uso estável não', () => {
  const guard = new MemoryGuard();
  assert.equal(guard.sample(0, 300 * MiB).emergency, false);
  assert.equal(guard.sample(5000, 320 * MiB).emergency, false);
  assert.equal(guard.sample(60000, 1300 * MiB).emergency, true, 'acima do teto de ~1,2GiB');
});

test('v112 guard: GC periódico quando cresce, sem pedir GC à toa', () => {
  const guard = new MemoryGuard();
  guard.sample(0, 100 * MiB);
  assert.equal(guard.sample(250, 110 * MiB).shouldGc, false);
  const r = guard.sample(500, 260 * MiB);
  assert.equal(r.shouldGc, true, 'cresceu >96MiB desde o último GC');
  guard.markGc(500, 120 * MiB);
  assert.equal(guard.sample(750, 130 * MiB).shouldGc, false);
});

function countingCtx(counter) {
  return new Proxy({}, {
    get(_t, prop) {
      if (prop === 'createLinearGradient') return () => { counter.linear++; return { addColorStop() {} }; };
      if (prop === 'createRadialGradient') return () => { counter.radial++; return { addColorStop() {} }; };
      if (prop === 'drawImage') return () => { counter.drawImage++; };
      if (prop === 'measureText') return (t) => ({ width: String(t).length * 10 });
      return () => {};
    },
    set() { return true; },
  });
}

test('v112 fundo direto (Switch): sem drawImage de tela cheia e sem gradiente novo por frame', () => {
  const counter = { linear: 0, radial: 0, drawImage: 0 };
  const ctx = countingCtx(counter);
  const animator = { ambientDots: [{ x: 10, y: 10, r: 2, color: 'rgba(0,0,0,0.1)' }] };
  setBackgroundDirectMode(true);
  try {
    clearBackgroundCache();
    drawBackground(ctx, animator, true);
    const afterFirst = { ...counter };
    assert.equal(counter.drawImage, 0, 'modo direto não usa bitmap de tela cheia');
    drawBackground(ctx, animator, true);
    drawBackground(ctx, animator, true);
    assert.equal(counter.linear, afterFirst.linear, 'gradiente linear em cache');
    assert.equal(counter.radial, afterFirst.radial, 'gradientes radiais em cache');
    assert.equal(counter.drawImage, 0);
    const stats = getBackgroundStats();
    assert.ok(stats.directPaints >= 3);
    assert.equal(stats.bitmapDraws, 0);
  } finally {
    setBackgroundDirectMode(false);
    clearBackgroundCache();
  }
});

test('v112 sprites: modo só-vetor (emergência) não chama drawImage', () => {
  const bank = new SpriteBank();
  bank._images.set('resistance_shield', { width: 256, height: 256 });
  assert.equal(bank.loadedCount(), 1);
  const counter = { linear: 0, radial: 0, drawImage: 0 };
  const ctx = countingCtx(counter);
  bank.draw(ctx, 'resistance_shield', 0, 0, 122);
  assert.equal(counter.drawImage, 1);
  bank.setVectorOnly(true);
  bank.draw(ctx, 'resistance_shield', 0, 0, 122);
  assert.equal(counter.drawImage, 1, 'emergência desenha vetor, sem imagem');
});

test('v112 app: emergência degrada o desenho e aparece no diagnóstico', () => {
  const app = new ResistanceApp({});
  app.init();
  assert.equal(app.isEmergencyMode(), false);
  app.setEmergencyMode(true);
  assert.equal(app.isEmergencyMode(), true);
  const info = app.getDiagnostics();
  assert.equal(info.emergency, true);
  assert.equal(typeof info.spritesLoaded, 'number');
  const texts = [];
  const ctx = new Proxy({}, {
    get(_t, prop) {
      if (prop === 'measureText') return (t) => ({ width: String(t).length * 8 });
      if (prop === 'fillText') return (t) => texts.push(String(t));
      if (prop === 'createLinearGradient' || prop === 'createRadialGradient') return () => ({ addColorStop() {} });
      return () => {};
    },
    set() { return true; },
  });
  app.setDiagMemoryMiB(853);
  app.render(ctx);
  assert.ok(texts.some((t) => /diag \d+s mem=853MiB botao:/.test(t)), texts.join(' | '));
});

test('v112 app: chave de frame só muda quando algo muda (desenho sob demanda)', () => {
  const app = new ResistanceApp({});
  app.init();
  const k1 = app.renderFrameKey();
  assert.equal(app.renderFrameKey(), k1, 'sem mudança, mesma chave');
  app.animator.time += 0.05;
  assert.equal(app.renderFrameKey(), k1, 'animação quantizada: 50ms não redesenha');
  app.animator.time += 5;
  assert.equal(app.renderFrameKey(), k1, 'v1.1.3: tela parada não redesenha (log real: +70MiB/frame)');
  app.animator.spawnPulseRing(640, 360);
  const kAnim = app.renderFrameKey();
  app.animator.time += 0.25;
  assert.notEqual(app.renderFrameKey(), kAnim, 'animação transiente redesenha em passos');
  app.animator.rings.length = 0;
  const k2 = app.renderFrameKey();
  app.ui.titleFocus = 1;
  assert.notEqual(app.renderFrameKey(), k2, 'foco mudou redesenha na hora');
});

test('v112 ini/entry: GC exposto, boot logado, contadores e emergência ligados', () => {
  const ini = readRoot('nxjs.ini');
  assert.match(ini, /^jit=off$/m);
  assert.match(ini, /^mode=cpu$/m);
  assert.match(ini, /^flags=.*--expose-gc/m);
  const entry = readRoot('src/platform/switch-entry.js');
  assert.match(entry, /MemoryGuard/);
  assert.match(entry, /setBackgroundDirectMode\(true\)/);
  assert.match(entry, /globalThis\.gc/);
  assert.match(entry, /setEmergencyMode\(true\)/);
  assert.match(entry, /renderFrameKey\(\)/);
  assert.match(entry, /boot\(/);
});
