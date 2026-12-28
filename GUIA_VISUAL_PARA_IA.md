# Guia Visual e Arquitetura para IAs — The Resistance (Nintendo Switch OLED)

> **Versão atual publicada:** `v0.11.0` (C++ nativo · `libnx` + `SDL2` · `1280×720` portátil OLED / `1920×1080` Dock Full HD)
> **Repositório único público:** `tennuca-star/the-resistance-switch` (código-fonte, docs, previews, `manifest-nativo.json` e Releases `nativo-vX.Y.Z` no mesmo lugar).
> **Objetivo deste arquivo:** permitir que qualquer IA (Gemini, Claude, ChatGPT, etc.) entenda **100% do visual atual, das regras e da estrutura do código** para analisar telas, sugerir melhorias de UI/UX e manter consistência total com o jogo que roda no Nintendo Switch.

---

## 1. Onde ver o visual real (100% fiel ao Switch)

1. **Galeria interativa em HTML (todas as 23 telas reais embutidas):**
   - [`docs/PREVIEW_VISUAL_ATUAL.html`](docs/PREVIEW_VISUAL_ATUAL.html) — arquivo HTML único contendo os 23 renders reais gerados diretamente pelo motor C++ (`SDL2`).
2. **Screenshots reais em `1280×720` (`preview_real/`):**
   - Cada imagem abaixo é gerada exatamente pelo mesmo código C++ que compila o `.nro` do Switch (`./preview_rapido.sh`).

### Galeria das Telas Atuais (`v0.11.0`)

| Tela | Preview Real (`1280×720`) | Arquivo C++ Principal |
| :--- | :--- | :--- |
| **01 · Home (com partida salva)** | ![Home com save](preview_real/01_home_com_save.png) | `native/src/ui_home.h` |
| **01 · Home (sem partida salva)** | ![Home sem save](preview_real/01_home_sem_save.png) | `native/src/ui_home.h` |
| **02 · Setup — Aba 1: Como Jogar** | ![Setup Aba 1](preview_real/02_setup_aba1_como_jogar.png) | `native/src/ui_setup.h` |
| **02 · Setup — Aba 2: Regras & Papéis** | ![Setup Aba 2](preview_real/02_setup_aba2_regras.png) | `native/src/ui_setup.h` |
| **02 · Setup — Aba 3: Jogadores (5p)** | ![Setup 5p](preview_real/02_setup_aba3_jogadores_5p.png) | `native/src/ui_setup.h` |
| **02 · Setup — Aba 3: Jogadores (8p)** | ![Setup 8p](preview_real/02_setup_aba3_jogadores_8p.png) | `native/src/ui_setup.h` |
| **02 · Setup — Aba 3: Jogadores (10p)** | ![Setup 10p](preview_real/02_setup_aba3_jogadores_10p.png) | `native/src/ui_setup.h` |
| **03 · Papel — Olhos Fechados** | ![Papel Olhos](preview_real/03_papel_olhos_fechados.png) | `native/src/ui_role.h` |
| **03 · Papel — Cortina (Passar Controle)** | ![Papel Cortina](preview_real/03_papel_cortina.png) | `native/src/ui_role.h` |
| **03 · Papel — Revelado Resistência (Azul)** | ![Papel Azul](preview_real/03_papel_revelado_azul.png) | `native/src/ui_role.h` |
| **03 · Papel — Revelado Espião (Vermelho)** | ![Papel Vermelho](preview_real/03_papel_revelado_vermelho.png) | `native/src/ui_role.h` |
| **04 · Convocação (6 jogadores)** | ![Convocação 6p](preview_real/04_convocacao_6p.png) | `native/src/ui_convoke.h` |
| **04 · Convocação (8 jogadores)** | ![Convocação 8p](preview_real/04_convocacao_8p.png) | `native/src/ui_convoke.h` |
| **04 · Convocação (10 jogadores)** | ![Convocação 10p](preview_real/04_convocacao_10p.png) | `native/src/ui_convoke.h` |
| **05 · Votação Secreta** | ![Votação Secreta](preview_real/05_votacao_secreta.png) | `native/src/main.cpp` (`drawPlayerGrid`, `Phase::TeamVote`) |
| **05 · Resultado da Votação** | ![Resultado Votação](preview_real/05_votacao_resultado.png) | `native/src/main.cpp` (`drawPlayerGrid`, `Phase::TeamVote`) |
| **06 · Execução Secreta da Missão** | ![Execução](preview_real/06_execucao_missao.png) | `native/src/main.cpp` (`Phase::MissionExecution`) |
| **07 · Revelação (Embaralhando)** | ![Embaralhando](preview_real/07_revelacao_embaralhando.png) | `native/src/main.cpp` (`Phase::MissionReveal`) |
| **07 · Revelação (Cartas Reveladas)** | ![Revelada](preview_real/07_revelacao_revelada.png) | `native/src/main.cpp` (`Phase::MissionReveal`) |
| **08 · Tiro Final do Assassino** | ![Tiro Final](preview_real/08_tiro_final.png) | `native/src/main.cpp` (`Phase::Assassination`) |
| **09 · Fim de Jogo (Troféus + Papéis)** | ![Fim de Jogo](preview_real/09_fim_de_jogo.png) | `native/src/main.cpp` (`Phase::GameOver`) |
| **10 · Menu de Pausa** | ![Pausa](preview_real/10_pausa.png) | `native/src/main.cpp` (`drawPause`) |
| **11 · Dossiê Completo (5 Colunas R1–R5)** | ![Dossiê](preview_real/11_dossie.png) | `native/src/main.cpp` (`drawHistoryOverlay`) |

---

## 2. Mapa de Arquivos Chave do Projeto

| Arquivo | Função |
| :--- | :--- |
| [`native/src/ui_theme.h`](native/src/ui_theme.h) | **Tokens globais de design** (cores OLED, alturas de cabeçalho/rodapé, fontes, margens, glazes azul/vermelho). |
| [`native/src/ui_gfx.h`](native/src/ui_gfx.h) | Primitivas SDL2 (`roundedRectGrad`, `drawAgentAvatarV16`, `drawRoundPillV16`, `drawImpactBanner`, `drawFooter`, `focusGlow`). |
| [`native/src/ui_home.h`](native/src/ui_home.h) | Tela Inicial (Regras, Nova Partida, Continuar com save; atualizar só ZL+ZR no rodapé). |
| [`native/src/ui_setup.h`](native/src/ui_setup.h) | Setup em 3 abas (Como Jogar, Regras & Papéis, Jogadores 5–10). |
| [`native/src/ui_role.h`](native/src/ui_role.h) | Distribuição secreta de papéis (Olhos Fechados → Cortina Horizontal → Revelação Azul/Vermelha). |
| [`native/src/ui_convoke.h`](native/src/ui_convoke.h) | Convocação da equipe (5–10 agentes, líder, próximo líder, pílulas R1–R5). |
| [`native/src/version.h`](native/src/version.h) | **Fonte única da versão** (`APP_VERSION_STR`); Makefile/docs acompanham. |
| [`native/src/ui_grid.h`](native/src/ui_grid.h) / [`native/src/ui_dossier.h`](native/src/ui_dossier.h) | Grade de votação/tiro e dossiê compartilhados entre jogo e preview. |
| [`native/src/main.cpp`](native/src/main.cpp) | Loop principal, HUD superior (`drawScoreBar`), Votação, Execução, Revelação, Tiro Final, Fim de Jogo, Pausa e Dossiê em 5 colunas. |
| [`native/src/game_core.h`](native/src/game_core.h) | Regras oficiais do jogo *The Resistance* (5 a 10 jogadores, modo Clássico e Completo com Comandante, Guarda-Costas, Assassino, Falso Comandante, Infiltrado, Espião Cego). |
| [`native/tests/render_preview.cpp`](native/tests/render_preview.cpp) | Exportador headless que gera as 23 telas reais em `preview_real/`. |
| [`AUDITORIA_UI_ASSETS.md`](AUDITORIA_UI_ASSETS.md) | Inventário técnico completo de fontes, sprites (`romfs/`) e elementos visuais. |

---

## 3. Regras de Ouro (Não Quebrar ao Sugerir Mudanças)

1. **Legibilidade na TV a 3 metros+:** jogo de sala para família (5 a 10 pessoas, muitos não-gamers). **O NOME do jogador é sempre o protagonista** (maior que a foto).
2. **Fotos coloridas preenchendo o banner do card** (enquadramento pelo rosto, sem cortar a face): nunca tingir a foto pela cor do time/resultado — estado só por borda + selo + ✓/✗ (selo VOTOU neutro branco). Na revelação do papel, fundo neutro escuro igual para os dois times.
3. **Botões fixos no controle do Switch:**
   - `(Y)` = **Aprovar / Sucesso** (sempre à esquerda)
   - `(A)` = **Rejeitar / Sabotar** (sempre à direita)
   - `(X)` = **Abrir/Fechar Dossiê**
   - `(-)` = **Pausa**
   - `(+)` = **Confirmar**
   - `ZL + ZR` = **Atualizar jogo pelo Wi-Fi**
4. **Regra Anti-Entrega na Execução Secreta:** as cartas `SUCESSO (Y)` e `SABOTAR (A)` são visualmente idênticas para todos, **sem cursor**; se um jogador da Resistência apertar `(A)`, o jogo grava `SUCESSO` em silêncio (zero diferença visual, sonora ou de vibração).
5. **Votação Secreta:** enquanto todos votam, aparece apenas **`✓ VOTOU`** (nunca a escolha) até a revelação final.
6. **Dossiê por extenso:** zero abreviações; carta deslizando da direita, rodada por rodada (L/R), com propostas rejeitadas, nomes de quem aprovou/rejeitou, placar da votação, resultado e sabotagens.
7. **Sem faixas pesadas abaixo do placar:** usar cabeçalho tipográfico aberto com brilho suave e linha fina.

---

## 4. Como pedir sugestões para outra IA usando este repositório

Basta dizer para a outra IA:
> *"Acesse o repositório `tennuca-star/the-resistance-switch`, leia `GUIA_VISUAL_PARA_IA.md`, veja as imagens em `preview_real/` (ou `docs/PREVIEW_VISUAL_ATUAL.html`) e sugira melhorias de UI/UX respeitando as Regras de Ouro e a legibilidade em TV a 3 metros."*
