## v0.19.2 — Jogo Completo em RmlUi (`JOGO_COMPLETO_PARA_ANTIGRAVITY.md`)

- **Jogo inteiro migrado para HTML/CSS nativo em RmlUi 6.1 (`part1.rml/.rcss`, `part2.rml/.rcss`, `rml_part1.h`, `rml_part2.h`, `rml_app.h`, `main.cpp`):** espelho 1:1 do arquivo aprovado `docs/ui/JOGO_COMPLETO_PARA_ANTIGRAVITY.md` sobre o palco mestre **1920×1080** com redução limpa para **1280×720** (`dp = outW / 1920.0f`), mantendo a Home `v0.19.1` intacta.
- **Parte 1 completa (9 telas + popup compartilhado):**
  - **Nova Partida (Onde jogar)** com Jogar na TV e Modo Tabuleiro marcado como **Em breve** (Parte 3).
  - **Quantos jogadores (5–10)** com divisão ao vivo Resistência × Espiões.
  - **Central de Controles** (1 controle para todos, 1 par Joy-Con separado com `SL+SR`, 3+ controles até 8) + **Testar controles** com mapa ao vivo de botões por posição e checklist de 8 itens.
  - **Regras da partida** (Clássico vs. Completo, Votação Secreta vs. Aberta, 6 switches de papéis especiais).
  - **Continuar** (resumo real da partida salva com placar, 5 bolinhas R1–R5 e confirmação para apagar), **Regras (5 passos)** com navegação `L/R`, **Ajustes (4 abas + Agentes 1 de 18 com renomear via teclado nativo `swkbd` salvo em `primos-perfis.txt`)** e **Atualizar** (integrado ao atualizador real com barra de progresso e fechamento limpo para a Home do Switch).
- **Parte 2 completa (16 telas de partida):**
  - **Quem vai jogar?** (grade 5–10 jogadores, trocar agente, alternar robô).
  - **Pré-jogo (6s)**, **Cortina privada**, **Revelação de papel** (cartão 540×580 + parceiros/infiltrados), **Hora de debater** (só inicia ao apertar `+` Start), **Rodada Intro (6,5s)** e **Intersticiais (6s)** com barra dourada de progresso.
  - **Placar de Futebol no topo (216px)** com painel central alternando automaticamente a cada **6,8s** entre instrução da vez e bolinhas `R1–R5` + trilha de rejeições.
  - **Montar Equipe (5–10 cards)** com recorte nativo `rect` nos retratos `500×500` (zero vazamento), aba vertical dourada **Histórico da Partida**, **Dossiê de 5 colunas**, **Votação** (secreta ou aberta, sequencial ou simultânea multi-controle) + **Resultado (6,5s)**.
  - **Missão Secreta** com botões gigantes **SUCESSO / SABOTAR** idênticos dos dois lados e correção silenciosa (Resistência apertando Sabotar grava Sucesso sem diferença visual, sonora ou de vibração), **Revelação** com animação 60 FPS (4,2s embaralhando + 0,8s por carta + 6s resultado), **Tiro Final do Assassino**, **Fim de Jogo** (papéis revelados com Resistência em azul e Infiltrados em vermelho) e **Pausa**.
- **Assets 2× gerados a partir dos SVGs e fotos oficiais (`tools/gen_full_game_assets.py`):** 18 retratos `500×500` (`native/romfs/ui/agents/agente_01..18.jpg` + círculos `96×96`), 57 ícones SVG rasterizados em 2×, 14 títulos metálicos/dourados, molduras arredondadas e pílulas/bolinhas sem emendas.
- **Regras preservadas:** botões genéricos por posição (sem letras e sem `ZL+ZR`), `Voltar` em todas as telas, vibração neutra igual para todos, bots completos (líder, votação, missão e tiro final), auto-save em standby com ressincronização de timers (`shiftTimers`) e atualizador com fechamento limpo.

## v0.19.1 — Home Aprovada 1:1 em RmlUi (`HOME_APROVADA.md`)

- **Espelho fiel 1:1 da Home aprovada (`docs/ui/HOME_APROVADA.md`, `native/romfs/ui/home.rml`, `home.rcss`, `common.rcss`, `rml_home.h`):** construída sobre o palco mestre Full HD **1920×1080** com redução limpa para **1280×720** (`dp = outW / 1920.0f`), fontes **Saira Condensed (600/700/800)** e **Barlow (500/600/700)** carregadas via FreeType, título metálico `A RESISTÊNCIA` + filete dourado `190×4px` + cápsula discreta `v0.19.1` (sem relógio/data no cabeçalho).
- **Layout exato de 2 faixas com dados reais de save (`save_io.h`, `ui_home.h`, `main.cpp`):**
  - Faixa principal: **Nova Partida** (`COMEÇAR AGORA`, tópicos `Comece uma partida nova`, `TV ou tabuleiro`, `5–10 agentes`) + **Continuar** (`DE ONDE PAROU`, `Partida salva`, contagem real `<N> jogadores` e `Rodada <R> de 5` lida do save). Sem partida salva, **Continuar** some e **Nova Partida** ocupa a largura inteira (`1680×520`).
  - Faixa secundária: **Regras** (`Aprenda cada papel`), **Ajustes** (`Controles, som e conexão`, abrindo direto na aba de ajustes) e **Atualizar** (`Veja se há versão nova`).
- **Seleção e acabamento idênticos ao HTML aprovado (`tools/gen_home_assets.py`):** os 15 SVGs exatos rasterizados em 2× via `rsvg-convert`, uma única borda `6px #F6D588` + brilho dourado externo + reflexo diagonal `115deg` + recuo escuro uniforme nos cards não selecionados, fundo escuro com grade sutil `66×66` e vinheta.
- **Rodapé genérico por posição (sem letras e sem cores de letra):** 3 itens fixos — `Escolher` (analógico), `Abrir` (4 bolinhas com a direita cheia e sublinhado dourado) e `Sair` (4 bolinhas com a de baixo cheia).
- **Popup aprovado `"Atualizar o jogo?"` integrado na RmlUi:** foco inicial em `"Atualizar"` (cápsula dourada `#E8B33C` com borda branca), `"Agora não"` à esquerda, funcionando por controle e toque, mantendo o atualizador limpo com fechamento para a Home do Switch.
- **Caminho rápido `SDL_RenderCopyF` na ponte RmlUi (`rml_backend.h`):** quads texturizados alinhados renderizam direto por `SDL_RenderCopyF` (mais rápido na GPU do Switch e sem artefatos de triangulação em quads largos `1680×520`/`1920×1080`).

## v0.19.0 — Prova de Conceito HTML/CSS Nativo (RmlUi 6.1 + Home Nova do Figma)

- **Motor HTML/CSS nativo integrado (`rml_backend.h`, `tools/build_rmlui.sh`):** RmlUi 6.1 compilada estaticamente para Nintendo Switch (`devkitA64`, `-fno-rtti -fno-exceptions`, `RMLUI_CUSTOM_RTTI=ON`, FreeType 2.13.3) renderizando diretamente sobre `SDL_RenderGeometry` no mesmo `SDL_Renderer` do motor — zero quebra nas demais telas, `0,073 ms/frame` de custo de CPU (`ctx->Update()`), nitidez nativa em **1280×720 (`dp=1.0`)** no portátil e **1920×1080 (`dp=1.5`)** no Dock.
- **Tela de prova — Home Nova em RML/RCSS (`native/romfs/ui/home.rml`, `common.rcss`, `home.rcss`, `rml_home.h`):** construída fielmente sobre `assets/figma/cabecalho.png`, `opcoes_home.png`, `rodape.png`, `icone_botoes.png` e `texto_icone_botoes.png`, com fonte única **Saira Condensed Bold (FreeType)**, cards verticais (`Continuar` só com partida salva, `Nova Partida`, `Modo Tabuleiro`, `Regras e Ajustes`), halo dourado `#F6D588` de seleção, rodapé colorido por posição (`A` verde `#2FBF71`, `B` vermelho `#FF2E31`, `X` azul `#2E9BFF`, `Y` dourado `#E8B33C`), adaptação automática para Joy-Con deitado (`SL+SR`), controle + toque direto nos eventos DOM da RmlUi e versão no canto superior direito.
- **Referência HTML para navegador (`docs/ui/home.html`):** espelho 1280×720 idêntico ao RML/RCSS para comparação visual direta e edição colaborativa com o Muse.
- **Ícones e painéis 4× supersampled (`tools/gen_ui_icons.py`, `native/romfs/ui/icons/`):** botões Switch por posição, emblemas da Home e painéis arredondados com degradês amostrados pixel a pixel de `opcoes_home.png`.
- **CI com cache da RmlUi (`.github/workflows/build-release.yml`):** build automático da `librmlui.a` no container `devkitpro/devkita64` com `actions/cache@v4`.

## v0.18.0 — Redesign Definitivo Nível Nintendo (Figma 100% + Centrais + Standby 3 Dias)

- **Home Nova fiel ao Figma** (`ui_home.h`): cabeçalho sólido `#060B11` + linha `#313842`, relógio do sistema e versão no topo, 5 cards verticais (`opcoes_home.png`: Continuar, Nova Partida, Controles, Agentes, Regras e Ajustes) + `ZL+ZR` Atualizar.
- **Rodapé colorido por posição em todas as telas** (`ui_footer.h`): losango ABXY vetorial nítido (`A` verde `#2FBF71`, `B` vermelho `#FF2E31`, `X` azul `#2E9BFF`, `Y` dourado `#E8B33C`, inativos `#F0F6FC`), D-Pad/ombros/`+`/`−` vetoriais, rótulos em Saira Condensed Bold (dourado `#E8B33C` na ação principal, `#F0F6FC` nas demais) e adaptação automática para Joy-Con deitado (`SL`/`SR` e posição pura).
- **Seleção Figma** (`ui_anim.h`): halo arredondado contínuo `#F6D588` respirando suave a 60fps — fim das cantoneiras soltas e da barra amarela antiga.
- **Cards limpos sem banho de cor na foto** (`ui_card.h`, `ui_prematch.h`, `ui_board.h`): placa escura `#111926 → #050910`, retratos B&W limpos sem véu colorido sobre o rosto, cor do estado apenas na borda espessa (`4px`), no filete inferior e no selo circular; nome gigante metálico `#FFFFFF → #888888`.
- **Placar estilo transmissão grande e colorido** (`ui_scoreboard.h`, `ui_scoreboard_screen.h`): lados Resistência Azul × Espiões Vermelho com animação pop ao pontuar, 5 pílulas grandes `R1–R5` com selo vermelho `2x` na Missão 4 (7–10 jogadores) e trilha numerada `1..5` de rejeições.
- **Novo fluxo de início em 5 passos** (`ui_setup_flow.h`, `ui_pad_center.h`, `ui_agents_center.h`, `ui_setup.h`): (1) TV vs. Modo Tabuleiro → (2) Quantas pessoas (5–10 com composição ao vivo) → (3) **Central de Controles** (diagramas de pegada + 8 assentos com teste ao vivo de ação traduzida; também acessível da Home e da Pausa sem perder a partida!) → (4) **Central de Agentes** (18 agentes oficiais com nome e foto fixos, grade 6×3 + spotlight vertical, sem renomear/trocar foto) → (5) Regras & Papéis → **Confira a Mesa** (com cards do Figma).
- **Modo Tabuleiro aprimorado** (`ui_board.h`): cards maiores por faixa de 5–10 jogadores, placar central físico com mini-placar Azul × Vermelho, missões maiores e selo `2x`.
- **Standby/Sleep longo (3+ dias)**: `appletHook` oficial com auto-save ao suspender, sincronização automática de todos os timers relativos ao acordar, limpeza de holds/rumble e atualização imediata do relógio.
- **Botão Voltar (`B`)** revisado passo a passo em todas as telas + correção do texto do Espião Cego em `ui_wrappers.h`.
- **Atualizador com fechamento limpo**: após instalar, avisa claramente e fecha o jogo de forma limpa (`running = false`, sem auto-relaunch), abrindo a nova versão ao tocar no ícone na Home do Switch.

## v0.17.0 — Cards Figma (horizontal, vertical e quadrado)

- Integração completa dos componentes-mestre `card_horizontal`, `card_vertical` e `card_quadrado` em `ui_card.h`, `ui_convoke.h`, `ui_grid.h`, `ui_board.h`, `ui_vote_execution.h` e `ui_gameover.h`.

## v0.16.0 — Correções críticas + PNGs limpos no romfs

- Extração dos 18 `agente_01..18.png` para `native/romfs/sprites/`, remoção de 37 assets mortos e correções de revelação/toque no Modo Tabuleiro.

## v0.15.0 — Modo tabuleiro + identidade do Figma + 18 agentes novos

- **MODO TABULEIRO** na Home: Switch deitado na mesa, sem TV e sem papel.
  Cards ao redor do placar central (trilha das 5 missões + equipes
  rejeitadas, como o tableau do jogo físico), tocar no card convoca,
  votação e carta da missão em duas metades gigantes tocáveis
  (APROVAR/REJEITAR, SUCESSO/SABOTAR) com cortina neutra entre votantes.
  Toque e os 3 modos de controle funcionam juntos. Ver docs/MODO_TABULEIRO.md.
- Identidade visual oficial dos cards do Thiago no Figma (cores, raio 33,
  Saira Condensed Bold) em docs/IDENTIDADE_VISUAL.md e tokens HEX_ID_*;
  referências dos 3 cards + identidade em assets/figma/.
- **18 agentes novos** (agente_01..18) como retratos oficiais; avatares
  antigos não são mais usados.

## v0.14.9 — Jogadores do setup no modelo do Thiago

- Aba Jogadores redesenhada fiel ao modelo feito pelo Thiago no Photoshop:
  título gigante "CONFIGURANDO PARTIDA" (dourado + branco), "N AGENTES" nos
  cantos, badges Resistência/Espiões, grade de cards com foto cinza
  preenchendo, nome gigante na base, selo P1..P10 e card selecionado com
  borda dourada brilhante.
- Rodapé: Escolher / Renomear / Alterar Foto / Robô / Voltar / Iniciar Jogo
  (botões reais do setup).

## v0.14.8 — Botões do rodapé profissionais

Ícones de botões de todas as telas trocados pelo pack flat-gamepad-icons (RobTheFiveNine, CC-BY-SA 4.0): A/B/X/Y, ZL/ZR/L/R, +/−, direcional e SL/SR em PNG 256px, nítidos em Full HD. Atribuição e licença em docs/ASSETS.md e docs/LICENSE-flat-gamepad-icons.md.

## v0.14.7 — Home redesenhada

Home fiel à referência aprovada pelo Thiago: título solto no topo, card principal com ícone grande ciano sobre grade sutil, secundários com ícone grande à esquerda, selo de versão em cápsula e rodapé Escolher/Abrir/Sair/ZL+ZR Atualizar. Comportamento igual: foco no principal, ZL+ZR atualiza, B sai, X tutorial.

## v0.14.6 — Repositório organizado

# O que mudou em cada versão — The Resistance (Switch)

## v0.14.5 — Assets organizados e baixáveis pelo GitHub

- Novo guia [`docs/ASSETS.md`](docs/ASSETS.md): onde cada asset mora
  (`native/romfs/`), catálogo completo dos 79 arquivos visuais (retratos,
  avatares, ícones, fundos e fontes) com tamanho, dimensões e onde é usado.
- Como baixar tudo pelo GitHub (Code → Download ZIP), como substituir um
  asset mantendo nome/tamanho/PNG transparente sem texto, e como pedir
  asset novo para outra IA gerar e o Muse introduzir.
- Pasta `assets/` com README curto e `catalogo.json` legível por máquina,
  sem duplicar nenhuma imagem. Estrutura do repositório explicada em
  linguagem simples. Sem mudança visual no jogo.

## v0.14.4 — Tela de revisão nova (Confira a Mesa)

- Revisão antes de começar redesenhada: badges com ícone (agentes
  azuis, espiões vermelhos), selo central com o total de jogadores,
  cards verticais com degradê e a foto preenchendo o card com foco
  no rosto (sem esticar), nome gigante em faixa dedicada e rodapé
  em cápsula (A Começar, B Voltar). Funciona de 5 a 10 jogadores.

## v0.14.3 — Home inteligente

- A ação principal manda na Home: com partida salva, CONTINUAR grande à
  esquerda com resumo (jogadores, rodada e placar); sem save, NOVA
  PARTIDA grande com a quantidade de jogadores lembrada.
- REGRAS E AJUSTES vira secundária e quieta à direita; foco já abre na
  ação principal; rodapé mínimo (Escolher, Abrir, Sair, ZL+ZR Atualizar).
- Versão e versão de conteúdo juntas no canto, discretas.

## v0.14.2 — homebrew auditado contra Sphaira e App Store

- Pesquisa no código público de Sphaira, Homebrew App Store, Awoo e
  JKSV e conferência do jogo linha a linha (`docs/HOMEBREW.md`).
- TLS verificado explícito e erro HTTP tratado como erro (padrão
  hb-appstore; o TLS não verificado do Sphaira não foi copiado).
- `appletLockExit`/`appletUnlockExit` em todos os caminhos de saída
  (padrão Sphaira): nunca fechar no meio de socket/escrita no SD.
- Teste automático no GitHub contra a trava da v0.11–v0.14.0 voltar:
  recursão no resultado, chamada nifm ou TLS desligado quebram a
  compilação antes de publicar.

## v0.14.1 — atualização e saída sem travar

- **Causa provada:** desde a v0.11.0, a função que entrega o resultado da
  verificação chamava a si mesma segurando o cadeado da thread de rede.
  O resultado nunca chegava à tela ("uma hora aparece, outra não") e sair
  do jogo pendurava esperando essa thread. Corrigido.
- Rede sem nifm e sem reiniciar o socket entre tentativas: nada no jogo
  chama o serviço de rede do sistema, então o diálogo 2160-8007
  (servidor da Nintendo bloqueado no desbloqueio) não é disparado pelo jogo.
- Saída com prazo: cancela a rede e espera no máximo ~3s; nunca pendura.
- "Procurando atualização..." tem prazo de 30s e vira erro simples com
  Tentar de novo; conexão morta aborta em 5s sem dados.


Aqui fica o histórico do jogo, da versão mais nova para a mais antiga, em linguagem simples.

> Como funciona: a cada versão nova, a seção dela aqui embaixo vira automaticamente o texto da página de download (Release) no GitHub. O texto curtinho que aparece dentro do jogo continua vindo do `changelog-nativo.txt`.
>
> As versões antigas (0.9.4 a 0.9.9) foram reconstruídas a partir do histórico de commits e dos documentos do projeto.

---

## [0.14.0]

### ✨ Novidades
- **Edição pontual em 1 minuto, sem recompilar:** textos, cores principais, tempos e tamanhos agora moram em `conteudo/conteudo.json`. Editar esse arquivo e apertar ZL+ZR na tela inicial já aplica — o robô que compila o jogo nem acorda. Dá para fazer centenas de ajustes pequenos assim.
- **Seguro por desenho:** conteúdo inválido é rejeitado inteiro e o jogo segue com o anterior (cópia de segurança no cartão); conteúdo novo só entra na tela inicial, nunca no meio da partida; regras, controles e segredos nunca mudam pelo conteúdo.
- Visual **idêntico** ao da v0.13.0 ao instalar — esta versão só ensina o jogo a ler o conteúdo externo. Guia em `docs/CONTEUDO.md`.

---

## [0.13.0]

### ✨ Novidades
- **Estado por cor no card, sem carimbo:** quem foi convocado fica **verde em degradê** no card inteiro (com espadas no canto), quem está na vez pulsa âmbar, quem já votou acende branco com ✓ e quem aprovou/rejeitou pinta o card de verde/vermelho. Dá para entender a 3 metros da TV, mesmo sem ler.
- **Respiro animado entre os momentos:** antes de montar a equipe, votar, jogar a carta da missão, revelar e do tiro final, entra um ícone gigante com uma palavra só (EQUIPE, VOTAÇÃO, MISSÃO, REVELAÇÃO, TIRO FINAL) para provocar a sala. Qualquer botão pula.
- **Transições fluidas** entre telas e fases, com a cor do momento.

### 🎨 Visual
- **Menos escrita na tela do tabuleiro:** saíram as frases embaixo do placar, os selos NA BATALHA/VOTOU/AGUARDANDO e os textos repetidos dos botões grandes. Placar limpo: brasão, número gigante, pílulas das rodadas maiores e só as bolinhas de rejeição.
- **Card do jogador completo e arredondado por dentro:** foto com cantos arredondados, nome protagonista na frente, histórico R1–R5 mantido, variações vertical/horizontal/compacto com o mesmo sistema de estados.
- **Rodapé desenhado em vetor:** D-Pad e botões nítidos em 720p e Full HD, sem pixel, incluindo SL/SR do Joy-Con deitado.

### 📚 Documentação
- Novo `docs/DESIGN.md`: princípios de TV a 3 metros, fontes, cores, card e estados, catálogo completo dos botões do rodapé, animações e checklist de atualização de todos os documentos a cada versão.
- Documentos antigos marcados como histórico; números de imagens conferidos em `docs/RESOLUCAO.md`.

---

## [0.12.0]

### ✨ Novidades
- **Full HD de verdade na TV:** o jogo desenha direto em 1920×1080 na dock (e 1280×720 no portátil) — nada é desenhado em 720p e esticado. Fontes, bordas, selos, degradês e o rodapé nascem já no tamanho da TV, bem mais nítidos.
- **Trocar de dock no meio da partida** continua seguro: o jogo percebe, ajusta a resolução e a partida segue sem perder nada.

### 🎨 Visual
- Degradê atrás do nome sem degraus, círculos e cantos mais suaves e fundo gerado na resolução da tela.
- Preview das telas agora também em 1920×1080 para conferir a nitidez antes de jogar.

---

## [0.11.0]

### ✨ Novidades
- **Botões pela posição, estilo Nintendo:** o rodapé mostra a cruz dos botões com o botão certo pintado na posição, maior e mais fácil de entender para quem não sabe a letra de cor.
- **Votação com cards verticais:** foco total na ação de aprovar ou rejeitar, nome gigante e selo de quem já votou sem entregar a escolha.
- **Três jeitos de jogar documentados e ajustados:** um controle passando, um par de Joy-Con deitado para duas pessoas (SL+SR) e até 8 controles. No Joy-Con deitado vale a posição do botão, não a letra impressa.
- **Sair a qualquer hora:** botão Sair sinalizado na tela inicial com confirmação, e pausa com caminho de saída sempre visível.

### 🎨 Visual
- Brasões do placar mais suaves e elegantes; placar rodada a rodada mais claro (tamanho da equipe, sabotagens e aviso de última chance).
- Nome do jogador ainda mais protagonista em todas as telas.

### 🛡️ Correções e segurança
- Atualização só pelo GitHub com verificação (canal local inseguro removido); partida salva com validação completa e cópia de segurança; 9–10 jogadores não travam mais; desconectar controle não revela voto secreto; vibração neutra que não entrega o time.

---

## [0.10.0]

### ✨ Novidades
- **Diagnóstico anônimo local:** se algo der errado, o jogo grava um arquivo de texto no cartão SD (`sdmc:/switch/the-resistance-diagnostico.txt`) só com informações técnicas anônimas — sem nomes de jogadores e sem segredos da partida. Nada é enviado para a internet; o arquivo só sai do Switch se você copiar e enviar para análise.

### ⚡ Desempenho
- Jogo mais leve e rápido: menos trabalho repetido a cada quadro, para rodar liso no portátil e na TV mesmo com a mesa cheia (10 jogadores).

### 🗂️ Organização
- **GitHub organizado:** página inicial do projeto refeita (o que é o jogo, fotos das telas, como jogar passo a passo, regras, papéis, controles, instalação e atualização).
- **Changelog nas Releases:** a página de download de cada versão agora mostra as novidades bonitinhas, tiradas automaticamente deste arquivo.
- **Componentes agrupados:** peças repetidas da interface agrupadas em componentes únicos — mudar uma vez muda no jogo inteiro, sem risco de uma tela ficar diferente das outras.

---

## [0.9.9]

### ✨ Novidades
- **Atualização simples de verdade:** apertou ZL+ZR, aparece uma barrinha de progresso e pronto. Sem log, sem texto técnico na tela. O jogo baixa, instala sozinho e reabre já na versão nova.
- **Salto direto de versão:** de qualquer versão antiga, o jogo baixa direto a mais nova — sem precisar atualizar uma por uma.

### 🐛 Correções
- **Fim do aviso de "atualizar" para a mesma versão:** o jogo não oferece mais atualizar para a versão que já está instalada. Se já for a mais nova, ele avisa: "Você já está na versão mais nova".

---

## [0.9.8]

### 🗂️ Organização
- **Desfragmentação geral do código, sem mudar o jogo:** cada tela ganhou seu próprio arquivo, e tudo que se repete (banner, placar, card do jogador, rodapé, animações e todas as cores) virou um componente único — igual à seleção inteligente: mudar uma cor ou um componente uma vez muda no jogo inteiro.
- Visual e regras exatamente iguais aos da v0.9.7. Esta versão foi só arrumação por dentro, para as próximas melhorias serem mais rápidas e seguras.

### 🐛 Correções
- Correção de ordem de declaração no código que impedia a compilação (`makeRoleViewData` e `gridCols` movidos para os arquivos certos).

---

## [0.9.7]

### 🗂️ Organização
- **Tela inicial modularizada:** a Home virou um arquivo próprio (`ui_home.h`), como piloto da desfragmentação que se completou na v0.9.8 — sem nenhuma mudança visual ou de regra.
- Novo documento **`MAPA_DOS_ARQUIVOS.md`**: mostra onde fica cada tela e cada componente, para editar uma parte por vez.
- **Compilação e publicação automáticas no GitHub:** a cada envio de código, o GitHub roda os testes das regras, compila o jogo, publica a página de download e atualiza o arquivo que o jogo consulta para se atualizar sozinho.

### 🐛 Correções
- Correção de um nome no código (`None`) que colidia com uma definição do sistema gráfico e quebrava a compilação; virou `NoCommand`.

---

## [0.9.6]

### 🐛 Correções
- **Todas as correções do documento unificado de revisão** (`CORRECOES_E_SUGESTOES.md`), com os conflitos decididos pelo Thiago: pílulas R1–R5 mantidas, sem card "Atualizar" na Home (atualizar é só pelo ZL+ZR), foto do jogador colorida, botões do Setup mantidos e margem/Dock como estavam.
- Texto do papel secreto corrigido para dizer exatamente o que o botão faz ("Depois de ler, aperte (A) para esconder").
- Plural de sabotagem corrigido ("1 sabotagem" / "2 sabotagens"), rodapé com um termo só ("Trocar aba"), "Como jogar e papéis" e a cortina chamando pelo nome: "É A SUA VEZ".

### 🗂️ Organização
- Script novo para extrair os arquivos visuais (fontes, ícones, fundos) de dentro do `.nro`, para o GitHub conseguir compilar o jogo completo sozinho.
- Versão do jogo passou a morar em um lugar só (`version.h`): jogo, atualizador e telas de exemplo leem todos do mesmo lugar, sem risco de um ficar para trás.

---

## [0.9.5]

### 🗂️ Organização
- **Repositório único público:** código, documentos, fotos das telas, páginas de download e o arquivo de atualização passaram a morar todos no mesmo lugar (`tennuca-star/the-resistance-switch`). Acabou o repositório separado só para downloads.
- **Atualizador sincronizado** com o repositório único: o jogo instalado procura a versão nova direto aqui e atualiza pelo Wi-Fi, no mesmo arquivo do atalho, sem cópia manual e sem arquivo extra.

---

## [0.9.4]

### ✨ Novidades
- **Visual novo pensado para a TV a 3 metros de distância:** letras maiores, nome do jogador em evidência em todos os cards, foto preenchendo o card e foco branco-ciano com cantoneiras (adeus, barra amarela).
- **Dossiê completo em 5 colunas** (uma para cada missão, R1–R5), tudo por extenso, sem abreviações — aperte (X) durante a partida para ver o histórico inteiro.
- Fontes novas e nítidas (Saira Condensed + Barlow) e 28 ícones desenhados em vetor, sem nada pixelado.
- Botões travados em todas as telas: **(Y) aprovar/sucesso à esquerda, (A) rejeitar/sabotar à direita**, (X) dossiê, (−) pausa, (+) confirmar e ZL+ZR para atualizar.
- Execução secreta sem cursor e sem entregar ninguém: para todo mundo a tela é igual, e quem é da Resistência apertando (A) grava Sucesso em silêncio.
- Fim de jogo com troféus da partida (Mais Convocado, Mais Desconfiado, Mais Confiante) e revelação de todos os papéis.

### 🗂️ Organização
- Galeria com as **23 telas reais do jogo** (`preview_real/`) e guia visual completo, para conferir qualquer mudança de visual comparando com o jogo de verdade.

<!-- nova tentativa do CI v0.14.7 -->
