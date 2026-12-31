# Mapa dos arquivos — The Resistance · v0.18.0

Visual e regras: `docs/DESIGN.md`, `docs/IDENTIDADE_VISUAL.md`, `docs/FIGMA_ORGANIZADO.md`. Controles: `docs/CONTROLES.md`. **Textos/cores/tempos sem recompilar: `conteudo/conteudo.json` + `docs/CONTEUDO.md`** (parser em `native/src/content.h`).

Este arquivo mostra **onde fica cada parte do jogo**, para editar uma tela por
vez — ou mudar uma cor/componente **uma vez só** e valer no jogo inteiro
(igual à seleção inteligente do Illustrator).
O repositório é público: qualquer pessoa pode **ver** os arquivos, mas só
você (e quem você convidar) pode **alterar**.

## A ideia em duas frases

- **Tela** = um arquivo `ui_<tela>.h` em `native/src/`. Para mudar só a
  Home, edita-se só `ui_home.h` e sai uma atualização só dela.
- **Objeto compartilhado** (banner, placar, card, rodapé, cor, animação) =
  um componente único. Mudar o banner em `ui_banner.h` muda o banner em
  **todas** as telas de uma vez. Nunca redesenhar o mesmo objeto por tela.

## Seleção inteligente: para mudar X no jogo inteiro, edite aqui

| Quero mudar... | Arquivo único |
|---|---|
| Qualquer **cor** (fundo, azul, vermelho, verde, selos, degradês) | `native/src/ui_theme.h` — todos os tokens `HEX_*` e `HEX_ID_*`. |
| **Banner** de título/impacto e seus tons | `native/src/ui_banner.h` |
| **Placar/HUD** (RESISTÊNCIA × ESPIÕES estilo transmissão, pílulas R1–R5 com 2×, rejeições) | `native/src/ui_scoreboard.h` (peças) + `ui_scoreboard_screen.h` (montagem com os dados da partida) |
| **Banner do jogador** (casca escura, foto limpa sem banho de cor, borda de estado, nome gigante) | `native/src/ui_card.h` — `drawPlayerBanner` |
| **Selos/chips** (NA BATALHA, VOTOU, APROVOU, LÍDER, ROBÔ, contador...) | `native/src/ui_seal.h` — tons em `sealTone()` |
| **Grade/layout** dos cards (colunas, larguras, posições 5–10 jogadores) | `native/src/ui_layout.h` |
| **Rodapé colorido por posição**, ícones vetoriais Switch e **cartões de escolha (Y)/(A)** | `native/src/ui_footer.h` |
| **Modo tabuleiro** (mesa 5–10 jogadores, placar central físico, metades tocáveis) | `native/src/ui_board.h` + guia em `docs/MODO_TABULEIRO.md` |
| **Identidade visual** (paleta/raio do Figma) | `docs/IDENTIDADE_VISUAL.md` + `docs/FIGMA_ORGANIZADO.md` + referências em `assets/figma/` |
| **Animações e seleção Figma** (`#F6D588`, transições, intersticiais, score pop, partículas) | `native/src/ui_anim.h` |
| **Fundo** sala de guerra, casca de painel, fade | `native/src/ui_backdrop.h` |
| Motor de desenho (fontes Saira Condensed/Barlow, formas, sprites, relógio) | `native/src/ui_gfx.h` |
| **Resolução** portátil 720p × TV 1080p (escala, fonte nítida) | `native/src/ui_scale.h` + guia em `docs/RESOLUCAO.md` |

## Onde editar cada tela (todas desfragmentadas ✅)

| Tela | Arquivo |
|---|---|
| **Home Nova (Figma)** | `ui_home.h` — cabeçalho `#060B11`, 5 cards verticais (`opcoes_home.png`), relógio, versão, `ZL+ZR` atualizar |
| **Fluxo de Início — Passo 1 (TV vs. Tabuleiro) e Passo 2 (5–10 Jogadores)** | `ui_setup_flow.h` |
| **Central de Controles (Passo 3, Home e Pausa ao vivo)** | `ui_pad_center.h` — diagramas de pegada + 8 assentos com teste de ação traduzida |
| **Central de Agentes Fixos (Passo 4 e Home — 18 agentes oficiais)** | `ui_agents_center.h` — grade 6×3 + spotlight vertical (nome e foto fixos) |
| **Regras & Papéis da Partida (Passo 5)** | `ui_setup.h` + pontes em `ui_wrappers.h` |
| **Confira a Mesa (Resumo antes do 1º papel)** | `ui_prematch.h` (cards Figma) |
| **Papel** (olhos fechados → cortina → revelado) | `ui_role.h` + `ui_role_screen.h` |
| **Narração da noite** | `ui_night.h` |
| **Convocação** | `ui_convoke.h` + `ui_convoke_screen.h` |
| **Votação + Execução** (segredo, anti-entrega e modos de controle) | `ui_vote_execution.h` |
| **Revelação** (embaralhar e virar cartas) | `ui_reveal.h` |
| **Tiro Final** | `ui_sniper.h` |
| **Fim de Jogo** | `ui_gameover.h` |
| **Pausa** (6 opções incl. Controles ao vivo) e overlays | `ui_pause.h` |
| **Dossiê** | `ui_dossier.h` + ponte em `ui_wrappers.h` |
| **Regras / Papéis / Controles / Configurações** | `ui_rules.h` |
| **Atualizador Wi-Fi (fechamento limpo)** | `ui_update.h` + `update_check.cpp` |
| **Intro / Tutorial / Teste de controles** | `ui_intro.h` |
| **Rede / Atualização** (telas e modais) | `ui_net.h` + `ui_update.h` (lógica em `update_check.cpp`; guia em `docs/ATUALIZADOR.md`) |

## O que ainda fica no `main.cpp` (de propósito)

O `main.cpp` virou a "central": estado global, tradução dos botões físicos,
roteamento de telas/fases e execução dos comandos. A **entrada** das fases
da partida (quem apertou o quê, modos de controle, anti-entrega) continua
nele e em `game_flow.h` (entrar de fase, robôs, entrada simultânea) —
é o coração do segredo, mexer só com cuidado e teste no aparelho.
Salvar/carregar mora em `save_io.h`.

## Peças compartilhadas

| Arquivo | O que é |
|---|---|
| `ui_theme.h` | **Tokens**: todas as cores, tamanhos, margens, raios e fontes mínimas. |
| `ui_gfx.h` | Motor de desenho + inclui os componentes (`ui_anim`, `ui_banner`, `ui_card`, `ui_seal`, `ui_layout`, `ui_footer`, `ui_scoreboard`, `ui_backdrop`). |
| `game_core.h` | **Regras do jogo** (papéis, missões, votação, bots, salvar/carregar). Sem desenho, testado automaticamente. |
| `game_flow.h` | Fluxo da partida: fases, robôs, grade, entrada simultânea. |
| `save_io.h` | Perfis, configurações, placar da família, partida salva. |
| `update_check.cpp` | Atualizador: procura versão nova no GitHub, baixa, confere e instala no lugar (ZL+ZR). |
| `sound_fx.h` / `vibration.h` | Sons sintetizados / vibração dos controles. |
| `version.h` | **Fonte única da versão** do jogo. |

## Imagens, fontes e fundos

Ficam em `native/romfs/` e vão dentro do `.nro`: `fonts/` (Saira Condensed
e Barlow), `sprites/` (ícones `v16_*`, retratos, emblemas), `backgrounds/`
e `cacert.pem` (certificado do atualizador — **não apagar**).

## Como sai uma atualização (automático)

1. Edita-se o arquivo da tela (mudança local) **ou** o componente/token
   (mudança no jogo inteiro).
2. Sobe a versão em 3 lugares: `native/src/version.h`, `native/Makefile`
   (`APP_VERSION`, mesmo número) e a linha do `changelog-nativo.txt`
   (texto que aparece no Switch, até 500 caracteres, sem aspas).
3. Push na `main` → o GitHub roda os testes, compila o `.nro`, publica a
   Release e atualiza o `manifest-nativo.json` sozinho.
4. No Switch, **ZL+ZR** na Home oferece e instala a versão nova.

Não editar `manifest-nativo.json` na mão: quem escreve é o robô do GitHub.
Se a versão não mudar, nada é republicado (só testa e compila).

## Testes

- `native/tests/test_core.cpp` — regras do jogo (2.290 verificações).
- `native/tests/test_manifest.cpp` — formato da atualização (33 verificações).
- Os dois rodam sozinhos no GitHub a cada push; se falhar, nada publica.
- `native/tests/render_preview.cpp` — gera imagens das 25 telas no PC (23 + 2 intersticiais).

## Regras que nunca mudam numa edição de tela

- Botões: **(Y)** aprova/sucesso à esquerda, **(A)** rejeita/sabotar à
  direita, **(X)** dossiê, **(−)** pausa, **(+)** confirma, **ZL+ZR** atualiza.
- Execução secreta sem cursor; Resistência apertando (A) grava Sucesso em
  silêncio, sem diferença visual, sonora ou de vibração.
- Voto secreto mostra só **VOTOU** até a revelação.
- Nome do jogador sempre em evidência; foto preenchendo o card.
- Dossiê por extenso, sem abreviações; nenhum texto cortado ou em duas linhas.
- Sem barra amarela de seleção; foco branco-ciano com cantoneiras.
- Cor nova nunca vai solta na tela: entra como token em `ui_theme.h`.
  Objeto repetido nunca é redesenhado: vira componente compartilhado.
