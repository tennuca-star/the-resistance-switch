import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import { THEME, font, displayFont } from '../src/render/theme.js';
import { drawBackground, clearBackgroundCache } from '../src/render/ui-components.js';
import { SpriteBank } from '../src/render/sprites.js';
import { SoundFX } from '../src/audio/sound-fx.js';

const repoRoot = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');

function readSrc(rel) {
  return fs.readFileSync(path.join(repoRoot, rel), 'utf8');
}

function listRenderFiles(dir) {
  const out = [];
  for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
    const full = path.join(dir, entry.name);
    if (entry.isDirectory()) out.push(...listRenderFiles(full));
    else if (entry.name.endsWith('.js')) out.push(full);
  }
  return out;
}

test('perf: nenhum shadowBlur > 0 nos arquivos de render (glow é alfa empilhado)', () => {
  const files = listRenderFiles(path.join(repoRoot, 'src/render'));
  assert.ok(files.length >= 8);
  for (const file of files) {
    const src = fs.readFileSync(file, 'utf8');
    assert.doesNotMatch(
      src,
      /shadowBlur\s*=\s*[1-9]/,
      `${path.relative(repoRoot, file)} ainda usa shadowBlur > 0`,
    );
  }
});

test('perf: font/displayFont têm cache e famílias curtas', () => {
  assert.equal(font(14, '700'), font(14, '700'));
  assert.equal(font(14), font(14, '700'));
  assert.equal(displayFont(22, '900'), displayFont(22, '900'));
  assert.notEqual(font(14, '700'), font(15, '700'));
  assert.match(font(14, '700'), /^700 14px /);
  assert.match(displayFont(22, '900'), /^900 22px /);
  // Famílias curtas: nada de listas de ~110 chars reparseadas por frame.
  assert.ok(THEME.FONT_FAMILY.length <= 30, THEME.FONT_FAMILY);
  assert.ok(THEME.DISPLAY_FONT.length <= 30, THEME.DISPLAY_FONT);
  assert.match(THEME.FONT_FAMILY, /sans-serif/);
  assert.match(THEME.DISPLAY_FONT, /sans-serif/);
});

function createCountingCtx(counter) {
  return new Proxy({}, {
    get(_target, prop) {
      if (prop === 'createLinearGradient') {
        return () => {
          counter.linear++;
          return { addColorStop() {} };
        };
      }
      if (prop === 'createRadialGradient') {
        return () => {
          counter.radial++;
          return { addColorStop() {} };
        };
      }
      if (prop === 'drawImage') {
        return () => { counter.drawImage++; };
      }
      if (prop === 'measureText') return (t) => ({ width: String(t).length * 10 });
      return () => {};
    },
    set() { return true; },
  });
}

test('perf: drawBackground pré-renderiza 1x e reutiliza o bitmap (sem gradiente novo no 2º frame)', () => {
  const offscreenCounter = { linear: 0, radial: 0, drawImage: 0 };
  const mainCounter = { linear: 0, radial: 0, drawImage: 0 };
  const previousOffscreen = globalThis.OffscreenCanvas;
  globalThis.OffscreenCanvas = class MockOffscreenCanvas {
    constructor(width, height) {
      this.width = width;
      this.height = height;
    }
    getContext() {
      return createCountingCtx(offscreenCounter);
    }
  };
  try {
    clearBackgroundCache();
    const ctx = createCountingCtx(mainCounter);
    const animator = { ambientDots: [{ x: 10, y: 10, r: 2, color: 'rgba(0,0,0,0.1)' }] };

    drawBackground(ctx, animator, true);
    const afterFirst = { ...offscreenCounter };
    assert.equal(afterFirst.linear, 1, '1º frame cria o gradiente linear no offscreen');
    assert.equal(afterFirst.radial, 2, '1º frame cria os 2 radiais no offscreen');
    assert.equal(mainCounter.linear + mainCounter.radial, 0, 'ctx principal não cria gradiente');
    assert.equal(mainCounter.drawImage, 1);

    drawBackground(ctx, animator, true);
    drawBackground(ctx, animator, true);
    assert.equal(offscreenCounter.linear, afterFirst.linear, '2º frame não cria gradiente linear novo');
    assert.equal(offscreenCounter.radial, afterFirst.radial, '2º frame não cria gradiente radial novo');
    assert.equal(mainCounter.drawImage, 3, 'frames seguintes são só drawImage + dots');
  } finally {
    clearBackgroundCache();
    if (previousOffscreen === undefined) delete globalThis.OffscreenCanvas;
    else globalThis.OffscreenCanvas = previousOffscreen;
  }
});

test('perf: loop do switch-entry é blindado (try/catch, finally com rAF, teto de erros, log único)', () => {
  const src = readSrc('src/platform/switch-entry.js');
  assert.match(src, /try\s*\{[^}]*app\.update\(dt, readPads\(\)\)/s, 'update dentro de try/catch');
  assert.match(src, /app\.render\(ctx[,)]/, 'render presente');
  assert.match(src, /finally\s*\{\s*requestAnimationFrame\(loop\);/, 'rAF sempre reagendado no finally');
  assert.match(src, /MAX_CONSECUTIVE_RENDER_ERRORS\s*=\s*120/, 'teto de 120 erros seguidos');
  assert.match(src, /renderDisabled\s*=\s*true/, 'desliga render após o teto, mantendo update');
  assert.match(src, /diagLog\.note\(`erro em/, 'erro no log unico da pasta do jogo');
  assert.doesNotMatch(src, /ERROR_LOG_PATH/, 'sem arquivo de erro solto');
  assert.doesNotMatch(src, /Array\.from\(navigator\.getGamepads/, 'sem Array.from de pads por frame');
});

test('perf: platform do switch-entry expõe nroPath/renameSync/removeSync/statSync com guardas', () => {
  const src = readSrc('src/platform/switch-entry.js');
  assert.match(src, /nroPath:\s*detectNroPath\(\)/);
  assert.match(src, /Switch\.argv/, 'nroPath vem de Switch.argv[0]');
  assert.match(src, /\\\.nro\$/i, 'só aceita caminho terminado em .nro');
  assert.match(src, /renameSync:\s*\(from, to\)/);
  assert.match(src, /removeSync:\s*\(filePath\)/);
  assert.match(src, /statSync:\s*\(filePath\)/);
  assert.match(src, /typeof Switch !== 'undefined'/, 'guardas typeof Switch');
  assert.match(src, /indisponível/, 'throw claro se indisponível');
  // Nomes existentes preservados.
  assert.match(src, /writeBinary:/);
  assert.match(src, /spriteBaseUrl:/);
});

test('perf: SpriteBank desenha com coordenadas inteiras e carrega no máximo 2 por vez', () => {
  const bank = new SpriteBank();
  const drawn = [];
  const ctx = new Proxy({}, {
    get(_target, prop) {
      if (prop === 'drawImage') return (_img, x, y, w, h) => drawn.push([x, y, w, h]);
      return () => {};
    },
    set() { return true; },
  });
  bank._images.set('leader_crown', { width: 256, height: 256 });
  bank.draw(ctx, 'leader_crown', 10.6, 20.4, 63.7);
  assert.deepEqual(drawn, [[11, 20, 64, 64]]);

  // Escalonamento: com Image mock que nunca dispara onload, só 2 começam.
  const started = [];
  const previousImage = globalThis.Image;
  globalThis.Image = class MockImage {
    set src(value) { started.push(value); }
  };
  try {
    const bank2 = new SpriteBank();
    bank2.loadAll('romfs:/sprites');
    assert.equal(started.length, 2, 'só 2 decodes disparam de uma vez');
  } finally {
    if (previousImage === undefined) delete globalThis.Image;
    else globalThis.Image = previousImage;
  }
});

test('perf: SoundFX.unlock tolera resume() sem Promise e é idempotente; play desconecta no onended', () => {
  const sfx = new SoundFX();
  let resumeCalls = 0;
  sfx._ctx = {
    state: 'suspended',
    resume() { resumeCalls++; return undefined; }, // nx.js: sem Promise
  };
  assert.doesNotThrow(() => { sfx.unlock(); sfx.unlock(); });
  assert.equal(resumeCalls, 2);

  // resume() que lança também não pode escapar.
  sfx._ctx = { state: 'suspended', resume() { throw new Error('boom'); } };
  assert.doesNotThrow(() => sfx.unlock());

  // onended desconecta source + gain.
  const disconnected = [];
  const fakeSrc = {
    buffer: null,
    onended: null,
    connect() {},
    disconnect() { disconnected.push('src'); },
    start() {},
  };
  const fakeGain = {
    gain: { value: 0 },
    connect() {},
    disconnect() { disconnected.push('gain'); },
  };
  const sfx2 = new SoundFX();
  sfx2._ctx = {
    state: 'running',
    destination: {},
    createBufferSource: () => fakeSrc,
    createGain: () => fakeGain,
    createBuffer: (_ch, length) => ({ getChannelData: () => new Float32Array(length) }),
  };
  sfx2.play('move');
  assert.equal(typeof fakeSrc.onended, 'function');
  fakeSrc.onended();
  assert.deepEqual(disconnected.sort(), ['gain', 'src']);
});

test('perf: desenho limitado a ~30 fps no Switch, input a cada frame', () => {
  const src = readSrc('src/platform/switch-entry.js');
  assert.match(src, /TARGET_RENDER_FPS\s*=\s*30/, 'teto padrão de 30 fps');
  assert.match(src, /RENDER_INTERVAL_MS\s*=\s*1000 \/ TARGET_RENDER_FPS/);
  assert.match(src, /now - lastRenderAt >= RENDER_INTERVAL_MS - 2/, 'gate de desenho por tempo');
  // update (input) acontece antes e fora do gate de desenho.
  assert.ok(src.indexOf('app.update(dt, readPads())') < src.indexOf('now - lastRenderAt'),
    'input roda a cada frame, antes do gate de 30 fps');
  // Simulação do gate com rAF de 60 Hz por 2 segundos: ~60 desenhos, não 120.
  const interval = 1000 / 30;
  let last = -Infinity; let draws = 0;
  for (let t = 0; t < 2000; t += 1000 / 60) {
    if (t - last >= interval - 2) { draws++; last = t; }
  }
  assert.ok(draws >= 58 && draws <= 62, `esperado ~60 desenhos em 2s, veio ${draws}`);
});
