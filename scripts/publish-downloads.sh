#!/usr/bin/env bash
# Publica o .nro mais recente na branch "downloads" do GitHub (sempre 1 commit só,
# para o repositório não crescer a cada versão).
# Uso: npm run publish:downloads   (depois de npm run release:switch)
#
# Trava de segurança: NÃO publica se os testes falharem nem se a versão do
# package.json estiver diferente do APP_VERSION (src/platform/updater.js).
# Publica junto do .nro: manifest.json, SHA256.txt, README.md e o HTML offline.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

TMP=""
WORKTREE_STARTED=0
cleanup() {
  local status=$?
  cd "$ROOT" 2>/dev/null || true
  if [ -n "$TMP" ] && [ -d "$TMP" ]; then
    git worktree remove --force "$TMP" >/dev/null 2>&1 || rm -rf "$TMP"
  fi
  if [ "$WORKTREE_STARTED" = "1" ]; then
    git worktree prune >/dev/null 2>&1 || true
    git branch -D downloads-tmp >/dev/null 2>&1 || true
  fi
  exit "$status"
}
trap cleanup EXIT

VERSION="$(node -p "require('./package.json').version")"
APP_VERSION="$(node -e "
  const fs = require('fs');
  const src = fs.readFileSync('src/platform/updater.js', 'utf8');
  const m = src.match(/export const APP_VERSION = '([^']*)';/);
  if (!m) { console.error('APP_VERSION não encontrado em src/platform/updater.js'); process.exit(1); }
  console.log(m[1]);
")"
if [ "$VERSION" != "$APP_VERSION" ]; then
  echo "ERRO: versão dessincronizada — package.json está em v$VERSION, mas APP_VERSION (jogo) está em v$APP_VERSION." >&2
  echo "Rode \"npm run version:bump -- <versão>\" para sincronizar e gere o .nro de novo. Nada foi publicado." >&2
  exit 1
fi

[ -f the-resistance-switch.nro ] || { echo "Gere o .nro antes: npm run release:switch" >&2; exit 1; }

echo "Rodando os testes antes de publicar (se falhar, nada é publicado)..."
if ! npm test; then
  echo "ERRO: npm test falhou. Publicação cancelada — corrija os testes e tente de novo." >&2
  exit 1
fi

npm run build:web

TMP="$(mktemp -d)"
WORKTREE_STARTED=1
# Remove resíduo de uma publicação anterior interrompida, se houver.
git branch -D downloads-tmp >/dev/null 2>&1 || true
git worktree prune >/dev/null 2>&1 || true
git worktree add --detach "$TMP" >/dev/null 2>&1
cd "$TMP"
git checkout --orphan downloads-tmp >/dev/null 2>&1
git rm -rf . >/dev/null 2>&1 || true

cp "$ROOT/the-resistance-switch.nro" .
cp "$ROOT/dist/the-resistance-offline.html" .

if command -v sha256sum >/dev/null 2>&1; then
  sha256sum the-resistance-switch.nro > SHA256.txt
else
  shasum -a 256 the-resistance-switch.nro > SHA256.txt
fi

# manifest.json: o que o atualizador (e qualquer pessoa) usa para conferir
# versão, tamanho e integridade (sha256) do .nro publicado.
NRO_FILE="the-resistance-switch.nro" ROOT="$ROOT" node -e "
  const fs = require('fs');
  const crypto = require('crypto');
  const path = require('path');
  const pkg = JSON.parse(fs.readFileSync(path.join(process.env.ROOT, 'package.json'), 'utf8'));
  const nroFile = process.env.NRO_FILE;
  const buf = fs.readFileSync(nroFile);
  const manifest = {
    name: pkg.name || 'the-resistance-switch',
    version: pkg.version,
    changelog: pkg.releaseNotes || '',
    nroFile,
    nroPath: '/' + nroFile,
    sizeBytes: buf.length,
    sha256: crypto.createHash('sha256').update(buf).digest('hex'),
  };
  fs.writeFileSync('manifest.json', JSON.stringify(manifest, null, 2) + '\n');
  console.log('manifest.json: v' + manifest.version + ', ' + manifest.sizeBytes + ' bytes, sha256 ' + manifest.sha256);
"

sed "s/{{VERSION}}/v$VERSION/" "$ROOT/scripts/downloads-README.template.md" > README.md

git add -A
git commit -qm "release: v$VERSION the-resistance-switch.nro"
git push -f origin HEAD:downloads

echo "Publicado v$VERSION em: https://github.com/$(gh repo view --json nameWithOwner -q .nameWithOwner 2>/dev/null || echo '<usuario>/the-resistance-switch')/tree/downloads"
echo "Arquivos na branch downloads: the-resistance-switch.nro, manifest.json, SHA256.txt, README.md, the-resistance-offline.html"
# A limpeza do worktree/branch temporária acontece no trap de EXIT.
