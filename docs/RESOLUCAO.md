# Resolução — portátil 720p e TV 1080p de verdade · v0.13.0

O jogo **não** desenha em 720p e estica para a TV. Ele desenha direto na
resolução de saída: **1280×720 no portátil** e **1920×1080 na dock/TV**.
Este documento explica como, em linguagem simples, para qualquer tela nova
já nascer nítida nas duas.

## A ideia: palco de design + escala de saída

- Todas as telas são desenhadas num palco lógico de **1280×720 unidades
  de design** (posições, tamanhos, margens de segurança da TV — nada disso
  muda entre portátil e dock).
- A **escala de saída** é `largura_real ÷ 1280`: **1,0** no portátil e
  **1,5** na TV Full HD. Ela é lida do tamanho real de saída do renderer
  (`SDL_GetRendererOutputSize`), não presumida — e fica registrada no log
  (`saida real=1920x1080 escala=1.50`).
- O SDL transforma cada comando de desenho pela escala
  (`SDL_RenderSetLogicalSize`): retângulos, bordas, selos, cantoneiras e
  prompts de botão **nascem nos pixels do aparelho**. É o "vetor" que
  escala: proporção 1 no portátil, proporção 1,5 na TV, sem borrão.
- A matemática mora em `native/src/ui_scale.h` (pura, testada no host em
  `native/tests/test_core.cpp`).

## O que nasce já no tamanho da TV

| Peça | Portátil (1,0) | Dock/TV (1,5) |
|---|---|---|
| Formas, bordas, selos, rodapé | 720p | 1080p (transformadas pelo SDL) |
| Fontes | nome de 56 → glifo de 56px | nome de 56 → glifo de **84px** |
| Degradê dos cards | passos de 1 unidade | passos de 0,5 unidade (~1px da TV) |
| Degradê atrás do nome | textura interpolada pela GPU | idem, sem degraus |
| Fundo procedural (reserva) | gerado 1280×720 | gerado 1920×1080 |
| Círculos/anel/cantos | textura primitiva 384×384 | idem (sobra resolução) |

Texto é desenhado com retângulo float exato: a textura da fonte já tem o
tamanho da saída, então **1 texel = 1 pixel** na TV, sem reamostragem por
arredondamento.

## Imagens (o limite honesto)

Foto não inventa detalhe: o que limita a nitidez na TV é o tamanho do
arquivo-fonte em `native/romfs/`:

- **Ícones** (`v16_*`, papéis): 256×256 — exibidos bem menores que isso;
  nítidos nas duas resoluções.
- **Retratos** (`portrait_*`): 256×320 — é o gargalo real de nitidez.
  Nos cards grandes amplia ~1,4× na votação secreta, ~1,8× na cortina do
  papel e ~2,0× no tiro final com 5–6 jogadores (nesses dois últimos já
  ampliava até no portátil). Correção de verdade um dia: retratos em
  512×640 (o carregador lê o PNG como está, sem mudar código).
- **Agentes** (`agent_*`): 192×192, exibidos a 66px na TV — sobra.
- **Ícones da Home** (`v16_book`/`v16_shield`/`v16_history`): 256×256 de
  fonte, exibidos a ~176 unidades lógicas = 264px na TV — ampliação de
  3%, desprezível.
- **Fundos** (`backgrounds/bg_*_v16`): 1280×720 exibidos em 1920×1080
  (1,5×). São imagens escuras de baixo detalhe atrás de tudo, então o
  efeito é suave; um dia, gerar em 1920×1080 (o carregador aceita).
- **Legados sem uso no código** (medido em 28/12/2026, ~3,4 MB no total):
  fundos antigos `bg_warroom.png` (1006 KB), `bg_red_alert.png` (1002 KB)
  e `bg_tactical.png` (659 KB); arte antiga da Home `home_play/rules/
  continue/updates.png` (~155 KB cada); `card_success.png` (100 KB);
  ícones `v16_audio/mediator/pass/vibration/dpad.png` (o D-Pad do rodapé
  virou vetor na v0.13.0); fontes legadas `body.ttf`, `body-bold.ttf`,
  `display.ttf`. Limpar um dia deixa o .nro menor — a remoção não é feita
  por snapshot (só texto), precisa de commit com deleção.

## Trocar dock ↔ portátil no meio do jogo

O jogo percebe a troca a cada frame (`appletGetOperationMode`), muda a
janela, relê a escala da saída real, limpa o cache de texto (as fontes
renascem no tamanho novo) e o fundo procedural se regenera sozinho. A
partida não é tocada: pode tirar da dock no meio da votação. O diagnóstico
anônimo continua registrando FPS por modo (TV/portátil).

## Como conferir (preview nas duas resoluções)

```bash
./preview_rapido.sh          # 23 telas 1280x720  -> preview_real/
./preview_rapido.sh 1 1080   # 23 telas 1920x1080 -> preview_real_1080/
```

O preview usa o mesmo caminho de desenho do jogo (palco lógico + escala),
então o que aparece no PNG 1080p é o que a TV mostra.

## Regra para telas novas

Desenhe sempre em unidades de design (1280×720) usando os componentes
compartilhados — a nitidez nas duas resoluções vem de graça. Só evite:
imagem nova menor que o tamanho exibido × 1,5, e degradê feito de faixas
grossas desenhadas à mão (use `roundedRectGrad` ou
`drawVerticalAlphaGradient`).

> Nota: o log do jogo registra `saida real=...` na abertura e a cada troca
> dock/portátil — é a prova no aparelho de qual resolução está valendo.
