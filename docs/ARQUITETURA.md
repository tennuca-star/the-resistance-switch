# Mapa do Projeto — Como o Jogo Funciona

Este documento explica a arquitetura do **The Resistance (Switch OLED)** para quem for continuar o projeto — você mesmo, outra pessoa ou um assistente de IA.

## 1. Ideia central: um código só, duas plataformas

O mesmo JavaScript roda **no navegador** (preview offline) e **no Nintendo Switch** (via [nx.js](https://nxjs.n8.io), que roda JavaScript nativamente no Switch e empacota em `.nro`).

```mermaid
flowchart LR
  SRC["src/ (ES modules)"] --> WEB["scripts/build-offline-html.mjs"]
  SRC --> SW["scripts/build-switch.mjs"]
  WEB --> HTML["dist/the-resistance-offline.html"]
  SW --> MAIN["romfs/main.js"]
  MAIN --> NRO["npx nxjs-nro --fat"]
  ICON["icon.jpg + romfs/sprites/*.png"] --> NRO
  NRO --> FILE["the-resistance-switch.nro"]
```

- Os dois scripts de build **juntam os arquivos de `src/` em um arquivo só**, removendo `import`/`export`, na ordem definida em `MODULE_ORDER`.
- **Regra importante:** se criar um arquivo novo em `src/`, adicione-o em `MODULE_ORDER` nos **dois** scripts (antes de quem o importa), e não repita nomes de funções/constantes de nível superior entre arquivos.

## 2. Camadas

```mermaid
flowchart TD
  P["src/platform/ (browser-entry / switch-entry)"] --> A["src/app.js (ResistanceApp)"]
  A --> I["src/input/input-manager.js"]
  A --> E["src/core/game-engine.js"]
  A --> B["src/core/bot-ai.js"]
  A --> R["src/render/screens/*"]
  A --> S["src/audio/sound-fx.js"]
  A --> U["src/platform/updater.js"]
  E --> RU["src/core/rules.js"]
  R --> UI["src/render/ui-components.js + theme.js + sprites.js + animator.js"]
```

| Arquivo | Responsabilidade |
|---|---|
| `src/core/rules.js` | Regras oficiais puras: tabela de missões 5–10 jogadores (`MISSION_TABLE`), papéis (`ROLES`, `ROLE_META`), elenco da família (`FAMILY_ROSTER`), quem enxerga quem (`computeRoleKnowledge`), roteiro "olhos fechados" (`buildNightNarrationSteps`). **Sem desenho, sem controle.** |
| `src/core/game-engine.js` | Máquina de estados da partida (`STATES`), votos, missões, assassinato, salvar/retomar partida (`exportMatchSnapshot` / `resumeMatchSnapshot`), preferências. |
| `src/core/bot-ai.js` | Decisões dos Bots (CPU): montar equipe, votar, sabotar, assassinar. |
| `src/input/input-manager.js` | Converte teclado/controles em ações (`ACTIONS`). Navegação **discreta por foco** (sem cursor), deadzone 0.45, repetição 300/120 ms, "segurar (A)", e presses separados por controle (até 8). |
| `src/audio/sound-fx.js` | Sons sintetizados em PCM (`AudioBufferSourceNode`), volume e vibração. |
| `src/render/theme.js` | **Cores, fontes, tamanho de tela e Safe Zone.** Primeiro lugar para mexer em visual/tema. |
| `src/render/ui-components.js` | Peças reutilizáveis: card de jogador, cabeçalho (HUD), barra de botões do rodapé, anel de "segurar", teclado virtual, grade de cards. |
| `src/render/sprites.js` | Carrega os PNGs (com desenho vetorial de reserva se faltar arquivo). |
| `src/render/animator.js` | Animações a 60 FPS: pulsos, partículas de vitória, tremor de tela. |
| `src/render/screens/*.js` | Uma função `render...Screen` por tela. Elas **só desenham** e registram áreas de toque (`hitBoxes`). |
| `src/app.js` | Controlador: a cada frame lê a entrada, chama o motor, decide a tela, cuida de pausa/auto-save, overlays, teclado virtual e atualizador. |
| `src/platform/browser-entry.js` | Liga o jogo ao `<canvas>` do navegador + `localStorage`. |
| `src/platform/switch-entry.js` | Liga o jogo à tela do Switch, escala para 1080p na TV, salva em `sdmc:/switch/the-resistance/save.json` (pasta única do jogo: log, save, backup e cache; só o `.nro` fica solto em `sdmc:/switch/`), grava o `.nro` novo no SD. |
| `src/platform/updater.js` | `APP_VERSION`, checagem de versão no PC (`/manifest.json`) e instalação segura (valida cabeçalho `NRO0`). |

## 3. Fluxo de uma partida (estados)

```mermaid
stateDiagram-v2
  [*] --> TITLE
  TITLE --> SETUP
  SETUP --> ROLE_REVEAL
  ROLE_REVEAL --> TEAM_PROPOSAL
  TEAM_PROPOSAL --> TEAM_VOTE
  TEAM_VOTE --> TEAM_PROPOSAL: rejeitada
  TEAM_VOTE --> MISSION_EXECUTION: aprovada
  TEAM_VOTE --> GAME_OVER: 5 rejeições
  MISSION_EXECUTION --> MISSION_REVEAL
  MISSION_REVEAL --> TEAM_PROPOSAL: próxima missão
  MISSION_REVEAL --> ASSASSINATION: 3 sucessos (Modo 2)
  MISSION_REVEAL --> GAME_OVER
  ASSASSINATION --> GAME_OVER
  GAME_OVER --> SETUP
```

- **Auto-save:** toda troca de estado no meio da partida e toda vez que aperta `(-)` salva um snapshot. Ao chegar em `GAME_OVER` ou começar partida nova, o save é apagado.
- **Segredos:** revelação de papel e escolha de carta de missão exigem **segurar (A)** e sempre voltam "fechados" ao retomar um save.

## 4. Controles (mapa de botões)

| Switch | Teclado (preview) | Ação |
|---|---|---|
| D-Pad / Analógico | Setas / WASD | Mover foco |
| `A` | Enter / Espaço | Confirmar / segurar para revelar |
| `B` | Esc / Backspace | Voltar / Rejeitar (multi-controle) |
| `X` | X | Pausar timer / Humano↔Bot no setup |
| `Y` | Y / H / Tab | Histórico / Renomear primo |
| `L` `R` / `SL` `SR` | Q / E | Trocar abas / páginas |
| `+` | Shift / F | Botão seguro: avançar fase |
| `-` / clique no analógico | M / P | Pausa + Auto-Save / Regras / Config / Atualizações |

O rodapé de toda tela mostra sempre os botões disponíveis (`drawControlBar`).

## 5. Receitas comuns

### Adicionar ou renomear primos fixos
Edite `FAMILY_ROSTER` em `src/core/rules.js`. Rode `npm test` (há teste que confere a lista — atualize-o junto).

### Criar um tema (ex.: Natal)
1. As cores ficam em `THEME.COLORS` (`src/render/theme.js`); o fundo animado em `drawBackground` (`src/render/ui-components.js`).
2. Sugestão: criar um objeto de paleta alternativa e uma opção `theme` em `state.config` (persistida em `exportPreferences`/`loadSavedPreferences` no `game-engine.js`), com um item no menu de Pausa.
3. Novos desenhos (PNG 256×256) são gerados por `scripts/generate-sprites.py` em `assets/sprites/` e `romfs/sprites/`; registre a chave em `SPRITE_KEYS` (`src/render/sprites.js`) com um desenho vetorial de reserva.

### Lançar a nova versão no Switch
```bash
npm run version:bump -- minor "Tema de Natal"
npm test
npm run release:switch
npm run update-server
```
No Switch: **ATUALIZAÇÕES → digitar IP do PC → Verificar → Baixar e Instalar** → fechar e reabrir o jogo.

## 6. Regras técnicas que NÃO podem ser quebradas

1. **Nada de HTML/CSS dentro do jogo.** Tudo é desenhado em um único Canvas 2D de 1280×720.
2. **Nada de emoji colorido** em `src/render/` — a fonte do Switch mostra quadradinhos `□`. (Há teste automático para isso.)
3. **Respeitar a Safe Zone** (x 64–1216, y 36–684) para não cortar na TV.
4. **Sem cursor de mouse/analógico.** Só foco discreto (setas/botões). Cursor só se um dia usar giroscópio (motion).
5. **O jogo tem que funcionar com 1 único controle.** Multi-controle é bônus.
6. **Áudio só com `AudioBufferSourceNode` + `GainNode`** (nx.js não garante `OscillatorNode`).
7. **Versão em 3 lugares** (`package.json` version, `nacp.version`, `APP_VERSION`) — use sempre `npm run version:bump`. Há teste que confere.
8. Toda mudança: `npm test` precisa passar antes de gerar `.nro`.
