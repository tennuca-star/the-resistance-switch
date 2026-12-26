#!/usr/bin/env node
/**
 * Atualiza a versão do jogo em TODOS os lugares de uma vez:
 *   - package.json            ("version")
 *   - package.json            ("nacp.version" -> aparece no Homebrew Menu)
 *   - src/platform/updater.js (APP_VERSION -> usado pela aba ATUALIZAÇÕES)
 *
 * Uso:
 *   npm run version:bump -- 1.1.0 "Tema de Natal + ajustes visuais"
 *   npm run version:bump -- patch     (1.0.0 -> 1.0.1)
 *   npm run version:bump -- minor     (1.0.0 -> 1.1.0)
 */
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(__dirname, '..');
const PKG_PATH = path.join(ROOT, 'package.json');
const UPDATER_PATH = path.join(ROOT, 'src', 'platform', 'updater.js');

const [, , rawTarget, ...notesParts] = process.argv;
const notes = notesParts.join(' ').trim();

const pkg = JSON.parse(fs.readFileSync(PKG_PATH, 'utf8'));
const current = pkg.version || '1.0.0';

function bump(version, kind) {
  const [major, minor, patch] = version.split('.').map((n) => parseInt(n, 10) || 0);
  if (kind === 'major') return `${major + 1}.0.0`;
  if (kind === 'minor') return `${major}.${minor + 1}.0`;
  return `${major}.${minor}.${patch + 1}`;
}

let next;
if (!rawTarget || ['patch', 'minor', 'major'].includes(rawTarget)) {
  next = bump(current, rawTarget || 'patch');
} else if (/^\d+\.\d+\.\d+$/.test(rawTarget)) {
  next = rawTarget;
} else {
  console.error('Versão inválida. Use: patch | minor | major | X.Y.Z');
  process.exit(1);
}

pkg.version = next;
pkg.nacp = { ...(pkg.nacp || {}), version: next };
if (notes) pkg.releaseNotes = `v${next}: ${notes}`;
fs.writeFileSync(PKG_PATH, `${JSON.stringify(pkg, null, 2)}\n`, 'utf8');

const updaterSrc = fs.readFileSync(UPDATER_PATH, 'utf8');
const updatedSrc = updaterSrc.replace(
  /export const APP_VERSION = '[^']*';/,
  `export const APP_VERSION = '${next}';`,
);
fs.writeFileSync(UPDATER_PATH, updatedSrc, 'utf8');

console.log(`Versão atualizada: v${current} -> v${next}`);
if (notes) console.log(`Notas: ${notes}`);
console.log('Próximo passo: npm run release:switch');
