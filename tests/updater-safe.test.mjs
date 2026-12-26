import test from 'node:test';
import assert from 'node:assert/strict';
import {
  checkForUpdate,
  downloadAndInstallUpdate,
  sha256Hex,
  normalizeUpdateServerUrl,
} from '../src/platform/updater.js';

function fakeNro(size = 128) {
  const buf = new Uint8Array(size);
  buf.set([0x4e, 0x52, 0x4f, 0x30], 16); // NRO0
  return buf;
}

function fakeFs() {
  const files = new Map();
  return {
    files,
    writeBinary: (path, data) => files.set(path, new Uint8Array(data)),
    renameSync: (from, to) => {
      if (!files.has(from)) throw new Error('ENOENT ' + from);
      files.set(to, files.get(from));
      files.delete(from);
    },
    removeSync: (path) => {
      if (!files.delete(path)) throw new Error('ENOENT ' + path);
    },
  };
}

test('sha256Hex confere com vetor conhecido', () => {
  assert.equal(
    sha256Hex(new TextEncoder().encode('abc')),
    'ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad',
  );
});

test('normalizeUpdateServerUrl completa a porta 8787', () => {
  assert.equal(normalizeUpdateServerUrl('192.168.1.10'), 'http://192.168.1.10:8787');
  assert.equal(normalizeUpdateServerUrl('http://192.168.1.10'), 'http://192.168.1.10:8787');
  assert.equal(normalizeUpdateServerUrl('http://192.168.1.10:9999'), 'http://192.168.1.10:9999');
});

test('checkForUpdate pelo GitHub aceita manifesto válido e detecta versão nova', async () => {
  const nro = fakeNro();
  const manifest = {
    version: '1.1.0',
    url: 'https://github.com/tennuca-star/the-resistance-switch-downloads/releases/download/v1.1.0/the-resistance-switch.nro',
    sizeBytes: nro.length,
    sha256: sha256Hex(nro),
    changelog: 'Correções',
  };
  const res = await checkForUpdate({
    currentVersion: '1.0.0',
    fetchImpl: async () => ({ ok: true, status: 200, json: async () => manifest }),
  });
  assert.equal(res.ok, true);
  assert.equal(res.hasUpdate, true);
  assert.equal(res.source, 'github');
});

test('checkForUpdate recusa manifesto apontando para servidor estranho', async () => {
  const res = await checkForUpdate({
    currentVersion: '1.0.0',
    fetchImpl: async () => ({
      ok: true,
      status: 200,
      json: async () => ({ version: '9.9.9', url: 'https://evil.example.com/x.nro', sizeBytes: 10 }),
    }),
  });
  assert.equal(res.ok, false);
});

test('instalação segura: temporário + backup + troca, sem tocar no atual em caso de erro', async () => {
  const fs = fakeFs();
  const target = 'sdmc:/switch/the-resistance-switch.nro';
  fs.files.set(target, fakeNro(64)); // versão atual
  const novo = fakeNro(128);
  const manifest = {
    version: '1.1.0',
    url: 'https://github.com/x/y/releases/download/v1.1.0/the-resistance-switch.nro',
    sizeBytes: novo.length,
    sha256: sha256Hex(novo),
  };
  const res = await downloadAndInstallUpdate({
    manifest,
    targetPath: target,
    fetchImpl: async () => ({ ok: true, status: 200, arrayBuffer: async () => novo.buffer }),
    ...fs,
  });
  assert.equal(res.ok, true);
  assert.equal(fs.files.get(target).length, 128);
  assert.equal(fs.files.get('sdmc:/switch/the-resistance-switch-backup.nro').length, 64);
  assert.equal(fs.files.has(target + '.part'), false);
});

test('download truncado ou hash errado não mexe no jogo atual', async () => {
  const fs = fakeFs();
  const target = 'sdmc:/switch/the-resistance-switch.nro';
  fs.files.set(target, fakeNro(64));
  const manifest = {
    version: '1.1.0',
    url: 'https://raw.githubusercontent.com/x/y/main/the-resistance-switch.nro',
    sizeBytes: 999,
    sha256: '0'.repeat(64),
  };
  const res = await downloadAndInstallUpdate({
    manifest,
    targetPath: target,
    fetchImpl: async () => ({ ok: true, status: 200, arrayBuffer: async () => fakeNro(128).buffer }),
    ...fs,
  });
  assert.equal(res.ok, false);
  assert.equal(fs.files.get(target).length, 64);
  assert.equal(fs.files.has(target + '.part'), false);
});

test('falha na troca restaura o backup', async () => {
  const fs = fakeFs();
  const target = 'sdmc:/switch/the-resistance-switch.nro';
  fs.files.set(target, fakeNro(64));
  const novo = fakeNro(128);
  const realRename = fs.renameSync;
  let calls = 0;
  fs.renameSync = (from, to) => {
    calls += 1;
    if (calls === 2) throw new Error('SD cheio');
    realRename(from, to);
  };
  const res = await downloadAndInstallUpdate({
    manifest: {
      version: '1.1.0',
      url: 'https://github.com/x/y/releases/download/v1.1.0/a.nro',
      sizeBytes: novo.length,
      sha256: sha256Hex(novo),
    },
    targetPath: target,
    fetchImpl: async () => ({ ok: true, status: 200, arrayBuffer: async () => novo.buffer }),
    ...fs,
  });
  assert.equal(res.ok, false);
  assert.equal(fs.files.get(target).length, 64, 'jogo anterior restaurado');
});
