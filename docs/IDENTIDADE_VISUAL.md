# Identidade visual — The Resistance (Figma do Thiago)

Fonte da verdade: os três cards desenhados pelo Thiago no Figma
(vertical 321×520, horizontal 520×321, quadrado 321×321) e o quadro
`identidade_visual` montado a partir deles. Referências exportadas em
`assets/figma/` (arquivos `.png.b64` — o conector do GitHub não sobe
binário; para ver a imagem: `base64 -d card_vertical.png.b64 > card_vertical.png`).
Os cantos brancos fora do raio foram tratados com máscara arredondada
transparente, sem deformar a arte.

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

## Avatares

Os 18 agentes novos (`agente_01` a `agente_18`, 500×500 no Figma) são os
retratos oficiais desde a v0.15.0, embutidos em base64 em
`native/src/ui_avatar_assets.h` (224×224) porque o conector não sobe
binário — mesma rota dos botões da v0.14.8; o CI extrai os PNG para o
romfs a cada release. Os avatares antigos (`portrait_*`, `agent_*`) não
são mais usados pelo jogo; os arquivos continuam no repo até a limpeza
geral aprovada pelo Thiago (deletar um a um custaria muitas aprovações).
