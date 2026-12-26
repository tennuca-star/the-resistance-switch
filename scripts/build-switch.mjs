#!/usr/bin/env node
/**
 * Bundles src/platform/switch-entry.js and all shared game modules into romfs/main.js
 * for Nintendo Switch nx.js packaging (.nro / .nsp).
 *
 * O bundle é uma concatenação simples (sem bundler de verdade), então este
 * script VALIDA antes de escrever qualquer coisa e falha alto se:
 *   - algum arquivo .js de src/ ficar fora do MODULE_ORDER (ou sobrar item no order);
 *   - dois módulos declararem o mesmo nome de nível superior (colisão);
 *   - sobrar import/export depois do stripModuleSyntax;
 *   - o bundle final tiver erro de sintaxe;
 *   - o nxjs.ini faltar/incompleto (ele precisa ir em romfs/nxjs.ini).
 */
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(__dirname, '..');

// Entry do OUTRO build: existe em src/, mas não entra neste bundle.
const EXCLUDED_MODULES = ['src/platform/browser-entry.js'];

const MODULE_ORDER = [
  'src/core/rules.js',
  'src/core/game-engine.js',
  'src/core/bot-ai.js',
  'src/input/input-manager.js',
  'src/audio/sound-fx.js',
  'src/render/theme.js',
  'src/render/animator.js',
  'src/render/sprites.js',
  'src/render/ui-components.js',
  'src/render/screens/title-setup.js',
  'src/render/screens/role-reveal.js',
  'src/render/screens/board-vote.js',
  'src/render/screens/mission-endgame.js',
  'src/render/screens/overlays.js',
  'src/platform/diagnostics.js',
  'src/platform/cache-store.js',
  'src/platform/updater.js',
  'src/app.js',
  'src/platform/switch-entry.js',
];

function stripModuleSyntax(code, relPath = '(módulo)') {
  const stripped = code
    // import de efeito colateral: import './x.js';
    .replace(/^import\s+['"][^'"]+['"];?[ \t]*$/gm, '')
    // import ... from './x.js'; (uma ou várias linhas)
    .replace(/^import\s+[\s\S]*?from\s+['"][^'"]+['"];?[ \t]*$/gm, '')
    // export { a, b }; / export { a } from './x.js';
    .replace(/^export\s*\{[^}]*\}(?:\s*from\s+['"][^'"]+['"])?;?[ \t]*$/gm, '')
    // export default function/classe -> vira declaração comum
    .replace(/^export\s+default\s+(?=(?:async\s+function|function|class)\b)/gm, '')
    // export const/let/var/function/class/async function -> tira só o "export"
    .replace(/^export\s+(?=(?:const|let|var|function|class|async\s+function)\b)/gm, '');

  const residual = stripped.match(/^[ \t]*(?:import|export)\b.*$/m);
  if (residual) {
    throw new Error(
      `import/export residual em ${relPath}: "${residual[0].trim()}". ` +
      'O bundle concatenado não entende módulos: use apenas import ... from, ' +
      'export const/let/var/function/class (sem export default de valor).',
    );
  }
  return stripped;
}

function extractTopLevelNames(code) {
  const names = [];
  const declRe = /^(?:async\s+function\*?|function\*?|class|const|let|var)\s+([A-Za-z_$][\w$]*)/gm;
  for (const match of code.matchAll(declRe)) names.push(match[1]);
  // Desestruturação de topo: const { a, b: c } = ... / const [d, e] = ...
  const destructureRe = /^(?:const|let|var)\s*[[{]([^\]}]*)[\]}]/gm;
  for (const match of code.matchAll(destructureRe)) {
    for (const part of match[1].split(',')) {
      const cleaned = part.trim().replace(/^\.\.\./, '').split('=')[0].trim();
      const local = cleaned.includes(':') ? cleaned.split(':').pop().trim() : cleaned;
      if (/^[A-Za-z_$][\w$]*$/.test(local)) names.push(local);
    }
  }
  return names;
}

function assertNoTopLevelCollisions(modules) {
  const seen = new Map();
  for (const { relPath, code } of modules) {
    for (const name of extractTopLevelNames(code)) {
      if (!seen.has(name)) seen.set(name, []);
      seen.get(name).push(relPath);
    }
  }
  const collisions = [...seen.entries()].filter(([, files]) => files.length > 1);
  if (collisions.length > 0) {
    const detail = collisions
      .map(([name, files]) => `  - "${name}" declarado em: ${[...new Set(files)].join(', ')}`)
      .join('\n');
    throw new Error(
      'Colisão de nomes de nível superior entre módulos (o build concatena tudo ' +
      `num escopo só, então cada nome só pode existir uma vez):\n${detail}\n` +
      'Renomeie um dos lados.',
    );
  }
}

function listSrcJsFiles(root = ROOT) {
  const srcDir = path.join(root, 'src');
  const found = [];
  const walk = (dir) => {
    for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
      const full = path.join(dir, entry.name);
      if (entry.isDirectory()) walk(full);
      else if (entry.isFile() && entry.name.endsWith('.js')) {
        found.push(path.relative(root, full).split(path.sep).join('/'));
      }
    }
  };
  walk(srcDir);
  return found.sort();
}

function assertModuleOrderCoversSrc({ root = ROOT, moduleOrder = MODULE_ORDER, exclude = EXCLUDED_MODULES } = {}) {
  const srcFiles = listSrcJsFiles(root);
  const duplicates = moduleOrder.filter((item, i) => moduleOrder.indexOf(item) !== i);
  const missing = srcFiles.filter((f) => !exclude.includes(f) && !moduleOrder.includes(f));
  const extra = moduleOrder.filter((f) => !srcFiles.includes(f));
  const forbidden = moduleOrder.filter((f) => exclude.includes(f));
  const problems = [];
  if (duplicates.length) problems.push(`repetido no MODULE_ORDER: ${[...new Set(duplicates)].join(', ')}`);
  if (missing.length) {
    problems.push(
      `existe em src/ mas NÃO está no MODULE_ORDER (ficaria fora do jogo): ${missing.join(', ')}`,
    );
  }
  if (extra.length) problems.push(`está no MODULE_ORDER mas NÃO existe em src/: ${extra.join(', ')}`);
  if (forbidden.length) problems.push(`entry do outro build não pode entrar aqui: ${forbidden.join(', ')}`);
  if (problems.length > 0) {
    throw new Error(
      `MODULE_ORDER dessincronizado com src/:\n  - ${problems.join('\n  - ')}\n` +
      'Arquivo novo em src/ precisa entrar no MODULE_ORDER de ' +
      'scripts/build-switch.mjs E de scripts/build-offline-html.mjs.',
    );
  }
}

function validateBundleSyntax(code, label = 'bundle') {
  try {
    // Só compila (parse), não executa: pega erro de sintaxe e declaração duplicada.
    new Function(code);
  } catch (err) {
    throw new Error(`Bundle com sintaxe inválida (${label}): ${err.message}`);
  }
}

function loadModules(root = ROOT, moduleOrder = MODULE_ORDER) {
  return moduleOrder.map((relPath) => {
    const raw = fs.readFileSync(path.join(root, relPath), 'utf8');
    return { relPath, code: stripModuleSyntax(raw, relPath) };
  });
}

/**
 * Garante romfs/nxjs.ini: copia o nxjs.ini da raiz para romfs/ (se existir)
 * e valida as seções reais. Falha se não houver nenhum dos dois ou se
 * faltar [v8] jit=off / [renderer] mode=cpu (modo seguro).
 */
function ensureNxjsIni(root = ROOT) {
  const rootIni = path.join(root, 'nxjs.ini');
  const romfsDir = path.join(root, 'romfs');
  const romfsIni = path.join(romfsDir, 'nxjs.ini');
  const source = fs.existsSync(rootIni) ? rootIni : (fs.existsSync(romfsIni) ? romfsIni : null);
  if (!source) {
    throw new Error(
      'nxjs.ini não encontrado (nem na raiz, nem em romfs/). ' +
      'Ele precisa ir dentro do .nro em romfs/nxjs.ini com [v8] jit=off e [renderer] mode=cpu (modo seguro).',
    );
  }
  fs.mkdirSync(romfsDir, { recursive: true });
  if (path.resolve(source) !== path.resolve(romfsIni)) {
    fs.copyFileSync(source, romfsIni);
  }
  const content = fs.readFileSync(romfsIni, 'utf8');
  const required = [
    [/^\[v8\][ \t]*$/m, 'seção [v8]'],
    [/^[ \t]*jit[ \t]*=[ \t]*off[ \t]*$/m, 'jit=off dentro de [v8] (modo seguro)'],
    [/^[ \t]*flags[ \t]*=.*--expose-gc/m, 'flags=--expose-gc dentro de [v8] (GC forçado anti-vazamento v1.1.2)'],
    [/^\[memory\][ \t]*$/m, 'seção [memory]'],
    [/^[ \t]*heap_limit[ \t]*=[ \t]*128MiB[ \t]*$/m, 'heap_limit=128MiB dentro de [memory] (GC por pressão v1.1.3)'],
    [/^\[renderer\][ \t]*$/m, 'seção [renderer]'],
    [/^[ \t]*mode[ \t]*=[ \t]*cpu[ \t]*$/m, 'mode=cpu dentro de [renderer] (modo seguro)'],
  ];
  const missing = required.filter(([re]) => !re.test(content)).map(([, label]) => label);
  if (missing.length > 0) {
    throw new Error(`romfs/nxjs.ini incompleto, faltando: ${missing.join(', ')}. Corrija o nxjs.ini da raiz.`);
  }
  return romfsIni;
}

function main() {
  assertModuleOrderCoversSrc();
  const modules = loadModules();
  assertNoTopLevelCollisions(modules);

  const parts = modules.map(({ relPath, code }) => `// === ${relPath} ===\n${code}`);
  const bundle = `'use strict';\n(function() {\n${parts.join('\n\n')}\n})();\n`;
  validateBundleSyntax(bundle, 'romfs/main.js');

  const romfsIni = ensureNxjsIni();
  const outPath = path.join(ROOT, 'romfs', 'main.js');
  fs.writeFileSync(outPath, bundle, 'utf8');
  const kb = (Buffer.byteLength(bundle, 'utf8') / 1024).toFixed(1);
  console.log(`Built nx.js Switch bundle: ${outPath} (${kb} KB, ${modules.length} módulos validados).`);
  console.log(`nxjs.ini garantido em: ${romfsIni}`);
}

const isMain = process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url);
if (isMain) {
  try {
    main();
  } catch (err) {
    console.error(`ERRO no build do Switch: ${err.message}`);
    process.exit(1);
  }
}

export {
  MODULE_ORDER,
  EXCLUDED_MODULES,
  stripModuleSyntax,
  extractTopLevelNames,
  assertNoTopLevelCollisions,
  listSrcJsFiles,
  assertModuleOrderCoversSrc,
  validateBundleSyntax,
  loadModules,
  ensureNxjsIni,
};
