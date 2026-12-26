#!/usr/bin/env node
/**
 * Atualiza a versão do jogo em TODOS os lugares de uma vez:
 *   - package.json            ("version")
 *   - package.json            ("nacp.version" -> aparece no Homebrew Menu)
 *   - package-lock.json       ("version" da raiz e de packages[""])
 *   - src/platform/updater.js (APP_VERSION -> usado pela aba ATUALIZAÇÕES)
 *
 * Uso:
 *   npm run version:bump -- 1.1.0 "Tema de Natal + ajustes visuais"
 *   npm run version:bump -- patch     (1.0.0 -> 1.0.1)
 *   npm run version:bump -- minor     (1.0.0 -> 1.1.0)
 *
 * Recusa downgrade e mesma versão, e falha SEM escrever nada se o regex do
 * APP_VERSION não casar (senão o jogo ficaria com versão velha por dentro).
 */
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(__dirname, '..');
const PKG_PATH = path.join(ROOT, 'package.json');
const LOCK_PATH = path.join(ROOT, 'package-lock.json');
const UPDATER_PATH = path.join(ROOT, 'src', 'platform', 'updater.js');

const APP_VERSION_RE = /export const APP_VERSION = '[^']*';/;
const SEMVER_RE = /^\d+\.\d+\.\d+$/;

function parseSemver(version) {
  if (!SEMVER_RE.test(String(version || ''))) {
    throw new Error(`Versão inválida: "${version}". Use o formato X.Y.Z (ex.: 1.1.0).`);
  }
  return String(version).split('.').map((n) => parseInt(n, 10));
}

function compareVersions(a, b) {
  const pa = parseSemver(a);
  const pb = parseSemver(b);
  for (let i = 0; i < 3; i++) {
    if (pa[i] !== pb[i]) return pa[i] > pb[i] ? 1 : -1;
  }
  return 0;
}

function bumpVersion(version, kind) {
  const [major, minor, patch] = parseSemver(version);
  if (kind === 'major') return `${major + 1}.0.0`;
  if (kind === 'minor') return `${major}.${minor + 1}.0`;
  if (kind === 'patch') return `${major}.${minor}.${patch + 1}`;
  throw new Error(`Tipo de bump inválido: "${kind}". Use: patch | minor | major | X.Y.Z`);
}

function resolveNextVersion(current, rawTarget) {
  parseSemver(current);
  let next;
  if (!rawTarget || ['patch', 'minor', 'major'].includes(rawTarget)) {
    next = bumpVersion(current, rawTarget || 'patch');
  } else if (SEMVER_RE.test(rawTarget)) {
    next = rawTarget;
  } else {
    throw new Error(`Versão inválida: "${rawTarget}". Use: patch | minor | major | X.Y.Z`);
  }
  const cmp = compareVersions(next, current);
  if (cmp === 0) {
    throw new Error(`A versão ${next} é a mesma que a atual (v${current}): nada a atualizar.`);
  }
  if (cmp < 0) {
    throw new Error(
      `Downgrade recusado: v${current} -> v${next}. ` +
      'O atualizador do Switch só aceita versão maior; escolha uma versão acima da atual.',
    );
  }
  return next;
}

function main(argv = process.argv.slice(2)) {
  const [rawTarget, ...notesParts] = argv;
  const notes = notesParts.join(' ').trim();

  const pkg = JSON.parse(fs.readFileSync(PKG_PATH, 'utf8'));
  const current = pkg.version;
  if (!current) throw new Error('package.json sem campo "version": corrija antes de dar bump.');
  const next = resolveNextVersion(current, rawTarget);

  // Prepara TODOS os conteúdos antes de escrever: se algo falhar aqui,
  // nenhum arquivo fica pela metade.
  const updaterSrc = fs.readFileSync(UPDATER_PATH, 'utf8');
  if (!APP_VERSION_RE.test(updaterSrc)) {
    throw new Error(
      'Não encontrei "export const APP_VERSION = \'X.Y.Z\';" em src/platform/updater.js. ' +
      'Sem isso o jogo ficaria com a versão antiga por dentro: bump abortado, nada foi escrito.',
    );
  }
  const updatedUpdaterSrc = updaterSrc.replace(
    APP_VERSION_RE,
    `export const APP_VERSION = '${next}';`,
  );

  let lockContent = null;
  if (fs.existsSync(LOCK_PATH)) {
    const lock = JSON.parse(fs.readFileSync(LOCK_PATH, 'utf8'));
    if (!lock.version || !lock.packages || !lock.packages[''] || !lock.packages[''].version) {
      throw new Error(
        'package-lock.json sem "version" na raiz ou em packages[""]: ' +
        'rode "npm install" para regenerar o lock antes do bump. Nada foi escrito.',
      );
    }
    lock.version = next;
    lock.packages[''].version = next;
    lockContent = `${JSON.stringify(lock, null, 2)}\n`;
  } else {
    console.warn('Aviso: package-lock.json não encontrado; seguindo sem atualizar o lock.');
  }

  pkg.version = next;
  pkg.nacp = { ...(pkg.nacp || {}), version: next };
  if (notes) pkg.releaseNotes = `v${next}: ${notes}`;

  fs.writeFileSync(PKG_PATH, `${JSON.stringify(pkg, null, 2)}\n`, 'utf8');
  if (lockContent !== null) fs.writeFileSync(LOCK_PATH, lockContent, 'utf8');
  fs.writeFileSync(UPDATER_PATH, updatedUpdaterSrc, 'utf8');

  console.log(`Versão atualizada: v${current} -> v${next}`);
  if (notes) console.log(`Notas: ${notes}`);
  console.log('Atualizados: package.json, package-lock.json, src/platform/updater.js (APP_VERSION).');
  console.log('Próximo passo: npm test && npm run release:switch');
  return next;
}

const isMain = process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url);
if (isMain) {
  try {
    main();
  } catch (err) {
    console.error(`ERRO no bump de versão: ${err.message}`);
    process.exit(1);
  }
}

export { parseSemver, compareVersions, bumpVersion, resolveNextVersion, APP_VERSION_RE };
