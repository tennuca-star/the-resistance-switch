import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';

import * as buildSwitch from '../scripts/build-switch.mjs';
import * as buildWeb from '../scripts/build-offline-html.mjs';
import { buildManifest, createUpdateServer, sha256OfFile } from '../scripts/pc-update-server.mjs';
import { resolveNextVersion, compareVersions } from '../scripts/bump-version.mjs';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');

test('romfs/nxjs.ini existe em modo seguro [v8] jit=off e [renderer] mode=gpu', () => {
  const ini = readRoot('romfs/nxjs.ini');
  const rootIni = readRoot('nxjs.ini');
  assert.match(rootIni, /^jit=off$/m);
  assert.match(rootIni, /^mode=gpu$/m);
  assert.match(ini, /^\[v8\]$/m);
  assert.match(ini, /^jit=off$/m);
  assert.match(ini, /^\[renderer\]$/m);
  assert.match(ini, /^mode=gpu$/m);
});

test('ensureNxjsIni copia o nxjs.ini da raiz para romfs/ e falha se faltar', () => {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nxjs-ini-'));
  try {
    assert.throws(() => buildSwitch.ensureNxjsIni(tmp), /nxjs\.ini não encontrado/);
    fs.writeFileSync(path.join(tmp, 'nxjs.ini'), '[v8]\njit=off\nflags=--expose-gc\n\n[memory]\nheap_limit=128MiB\n\n[renderer]\nmode=gpu\n');
    const dest = buildSwitch.ensureNxjsIni(tmp);
    assert.equal(dest, path.join(tmp, 'romfs', 'nxjs.ini'));
    assert.match(fs.readFileSync(dest, 'utf8'), /\[renderer\]/);
    // Incompleto também falha alto.
    fs.writeFileSync(path.join(tmp, 'nxjs.ini'), '[v8]\njit=off\n');
    assert.throws(() => buildSwitch.ensureNxjsIni(tmp), /incompleto/);
  } finally {
    fs.rmSync(tmp, { recursive: true, force: true });
  }
});

test('os dois builds rejeitam colisão de nomes de nível superior entre módulos', () => {
  const colliding = [
    { relPath: 'src/a.js', code: 'const MESMO_NOME = 1;\nfunction ajuda() {}' },
    { relPath: 'src/b.js', code: 'const MESMO_NOME = 2;' },
  ];
  for (const build of [buildSwitch, buildWeb]) {
    assert.throws(
      () => build.assertNoTopLevelCollisions(colliding),
      /Colisão de nomes.*MESMO_NOME.*src\/a\.js, src\/b\.js/s,
    );
    assert.doesNotThrow(() => build.assertNoTopLevelCollisions([
      { relPath: 'src/a.js', code: 'const UM = 1;' },
      { relPath: 'src/b.js', code: 'const DOIS = 2;\n  const UM = 3; // indentado: não é topo' },
    ]));
  }
});

test('stripModuleSyntax remove import/export válidos e falha alto no residual', () => {
  for (const build of [buildSwitch, buildWeb]) {
    const ok = build.stripModuleSyntax(
      "import { X } from './x.js';\nimport './efeito.js';\nexport const Y = 1;\nexport { Y };\n",
      'src/ok.js',
    );
    assert.doesNotMatch(ok, /^\s*(import|export)\b/m);
    assert.match(ok, /const Y = 1;/);
    assert.throws(
      () => build.stripModuleSyntax('export default 42;', 'src/ruim.js'),
      /import\/export residual em src\/ruim\.js/,
    );
  }
});

test('MODULE_ORDER dos dois builds cobre src/ inteiro (exceto o entry do outro build)', () => {
  assert.doesNotThrow(() => buildSwitch.assertModuleOrderCoversSrc());
  assert.doesNotThrow(() => buildWeb.assertModuleOrderCoversSrc());
  // Fixture temporária: arquivo em src/ fora do order, item sobrando e entry trocado falham.
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'module-order-'));
  try {
    fs.mkdirSync(path.join(tmp, 'src'), { recursive: true });
    fs.writeFileSync(path.join(tmp, 'src', 'a.js'), 'export const A = 1;');
    fs.writeFileSync(path.join(tmp, 'src', 'novo.js'), 'export const NOVO = 1;');
    assert.throws(
      () => buildSwitch.assertModuleOrderCoversSrc({ root: tmp, moduleOrder: ['src/a.js'], exclude: [] }),
      /NÃO está no MODULE_ORDER.*src\/novo\.js/s,
    );
    assert.throws(
      () => buildSwitch.assertModuleOrderCoversSrc({
        root: tmp,
        moduleOrder: ['src/a.js', 'src/novo.js', 'src/sumiu.js'],
        exclude: [],
      }),
      /NÃO existe em src\/: src\/sumiu\.js/,
    );
    assert.throws(
      () => buildSwitch.assertModuleOrderCoversSrc({
        root: tmp,
        moduleOrder: ['src/a.js', 'src/novo.js'],
        exclude: ['src/novo.js'],
      }),
      /entry do outro build/,
    );
  } finally {
    fs.rmSync(tmp, { recursive: true, force: true });
  }
});

test('validateBundleSyntax aceita JS válido e rejeita sintaxe quebrada', () => {
  for (const build of [buildSwitch, buildWeb]) {
    assert.doesNotThrow(() => build.validateBundleSyntax("'use strict'; (function(){ const a = 1; })();"));
    assert.throws(() => build.validateBundleSyntax('const = ;'), /sintaxe inválida/);
  }
});

test('build offline exige os 12 sprites esperados em assets/sprites/', () => {
  assert.equal(buildWeb.EXPECTED_SPRITES.length, 12);
  for (const key of buildWeb.EXPECTED_SPRITES) {
    assert.ok(
      fs.existsSync(path.join(ROOT, 'assets', 'sprites', `${key}.png`)),
      `sprite faltando: assets/sprites/${key}.png`,
    );
  }
  assert.doesNotThrow(() => buildWeb.assertExpectedSprites(buildWeb.buildEmbeddedSprites()));
  assert.throws(() => buildWeb.assertExpectedSprites({}), /Sprites faltando.*12 de 12/s);
});

test('manifesto do servidor Wi-Fi traz sha256 e sizeBytes do .nro real', () => {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'manifest-'));
  try {
    const nroFile = path.join(tmp, 'the-resistance-switch.nro');
    const bytes = Buffer.from('NRO0-fixture-para-teste-de-manifesto');
    fs.writeFileSync(nroFile, bytes);
    const expectedSha = crypto.createHash('sha256').update(bytes).digest('hex');
    const manifest = buildManifest({ root: ROOT, nroFile });
    assert.equal(manifest.sha256, expectedSha);
    assert.equal(manifest.sha256, sha256OfFile(nroFile));
    assert.equal(manifest.sizeBytes, bytes.length);
    assert.equal(manifest.nroFile, 'the-resistance-switch.nro');
    assert.ok(manifest.version);
    assert.ok('changelog' in manifest);
  } finally {
    fs.rmSync(tmp, { recursive: true, force: true });
  }
});

test('servidor Wi-Fi só aceita GET/HEAD (405 no resto) e serve o manifesto com sha256', async () => {
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'update-server-'));
  const nroFile = path.join(tmp, 'the-resistance-switch.nro');
  fs.writeFileSync(nroFile, Buffer.from('conteudo-do-nro-de-teste'));
  const server = createUpdateServer({ root: ROOT, nroFile });
  await new Promise((resolve) => server.listen(0, '127.0.0.1', resolve));
  try {
    const base = `http://127.0.0.1:${server.address().port}`;
    const post = await fetch(`${base}/manifest.json`, { method: 'POST' });
    assert.equal(post.status, 405);
    assert.match(post.headers.get('allow') || '', /GET, HEAD/);

    const res = await fetch(`${base}/manifest.json`);
    assert.equal(res.status, 200);
    const manifest = await res.json();
    assert.match(manifest.sha256, /^[0-9a-f]{64}$/);
    assert.equal(manifest.sizeBytes, fs.statSync(nroFile).size);

    const head = await fetch(`${base}/the-resistance-switch.nro`, { method: 'HEAD' });
    assert.equal(head.status, 200);
    assert.equal(Number(head.headers.get('content-length')), fs.statSync(nroFile).size);
  } finally {
    await new Promise((resolve) => server.close(resolve));
    fs.rmSync(tmp, { recursive: true, force: true });
  }
});

test('bump-version recusa downgrade e mesma versão, aceita patch/minor/major/X.Y.Z maior', () => {
  assert.equal(resolveNextVersion('1.0.0', 'patch'), '1.0.1');
  assert.equal(resolveNextVersion('1.0.0', 'minor'), '1.1.0');
  assert.equal(resolveNextVersion('1.0.0', 'major'), '2.0.0');
  assert.equal(resolveNextVersion('1.0.0', '1.2.3'), '1.2.3');
  assert.throws(() => resolveNextVersion('1.0.0', '1.0.0'), /mesma que a atual/);
  assert.throws(() => resolveNextVersion('1.0.0', '0.9.9'), /Downgrade recusado/);
  assert.throws(() => resolveNextVersion('1.0.0', 'banana'), /Versão inválida/);
  assert.equal(compareVersions('1.0.1', '1.0.0'), 1);
  assert.equal(compareVersions('1.0.0', '1.0.0'), 0);
});

test('publish-downloads.sh tem trava de testes/versão, trap de limpeza e gera manifest.json', () => {
  const script = readRoot('scripts/publish-downloads.sh');
  assert.match(script, /trap cleanup EXIT/);
  assert.match(script, /git worktree remove --force/);
  assert.match(script, /git branch -D downloads-tmp/);
  assert.match(script, /npm test/);
  assert.match(script, /APP_VERSION/);
  assert.match(script, /manifest\.json/);
  assert.match(script, /sha256/);
  assert.match(script, /SHA256\.txt/);
});

test('.bat entram na própria pasta, checam errorlevel e o gerador roda testes + release completo', () => {
  const gerar = readRoot('1_GERAR_NOVO_NRO.bat');
  const servidor = readRoot('2_SERVIDOR_WIFI_SWITCH.bat');
  for (const bat of [gerar, servidor]) {
    assert.match(bat, /cd \/d "%~dp0"/);
    assert.match(bat, /if errorlevel 1 goto/);
  }
  assert.match(gerar, /call npm test/);
  assert.match(gerar, /call npm run sprites/);
  assert.match(gerar, /call npm run build:switch/);
  assert.match(gerar, /call npm run nro:fat/);
  // Testes vêm antes de gerar qualquer coisa.
  assert.ok(gerar.indexOf('call npm test') < gerar.indexOf('call npm run sprites'));
  assert.match(servidor, /node scripts\\pc-update-server\.mjs/);
});
