> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Briefing Completo de UI/UX — The Resistance (Nintendo Switch OLED na TV)

> **Para que serve este documento:** Cole este arquivo em qualquer IA (geradora de imagens ou especialista em UI/UX) para criar **mockups visuais** de como deve ser a interface de *The Resistance* para **Nintendo Switch OLED jogado na TV da sala**.

---

## 1. Contexto do Produto & Ambiente Real de Jogo

- **Jogo:** *The Resistance* (jogo de tabuleiro de dedução social, blefe e espionagem).
- **Plataforma:** Aplicativo nativo de **Nintendo Switch OLED** (proporção **16:9**, resolução lógica `1280×720` escalada para TV `1080p` e portátil `720p`, rodando a 60 fps).
- **Como é jogado na vida real:**
  - **5 a 10 pessoas** (família/amigos) sentadas na sala, olhando para uma **TV comum a mais de 3 metros de distância**.
  - O aplicativo **substitui o jogo de cartas físico** mantendo a gritaria, o debate, as acusações e o olho no olho na sala.
  - **Muitos jogadores nunca pegaram um controle de videogame na vida** — qualquer tela precisa ser autoexplicativa em 2 segundos, sem jargão técnico e com botões óbvios.
- **Regras obrigatórias de legibilidade (3m+ da TV):**
  - Safe zone de TV (margens livres nas bordas para nada cortar na tela).
  - Fontes grandes e grossas (nomes dos jogadores grandes, títulos de alto impacto, **zero texto miúdo**).
  - Preferência forte por **cards verticais** (estilo cartas de personagens de *League of Legends* / *Valorant* / *Mario Party*) com retratos ilustrados, cores distintas por jogador, sombras reais e hierarquia clara.
  - **Nada de cara de "app genérico feito por IA"** (evitar gradientes roxos/neon baratos, caixas genéricas vazias, excesso de brilho neon ou ícones pixelados).

---

## 2. Direção de Arte & Estética Desejada

- **Tema:** **Sala de Guerra / Operações Táticas / Espionagem** (inspirado em *WAR*, *XCOM*, *Metal Gear Solid*, com a clareza de console de *Mario Party Superstars*, *Jackbox* e a energia de *Persona 5* / *League of Legends*).
- **Atmosfera:** Mesa de comando tática em **cinza chumbo, grafite e aço escovado** com textura sutil (mapa tático, cantoneiras metálicas, dossiês confidenciais, carimbos militares).
- **Paleta de alto contraste:**
  - **Fundo / Superfícies:** Grafite escuro / aço escovado (`#10141A`, `#1C232E`, `#252E3C`).
  - **Time Azul (Resistência):** Azul Operações (`#1D9BF0`) — escudo militar / estrela de comando.
  - **Time Vermelho (Espiões):** Vermelho Alerta / Carmesim (`#DC2626`) — máscara tática / mira sniper / detonador.
  - **Líder / Seleção / Foco:** Ouro / Âmbar Comando (`#EAB308`) — coroa/medalha + cantoneiras de mira tática.
  - **Ação Principal / Aprovar:** Verde Tático (`#22C55E`).
- **Botões do Controle (Nintendo Switch):**
  - Semântica posicional (estilo Zelda): `A` (direita = confirmar), `B` (baixo = voltar/rejeitar), `X` (cima), `Y` (esquerda = histórico/renomear), `+` (confirmar equipe/iniciar), `-` (pausa), `L/R` (trocar abas).
  - Rodapé limpo com botões de console grandes, bem espaçados e destaque pulsante na ação principal da etapa.

---

## 3. Como o Jogo Funciona (Regras Completas)

### 3.1. Objetivo
- **Resistência (Time Azul):** Vence ao **cumprir 3 missões** (de um total de 5).
- **Espiões (Time Vermelho):** Vencem se:
  1. **Sabotarem 3 missões**, OU
  2. Forçarem **5 rejeições seguidas de equipe** (nível máximo de alerta DEFCON 5), OU
  3. (No Modo Completo) Mesmo após a Resistência cumprir 3 missões, o **Assassino** acertar quem é o **Comandante** no **Tiro Final** (1 única chance).

### 3.2. Tabela Oficial de Jogadores e Missões (5 a 10 Jogadores)

| Jogadores | Resistência (Azul) | Espiões (Vermelho) | Agentes por Missão (M1 – M2 – M3 – M4 – M5) | Regra Especial da Missão 4 |
| :---: | :---: | :---: | :---: | :--- |
| **5** | 3 | 2 | 2 – 3 – 2 – 3 – 3 | 1 sabotagem derruba |
| **6** | 4 | 2 | 2 – 3 – 4 – 3 – 4 | 1 sabotagem derruba |
| **7** | 4 | 3 | 2 – 3 – 3 – **4*** – 4 | **M4 exige 2 sabotagens** |
| **8** | 5 | 3 | 3 – 4 – 4 – **5*** – 5 | **M4 exige 2 sabotagens** |
| **9** | 6 | 3 | 3 – 4 – 4 – **5*** – 5 | **M4 exige 2 sabotagens** |
| **10** | 6 | 4 | 3 – 4 – 4 – **5*** – 5 | **M4 exige 2 sabotagens** |

### 3.3. Papéis do Jogo (8 Papéis)
- **Modo Clássico (Simples):** apenas **Agente da Resistência** (Azul) e **Espião** (Vermelho — espiões sabem quem são seus aliados).
- **Modo Completo (Papéis Especiais):**
  1. **Agente da Resistência (Azul):** não conhece ninguém; deduz quem mente.
  2. **Comandante (Azul — Especial):** sabe quem são os espiões (exceto o Infiltrado), mas precisa disfarçar para não levar o Tiro Final do Assassino.
  3. **Guarda-Costas (Azul — Especial):** vê 2 pessoas (o Comandante verdadeiro e o Falso Comandante), sem saber qual é qual.
  4. **Espião (Vermelho):** conhece os outros espiões (exceto o Espião Cego) e pode sabotar missões.
  5. **Assassino (Vermelho — Especial):** espião que, se o Time Azul vencer 3 missões, tem 1 tiro final para matar o Comandante e virar o jogo.
  6. **Falso Comandante (Vermelho — Especial):** aparece como possível Comandante para o Guarda-Costas.
  7. **Espião Infiltrado (Vermelho — Especial):** invisível para o Comandante, mas conhece os outros espiões.
  8. **Espião Cego (Vermelho — Especial):** não conhece os outros espiões (e eles não o conhecem), mas o Comandante sabe quem ele é.

---

## 4. Fluxo Completo dos Turnos & O Que Cada Tela Precisa Mostrar

Use esta lista para gerar mockups de cada tela-chave do jogo:

### Tela 1 — Menu Inicial (Home)
- **Topo:** Relógio do sistema (`HH:MM`) + ícone de Wi-Fi no canto superior direito; placar histórico da família discreto no canto superior esquerdo (ex.: `AZUL 12 × 9 VERM.`).
- **Centro-Topo:** Título forte **`THE RESISTANCE`** flanqueado por emblema tático da Resistência (azul/aço) e máscara de Espião (vermelho/aço) — sem subtítulos técnicos poluentes.
- **Centro (Cards Verticais lado a lado):** 3 ou 4 cards verticais grandes com arte de estúdio no topo, título forte, frase curta e botão inferior (`CONTINUAR` se houver save, `NOVA PARTIDA`, `REGRAS & CONFIG`, `ATUALIZAÇÕES`). O card selecionado sobe com sombra profunda e cantoneiras douradas de mira.
- **Rodapé:** Barra de ações limpa estilo console (`D-Pad Escolher`, `A Abrir`, `X Tutorial 30s`, `+ Começar`, `B Sair`).

### Tela 2 — Preparar Mesa (Setup em 3 Abas)
- **Topo:** 3 abas (`1. MODO & PAPÉIS`, `2. JOGADORES (X/10)`, `3. SALA & CONFIG`) + botão verde destacado `(+) INICIAR`.
- **Aba 1:** Seletor de número de jogadores (5 a 10 com resumo automático de Azuis/Vermelhos e missões), Modo Clássico/Completo e liga/desliga dos 4 papéis opcionais com seus emblemas.
- **Aba 2 (Jogadores):** Grade de jogadores com **retrato ilustrado + cor personalizada + nome** (editável pelo teclado do Switch com `Y`), número na mesa (`#1..#10`) e badge `HUMANO` ou `[CPU]`.
- **Aba 3 (Sala & Config):** Esquema de controles (`1 Controle`, `Multi-Controle até 8`, `Duplas`), Modo de Votação (`Na mesa` ou `Joinha ao vivo`), Cronômetro de debate, Tema Visual, Volume, Modo Mediador, Vibração (1 pulso Azul / 2 Especial / 3 Espião) e botão para Teste de Controles ao Vivo.

### Tela 3 — Resumo da Sala (Pré-Partida)
- Quadro rápido antes da 1ª carta mostrando: quantos **Azuis × Vermelhos** há na mesa, o modo ativo e os mini-cards de todos os jogadores escalados (retrato + cor + nome).

### Tela 4 — Revelação Secreta de Papel (Cortina + Carta Virada)
- **Passo A (Cortina Dossiê Confidencial):** Fundo escuro com carimbo `DOSSIÊ CONFIDENCIAL — SECRETO`, nome gigante do jogador da vez e anel circular de progresso para **segurar `(A)` por 0,65s** (aviso: *"Todos os outros desviem o olhar da TV!"*).
- **Passo B (Carta Revelada com giro 3D):** Banner gigante no topo (`TIME AZUL — RESISTÊNCIA` ou `TIME VERMELHO — ESPIÃO`), emblema do papel, nome do papel, resumo em 1 frase e **mini-cards verticais com foto + cor + nome dos aliados** (para Espiões, Comandante e Guarda-Costas).

### HUD Fixo das Telas de Partida (Topo de Todos os Turnos)
- **Esquerda:** Placar `RESISTÊNCIA X / 3` (azul com escudo).
- **Centro:** **5 Medalhões de Missão** (`M1..M5`) conectados por uma linha, mostrando quantos agentes cada missão precisa, selo `2 SABOT.` em cima da `M4` (com 7+ jogadores) e carimbo azul/vermelho nas concluídas.
- **Abaixo dos medalhões:** **Trilha de Alerta DEFCON (Rejeições `1/5` a `5/5`)** mudando de cor (cinza → amarelo → laranja → vermelho piscando `ÚLT!` → `5/5!`).
- **Direita:** Placar `ESPIÕES X / 3` (vermelho com máscara) + relógio `HH:MM`.
- **Faixa de Ação Atual (logo abaixo do HUD):** 1 frase direta e humana dizendo quem faz o quê agora (ex.: *"ALEX, escolha 3 agentes com as setinhas + (A) e aperte (+)"*).

### Tela 5 — Turno 1: Convocação da Equipe (TeamProposal)
- **Centro:** **Todos os jogadores da mesa (5 a 10)** em **cards verticais** (2 fileiras centralizadas).
- **O que cada Card Vertical mostra:**
  - Placa Dog Tag no topo (`#1..#10`, `P1..P8` ou `CPU`).
  - Indicador do último voto (`V` verde / `X` vermelho) ou badge `SUSP.` se participou da última missão sabotada.
  - **Retrato ilustrado do agente** com moldura na cor do jogador + **Coroa dourada** + selo `LÍDER` no líder da vez.
  - **Nome do jogador em fonte grande (`26px+`)**.
  - Mini-trilha `M1 M2 M3 M4 M5` colorida mostrando de quais missões ele participou (azul = sucesso, vermelho = sabotada).
  - Faixa inferior `CONVOCADO` quando escolhido para a missão (o card sobe levemente).
- **Opcional no canto:** Cronômetro de debate (`DEBATE 02:00`).

### Tela 6 — Turno 2: Votação da Equipe (TeamVote)
- **Durante o voto:** **TODOS os jogadores continuam visíveis ao mesmo tempo** na mesa em seus cards verticais!
  - O jogador da vez fica destacado (`SUA VEZ!`) e vota apertando `(A)` Aprovar ou `(B)` Rejeitar diretamente (sem mostrar na tela qual botão apertou, evitando cola).
  - Quem já votou acende `VOTOU` (verde escuro neutro).
  - Em Multi-Controle (até 8 controles), todos votam simultaneamente nos próprios controles.
- **Revelação Aberta (ao final do voto):** Todos os cards viram/acendem **abertamente** em **verde (`APROVOU`)** ou **vermelho (`REJEITOU`)**, com placar no topo (`EQUIPE APROVADA! 5 × 3` ou `EQUIPE REJEITADA!`), para a sala inteira debater e acusar!

### Tela 7 — Turno 3: Execução Secreta da Missão (MissionExecution)
- **Topo/Centro-Superior:** **Todos os convocados da rodada (2 a 5 jogadores)** visíveis ao mesmo tempo em cards verticais grandes lado a lado, com status `SUA VEZ!`, `AGUARDANDO...` ou **`CARTA SELADA`** (**100% secreto**, nunca revela qual carta a pessoa jogou!).
- **Parte Inferior:** **2 cartas verticais grandes lado a lado** sem cursor que entregue a escolha:
  - Esquerda (Azul): **`SUCESSO`** — `(A)`
  - Direita (Vermelho): **`SABOTAR`** — `(B)` *(somente Espiões podem usar)*

### Tela 8 — Turno 4: Embaralhamento e Revelação das Cartas (MissionReveal)
- **Passo A:** Cartas viradas para baixo (`?`) se empilham e embaralham no centro da mesa.
- **Passo B:** Cartas se alinham e viram uma por uma (com suspense extra na última carta decisiva), revelando **`SUCESSO`** (azul) ou **`SABOTAGEM`** (vermelho) + carimbo final `OPERAÇÃO CUMPRIDA` ou `OPERAÇÃO SABOTADA`.

### Tela 9 — Tiro Final do Assassino (Assassination)
- Fundo escurece com vinheta vermelha dramática.
- Cards de todos os jogadores na mesa; uma **mira telescópica vermelha de sniper** acompanha o card selecionado pelo Assassino enquanto ele escolhe quem acredita ser o Comandante.

### Tela 10 — Fim de Jogo (GameOver)
- **Topo:** Emblema gigante da facção vencedora (`A RESISTÊNCIA VENCEU!` ou `OS ESPIÕES VENCERAM!`) + motivo da vitória.
- **Meio:** **3 Troféus "Destaques da Partida"** (*Mais Convocado*, *Mais Desconfiado*, *Mais Confiante*).
- **Base:** Todos os jogadores revelados em cards com foto + emblema e nome do papel secreto de cada um.

### Telas Auxiliares
- **Dossiê de Guerra / Histórico (`Y`):** Tabela limpa por missão mostrando: número (`M1..M5`), foto e nome do Líder, equipe escalada, quem aprovou, quem rejeitou e carimbo final (`CUMPRIDA`, `SABOTADA`, `REJEITADA`).
- **Menu de Pausa (`-`):** 5 botões claros: `CONTINUAR PARTIDA`, `ESQUECI MEU PAPEL (SEGURO)`, `REGRAS E CONFIGURAÇÕES`, `SALVAR E IR AO MENU`, `ENCERRAR PARTIDA` (com confirmação).

---

## 5. Prompts Prontos para Gerar Mockups em Outras IAs

Copie e cole qualquer um dos prompts abaixo junto com este arquivo `.md`:

### Prompt 1 — Tela Principal da Partida (Convocação / Mesa com 8 Jogadores)
> Crie um mockup de interface de videogame AAA de console (Nintendo Switch na TV, 16:9, 1920x1080) para o jogo de dedução social **The Resistance**, usando o briefing acima. Mostre a tela de **Convocação da Equipe (Missão 3)** com 8 jogadores em **cards verticais** (2 fileiras de 4) com retratos ilustrados estilizados, nomes grandes legíveis a 3 metros da TV, cores por jogador, coroa no Líder, 3 cards marcados como `CONVOCADO`, trilha `M1..M5` em cada card, HUD superior tático com placar Resistência 1/3 × Espiões 1/3, 5 medalhões de missão, trilha de rejeições DEFCON (2/5) e rodapé limpo de botões Switch (`A`, `B`, `+`, `Y`). Estética de **Sala de Guerra / Operações Táticas** (grafite, aço escovado, cantoneiras metálicas, azul `#1D9BF0`, vermelho `#DC2626`, ouro `#EAB308`), inspirado em *XCOM*, *Metal Gear Solid*, *League of Legends* e *Mario Party Superstars*. Sem aparência genérica de IA, ultra nítido e intuitivo para iniciantes.

### Prompt 2 — Menu Inicial (Home)
> Crie um mockup de interface de videogame AAA de console (Nintendo Switch na TV, 16:9) para o **Menu Inicial** de **The Resistance** seguindo o briefing acima. Fundo de mesa de comando tática em grafite e aço escovado, relógio `21:30` e Wi-Fi no canto superior direito, título metálico `THE RESISTANCE` no topo com escudo azul e máscara vermelha, e **3 cards verticais grandes lado a lado** (`NOVA PARTIDA`, `REGRAS & CONFIG`, `ATUALIZAÇÕES`) com ilustrações táticas de estúdio, card central elevado com cantoneiras douradas de mira e rodapé limpo estilo Switch.

### Prompt 3 — Execução Secreta da Missão (Todos os Convocados Visíveis)
> Crie um mockup de interface de videogame AAA de console (Nintendo Switch na TV, 16:9) para a tela de **Execução Secreta da Missão** de **The Resistance**. No topo, o HUD tático de placar e missões; no centro superior, **4 cards verticais grandes lado a lado** dos jogadores convocados (2 já com carimbo `CARTA SELADA`, 1 destacado `SUA VEZ!` em ouro, 1 `AGUARDANDO`); na parte inferior, **2 cartas verticais grandes de missão** (`(A) SUCESSO` em azul metálico com escudo e `(B) SABOTAR` em carmesim com detonador) sem cursor destacando qual está escolhida. Estética *Sala de Guerra / XCOM / Metal Gear*, legível a 3 metros da TV.

### Prompt 4 — Tela de Votação Revelada (Todos na Mesa)
> Crie um mockup de interface de videogame AAA de console (Nintendo Switch na TV, 16:9) para a tela de **Revelação dos Votos da Equipe** de **The Resistance**. Banner superior verde `EQUIPE APROVADA! 5 APROVARAM × 3 REJEITARAM`; abaixo, **8 cards verticais** em 2 fileiras de 4, cada um com retrato ilustrado, nome grande legível a 3m da TV e faixa inferior vibrante em verde (`APROVOU`) ou vermelho (`REJEITOU`), destacando visualmente quem está no time convocado. Estética tática *Sala de Guerra / WAR* em grafite e aço escovado.
