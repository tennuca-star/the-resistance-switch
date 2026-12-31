# Identidade visual — The Resistance (Figma do Thiago)

Fonte da verdade: os três cards desenhados pelo Thiago no Figma
(vertical 321×520, horizontal 520×321, quadrado 321×321) e o quadro
`identidade_visual` montado a partir deles. Referências exportadas em
`assets/figma/` (arquivos `.png.b64` — o conector do GitHub não sobe
binário; para ver a imagem: `base64 -d card_vertical.png.b64 > card_vertical.png`).
Os cantos brancos fora do raio foram tratados com máscara arredondada
transparente, sem deformar a arte.

A organização completa do arquivo do Figma (páginas, componentes,
instâncias, propriedades, esboços e regras de sincronização) está em
`docs/FIGMA_ORGANIZADO.md`.

## Cores oficiais (tokens `HEX_ID_*` em `native/src/ui_theme.h`)

| Uso | Hex |
|---|---|
| Fundo / placa | `#111926` |
| Fundo escuro (fim do degradê) | `#050910` |
| Borda | `#737373` |
| Nome | `#FFFFFF` → `#888888` |
| Dourado sua_vez / líder | `#E8B33C` (líder degrada até `#826422`) |
| Selecionando | `#F6D588` |
| Verde aprovado | `#2FBF71` |
| Vermelho alvo | `#FF2E31` |
| Azul votou | `#2E9BFF` |
| Próximo líder | `#2D9AFF` → `#1B5C99` |
| Cápsula de resultado | `#3D3D3D` → `#1C1C1C` |

## Tipografia, raio e tamanhos

- Fonte única dos cards: **Saira Condensed Bold**. Nome 64 no
  vertical/quadrado e 96 no horizontal (escala do Figma); apoio 16,
  histórico 14, número do round votado 9.
- Raio dominante **33** (placa, borda, status, degradê); exceções:
  selecionando **38**, bolas/cápsulas **39**.
- Cards: vertical **321×520**, horizontal **520×321**, quadrado **321×321**.
- Status (interruptores mostrar/ocultar nos três cards): `falta_votar`,
  `proximo_lider`, `lider_rodada`, `aprovado`, `convocado`,
  `selecionando`, `votou`, `alvo`, `sua_vez`. Peças base: `placa`,
  `degrade`, `borda`, `mascara`/`recorte`, `nome_jogador`,
  `historico_votacao`, `resultado_round`.

## Avatares e Aplicação em C++ (v0.16.0)

Os 18 agentes oficiais do Figma (`agente_01.png` a `agente_18.png`, 224×224) e os 13 ícones de botões (`btn_*.png`, 128×128) foram extraídos diretamente para `native/romfs/sprites/` na **v0.16.0**, removendo os headers base64 antigos (`ui_avatar_assets.h`, `ui_btn_assets.h`) e os 37 arquivos legados não utilizados (`portrait_*`, `agent_*`, `home_*`, fundos/fontes antigos).

Desde a **v0.17.0**, os componentes-mestre de `docs/FIGMA_ORGANIZADO.md` estão integrados diretamente em `native/src/ui_card.h` (`PlayerBannerKind::Horizontal`, `Vertical` e `Square`):
- **`card_horizontal`** (Convocação, Resultado da Votação e Fim de Jogo): foto em altura cheia à esquerda sem moldura separada, cápsulas `R1..R5` + anéis vazados de **`HISTÓRICO DE VOTAÇÃO`** no topo direito e nome gigante metálico (`#FFFFFF → #888888`, `Saira Condensed Bold`) na base.
- **`card_quadrado`** (1:1 no Modo Tabuleiro e Execução da Missão) e **`card_vertical`** (Votação Secreta e Tiro Final), todos com borda única por estado e degradês oficiais de Líder (`#E8B33C → #826422`) e Próximo Líder (`#2D9AFF → #1B5C99`).
