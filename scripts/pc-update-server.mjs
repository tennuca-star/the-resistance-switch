#!/usr/bin/env node
/**
 * Servidor local de atualização PC -> Nintendo Switch (Wi-Fi LAN)
 * Zero dependências externas (usa apenas módulos nativos do Node.js).
 *
 * Uso:
 *   npm run update-server
 *   (ou: PORT=8787 node scripts/pc-update-server.mjs)
 */
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(__dirname, '..');
const PORT = parseInt(process.env.PORT || '8787', 10) || 8787;

function findNroPath() {
  const candidates = [
    path.join(ROOT, 'the-resistance-switch.nro'),
    path.join(ROOT, 'dist', 'the-resistance-switch-fat.nro'),
    path.join(ROOT, 'dist', 'the-resistance-switch.nro'),
  ];
  for (const p of candidates) {
    if (fs.existsSync(p)) return p;
  }
  return candidates[0];
}

function getLocalIPv4s() {
  const nets = os.networkInterfaces();
  const ips = [];
  for (const name of Object.keys(nets)) {
    for (const net of nets[name] || []) {
      if (net.family === 'IPv4' && !net.internal) {
        ips.push(net.address);
      }
    }
  }
  return ips.length > 0 ? ips : ['127.0.0.1'];
}

function readPackageMeta() {
  try {
    const raw = fs.readFileSync(path.join(ROOT, 'package.json'), 'utf8');
    return JSON.parse(raw);
  } catch {
    return { version: '1.0.0', description: 'The Resistance Switch' };
  }
}

function buildManifest() {
  const pkg = readPackageMeta();
  const nroFile = findNroPath();
  let sizeBytes = 0;
  let buildDate = new Date().toISOString().slice(0, 10);
  if (fs.existsSync(nroFile)) {
    const stat = fs.statSync(nroFile);
    sizeBytes = stat.size;
    buildDate = stat.mtime.toISOString().slice(0, 10);
  }
  return {
    name: pkg.name || 'the-resistance-switch',
    version: process.env.RELEASE_VERSION || pkg.version || '1.0.0',
    buildDate,
    changelog: process.env.RELEASE_NOTES || pkg.releaseNotes || 'Build pronto para Nintendo Switch OLED (60 FPS, até 8 controles e Pausa com Auto-Save).',
    nroPath: '/the-resistance-switch.nro',
    sizeBytes,
  };
}

const server = http.createServer((req, res) => {
  res.setHeader('Access-Control-Allow-Origin', '*');
  res.setHeader('Access-Control-Allow-Methods', 'GET, HEAD, OPTIONS');
  res.setHeader('Cache-Control', 'no-store');

  if (req.method === 'OPTIONS') {
    res.writeHead(204);
    res.end();
    return;
  }

  const urlPath = (req.url || '/').split('?')[0];

  if (urlPath === '/' || urlPath === '/manifest.json') {
    const manifest = buildManifest();
    const body = JSON.stringify(manifest, null, 2);
    res.writeHead(200, { 'Content-Type': 'application/json; charset=utf-8' });
    res.end(req.method === 'HEAD' ? undefined : body);
    console.log(`[PC -> SWITCH] ${req.method} ${urlPath} -> v${manifest.version} (${(manifest.sizeBytes / 1024).toFixed(0)} KB)`);
    return;
  }

  if (urlPath === '/the-resistance-switch.nro') {
    const nroFile = findNroPath();
    if (!fs.existsSync(nroFile)) {
      res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
      res.end('Arquivo .nro não encontrado. Rode "npm run release:switch" no PC primeiro.');
      return;
    }
    const stat = fs.statSync(nroFile);
    res.writeHead(200, {
      'Content-Type': 'application/octet-stream',
      'Content-Length': stat.size,
      'Content-Disposition': 'attachment; filename="the-resistance-switch.nro"',
    });
    if (req.method === 'HEAD') {
      res.end();
      return;
    }
    console.log(`[PC -> SWITCH] Enviando ${path.basename(nroFile)} (${(stat.size / 1024 / 1024).toFixed(2)} MB)...`);
    const stream = fs.createReadStream(nroFile);
    stream.pipe(res);
    stream.on('end', () => console.log('[PC -> SWITCH] Transferência concluída!'));
    return;
  }

  res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
  res.end('Use /manifest.json ou /the-resistance-switch.nro');
});

server.listen(PORT, '0.0.0.0', () => {
  const ips = getLocalIPv4s();
  const nroFile = findNroPath();
  const exists = fs.existsSync(nroFile);
  const manifest = buildManifest();

  console.log('\n==============================================================');
  console.log('  THE RESISTANCE — SERVIDOR DE ATUALIZAÇÃO (PC -> SWITCH)');
  console.log('==============================================================');
  console.log(`  Versão servida : v${manifest.version}`);
  console.log(`  Arquivo .nro   : ${exists ? `${nroFile} (${(manifest.sizeBytes / 1024 / 1024).toFixed(2)} MB)` : 'NÃO GERADO (rode npm run release:switch)'}`);
  console.log('');
  console.log('  No Nintendo Switch, abra a aba ATUALIZAÇÕES e digite:');
  for (const ip of ips) {
    console.log(`    ->  ${ip}:${PORT}`);
  }
  console.log('');
  console.log('  Mantenha o PC e o Switch na mesma rede Wi-Fi.');
  console.log('  Pressione Ctrl+C para encerrar o servidor.');
  console.log('==============================================================\n');
});
