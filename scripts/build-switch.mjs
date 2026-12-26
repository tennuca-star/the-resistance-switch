#!/usr/bin/env node
/**
 * Bundles src/platform/switch-entry.js and all shared game modules into romfs/main.js
 * for Nintendo Switch nx.js packaging (.nro / .nsp).
 */
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(__dirname, '..');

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
  'src/platform/updater.js',
  'src/app.js',
  'src/platform/switch-entry.js',
];

function stripModuleSyntax(code) {
  return code
    .replace(/^import\s+[\s\S]*?from\s+['"][^'"]+['"];?\s*$/gm, '')
    .replace(/^export\s+(?=(?:const|let|var|function|class|async\s+function)\b)/gm, '');
}

function main() {
  const parts = MODULE_ORDER.map((relPath) => {
    const raw = fs.readFileSync(path.join(ROOT, relPath), 'utf8');
    return `// === ${relPath} ===\n${stripModuleSyntax(raw)}`;
  });

  const bundle = `'use strict';\n(function() {\n${parts.join('\n\n')}\n})();\n`;
  const romfsDir = path.join(ROOT, 'romfs');
  fs.mkdirSync(romfsDir, { recursive: true });
  const outPath = path.join(romfsDir, 'main.js');
  fs.writeFileSync(outPath, bundle, 'utf8');
  const kb = (Buffer.byteLength(bundle, 'utf8') / 1024).toFixed(1);
  console.log(`Built nx.js Switch bundle: ${outPath} (${kb} KB).`);
}

main();
