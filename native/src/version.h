// version.h — FONTE ÚNICA da versão do jogo nativo.
// main.cpp (kVersion), update_check.cpp (kLocalVersion) e
// native/tests/render_preview.cpp leem daqui. Ao bumpar, atualize também
// native/Makefile (APP_VERSION, lido pelo devkitPro) e os cabeçalhos de docs.
#pragma once
#define APP_VERSION_STR "0.19.2"

// v0.19.2 — Jogo completo 100% em RmlUi (JOGO_COMPLETO_PARA_ANTIGRAVITY.md):
// Home aprovada + Parte 1 (Onde jogar, Quantidade, Central de Controles + Testar,
// Regras da partida, Continuar, Regras 5 passos, Ajustes 4 abas + Agentes 1/18,
// Atualizar) + Parte 2 (Quem vai jogar, Pre-jogo, Cortina, Papel, Debate/Start,
// Placar de Futebol rotativo, Equipe, Votacao, Resultado, Missao, Revelacao 4.2s,
// Historico/Dossie, Tiro Final, Fim de Jogo, Pausa) + 18 agentes 500x500.

// v0.18.0 — Redesign definitivo nivel Nintendo fiel ao Figma:
// Home Nova (cabecalho + opcoes_home), rodape colorido por posicao com icones
// vetoriais nitidos, selecao #F6D588 sem cantoneiras, cards limpos sem banho de
// cor na foto, placar estilo transmissao grande e colorido com 2x na M4, fluxo
// novo de inicio (TV/Tabuleiro -> 5..10 pessoas -> Central de Controles ->
// Central de Agentes fixos -> Regras -> Confira a Mesa), recuperacao limpa de
// standby longo (3+ dias), botao Voltar em todas as telas e atualizador com
// fechamento limpo sem auto-relaunch.

// v0.17.0 — Integracao completa de docs/FIGMA_ORGANIZADO.md: componentes-mestre
// card_horizontal (foto cheia a esquerda, capsulas R1..R5 + aneis vazados de
// historico de votacao no topo direito, nome gigante metalico na base),
// card_vertical e card_quadrado com os 9 status oficiais e Saira Condensed Bold.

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
