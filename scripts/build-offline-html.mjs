#!/usr/bin/env node
/**
 * Builds a 100% self-contained single-file offline HTML bundle (works via file:// double-click)
 * with all JS modules bundled and all 12 256x256 PNG sprites embedded as base64 data URLs.
 *
 * O bundle é uma concatenação simples (sem bundler de verdade), então este
 * script VALIDA antes de escrever qualquer coisa e falha alto se:
 *   - algum arquivo .js de src/ ficar fora do MODULE_ORDER (ou sobrar item no order);
 *   - dois módulos declararem o mesmo nome de nível superior (colisão);
 *   - sobrar import/export depois do stripModuleSyntax;
 *   - o JS final tiver erro de sintaxe;
 *   - faltar algum dos 12 sprites esperados em assets/sprites/;
 *   - o <script type="module"> do index.html não for substituído.
 */
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(__dirname, '..');

// Entry do OUTRO build: existe em src/, mas não entra neste bundle.
const EXCLUDED_MODULES = ['src/platform/switch-entry.js'];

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
  'src/platform/browser-entry.js',
];

// Os 12 sprites que o jogo espera (mesmas chaves de SPRITE_KEYS em src/render/sprites.js).
const EXPECTED_SPRITES = [
  'resistance_shield',
  'spy_mask',
  'commander_star',
  'bodyguard_shield',
  'false_commander',
  'assassin_crosshair',
  'deep_cover',
  'blind_spy',
  'leader_crown',
  'card_success',
  'card_sabotage',
  'skull_alert',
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

function buildEmbeddedSprites(root = ROOT) {
  const spritesDir = path.join(root, 'assets', 'sprites');
  const map = {};
  if (fs.existsSync(spritesDir)) {
    for (const file of fs.readdirSync(spritesDir).sort()) {
      if (!file.endsWith('.png')) continue;
      const key = file.replace(/\.png$/, '');
      const b64 = fs.readFileSync(path.join(spritesDir, file)).toString('base64');
      map[key] = `data:image/png;base64,${b64}`;
    }
  }
  return map;
}

function assertExpectedSprites(embeddedSprites) {
  const missing = EXPECTED_SPRITES.filter((key) => !embeddedSprites[key]);
  if (missing.length > 0) {
    throw new Error(
      `Sprites faltando em assets/sprites/ (${missing.length} de ${EXPECTED_SPRITES.length}): ` +
      `${missing.map((key) => `${key}.png`).join(', ')}. ` +
      'Rode "npm run sprites" para gerar os PNGs antes do build.',
    );
  }
}

function main() {
  assertModuleOrderCoversSrc();
  const modules = loadModules();
  assertNoTopLevelCollisions(modules);

  const indexHtml = fs.readFileSync(path.join(ROOT, 'index.html'), 'utf8');
  const embeddedSprites = buildEmbeddedSprites();
  assertExpectedSprites(embeddedSprites);

  const bundledParts = modules.map(({ relPath, code }) => `// === ${relPath} ===\n${code}`);

  const jsCode = `  (function() {
    'use strict';
    const EMBEDDED_SPRITES = ${JSON.stringify(embeddedSprites)};

${bundledParts.join('\n\n')}

    const canvas = document.getElementById('game');
    const shell = document.getElementById('switch-shell');
    const statusPill = document.getElementById('status-pill');
    const btnHandheld = document.getElementById('btn-handheld');
    const btnTv = document.getElementById('btn-tv');
    const btnFullscreen = document.getElementById('btn-fullscreen');

    const game = bootBrowserGame({
      canvas,
      embeddedSprites: EMBEDDED_SPRITES,
      onStatusUpdate({ fps, docked, gamepadCount }) {
        const mode = docked ? 'Modo TV / Dock' : 'Modo Portátil OLED';
        const pad = gamepadCount > 0 ? ' • Controle Conectado (' + gamepadCount + ')' : '';
        statusPill.textContent = fps + ' FPS • ' + mode + pad;
      },
    });

    btnHandheld.addEventListener('click', () => {
      shell.classList.remove('tv-mode');
      btnHandheld.classList.add('active');
      btnTv.classList.remove('active');
      game.setDockedSim(false);
    });

    btnTv.addEventListener('click', () => {
      shell.classList.add('tv-mode');
      btnTv.classList.add('active');
      btnHandheld.classList.remove('active');
      game.setDockedSim(true);
    });

    btnFullscreen.addEventListener('click', () => {
      if (!document.fullscreenElement) {
        canvas.requestFullscreen?.().catch(() => {});
      } else {
        document.exitFullscreen?.().catch(() => {});
      }
    });

    document.querySelectorAll('[data-key]').forEach((el) => {
      const code = el.getAttribute('data-key');
      const down = (e) => { e.preventDefault(); game.triggerVirtualButton(code, true); };
      const up = (e) => { e.preventDefault(); game.triggerVirtualButton(code, false); };
      el.addEventListener('pointerdown', down);
      el.addEventListener('pointerup', up);
      el.addEventListener('pointerleave', up);
      el.addEventListener('pointercancel', up);
    });
  })();`;
  validateBundleSyntax(jsCode, 'script embutido no HTML offline');

  const inlineScript = `\n  <script>\n${jsCode}\n  </script>`;
  const moduleScriptRe = /<script type="module">[\s\S]*?<\/script>/;
  if (!moduleScriptRe.test(indexHtml)) {
    throw new Error(
      'Não encontrei <script type="module">...</script> em index.html: ' +
      'nada seria substituído e o HTML offline sairia sem o jogo. ' +
      'Confira se o index.html mudou de formato.',
    );
  }
  const outputHtml = indexHtml.replace(moduleScriptRe, () => inlineScript);
  if (
    outputHtml === indexHtml ||
    outputHtml.includes('<script type="module">') ||
    !outputHtml.includes('EMBEDDED_SPRITES')
  ) {
    throw new Error(
      'A substituição do <script type="module"> no index.html não aconteceu ' +
      '(o HTML gerado continua igual ao original ou sem os sprites embutidos). Build abortado.',
    );
  }

  const distDir = path.join(ROOT, 'dist');
  fs.mkdirSync(distDir, { recursive: true });
  const outPath = path.join(distDir, 'the-resistance-offline.html');
  fs.writeFileSync(outPath, outputHtml, 'utf8');
  const kb = (Buffer.byteLength(outputHtml, 'utf8') / 1024).toFixed(1);
  console.log(
    `Built offline HTML preview: ${outPath} (${kb} KB, ${modules.length} módulos validados, ` +
    `${Object.keys(embeddedSprites).length} embedded sprites).`,
  );
}

const isMain = process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url);
if (isMain) {
  try {
    main();
  } catch (err) {
    console.error(`ERRO no build do HTML offline: ${err.message}`);
    process.exit(1);
  }
}

export {
  MODULE_ORDER,
  EXCLUDED_MODULES,
  EXPECTED_SPRITES,
  stripModuleSyntax,
  extractTopLevelNames,
  assertNoTopLevelCollisions,
  listSrcJsFiles,
  assertModuleOrderCoversSrc,
  validateBundleSyntax,
  loadModules,
  buildEmbeddedSprites,
  assertExpectedSprites,
};
