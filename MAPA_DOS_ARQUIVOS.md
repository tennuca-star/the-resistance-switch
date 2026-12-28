# Mapa dos arquivos — The Resistance

Este arquivo mostra **onde fica cada parte do jogo**, para editar uma tela por
vez sem mexer no resto. O repositório é público: qualquer pessoa pode **ver**
os arquivos, mas só você (e quem você convidar) pode **alterar**.

## A ideia em uma frase

Cada tela tem (ou vai ter) um arquivo próprio `ui_<tela>.h` em `native/src/`.
Para mudar só a Home, edita-se só `ui_home.h` — e sai uma atualização só dela.

## Onde editar cada tela

| Tela | Arquivo principal | O que ainda fica no `main.cpp` |
|---|---|---|
| **Home** ✅ completa | `native/src/ui_home.h` — cards, desenho, foco, navegação e comandos (incl. ZL+ZR atualizar) | Só traduzir os botões e executar o comando (trocar de tela, som, carregar save) |
| **Setup** (Como Jogar / Regras / Jogadores) | `native/src/ui_setup.h` — desenho das 3 abas | Entrada dos botões e teclado de nome |
| **Papel** (olhos fechados → cortina → revelado) | `native/src/ui_role.h` — desenho dos 3 estágios | Segurar (A), vibração do papel, fila de jogadores |
| **Convocação** | `native/src/ui_convoke.h` — desenho + selo NA BATALHA | Escolha da equipe e cronômetro |
| **Dossiê** | `native/src/ui_dossier.h` — carta que desliza da direita | Abrir/fechar e trocar de página |
| **Grade de jogadores** (Votação, Tiro Final) | `native/src/ui_grid.h` — cards, foto, nome, pílulas R1–R5, selos | Quem está na grade e o que cada modo significa |
| **Votação** | desenho no `main.cpp` (função `drawGame`) usando a grade | Fila de votos, modos de controle, segredo do VOTOU |
| **Execução** (Sucesso/Sabotar) | desenho no `main.cpp` (`drawGame`) | Regra anti-entrega e modos de controle |
| **Revelação** (embaralhar e virar cartas) | desenho no `main.cpp` (`drawGame`) | Tempo de cada carta e sons |
| **Tiro Final** | grade em `ui_grid.h` + banner no `main.cpp` | Segurar (A) por 1,2 s e mira |
| **Fim de Jogo** | desenho no `main.cpp` (`drawGame`) | Revanche / voltar ao menu |
| **Pausa** | desenho no `main.cpp` (`drawPause`) | Itens do menu de pausa |
| **Regras / Papéis / Controles / Configurações** | desenho no `main.cpp` (`drawRules`) | Abas e ajustes (volume, tema, controles) |
| **Intro / Tutorial / Teste de controles** | desenho no `main.cpp` | Entrada simples de cada um |
| **Rede / Atualização** | lógica em `native/src/update_check.cpp` | Telas de download/instalação no `main.cpp` |

✅ = tela já desfragmentada por completo (piloto: Home, v0.9.7).

## Peças compartilhadas (mexer aqui muda o jogo inteiro)

| Arquivo | O que é |
|---|---|
| `native/src/ui_theme.h` | Cores, tamanhos, margens e fontes mínimas — os "tokens" do visual. Mudar uma cor aqui muda em todas as telas. |
| `native/src/ui_gfx.h` | Motor de desenho: fontes (Saira Condensed + Barlow), rodapé com botões, pílulas R1–R5, foco branco-ciano, avatar/foto, sombras e degradês. |
| `native/src/game_core.h` | **Regras do jogo** (papéis, missões, votação, bots, salvar/carregar). Não tem desenho. Testado automaticamente. |
| `native/src/update_check.cpp` | Atualizador: procura versão nova no GitHub, baixa, confere e instala no lugar (ZL+ZR). |
| `native/src/sound_fx.h` | Sons sintetizados (sem arquivos de áudio). |
| `native/src/vibration.h` | Vibração dos controles (incl. o código de vibração do papel). |
| `native/src/version.h` | **Fonte única da versão** do jogo. |

## Imagens, fontes e fundos

Ficam em `native/romfs/` e vão dentro do `.nro`:

- `fonts/` — Saira Condensed e Barlow.
- `sprites/` — ícones (`v16_*`), retratos dos agentes e emblemas.
- `backgrounds/` — fundos da sala de guerra.
- `cacert.pem` — certificado para o atualizador baixar do GitHub com segurança. **Não apagar.**

## Como sai uma atualização (automático)

1. Edita-se o arquivo da tela (ex.: só `ui_home.h`).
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
- `native/tests/render_preview.cpp` — gera imagens das 23 telas no PC
  (opcional, fora do GitHub).

## Plano de desfragmentação (uma tela por atualização)

Ordem segura, da mais fácil para a mais delicada. Cada passo é uma
atualização própria, sem mudar visual nem regra:

1. ✅ **Home** — feita na v0.9.7 (piloto).
2. **Dossiê** — já quase pronta; falta só a entrada dos botões.
3. **Teste de controles** e **Intro/Tutorial** — isoladas e pequenas.
4. **Pausa** — menu vira lista de comandos.
5. **Fim de Jogo** — só lê o resultado; fácil de separar.
6. **Regras** — abas estáticas primeiro, Configurações depois.
7. **Revelação** — cuidado com o som de cada carta virando.
8. **Tiro Final** — cuidado com o tempo de segurar o botão.
9. **Convocação** (entrada) — mistura cronômetro e líder robô.
10. **Papel + "Esqueci meu papel"** — coração do segredo; testar no aparelho.
11. **Setup** (entrada) — uma aba por atualização.
12. **Votação + Execução** por último, juntas — segredo, anti-entrega e os
    três modos de controle moram aqui. É onde um erro pode entregar o jogo.

## Regras que nunca mudam numa edição de tela

- Botões: **(Y)** aprova/sucesso à esquerda, **(A)** rejeita/sabotar à
  direita, **(X)** dossiê, **(−)** pausa, **(+)** confirma, **ZL+ZR** atualiza.
- Execução secreta sem cursor; Resistência apertando (A) grava Sucesso em
  silêncio, sem diferença visual, sonora ou de vibração.
- Voto secreto mostra só **VOTOU** até a revelação.
- Nome do jogador sempre em evidência; foto preenchendo o card.
- Dossiê por extenso, sem abreviações; nenhum texto cortado ou em duas linhas.
- Sem barra amarela de seleção; foco branco-ciano com cantoneiras.
