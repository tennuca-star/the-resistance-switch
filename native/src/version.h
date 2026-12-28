// version.h — FONTE ÚNICA da versão do jogo nativo.
// main.cpp (kVersion), update_check.cpp (kLocalVersion) e
// native/tests/render_preview.cpp leem daqui. Ao bumpar, atualize também
// native/Makefile (APP_VERSION, lido pelo devkitPro) e os cabeçalhos de docs.
#pragma once
#define APP_VERSION_STR "0.14.9"

// v0.14.0 — conteudo editavel sem recompilar (conteudo/conteudo.json,
// docs/CONTEUDO.md): textos/cores/tempos baixados no ZL+ZR.
// v0.13.0 — imersao 3m: estado por cor no card (sem carimbo), dieta de
// texto, intersticiais + transicoes, rodape vetorial, docs/DESIGN.md.
// v0.12.0 — resolucao nativa de verdade: escala lida da saida real
// (720p portatil x 1080p dock/TV), texto com retangulo exato (1 texel =
// 1 pixel), degrade em passos de pixel do aparelho, primitivas 384px,
// fundo procedural na resolucao de saida. Ver docs/RESOLUCAO.md.
// v0.11.0
// (nova tentativa do CI: container devkitPro falhou de forma transitoria)

// v0.13.0 (nova tentativa do CI: container devkitPro transitorio)

// v0.14.0 (nova tentativa do CI)

// v0.14.3 (nova tentativa do CI)

// v0.14.9 (nova tentativa do CI)
