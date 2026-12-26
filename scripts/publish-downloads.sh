#!/usr/bin/env bash
# Publica o .nro mais recente na branch "downloads" do GitHub (sempre 1 commit só,
# para o repositório não crescer a cada versão).
# Uso: npm run publish:downloads   (depois de npm run release:switch)
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

VERSION="$(node -p "require('./package.json').version")"
[ -f the-resistance-switch.nro ] || { echo "Gere o .nro antes: npm run release:switch"; exit 1; }
npm run build:web >/dev/null

TMP="$(mktemp -d)"
git worktree add --detach "$TMP" >/dev/null 2>&1
cd "$TMP"
git checkout --orphan downloads-tmp >/dev/null 2>&1
git rm -rf . >/dev/null 2>&1 || true

cp "$ROOT/the-resistance-switch.nro" .
cp "$ROOT/dist/the-resistance-offline.html" .
sha256sum the-resistance-switch.nro > SHA256.txt
sed "s/{{VERSION}}/v$VERSION/" "$ROOT/scripts/downloads-README.template.md" > README.md

git add -A
git commit -qm "release: v$VERSION the-resistance-switch.nro"
git push -f origin HEAD:downloads
cd "$ROOT"
git worktree remove --force "$TMP"
git branch -D downloads-tmp >/dev/null 2>&1 || true

echo "Publicado v$VERSION em: https://github.com/$(gh repo view --json nameWithOwner -q .nameWithOwner 2>/dev/null || echo '<usuario>/the-resistance-switch')/tree/downloads"
