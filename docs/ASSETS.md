# Assets do jogo — onde ficam, como baixar e como trocar

Todos os assets do The Resistance (fotos, ícones, fundos e fontes) já estão
neste repositório, na pasta [`native/romfs/`](../native/romfs/). São
**53 arquivos visuais**. Não existe cópia duplicada em outra pasta: a pasta
[`assets/`](../assets/) só tem este guia resumido e o catálogo em JSON.

## Como baixar tudo pelo GitHub

- **Tudo de uma vez:** na página do repositório, botão verde **Code** →
  **Download ZIP**. Dentro do ZIP, os assets estão em `native/romfs/`.
- **Só os assets:** abra a pasta
  [`native/romfs`](https://github.com/tennuca-star/the-resistance-switch/tree/main/native/romfs)
  no GitHub e baixe arquivo por arquivo, ou use o ZIP acima e apague o resto.
- **Catálogo legível por máquina:** [`assets/catalogo.json`](../assets/catalogo.json)
  lista cada arquivo com caminho, categoria, tamanho e dimensões.

## Como o jogo usa os assets

Na hora de compilar, tudo que está em `native/romfs/` entra dentro do
arquivo do jogo (`.nro`). O código carrega cada imagem pelo nome, sem a
extensão: por exemplo, `portrait_0.png` é chamado de `portrait_0` no código.

## Como substituir um asset

1. Gere ou edite a imagem nova mantendo **o mesmo nome de arquivo**.
2. Mantenha **o mesmo tamanho em pixels** e o formato **PNG com fundo
   transparente** (retratos e ícones) — fundo só os `backgrounds/` têm.
3. **Sem texto dentro da imagem**: nome, número e palavras o jogo escreve
   por cima, porque mudam a cada partida.
4. Mande o arquivo para o Muse introduzir, ou substitua em
   `native/romfs/...` e publique uma versão nova. No Switch, ZL+ZR atualiza.

## Como pedir um asset novo para outra IA

Peça assim: "gere um PNG com fundo transparente, sem nenhum texto, no
estilo sala de guerra azul-marinho do The Resistance, tamanho
[largura]×[altura]". Tamanhos que o jogo já usa: retrato 256×320,
ícone 256×256, fundo 1280×720. Depois mande o arquivo aqui para o Muse
colocar no jogo e mostrar o preview antes de publicar. A ideia a longo
prazo é justamente essa: cada vez mais visual vindo de assets prontos
gerados do jeito que você imagina, e menos desenho feito em código.

## Estrutura do repositório (linguagem simples)

| Pasta | O que tem |
|---|---|
| `native/src/` | O código do jogo; cada tela mora em um arquivo `ui_*.h` |
| `native/romfs/` | **Os assets** que entram no jogo: `sprites/`, `backgrounds/`, `fonts/` |
| `assets/` | Este guia resumido + `catalogo.json` (sem duplicar imagem) |
| `conteudo/` | Textos e cores que mudam sem recompilar (`conteudo.json`) |
| `docs/` | Guias: design, controles, atualizador, assets (este) |
| `preview_real/` | Fotos reais de todas as telas do jogo |

## Catálogo completo

### Retratos dos jogadores (10)

| Arquivo | Tamanho | Dimensões | Onde é usado |
|---|---|---|---|
| `native/romfs/sprites/portrait_0.png` | 111 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_1.png` | 123 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_2.png` | 117 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_3.png` | 122 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_4.png` | 113 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_5.png` | 134 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_6.png` | 114 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_7.png` | 130 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_8.png` | 125 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |
| `native/romfs/sprites/portrait_9.png` | 110 KB | 256×320 | Foto do jogador nos cards (revisão, votação, convocação) |

### Avatares dos jogadores (10)

| Arquivo | Tamanho | Dimensões | Onde é usado |
|---|---|---|---|

### Ícones de interface (v16) (28)

| Arquivo | Tamanho | Dimensões | Onde é usado |
|---|---|---|---|
| `native/romfs/sprites/v16_agent.png` | 4 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_book.png` | 3 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_bot.png` | 3 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_check.png` | 3 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_clock.png` | 6 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_crosshair.png` | 6 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_crown.png` | 4 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_dossier.png` | 2 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_exit.png` | 3 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_eye.png` | 7 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_eye_off.png` | 6 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_gamepad.png` | 5 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_gamepads.png` | 6 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_history.png` | 6 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_lock.png` | 4 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_mask.png` | 6 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_play.png` | 2 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_shield.png` | 5 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_swords.png` | 3 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_trophy.png` | 5 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_users.png` | 6 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_warning.png` | 4 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/v16_x.png` | 3 KB | 256×256 | Ícone desenhado nas telas |

### Ícones da Home (4)

| Arquivo | Tamanho | Dimensões | Onde é usado |
|---|---|---|---|

### Cartas de missão (2)

| Arquivo | Tamanho | Dimensões | Onde é usado |
|---|---|---|---|
| `native/romfs/sprites/card_sabotage.png` | 103 KB | 256×256 | Ícone desenhado nas telas |

### Ícones de papel e símbolos (10)

| Arquivo | Tamanho | Dimensões | Onde é usado |
|---|---|---|---|
| `native/romfs/sprites/assassin_crosshair.png` | 95 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/blind_spy.png` | 81 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/bodyguard_shield.png` | 75 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/commander_star.png` | 90 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/deep_cover.png` | 88 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/false_commander.png` | 99 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/leader_crown.png` | 85 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/resistance_shield.png` | 109 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/skull_alert.png` | 113 KB | 256×256 | Ícone desenhado nas telas |
| `native/romfs/sprites/spy_mask.png` | 87 KB | 256×256 | Ícone desenhado nas telas |

### Fundos (5)

| Arquivo | Tamanho | Dimensões | Onde é usado |
|---|---|---|---|
| `native/romfs/backgrounds/bg_redalert_v16.png` | 68 KB | 1280×720 | Fundo das telas (sala de guerra / alerta) |
| `native/romfs/backgrounds/bg_warroom_v16.png` | 70 KB | 1280×720 | Fundo das telas (sala de guerra / alerta) |

### Fontes (10)

| Arquivo | Tamanho | Dimensões | Onde é usado |
|---|---|---|---|
| `native/romfs/fonts/Barlow-Bold.ttf` | 106 KB | — | Fonte do jogo (títulos ou interface) |
| `native/romfs/fonts/Barlow-ExtraBold.ttf` | 108 KB | — | Fonte do jogo (títulos ou interface) |
| `native/romfs/fonts/Barlow-Medium.ttf` | 101 KB | — | Fonte do jogo (títulos ou interface) |
| `native/romfs/fonts/Barlow-SemiBold.ttf` | 106 KB | — | Fonte do jogo (títulos ou interface) |
| `native/romfs/fonts/SairaCondensed-Bold.ttf` | 94 KB | — | Fonte do jogo (títulos ou interface) |
| `native/romfs/fonts/SairaCondensed-ExtraBold.ttf` | 94 KB | — | Fonte do jogo (títulos ou interface) |
| `native/romfs/fonts/SairaCondensed-SemiBold.ttf` | 94 KB | — | Fonte do jogo (títulos ou interface) |

O arquivo `native/romfs/cacert.pem` não é visual: é o certificado que o jogo usa para baixar atualizações com segurança. Não mexa nele.


## Botões do controle (btn_*.png)

Ícones `btn_a/b/x/y`, `btn_zl/zr/l/r`, `btn_plus/minus` e `btn_dpad` (256×256) vêm do pack [flat-gamepad-icons](https://github.com/RobTheFiveNine/flat-gamepad-icons) de RobTheFiveNine, licença Creative Commons Attribution-ShareAlike 4.0 (CC-BY-SA 4.0) — texto completo em `docs/LICENSE-flat-gamepad-icons.md`. `btn_sl/btn_sr` foram gerados no mesmo estilo.
