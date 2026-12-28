# Mapa dos arquivos — The Resistance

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
| Qualquer **cor** (fundo, azul, vermelho, verde, selos, degradês) | `native/src/ui_theme.h` — todos os tokens `HEX_*`. Nenhuma tela tem cor solta no código. |
| **Banner** de título/impacto | `native/src/ui_banner.h` |
| **Placar/HUD** (RESISTÊNCIA × ESPIÕES, pílulas R1–R5, rejeições) | `native/src/ui_scoreboard_screen.h` (placar da partida) + `ui_scoreboard.h` (pílulas/HUD) |
| **Card do jogador** (foto, nome, selos NA BATALHA/VOTOU/APROVOU) | `native/src/ui_card.h` (foto/avatar) + `ui_grid.h` (grade e selos) |
| **Rodapé** e glifos dos botões (A/B/X/Y/+/-/D-Pad) | `native/src/ui_footer.h` |
| **Animações** (anel de segurar, brilho de foco, partículas) | `native/src/ui_anim.h` |
| **Fundo** sala de guerra, casca de painel, fade | `native/src/ui_backdrop.h` |
| Tamanhos de fonte, margens, raios | `native/src/ui_theme.h` (tokens) |
| Motor de desenho (fontes, formas, sprites) | `native/src/ui_gfx.h` |

## Onde editar cada tela (todas desfragmentadas ✅)

| Tela | Arquivo |
|---|---|
| **Home** | `ui_home.h` — cards, desenho, foco, comandos (incl. ZL+ZR atualizar) |
| **Setup** (Como Jogar / Regras / Jogadores) | `ui_setup.h` (desenho) + pontes em `ui_wrappers.h` |
| **Papel** (olhos fechados → cortina → revelado) | `ui_role.h` + `ui_role_screen.h` |
| **Resumo da sala / Narração da noite** | `ui_prematch.h` / `ui_night.h` |
| **Convocação** | `ui_convoke.h` + `ui_convoke_screen.h` |
| **Votação + Execução** (juntas: segredo e anti-entrega) | `ui_vote_execution.h` |
| **Revelação** (embaralhar e virar cartas) | `ui_reveal.h` |
| **Tiro Final** | `ui_sniper.h` |
| **Fim de Jogo** | `ui_gameover.h` |
| **Pausa** e overlays | `ui_pause.h` |
| **Dossiê** | `ui_dossier.h` + ponte em `ui_wrappers.h` |
| **Regras / Papéis / Controles / Configurações** | `ui_rules.h` |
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
| `ui_gfx.h` | Motor de desenho + inclui os componentes (`ui_anim`, `ui_banner`, `ui_card`, `ui_footer`, `ui_scoreboard`, `ui_backdrop`). |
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
- `native/tests/render_preview.cpp` — gera imagens das 23 telas no PC.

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
