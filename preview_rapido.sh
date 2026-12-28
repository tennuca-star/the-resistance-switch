#!/usr/bin/env bash
# preview_rapido.sh — Compila o render_preview e gera TODOS os 23 screenshots
# Uso:
#   ./preview_rapido.sh         (avatar Caracterizado — padrão, 1280x720 portátil)
#   ./preview_rapido.sh 0       (avatar Neutro — silhueta + iniciais)
#   ./preview_rapido.sh 1 1080  (1920x1080 dock/TV em preview_real_1080/)
set -e
cd "$(dirname "$0")"

AVATAR_MODE="${1:-1}"
RES="${2:-720}"
if [ "$RES" = "1080" ]; then OUT_DIR="preview_real_1080"; else OUT_DIR="preview_real"; fi
BIN="/tmp/render_preview_resistance"

mkdir -p "$OUT_DIR"

echo "[1/2] Compilando render_preview.cpp..."
g++ -std=c++17 -O2 -Inative/src native/tests/render_preview.cpp -lSDL2 -lSDL2_image -lm -o "$BIN"

echo "[2/2] Exportando 23 screenshots reais em $OUT_DIR/ (avatar=$AVATAR_MODE, res=$RES)..."
SDL_VIDEODRIVER=dummy "$BIN" --all "$OUT_DIR" "$AVATAR_MODE" "$RES"

echo "Pronto! Abra a pasta $OUT_DIR/ para inspecionar cada tela."
