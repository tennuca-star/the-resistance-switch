> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Documento de Design — The Resistance (Nintendo Switch OLED & Preview Web)

**Data:** 2026-12-26  
**Status:** Pronto para aprovação do usuário (revisão técnica concluída)  
**Referência inicial do usuário:** [THE_RESISTANCE_SWITCH_MASTER.md](file:///home/antigravity/THE_RESISTANCE_SWITCH_MASTER.md)

---

## 1. Intenção, Contexto e Prazo ("O Porquê")

O usuário jogou o jogo de tabuleiro **The Resistance** com 8 a 10 primos e percebeu que ficar passando cartas físicas pela mesa o tempo todo quebra o ritmo e a fluidez da partida. Como já leva um **Nintendo Switch OLED desbloqueado** para jogar em grupo na sala, quer transformar **The Resistance** em um jogo digital próprio — bonito, colorido, intuitivo e fluido a **60 fps** — para jogar com a família e amigos usando **apenas 1 controle** (na TV ou no modo portátil).

- **Prazo alvo:** Menos de 1 semana — pronto e rodando no Nintendo Switch OLED **antes do Ano Novo** (até 31/12/2026).
- **Fluxo desejado:** Visualizar e testar **100% do jogo ao vivo no navegador** (offline, em tamanho de Switch portátil `1280×720`) enquanto ele é construído, e empacotar esse mesmo código direto em **`.nro` e `.nsp`** para instalar e jogar no Switch OLED sem precisar refazer o jogo em outra linguagem.
- **Visão de longo prazo (fora do escopo desta entrega):** Reaproveitar o mesmo stack e aprendizados para construir outros joguinhos leves (futura coletânea multi-jogos no Switch) e, posteriormente, explorar outros apps homebrew.

---

## 2. Objetivos, Não-Objetivos e Anti-Objetivos

### Objetivos (Obrigatórios na V1)
1. **Partida completa do início ao fim** para **5 a 10 jogadores**, com cadastro prévio de nomes (persistidos entre partidas) e suporte a completar assentos com **CPU/Bots** (permitindo jogar com 1 a 4 humanos + Bots, ou testar sozinho).
2. **Dois modos oficiais de jogo:**
   - **Modo 1 — Clássico:** Resistência vs Espiões sem papéis especiais.
   - **Modo 2 — Completo (Módulo Assassino / Agendas Ocultas):** Comandante, Assassino, Guarda-Costas ("Salva-vidas"), Falso Comandante ("Comandante Intruso"), além dos opcionais Espião Infiltrado e Espião Cego.
3. **Coreografia segura para 8–10 pessoas na sala com 1 controle:** Telas públicas claras + telas privadas com cortina anti-vazamento, suporte opcional a 1 pessoa atuando como **mediador/narrador**, cronômetro de discussão opcional e guia rápido de regras embutido.
4. **Controles 100% discretos por foco (sem cursor de mouse e sem motion/gyro):** Navegação por D-Pad, analógico em passos discretos e botões nativos do Switch (`A`, `B`, `X`, `Y`, `L`/`R` ou `SL`/`SR`, `+`, `-`).
5. **Direção de Arte "Espionagem Tática OLED" a 60 fps:** Visual 2D moderno, nítido, colorido e legível tanto na tela OLED portátil de 7" (`1280×720`) quanto na TV a 3 metros de distância, com sprites/emblemas exportados de forma organizada e áudio leve.
6. **Paridade real Navegador ↔ Switch (`nx.js`):** O mesmo código Canvas 2D + JS roda 100% offline no navegador (com moldura opcional de Switch portátil e modo tela cheia) e empacota diretamente em **`.nro`** e **`.nsp`** via `nx.js`.

### Não-Objetivos (Fora da V1)
- Multiplayer online, rede local multi-console ou servidores remotos.
- Controle por ponteiro/mouse via analógico ou sensores de movimento (*motion/gyro*).
- Expansões secundárias do tabuleiro físico (*The Plot Thickens / Cartas de Trama*, *Inquisidor*, *Desertor*, *Reversor*, *Caçador*).
- Publicação na Nintendo eShop (100% homebrew local `.nro` / `.nsp`).
- Pacote de "50 jogos em 1", conversores de `.apk` ou player de vídeo (projetos futuros independentes).

### Anti-Objetivos (Falhas inaceitáveis mesmo se o código compilar)
- **Vazamento de segredo:** Qualquer fluxo onde clicar sem querer ao passar o controle revele o papel, ou onde o barulho dos botões no controle entregue quem é Espião na hora da Missão.
- **Retrabalho para o Switch:** Usar HTML/CSS para desenhar a interface do jogo de forma incompatível com `nx.js`.
- **Confusão na sala:** Telas com texto pequeno, pouco contraste ou sem indicar claramente de quem é a vez e qual botão apertar.
- **Quedas de desempenho:** Animações pesadas que caiam abaixo de 60 fps ou estourem memória no Switch OLED.

---

## 3. Restrições Técnicas e de Hardware

- **Hardware Alvo:** Nintendo Switch OLED (HEG-001) — Tegra X1 (4× Cortex-A57, GPU Maxwell), 4 GB LPDDR4 (~3.2 GB disponíveis em modo Application/NSP ou Title Override; restrição rígida em modo Applet — manter consumo abaixo de **150 MB de RAM**).
- **Resolução Lógica Fixa:** **`1280×720` (16:9)** a **60 fps** com **Safe Zone de 5%** (área segura `x: 64..1216`, `y: 36..684`) para TVs com overscan.
  - **Portátil (7" OLED):** `1280×720` nativo 1:1.
  - **Dock (TV 1080p):** O mesmo layout `1280×720` escalado limpo (ou renderizado em resolução superior preservando escala lógica `1280×720`), detectando `screen.mode` (`handheld` / `docked`) e o evento `screenmodechange` no `nx.js` para habilitar aprimoramentos visuais leves no Dock (ex.: brilho de fundo sutil e partículas ambientais) sem alterar posições nem legibilidade.
- **Restrições de Runtime (`nx.js` v1 ↔ Browser Offline):**
  - **Zero DOM/CSS dentro do jogo:** 100% da interface, texto, cartas, overlays e animações são desenhados em **Canvas 2D** (`ctx = canvas.getContext('2d')` no navegador; `screen.getContext('2d')` no `nx.js`, acelerado por Skia).
  - **100% offline no navegador (`file://` e servidor local):** Como navegadores bloqueiam `fetch()` para arquivos locais via `file://`, dados de regras e assets possuem um carregador adaptativo (`PlatformAdapter`): funciona abrindo `index.html` direto (com fallback embutido / assets embutidos ou carregados via `Image`) e também via `romfs:/` no `nx.js`.
  - **Áudio:** Web Audio API (`AudioContext`), suportado nativamente tanto por navegadores modernos quanto pelo `nx.js` v1.

---

## 4. Abordagens Avaliadas e Escolha

| Abordagem | Descrição | Prós | Contras | Decisão |
| :--- | :--- | :--- | :--- | :--- |
| **1. HTML5 `<canvas>` 2D + JS compatível com `nx.js`** | Jogo 100% em Canvas 2D + JS puro + Web Audio + Gamepad API. No PC roda dentro de `index.html` com moldura portátil; no Switch empacota direto via `nx.js` em `.nro` e `.nsp`. | Constrói **uma única vez**; visualiza 100% ao vivo no navegador; gera `.nro` **e** `.nsp` só com Node.js (sem instalar `devkitPro`); GPU Skia a 60 fps; modo `slim` facilita vários jogos futuros. | Layout de UI desenhado em Canvas exige um pequeno módulo de componentes 2D em JS em vez de CSS pronto. | **ESCOLHIDA** |
| **2. HTML/CSS/DOM + Port para C++ / SDL2 (`devkitPro` + `libnx`)** | Protótipo web em HTML/CSS seguido de reescrita completa em C++ + SDL2. | CSS agiliza protótipo inicial; `.nro` final em C++ é muito pequeno (~5–15 MB). | Constrói o jogo **duas vezes**; exige toolchain `devkitPro` e empacotamento `.nsp` separado; arrisca não cumprir o prazo de < 1 semana. | Descartada |
| **3. LÖVE Potion (Lua)** | Engine 2D em Lua com runtime para Switch (`.nro`). | Leve e maduro para jogos 2D simples no Switch. | Não roda nativamente em HTML no navegador para visualização em tempo real; exige manter Lua. | Descartada |

---

## 5. Regras Completas do Jogo (Oficiais — The Resistance)

### 5.1. Tabela Oficial de Distribuição e Missões (5 a 10 Jogadores)

| Jogadores | Resistência (Azul) | Espiões (Vermelho) | Missão 1 | Missão 2 | Missão 3 | Missão 4 | Missão 5 |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **5** | 3 | 2 | 2 | 3 | 2 | 3 | 3 |
| **6** | 4 | 2 | 2 | 3 | 4 | 3 | 4 |
| **7** | 4 | 3 | 2 | 3 | 3 | **4\*** | 4 |
| **8** | 5 | 3 | 3 | 4 | 4 | **5\*** | 5 |
| **9** | 6 | 3 | 3 | 4 | 4 | **5\*** | 5 |
| **10** | 6 | 4 | 3 | 4 | 4 | **5\*** | 5 |

- **`*` Regra da 4ª Missão (7 a 10 jogadores):** Exige **pelo menos 2 cartas de Sabotagem** para falhar (0 ou 1 Sabotagem = Sucesso da Resistência). Em todas as outras missões (e em todas as missões de 5 e 6 jogadores), **1 Sabotagem** já faz a missão falhar.
- **Mesas com menos de 5 humanos:** Como o mínimo oficial balanceado é 5 jogadores, se houver 1 a 4 humanos na sala, o sistema permite preencher os assentos restantes com **CPU/Bots** até fechar de 5 a 10 jogadores.

### 5.2. Condições de Vitória
- **Resistência vence** se completar **3 Missões com Sucesso** *(no Modo 2, precisa ainda sobreviver à Fase de Assassinato)*.
- **Espiões vencem** se:
  1. Fizerem **3 Missões falharem**; OU
  2. Forçarem **5 rejeições consecutivas de equipe** na mesma rodada de missão; OU
  3. *(Somente Modo 2)* Após a Resistência completar 3 Missões, o **Assassino acertar quem é o Comandante**.

### 5.3. Modos de Jogo e Papéis Especiais

#### Modo 1 — Clássico (Simples)
- Todos os jogadores são apenas **Agente da Resistência** ou **Espião**.
- Na revelação inicial:
  - **Resistência:** não sabe a identidade de ninguém.
  - **Espiões:** veem todos os outros Espiões.

#### Modo 2 — Completo (Módulo Assassino / Agendas Ocultas)
- **Papéis Obrigatórios do Modo 2:**
  - **Comandante** *(Resistência)*: vê quem são todos os Espiões na revelação inicial *(exceto o Espião Infiltrado, se ativo)*.
  - **Assassino** *(Espião)*: vê os outros Espiões *(exceto Espião Cego)*. Se a Resistência completar 3 missões com sucesso, os Espiões se revelam e o Assassino escolhe **1 jogador da Resistência** como alvo; se acertar o Comandante, os Espiões viram o jogo e vencem.
- **Papéis Opcionais (ativáveis individualmente no Setup do Modo 2):**
  - **Guarda-Costas / "Salva-vidas"** *(Resistência — ativo por padrão no Modo 2)*: na revelação inicial, vê **2 nomes** misturados (o **Comandante** e o **Falso Comandante**) sem saber qual é o verdadeiro. *(Se o Falso Comandante estiver desligado, vê apenas o Comandante).*
  - **Falso Comandante / "Comandante Intruso"** *(Espião — ativo por padrão no Modo 2)*: vê os outros Espiões *(exceto Cego)* e aparece como possível Comandante para o Guarda-Costas.
  - **Espião Infiltrado** *(Deep Cover — Espião, desligado por padrão)*: vê os outros Espiões *(exceto Cego)*, mas **fica invisível para o Comandante**.
  - **Espião Cego** *(Blind Spy — Espião, desligado por padrão)*: **não vê** os outros Espiões e **não aparece** para os outros Espiões — porém **aparece normalmente para o Comandante**.
- **Validações automáticas de regra no Setup (Modo 2):**
  - Nunca permitir mais papéis especiais de uma facção do que o total de vagas daquela facção na tabela (ex.: em 5 ou 6 jogadores há apenas 2 Espiões — como o Assassino ocupa 1 vaga, só pode ativar **1** papel especial extra de Espião entre Falso Comandante, Infiltrado e Cego).
  - Regra oficial de equilíbrio em 5 jogadores: se **Guarda-Costas** estiver ativo, exige pelo menos **Falso Comandante** ou **Espião Infiltrado** ativo (o Setup sinaliza e ajusta automaticamente ao alternar).

---

## 6. Coreografia na Sala (8–10 Pessoas + 1 Controle + Suporte a Mediador)

### 6.1. Máquina de Estados das Telas
```text
TITLE ──► SETUP ──► ROLE_REVEAL ──► TEAM_PROPOSAL ──► TEAM_VOTE
                                         ▲                │
                                         │ (Rejeitada <5) │ (Aprovada)
                                         └────────────────┤
                                                          ▼
                 GAME_OVER ◄── [ASSASSINATION*] ◄── MISSION_REVEAL ◄── MISSION_EXECUTION
                     ▲                ▲
                     └─(5 rejeições)──┴─(3 falhas / 3 sucessos no Modo 1)

Overlays acessíveis durante a partida:
  [Y] Histórico de Rodadas | [-] Guia Rápido de Regras & Pausa
```

### 6.2. Detalhamento de Cada Fase
1. **Tela Inicial (`TITLE`):**
   - Logo **THE RESISTANCE**, botão principal **"Nova Partida"**, **"Guia de Regras"** e indicador de controle/modo (Portátil / TV).
2. **Configuração (`SETUP` — Tela Pública):**
   - Seleção rápida em etapas/abas simples via `D-Pad` e `L/R`:
     - **Modo:** `Modo 1: Clássico` | `Modo 2: Completo (Papéis Especiais)` + checkboxes dos papéis opcionais com contagem automática (ex.: `Resistência: 5 | Espiões: 3`).
     - **Jogadores (5 a 10):** Lista de assentos com avatar colorido, nome editável (teclado virtual em Canvas via `D-Pad + (A)` + suporte ao teclado físico no PC / teclado virtual nativo no Switch) e toggle `Humano / Bot CPU` via `(X)`.
     - **Opções da Sala:**
       - Votação da Equipe: **`Rápida na Sala (Joinha)`** *(padrão)* ou **`Secreta no Controle`**.
       - Cronômetro de Discussão: `Desligado` | `2 min` | `3 min` *(padrão)* | `5 min`.
       - Perfil de Operação: aviso visual de **"Modo Passar Controle"** ou **"Modo Mediador"** (no modo Mediador, os textos das cortinas lembram *"Mediador: entregue o controle apenas para [NOME]"* durante segredos, e nas telas públicas exibem dicas curtas para o mediador ler em voz alta).
   - Nomes e preferências ficam salvos localmente (`localStorage` no browser; arquivo JSON no `sdmc:` via `nx.js` no Switch) para não redigitar tudo a cada partida.
3. **Revelação Secreta de Papéis (`ROLE_REVEAL` — Tela Privada com Cortina):**
   - Primeiro Líder é sorteado aleatoriamente (mostrado apenas após todos verem seus papéis).
   - Para cada jogador **Humano** (Bots pulam automaticamente):
     1. **Cortina Preta OLED:** Nome gigante + cor do avatar: **"PASSE O CONTROLE PARA: [NOME]"**, instrução clara **"Demais jogadores: fechem os olhos / desviem o olhar"**, e anel animado **"Segure `(A)` para revelar" (`0.8s`)**.
     2. **Carta Revelada:** Animação de flip 2.5D exibindo emblema, cor da facção, título do papel, resumo de 1 linha da habilidade e bloco **"INFORMAÇÃO CONFIDENCIAL"** mostrando exatamente os nomes que aquele papel tem direito de ver *(ex.: Espião vê aliados; Comandante vê Espiões; Guarda-Costas vê os 2 possíveis Comandantes em ordem embaralhada; Resistência comum vê "Você não conhece outros agentes")*.
     3. **Trava Única:** Ao apertar `(A)` para ocultar, `hasSeenRole = true` impede voltar atrás, toca um bip suave distinto (avisando quem está de olhos fechados que a tela já escureceu) e volta à cortina chamando o próximo jogador.
   - Após o último jogador humano, aparece um breve banner público: **"TODOS OS AGENTES IDENTIFICADOS — [LÍDER] INICIA A MISSÃO 1!"**
4. **Convocação da Equipe (`TEAM_PROPOSAL` — Tela Pública):**
   - HUD completo com 5 Medalhões de Missão, Trilha de Rejeições (`0/5` a `5/5`), Placar (`Resistência × Espiões`), Cronômetro de Discussão (`(X)` pausa/retoma, `(R)` reinicia/pula) e grade de cards dos jogadores (2 linhas × até 5 cards).
   - Card do Líder tem **Coroa Dourada** animada; cards selecionados ganham selo brilhante **"NA MISSÃO"** e contador no topo `ESCOLHA X AGENTES (Z/X)`.
   - Quando `Z == X`, o botão **`(+) CONFIRMAR EQUIPE`** pulsa em verde.
   - Se o Líder for **Bot CPU**, o cursor percorre visualmente a seleção por ~1.2s e avança automaticamente para a votação.
5. **Votação de Aprovação (`TEAM_VOTE`):**
   - **Modo A — Rápida na Sala (Padrão):**
     1. Contagem regressiva visual e sonora em tela cheia: **`3... 2... 1... VOTEM AGORA!`** (todos fazem 👍 Aprovar ou 👎 Rejeitar simultaneamente).
     2. Grade de registro: todos os humanos iniciam marcados em verde **`✓ APROVAR`**; basta navegar e apertar `(A)` em quem fez 👎 para alternar para vermelho **`✕ REJEITAR`**. *(Bots já aparecem com seus votos decididos).*
     3. Placar parcial ao vivo (`Aprovar: 5 | Rejeitar: 3 — APROVADA` ou `REJEITADA`) e botão **`(+) CONFIRMAR VOTOS`**.
   - **Modo B — Secreta no Controle (Opcional):**
     1. Cortina rápida por jogador humano → escolhe `✓ APROVAR` ou `✕ REJEITAR` (cursor começa neutro) → confirmação → ao final, todos os votos viram juntos na grade pública.
   - **Resolução:**
     - `Aprovar > Rejeitar`: Banner verde **"EQUIPE APROVADA!"**, zera contador de rejeições, grava no histórico e segue para `MISSION_EXECUTION`.
     - `Rejeitar >= Aprovar`: Banner vermelho **"EQUIPE REJEITADA!"**, incrementa rejeições (`+1`), grava no histórico. Se atingir `5/5`, fim de jogo imediato (**Vitória dos Espiões**); senão, coroa do Líder avança no sentido horário e volta para `TEAM_PROPOSAL`.
6. **Execução da Missão (`MISSION_EXECUTION` — Tela Privada Anti-Cola):**
   - Somente os jogadores escalados participam (Bots decidem em silêncio).
   - Para cada agente humano escalado:
     1. **Cortina:** **"AGENTE ESCALADO: [NOME] — Demais desviem o olhar. Segure `(A)` (`0.5s`)"**.
     2. **Terminal Anti-Cola (2 cartas grandes lado a lado — SUCESSO Azul e SABOTAGEM Vermelha — mostradas para TODOS):**
        - **Lados sorteados por turno:** Em cada jogador, `SUCESSO` e `SABOTAGEM` têm 50% de chance de aparecer à esquerda ou à direita.
        - **Cursor começa NEUTRO no centro:** Nenhum lado começa selecionado; todo jogador (Resistência ou Espião) obrigatoriamente dá **1 toque no direcional (`←` ou `→`)** para destacar sua carta, depois **`(A)`** e **`(A)`** de confirmação rápida — tornando o padrão sonoro dos botões 100% idêntico entre Resistência e Espiões.
        - **Bloqueio discreto para Resistência:** Se um jogador da Resistência apertar `(A)` em *Sabotagem*, aparece apenas um aviso visual discreto na tela privada (*"Agentes da Resistência só podem enviar SUCESSO"*) sem emitir som de erro diferente, permitindo mover para *Sucesso* normalmente.
7. **Revelação da Missão (`MISSION_REVEAL` — Tela Pública com Suspense):**
   - Todos voltam a olhar para a tela. As cartas jogadas são embaralhadas aleatoriamente (Fisher-Yates) para destruir a ordem de voto.
   - Viram uma por uma a cada **1.2s** com animação 2.5D de flip e som dramático (Azul = Sucesso; Vermelho com leve shake = Sabotagem).
   - Ao final, banner de resultado (**MISSÃO CUMPRIDA!** ou **MISSÃO SABOTADA!**), medalhão da missão ilumina no topo, histórico é atualizado e verifica condições de fim de jogo:
     - Espiões com 3 falhas → `GAME_OVER` (Vitória dos Espiões).
     - Resistência com 3 sucessos no Modo 1 → `GAME_OVER` (Vitória da Resistência).
     - Resistência com 3 sucessos no Modo 2 → **`ASSASSINATION`**.
     - Caso contrário → Líder avança no sentido horário e inicia a próxima missão (`TEAM_PROPOSAL`).
8. **Fase de Assassinato (`ASSASSINATION` — Exclusivo Modo 2):**
   - Alerta dramático em vermelho: **"ÚLTIMA CHANCE DOS ESPIÕES — FASE DE ASSASSINATO!"**
   - Os Espiões são revelados nos cards e o **Assassino** recebe o foco (com mira vermelha animada). Os Espiões podem discutir livremente na sala.
   - O cursor navega **apenas pelos cards da Resistência**; ao apertar `(A)` no alvo escolhido + confirmação `(A)` (ou decisão automática se o Assassino for Bot), a carta do alvo vira dramaticamente:
     - Se era o **Comandante** → **"COMANDANTE ELIMINADO! VITÓRIA DOS ESPIÕES!"** → `GAME_OVER`.
     - Se não era → **"TIRO ERRADO! VITÓRIA DA RESISTÊNCIA!"** → `GAME_OVER`.
9. **Fim de Jogo (`GAME_OVER`):**
   - Banner de vitória com partículas leves + grade completa revelando o **papel real** de todos os jogadores.
   - Ações: `(A)` **Nova Partida (mesmos jogadores)** | `(B)` **Voltar à Configuração**.
10. **Overlays Globais:**
    - **`(Y)` Histórico de Rodadas:** Tabela limpa com todas as propostas/missões anteriores (Missão #, Líder, Equipe, Votos `✓`/`✕` de cada jogador, Resultado). Paginação com `L/R` se houver muitas rodadas.
    - **`(-)` Guia Rápido & Pausa:** Abas navegáveis com `L/R` (ou `SL/SR`): *Regras da Rodada*, *Resumo dos Papéis Ativos*, *Controles*, e ações *Retomar / Reiniciar Partida / Voltar ao Início*.

---

## 7. Mapeamento Oficial de Controles (100% Navegação Discreta)

- **Regra rígida:** Sem ponteiro/mouse controlado por analógico e sem controles por movimento (*motion*). O analógico esquerdo funciona apenas como direcional discreto (`deadzone = 0.45`, delay inicial `300ms`, repetição `120ms`).
- **Compatibilidade com 1 controle:** Funciona com **Par de Joy-Con**, **Pro Controller**, **Modo Portátil** e **1 Joy-Con na horizontal** (usando o mapeamento HID padrão do Switch onde `SL`/`SR` correspondem a `L`/`R`).

| Ação Lógica | Switch (`@nx.js/constants` `Button` / `HidNpadButton`) | 1 Joy-Con Horizontal | Teclado (Navegador) |
| :--- | :--- | :--- | :--- |
| Mover Foco (4 direções) | D-Pad (`Up/Down/Left/Right`) ou Stick Esq. (`AnyUp/Down/Left/Right`) | Stick rotacionado | `Setas` ou `W A S D` |
| Confirmar / Selecionar / Segurar | `Button.A` *(botão direito)* | Botão direito | `Enter` ou `Espaço` |
| Voltar / Cancelar / Desmarcar | `Button.B` *(botão inferior)* | Botão inferior | `Backspace` ou `Esc` |
| Ação Contextual *(Pausar Timer / Toggle Bot)* | `Button.X` *(botão superior)* | Botão superior | `X` |
| Abrir/Fechar Histórico | `Button.Y` *(botão esquerdo)* | Botão esquerdo | `Y` ou `H` ou `Tab` |
| Aba Anterior / Próxima *(ou - / + em valores)* | `Button.L` / `Button.R` *(+ `AnySL` / `AnySR`)* | `SL` / `SR` | `Q` / `E` |
| Avançar / Confirmar Equipe / Confirmar Votos | `Button.Plus` (`+`) | Botão `+` (ou `-` no Joy-Con L) | `Shift` ou `F` |
| Guia Rápido de Regras / Menu de Pausa | `Button.Minus` (`-`) | Clique no Stick ou `-` | `M` ou `P` |

*(No navegador e no modo portátil, cliques/toques diretos sobre cards e botões do Canvas também funcionam como redundância opcional, nunca obrigatória.)*

---

## 8. Direção de Arte ("Espionagem Tática OLED"), Animações e Assets

### 8.1. Paleta de Cores (OLED Alto Contraste + Leitura Imediata)
- **Fundo Base:** `#05070C` com grade tática geométrica sutil `#0B1220`
- **Superfícies / Cards:** `#111827`, borda padrão `#1F2937`, header `#0B0F1A`
- **Foco do Controle & Líder:** `#FACC15` *(Amarelo Ouro com glow externo)*
- **Resistência / Sucesso:** `#0EA5E9` *(Azul Ciano elétrico)*
  - Comandante: `#38BDF8` *(Ciano brilhante)*
  - Guarda-Costas: `#14B8A6` *(Turquesa)*
- **Espiões / Sabotagem:** `#EF4444` *(Vermelho Carmesim)*
  - Assassino: `#F43F5E` *(Rubi)*
  - Falso Comandante: `#A855F7` *(Roxo disfarce)*
  - Espião Infiltrado: `#F97316` *(Laranja)*
  - Espião Cego: `#EC4899` *(Magenta)*
- **Aprovar / Confirmar:** `#22C55E` *(Verde Esmeralda)*
- **Texto:** `#F9FAFB` *(principal)* | `#9CA3AF` *(secundário)*
- **10 Cores de Avatar (1 por assento):** `#38BDF8`, `#F472B6`, `#34D399`, `#FBBF24`, `#A78BFA`, `#FB7185`, `#2DD4BF`, `#FB923C`, `#818CF8`, `#A3E635` — ajuda cada primo a localizar seu próprio card instantaneamente na TV.

### 8.2. Layout da Tela Principal (`1280×720`, Safe Zone 5%)
- **Cabeçalho (`y: 36..164`):** Placar `RESISTÊNCIA [X]` à esquerda, **5 Medalhões de Missão** conectados ao centro (com tag `"2 SABOTAGENS"` acima da Missão 4 em 7–10 jogadores), `ESPIÕES [Y]` à direita; logo abaixo, **Trilha de 5 Rejeições** (5º marcado com ícone de alerta/caveira) + **Cronômetro de Discussão** + banner de instrução da fase atual.
- **Área Central (`y: 172..612`):** Grade dinâmica centralizada em 2 linhas (até 5 cards por linha, adaptando largura automaticamente para 5, 6, 7, 8, 9 ou 10 jogadores) com nome em fonte grande (`>= 24px` negrito), avatar colorido, coroa dourada do Líder, selo **"NA MISSÃO"** e badge do último voto (`✓`/`✕`).
- **Barra Inferior Estilo Switch (`y: 620..684`):** Ícones redondos estilo botões do Nintendo Switch mostrando apenas as ações válidas no estado atual.

### 8.3. Animações Leves a 60 fps (`dt`-independentes)
- Loop `requestAnimationFrame` com `deltaTime` travado (`Math.min(dt, 0.05)`) para nunca saltar animações.
- Transições suaves entre telas (`fade + slide` `220ms`), zoom suave no card em foco (`1.0 → 1.05`), pulso no medalhão da missão atual, anel de progresso circular ao segurar `(A)`, flip 2.5D de cartas (`scaleX` de `1 → 0 → 1`), contagem regressiva pulsante `3-2-1-VOTEM!`, leve screen-shake em sabotagem/rejeição/tiro do assassino e partículas leves na vitória.

### 8.4. Pipeline de Sprites, Fontes e Áudio (`assets/` → `romfs:/`)
- **Sprites/Emblemas em PNG (`assets/sprites/*.png`, `256×256` transparente):**
  - Gerados por um script determinístico incluído no projeto (desenhados com arte vetorial nítida e exportados em PNG pronto para `romfs:/` e para o navegador), cobrindo: `resistance_shield`, `spy_mask`, `commander_star`, `bodyguard_shield`, `false_commander`, `assassin_crosshair`, `deep_cover`, `blind_spy`, `leader_crown`, `card_success`, `card_sabotage`, `skull_alert`, além do ícone **`icon.jpg` (`256×256`)** para o menu do Nintendo Switch.
  - **Fallback seguro:** Cada emblema também possui desenho vetorial equivalente em Canvas 2D caso o PNG não carregue no modo `file://` offline.
- **Tipografia (`assets/fonts/`):** 1 fonte `.ttf` open-source legível em TV (ex.: Inter / Rajdhani Bold & Regular) embarcada no `romfs:/` via `FontFace`, com fallback para fonte sans-serif do sistema no navegador.
- **Áudio *(decisão técnica para 100% de compatibilidade com `nx.js`)*:** Em vez de depender de `OscillatorNode` (que não é garantido no `nx.js`), todos os efeitos sonoros são sintetizados como **buffers PCM puros (`Float32Array` → `AudioContext.createBuffer()`)** e reproduzidos via **`AudioBufferSourceNode` + `GainNode`** (exatamente os nós nativos suportados pelo `nx.js` v1 e por todos os navegadores). Cobre: clique de navegação, confirmar, voltar, tick final do timer, contagem regressiva 3-2-1, virada de carta, acorde de sucesso, alarme de sabotagem, confirmação discreta de cortina fechada e fanfarra de vitória (com opção de silenciar e fallback seguro para modo silencioso + vibração leve do controle caso `AudioContext` indisponível).

---

## 9. Arquitetura de Código e Empacotamento (Browser ↔ `nx.js`)

```text
the-resistance-switch/
├── index.html                  # Preview offline no PC (moldura Switch OLED portátil + modo tela cheia)
├── icon.jpg                    # Ícone 256×256 para Homebrew Menu (.nro) e Tela Inicial (.nsp)
├── package.json                # Metadados NACP (título, autor, versão) + scripts: preview, sprites, build, nro, nsp
├── romfs/                      # Assets empacotados dentro do .nro / .nsp (espelho de assets/)
│   ├── main.js                 # Bundle gerado via esbuild para nx.js
│   ├── fonts/
│   └── sprites/
├── scripts/
│   └── generate-sprites.mjs    # Gera e exporta todos os PNGs de emblemas + icon.jpg (256×256)
├── src/
│   ├── core/                   # 100% puro JS (zero Canvas, zero DOM, zero Switch)
│   │   ├── rules.js            # Tabela 5–10p, definição de modos e papéis Modo 1 & Modo 2
│   │   ├── game-engine.js      # Máquina de estados determinística + histórico + validações
│   │   └── bot-ai.js           # Interface PlayerController + Bots heurísticos (todos os papéis)
│   ├── render/                 # Motor Canvas 2D (1280×720, 60 fps) — compartilhado 100%
│   │   ├── theme.js            # Paleta OLED, tamanhos, Safe Zone
│   │   ├── animator.js         # Tweens, easing, shake, partículas leves
│   │   ├── sprites.js          # Loader PNG + fallback vetorial Canvas 2D
│   │   ├── ui-components.js    # Cards, medalhões, botões estilo Switch, teclado virtual Canvas
│   │   └── screens/            # Renderizadores de cada estado (Title, Setup, Reveal, Board, Vote, Mission, Assassination, GameOver, Overlays)
│   ├── audio/
│   │   └── sound-fx.js         # Sintetizador PCM via AudioBufferSourceNode (Browser + nx.js + fallback seguro)
│   ├── input/
│   │   └── input-manager.js    # Ações lógicas, hold-to-reveal, repeat de stick/D-Pad, deadzone
│   └── platform/
│       ├── browser-entry.js    # Polyfill fino: <canvas>, Teclado/Gamepad/Touch, localStorage, moldura Switch
│       └── switch-entry.js     # Entrypoint nx.js: screen.getContext('2d'), Gamepad/HidNpad, screen.mode, romfs:/, save local
└── tests/                      # Testes unitários automatizados do src/core/ (Node test runner)
```

### Estratégia de Bots / CPU (`src/core/bot-ai.js`)
- Interface unificada `PlayerController` para Humanos e Bots (`proposeTeam`, `voteTeam`, `executeMission`, `chooseAssassinationTarget`).
- **Bot Resistência:** Mantém `suspicionScore` (`0.0..1.0`) por jogador atualizado a cada missão falhada (`+1 / N` nos participantes) e padrões de voto; sempre joga `SUCCESS`.
- **Bot Comandante:** Usa seu conhecimento dos Espiões visíveis para evitar incluí-los, mas aplica leve ruído na votação para não se entregar imediatamente ao Assassino.
- **Bot Guarda-Costas:** Dá prioridade de confiança aos 2 candidatos a Comandante e ajusta conforme o histórico de missões revela quem parece o Falso Comandante.
- **Bot Espião / Falso Comandante / Assassino:** Na Missão 1 tem chance configurada de jogar `SUCCESS` para ganhar confiança; coordena para não desperdiçar 2 sabotagens quando só 1 basta (e coordenar 2 sabotagens na Missão 4 de 7+ jogadores); na 4ª rejeição consecutiva tende a rejeitar para forçar vitória por 5 rejeições; na Fase de Assassinato escolhe o jogador da Resistência com maior padrão de acerto contra Espiões.

### Empacotamento `.nro` e `.nsp` (`nx.js`) *(decisão técnica para o prazo do Ano Novo)*
- **Entrega principal pronta para rodar — `.nro --fat` (`npm run nro:fat`):**
  - Gerada direto com `@nx.js/nro --fat` **sem precisar de `prod.keys`** nem de arquivos extras ou Wi-Fi no Switch. Basta copiar `the-resistance.nro` para `sdmc:/switch/` e abrir pelo Homebrew Menu *(segurando `R` ao abrir qualquer jogo instalado para liberar RAM e GPU completas em Title Override)*.
  - Também gera a versão `slim` (`npm run nro`) para o futuro pacote com vários joguinhos compartilhando `sdmc:/nx.js/`.
- **Instalação na Tela Inicial — `.nsp` opcional (`npm run nsp`):**
  - Assinar um `.nsp` instalável exige o arquivo `prod.keys` extraído do próprio Nintendo Switch do usuário (que nunca é versionado nem gerado por ferramentas). O projeto já deixa configurados `icon.jpg` (`256×256`), metadados NACP, Title ID homebrew e o script `npm run nsp` pronto para rodar localmente no PC do usuário (caso já tenha `prod.keys`), além de instruções rápidas para criar um forwarder do `.nro` na tela inicial.

---

## 10. O Que Fica a Critério do Implementador (Builder)

- Valores exatos de curvas de easing, durações finas de micro-animações e quantidades de partículas (mantendo 60 fps constantes).
- Frequências/envelopes exatos dos efeitos sonoros do sintetizador Web Audio.
- Pesos numéricos internos da heurística de suspeita dos Bots (desde que respeitem rigorosamente todas as regras dos papéis do Modo 1 e Modo 2).
- Estrutura detalhada dos casos de teste unitário em `tests/`.
- Detalhes visuais decorativos da moldura externa de Switch OLED no `index.html` (desde que o viewport interno seja fiel a `1280×720` com botão para alternar tela cheia).
