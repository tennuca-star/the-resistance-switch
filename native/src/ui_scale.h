// ui_scale.h — Resolução nativa sem upscale (v0.12.0).
//
// O jogo é desenhado num palco lógico de 1280x720 "unidades de design".
// No portátil a saída é 1280x720 (escala 1.0); na dock/TV é 1920x1080
// (escala 1.5). NADA é renderizado em 720p e esticado: o SDL transforma
// cada comando de desenho pela escala (retângulos/degradês/bordas nascem
// nos pixels do aparelho) e as fontes são rasterizadas já no tamanho de
// saída (ex.: nome de 56 unidades vira glifo de 84px na TV).
//
// Este arquivo é matemática pura (sem SDL) para poder ser testado no host
// em native/tests/test_core.cpp. Ver docs/RESOLUCAO.md.
#pragma once
#include <algorithm>
#include <cmath>

namespace UiScale {

constexpr int DESIGN_W = 1280;
constexpr int DESIGN_H = 720;

// Escala a partir do tamanho real de saída do renderer. Usa o menor eixo
// (o palco 16:9 sempre cabe inteiro) e limita a [0.5, 2.0] por segurança:
// saída inesperada nunca gera fonte gigante nem minúscula.
inline float scaleForOutput(int outW, int outH) {
    if (outW <= 0 || outH <= 0) return 1.0f;
    float s = std::min(float(outW) / float(DESIGN_W),
                       float(outH) / float(DESIGN_H));
    return std::max(0.5f, std::min(2.0f, s));
}

// Tamanho em pixels do aparelho para rasterizar uma fonte de `designPx`
// unidades de design (mínimo legível de 8px).
inline int fontRasterPx(int designPx, float scale) {
    float s = std::max(0.5f, std::min(2.0f, scale));
    return std::max(8, int(std::round(float(designPx) * s)));
}

// Subdivisões verticais do degradê: passos de no máximo ~1 pixel do
// aparelho (1 no portátil = idêntico ao desenho antigo; 2 na dock, onde
// 0,5 unidade = 0,75px — degradê nasce em 1080p, sem degrau de 720p).
inline int gradientSubSteps(float scale) {
    if (scale <= 1.01f) return 1;
    if (scale <= 1.75f) return 2;
    return 3;
}

// Largura/altura em unidades de design de uma textura rasterizada na
// escala (para desenhar com retângulo float exato: 1 texel = 1 pixel).
inline float designSizeOf(int texPx, float scale) {
    float s = std::max(0.5f, std::min(2.0f, scale));
    return float(texPx) / s;
}

} // namespace UiScale
