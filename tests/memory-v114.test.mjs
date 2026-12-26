import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

import { ResistanceApp } from '../src/app.js';
import {
  drawBackground,
  drawFocusGlowRect,
  drawRoundedRect,
  setEconomyRenderMode,
  setBackgroundDirectMode,
  isEconomyRenderMode,
  getBackgroundStats,
} from '../src/render/ui-components.js';
import { setFont, font } from '../src/render/theme.js';
import { formatDiagHeader, formatDiagLine } from '../src/platform/diagnostics.js';
import { shouldReportProgress } from '../src/platform/updater.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');

// v1.1.4: a v1.1.3 estabilizou parada (54s), mas cada interacao/redesenho
// acumulava ~70-200MiB permanentes (1030MiB parado, 1228MiB ao abrir
// regras/configuracoes). Memoria so acumula, nunca esquece. Defesa:
// cache de telas em bitmap reutilizavel (revisitar estado = 1 drawImage),
// render economico no Switch (sem gradientes/glow empilhado), bissecao
// por camada no log e progresso do atualizador limitado.

function countingCtx(counter) {
  return new Proxy({}, {
    get(_target, prop) {
      if (prop === 'measureText') return (t) => ({ width: String(t).length * 8 });
      if (prop === 'createLinearGradient' || prop === 'createRadialGradient') {
        return () => { counter.gradients++; return { addColorStop() {} }; };
      }
      return (...args) => {
        counter[prop] = (counter[prop] || 0) + 1;
        counter.lastArgs = args;
      };
    },
    set() { return true; },
  });
}

function installFakeOffscreen() {
  const created = [];
  class FakeOffscreenCanvas {
    constructor(w, h) {
      this.width = w;
      this.height = h;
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

test('v114 cache: revisitar estado desenha so drawImage + contador (sem redesenho completo)', () => {
  const fake = installFakeOffscreen();
  try {
    setBackgroundDirectMode(true);
    const app = new ResistanceApp({});
    app.init();
    app.setScreenCacheEnabled(true);

    const screen1 = { gradients: 0 };
    app.render(countingCtx(screen1));
    assert.equal(app.getScreenCacheStats().misses, 1, 'primeiro desenho e miss (completo)');
    assert.equal(screen1.drawImage, 1, 'miss termina com 1 drawImage para a tela');

    app.ui.titleFocus = 1;
    app._invalidateFrameKey();
    app.render(countingCtx({ gradients: 0 }));
    assert.equal(app.getScreenCacheStats().misses, 1, 'v118: foco novo reaproveita a base (hit)');

    app.ui.titleFocus = 0;
    app._invalidateFrameKey();
    const screen3 = { gradients: 0 };
    app.render(countingCtx(screen3));
    const stats = app.getScreenCacheStats();
    assert.equal(stats.hits, 2, 'foco e moldura por cima da base: so hits');
    assert.equal(screen3.drawImage, 1, 'hit = 1 drawImage');
    assert.ok((screen3.fillText || 0) <= 1, `hit so desenha o contador diag (fillText=${screen3.fillText})`);
    assert.ok((screen3.fill || 0) + (screen3.stroke || 0) <= 5, 'hit so desenha a moldura de foco');
    assert.ok(fake.created.length <= 2, 'canvases do pool sao reutilizados');
    assert.ok(app._hitBoxes.length > 0, 'hitboxes restauradas no hit');
  } finally {
    setBackgroundDirectMode(false);
    fake.restore();
  }
});

test('v114 cache: pool limitado reutiliza canvas ao evictar (sem superficie nova por estado)', () => {
  const fake = installFakeOffscreen();
  try {
    setBackgroundDirectMode(true);
    const app = new ResistanceApp({});
    app.init();
    app.setScreenCacheEnabled(true, 2);
    for (let i = 0; i < 6; i++) {
      app.ui.titleFocus = i % 3;
      app.ui.rulesTab = i;
      app.overlay = i % 2 ? 'RULES' : null;
      app._invalidateFrameKey();
      app.render(countingCtx({ gradients: 0 }));
    }
    assert.ok(fake.created.length <= 2, `pool de 2 canvases, criados=${fake.created.length}`);
    assert.ok(app.getScreenCacheStats().size <= 2);
  } finally {
    setBackgroundDirectMode(false);
    fake.restore();
  }
});

test('v114 chave: mensagem do atualizador e selecao mudam a chave (sem tela velha)', () => {
  const app = new ResistanceApp({});
  app.init();
  // v1.1.7: mensagem do atualizador só entra na chave onde ela aparece
  // (aba ATUALIZAÇÕES das regras); fora dela não quebra o cache.
  app.overlay = 'RULES';
  app.ui.rulesTab = 4;
  const k1 = app.renderFrameKey();
  app.ui.updater.message = 'Baixando v1.1.4... 40%';
  app._invalidateFrameKey();
  assert.notEqual(app.renderFrameKey(), k1, 'progresso do atualizador redesenha');
  const k2 = app.renderFrameKey();
  app.engine.state.proposedTeam = [0, 1];
  app._invalidateFrameKey();
  assert.notEqual(app.renderFrameKey(), k2, 'selecao de equipe redesenha');
});

test('v114 camadas: hooks registram fundo/tela/overlay/diag na ordem', () => {
  const app = new ResistanceApp({});
  app.init();
  const layers = [];
  app.render(countingCtx({ gradients: 0 }), { onLayer: (name) => layers.push(name) });
  assert.deepEqual(layers, ['fundo', 'tela', 'overlay', 'diag']);
});

test('v114 economico: fundo chapado sem gradiente/dot e glow unico', () => {
  try {
    setEconomyRenderMode(true);
    setBackgroundDirectMode(true);
    assert.equal(isEconomyRenderMode(), true);
    const counter = { gradients: 0 };
    const before = getBackgroundStats();
    drawBackground(countingCtx(counter), { ambientDots: [{ x: 1, y: 1, r: 2, color: '#fff' }] }, true);
    assert.equal(counter.gradients, 0, 'sem gradiente novo no fundo economico');
    assert.equal(counter.fillRect, 1, 'fundo = 1 fillRect chapado');
    assert.equal(counter.arc || 0, 0, 'sem dots ambientes');
    const glowCounter = { gradients: 0 };
    drawFocusGlowRect(countingCtx(glowCounter), 100, 100, 200, 60, 14, 12);
    assert.equal(glowCounter.fill, 1, 'glow economico = 1 fill (era 3 empilhados)');
    assert.ok(getBackgroundStats().directPaints >= before.directPaints);
  } finally {
    setEconomyRenderMode(false);
    setBackgroundDirectMode(false);
  }
});

test('v114 Path2D: retangulo arredondado reutiliza path em cache', () => {
  let constructions = 0;
  class FakePath2D {
    constructor() { constructions++; }
    moveTo() {} lineTo() {} quadraticCurveTo() {} closePath() {}
  }
  const previous = globalThis.Path2D;
  globalThis.Path2D = FakePath2D;
  try {
    const counter = { gradients: 0 };
    const ctx = countingCtx(counter);
    drawRoundedRect(ctx, 10, 10, 200, 60, 12, '#111827', '#334155', 2);
    drawRoundedRect(ctx, 10, 10, 200, 60, 12, '#111827', '#334155', 2);
    assert.equal(constructions, 1, 'mesma geometria = 1 Path2D');
    assert.equal(counter.beginPath || 0, 0, 'sem beginPath repetido');
  } finally {
    globalThis.Path2D = previous;
  }
});

test('v114 fonte: setFont nao reatribui a mesma fonte no mesmo ctx', () => {
  let assignments = 0;
  const ctx = {};
  Object.defineProperty(ctx, 'font', {
    get() { return this._font; },
    set(v) { assignments++; this._font = v; },
  });
  setFont(ctx, font(15, '700'));
  setFont(ctx, font(15, '700'));
  setFont(ctx, font(16, '700'));
  assert.equal(assignments, 2, 'fonte igual nao reparseia');
});

test('v114 atualizador: progresso no maximo a cada 500ms ou 5%', () => {
  assert.equal(shouldReportProgress(null, 0, 0), true, 'primeiro reporte sempre');
  assert.equal(shouldReportProgress({ atMs: 0, pct: 0 }, 100, 2), false, 'cedo e pouco: nao redesenha');
  assert.equal(shouldReportProgress({ atMs: 0, pct: 0 }, 100, 5), true, '+5% redesenha');
  assert.equal(shouldReportProgress({ atMs: 0, pct: 0 }, 500, 1), true, '500ms redesenha');
  assert.equal(shouldReportProgress({ atMs: 0, pct: 95 }, 100, 100), true, '100% sempre');
});

test('v114 diag: cabecalho e linha citam cache/economico e delta por desenho', () => {
  const header = formatDiagHeader({ version: '1.1.4', docked: false, nroPath: 'x.nro', screenWidth: 1280, screenHeight: 720 });
  assert.match(header, /cache base\+foco/);
  const line = formatDiagLine({
    elapsedMs: 54000, phase: 'TITLE', frames: 20, lastButton: 'DOWN',
    gamepads: 1, errors: 0, memory: 'nativeHeapUsed=1030MiB',
    cache: 'hit=12,miss=5,drawImg=17,completo=5',
  });
  assert.match(line, /cache=hit=12,miss=5/);
});

test('v114 entry: liga cache+economico e loga delta por desenho/camada', () => {
  const entry = readRoot('src/platform/switch-entry.js');
  assert.match(entry, /setEconomyRenderMode\(true\)/);
  assert.match(entry, /setScreenCacheEnabled\(true/);
  assert.match(entry, /desenho#/);
  assert.match(entry, /camadas/);
  assert.match(entry, /onLayer/);
});
