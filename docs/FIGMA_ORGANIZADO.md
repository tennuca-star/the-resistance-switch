# Figma organizado — The Resistance

Documento da organização do arquivo do Figma do Thiago, renomeado para
**`the-resistance-identidade`**. Ele é a fonte oficial do visual do jogo:
qualquer tela pode ser refeita a partir dele sem bagunça.

Base de sincronização desta entrega: main na **v0.16.0** (commit
`ed68933`). Esta entrega é só documentação — nenhum arquivo de código foi
tocado. A integração no código é do Antigravity.

## Como o Thiago trabalha (método)

- Ele faz só **esboços rápidos, mesmo bagunçados**: fundo azul escuro, um
  card-modelo na posição, layouts para 5 a 10 jogadores, quadrados
  arredondados soltos nas cores dos estados e um rodapé-modelo com os
  ícones dos botões do Switch.
- Ele **não desenha cada variação**: mostra a paleta uma vez e o
  card-modelo, e o jogo aplica a cor. Só desenha detalhe separado quando
  muda mais que a cor (selo, coroa, símbolo).
- O **Muse organiza** o Figma — o que vira componente, instância e grupo,
  nomes padronizados — e monta as telas com prévia para o Thiago aprovar.
- O **Antigravity revisa e corrige o código** no GitHub e integra o visual
  organizado no jogo.
- O Thiago só aprova vendo. Desenhar 100% detalhado não é tarefa dele.

## Estrutura do arquivo

Três páginas (limite do plano gratuito do Figma):

| Página | O que tem |
|---|---|
| `01_identidade` | `identidade_visual` e `cores_paleta`, visíveis |
| `02_componentes` | Componentes-mestre, instâncias e grupos de peças |
| `03_esbocos` | Layouts e esboços do Thiago; dentro dela, a seção `04_telas` **oculta** |

A seção `04_telas` fica dentro de `03_esbocos` porque o plano gratuito
permite só 3 páginas. Se um dia houver plano com mais páginas, basta mover
a seção para uma página própria.

**Oculto permanece oculto.** Tudo que o Thiago deixou oculto continua
oculto: as bibliotecas e telas de referência dentro de `04_telas`
(`biblioteca_telas_jogo`, `biblioteca_botoes_badges`,
`biblioteca_fichas_mapa`, `biblioteca_icones_selos`,
`biblioteca_cards_selecionados`, `biblioteca_elementos`,
`biblioteca_hash`, `telas_referencia`) e os 2 cards legados duplicados
(`card_vertical_legado_quadrado` e `card_vertical_legado_horizontal` em
`02_componentes`). Eram testes e projetinhos de cor; só fica visível o que
ele deixou para ajustar. Nada foi apagado.

## Componentes, instâncias e grupos

**41 componentes-mestre** em `02_componentes`, incluindo:

- Cards (conjuntos de componentes): `card_vertical` **321×520**,
  `card_horizontal` **520×321**, `card_quadrado` **321×321**.
- Avatares: `agente_01` a `agente_18`, cada um um componente próprio.
- Peças de tela: `cabecalho`, `rodape`, `card_opcao_votacao`,
  `opcoes_home`, ícones de botões e os 2 cards legados ocultos.

**20 instâncias** trabalhando dentro dos cards e das peças (principalmente
os agentes dentro dos cards e peças dentro de cabeçalho, rodapé e opções).
Tela nova usa instância, nunca cópia solta do desenho: corrigiu no
componente-mestre, corrigiu em todo lugar.

**Grupos internos padronizados** nos três cards, com os mesmos nomes:
`textos`, `rounds`, `status`, `borda`, `base`. A máscara/recorte pertence
ao card: a foto do agente entra inteira e o card recorta, então cada
formato tem seu enquadramento sem precisar de foto separada.

Nomes de topo todos em minúsculas com underline, em português. Não sobrou
nome genérico (`Group`, `Component 1`, sufixo ` 2`) no topo do arquivo.

## Propriedades (ligar/desligar)

Não existe coleção de variáveis no arquivo. O ligar/desligar é feito por
**propriedade de componente**, que é o jeito certo aqui.

Nos três cards, as mesmas propriedades:

- **Nascem visíveis**: `nome`, `borda`, `degrade`, `placa`,
  `historico_votacao`, `resultado_round`.
- **Nascem desligados** os 9 status: `falta_votar`, `proximo_lider`,
  `lider_rodada`, `aprovado`, `convocado`, `selecionando`, `votou`,
  `alvo`, `sua_vez`.
- **Troca de instância** `agente`: escolhe qual dos 18 agentes aparece no
  card, já enquadrado pela máscara.

Conferido nos três cards: **nenhuma propriedade morta** — todas estão
ligadas a alguma camada e respondem ao ligar/desligar. Todos os cards
nascem iguais: sem status, com o resto visível.

## Identidade travada

Não inventar cor nova. A paleta veio dos cards desenhados pelo Thiago:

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

- Fonte única: **Saira Condensed Bold**. Nome 64 no vertical/quadrado e 96
  no horizontal (escala do Figma); apoio 16, histórico 14, número do round
  votado 9.
- Raio dominante **33** (placa, borda, status, degradê); exceções:
  selecionando **38**, bolas/cápsulas **39**.
- Nome gigante é o protagonista. Foto preenche o card sem esticar e sem
  cortar o rosto.
- Detalhes e aplicação no jogo: ver `docs/IDENTIDADE_VISUAL.md`.

## Esboços e variações permitidas

Em `03_esbocos` ficam os esboços do Thiago, sem apagar nada:

- Layouts de tela para **5 a 10 jogadores**: `layout_avatar_votacao`,
  `layout_avatar_tabuleiro`, `layout_cartas_votacao` e exemplos, com
  subgrupos de `5_jogadores` a `10_jogadores`.
- Tamanhos de card: `esboco_card_v1`, `esboco_card_quadrado`,
  `esboco_card_vertical`, `esboco_card_vertical_2`, `esboco_card_grande`,
  `esboco_card_horizontal`.

Os retângulos em vários tamanhos são as **variações permitidas de card —
nada além disso**, para não virar milhões de variações. Os retângulos dos
layouts são marcadores de posição e tamanho; trocá-los por instâncias
reais é uma etapa de teste visual, só quando o Thiago pedir.

## Decisões do Thiago

- **Home**: o modelo de tela home que ele fez (`opcoes_home`, `cabecalho`
  e `rodape`) é o modelo que substitui a home atual do jogo quando for
  integrado.
- **Ícones específicos** (resistência, espiões, coroa) ainda não foram
  desenhados por ele e **permanecem como estão** no jogo por enquanto.
- **Oculto permanece oculto** (ver Estrutura do arquivo).
- Modo tabuleiro é o caminho principal de teste com a família: Switch
  deitado na mesa, sem TV e sem papel. Ver `docs/MODO_TABULEIRO.md`.

## Estado no GitHub (v0.16.0)

- Os **18 avatares** (`agente_01.png` a `agente_18.png`) e os **13 botões**
  (`btn_*.png`) estão como PNG direto em `native/romfs/sprites/`,
  extraídos na v0.16.0 pelo Antigravity.
- Assets antigos de avatar foram removidos do jogo; os agentes novos são
  os retratos oficiais.
- Referências exportadas do Figma em `assets/figma/` como `.png.b64`
  (`card_vertical`, `card_horizontal`, `card_quadrado`,
  `identidade_visual`), porque o conector do GitHub não sobe binário.
- Documentos relacionados: `docs/IDENTIDADE_VISUAL.md`,
  `docs/MODO_TABULEIRO.md`, `docs/DESIGN.md`, `docs/ASSETS.md`.

## Como exportar de novo

1. No Figma, selecione o componente ou quadro (não a página inteira).
2. Painel **Exportar**: PNG, cards em 2x, identidade em 1x, avatares em 1x.
3. Nomeie em minúsculas com underline, igual ao nome do componente.
4. Como o conector não sobe binário, converta para base64
   (`base64 arquivo.png > arquivo.png.b64`) e coloque em `assets/figma/`,
   substituindo o arquivo de mesmo nome — sem duplicar nomes.
5. Avise no documento o que mudou e a partir de qual commit da main.

## Regras de sincronização Muse × Antigravity

- **Quem publica avisa** versão e commit. O outro parte dali, nunca
  sobrescreve o trabalho do outro.
- **Muse** cuida do Figma e da documentação. Não toca em arquivo C++,
  `native/src/*`, `manifest-nativo.json`, `version.h`, workflows nem
  `conteudo/conteudo.json`.
- **Antigravity** cuida do código: revisa, corrige, integra o visual
  organizado e publica as versões do jogo.
- Antes de qualquer envio, conferir o topo atual da `main` e partir dele.
- O Thiago aprova vendo a prévia; nada visual muda sem o ok dele.

## Atualização 2026-12-31 — referências da Home exportadas

A partir da main na **v0.17.0** (commit `2161000`, publicada pelo
Antigravity), as referências da Home nova foram exportadas do Figma e
estão em `assets/figma/` como `.png.b64`, prontas para integração:

- `opcoes_home.png.b64` — 1790×729 (reduzido de 3581×1459)
- `cabecalho.png.b64` — 3840×254
- `rodape.png.b64` — 3840×254

Esta entrega é só assets de referência e documentação — nenhum arquivo
de código foi tocado. A integração da Home nova no jogo é do
Antigravity, substituindo a home atual pelo modelo do Thiago.

## Atualização 2026-12-31 — referências dos botões exportadas

A partir do topo da main no commit `c3275d2` (referências da Home
nova, sobre a v0.17.0), as referências dos botões do Switch e da
fonte do rodapé foram exportadas do Figma e estão em `assets/figma/`
como `.png.b64`, prontas para o Antigravity refazer o rodapé:

- `icone_botoes.png.b64` — 2026×408; componentes `botao_l`,
  `botao_menos`, `botao_mais`, `botao_r`, `botao_down`, `botao_left`,
  `botao_right`, `botao_up` e `botao_stick`, cor quase branca
  `#F0F6FC`
- `texto_icone_botoes.png.b64` — 2026×299; rótulos do rodapé em
  `#F0F6FC` e dourado `#E8B33C`

Esta entrega é só assets de referência e documentação — nenhum arquivo
de código foi tocado. Refazer o rodapé no jogo, seguindo estas
referências, é do Antigravity.
