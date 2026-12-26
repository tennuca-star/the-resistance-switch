import test from 'node:test';
import assert from 'node:assert/strict';
import fs from 'node:fs';
import { APP_VERSION } from '../src/platform/updater.js';

test('package.json version, NACP version and in-game APP_VERSION stay in sync (Wi-Fi updater depends on it)', () => {
  const pkg = JSON.parse(fs.readFileSync(new URL('../package.json', import.meta.url), 'utf8'));
  assert.equal(pkg.version, APP_VERSION);
  assert.equal(pkg.nacp.version, APP_VERSION);
  assert.equal(pkg.nacp.titleId, undefined, 'nxjs-nro ignores titleId inside nacp');
});
