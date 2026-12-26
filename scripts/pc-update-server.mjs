#!/usr/bin/env node
/**
 * Servidor local de atualização PC -> Nintendo Switch (Wi-Fi LAN)
 * Zero dependências externas (usa apenas módulos nativos do Node.js).
 *
 * Uso:
 *   npm run update-server
 *   (ou: PORT=8787 node scripts/pc-update-server.mjs)
 *
 * Rotas (somente GET/HEAD; qualquer outro método recebe 405):
 *   GET /manifest.json              -> versão, changelog, sizeBytes e sha256 do .nro real
 *   GET /the-resistance-switch.nro  -> o arquivo .nro
 */
import http from 'node:http';
import fs from 'node:fs';
import path from 'node:path';
import os from 'node:os';
import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const ROOT = path.resolve(__dirname, '..');
const PORT = parseInt(process.env.PORT || '8787', 10) || 8787;

function findNroPath(root = ROOT) {
  const candidates = [
    path.join(root, 'the-resistance-switch.nro'),
    path.join(root, 'dist', 'the-resistance-switch-fat.nro'),
    path.join(root, 'dist', 'the-resistance-switch.nro'),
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

function readPackageMeta(root = ROOT) {
  try {
    const raw = fs.readFileSync(path.join(root, 'package.json'), 'utf8');
    return JSON.parse(raw);
  } catch {
    return { version: '1.0.0', description: 'The Resistance Switch' };
  }
}

function sha256OfFile(filePath) {
  return crypto.createHash('sha256').update(fs.readFileSync(filePath)).digest('hex');
}

function buildManifest({ root = ROOT, nroFile = findNroPath(root), pkg = readPackageMeta(root) } = {}) {
  let sizeBytes = 0;
  let sha256 = null;
  let buildDate = new Date().toISOString().slice(0, 10);
  if (fs.existsSync(nroFile)) {
    const stat = fs.statSync(nroFile);
    sizeBytes = stat.size;
    sha256 = sha256OfFile(nroFile);
    buildDate = stat.mtime.toISOString().slice(0, 10);
  }
  return {
    name: pkg.name || 'the-resistance-switch',
    version: process.env.RELEASE_VERSION || pkg.version || '1.0.0',
    buildDate,
    changelog: process.env.RELEASE_NOTES || pkg.releaseNotes || 'Build pronto para Nintendo Switch OLED (60 FPS, até 8 controles e Pausa com Auto-Save).',
    nroFile: 'the-resistance-switch.nro',
    nroPath: '/the-resistance-switch.nro',
    sizeBytes,
    sha256,
  };
}

function createUpdateServer({ root = ROOT, nroFile = null } = {}) {
  const resolveNro = () => nroFile || findNroPath(root);
  const server = http.createServer((req, res) => {
    res.setHeader('Access-Control-Allow-Origin', '*');
    res.setHeader('Access-Control-Allow-Methods', 'GET, HEAD');
    res.setHeader('Cache-Control', 'no-store');
    res.on('error', (err) => {
      console.error(`[PC -> SWITCH] Erro na resposta para ${req.method} ${req.url}: ${err.message}`);
    });

    if (req.method !== 'GET' && req.method !== 'HEAD') {
      res.writeHead(405, {
        'Content-Type': 'text/plain; charset=utf-8',
        Allow: 'GET, HEAD',
      });
      res.end(`Método ${req.method} não permitido. Este servidor só aceita GET e HEAD.`);
      return;
    }

    const urlPath = (req.url || '/').split('?')[0];

    if (urlPath === '/' || urlPath === '/manifest.json') {
      const manifest = buildManifest({ root, nroFile: resolveNro() });
      const body = JSON.stringify(manifest, null, 2);
      res.writeHead(200, {
        'Content-Type': 'application/json; charset=utf-8',
        'Content-Length': Buffer.byteLength(body, 'utf8'),
      });
      res.end(req.method === 'HEAD' ? undefined : body);
      console.log(`[PC -> SWITCH] ${req.method} ${urlPath} -> v${manifest.version} (${(manifest.sizeBytes / 1024).toFixed(0)} KB)`);
      return;
    }

    if (urlPath === '/the-resistance-switch.nro') {
      const file = resolveNro();
      if (!fs.existsSync(file)) {
        res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
        res.end(req.method === 'HEAD'
          ? undefined
          : 'Arquivo .nro não encontrado. Rode "npm run release:switch" no PC primeiro.');
        return;
      }
      const stat = fs.statSync(file);
      res.writeHead(200, {
        'Content-Type': 'application/octet-stream',
        'Content-Length': stat.size,
        'Content-Disposition': 'attachment; filename="the-resistance-switch.nro"',
      });
      if (req.method === 'HEAD') {
        res.end();
        return;
      }
      console.log(`[PC -> SWITCH] Enviando ${path.basename(file)} (${(stat.size / 1024 / 1024).toFixed(2)} MB)...`);
      const stream = fs.createReadStream(file);
      stream.on('error', (err) => {
        console.error(`[PC -> SWITCH] Erro ao ler/enviar o .nro (${file}): ${err.message}`);
        if (!res.headersSent) {
          res.writeHead(500, { 'Content-Type': 'text/plain; charset=utf-8' });
          res.end('Erro ao ler o arquivo .nro no PC. Gere o .nro de novo e tente outra vez.');
        } else {
          res.destroy(err);
        }
      });
      stream.on('end', () => console.log('[PC -> SWITCH] Transferência concluída!'));
      stream.pipe(res);
      return;
    }

    res.writeHead(404, { 'Content-Type': 'text/plain; charset=utf-8' });
    res.end(req.method === 'HEAD' ? undefined : 'Use /manifest.json ou /the-resistance-switch.nro');
  });
  return server;
}

function main() {
  const server = createUpdateServer();
  server.on('error', (err) => {
    if (err.code === 'EADDRINUSE') {
      console.error(
        `\nERRO: a porta ${PORT} já está em uso neste PC.\n` +
        'Provavelmente o servidor de atualização já está rodando em outra janela ' +
        '(feche a janela antiga) ou outro programa usa essa porta.\n' +
        `Para usar outra porta: PORT=8788 npm run update-server (e digite IP:8788 no Switch).\n`,
      );
    } else {
      console.error(`\nERRO no servidor de atualização: ${err.message}\n`);
    }
    process.exit(1);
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
    if (exists) console.log(`  SHA-256        : ${manifest.sha256}`);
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
  return server;
}

const isMain = process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url);
if (isMain) main();

export { findNroPath, getLocalIPv4s, readPackageMeta, sha256OfFile, buildManifest, createUpdateServer };
