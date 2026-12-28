> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Auditoria Completa de UI, Arquivos e Assets — The Resistance (Nintendo Switch)

> **Data da auditoria:** 27/12/2026  
> **Escopo:** Projeto nativo C++ (`native/`, alvo principal Nintendo Switch `.nro` — versão `0.9.1`) e inventário da camada legada JS/nx.js (`src/`, `romfs/`, `assets/`) na raiz do repositório.  
> **Regra respeitada:** Nenhum arquivo de código do jogo foi modificado durante esta auditoria.

---

## 1. Árvore de Arquivos do Projeto

### 1.1 Aplicação Nativa C++ (`native/` — Alvo Principal Nintendo Switch)

| Caminho | Papel (1 linha) |
| :--- | :--- |
| `native/Makefile` | Script de build devkitA64 (`the-resistance-nativo.nro`, `APP_TITLE="The Resistance"`, `APP_VERSION=0.9.1`, empacota `native/romfs/` e `native/icon.jpg`). |
| `native/icon.jpg` | Ícone do aplicativo no Homebrew Menu do Switch (`256×256` JPEG). |
| `native/README.md` | Documentação técnica e histórico da versão nativa C++. |
| `native/src/main.cpp` | Loop principal SDL2/libnx, máquina de estados de telas/fases, entradas (até 8 controles + Touch), saves/config e telas ainda não modularizadas. |
| `native/src/game_core.h` | Regras puras do jogo (5–10 jogadores, tabela de missões, papéis especiais, conhecimento por papel, IA de bots e serialização de save). |
| `native/src/ui_gfx.h` | Motor gráfico 2D sobre SDL2 + `stb_truetype` + `stb_image`: paleta, temas, carregamento de fontes/sprites, primitivas, HUD v1.6, rodapé e avatares. |
| `native/src/ui_home.h` | Renderização da **Tela 1 — Home** (v1.6: cabeçalho, 2 ou 3 cards verticais animados e rodapé). |
| `native/src/ui_setup.h` | Renderização da **Tela 2 — Setup** (v1.6 refinada: 3 abas — `1 · Como Jogar`, `2 · Regras`, `3 · Jogadores`). |
| `native/src/ui_role.h` | Renderização da **Tela 3 — Papel** (v1.6: 3 etapas — `Olhos Fechados`, `Cortina` e `Revelado Azul/Vermelho`). |
| `native/src/ui_convoke.h` | Renderização da **Tela 4 — Convocação** (v1.6: faixa superior, grade horizontal 5–10p, selo `NA BATALHA` e pílulas `R1..R5`). |
| `native/src/sound_fx.h` | Sintetizador PCM procedural em tempo real via SDL2 Audio (13 efeitos sonoros sem arquivos WAV/OGG em disco). |
| `native/src/vibration.h` | Controlador de HD Rumble individual para até 8 controles + Handheld (padrões `Short`, `Double`, `LongStrong`, `Click`, `DemoAll`). |
| `native/src/update_check.h` | Interface do atualizador OTA via GitHub Releases (A/B seguro e diagnóstico de rede). |
| `native/src/update_check.cpp` | Implementação HTTP/TLS (`libcurl` + `mbedtls` + `cacert.pem`), download com verificação SHA-256 e troca segura do `.nro`. |
| `native/src/dns_util.h` | Resolução DNS auxiliar sem uso de `nifmCreateRequest`. |
| `native/src/manifest_util.h` | Parser e validação do `manifest-nativo.json` (versão, URL, tamanho e SHA-256). |
| `native/src/stb_image.h` | Biblioteca single-header de decodificação de imagens PNG/JPG em memória (substitui `SDL2_image` no Switch). |
| `native/src/stb_truetype.h` | Biblioteca single-header de rasterização de fontes `.ttf` em bitmaps RGBA (substitui `SDL2_ttf` no Switch). |
| `native/tests/render_preview.cpp` | Executor host Linux (SDL2 software renderer + `SDL2_image`) que renderiza screenshots reais `1280×720` dos headers C++ (`ui_*.h`). |
| `native/tests/test_core.cpp` | Suíte de testes unitários no host para regras, papéis, votos, missões e IA de bots (`game_core.h`). |
| `native/tests/test_manifest.cpp` | Testes unitários para parsing e comparação de versão do manifesto OTA (`manifest_util.h`). |
| `native/romfs/cacert.pem` | Bundle de certificados CA raiz usado pelo `libcurl`/`mbedtls` para conexões HTTPS com o GitHub. |
| `native/romfs/backgrounds/` | 5 imagens PNG `1280×720` de fundo (2 usadas pela v1.6 e 3 legadas sem uso). |
| `native/romfs/fonts/` | 10 arquivos `.ttf` (7 pesos ativos de `Saira Condensed` + `Barlow`, e 3 cópias legadas sem uso). |
| `native/romfs/sprites/` | 66 arquivos PNG (10 retratos monocromáticos `portrait_0..9`, 10 `agent_0..9`, 14 sprites legados, 4 cards Home legados e 28 ícones `v16_*.png`). |

### 1.2 Raiz, Documentação, Scripts e Camada Legada (nx.js / Web)

| Caminho | Papel (1 linha) |
| :--- | :--- |
| `README.md` / `SWITCH_INSTALL.md` / `AGENTS.md` | Documentação geral do projeto, instruções de instalação no Switch e diretrizes para agentes. |
| `1_GERAR_NOVO_NRO.bat` / `2_SERVIDOR_WIFI_SWITCH.bat` | Scripts Windows auxiliares para build local e servidor Wi-Fi de atualização rápida. |
| `docs/v1.6-spec/` | Especificação visual aprovada v1.6 (`the-resistance-preview-redesenhado.html`, `guia-conversao-the-resistance.md`, `PACOTE-IA-DESIGN-COMPLETO.md`). |
| `docs/design/` e `docs/figma-templates/` | Documentos de design anteriores (`v0.7.0`/`v0.8.0`) e 9 SVGs de referência de telas. |
| `docs/*.md` / `docs/preview-atual-v0.8.0.html` | Planos históricos, mapas de assets e preview HTML da versão `0.8.0`. |
| `src/` (20 arquivos `.js`) | Implementação original/legada em JavaScript (nx.js + navegador) — **não compilada** no `.nro` nativo C++. |
| `romfs/` (14 arquivos) e `assets/sprites/` | RomFS e sprites (`256×256`) da versão legada `nx.js` (`the-resistance-switch.nro`). |
| `scripts/` (9 arquivos `.mjs`/`.py`/`.sh`) | Scripts de build da versão JS, bump de versão, geradores antigos de ícones/sprites e publicação no GitHub. |
| `tests/` (23 arquivos `.test.mjs`) | Testes automatizados da versão legada em JavaScript. |
| `package.json` / `index.html` / `nxjs.ini` | Configuração npm, entrada web e manifesto da versão legada JS. |

---

## 2. Configurações Globais de Tela e Visual

### 2.1 Resolução Lógica e Escalonamento (Portátil OLED vs. Dock TV)
- **Resolução lógica fixa:** `W = 1280`, `H = 720` (`native/src/ui_gfx.h:24`). Todas as coordenadas X/Y do jogo operam nesse espaço lógico `1280×720`.
- **Resolução física da janela (`native/src/main.cpp:2077-2090` e `2113-2127`):**
  - **Modo Portátil (OLED):** `appletGetOperationMode() != AppletOperationMode_Console` → janela `1280×720`, `g_fontScale = 1.0f`.
  - **Modo Dock (TV):** `appletGetOperationMode() == AppletOperationMode_Console` → janela `1920×1080` Full HD, `g_fontScale = 1.5f`.
  - **Hot-dock / undock em tempo real:** verificado a cada frame no loop `appletMainLoop()`; ao mudar o modo, executa `SDL_SetWindowSize()`, `SDL_RenderSetLogicalSize(g_ren, 1280, 720)` e `clearTextCache()` para re-rasterizar todas as fontes em 1,5× (evitando texto borrado na TV).
  - **Escalonamento SDL2:** `SDL_RenderSetIntegerScale(g_ren, SDL_FALSE)` + `SDL_RenderSetLogicalSize(g_ren, 1280, 720)` + `SDL_BLENDMODE_BLEND`.
  - **Nota sobre fontes HiDPI:** `renderText()` (`ui_gfx.h:198-205`) rasteriza cada string em `rpx = round(px * g_fontScale)` (até `1.5×` na Dock) e desenha no destino lógico `1280×720`, aproveitando os `1920×1080` pixels físicos da TV.

### 2.2 Engine e Bibliotecas Gráficas / Áudio
Confirmado em `native/Makefile:65`:
- **Renderização 2D:** `SDL2` acelerado por hardware (`SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC`, fallback software) sobre `EGL` + `glapi` + `drm_nouveau` + `libnx`.
- **Carregamento de imagens no Switch:** **`stb_image.h`** embutido em `ui_gfx.h` (não linka `SDL2_image` no Switch; `SDL2_image` só é usado no executável host `native/tests/render_preview.cpp` para `IMG_SavePNG`).
- **Rasterização de fontes no Switch:** **`stb_truetype.h`** embutido em `ui_gfx.h` com cache LRU simples de até `750` texturas `SDL_Texture*` (`g_textCache`, limpa inteiro ao passar de 750). Não usa `SDL2_ttf`.
- **Áudio:** **`SDL2 Audio`** (`sound_fx.h`, PCM 16-bit estéreo 44.1 kHz, síntese procedural em C++ — **nenhum arquivo de áudio** em `romfs/`).
- **Rede / OTA:** `libcurl` + `mbedtls` + `mbedx509` + `mbedcrypto` + `zlib`.

### 2.3 Fontes Carregadas (`ui_gfx.h:90-105`)

| Variável C++ | Alias Legado | Arquivo no `romfs/` | Contexto / Tamanhos típicos (px lógicos) |
| :--- | :--- | :--- | :--- |
| `g_fontDisp600` | — | `fonts/SairaCondensed-SemiBold.ttf` | Carregada, mas **praticamente não utilizada** atualmente. |
| `g_fontDisp700` | — | `fonts/SairaCondensed-Bold.ttf` | Abas de Setup (`20px`), faixas/ribbons (`25–26px`), divisores ` / 3` (`24px`). |
| `g_fontDisp800` | `g_fontDisplay` | `fonts/SairaCondensed-ExtraBold.ttf` | Logo Home (`58px`), nomes de jogadores (`26–64px`), títulos de telas (`38–42px`), placar (`30–44px`), `"TODOS FECHEM OS OLHOS"` (`68px`), siglas iniciais (`16px`). |
| `g_fontUi500` | `g_fontBody` | `fonts/Barlow-Medium.ttf` | Textos corridos das telas legadas (Regras, Modais, Tutorial, Rede: `15–22px`). |
| `g_fontUi600` | — | `fonts/Barlow-SemiBold.ttf` | Descrições de cards/papéis (`13–18px`), subtítulos de Setup/Pausa/Dossiê (`14–16px`). |
| `g_fontUi700` | `g_fontBodyBold` | `fonts/Barlow-Bold.ttf` | Labels de rodapé (`15px`), versão (`15px`), progresso (`15px`), linhas de configuração (`16–19px`). |
| `g_fontUi800` | — | `fonts/Barlow-ExtraBold.ttf` | Chips, selos (`NA BATALHA`, `ESCOLHIDO`, `LÍDER`, `HUMANO/ROBÔ`), pílulas `R1..R5`, glifos de botão (`11–18px`). |

*(Na Dock, todos os tamanhos acima são rasterizados internamente em `px × 1.5` pelo `stb_truetype`.)*

### 2.4 Paleta de Cores Atual (HEX / RGBA)

#### A) Constantes Globais em `native/src/ui_gfx.h:34-48` (Tema Padrão `0: Sala de Guerra v1.6`)

| Token C++ | HEX | RGBA | Uso Principal |
| :--- | :--- | :--- | :--- |
| `C_BG` | `#0A0E14` | `(10, 14, 20, 255)` | Fundo base (fallback quando PNG de fundo não carrega). |
| `C_HEADER` | `#080C13` | `(8, 12, 19, 255)` | Barras superiores / fundos internos escuros. |
| `C_PANEL` | `#111927` | `(17, 25, 39, 255)` | Painéis de modal / overlays. |
| `C_CARD` | `#16202F` | `(22, 32, 47, 255)` | Fundo padrão de cards. |
| `C_CARD_TOP` / `C_CARD_FOCUS` | `#1C2C46` | `(28, 44, 70, 255)` | Topo de degradê dos cards / card em foco. |
| `C_TAB` | `#16202F` | `(22, 32, 47, 255)` | Abas inativas (telas legadas). |
| `C_BORDER` / `C_LINE` | `#2B3A4F` | `(43, 58, 79, 255)` | Bordas e linhas divisórias de 1–2px. |
| `C_FOCUS` | `#EAF7FF` | `(234, 247, 255, 255)` | Contorno e cantoneiras de foco AAA (branco-ciano). |
| `C_RES` | `#2E9BFF` | `(46, 155, 255, 255)` | Azul principal da Resistência. |
| `C_RES_DEEP` | `#0B2B4A` | `(11, 43, 74, 255)` | Azul profundo (fundo ativo de aba/seleção/card Resistência). |
| `C_CMD` | `#8FCBFF` | `(143, 203, 255, 255)` | Azul claro (destaques secundários, Comandante, valores). |
| `C_ACCENT` | `#7FE3FF` | `(127, 227, 255, 255)` | Ciano vivo de destaque (`RESISTANCE`, borda ativa). |
| `C_SPY` | `#E0333F` | `(224, 51, 63, 255)` | Vermelho principal dos Espiões / Sabotagem. |
| `C_SPY_DEEP` | `#3A0E15` | `(58, 14, 21, 255)` | Vermelho profundo (fundo de card Espião / alerta). |
| `C_TEXT` | `#F4F8FC` | `(244, 248, 252, 255)` | Texto primário (branco frio). |
| `C_TEXT2` | `#B9C9DA` | `(185, 201, 218, 255)` | Texto secundário / subtítulos. |
| `C_MUTED` | `#7E93AB` | `(126, 147, 171, 255)` | Texto discreto / rótulos inativos. |
| `C_GREEN` | `#2FBF71` | `(47, 191, 113, 255)` | Aprovação, sucesso, `NA BATALHA`, switches ligados. |
| `C_AMBER` | `#E8B33C` | `(232, 179, 60, 255)` | Líder, alertas de sigilo, Rodada 4 (2 sabotagens), rejeições. |
| `C_DARK` | `#0A1420` | `(10, 20, 32, 255)` | Texto escuro sobre botões claros (`(A)`, `(Y)`). |
| `C_AVATAR[0..9]` | `#3B82F6`, `#10B981`, `#F59E0B`, `#EC4899`, `#8B5CF6`, `#06B6D4`, `#F97316`, `#84CC16`, `#EF4444`, `#14B8A6` | — | Cores legadas de assento (ainda usadas em telas não convertidas como `drawPeekOverlay`, `g_preMatchSummary`). |

#### B) Temas Alternativos (`applyTheme()` em `ui_gfx.h:54-72`)
- **Tema 1 — OLED Clássico:** `C_BG=#060911`, `C_PANEL=#0C1424`, `C_CARD=#111A2B`, `C_BORDER=#334766`.
- **Tema 2 — Ano Novo Dourado:** `C_BG=#0B0A10`, `C_PANEL=#161320`, `C_CARD=#1E1A2A`, `C_BORDER=#634C2C`.
- **Tema 3 — Natal Festivo:** `C_BG=#08100B`, `C_PANEL=#101F17`, `C_CARD=#162B20`, `C_BORDER=#34634A`.

#### C) Cores Inline (`hex(...)` soltas no código)
Há **311 ocorrências** de `hex(0x...)` espalhadas diretamente nos arquivos `.h`/`.cpp` (fora das constantes globais):
- Exemplos recorrentes: `#101C2E` / `#111D2F` (base de degradê de card), `#0F1622` (painéis), `#141F30` (linhas internas), `#0E3A22` / `#16382C` / `#0D221B` (verde escuro `NA BATALHA`), `#B9F4D2` / `#7DE8AE` (verde claro texto/ícone), `#FF9AA3` / `#FFB3BA` (vermelho claro texto/ícone), `#FBE3A1` / `#F5D488` (âmbar claro texto), `#1A2638` / `#5B718C` (botões do rodapé).

---

## 3. Inventário Completo de Assets (`romfs/` e Imagens)

### 3.1 Fundos (`native/romfs/backgrounds/`)

| Caminho do arquivo | Tipo | Dimensão real (px) | Dimensão renderizada (px) | Telas onde é usado | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `native/romfs/backgrounds/bg_warroom_v16.png` | Fundo PNG | `1280×720` | `1280×720` | Todas as telas normais (`drawBackdrop` em `ui_gfx.h`) | Ativo (`71 KB`). |
| `native/romfs/backgrounds/bg_redalert_v16.png` | Fundo PNG | `1280×720` | `1280×720` | Alerta vermelho (`Assassination` / derrota Espiões via `drawBackdrop(..., mood=2)`) | Ativo (`69 KB`). |
| `native/romfs/backgrounds/bg_warroom.png` | Fundo PNG | `1280×720` | — | **NÃO USADO** | Legado v0.8 (`1,03 MB` desperdiçados no `.nro`). |
| `native/romfs/backgrounds/bg_red_alert.png` | Fundo PNG | `1280×720` | — | **NÃO USADO** | Legado v0.8 (`1,02 MB` desperdiçados no `.nro`). |
| `native/romfs/backgrounds/bg_tactical.png` | Fundo PNG | `1280×720` | — | **NÃO USADO** | Legado v0.8 (`675 KB` desperdiçados no `.nro`). |

### 3.2 Retratos e Avatares (`native/romfs/sprites/portrait_*` e `agent_*`)

| Caminho do arquivo | Tipo | Dimensão real (px) | Dimensão renderizada (px) | Telas onde é usado | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `native/romfs/sprites/portrait_0.png` .. `portrait_9.png` (10 arquivos) | Retrato PNG (monocromático) | `256×320` | Setup Tab 3: `82–144×234` (`cover`); Papel Olhos: `50×50`; Cortina: `186×216`; Papel Revelado: `166×218` e `118–184×190`; Convocação: `76–136×228` (`cover`); Telas legadas (`drawPlayerGrid`, `MissionExecution`, `GameOver`, `g_preMatchSummary`): variados via `drawSpriteRect` | Setup (Aba 3), Papel, Convocação, Votação, Execução, Tiro Final, Fim de Jogo, Resumo pré-partida | 10 agentes fictícios (5F/5M) em cinza-prata. Nas telas v1.6 usam `drawAgentAvatarV16` (`cover`); nas telas legadas ainda usam `drawSpriteRect` (esticam). |
| `native/romfs/sprites/agent_0.png` .. `agent_9.png` (10 arquivos) | Avatar PNG (legado) | `192×192` | `44×44` | Apenas `drawPeekOverlay` (estágio 1 — "Esqueci meu Papel") | Quase obsoleto (`663 KB` no `.nro`). Pode ser substituído por `drawAgentAvatarV16`. |

### 3.3 Ícones Vetoriais v1.6 (`native/romfs/sprites/v16_*.png`)

| Caminho do arquivo | Tipo | Dimensão real (px) | Dimensão renderizada (px) | Telas onde é usado | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `native/romfs/sprites/v16_agent.png` | Ícone PNG | `256×256` | `40×40` a `112×112` | Todas as telas com `drawAgentAvatarV16` quando `Avatar = Neutro` | Silhueta limpa tingida de `#9FB2C9`. |
| `native/romfs/sprites/v16_book.png` | Ícone PNG | `256×256` | `152×152` | Tela 1 — Home (card `REGRAS`) | Tingido `#8FCBFF`. |
| `native/romfs/sprites/v16_bot.png` | Ícone PNG | `256×256` | `16×16` | Tela 2 — Setup (Aba 3, chip `ROBÔ`) | Tingido `C_CMD`. |
| `native/romfs/sprites/v16_check.png` | Ícone PNG | `256×256` | `11–15` (pílulas R1..R5), `14` (`ESCOLHIDO`), `17` (`PARTIDA SALVA`), `22` (Pausa), `44` (Votação), `72` (Execução) | Home, Setup, HUD, Convocação, Votação, Execução, Pausa | Muito reutilizado com `drawSpriteTinted`. |
| `native/romfs/sprites/v16_clock.png` | Ícone PNG | `256×256` | `11–15` (pílulas R1..R5), `16×16` (cronômetro Convocação) | HUD (`drawScoreBar`/`drawHudV16`), Convocação, Votação | Indica rodada atual e cronômetro. |
| `native/romfs/sprites/v16_crosshair.png` | Ícone PNG | `256×256` | `24×24` (Setup), `36×36` (Papel), `42×42` (Tiro Final) | Setup (Aba 2), Papel (Assassino), Tiro Final (`drawPlayerGrid`) | Ícone do Assassino / mira. |
| `native/romfs/sprites/v16_crown.png` | Ícone PNG | `256×256` | `13×13` (Convocação), `16×16` (`drawPlayerGrid`) | Convocação, Votação (`drawPlayerGrid`) | Chip `LÍDER` e `PRÓXIMO LÍDER`. |
| `native/romfs/sprites/v16_dossier.png` | Ícone PNG | `256×256` | `28×28` (Pausa), `30×30` (Dossiê) | Pausa, Dossiê (`drawHistoryOverlay`) | Cabeçalho e menu. |
| `native/romfs/sprites/v16_dpad.png` | Ícone PNG | `256×256` | `26×26` | Rodapé (`drawFooter`) em quase todas as telas | Pré-colorido (azul-aço, não tingido). |
| `native/romfs/sprites/v16_exit.png` | Ícone PNG | `256×256` | `28×28` | Pausa (`Encerrar Partida`) | Tingido `#FF9AA3`. |
| `native/romfs/sprites/v16_eye.png` | Ícone PNG | `256×256` | `18×18` (Setup), `28×28` (Pausa) | Setup (Aba 1 `ABERTO`), Pausa (`Esqueci meu Papel`) | Ativo. |
| `native/romfs/sprites/v16_eye_off.png` | Ícone PNG | `256×256` | `24×24` (Setup), `36×36` (Papel), `84×84` (Olhos Fechados), `88×88` (sem aliados), `108×108` (`drawCurtain` fallback) | Setup (Aba 2), Papel (Olhos Fechados / Infiltrado / Espião Cego) | Ativo. |
| `native/romfs/sprites/v16_gamepad.png` | Ícone PNG | `256×256` | `84×84` | Setup (Aba 1 — `1 CONTROLE PASSANDO`) | Tingido `#7FE3FF`. |
| `native/romfs/sprites/v16_gamepads.png` | Ícone PNG | `256×256` | `84×84` | Setup (Aba 1 — `VÁRIOS CONTROLES`) | Tingido `#7DE8AE`. |
| `native/romfs/sprites/v16_history.png` | Ícone PNG | `256×256` | `152×152` (Home), `28×28` (Pausa) | Home (`CONTINUAR`), Pausa (`Salvar e Ir ao Menu`) | Ativo. |
| `native/romfs/sprites/v16_lock.png` | Ícone PNG | `256×256` | `18×18` (Setup), `16×16` (`drawPlayerGrid` voto secreto) | Setup (Aba 1 `SECRETO`), Votação | Ativo. |
| `native/romfs/sprites/v16_mask.png` | Ícone PNG | `256×256` | `24×24` (Setup), `36×36` (Papel), `42–44` (HUD/Pausa) | Setup (Aba 2), Papel (Espião/Falso Cmd), HUD, Pausa | Ativo. |
| `native/romfs/sprites/v16_pass.png` | Ícone PNG | `256×256` | `16×16` | `drawPlayerGrid` (indicador de vez) | Ativo. |
| `native/romfs/sprites/v16_play.png` | Ícone PNG | `256×256` | `28×28` | Pausa (`Continuar Partida`) | Ativo. |
| `native/romfs/sprites/v16_shield.png` | Ícone PNG | `256×256` | `24×24` (Setup), `36×36` (Papel), `42–44` (HUD/Pausa), `88×88` (sem aliados), `152×152` (Home) | Home, Setup, Papel, HUD, Pausa | Ativo. |
| `native/romfs/sprites/v16_swords.png` | Ícone PNG | `256×256` | `15–16` (Convocação / `drawPlayerGrid`) | Convocação, Votação | Selo `NA BATALHA`. |
| `native/romfs/sprites/v16_users.png` | Ícone PNG | `256×256` | `16×16` (Setup Aba 3), `84×84` (Setup Aba 1) | Setup (Abas 1 e 3) | Ativo. |
| `native/romfs/sprites/v16_warning.png` | Ícone PNG | `256×256` | `20×20` | Papel (faixa de sigilo) | Tingido `C_AMBER`. |
| `native/romfs/sprites/v16_x.png` | Ícone PNG | `256×256` | `11–15` (pílulas R1..R5), `44` (Votação), `72` (Execução) | HUD, Convocação, Votação, Execução | Sabotagem / Rejeição. |
| `native/romfs/sprites/v16_audio.png` | Ícone PNG | `256×256` | — | **NÃO USADO** | Reservado para Pausa v1.6 (item Áudio). |
| `native/romfs/sprites/v16_mediator.png` | Ícone PNG | `256×256` | — | **NÃO USADO** | Reservado para Pausa v1.6 (item Mediador). |
| `native/romfs/sprites/v16_trophy.png` | Ícone PNG | `256×256` | — | **NÃO USADO** | Reservado para Fim de Jogo v1.6 (3 troféus). |
| `native/romfs/sprites/v16_vibration.png` | Ícone PNG | `256×256` | — | **NÃO USADO** | Reservado para Pausa v1.6 (item Vibração). |

### 3.4 Sprites Legados (`native/romfs/sprites/` — v0.7/v0.8 ainda em uso ou obsoletos)

| Caminho do arquivo | Tipo | Dimensão real (px) | Dimensão renderizada (px) | Telas onde é usado | Observações |
| :--- | :--- | :--- | :--- | :--- | :--- |
| `native/romfs/sprites/resistance_shield.png` | Emblema PNG | `256×256` | `32–148` | Intro (`140`), Tutorial (`148`), Regras (`68`/`116`), Noite (`148`), Fim de Jogo (`32`/`64`) | Legado colorido (em telas não convertidas para v1.6). |
| `native/romfs/sprites/spy_mask.png` | Emblema PNG | `256×256` | `32–148` | Intro (`140`), Regras (`68`), Noite (`148`), Fim de Jogo (`32`/`64`) | Legado colorido. |
| `native/romfs/sprites/commander_star.png` | Emblema PNG | `256×256` | `32–148` | Regras (`68`), Noite (`148`), Fim de Jogo (`32–36`) | Via `roleMeta().spriteKey`. |
| `native/romfs/sprites/bodyguard_shield.png` | Emblema PNG | `256×256` | `32–148` | Regras (`68`), Noite (`148`), Fim de Jogo (`32–36`) | Via `roleMeta().spriteKey`. |
| `native/romfs/sprites/assassin_crosshair.png` | Emblema PNG | `256×256` | `32–148` | Regras (`68`/`116`), Noite (`148`), Fim de Jogo (`32–36`) | Via `roleMeta().spriteKey`. |
| `native/romfs/sprites/false_commander.png` | Emblema PNG | `256×256` | `32–148` | Regras (`68`), Noite (`148`), Fim de Jogo (`32–36`) | Via `roleMeta().spriteKey`. |
| `native/romfs/sprites/deep_cover.png` | Emblema PNG | `256×256` | `32–148` | Regras (`68`), Noite (`148`), Revelação Missão (`100–108` verso da carta), Fim de Jogo (`32–36`) | Usado como verso da carta na `MissionReveal` legada. |
| `native/romfs/sprites/blind_spy.png` | Emblema PNG | `256×256` | `32–148` | Regras (`68`), Noite (`148`), Fim de Jogo (`32–36`) | Via `roleMeta().spriteKey`. |
| `native/romfs/sprites/card_success.png` | Carta PNG | `256×256` | `108×108` | `MissionReveal` (carta revelada) | Legado v0.7. |
| `native/romfs/sprites/card_sabotage.png` | Carta PNG | `256×256` | `108–148` | Tutorial (`148`), Regras (`116`), `MissionReveal` (`108`) | Legado v0.7. |
| `native/romfs/sprites/leader_crown.png` | Emblema PNG | `256×256` | `38–148` | Tutorial (`148`), Regras (`116`), Fim de Jogo troféus (`38`) | Legado v0.7. |
| `native/romfs/sprites/skull_alert.png` | Emblema PNG | `256×256` | `148×148` | Narração da Noite (`nightNarrationSteps`) | Via `game_core.h`. |
| `native/romfs/sprites/home_play.png` | Arte card PNG | `340×260` | — | **NÃO USADO** | Legado v0.8 (`155 KB` mortos no `.nro`). |
| `native/romfs/sprites/home_rules.png` | Arte card PNG | `340×260` | — | **NÃO USADO** | Legado v0.8 (`159 KB` mortos no `.nro`). |
| `native/romfs/sprites/home_continue.png` | Arte card PNG | `340×260` | — | **NÃO USADO** | Legado v0.8 (`162 KB` mortos no `.nro`). |
| `native/romfs/sprites/home_updates.png` | Arte card PNG | `340×260` | — | **NÃO USADO** | Legado v0.8 (`162 KB` mortos no `.nro`). |

### 3.5 Fontes, Certificados, Ícone do App e Áudio

| Caminho do arquivo | Tipo | Dimensão real (px) | Uso | Observações |
| :--- | :--- | :--- | :--- | :--- |
| `native/romfs/fonts/SairaCondensed-{SemiBold,Bold,ExtraBold}.ttf` (3) | Fonte TTF | — | Ativo (`ui_gfx.h`) | `SairaCondensed-SemiBold.ttf` carregada mas quase sem uso. |
| `native/romfs/fonts/Barlow-{Medium,SemiBold,Bold,ExtraBold}.ttf` (4) | Fonte TTF | — | Ativo (`ui_gfx.h`) | Todos os 4 pesos usados. |
| `native/romfs/fonts/body.ttf`, `body-bold.ttf`, `display.ttf` (3) | Fonte TTF | — | **NÃO USADOS** | Cópias idênticas em bytes de `Barlow-Medium`, `Barlow-Bold` e `SairaCondensed-ExtraBold` (`308 KB` duplicados). |
| `native/romfs/cacert.pem` | Certificado PEM | — | `update_check.cpp` | TLS GitHub (`181 KB`). |
| `native/icon.jpg` | Ícone NRO | `256×256` | Empacotado via `Makefile` | Ícone do app no Switch. |
| *(Áudio)* | Síntese PCM | — | `sound_fx.h` | **0 arquivos de áudio** no repositório; 13 SFX gerados em código (44.1 kHz estéreo). |
| `romfs/sprites/*.png` (12) e `assets/sprites/*.png` (12) | Sprites JS legados | `256×256` | Apenas build legada JS (`nx.js`) | Não entram no `the-resistance-nativo.nro`. |

### 3.6 Resumo de Arquivos NÃO Carregados em `native/romfs/` (Peso Morto no `.nro`)
Total de **14 arquivos não utilizados** dentro de `native/romfs/` (**~3,70 MB** desperdiçados no `.nro`):
1. **Fundos legados (3 arquivos — 2,73 MB):** `bg_warroom.png`, `bg_red_alert.png`, `bg_tactical.png`.
2. **Cards Home legados (4 arquivos — 638 KB):** `home_play.png`, `home_rules.png`, `home_continue.png`, `home_updates.png`.
3. **Fontes duplicadas (3 arquivos — 308 KB):** `body.ttf`, `body-bold.ttf`, `display.ttf`.
4. **Ícones v1.6 aguardando telas 9/10 (4 arquivos — 17 KB):** `v16_audio.png`, `v16_mediator.png`, `v16_trophy.png`, `v16_vibration.png`.

---

## 4. Mapa Detalhado de Todas as Telas

> **Camadas (Z-index) globais no loop de renderização (`main.cpp:2700-2770`):**  
> `Z=0` Fundo (`drawBackdrop`) → `Z=1` Tela ativa (`SCR_*` ou `drawGame`) → `Z=2` Partículas/FX (`g_fx.draw`) → `Z=3` Banner de rodada (`drawRoundBannerOverlay`) → `Z=4` Overlays (`drawHistoryOverlay`, `drawPause`, `drawPeekOverlay`, `drawConfirmOverlay`, `drawTutorialOverlay`) → `Z=5` Modais OTA (`drawInstalling`, `drawDownloadModal`, `drawUpdateFailedModal`, `drawUpdateModal`, `drawPendingModal`) → `Z=6` Toast / ScreenFade.

### 4.1 Tela 0 — Intro (`g_introActive`)
- **Arquivo e função:** `native/src/main.cpp` → `drawIntro(double t)` (linhas 473–493).
- **Elementos visuais:**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Escudo Resistência | PNG (`resistance_shield`) | `x=-140→420, y=200` | `140×140` | Original | Left / Z=1 |
| Máscara Espião | PNG (`spy_mask`) | `x=1300→720, y=200` | `140×140` | Original | Left / Z=1 |
| Flash central | Código (`fillCircle`) | `cx=640, cy=270` | `r=180→340` | `C_FOCUS` (alpha decrescente) | Center / Z=1 |
| Título `THE RESISTANCE` | Código (`drawText`) | `x=640, y=404` | auto | `C_TEXT` / `g_fontDisplay` 68px | Center / Z=1 |
| Subtítulo `CONSELHO DE GUERRA` | Código (`drawText`) | `x=640, y=458` | auto | `C_FOCUS` / `g_fontBodyBold` 22px | Center / Z=1 |
| Dica pular | Código (`drawText`) | `x=640, y=650` | auto | `C_MUTED` / `g_fontBody` 16px | Center / Z=1 |

- **Controles:** `A`, `B` ou `+` pulam a introdução (encerra sozinha após `2.0s`).
- **Estados:** Animação de colisão (`0..0.85s`) + clarão (`0.65..1.10s`).

---

### 4.2 Tela 1 — Home / Menu Principal (`SCR_TITLE`) — *Convertida v1.6*
- **Arquivo e função:** `native/src/ui_home.h` → `renderHomeV16(...)` (chamada por `drawTitle()` em `main.cpp:547`).
- **Elementos visuais:**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Barra superior | Código (`SDL_RenderFillRect`) | `(0, 0)` | `1280×110` | `rgba(8,12,19,0.90)` + borda `C_BORDER` 1px | Top / Z=1 |
| Logo `THE RESISTANCE` | Código (`drawText`) | `y=56` (centrado) | auto | `C_TEXT` + `C_ACCENT` / `g_fontDisp800` 58px | Center / Z=1 |
| Versão (`v0.9.1`) | Código (`drawText`) | `(1232, 26)` | auto | `C_MUTED` / `g_fontUi700` 15px | Right / Z=1 |
| 2 ou 3 Cards verticais (`REGRAS`, `NOVA PARTIDA`, `CONTINUAR`) | Código (`roundedRectGrad` + `focusGlow`) | `y=160` (`-8px` em foco), centrados, `gap=20` | `368×452` (`r=20`) | `#1C2C46 → #111D2F`, borda `C_FOCUS`/`C_BORDER` 2px | Center / Z=1 |
| Caixa de arte interna + grade | Código (`roundedRectGrad` + `drawSceneGrid`) | `bx+16, by+16` | `336×288` (`r=14`) | Degradês azul/roxo + grade `32px` | Top / Z=1 |
| Ícone do card | PNG (`v16_book`, `v16_shield`, `v16_history`) | centrado na caixa de arte | `152×152` | Tingido `#8FCBFF` / `#7FE3FF` / `#C4B0F0` | Center / Z=1 |
| Título e subtítulo do card | Código (`drawText`) | `by+340` / `by+373` | auto | `C_TEXT` / `g_fontDisp800` 40px + `g_fontUi700` 17px | Center / Z=1 |
| Chip `PARTIDA SALVA` (só no card Continuar) | Código + PNG (`v16_check` 17×17) | `by+392` | `auto×26` (`r=13`) | `rgba(10,16,26,0.90)`, borda `C_BORDER` / `g_fontUi800` 14px | Center / Z=1 |
| Rodapé v1.6 | Código (`drawFooter`) + PNG (`v16_dpad` 26×26) | `(0, 668)` | `1280×52` | `rgba(7,11,18,0.96)` / `g_fontUi700` 15px | Center / Z=1 |

- **Controles:** `D-Pad / Stick` (navega cards), `A` (abre card), `+` (vai direto ao Setup), `X` (abre Tutorial 3 passos), `-` (abre Diagnóstico de Rede), `ZL+ZR` (força busca de atualização e abre Rede), `B` (sai do app), Touch nos cards.
- **Estados:** Card focado (`alpha=255`, elevação `-8px`, `focusGlow` + cantoneiras brancas); cards fora de foco (`alpha=196`); `CONTINUAR` oculto quando `g_hasSave == false` (centraliza 2 cards).

---

### 4.3 Tela 2 — Configurar Partida (`SCR_SETUP`) — *Convertida v1.6 (Refinada)*
- **Arquivo e função:** `native/src/ui_setup.h` → `renderSetupV16(...)` (chamada por `drawSetup()` em `main.cpp:700`).
- **Cabeçalho comum (3 abas):**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Barra superior | Código (`SDL_RenderFillRect`) | `(0, 0)` | `1280×86` | `rgba(8,12,19,0.95)` + borda `C_BORDER` 1px | Top / Z=1 |
| Título `CONFIGURAR PARTIDA` | Código (`drawText`) | `(48, 44)` | auto | `C_TEXT` / `g_fontDisp800` 38px | Left / Z=1 |
| 3 Abas (`1·COMO JOGAR`, `2·REGRAS`, `3·JOGADORES`) | Código (`roundedRect`) | `y=24`, alinhadas à direita (`x=738..1232`, `gap=10`) | `168×38`, `138×38`, `164×38` | Ativa: `C_RES_DEEP` + `C_ACCENT` 2px / `g_fontDisp700` 20px | Center / Z=1 |

- **Aba 0 (`1 · COMO JOGAR`):**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Barra `QUANTAS PESSOAS` | Código (`roundedRect`) | `(48, 108)` | `1184×58` (`r=13`) | `#0F1622`, borda `C_FOCUS`/`C_BORDER` / `g_fontDisp800` 24px | Left / Z=1 |
| Botões `5..10` | Código (`roundedRect`) | `x=330 + i*56, y=119` | `46×36` (`r=9`) | Sel: `C_RES_DEEP`+`C_FOCUS` / `g_fontDisp800` 23px | Center / Z=1 |
| Chips `X RESISTÊNCIA` / `Y ESPIÕES` | Código (`roundedRect`) | `y=121`, alinhados à direita (`x..1210`) | `auto×32` (`r=16`) | `#0E2A47`+`C_RES` / `#3D141D`+`C_SPY` / `g_fontUi800` 15px | Center / Z=1 |
| 3 Cards de Controle (`Passando`, `2 Pessoas`, `Vários`) | Código (`roundedRectGrad`) + PNG (`v16_gamepad`, `v16_users`, `v16_gamepads` `84×84`) + `v16_check` `14×14` | `y=190` (`-5px` foco), `gap=28` | `376×348` (`r=16`) | Arte `344×152` + grade `32px`; Título `g_fontDisp800` 35px; Desc `g_fontUi600` 16px + `g_fontUi700` 15px | Center / Z=1 |
| Barra `VOTO DA EQUIPE` + botões `SECRETO`/`ABERTO` | Código (`roundedRect`) + PNG (`v16_lock`, `v16_eye` `18×18`) | Barra `(48, 564)` / Botões `(934, 584)` e `(1078, 584)` | Barra `1184×76` / Botões `132×36` e `128×36` | `#0F1622`; botões `C_RES_DEEP`+`C_ACCENT` / `g_fontUi800` 14px | Left / Z=1 |

- **Aba 1 (`2 · REGRAS`):**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Painel Esquerdo / Painel Direito | Código (`roundedRect`) | `(48, 108)` / `(670, 108)` | `598×536` / `562×536` | `#0F1622`, borda `C_BORDER` 1px | Top / Z=1 |
| Resumo 1 linha (`X JOGADORES · Y RESISTÊNCIA · Z ESPIÕES`) | Código (`roundedRect` + `drawText`) | `(72, 128)` | `550×48` (`r=10`) | `#0A101B` / `g_fontDisp800` 23px (azul/vermelho) | Center / Z=1 |
| Cards `CLÁSSICO` / `COMPLETO` | Código (`roundedRect`) | `(72, 224)` / `(354, 224)` | `268×88` cada (`r=12`) | `C_RES_DEEP`+`C_ACCENT` / `g_fontDisp800` 28px + `g_fontUi600` 14px | Center / Z=1 |
| 3 Linhas `TEMPO E VISUAL` (Cronômetro, Mediador, Avatar) | Código (`roundedRect`) | `x=72, y=350 + i*52` | `550×44` (`r=9`) | `#141F30` + pílula valor `#0E2A47` (`h=28`) / `g_fontUi700` 16px | Left+Right / Z=1 |
| 5 Mini-cards `AGENTES POR RODADA` (`R1..R5`) | Código (`roundedRect`) | `x=72 + m*112, y=540` | `102×52` (`r=10`) | `#141F30` (R4 com 7+p: `#2D2212`+`C_AMBER`) / `g_fontDisp800` 25px | Center / Z=1 |
| 6 Linhas `PAPÉIS ESPECIAIS` + Switches compactos | Código + PNG (`v16_shield`, `v16_crosshair`, `v16_mask`, `v16_eye_off` `24×24`) | `x=694, y=162 + i*77` | `514×66`, ícone `40×40`, switch `50×26` | Switch estilo Switch (`#134E32`/`#34D399` + `ATIVO`/`DESLIGADO`) | Left+Right / Z=1 |

- **Aba 2 (`3 · JOGADORES`):**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Título `ELENCO DA MESA` + contador à direita | Código (`drawText`) | `(48, 114)` / `(1232, 115)` | auto | `C_TEXT` `g_fontDisp800` 26px / `C_CMD` `g_fontUi700` 15px | Left+Right / Z=1 |
| Grade balanceada 5–10 cards (`3+2`, `3+3`, `4+3`, `4+4`, `5+4`, `5+5`) | Código (`roundedRectGrad`) + `drawAgentAvatarV16` (PNG `portrait_*` ou `v16_agent`) | `topY=144`, `gap=18`, centrada | `382×238` (5–6p), `282×238` (7–8p), `222×238` (9–10p) | Avatar `146/110/84`px; Nome `46/36/29px`; chip compacto `HUMANO/ROBÔ` (`108/92×28`) | Left / Z=1 |

- **Controles:** `L/R` (troca aba), `D-Pad/Stick` (navega), `A` (seleciona/alterna; na Aba 3 abre teclado `swkbd` para renomear), `X` (Aba 3: alterna Humano/Robô), `-` (Aba 3: troca retrato/cor do agente), `+` (inicia partida), `B` (salva e volta à Home), Touch nos elementos.
- **Estados:** Foco (`focusGlow` + cantoneiras), Modo Clássico (esmaece os 6 papéis com `alpha=80` + faixa âmbar *"Modo Clássico: papéis especiais desativados"*), `Robô` (chip azul `C_RES`).

---

### 4.4 Tela 3 — Papel (`Phase::RoleReveal`) — *Convertida v1.6*
- **Arquivo e função:** `native/src/ui_role.h` → `renderRoleV16(...)` (chamada em `drawGame()` `main.cpp:1213`).
- **HUD superior:** Atualmente desenhado por `drawScoreBar()` (`main.cpp:394`, `1280×110`); no preview host usa `drawHudV16()` (`ui_gfx.h:904`, `1280×86`). *(Ver inconsistência na Seção 5.3!)*
- **Etapa 0 (`Olhos Fechados`):**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Círculo + ícone olho fechado | Código (`fillCircle`) + PNG (`v16_eye_off` `84×84`) | `cx=640, cy=206` | `148×148` (`r=74`) | `#10243C`, borda `C_ACCENT` 3px | Center / Z=1 |
| Título `TODOS FECHEM OS OLHOS` | Código (`drawText`) | `(640, 326)` | auto | `C_TEXT` / `g_fontDisp800` 68px | Center / Z=1 |
| Subtítulo instrução | Código (`drawText`) | `(640, 376)` | auto | `C_TEXT2` / `g_fontUi700` 19px | Center / Z=1 |
| Pílula `PASSE O CONTROLE PARA [NOME]` | Código + PNG `portrait_*` (`50×50`) ou círculo iniciais | `y=420`, centrada | `≥380×68` (`r=34`) | `#0F1622`, borda `C_AMBER` 2px / `g_fontDisp800` 34px | Center / Z=1 |
| Progresso (`N de M já viram o papel`) | Código (`fillCircle` + `drawText`) | `(640, 536)` | auto | `C_ACCENT` / `C_FOCUS` / `#2B3A4F` / `g_fontUi700` 15px | Center / Z=1 |

- **Etapa 1 (`Cortina`):**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Card central da Cortina | Código (`roundedRectGrad` + `focusGlow`) | `(420, 148)` | `440×488` (`r=18`) | `#1B2B44 → #101C2E`, borda `C_FOCUS` 2px | Center / Z=1 |
| Avatar do jogador | `drawAgentAvatarV16` (PNG `portrait_*` ou `v16_agent`) | `(547, 170)` | `186×216` | Neutro (zero cor de time) + selo `P#` | Center / Z=1 |
| Kicker + Nome gigante | Código (`drawText`) | `(640, 414)` / `(640, 470)` | auto | `C_MUTED` 14px / `C_TEXT` `g_fontDisp800` 64px | Center / Z=1 |
| Barra interna `SEGURE (A)` | Código (`drawHoldRing` `r=28` + `drawText`) | `(422, 542)` | `436×91` | `#080D15`, anel `C_FOCUS` / `g_fontUi800` 17px | Left / Z=1 |

- **Etapa 2 (`Revelado Azul / Vermelho`):**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Card esquerdo (`SEU PAPEL`) | Código (`roundedRectGrad`) | `(48, 128)` | `576×444` (`r=18`) | Azul `#0E3560→#081E38` (`C_RES`) ou Vermelho `#4A1019→#26090F` (`C_SPY`) | Left / Z=1 |
| Nome + Emblema do papel | Código + PNG (`v16_shield`/`v16_crosshair`/`v16_mask`/`v16_eye_off` `36×36`) | `(74, 174)` / `cx=572, cy=174` | Emblema `60×60` | `g_fontDisp800` 54px | Left+Right / Z=1 |
| Avatar com verniz de facção | `drawAgentAvatarV16(..., glaze)` | `(74, 242)` | `166×218` | Verniz azul `(46,155,255,52)` ou vermelho `(224,51,63,60)` | Left / Z=1 |
| Título e descrição do papel + chip facção | Código (`drawText` / `drawWrapped` / `roundedRect`) | `x=262, y=254..390`; chip `y=518` | Chip `524×34` | `#A8D8FF`/`#FFB3BA` `g_fontDisp800` 42px; `g_fontUi600` 16px | Left / Z=1 |
| Card direito (`ESPIÕES CONHECIDOS/IDENTIFICADOS`) | Código (`roundedRect`) + 0–4 mini-cards com `drawAgentAvatarV16` | `(648, 128)` | `584×444` (`r=18`); mini-cards `122–188×266` | `#0F1622`, borda `C_RES`/`C_SPY`; cabeçalho `C_RES_DEEP`/`C_SPY_DEEP` | Center / Z=1 |
| Aviso de sigilo | PNG (`v16_warning` `20×20`) + Código (`drawText`) | `y=600` (centrado) | auto | `#FBE3A1` / `g_fontUi800` 16px | Center / Z=1 |

- **Controles:** Etapa 0: `A` (controle entregue) / `-` (Pausa); Etapa 1: **Segurar `A` por 0,65s** (revela + toca som + HD Rumble 1/2/3 pulsos) / `-` (Pausa); Etapa 2: `A` (memorizei, esconder e avançar) / `-` (bloqueado enquanto carta secreta aberta).

---

### 4.5 Tela 4 — Convocação (`Phase::TeamProposal`) — *Convertida v1.6*
- **Arquivo e função:** `native/src/ui_convoke.h` → `renderConvokeV16(...)` (chamada em `drawGame()` `main.cpp:1222`).
- **Elementos visuais:**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Faixa de instrução | Código (`roundedRect` + `drawText`) | `(48, 102)` | `1184×48` (`r=11`) | `#111A28`, borda `C_BORDER` / `g_fontDisp700` 26px (`N agentes` em `C_ACCENT`) | Left / Z=1 |
| Contador `X DE Y NA BATALHA` | Código (`roundedRect`) + PNG (`v16_swords` `16×16`) | `y=110`, alinhado à direita (`x..1220`) | `auto×32` (`r=16`) | Cheio: `#0E3A22`+`C_GREEN`; Incompleto: `#162235`+`C_ACCENT` / `g_fontUi800` 14px | Right / Z=1 |
| Cronômetro de debate (opcional) | Código (`roundedRect`) + PNG (`v16_clock` `16×16`) | `y=110`, à esquerda do contador | `auto×32` (`r=16`) | `#131D2D` (≤15s: `#3D141D`+`C_SPY`) / `g_fontUi800` 14px | Right / Z=1 |
| Grade 5–10 cards horizontais | Código (`roundedRectGrad` + `focusGlow`) | `topY=168`, `gapX=14/18`, `gapY=18` | `382×232` (5–6p), `282×232` (7–8p), `225×232` (9–10p) | Normal: `#1B2B44→#101C2E`; Convocado: `#16382C→#0D221B` + borda `C_GREEN` | Center / Z=1 |
| Avatar esquerdo do card | `drawAgentAvatarV16` (PNG `portrait_*` ou `v16_agent`) | `x+2, y+2` | `136/100/76 × 228` | 100% neutro (zero cor de time) + tag `P#` (dourado no Líder) | Left / Z=1 |
| Chip `LÍDER` / `PRÓXIMO LÍDER` | Código (`roundedRect`) + PNG (`v16_crown` `13×13`) | `ix, y+12` | `auto×22` (`r=6`) | Líder: `#3B2B10`+`C_AMBER`; Próximo: `#0E2A47`+`C_RES` / `g_fontUi800` 11px | Left / Z=1 |
| Nome do jogador | Código (`drawText`) | `ix, y+36` (ou `y+54` c/ chip) | auto (truncado se exceder `iw`) | `C_TEXT` / `g_fontDisp800` `42/33/26px` | Left / Z=1 |
| Selo `NA BATALHA` / `DISPONÍVEL` | Código (`roundedRect`) + PNG (`v16_swords` `15×15`) | `ix, y+146` | `116–134×28` / `102×26` | Convocado: `#0E3A22`+`C_GREEN`; Livre: `#111A28` / `g_fontUi800` 12px | Left / Z=1 |
| Histórico `R1..R5` (5 pílulas ovais) | Código (`drawRoundPillV16`) + PNG (`v16_check`/`v16_x`/`v16_clock`) | `ix, y+196/198` | `5` pílulas dividindo `iw`, `h=22/24` | Azul (`ok`), Vermelho (`fail`), Branco (`cur`), Escuro (`off`) / `g_fontUi800` 12–13px | Center / Z=1 |
| Rodapé v1.6 | Código (`drawFooter`) | `(0, 668)` | `1280×52` | `D-Pad`, `A`, `+` (quando cheia), `X` Dossiê, `-` Pausar | Center / Z=1 |

- **Controles:** `D-Pad/Stick` (move foco na grade), `A` (convoca/remove jogador + som + pulso + vibração), `+` (confirma equipe se cheia), `X` (abre Dossiê — *nota: bloqueia o atalho `X` de pausar cronômetro!*), `-` (Pausa), Touch nos cards.
- **Estados:** Foco (`focusGlow`, elevação `-5px`), `NA BATALHA` (card esverdeado + selo espadas), Bot Líder (sem foco, escolhe automaticamente), Cronômetro ≤15s (alerta vermelho + bips).

---

### 4.6 Tela 5 — Votação da Equipe (`Phase::TeamVote`) — *Parcial v1.6*
- **Arquivo e função:** `native/src/main.cpp` → `drawGame()` (linhas 1263–1332) + `drawPlayerGrid(..., voteGridMode=1/2)` (linhas 731–963).
- **Subestados e elementos:**
  1. **Votação Secreta (padrão `g_voteStyle == 1` ou multi-controle):**
     - Banner `VOTAÇÃO SECRETA` (`drawImpactBanner`, `(160, 118)`, `960×58`, `#16233A`) com equipe e contagem `X DE Y JÁ VOTARAM`.
     - Grade horizontal compacta (`drawPlayerGrid`, `topY=192`, `h=164`, mostra apenas `VOTOU` com `v16_lock` ou `SUA VEZ` — nunca revela a escolha!).
     - 2 Cartões grandes na base (`y=552`, `460×96`, `r=14`): Esquerda `(Y) APROVAR` (`#103B24→#0A2416`, `C_GREEN`, `v16_check` `44×44`); Direita `(A) REJEITAR` (`#47121A→#2B0A10`, `C_SPY`, `v16_x` `44×44`). **Sem cursor** sobre as opções.
     - Rodapé: `(X) Dossiê · (-) Pausar`.
  2. **Votação na Sala (`g_voteStyle == 0`, 1 controle):**
     - Contagem regressiva `3 → 2 → 1 → VOTEM AGORA!` (`(220, 154)`, `840×446`, fonte `116px`) seguida pela grade editável (`(A)` alterna APROVA/REJEITA, `(+)` confirma). *(Nota: ainda não existe o modo v1.6 "ABERTO" com voto individual aparecendo na hora via Y/A.)*
  3. **Resultado da Votação (`g_game.voteBannerActive`):**
     - Banner `EQUIPE APROVADA!` (`#0C3520`/`C_GREEN`) ou `EQUIPE REJEITADA!` (`#3A0E15`/`C_SPY`), `(160, 118)`, `960×62` + grade revelando todos os votos (`voteGridMode=2`).
     - Rodapé: `(A) Ir à missão / Próximo líder · (X) Dossiê · (-) Pausar`.
- **Controles:** `Y` (Aprovar — travado à esquerda), `A` (Rejeitar — travado à direita; ou avançar no resultado), `X` (Dossiê), `-` (Pausa). Multi-controle/Duplas aceitam votos simultâneos nos controles conectados.

---

### 4.7 Tela 6 — Execução da Missão (`Phase::MissionExecution`) — *Parcial v1.6*
- **Arquivo e função:** `native/src/main.cpp` → `drawGame()` (linhas 1334–1415).
- **Elementos visuais:**

| Elemento | Origem | Posição (X, Y) | Tamanho (L × A) | Cor / Fonte | Alinhamento / Z |
| :--- | :--- | :--- | :--- | :--- | :--- |
| Faixa `EXECUÇÃO SECRETA` + contador `X DE Y CARTAS SELADAS` | Código (`roundedRect`) | `(190, 120)` | `900×44` (`r=12`) | `#141F31`, borda `C_BORDER` / `g_fontDisp700` 26px + `g_fontUi800` 14px | Left+Right / Z=1 |
| Cards verticais dos convocados (`2..5` cards) | Código + PNG `portrait_*` (`drawSpriteRect`) | `y=178` (`-6px` na vez), centrados, `gap=20` | `156×224` (`r=14`) | Selo `NA BATALHA` (`#0E3D24`), `SUA VEZ!` (`C_AMBER`), ou véu `CARTA SELADA` (`C_GREEN`); Nome `26px` | Center / Z=1 |
| Carta protagonista Esquerda `(Y) SUCESSO` | Código (`roundedRectGrad`) + PNG (`v16_check` `72×72`) + `drawGlyph("Y")` | `(150, 420)` | `468×224` (`r=16`) | `#113B66 → #091F38`, borda `C_RES` 2px / `g_fontDisp800` 42px | Left / Z=1 |
| Carta protagonista Direita `(A) SABOTAR` | Código (`roundedRectGrad`) + PNG (`v16_x` `72×72`) + `drawGlyph("A")` | `(662, 420)` | `468×224` (`r=16`) | `#52131E → #2E0A11`, borda `C_SPY` 2px / `g_fontDisp800` 42px | Left / Z=1 |
| Rodapé | Código (`drawFooter`) | `(0, 668)` | `1280×52` | `(X) Dossiê · (-) Pausar` | Center / Z=1 |

- **Controles e Regra Anti-Entrega:** `Y` envia `SUCESSO`, `A` envia `SABOTAR`, **sem cursor** e visualmente idênticos para todos. Se um jogador da **Resistência** apertar `A`, o código (`main.cpp:2645`) grava `SUCESSO` silenciosamente com exatamente o mesmo som, vibração e selo `CARTA SELADA`.

---

### 4.8 Tela 7 — Revelação da Missão (`Phase::MissionReveal`) — *Legada v0.7/v0.8*
- **Arquivo e função:** `native/src/main.cpp` → `drawGame()` (linhas 1417–1502).
- **Elementos visuais:**
  - **Embaralhamento (`0..1.9s`):** Banner `EMBARALHANDO CARTAS NA MESA...` (`(210, 126)`, `860×62`) + `N` cartas `148×226` com `drawMetalRivets`, PNG `deep_cover` (`100×100`) e `?` (`34px`) em órbita senoidal (`±160px`).
  - **Virada (`>1.9s`, uma carta a cada `1.15s` + drama `+0.60s` na última):** Banner `OPERAÇÃO N — CUMPRIDA!/SABOTADA!` (`(170, 126)`, `940×62`) + cartas `152×244` com escala X (`flip`), PNG `card_success`/`card_sabotage` (`108×108`) e label `SUCESSO`/`SABOTAGEM` (`20px`).
  - **Rodapé:** `(A) Continuar · (Y) Dossiê · (-) Pausar` *(inconsistência: mostra `Y` mas Dossiê abre no `X`)*.
- **Controles:** `A` (após todas as cartas virarem, avança fase), `X` (Dossiê), `-` (Pausa).

---

### 4.9 Tela 8 — Tiro Final (`Phase::Assassination`) — *Legada/Parcial*
- **Arquivo e função:** `native/src/main.cpp` → `drawGame()` (linhas 1504–1520) + `drawPlayerGrid(..., sniperMode=true)` (linhas 735–815).
- **Elementos visuais:**
  - Banner vermelho `TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE` (`(150, 118)`, `980×62`, `C_SPY_DEEP`/`C_SPY`).
  - Grade vertical em largura total (`5=5×1`, `6=6×1`, `7–8=4×2`, `9–10=5×2`, `w=184..284`, `h=400/196`), mira `v16_crosshair` sobre o card focado e Assassino esmaecido.
  - Som de batimento cardíaco (`Sfx::Heartbeat`) + vibração `Click` a cada `1.05s`.
  - Rodapé: `(D-Pad) Mirar alvo · (A) Atirar · (Y) Dossiê · (-) Pausar` *(inconsistência: `Y` vs `X`)*.
- **Controles:** `D-Pad/Stick` (mira), `A` (atira no alvo azul), `X` (Dossiê), `-` (Pausa).

---

### 4.10 Tela 9 — Fim de Jogo (`Phase::GameOver`) — *Legada v0.8*
- **Arquivo e função:** `native/src/main.cpp` → `drawGame()` (linhas 1522–1632).
- **Elementos visuais:**
  - Banner gigante de vitória (`(128, 118)`, `1024×72`, `C_RES_DEEP`/`C_SPY_DEEP`) com 2 sprites `resistance_shield`/`spy_mask` (`64×64`).
  - 3 Cards de Troféus (`MAIS CONVOCADO`, `MAIS DESCONFIADO`, `MAIS CONFIANTE`): `y=204`, `368×110`, `drawMetalRivets`, retrato `78×82` + `leader_crown` (`38×38`).
  - Revelação de todos os papéis: `≤6p` em 1 linha (`196×282`, `y=342`, `drawDogTag`, emblema `32×32`, `meta.shortName`); `7–10p` em 2 linhas (`h=144`, `y=334`).
  - Rodapé: `(A) Revanche · (Y) Dossiê · (B) Voltar ao menu` *(inconsistência: `Y` vs `X`)*.
- **Controles:** `A` (Revanche imediata), `B` (Volta ao Menu), `X` (Dossiê).

---

### 4.11 Tela 10 — Pausa (`g_paused`) e Esqueci meu Papel (`drawPeekOverlay`)
- **Arquivo e função:** `native/src/main.cpp` → `drawPause()` (linhas 1694–1770) e `drawPeekOverlay()` (linhas 1651–1679).
- **Pausa (v1.6 parcial — 2 colunas em `(116, 96)`, `1048×540`):**
  - Coluna esquerda (`w=472`): `JOGO PAUSADO` (`42px`) + 5 itens (`h=60`, `v16_play`, `v16_eye`, `v16_dossier`, `v16_history`, `v16_exit` `28×28`). *(Ainda faltam os toggles rápidos de Áudio/Vibração/Mediador da v1.6.)*
  - Coluna direita (`w=452`): `STATUS DA PARTIDA` (`24px`), placar (`h=108`), 4 linhas de status (`h=48`) e selo verde `"Partida salva automaticamente no SD"` (`h=54`).
  - Controles: `D-Pad`, `A` (confirma), `B`/`-` (volta ao jogo), Touch.
- **Esqueci meu Papel (`drawPeekOverlay` — legado):**
  - Estágio 1: modal `(240, 82)`, `800×520`, grade 2 colunas (`350×66`) com PNG legado `agent_0..9.png` (`44×44`).
  - Estágio 2: `drawCurtain()` legado (`680×468`). Estágio 3: `drawRoleCardSecret()` (já chama `renderRoleV16`).

---

### 4.12 Tela 11 — Dossiê da Partida (`g_historyOpen`) — *Convertida v1.6*
- **Arquivo e função:** `native/src/main.cpp` → `drawHistoryOverlay()` (linhas 1012–1105).
- **Elementos visuais:**
  - Gaveta lateral direita: `(390, 0)`, `890×720`, `#0D1522` (`alpha=250`), borda esquerda `2px` `C_ACCENT`.
  - Cabeçalho: `v16_dossier` (`30×30`) + `DOSSIÊ DA PARTIDA` (`34px`) + `(X) Fechar`.
  - 3 Chips de resumo por extenso (`y=76` e `y=120`): Placar, Rodada/Rejeições, Líder/Próximo Líder/Placar da família.
  - 5 Blocos `Rodada 1..5` (`y=170 + r*102`, `826×92`, por extenso, sem abreviações: Líder, Equipe, Resultado, Aprovadores, Rejeitadores e contagem de sabotagens).
- **Controles:** `X` ou `B` (fecha o Dossiê).

---

### 4.13 Telas Auxiliares e Modais (Todas Legadas v0.7/v0.8 em `main.cpp`)
- **`SCR_RULES` (`drawRules`, linhas 552–659):** 4 abas (`REGRAS`, `PAPÉIS`, `CONTROLES`, `CONFIGURAÇÕES`), usa `drawPanelShell` + `drawButtonCross` + sprites coloridos legados. Controles: `L/R`, `D-Pad`, `A`, `B`, Touch.
- **`SCR_NET` (`drawNet`, linhas 661–678):** Log de diagnóstico de rede (15 linhas, `18px`, colorido por `OK`/`FALHOU`). Controles: `B`.
- **`SCR_PADTEST` (`drawPadTest`, linhas 521–545):** Grade `4×2` (`270×220`) dos 8 slots de controle com `drawPadIcon` procedural e flash verde ao apertar botão. Controles: qualquer botão acende/vibra, `B` volta.
- **`g_preMatchSummary` (`drawGame`, linhas 1164–1197):** Resumo pré-partida com grade de retratos e `drawImpactBanner`. Controles: `A` (iniciar papéis), `B` (voltar ao Setup).
- **`g_nightActive` (`drawGame`, linhas 1200–1212):** Passo a passo da Narração da Noite em modal `(160, 148)`, `960×476` com `drawMetalRivets` e sprite `148×148`. Controles: `A`, `-`.
- **Modais de Atualização / Confirmação / Tutorial (`drawModalShell`, `drawDownloadModal`, `drawUpdateModal`, `drawUpdateFailedModal`, `drawPendingModal`, `drawInstalling`, `drawConfirmOverlay`, `drawTutorialOverlay`):** Todos em caixas centradas `(280, 210)`, `720×300` (ou `1000×536` no Tutorial) com botões `drawModalButton` (`h=60`, `drawButtonCross`).

---

## 5. Diagnóstico de O que Está "Chumbado" (Hardcoded)

### 5.1 Elementos Desenhados por Código que Poderiam Virar PNG (ou 9-Slice)
1. **Fundos e bordas de cards com degradê (`roundedRectGrad` + `roundedRect` + `focusGlow`):** desenhados pixel-a-pixel/linha-a-linha por frame (`ui_gfx.h:330-410`), gerando dezenas de `SDL_RenderFillRect` horizontais por card a 60 fps. Um sprite 9-slice (ou PNG pré-renderizado por tamanho de card) reduziria drasticamente draw calls e daria acabamento mais suave.
2. **Cantoneiras de foco (`drawTacticalCorners`) e rebites metálicos (`drawMetalRivets`):** desenhados com 8 retângulos / 4 círculos por card.
3. **Glifos de botões do Switch (`drawGlyph`, `drawButtonCross`, `drawShoulderIcon`, `drawDpadIcon`):** apenas o `D-Pad` usa PNG (`v16_dpad.png`); todos os demais (`A`, `B`, `X`, `Y`, `+`, `-`, `L/R`, `ZL`, `ZR`) são círculos/retângulos procedurais. Substituir por um atlas PNG nítido estilo Nintendo Switch deixaria o rodapé 100% uniforme.
4. **Anel de segurar (`drawHoldRing`):** desenhado com 36 segmentos `SDL_RenderFillRect` em torno do círculo (`ui_gfx.h:316-328`), gerando serrilhado leve nas curvas.
5. **Switches (`drawSwitchV16` e `drawSwitchToggle`):** dois estilos diferentes desenhados por código.
6. **Ícones procedurais legados (`drawWifiIcon`, `drawPadIcon`):** desenhados com arcos/retângulos crus em `ui_gfx.h:939-960`.
7. **Verso de carta (`CARTA SELADA`) na `MissionReveal`:** atualmente é um `roundedRect` + `drawMetalRivets` + `deep_cover.png` em vez de um PNG dedicado de verso de carta tática.

### 5.2 Coordenadas, Margens, Fontes e Cores Soltos no Código
- **Zero arquivo de layout externo:** não existe `layout.json`, `theme.ini` ou `ui_tokens.h` separado — todas as coordenadas `(x, y, w, h)`, paddings (`48`, `54`, `56`, `64`, `70`, `72`), raios de borda (`6..20`) e tamanhos de fonte (`11..116px`) estão chumbados diretamente dentro de cada função `draw*` / `render*`.
- **311 chamadas `hex(0x...)` inline:**
  - `main.cpp`: **108** chamadas (`56` hex distintos)
  - `ui_gfx.h`: **108** chamadas (`83` hex distintos)
  - `ui_setup.h`: **43** chamadas (`30` hex distintos)
  - `ui_role.h`: **21** chamadas (`19` hex distintos)
  - `ui_convoke.h`: **20** chamadas (`16` hex distintos)
  - `ui_home.h`: **11** chamadas (`11` hex distintos)
- **Tamanhos de grade duplicados em 3 lugares:** `ui_setup.h` (Aba 3), `ui_convoke.h`, e `drawPlayerGrid()` em `main.cpp` recalculam manualmente larguras/alturas de cards para 5–10 jogadores com constantes ligeiramente diferentes entre si.

### 5.3 Inconsistências Visuais e Bugs Encontrados Entre Telas

| # | Severidade | Onde ocorre | Descrição da Inconsistência |
| :--- | :--- | :--- | :--- |
| 1 | **Alta (Visual)** | `main.cpp:394` (`drawScoreBar`, `h=110`) × `ui_convoke.h:36` (`y=102`) | **Sobreposição real de 8px no Switch:** `drawScoreBar()` ocupa `y=0..110`, mas `renderConvokeV16()` inicia a faixa `"Escolha N agentes"` em `y=102` (pensada para `drawHudV16()` que tem `h=86`). Além disso, o jogo usa **dois HUDs diferentes** (`drawScoreBar` no Switch vs. `drawHudV16` no `render_preview.cpp`). |
| 2 | **Alta (UX / Bug)** | `main.cpp:1447, 1500, 1518, 1630, 612, 2167` | **Botão do Dossiê inconsistente:** Telas 4, 5 e 6 mostram `(X) Dossiê` (e o código abre o Dossiê no `X`), mas Telas 7 (`MissionReveal`), 8 (`Assassination`), 9 (`GameOver`) e `SCR_RULES` ainda exibem `(Y) Dossiê` no rodapé, e o touch `HIT_HISTORY` ainda dispara `HidNpadButton_Y`. |
| 3 | **Média (Bug)** | `main.cpp:2509` × `main.cpp:2560` | **Atalho morto do cronômetro:** `(X)` abre o Dossiê globalmente antes de chegar no `else if (ph == Phase::TeamProposal)`, tornando inacessível pausar/retomar o cronômetro de debate com `(X)`. |
| 4 | **Média (Bug Touch)** | `main.cpp:2156` | **Hitbox incompleta na Aba 2 do Setup:** o intervalo `hb.arg >= 600 && hb.arg <= 608` ficou faltando o `609` (`ESPIÃO CEGO`) após a inclusão de `Avatar dos jogadores` em `603`. |
| 5 | **Média (Visual)** | `ui_home.h` (`h=110`), `ui_setup.h` (`h=86`), `drawPanelShell` (`h=92`), `drawScoreBar` (`h=110`) | **4 alturas diferentes de cabeçalho** entre telas (`86px`, `92px`, `110px`), e margens laterais variando entre `48px` (telas v1.6), `54px`, `56px`, `64px` e `70px` (telas legadas). |
| 6 | **Média (Visual)** | Telas 1–4 (`ui_*.h`) × Telas 5–11 e Menus legados (`main.cpp`) | **Convivência de duas linguagens visuais:** Telas 1–4 usam o design limpo v1.6 (sem rebites, `drawAgentAvatarV16` com recorte `cover`, fontes `g_fontDisp800`/`g_fontUi*`); já `Rules`, `PadTest`, `MissionReveal`, `Assassination`, `GameOver`, `Peek` e Modais ainda usam `drawMetalRivets`, `drawImpactBanner`, `drawButtonCross`, `agent_0..9.png` e `drawSpriteRect` (que estica retratos). |
| 7 | **Baixa (Tamanho NRO)** | `native/romfs/` | **~3,70 MB de assets não carregados** (`bg_warroom.png`, `bg_red_alert.png`, `bg_tactical.png`, `home_*.png`, `body*.ttf`, `display.ttf`) continuam empacotados dentro de `the-resistance-nativo.nro`. |
| 8 | **Baixa (Tipografia)** | `ui_gfx.h:93-95` × `main.cpp` | Aliases legados (`g_fontDisplay`, `g_fontBodyBold`, `g_fontBody`) misturados com os novos pesos (`g_fontDisp700/800`, `g_fontUi600/700/800`); `SairaCondensed-SemiBold.ttf` (`g_fontDisp600`) é carregada na memória mas praticamente não utilizada. |
