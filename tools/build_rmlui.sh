#!/usr/bin/env bash
# Baixa (commit fixado da v6.1) e compila RmlUi estatico (librmlui.a) com
# FreeType e RMLUI_CUSTOM_RTTI=ON (-fno-rtti -fno-exceptions).
#
# Uso:
#   bash tools/build_rmlui.sh --host    # gera native/third_party/rmlui-host/librmlui.a
#   bash tools/build_rmlui.sh --switch  # gera native/third_party/rmlui-switch/librmlui.a
#                                       # (usa DEVKITPRO local ou container devkitpro/devkita64)
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
RMLUI_TAG="6.1"
RMLUI_COMMIT="58c751531f4c1a1eb2dc56f409b8e8a323a0c9ad"
SRC_DIR="$ROOT_DIR/native/third_party/rmlui-src"
HOST_OUT="$ROOT_DIR/native/third_party/rmlui-host"
SWITCH_OUT="$ROOT_DIR/native/third_party/rmlui-switch"

ensure_source() {
    if [ -f "$SRC_DIR/Include/RmlUi/Core.h" ]; then
        echo "[rmlui] Fonte ja presente em $SRC_DIR"
        return 0
    fi
    mkdir -p "$(dirname "$SRC_DIR")"
    echo "[rmlui] Clonando RmlUi v$RMLUI_TAG ($RMLUI_COMMIT)..."
    git clone --depth 1 --branch "$RMLUI_TAG" https://github.com/mikke89/RmlUi.git "$SRC_DIR"
    ACTUAL="$(git -C "$SRC_DIR" rev-parse HEAD)"
    if [ "$ACTUAL" != "$RMLUI_COMMIT" ]; then
        echo "[rmlui] AVISO: commit esperado $RMLUI_COMMIT, obtido $ACTUAL"
    fi
}

build_host() {
    ensure_source
    if [ -f "$HOST_OUT/librmlui.a" ]; then
        echo "[rmlui] librmlui.a (host) ja pronta: $HOST_OUT/librmlui.a"
        return 0
    fi
    mkdir -p "$HOST_OUT"
    cmake -S "$SRC_DIR" -B "$HOST_OUT" \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_SHARED_LIBS=OFF \
        -DRMLUI_SAMPLES=OFF \
        -DRMLUI_TESTS=OFF \
        -DRMLUI_CUSTOM_RTTI=ON \
        -DRMLUI_PRECOMPILED_HEADERS=OFF \
        -DRMLUI_FONT_ENGINE=freetype \
        -DCMAKE_CXX_FLAGS="-O2 -g0 -fno-rtti -fno-exceptions -ffunction-sections -fdata-sections -DRMLUI_STATIC_LIB"
    cmake --build "$HOST_OUT" --target rmlui_core -j"$(nproc)"
    ls -lh "$HOST_OUT/librmlui.a"
}

build_switch_in_env() {
    mkdir -p "$SWITCH_OUT"
    export DEVKITPRO="${DEVKITPRO:-/opt/devkitpro}"
    export DEVKITA64="${DEVKITA64:-$DEVKITPRO/devkitA64}"
    export PATH="$DEVKITPRO/devkitA64/bin:$DEVKITPRO/tools/bin:$DEVKITPRO/portlibs/switch/bin:$PATH"
    "$DEVKITPRO/portlibs/switch/bin/aarch64-none-elf-cmake" \
        -S "$SRC_DIR" -B "$SWITCH_OUT" \
        -DCMAKE_BUILD_TYPE=Release \
        -DBUILD_SHARED_LIBS=OFF \
        -DRMLUI_SAMPLES=OFF \
        -DRMLUI_TESTS=OFF \
        -DRMLUI_CUSTOM_RTTI=ON \
        -DRMLUI_PRECOMPILED_HEADERS=OFF \
        -DRMLUI_FONT_ENGINE=freetype \
        -DCMAKE_CXX_FLAGS="-O2 -g0 -fno-rtti -fno-exceptions -ffunction-sections -fdata-sections -DRMLUI_STATIC_LIB"
    cmake --build "$SWITCH_OUT" --target rmlui_core -j"$(nproc)"
    "$DEVKITPRO/devkitA64/bin/aarch64-none-elf-strip" -g "$SWITCH_OUT/librmlui.a" || true
    ls -lh "$SWITCH_OUT/librmlui.a"
}

build_switch() {
    ensure_source
    if [ -f "$SWITCH_OUT/librmlui.a" ]; then
        echo "[rmlui] librmlui.a (switch) ja pronta: $SWITCH_OUT/librmlui.a"
        return 0
    fi
    if [ -x "${DEVKITPRO:-/opt/devkitpro}/portlibs/switch/bin/aarch64-none-elf-cmake" ]; then
        build_switch_in_env
    else
        echo "[rmlui] Compilando librmlui.a (switch) via docker devkitpro/devkita64:latest..."
        docker run --rm \
            -v "$ROOT_DIR:/work" -w /work \
            -e HOST_UID="$(id -u)" -e HOST_GID="$(id -g)" \
            devkitpro/devkita64:latest \
            bash -euo pipefail -c '
                bash tools/build_rmlui.sh --switch
                chown -R "$HOST_UID:$HOST_GID" /work/native/third_party/rmlui-switch || true
            '
    fi
}

case "${1:-}" in
    --host)   build_host ;;
    --switch) build_switch ;;
    --all)    build_host; build_switch ;;
    *)
        echo "Uso: $0 --host | --switch | --all" >&2
        exit 2
        ;;
esac
