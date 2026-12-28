> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Especificação Completa de UI/UX e Arquitetura C++ — **A RESISTÊNCIA**
**Plataforma:** Nintendo Switch OLED (Homebrew `.nro` via `devkitPro` / `libnx` / `SDL2` + `SDL2_image` + `SDL2_ttf`)
**Idioma:** 100% Português do Brasil (`A RESISTÊNCIA`)
**Resolução Lógica:** `1280 × 720` (16:9), `60 fps`, escalada para TV `1080p` e portátil `720p`
**Propósito deste documento:** Guia técnico definitivo para que uma IA de programação (ex.: Antigravity) implemente a interface completa de *A RESISTÊNCIA* em C++ com qualidade de console AAA, legibilidade a **3m+ da TV** e **arquitetura híbrida** (PNGs leves em `romfs:/assets/` + UI procedural em código SDL2).

---

## 1. Filosofia de Design & Regras de Ouro

1. **Legibilidade de Sala (3m+ da TV):**
   - **Safe Zone obrigatória:** margem mínima de `48px` em todos os lados (`x: 48..1232`, `y: 48..672`). Nenhum texto crítico ou botão pode encostar na borda da TV.
   - **Tipografia grande e grossa:** nomes de jogadores `>= 26px` bold; títulos de tela `36px–48px`; instruções de ação `22px–26px`; zero texto miúdo (`< 16px`).
   - **Autoexplicativo em 2 segundos:** muitos jogadores nunca seguraram um controle. Cada tela tem **1 única frase direta** dizendo quem faz o quê agora.

2. **Segredo Absoluto na TV (Regra Inegociável):**
   - As telas **`ROLE_REVEAL` (Revelação de Papel)** e **`MISSION_EXEC` (Execução de Missão)** são **100% individuais (1 jogador por vez)** quando em modo sofá/1 controle.
   - Nunca mostrar informações secretas de mais de um jogador ao mesmo tempo.
   - Sempre exibir cortina de bloqueio (*"Todos os outros desviem o olhar da TV!"*) antes e depois da revelação.
   - Na **Execução da Missão**, as cartas `(A) SUCESSO` e `(B) SABOTAR` **não podem ter cursor** indicando qual opção foi selecionada.

3. **Arquitetura Híbrida (Performance 60 fps + Nitidez):**
   - **Carregar via PNG (`romfs:/assets/`):** apenas fundos limpos sem texto, retratos dos agentes e emblemas.
   - **Desenhar via Código (`SDL2` + `SDL_ttf`):** todos os cards, bordas metálicas, sombras, cantoneiras douradas de mira, medalhões M1–M5, trilha DEFCON, banners, badges, rodapé de botões do Switch e **todo o texto**.
   - **Fallback obrigatório:** se qualquer PNG não existir em `romfs:/assets/`, o jogo deve desenhar automaticamente um placeholder estilizado (silhueta + cor do jogador) e **nunca travar**.

---

## 2. Estrutura de Arquivos (`romfs:/assets/`)

```text
romfs:/
└── assets/
    ├── bg_warroom.png           # 1280×720 — Fundo principal (Sala de Guerra / mesa tática)
    ├── bg_blue_resistance.png   # 1280×720 — Fundo azul (Vitória da Resistência / tema azul)
    ├── bg_red_alert.png         # 1280×720 — Fundo alerta vermelho (Tiro Final / DEFCON crítico)
    ├── portraits/
    │   ├── p01.png ... p10.png  # 256×320 ou 300×360 — Retratos ilustrados dos agentes
    ├── icons/
    │   ├── shield_blue.png      # Emblema da Resistência (PNG transparente)
    │   ├── mask_red.png         # Emblema dos Espiões (PNG transparente)
    │   └── crown_gold.png       # (Opcional — pode ser desenhado em código)
    └── fonts/
        ├── font_bold.ttf        # Fonte sem serifa forte (títulos, nomes, botões)
        └── font_regular.ttf     # Fonte limpa (subtítulos, descrições)
```

---

## 3. Paleta de Cores & Tokens Visuais (RGB/Hex)

| Token C++ | Hex | RGB | Uso |
|---|---|---|---|
| `COL_BG_BASE` | `#10141A` | `(16, 20, 26)` | Fundo base de fallback e cortinas |
| `COL_SURFACE_CARD` | `#1C232E` | `(28, 35, 46)` | Corpo dos cards de jogadores e painéis |
| `COL_SURFACE_ELEV` | `#252E3C` | `(37, 46, 60)` | Cards em hover/elevação e abas inativas |
| `COL_BORDER_METAL` | `#475569` | `(71, 85, 105)` | Bordas metálicas finas (2px) |
| `COL_BLUE_RESIST` | `#1D9BF0` | `(29, 155, 240)` | Time Azul / Resistência / Sucesso |
| `COL_RED_SPY` | `#DC2626` | `(220, 38, 38)` | Time Vermelho / Espiões / Sabotar / Rejeitar |
| `COL_GOLD_FOCUS` | `#EAB308` | `(234, 179, 8)` | Seleção ativa, Líder, cantoneiras de mira |
| `COL_GREEN_OK` | `#22C55E` | `(34, 197, 94)` | Botão Iniciar, Aprovar, Confirmação |
| `COL_TEXT_PRIMARY` | `#F8FAFC` | `(248, 250, 252)` | Títulos e nomes |
| `COL_TEXT_MUTED` | `#94A3B8` | `(148, 163, 184)` | Subtítulos, legendas e metadados |

### Cores individuais sugeridas para os 10 Jogadores (moldura sutil / badge)
`#3B82F6` (Azul), `#10B981` (Esmeralda), `#F59E0B` (Âmbar), `#EC4899` (Rosa), `#8B5CF6` (Violeta), `#06B6D4` (Ciano), `#F97316` (Laranja), `#84CC16` (Lima), `#EF4444` (Vermelho claro), `#14B8A6` (Turquesa).

---

## 4. Componentes Reutilizáveis (Design System em C++)

### 4.1. Cantoneiras Douradas de Mira (`DrawFocusCorners`)
Sempre que um card ou botão estiver focado pelo `D-Pad`, desenhe **4 cantoneiras em "L"** em `COL_GOLD_FOCUS` (`#EAB308`), espessura `3px–4px`, afastadas `4px` para fora do retângulo, com pulso suave de opacidade via `sin(time * 5.0f)`.

### 4.2. Card Vertical de Jogador (`DrawPlayerCard`)
- **Dimensão recomendada:**
  - Para 5–8 jogadores (2 fileiras de até 4): `210 × 215 px` (com espaçamento `24px`).
  - Para 9–10 jogadores (2 fileiras de 5): `185 × 210 px` (com espaçamento `16px`).
- **Camadas (de trás para frente):**
  1. Sombra escura deslocada `(+0, +6px)` com alpha `140`.
  2. Corpo arredondado `#1C232E` + borda metálica `2px` (ou cor do jogador).
  3. Retrato (`pXX.png`) preenchendo o topo/centro com recorte limpo (`clip`).
  4. **Placa Dog Tag** no canto superior esquerdo: `#1`..`#10` (ou `CPU`).
  5. **Badge de Líder** no topo central: coroa dourada + texto `LÍDER`.
  6. **Indicador lateral/superior direito:** último voto (`V` verde / `X` vermelho) ou alerta `SUSP.`.
  7. **Nome do jogador** em faixa escura semi-transparente na base da foto (`26px` bold).
  8. **Mini-trilha `M1 M2 M3 M4 M5`:** 5 bolinhas coloridas (azul = sucesso, vermelho = sabotada, cinza = não participou).
  9. **Faixa inferior de estado** (muda conforme a tela):
     - Convocação: `CONVOCADO` (verde/dourado, card sobe `-6px`).
     - Votação (oculta): `VOTOU` (verde escuro neutro).
     - Votação (revelada): `APROVOU` (verde) ou `REJEITOU` (vermelho).
     - Execução: `CARTA SELADA`, `SUA VEZ!` (ouro), `AGUARDANDO...`.

### 4.3. Rodapé de Botões do Console (`DrawFooterBar`)
- **Posição:** faixa inferior fixa `y = 656..720` (`64px` de altura), fundo `#0B0F14` com alpha `220` e linha superior `1px` `#334155`.
- **Itens alinhados horizontalmente com espaçamento `32px`:**
  - Ícone circular colorido/metálico (`26px` de diâmetro) contendo a letra do botão (`A`, `B`, `X`, `Y`, `+`, `-`, `L/R`) seguido da ação curta (`18px–20px` bold).
- **Semântica fixa (estilo Zelda/Switch):**
  - `A` = Confirmar / Aprovar / Sucesso
  - `B` = Voltar / Rejeitar / Sabotar
  - `Y` = Dossiê / Histórico / Renomear
  - `X` = Tutorial / Atalho secundário
  - `+` = Iniciar / Confirmar Equipe
  - `-` = Pausa
  - `L / R` = Trocar Abas

### 4.4. HUD Fixo de Partida (`DrawMatchHUD`)
- **Posição:** `y = 0..104` (logo acima da faixa de ação `y = 108..146`).
- **Esquerda (`x = 48..320`):** Escudo azul + `RESISTÊNCIA` + placar grande `X / 3`.
- **Centro (`x = 340..940`):**
  - 5 Medalhões `M1..M5` conectados por linha horizontal, exibindo a quantidade de agentes necessários (`2, 3, 4...`).
  - Selo dourado/vermelho `2 SABOT.` acima de `M4` quando `numPlayers >= 7`.
  - Logo abaixo dos medalhões: Trilha `DEFCON / REJEIÇÕES: X / 5` (5 segmentos: cinza → amarelo → laranja → vermelho piscando → alerta máximo).
- **Direita (`x = 960..1232`):** Máscara vermelha + `ESPIÕES` + placar `X / 3` + relógio `HH:MM`.
- **Faixa de Ação (`y = 108..146`):** barra central escura com borda sutil exibindo 1 instrução humana (ex.: *"ALEX, escolha 4 agentes com D-Pad + (A) e aperte (+)"*).

---

## 5. Layout Detalhado de Cada Tela

### Tela 1 — `HOME` (Menu Inicial)
- **Fundo:** `bg_warroom.png`.
- **Topo:** placar histórico discreto à esquerda (`AZUL 12 × 9 VERM.`); relógio `HH:MM` e ícone de Wi-Fi à direita.
- **Título (`y = 70..175`):** `A RESISTÊNCIA` centralizado, flanqueado por `shield_blue.png` (esquerda) e `mask_red.png` (direita).
- **Centro (`y = 220..610`):** 3 cards verticais grandes lado a lado (`REGRAS & CONFIG`, `NOVA PARTIDA`, `ATUALIZAÇÕES` — ou 4 com `CONTINUAR`). O card focado sobe `-10px` e recebe cantoneiras douradas.
- **Rodapé:** `D-Pad Escolher` | `A Abrir` | `X Tutorial 30s` | `+ Começar` | `B Sair`.

### Tela 2 — `SETUP` (Preparar Mesa — 3 Abas)
- **Barra Superior (`y = 24..88`):**
  - Esquerda/Centro: 3 abas horizontais com indicadores `L` e `R`:
    1. `1. MODO & PAPÉIS`
    2. `2. JOGADORES (X/10)`
    3. `3. SALA & CONFIG`
  - Direita: botão verde destacado `(+) INICIAR PARTIDA` (`#22C55E`).
- **Aba 1 (`MODO & PAPÉIS`) — Layout em 2 Colunas:**
  - *Coluna Esquerda (`x = 48..660`):*
    - Seletor horizontal gigante de número de jogadores: 6 botões quadrados `5`, `6`, `7`, `8`, `9`, `10`.
    - Box de resumo automático logo abaixo: `X AZUIS (RESISTÊNCIA) × Y VERMELHOS (ESPIÕES)` + `Missões: 3 – 4 – 4 – 5 – 5` + alerta `(M4 exige 2 sabotagens)` se `>= 7`.
    - Seletor de Modo: 2 cards grandes lado a lado (`MODO CLÁSSICO` vs. `MODO COMPLETO`).
  - *Coluna Direita (`x = 696..1232`):*
    - Painel vertical `PAPÉIS ESPECIAIS (MODO COMPLETO)` com 4 linhas liga/desliga: **Comandante**, **Guarda-Costas**, **Assassino**, **Infiltrado** (cada uma com emblema, descrição de 1 linha e chave `LIGADO / DESLIGADO`).
- **Aba 2 (`JOGADORES`):** Grade 5×2 com retrato, cor personalizável, número `#1..#10`, nome (editável via teclado nativo do Switch `swkbd` com `Y`) e badge `HUMANO` ou `CPU`.
- **Aba 3 (`SALA & CONFIG`):** Esquema de controles (`1 Controle` / `Multi-Controle até 8`), cronômetro de debate (`01:00`–`05:00` ou `OFF`), volume, vibração e teste de controles.
- **Rodapé:** `L/R Trocar Aba` | `A Selecionar / Alternar` | `B Voltar` | `X Redefinir` | `+ Iniciar Jogo`.

### Tela 3 — `ROLE_REVEAL` (Revelação Secreta — 1 por vez!)
- **Passo A (Cortina `DOSSIÊ CONFIDENCIAL`):** fundo escuro + carimbo militar + nome gigante do jogador da vez + aviso *"Todos os outros desviem o olhar da TV!"* + anel circular de progresso para **segurar `(A)` por `0.65s`**.
- **Passo B (Carta Individual Revelada):**
  - Banner superior: `TIME AZUL — A RESISTÊNCIA` ou `TIME VERMELHO — ESPIÃO`.
  - Centro: carta grande do papel com nome, ícone e resumo em 1 frase.
  - Painel lateral direito: **somente** se a Matriz de Visão permitir, lista os conhecidos (ex.: Espiões conhecidos pelo Comandante).
  - Rodapé: `A Esconder e Passar Controle`.

### Tela 4 — `TEAM_PROPOSAL` (Convocação da Equipe)
- **HUD Fixo + Faixa de Ação** no topo.
- **Centro:** todos os cards da mesa (5–10) em 2 fileiras centralizadas.
- **Interação:** Líder navega com `D-Pad`, alterna `CONVOCADO` com `(A)` e confirma a equipe com `(+)` quando `selectedCount == requiredAgents[mission]`.
- **Rodapé:** `D-Pad Mover` | `A Escolher / Remover` | `Y Ver Dossiê` | `+ Confirmar Equipe (X/Y)`.

### Tela 5 — `TEAM_VOTE` (Votação da Equipe)
- **Subestado A (Voto Secreto):** todos os cards visíveis; jogador da vez em destaque `SUA VEZ!`. Aperta `(A)` Aprovar ou `(B)` Rejeitar (na tela aparece apenas `VOTOU` neutro).
- **Subestado B (Revelação Aberta):** banner superior verde (`EQUIPE APROVADA! X × Y`) ou vermelho (`EQUIPE REJEITADA! X × Y`). Todos os cards acendem em verde (`APROVOU`) ou vermelho (`REJEITOU`).

### Tela 6 — `MISSION_EXEC` (Execução Secreta da Missão)
- **Topo/Centro Superior:** apenas os convocados da rodada (2–5 cards) lado a lado com status `CARTA SELADA`, `SUA VEZ!` (ouro) ou `AGUARDANDO...`.
- **Parte Inferior:** 2 cartas grandes lado a lado **sem cursor de seleção**:
  - Esquerda (Azul): `SUCESSO` — `(A)`
  - Direita (Vermelho): `SABOTAR` — `(B)` *(se jogador for Azul, ignorar sabotagem ou impedir escolha)*.

### Tela 7 — `MISSION_REVEAL` (Embaralhamento e Revelação)
- Cartas viradas para baixo (`?`) embaralham no centro e viram uma por uma (suspense extra na última).
- Carimbo final: `OPERAÇÃO CUMPRIDA` (azul) ou `OPERAÇÃO SABOTADA` (vermelho).

### Tela 8 — `ASSASSINATION` (Tiro Final do Assassino)
- **Fundo:** `bg_red_alert.png`.
- **Visual:** vinheta vermelha + mira telescópica acompanhando o card selecionado pelo Assassino.
- **Rodapé:** `D-Pad Mirar` | `A ATIRAR (Irreversível)` | `Y Ver Dossiê`.

### Tela 9 — `GAME_OVER` (Fim de Jogo)
- **Fundo:** `bg_blue_resistance.png` (se Azuis vencerem) ou `bg_red_alert.png` (se Espiões vencerem).
- **Conteúdo:** Banner gigante do vencedor + 3 troféus (`Mais Convocado`, `Mais Desconfiado`, `Mais Confiante`) + fileira inferior revelando o papel secreto de todos os jogadores.

---

## 6. Regras Oficiais & Matriz de Visibilidade

### Tabela de Jogadores e Missões
| Jogadores | Azuis | Vermelhos | Agentes (M1–M2–M3–M4–M5) | Regra Especial M4 |
|---:|---:|---:|---|---|
| 5 | 3 | 2 | `2 – 3 – 2 – 3 – 3` | 1 sabotagem derruba |
| 6 | 4 | 2 | `2 – 3 – 4 – 3 – 4` | 1 sabotagem derruba |
| 7 | 4 | 3 | `2 – 3 – 3 – 4 – 4` | **2 sabotagens** |
| 8 | 5 | 3 | `3 – 4 – 4 – 5 – 5` | **2 sabotagens** |
| 9 | 6 | 3 | `3 – 4 – 4 – 5 – 5` | **2 sabotagens** |
| 10 | 6 | 4 | `3 – 4 – 4 – 5 – 5` | **2 sabotagens** |

### Matriz de Visão Secreta (Passo B)
- **Agente da Resistência (Azul):** não vê ninguém.
- **Comandante (Azul):** vê todos os Espiões, **exceto** o Infiltrado.
- **Guarda-Costas (Azul):** vê 2 jogadores (`Comandante` + `Falso Comandante`), sem saber qual é qual.
- **Espião (Vermelho):** vê outros Espiões, **exceto** o Espião Cego.
- **Assassino (Vermelho):** vê outros Espiões (exceto Cego); tem 1 tiro final se Azuis vencerem 3 missões.
- **Falso Comandante (Vermelho):** vê outros Espiões (exceto Cego); aparece como possível Comandante para o Guarda-Costas.
- **Espião Infiltrado (Vermelho):** vê outros Espiões (exceto Cego); invisível para o Comandante.
- **Espião Cego (Vermelho):** **não** vê ninguém (e outros Espiões não o veem), mas o Comandante o vê.

---

## 7. Estruturas de Dados Sugeridas (C++)

```cpp
enum class Team { Resistance, Spy };

enum class Role {
    Agent,
    Commander,
    Bodyguard,
    Spy,
    Assassin,
    FalseCommander,
    Infiltrator,
    BlindSpy
};

enum class GameState {
    HOME,
    SETUP,
    ROOM_SUMMARY,
    ROLE_REVEAL_CURTAIN,
    ROLE_REVEAL_CARD,
    TEAM_PROPOSAL,
    TEAM_VOTE_SECRET,
    TEAM_VOTE_REVEAL,
    MISSION_EXEC,
    MISSION_REVEAL,
    ASSASSINATION,
    GAME_OVER,
    HISTORY_DOSSIER,
    PAUSE
};

struct Player {
    int id;                 // 0..9
    std::string name;
    int portraitIndex;      // 1..10 -> portraits/pXX.png
    uint32_t accentColor;
    bool isCPU = false;
    Team team = Team::Resistance;
    Role role = Role::Agent;
    bool isSelectedForMission = false;
    int lastVote = 0;       // -1 = Rejeitou, 0 = Pendente, 1 = Aprovou
    bool hasSealedMissionCard = false;
    int missionHistory[5] = {0, 0, 0, 0, 0}; // 0=não foi, 1=sucesso, -1=sabotada
};
```