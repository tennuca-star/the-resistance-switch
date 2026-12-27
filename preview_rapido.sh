#!/usr/bin/env bash
# preview_rapido.sh — Compila o render_preview e gera TODOS os 23 screenshots 1280x720 em preview_real/
# Uso:
#   ./preview_rapido.sh         (avatar Caracterizado — padrão)
#   ./preview_rapido.sh 0       (avatar Neutro — silhueta + iniciais)
set -e
cd "$(dirname "$0")"

AVATAR_MODE="${1:-1}"
OUT_DIR="preview_real"
BIN="/tmp/render_preview_resistance"

mkdir -p "$OUT_DIR"

echo "[1/2] Compilando render_preview.cpp..."
g++ -std=c++17 -O2 -Inative/src native/tests/render_preview.cpp -lSDL2 -lSDL2_image -lm -o "$BIN"

echo "[2/2] Exportando 23 screenshots 1280x720 reais em $OUT_DIR/ (avatar=$AVATAR_MODE)..."
SDL_VIDEODRIVER=dummy "$BIN" --all "$OUT_DIR" "$AVATAR_MODE"

echo "Pronto! Abra a pasta $OUT_DIR/ para inspecionar cada tela."
