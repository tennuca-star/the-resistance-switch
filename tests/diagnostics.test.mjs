import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

import {
  DiagnosticLog,
  DIAG_LOG_PATH,
  diagActionLabel,
  diagHeartbeatDue,
  formatDiagHeader,
  formatDiagLine,
} from '../src/platform/diagnostics.js';
import { ResistanceApp } from '../src/app.js';

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..');
const readRoot = (rel) => fs.readFileSync(path.join(ROOT, rel), 'utf8');

test('diag: heartbeat 1x/s até 60s, a cada 10s até 600s, depois para', () => {
  assert.equal(diagHeartbeatDue(0, -1), true);
  assert.equal(diagHeartbeatDue(7, 6), true);
  assert.equal(diagHeartbeatDue(7.4, 7), false); // mesmo segundo não repete
  assert.equal(diagHeartbeatDue(60, 59), true);
  assert.equal(diagHeartbeatDue(61, 60), false);
  assert.equal(diagHeartbeatDue(70, 60), true);
  assert.equal(diagHeartbeatDue(600, 590), true);
  assert.equal(diagHeartbeatDue(601, 600), false);
  assert.equal(diagHeartbeatDue(-1, -1), false);
});

test('diag: log grava cabeçalho + linhas e sobrescreve a cada abertura', () => {
  const writes = [];
  const log = new DiagnosticLog({
    write: (t) => writes.push(t),
    header: formatDiagHeader({ version: '1.1.1', docked: false, nroPath: 'sdmc:/switch/the-resistance-switch.nro', screenWidth: 1280, screenHeight: 720 }),
  });
  assert.equal(log.tick(0, { phase: 'TITLE', frames: 1, lastButton: null, gamepads: 1, errors: 0 }), true);
  assert.equal(log.tick(0.5, { phase: 'TITLE', frames: 15 }), false);
  assert.equal(log.tick(7, { phase: 'TITLE', overlay: 'RULES', frames: 210, lastButton: 'CONFIRM', gamepads: 1, errors: 0 }), true);
  const text = writes[writes.length - 1];
  assert.match(text, /versao=1\.1\.1 modo=portatil tela=1280x720/);
  assert.match(text, /nro=sdmc:\/switch\/the-resistance-switch\.nro/);
  assert.match(text, /t=0s tela=TITLE frames=1 botao=nenhum controles=1 erros=0/);
  assert.match(text, /t=7s tela=TITLE\+RULES frames=210 botao=A controles=1 erros=0/);
  assert.equal(DIAG_LOG_PATH, 'sdmc:/switch/the-resistance-diagnostico.log');
});

test('diag: falha de escrita desliga o log e nunca lança', () => {
  let calls = 0;
  const log = new DiagnosticLog({
    write: () => { calls++; throw new Error('SD cheio'); },
    header: 'cabecalho',
  });
  assert.equal(log.tick(0, { phase: 'TITLE' }), false);
  assert.equal(log.tick(1, { phase: 'TITLE' }), false);
  assert.equal(calls, 1); // não insiste a cada segundo
  const semWrite = new DiagnosticLog({ header: 'x' });
  assert.equal(semWrite.tick(0, {}), false);
});

test('diag: rótulos de botão em pt-BR e linha formatada', () => {
  assert.equal(diagActionLabel('CONFIRM'), 'A');
  assert.equal(diagActionLabel('BACK'), 'B');
  assert.equal(diagActionLabel('UP'), 'Cima');
  assert.equal(diagActionLabel(null), 'nenhum');
  assert.match(
    formatDiagLine({ elapsedSeconds: 12.9, phase: 'SETUP', frames: 360, lastButton: 'DOWN', gamepads: 2, errors: 1, memory: 'heapUsed=20MiB' }),
    /^t=12s tela=SETUP frames=360 botao=Baixo controles=2 erros=1 memoria=heapUsed=20MiB$/,
  );
});

test('diag: app rastreia tempo, frames e último botão; contador desenha no título/configurações', () => {
  const app = new ResistanceApp({});
  app.init();
  const pad = {
    buttons: Array.from({ length: 17 }, (_, i) => ({ pressed: i === 13 })), // D-Pad Baixo
    axes: [0, 0],
  };
  app.update(1, [pad]);
  app.update(1, [pad]);
  const info = app.getDiagnostics();
  assert.equal(Math.floor(info.elapsedSeconds), 2);
  assert.equal(info.lastButton, 'DOWN');
  assert.equal(info.gamepads, 1);
  assert.equal(info.phase, 'TITLE');

  const texts = [];
  const ctx = new Proxy({}, {
    get(_t, prop) {
      if (prop === 'measureText') return (t) => ({ width: String(t).length * 8 });
      if (prop === 'fillText') return (t) => texts.push(String(t));
      if (prop === 'createLinearGradient' || prop === 'createRadialGradient') {
        return () => ({ addColorStop() {} });
      }
      return () => {};
    },
    set() { return true; },
  });
  app.render(ctx);
  assert.ok(texts.some((t) => /^diag 2s - botao: Baixo$/.test(t)), texts.join(' | '));
  assert.equal(app.getDiagnostics().frames, 1);
});

test('diag: switch-entry grava heartbeat e nxjs.ini está em modo seguro', () => {
  const entry = readRoot('src/platform/switch-entry.js');
  assert.match(entry, /DiagnosticLog/);
  assert.match(entry, /DIAG_LOG_PATH/);
  assert.match(entry, /diagTick\(\)/);
  const ini = readRoot('nxjs.ini');
  assert.match(ini, /^jit=off$/m);
  assert.match(ini, /^mode=cpu$/m);
  assert.doesNotMatch(ini, /^(jit|mode)=auto$/m);
});
