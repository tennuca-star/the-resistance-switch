import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { ResistanceApp } from '../src/app.js';
import { setBackgroundDirectMode, setEconomyRenderMode } from '../src/render/ui-components.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');

// v1.1.8: log real da v1.1.7 — cache acerta (hit=288, hit delta=0), mas
// cada miss/desenho completo custa +~114MiB permanentes (camada tela
// +99,8MiB), mesmo em GPU. 16 estados novos -> arena ~1.333MiB, pico
// 2.173MiB. Foco nao e tela nova: base estatica 1x por tela/aba e foco
// como moldura pequena por cima do bitmap (drawImage + regiao), sem
// bitmap fullscreen por foco. Meta: menu+regras+config+atualizacoes
// com misses de um digito.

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

test('v118 foco nao e tela nova: menu+regras+config+atualizacoes misses de um digito', () => {
  const fake = installFakeOffscreen();
  try {
    setBackgroundDirectMode(true);
    const app = new ResistanceApp({});
    app.init();
    app.setScreenCacheEnabled(true, 12, 1);
    const ctx = () => countingCtx({ gradients: 0 });

    // Menu: 100+ cliques de foco, 1 base so.
    for (let i = 0; i < 120; i++) {
      app.ui.titleFocus = i % 4;
      app.render(ctx());
    }
    assert.equal(app.getScreenCacheStats().misses, 1, 'menu inteiro = 1 base');

    // Regras: 5 abas = 5 bases; foco de config/atualizacoes nao cria base.
    app.overlay = 'RULES';
    for (let cycle = 0; cycle < 10; cycle++) {
      for (let tab = 0; tab < 5; tab++) {
        app.ui.rulesTab = tab;
        app.ui.pauseFocus = cycle % 7;
        app.ui.updateFocus = cycle % 3;
        app.render(ctx());
      }
    }
    assert.equal(app.getScreenCacheStats().misses, 6, 'titulo + 5 abas');

    // Setup: 3 abas = 3 bases; foco nas linhas/cards nao cria base.
    app.overlay = null;
    app.engine.state.phase = 'SETUP';
    for (let cycle = 0; cycle < 10; cycle++) {
      for (let tab = 0; tab < 3; tab++) {
        app.ui.setupTab = tab;
        app.ui.setupFocus = cycle % 7;
        app.render(ctx());
      }
    }
    const stats = app.getScreenCacheStats();
    assert.ok(stats.misses <= 9, `misses de um digito (misses=${stats.misses})`);
    assert.ok(stats.hits > 180, `resto e hit (hits=${stats.hits})`);
    assert.ok(fake.created.length <= 9, `sem superficie nova por foco (${fake.created.length})`);
  } finally {
    setBackgroundDirectMode(false);
    fake.restore();
  }
});

test('v118 hit com foco: drawImage + moldura pequena, sem texto/path de tela', () => {
  const fake = installFakeOffscreen();
  try {
    setBackgroundDirectMode(true);
    setEconomyRenderMode(true); // como no Switch: glow unico
    const app = new ResistanceApp({});
    app.init();
    app.setScreenCacheEnabled(true, 12, 1);
    app.render(countingCtx({ gradients: 0 }));
    app.ui.titleFocus = 2;
    const screen = { gradients: 0 };
    app.render(countingCtx(screen));
    assert.equal(app.getScreenCacheStats().hits, 1);
    assert.equal(screen.drawImage, 1, 'base reaproveitada');
    assert.ok((screen.fillText || 0) <= 1, 'so o contador diag escreve texto');
    assert.ok((screen.fill || 0) + (screen.stroke || 0) <= 4,
      `moldura de foco e regiao pequena (fill=${screen.fill} stroke=${screen.stroke})`);
    assert.ok(app._hitBoxes.length > 0, 'hitboxes da base restauradas');
  } finally {
    setEconomyRenderMode(false);
    setBackgroundDirectMode(false);
    fake.restore();
  }
});

test('v118 chave de frame muda com foco, chave de cena nao', () => {
  const app = new ResistanceApp({});
  app.init();
  const scene = app._sceneKey();
  const frame = app.renderFrameKey();
  app.ui.titleFocus = 1;
  assert.equal(app._sceneKey(), scene, 'foco fora da chave da base');
  assert.notEqual(app.renderFrameKey(), frame, 'foco redesenha a moldura na hora');
  app.overlay = 'RULES';
  app.ui.rulesTab = 3;
  const scene2 = app._sceneKey();
  app.ui.pauseFocus = 4;
  assert.equal(app._sceneKey(), scene2, 'foco de config fora da base');
});

test('v118 entry: base+foco documentados, pool cobre as bases', () => {
  const entry = readRoot('src/platform/switch-entry.js');
  assert.match(entry, /setScreenCacheEnabled\(true, 12, 1\)/);
  const app = readRoot('src/app.js');
  assert.match(app, /_drawFocusOverlay/);
  assert.doesNotMatch(app, /titleFocus: inTitle \? ui\.titleFocus/);
});
