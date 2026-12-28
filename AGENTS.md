# Instruções para Assistentes de IA

Projeto: **The Resistance — Nintendo Switch** (homebrew `.nro` nativo
C++ `libnx`+`SDL2` em `native/`). Repositório único público
`tennuca-star/the-resistance-switch`. Dono joga com os primos na TV da
sala. **Responda sempre em português do Brasil, com "você".**

## Leia primeiro (fonte da verdade, nesta ordem)
1. `MAPA_DOS_ARQUIVOS.md` — onde fica cada tela/componente.
2. `docs/DESIGN.md` — visual: princípios 3m, fontes, cores, card e
   estados, catálogo de botões do rodapé, animações, checklist de release.
3. `docs/CONTROLES.md` — posição > letra, 3 modos de controle, SL/SR.
4. `docs/RESOLUCAO.md` — 720p portátil × 1080p TV nativo.
5. Código em `native/src/` + previews em `preview_real/`.

Documentos com aviso "HISTÓRICO" no topo são passado (era nx.js/HTML):
não usar como verdade.

## Regras travadas
- **(Y)** aprova/sucesso à esquerda, **(A)** rejeita/sabota à direita,
  **(X)** dossiê, **(−)** pausa, **(+)** confirma, **ZL+ZR** atualiza (Home).
- Anti-entrega: execução sem cursor, idêntica dos dois lados; Resistência
  apertando SABOTAR vira SUCESSO em silêncio. Votação secreta só mostra
  VOTOU (branco neutro). Animação nunca revela papel/voto.
- Nome do jogador é o protagonista; foto atrás, nome gigante na frente,
  uma linha, nunca cortado. Estado por cor no card, não carimbo.
- Foco branco-ciano + cantoneiras; nunca barra amarela. Fontes Saira
  Condensed (títulos/nomes) + Barlow (interface). Cores só via tokens de
  `ui_theme.h`. Textos em pt-BR simples; dossiê por extenso, sem abreviação.
- Palco 1280×720, escala 1,0/1,5 lida da saída real; margem 48.
- Funciona com 1 controle; até 8 é opcional. Segredo exige segurar (A).

## Fluxo de trabalho e lançamento
1. Editar local, regenerar previews (`./preview_rapido.sh`, `1 1080` p/ TV)
   e conferir visualmente as telas mexidas.
2. Testes host verdes: `test_core`, `test_manifest`, `test_diagnostics`.
3. Bump: `native/src/version.h` + `native/Makefile` + selo do README;
   `CHANGELOG.md` + `changelog-nativo.txt`; atualizar TODOS os docs
   (checklist em `docs/DESIGN.md` §9).
4. Push único na `main` → CI compila, publica Release `nativo-vX.Y.Z` e
   atualiza `manifest-nativo.json`. No Switch, **ZL+ZR** na Home atualiza
   no mesmo arquivo, sem cópia manual nem `.nro` extra.
