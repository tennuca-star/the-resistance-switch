> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Guia Mestre Completo: Todas as Telas, Blocos, Ícones e Possibilidades do Jogo

Este arquivo lista **100% de tudo o que existe no jogo** — tanto no **Modo Clássico** quanto no **Modo Completo (Papéis Especiais)**, de **5 a 10 jogadores**, incluindo cada tela, cada bloco de cima/meio/baixo, cada popup/modal, cada ícone e cada variação de estado.

Use este guia junto com os arquivos editáveis da pasta [`docs/figma-templates/`](figma-templates/) (prontos para arrastar direto no **Figma Grátis** ou **Canva**) para redesenhar cada bloco exatamente do jeito que você imagina!

---

## 1. Estrutura Fixa da Tela (`1280 × 720` px — TV e Portátil OLED)

Toda tela do jogo é dividida em **3 zonas principais** (para nada encavalar e tudo ser legível a 3 metros da TV):

| Zona | Posição Y (`px`) | Altura | O que fica aqui |
| :--- | :---: | :---: | :--- |
| **Topo (HUD / Cabeçalho)** | `0` a `114` | `114 px` | **Na Home/Menus:** Logo/título, status do Wi-Fi, relógio `HH:MM`, versão.<br>**Na Partida:** Placar Azul (`0/3`), 5 Medalhões `M1..M5`, Trilha DEFCON (`0/5..5/5`), Placar Vermelho (`0/3`), Cronômetro de Debate (se ligado) e relógio `HH:MM`. |
| **Centro (Área Principal)** | `118` a `654` | `536 px` | Banner de instrução/impacto no topo do centro (`118..182`) + Cards de menu, grade de jogadores (5 a 10), cartas de missão, dossiê secreto ou troféus finais. |
| **Rodapé (Barra de Controles)** | `662` a `720` | `58 px` | Legenda limpa dos botões ativos naquela tela (`D-Pad`, `(A)`, `(B)`, `(X)`, `(Y)`, `(+)`, `(-)`, `L/R`) — essencial para quem nunca pegou um Switch! |

---

## 2. Mapa Completo de TODAS as Telas do Jogo (15 Telas + 7 Overlays)

### Bloco 1 — Telas Antes da Partida

#### 1.1. Abertura Cinematográfica (`Intro` — 2 segundos, pulável)
- **O que mostra:** Logo/Brasão principal + nome **THE RESISTANCE** + subtítulo tático com fade-in suave.
- **Botões:** Qualquer botão pula direto para a Home.

#### 1.2. Tela Inicial (`Home`)
- **Blocos principais (3 cards por padrão, ou 4 se houver partida salva):**
  1. **REGRAS** — abre o manual rápido visual.
  2. **NOVA PARTIDA** — abre o Setup (card principal / destaque).
  3. **CONTINUAR** *(só aparece se existir partida salva no SD)* — retoma exatamente onde parou.
  4. **ATUALIZAR / REDE** — verifica versão nova no GitHub e mostra Wi-Fi/controles.
- **Atalhos no rodapé:** `(A)` Abrir • `(X)` Tutorial 30s • `L/R` Trocar tema de fundo (opcional) • `(-)` Teste de Controles.

#### 1.3. Regras (`Rules`) — 3 Abas com `L / R`
- **Aba 1 — Como Jogar:** objetivo da Resistência (3 missões) × Espiões (3 sabotagens, 5 rejeições ou matar o Comandante).
- **Aba 2 — Papéis Especiais:** card explicativo com o brasão de cada um dos 6 papéis especiais.
- **Aba 3 — Controles do Switch:** mapa visual simples explicando D-Pad, `(A)`, `(B)`, `(X)`, `(Y)`, `(+)` e `(-)`.

#### 1.4. Atualizações & Rede (`Net / Updates`)
- **Estados possíveis:**
  - Verificando atualização no GitHub...
  - Jogo atualizado (`v0.8.0` — já está na última versão)
  - Nova versão encontrada (mostra número da versão, changelog e botão `(A) Baixar e Instalar`)
  - Sem Wi-Fi / erro de rede (botão tentar novamente)
  - Barra de progresso de download + validação SHA-256 + tela "Instalando e reiniciando..."

#### 1.5. Teste de Controles (`PadTest`)
- Mostra de **1 a 8 controles** conectados ao Switch em tempo real, acendendo os botões apertados e testando vibração (para conferir antes da partida multi-controle).

---

### Bloco 2 — Configuração da Partida (`Setup` — 2 Abas)

#### 2.1. Aba 1 — Regras & Opções (Layout em 2 Colunas)
- **Coluna Esquerda:**
  - **Número de Jogadores:** botões `5`, `6`, `7`, `8`, `9`, `10` + resumo automático (`X Resistência • Y Espiões • M4 exige 2 sabotagens` se 7+).
  - **Modo de Jogo:**
    - `CLÁSSICO` (apenas Resistência × Espiões — blefe puro).
    - `COMPLETO` (libera os 6 Papéis Especiais na coluna direita).
  - **Opções de Partida (ciclo ao apertar `(A)`):**
    - *Votação:* `Na Mesa (1 Controle)` | `Na Sala (Joinha ao Vivo)` | `Multi-Controle (2–8)` | `Em Duplas (1 controle = 2 pessoas)`.
    - *Cronômetro de Debate:* `Desligado` | `1 min` | `2 min` | `3 min` | `5 min`.
    - *Fase da Noite:* `Desligada` | `Guiada (com narração na TV)`.
    - *Modo Mediador:* `Ligado` (frases explicativas passo a passo no topo) | `Desligado`.
- **Coluna Direita — Papéis Especiais (cada um com switch `LIGADO / DESLIGADO`):**
  1. **Comandante** *(Azul)* — sabe quem são os Espiões (exceto Infiltrado).
  2. **Guarda-Costas** *(Azul)* — vê quem é o Comandante e o Falso Comandante (sem saber qual é qual).
  3. **Assassino** *(Vermelho)* — se a Resistência vencer 3 missões, ganha 1 tiro para tentar matar o Comandante.
  4. **Falso Comandante** *(Vermelho)* — aparece para o Guarda-Costas como se fosse o Comandante.
  5. **Infiltrado** *(Vermelho)* — invisível para o Comandante.
  6. **Espião Cego** *(Vermelho)* — não conhece os outros Espiões (e eles também não o conhecem).

#### 2.2. Aba 2 — Jogadores (`5` a `10` cards)
- Cada card mostra: Retrato do personagem, Nome, Cor do jogador, selo `HUMANO` ou `BOT CPU`.
- **Ações em cada jogador:**
  - `(Y)` Renomear pelo teclado oficial do Switch (`swkbd`).
  - `(-)` Trocar retrato/cor do agente (10 opções).
  - `(X)` Alternar entre Jogador Humano e Bot CPU (para treinar ou completar mesa).
  - `(+)` Iniciar Partida!

---

### Bloco 3 — Fluxo Completo da Partida (Todas as Fases)

#### 3.1. Resumo da Operação (`PreMatchSummary`)
- Tela rápida antes da 1ª carta: mostra quantos **Agentes da Resistência** × quantos **Espiões** existem nessa partida, modo ativo (Clássico/Completo) e todos os jogadores escalados.

#### 3.2. Revelação Secreta de Papéis (`RoleReveal`) — 1 jogador por vez
- **Estado A — Cortina de Privacidade:**
  - *"Passe o controle para [NOME]"*
  - Anel de progresso: *"Segure `(A)` até completar para ver seu papel"*.
  - Ninguém vê nada se apertar sem querer.
- **Estado B — Dossiê Confidencial (Carta Revelada):**
  - Banner no topo: `TIME AZUL — A RESISTÊNCIA` ou `TIME VERMELHO — ESPIÃO`.
  - Card principal com retrato do jogador + brasão do papel + nome do papel + resumo de 2 linhas.
  - **Painel Lateral Direito (só aparece para papéis que conhecem alguém):**
    - Espiões → lista os outros Espiões.
    - Comandante → lista os Espiões visíveis.
    - Guarda-Costas → lista os 2 suspeitos de serem o Comandante.
  - Faixa de alerta embaixo: *"ATENÇÃO: Todos os outros desviem o olhar da TV!"*
  - Vibração secreta no controle ao revelar: **1 pulso** (Resistência comum), **2 pulsos** (Especial Azul), **3 pulsos fortes** (Espião).

#### 3.3. Fase da Noite Guiada (`NightPhase` — opcional no Modo Completo)
- Sequência de telas passo a passo ("Todos fecham os olhos" → "Espiões abrem os olhos" → "Comandante abre os olhos" → "Todos abrem os olhos") com brasão grande no centro e texto legível de longe.

#### 3.4. Convocação da Equipe (`TeamProposal`)
- **Topo:** Placar + M1..M5 + DEFCON + Cronômetro de Debate (se ligado).
- **Faixa de ação:** `LÍDER [NOME]: convoque X agentes` + contador `SELECIONADOS: Y / X` + alerta `2 SABOTAGENS!` (na M4 com 7+ jogadores).
- **Grade de Jogadores (5 a 10 cards):**
  - Card do Líder tem coroa/selo `LÍDER`.
  - Cards escolhidos sobem levemente e ganham selo `NA EQUIPE`.
  - Cada card mostra o histórico vertical `M1..M5` (bolinha azul = participou de missão cumprida, vermelha = participou de missão sabotada, cinza = não foi).
- **Ações:** `D-Pad` navegar • `(A)` marcar/desmarcar • `(+)` confirmar equipe (quando atingir o número certo) • `(X)` pausar/retomar cronômetro • `(Y)` Dossiê.

#### 3.5. Votação da Equipe (`TeamVote`) — 4 Sub-estados Possíveis
- **Sub-estado A — Na Sala (Joinha ao Vivo):**
  - Contagem regressiva gigante `3 → 2 → 1 → VOTEM AGORA!` → depois o mediador marca com `(A)` quem rejeitou e confirma com `(+)`.
- **Sub-estado B — Na Mesa (1 Controle, todos na tela):**
  - Todos os cards aparecem ao mesmo tempo.
  - O card da vez fica destacado; a pessoa aperta `(A)` Aprovar ou `(B)` Rejeitar discretamente (sem mostrar qual escolheu ainda — só aparece `VOTOU`).
- **Sub-estado C — Multi-Controle / Duplas:**
  - Todos votam ao mesmo tempo nos seus controles; conforme cada um aperta, seu card marca `VOTOU`.
- **Sub-estado D — Banner de Resultado + Revelação Aberta:**
  - Banner gigante: `EQUIPE APROVADA!` (verde) ou `EQUIPE REJEITADA!` (vermelho) + placar `X APROVARAM × Y REJEITARAM`.
  - Todos os cards revelam abertamente o voto de cada um (`APROVOU` verde / `REJEITOU` vermelho).
  - Se rejeitada 5 vezes seguidas (`DEFCON 5`) → vai direto para Fim de Jogo (Vitória dos Espiões).

#### 3.6. Execução Secreta da Missão (`MissionExecution`)
- **Topo:** Placar + M1..M5 + banner `EXECUÇÃO SECRETA DA MISSÃO`.
- **Meio (Linha de 2 a 5 cards verticais dos convocados):**
  - Quem ainda vai jogar: `AGUARDANDO`.
  - Quem está na vez: `SUA VEZ!` (ou todos juntos em Multi-Controle).
  - Quem já depositou a carta: carimbo **`CARTA SELADA`** verde.
- **Embaixo (2 cartas grandes lado a lado — SEM cursor que entregue a escolha!):**
  - Esquerda: **`SUCESSO` — Aperte `(A)`** (Azul).
  - Direita: **`SABOTAR` — Aperte `(B)`** (Vermelho).
- **Regra Anti-Entrega (Planejada para `v0.9.0`):**
  - Visualmente **100% igual para Resistência e Espiões**.
  - Se um jogador da Resistência apertar `(B)`, o jogo **NÃO dá erro nem aviso** — toca o mesmo som/vibração, carimba `CARTA SELADA` e grava `SUCESSO` em silêncio!

#### 3.7. Embaralhamento & Revelação das Cartas (`MissionReveal`)
- **Fase 1 — Embaralhamento (1,9s):** as 2 a 5 cartas viradas para baixo giram e se misturam na mesa com som de baralho (garante anonimato).
- **Fase 2 — Revelação 3D:** vira 1 carta por vez; a última carta tem câmera lenta extra (+0,6s de suspense). Se sair `SABOTAGEM`, a tela treme e vibra forte.
- **Fase 3 — Resultado:** banner `OPERAÇÃO X — CUMPRIDA!` ou `OPERAÇÃO X — SABOTADA!` + total de sabotagens.

#### 3.8. Tiro Final do Assassino (`Assassination` — só no Modo Completo quando Resistência faz 3 pontos)
- Fundo muda para **Alerta Vermelho** + som de batimento cardíaco.
- Banner dramático: `TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE`.
- Grade com todos os jogadores (o Assassino fica apagado/desabilitado); ao navegar com o D-Pad, aparece uma **mira sniper** no alvo + selo `ALVO MARCADO — COMANDANTE?`.
- Ao apertar `(A)`:
  - Acertou o Comandante → Vitória dos Espiões!
  - Errou → Vitória da Resistência!

#### 3.9. Fim de Jogo (`GameOver`) — 5 Motivos Possíveis de Vitória
- **Motivos possíveis:**
  1. 3 operações cumpridas *(Vitória Azul — Clássico)*
  2. Assassino errou o tiro final *(Vitória Azul — Completo)*
  3. 3 operações sabotadas *(Vitória Vermelha)*
  4. Assassino acertou o Comandante *(Vitória Vermelha — Completo)*
  5. 5 rejeições seguidas / DEFCON 5 *(Vitória Vermelha)*
- **Blocos da tela:**
  - Banner gigante de vitória com brasão da facção vencedora + motivo.
  - **3 Troféus Destaques da Partida:** `MAIS CONVOCADO`, `MAIS DESCONFIADO`, `MAIS CONFIANTE` (com retrato e estatística).
  - **Revelação de todos os papéis:** 1 fileira alta (5–6 jogadores) ou 2 fileiras compactas (7–10 jogadores), revelando quem era cada papel com brasão + cor da facção.
- **Botões:** `(A)` Revanche • `(Y)` Dossiê completo • `(B)` Voltar ao menu.

---

### Bloco 4 — Overlays e Modais (Podem Abrir por Cima de Outras Telas)

1. **Menu de Pausa (`-`):** Continuar • Esqueci meu Papel • Dossiê/Histórico • Áudio (Silenciar/Normal/Alto) • Vibração (Ligada/Desligada) • Modo Mediador • Salvar e Sair • Encerrar Partida.
2. **Esqueci meu Papel (`PeekOverlay`):** Escolhe seu nome na lista → Cortina "Segure `(A)`" → Mostra seu Dossiê Confidencial → Volta para a partida sem perder nada.
3. **Dossiê / Histórico (`Y`):** 2 páginas (`L/R`):
   - *Página 1:* Histórico de todas as rodadas (quem foi o líder, quem foi convocado, quem aprovou/rejeitou, resultado da missão).
   - *Página 2:* Placar acumulado da família salvo no SD (vitórias por jogador).
4. **Tutorial Visual 30s (`X` na Home):** 3 slides rápidos explicando o jogo para iniciantes.
5. **Modal de Confirmação:** "Tem certeza que deseja encerrar a partida?" (`Sim (A)` / `Cancelar (B)`).
6. **Modal de Atualização Disponível:** Aparece na Home quando há versão nova no GitHub (`Atualizar agora (A)` / `Depois (B)`).
7. **Toast (Aviso rápido flutuante):** Pequena faixa discreta que some sozinha em 2,5s (ex: "Partida salva", "Áudio: Alto").

---

## 3. Lista Completa de TODOS os Ícones e Imagens do Jogo

| Grupo | Quantidade | Itens Exatos |
| :--- | :---: | :--- |
| **Planos de Fundo (`1280×720`)** | 3 a 6 | 1. Mesa Tática (padrão)<br>2. Sala de Comando 3D (missões)<br>3. Alerta Vermelho (Tiro Final / Vitória Espiões)<br>*(Opcionais: Fundo Home, Fundo Vitória Azul, Fundo Noite)* |
| **Artes dos Cards da Home (`340×260`)** | 4 | 1. Regras<br>2. Nova Partida<br>3. Continuar<br>4. Atualizar / Rede |
| **Retratos de Personagens (`220×240`)** | 10 | Agentes `P0` a `P9` (10 personagens distintos no mesmo estilo) |
| **Brasões de Facção (`256×256` PNG)** | 2 | 1. Resistência (Escudo Azul)<br>2. Espiões (Máscara/Símbolo Vermelho) |
| **Brasões de Papéis Especiais (`256×256` PNG)** | 6 | 1. Comandante • 2. Guarda-Costas • 3. Assassino • 4. Falso Comandante • 5. Infiltrado • 6. Espião Cego |
| **Ícones de Ação & Cartas (`256×256` PNG)** | 5 | 1. Carta Sucesso • 2. Carta Sabotagem • 3. Verso da Carta • 4. Coroa do Líder • 5. Alerta/Caveira DEFCON |
| **Ícones de UI / Botões (C++ ou Vetor)** | 10 | `D-Pad`, `(A)`, `(B)`, `(X)`, `(Y)`, `(+)`, `(-)`, `L/R`, Wi-Fi, Relógio, Cadeado/Selo, Troféu, Mira Sniper |
| **Ícone do App no Switch (`256×256` JPG)** | 1 | `icon.jpg` exibido no menu do hbmenu/Sphaira |

---

## 4. Como Editar os Templates no Figma (Grátis) ou Canva

Na pasta [`docs/figma-templates/`](figma-templates/) você tem **9 arquivos `.svg` de `1280×720` px** representando as telas atuais do jogo, com **todas as camadas separadas e nomeadas**:

1. `01-Home.svg`
2. `02-Setup.svg`
3. `03-Convocacao.svg`
4. `04-Votacao-Revelada.svg`
5. `05-Execucao-Secreta.svg`
6. `06-Revelacao-Papel.svg`
7. `07-Tiro-Final.svg`
8. `08-Fim-de-Jogo.svg`
9. `09-Menu-Pausa.svg`

### Passo a passo no Figma (100% Grátis — recomendado!)
1. Acesse [figma.com](https://www.figma.com), entre com sua conta Google e clique em **New Design File**.
2. Arraste os arquivos `.svg` da pasta `docs/figma-templates/` direto para dentro da tela do Figma.
3. Pronto! Cada retângulo, texto, barra, card e botão já vira uma camada editável (`1280×720`).
4. Mude cores, fontes, posições, tamanhos, apague o que não gostar e coloque suas imagens por cima.
5. Quando terminar, exporte os Frames em **PNG** (e os assets soltos em **PNG transparente** — de graça no Figma!) e mande aqui que eu replico 1 para 1 no C++ do Switch!

### Passo a passo no Canva (Grátis)
1. Crie um design personalizado de **`1280 × 720` px**.
2. Vá em **Uploads** e suba os `.svg` da pasta `docs/figma-templates/`.
3. Arraste para a página e edite cores, textos e blocos como preferir.
4. *(Detalhe do Canva Grátis: ele não exporta PNG sem fundo, mas você pode mandar o PNG completo da tela e eu recorto/reproduzo tudo no C++!)*
