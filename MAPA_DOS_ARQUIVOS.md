# Mapa dos arquivos — The Resistance · v0.13.0

Visual e regras: `docs/DESIGN.md`. Controles: `docs/CONTROLES.md`. **Textos/cores/tempos sem recompilar: `conteudo/conteudo.json` + `docs/CONTEUDO.md`** (parser em `native/src/content.h`).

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
| **Banner** de título/impacto e seus tons | `native/src/ui_banner.h` |
| **Placar/HUD** (RESISTÊNCIA × ESPIÕES, pílulas R1–R5, rejeições) | `native/src/ui_scoreboard.h` (peças) + `ui_scoreboard_screen.h` (montagem com os dados da partida) |
| **Banner do jogador** (casca + foto + degradê + nome gigante) | `native/src/ui_card.h` — `drawPlayerBanner` |
| **Selos/chips** (NA BATALHA, VOTOU, APROVOU, LÍDER, ROBÔ, contador...) | `native/src/ui_seal.h` — tons em `sealTone()` |
| **Grade/layout** dos cards (colunas, larguras, posições 5–10 jogadores) | `native/src/ui_layout.h` |
| **Rodapé**, glifos dos botões e **cartões de escolha (Y)/(A)** | `native/src/ui_footer.h` |
| **Modo tabuleiro** (mesa, placar central, metades tocáveis) | `native/src/ui_board.h` + guia em `docs/MODO_TABULEIRO.md` |
| **Identidade visual** (paleta/raio do Figma) | `docs/IDENTIDADE_VISUAL.md` + tokens `HEX_ID_*` em `ui_theme.h`; referências em `assets/figma/` |
| **Animações** (transições, intersticiais, anel de segurar, foco, partículas) | `native/src/ui_anim.h` |
| **Fundo** sala de guerra, casca de painel, fade | `native/src/ui_backdrop.h` |
| Tamanhos de fonte, margens, raios | `native/src/ui_theme.h` (tokens) |
| Motor de desenho (fontes, formas, sprites) | `native/src/ui_gfx.h` (inclui os componentes na ordem certa) |
| **Resolução** portátil 720p × TV 1080p (escala, fonte nítida) | `native/src/ui_scale.h` + guia em `docs/RESOLUCAO.md` — desenhe em 1280×720, a nitidez vem de graça |

## Catálogo de agrupamentos e variações

Cada agrupamento é **um objeto só**, com variações nomeadas (igual variação
de objeto no Illustrator). A tela escolhe a variação; o desenho mora no
componente. **Nunca redesenhar o mesmo objeto dentro de uma tela.**

| Agrupamento | Arquivo | Variações que existem | Telas que usam |
|---|---|---|---|
| **Placar/HUD** | `ui_scoreboard.h` + `ui_scoreboard_screen.h` | lado Resistência/Espiões (`ScoreSide`); pílula R1–R5 em 5 estados (futura, sucesso, sabotagem, atual, atual fora) cheia ou compacta; faixa de pílulas do card; rejeições (normal/perigo) | todas da partida; faixa em Convocação e Votação |
| **Banner do jogador** | `ui_card.h` (`drawPlayerBanner` + `PlayerBannerSpec`) | `Horizontal` (foto à esquerda), `Vertical` (foto cheia + degradê + nome na base), `Compact` (horizontal menor, 9–10 jogadores); foco/sombra, plaquinha P1–P10, nome sempre em uma linha; **estado por cor** (`CardState`: Battle/Leader/YourTurn/Voted/Waiting/Approved/Rejected…) em `drawCardStateEffect` | Convocação, Votação, Setup, Fim de Jogo, Execução, Tiro Final |
| **Banner de impacto** | `ui_banner.h` (`drawImpactBanner`) | tons `Neutral`, `Info`, `Success`, `Fail`, `Resistance`; com ou sem subtítulo | Votação, Execução, Revelação, Tiro Final, Fim de Jogo, Resumo |
| **Rodapé + botões** | `ui_footer.h` | rodapé com lista de itens (glifo + texto); glifos A/B/X/Y/+/-/D-Pad/L/R/ZL+ZR/Segurar A; botão cruz, ombro e D-Pad (Regras/Atualização) | todas as telas |
| **Cartão de escolha (Y)/(A)** | `ui_footer.h` (`drawChoiceCard`) | `Compact` (votação: aprovar/rejeitar equipe) e `Large` (execução: sucesso/sabotar). Os dois lados saem da mesma função = anti-entrega visual | Votação secreta, Execução |
| **Selos/chips/pílulas** | `ui_seal.h` (`sealTone` + `drawSealFit`/`drawSealBox`) | tons: `Success`, `Battle`, `SuccessDeep`, `Fail`, `SolidFail`, `NeutralWhite` (VOTOU), `Amber`, `AmberSolid`, `Leader`, `NextLeader`, `Muted`, `Dimmed`, `Accent`, `FactionRes/Spy`, `CounterOk/Wait`, `Timer/TimerLow`, `SaveChip`; largura abraçando o texto ou fixa, texto à esquerda ou centrado | Convocação, Votação, Setup, Dossiê, Fim de Jogo, Execução, Tiro Final, Papel, Home |
| **Layouts/grades** | `ui_layout.h` | grade horizontal 2 fileiras (3/4/5 colunas), grade vertical do tiro final (1 ou 2 fileiras), fileira única centrada (na tela ou dentro de um card) | Convocação, Votação, Setup, Fim de Jogo, Tiro Final, Execução, Revelação, Papel |
| **Animações/foco** | `ui_anim.h` | transição de tela (véu+faixa), intersticiais EQUIPE/VOTAÇÃO/MISSÃO/REVELAÇÃO/TIRO FINAL, anel de segurar, foco com cantoneiras, sombra, partículas (`FxEngine`) | Papel, Tiro Final e foco em todas as telas |
| **Fundo/painel** | `ui_backdrop.h` | fundo sala de guerra ou alerta vermelho, casca de painel com título/relógio/versão, fade de troca de tela | todas; painel em Regras, Rede e Teste de controles |
| **Interruptor** | `ui_banner.h` (`drawToggleSwitch`) | ligado, desligado, apagado (travado pelo modo clássico) | Setup (aba Regras) |

### Como adicionar uma variação nova

1. **Selo novo:** adicione um nome em `SealTone` e uma linha de cores no
   `sealTone()` em `ui_seal.h`. Na tela: `sealTone(SealTone::Novo, "TEXTO", "v16_icone")`
   e ajuste só altura/fonte se precisar.
2. **Tom de banner novo:** nome em `BannerTone` + uma linha no `bannerAccent()`.
3. **Banner do jogador diferente:** não copie o desenho. Passe outra
   `PlayerBannerSpec` (tipo, tamanhos, cores da casca) para `drawPlayerBanner`;
   selos e pílulas entram na área que a função devolve (`infoX`/`infoW`).
4. **Grade diferente:** parâmetro novo em `horizontalPlayerGrid`/
   `verticalPlayerGrid` em `ui_layout.h`, com padrão igual ao comportamento atual.
5. Depois de mexer: rode os testes do host e gere o preview (seção Testes).

### O que continua desenhado na própria tela (de propósito)

- **Cabeçalhos** da Home, do Setup e do placar: cada um tem estrutura própria
  (logo, abas, placar) — não são o mesmo objeto.
- **Abas** do Setup, do Dossiê e das Regras: parecidas, mas com conteúdo e
  cores diferentes por tela.
- **Cards especiais:** troféus do Fim de Jogo, resumo da sala (cor por
  jogador), aliados conhecidos do Papel e cartas da Revelação têm estrutura
  própria; usam foto/sombra/selo compartilhados onde o objeto é o mesmo.
- `drawFooter`: o parâmetro de item principal existe nas chamadas, mas hoje
  **não muda nada visualmente** — destacar o botão principal é decisão visual
  pendente, não ligar sem aprovação.
- `native/tests/render_preview.cpp` ainda copia parte do desenho das telas
  para gerar as imagens; se um componente mudar, confira o preview.

## Onde editar cada tela (todas desfragmentadas ✅)

| Tela | Arquivo |
|---|---|
| **Home** | `ui_home.h` — Home inteligente v0.14.3: card principal grande + secundários, foco, comandos (incl. ZL+ZR atualizar) |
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
