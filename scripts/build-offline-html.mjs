#!/usr/bin/env node
/**
 * Builds a 100% self-contained single-file offline HTML bundle (works via file:// double-click)
 * with all JS modules bundled and all 12 256x256 PNG sprites embedded as base64 data URLs.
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
  'src/platform/browser-entry.js',
];

function stripModuleSyntax(code) {
  return code
    // Remove single-line and multi-line import statements
    .replace(/^import\s+[\s\S]*?from\s+['"][^'"]+['"];?\s*$/gm, '')
    // Strip leading `export ` keyword from declarations
    .replace(/^export\s+(?=(?:const|let|var|function|class|async\s+function)\b)/gm, '');
}

function buildEmbeddedSprites() {
  const spritesDir = path.join(ROOT, 'assets', 'sprites');
  const map = {};
  if (fs.existsSync(spritesDir)) {
    for (const file of fs.readdirSync(spritesDir)) {
      if (!file.endsWith('.png')) continue;
      const key = file.replace(/\.png$/, '');
      const b64 = fs.readFileSync(path.join(spritesDir, file)).toString('base64');
      map[key] = `data:image/png;base64,${b64}`;
    }
  }
  return map;
}

function main() {
  const indexHtml = fs.readFileSync(path.join(ROOT, 'index.html'), 'utf8');
  const embeddedSprites = buildEmbeddedSprites();

  const bundledParts = MODULE_ORDER.map((relPath) => {
    const raw = fs.readFileSync(path.join(ROOT, relPath), 'utf8');
    return `// === ${relPath} ===\n${stripModuleSyntax(raw)}`;
  });

  const inlineScript = `
  <script>
  (function() {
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
  })();
  </script>`;

  const outputHtml = indexHtml.replace(/<script type="module">[\s\S]*?<\/script>/, () => inlineScript);
  const distDir = path.join(ROOT, 'dist');
  fs.mkdirSync(distDir, { recursive: true });
  const outPath = path.join(distDir, 'the-resistance-offline.html');
  fs.writeFileSync(outPath, outputHtml, 'utf8');
  const kb = (Buffer.byteLength(outputHtml, 'utf8') / 1024).toFixed(1);
  console.log(`Built offline HTML preview: ${outPath} (${kb} KB, ${Object.keys(embeddedSprites).length} embedded sprites).`);
}

main();
