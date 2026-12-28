> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# DOCUMENTO MESTRE DE DESIGN E ENGENHARIA: THE RESISTANCE (NINTENDO SWITCH OLED & WEB PROTOTYPE)

## 1. VISÃO GERAL E CONTEXTO DE USO
* **Nome do Jogo:** The Resistance (Edição TV / Party Local).
* **Gênero:** Dedução Social, Blefe e Estratégia em Turnos.
* **Jogadores:** 5 a 10 jogadores (Humanos em Pass-and-Play + Suporte arquitetural futuro para Bots/IA).
* **Plataforma Alvo Final:** Nintendo Switch 1 (com foco visual e técnico no **Nintendo Switch OLED** em modo Dock/TV e Portátil), compilado como aplicativo homebrew nativo em formato **`.nro`** via `devkitPro` + `libnx` + `SDL2`.
* **Fase 1 (Prototipagem):** Aplicação Web **100% offline em HTML5/CSS3/JS** (`index.html`, `style.css`, `game.js`, `rules.json`) simulando rigorosamente a resolução, o visual e os controles do Nintendo Switch na TV.
* **Regra de Ouro de Interação:** O jogo deve funcionar **100% com apenas 1 controle** (1 Joy-Con na horizontal, par de Joy-Con no Grip ou Pro Controller), sem depender da tela sensível ao toque (Touch opcional apenas como redundância no modo portátil, nunca obrigatório, pois o foco é jogar na **TV da sala**).

---

## 2. ESPECIFICAÇÕES TÉCNICAS DO HARDWARE ALVO (NINTENDO SWITCH OLED - MODELO HEG-001)
Para garantir que o jogo pareça um título nativo e não uma adaptação crua de navegador, toda a interface e renderização devem respeitar as especificações reais do Switch 1 / OLED:

* **Processador & GPU:** NVIDIA Custom Tegra X1 (4x ARM Cortex-A57 @ 1.02 GHz, GPU Maxwell 256 núcleos).
* **Memória RAM:** 4 GB LPDDR4 (aprox. 3.2 GB disponíveis para jogos em modo *Title Override* — holding `R` ao abrir um jogo; no modo *Applet* pelo Álbum há restrição severa de memória, portanto o `.nro` deve ser leve, usando menos de 150 MB de RAM).
* **Resolução de Saída:**
  * **Modo TV (Dock — Prioridade Máxima):** `1920x1080` (1080p) ou `1280x720` (720p) com *upscaling* limpo. **Padrão recomendado de projeto:** Canvas lógico fixo em **`1280x720` (16:9)** com *Safe Zone* (margem de segurança de 5% nas bordas para TVs com overscan).
  * **Modo Portátil (Tela OLED 7.0"):** `1280x720` nativo.
* **Vantagem da Tela OLED & TVs Modernas:** Uso estratégico de **True Black (`#05070C`)** e alto contraste para destacar elementos ativos, reduzir fadiga visual na sala e valorizar o brilho das cores de status (Azul Ciano e Vermelho Carmesim).
* **Sistema de Arquivos:** Assets embutidos dentro do próprio `.nro` via **`romfs:/`** (fontes `.ttf`, efeitos sonoros `.ogg`/`.wav` e ícones).

---

## 3. REGRAS COMPLETAS DO JOGO (THE RESISTANCE)

### 3.1. Facções e Condições de Vitória
No início da partida, o sistema sorteia secretamente cada jogador para uma de duas facções:
1. **A Resistência (Maioria — Azul):**
   * Não sabem a identidade de nenhum outro jogador.
   * **Vitória:** Vencer **3 das 5 Missões**.
2. **Os Espiões (Minoria — Vermelho):**
   * Sabem exatamente quem são todos os outros Espiões da partida.
   * **Vitória:** Fazer **3 das 5 Missões falharem** OU forçar **5 rejeições consecutivas de equipe** dentro de uma mesma rodada de missão.

### 3.2. Tabela Oficial de Distribuição e Tamanho das Missões
| Total de Jogadores | Resistência (Azuis) | Espiões (Vermelhos) | Missão 1 | Missão 2 | Missão 3 | Missão 4 | Missão 5 |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **5 Jogadores** | 3 | 2 | 2 | 3 | 2 | 3 | 3 |
| **6 Jogadores** | 4 | 2 | 2 | 3 | 4 | 3 | 4 |
| **7 Jogadores** | 4 | 3 | 2 | 3 | 3 | **4\*** | 4 |
| **8 Jogadores** | 5 | 3 | 3 | 4 | 4 | **5\*** | 5 |
| **9 Jogadores** | 6 | 3 | 3 | 4 | 4 | **5\*** | 5 |
| **10 Jogadores** | 6 | 4 | 3 | 4 | 4 | **5\*** | 5 |

> **`*` Regra Crítica da 4ª Missão (7+ Jogadores):** Em partidas com 7, 8, 9 ou 10 jogadores, a **Missão 4 exige pelo menos 2 cartas de Sabotagem para falhar**. Se houver 0 ou apenas 1 Sabotagem, a Missão 4 é considerada **Sucesso** para a Resistência. Nas demais missões (e em todas as missões de 5 e 6 jogadores), **1 única Sabotagem já falha a missão**.

---

## 4. COREOGRAFIA NA SALA: COMO JOGAR NA TV COM 1 CONTROLE SEM NINGUÉM VER O SEGREDO DO OUTRO

Como todos os primos estarão olhando para a **mesma TV**, a interface foi projetada para alternar rigorosamente entre **Telas Públicas (TV livre para todos olharem)** e **Telas Privadas com Cortina de Segurança (apenas quem segura o controle pode olhar, ou vira o rosto enquanto aperta o botão)**.

### Passo 1: Configuração (`SETUP` — Tela Pública)
* Escolhe-se o número de jogadores (5 a 10) e os nomes (com presets rápidos como *"Jogador 1..10"* ou teclado virtual simples via D-Pad).
* Define-se aleatoriamente o primeiro **Líder** (indicado por uma coroa dourada).

### Passo 2: Distribuição Secreta de Papéis (`ROLE_REVEAL` — Tela Privada com Cortina)
Para que cada um veja seu papel **apenas uma vez** sem vazamentos:
1. **Tela de Cortina (Preta/Bloqueada):** Exibe em letras gigantes no centro da TV:
   > **"PASSE O CONTROLE PARA: [NOME DO JOGADOR]"**
   > *"Todos os outros devem desviar o olhar da TV."*
   > *"Segure `[A]` por 1 segundo para revelar sua identidade."*
   *(Exigir segurar `[A]` por 1 segundo evita cliques acidentais enquanto o controle passa de mão em mão).*
2. **Tela de Identidade (Visível apenas enquanto `[A]` está pressionado ou até apertar `[A]` para ocultar):**
   * **Se Resistência:** Fundo azul escuro, ícone de Escudo Ciano, texto: **"VOCÊ É DA RESISTÊNCIA"** + *"Descubra quem são os espiões e garanta o sucesso das missões."*
   * **Se Espião:** Fundo vermelho escuro, ícone de Máscara/Alerta Vermelho, texto: **"VOCÊ É UM ESPIÃO"** + lista explícita: **"Seus aliados espiões são: [Nome X], [Nome Y]"**.
3. **Trava de Visualização Única:** Assim que o jogador confirma (`[A]`), o status dele muda para `ID_VISTA = true` (não pode voltar atrás para olhar de novo) e a cortina volta imediatamente chamando o próximo jogador.

### Passo 3: Convocação da Equipe (`TEAM_PROPOSAL` — Tela Pública)
* O controle vai para o **Líder da Rodada** (todos podem olhar a TV e debater livremente na sala).
* O Líder usa o `D-Pad` para navegar pelos cards dos jogadores e aperta `[A]` para marcar/desmarcar quem vai para a missão (inclusive a si mesmo, se quiser).
* Um contador no topo mostra: **"Selecione X agentes para a Missão Y (Selecionados: Z/X)"**.
* Quando `Z == X`, o botão **"CONFIRMAR EQUIPE `[+]`"** acende. O Líder aperta `[+]` (ou `[A]` no botão confirmar).

### Passo 4: Votação de Aprovação da Equipe (`TEAM_VOTE` — Híbrido Rápido na Sala)
Existem dois modos selecionáveis nas configurações para máxima agilidade na sala:
* **Modo A — Votação Simultânea na Sala (Recomendado para agilidade):**
  1. A TV faz uma contagem regressiva sonora e visual: **"3... 2... 1... VOTEM AGORA!"**
  2. Todos na sala fazem joinha para cima (**Aprovar**) ou joinha para baixo (**Rejeitar**) ao mesmo tempo.
  3. Quem está com o controle na mão apenas registra o resultado na grade de jogadores da TV (cada jogador começa marcado como `APROVAR` em verde; basta clicar com `[A]` em quem rejeitou para alternar para `REJEITAR` em vermelho) e aperta `[+]` para confirmar.
* **Modo B — Votação Individual Pass-and-Play (Opcional):** Passa o controle um por um para registrar voto secreto antes de revelar todos juntos.

**Regra de Resolução do Voto:**
* **Maioria Aprova (`Aprovar > Rejeitar`):** A equipe é aprovada! O contador de rejeições zera e o jogo vai para o Passo 5.
* **Empate ou Maioria Rejeita (`Rejeitar >= Aprovar`):** A equipe é rejeitada!
  * O marcador de **Rejeições Consecutivas** avança `+1` (de 0 para 1, até 5).
  * A coroa de **Líder passa automaticamente no sentido horário** para o próximo jogador.
  * Volta para o Passo 3 (`TEAM_PROPOSAL`).
  * **Se atingir 5 rejeições seguidas:** Fim de jogo imediato — **Vitória dos Espiões**.

### Passo 5: Execução da Missão (`MISSION_EXECUTION` — Tela Privada Anti-Cola)
Apenas os jogadores **escalados na equipe aprovada** participam desta etapa, um por vez:
1. **Cortina de Segurança:**
   > **"EQUIPE APROVADA! Apenas os agentes escalados votam agora."**
   > **"PASSE O CONTROLE PARA: [NOME DO AGENTE 1]"**
   > *"Todos os outros devem desviar o olhar da TV. Pressione `[A]` para acessar o terminal."*
2. **Terminal de Decisão (Design Anti-Cola Obrigatório):**
   * Na tela aparecem **duas cartas grandes lado a lado** para **TODOS** os jogadores (tanto Resistência quanto Espiões):
     * **Esquerda:** Carta Azul — **SUCESSO**
     * **Direita:** Carta Vermelha — **SABOTAGEM**
   * **Por que mostrar as duas cartas para a Resistência?** Se a Resistência visse só 1 carta e o Espião visse 2, os outros primos na sala perceberiam pelo som dos cliques no D-Pad ou pelo tempo de escolha quem é espião.
   * **Comportamento para a Resistência:** Se o jogador da Resistência tentar selecionar *Sabotagem*, aparece uma mensagem discreta na própria tela privativa: *"Protocolo bloqueado: Membros da Resistência só podem enviar SUCESSO"*, mantendo o cursor funcional sem travar ou emitir sons diferentes.
   * Ao apertar `[A]` na carta escolhida, a tela exige 1 confirmação rápida (`[A]` novamente) e imediatamente fecha a cortina para o próximo agente escalado.

### Passo 6: Revelação da Missão (`MISSION_REVEAL` — Tela Pública com Suspense)
* Todos voltam a olhar para a TV.
* As cartas jogadas na missão são **embaralhadas aleatoriamente** (nunca na ordem em que os jogadores votaram, para preservar o anonimato).
* A TV vira uma carta por vez com intervalo dramático de 1.2 segundos:
  * Carta Azul: **SUCESSO**
  * Carta Vermelha: **SABOTAGEM**
* Ao final, o medalhão da Missão no topo da tela se ilumina em **Azul (Vitória da Resistência)** ou **Vermelho (Vitória dos Espiões)**.
* O **Líder passa para o próximo jogador** e inicia-se a próxima missão (até que um dos lados complete **3 vitórias**).

---

## 5. DIREÇÃO DE ARTE E LAYOUT VISUAL (1280x720 — OLED TV UI)

### 5.1. Paleta de Cores (Otimizada para Contraste OLED)
* **Background Base:** `#05070C` (Preto profundo OLED)
* **Cards / Superfícies:** `#111827` com borda `2px solid #1F2937`
* **Destaque Foco do Controle (Cursor):** `#FACC15` (Amarelo Ouro brilhante com leve glow externo — fundamental para saber onde o cursor está à distância na TV)
* **Resistência / Sucesso:** `#0EA5E9` (Azul Ciano elétrico)
* **Espiões / Sabotagem:** `#EF4444` (Vermelho intenso)
* **Aprovar / Confirmar:** `#22C55E` (Verde esmeralda)
* **Texto Principal:** `#F9FAFB` | **Texto Secundário:** `#9CA3AF`

### 5.2. Arquitetura da Tela Principal (HUD)
1. **Cabeçalho Superior (Altura: 140px):**
   * **5 Medalhões de Missão (Centro):** Círculos grandes (`90px`) conectados por uma linha. Dentro de cada círculo: o número de agentes exigidos (ex.: `2`, `3`, `2`, `3`, `3`). Se 7+ jogadores, o 4º círculo exibe uma tag superior `"2 SABOTAGENS"`.
   * **Trilha de Rejeições (Abaixo dos medalhões):** 5 indicadores em formato de losango/círculo pequeno (`1/5` a `5/5`), sendo o 5º marcado com um ícone de caveira/alerta vermelho.
   * **Placar Geral (Canto Superior Esquerdo e Direito):** `RESISTÊNCIA [0] x [0] ESPIÕES`.
2. **Área Central (Altura: 480px):**
   * **Grid de Jogadores (2 linhas de até 5 cards):** Cada card mostra:
     * Avatar geométrico colorido com a inicial do jogador.
     * Nome em fonte grande (`24px` negrito, legível a 3 metros da TV).
     * **Coroa Dourada** no topo do card do Líder atual.
     * **Selo de Escalação** ("NA MISSÃO") quando selecionado pelo Líder.
     * **Ícone do Último Voto** (pequeno badge verde `✓` ou vermelho `✕` mostrando como ele votou na última equipe — vital para dedução).
3. **Barra Inferior de Controles (Altura: 80px — Estilo Nintendo Switch):**
   * Ícones nativos estilo botões do Switch indicando as ações disponíveis no momento:
     * `(D-Pad) Mover` | `(A) Selecionar` | `(B) Voltar` | `(Y) Histórico de Rodadas` | `(+) Menu / Regras`

### 5.3. Tela de Histórico de Dedução (`[Y]`)
* Overlay semi-transparente exibindo uma tabela limpa de todas as missões anteriores:
  * **Colunas:** Missão # | Líder | Equipe Escalada | Quem Aprovou (`✓`) | Quem Rejeitou (`✕`) | Resultado (Sucesso/Falhas).

---

## 6. ARQUITETURA PREPARADA PARA BOTS / IA (LONGO PRAZO)
Para permitir no futuro jogar sozinho ou completar mesas com menos de 5 primos presentes, o código deve separar **Jogador Humano** de **Controlador de Decisão (`PlayerController`)**:

* **Interface `PlayerController`:**
  * `proposeTeam(gameState)` -> Retorna array de IDs.
  * `voteTeam(gameState)` -> Retorna `APPROVE` ou `REJECT`.
  * `executeMission(gameState)` -> Retorna `SUCCESS` ou `FAIL`.
* **Lógica Base dos Bots (Heurística de Dedução):**
  * **Bot Resistência:**
    * Mantém uma matriz de suspeita (`suspicionScore` de `0.0` a `1.0`) para cada jogador.
    * Se uma missão falha com `N` agentes, aumenta a suspeita de todos os participantes daquela missão proporcionalmente (`1 / N`).
    * Nunca vota para aprovar equipes que contenham jogadores com suspeita acima do limiar, e sempre joga `SUCCESS`.
  * **Bot Espião:**
    * Conhece os outros espiões.
    * **Regra de Furtividade:** Na Missão 1, tem 50% de chance de jogar `SUCCESS` para ganhar confiança; se houver 2 espiões na mesma missão, coordena para apenas 1 sabotar (evitando que 2 sabotagens entreguem ambos).
    * Vota `APPROVE` se houver pelo menos 1 espião na equipe proposta e `REJECT` se a equipe for 100% Resistência (exceto na 4ª rejeição consecutiva, onde vota `REJECT` para tentar forçar a 5ª rejeição e vencer).

---

## 7. MAPEAMENTO DE CONTROLES (WEB PROTOTYPE ↔ NINTENDO SWITCH `.nro`)

| Função | Teclado (Protótipo HTML) | Switch (1 Controle — `libnx`) |
| :--- | :--- | :--- |
| Navegar no Grid / Cartas | `Setas` ou `W A S D` | `HidNpadButton_AnyLeft/Right/Up/Down` |
| Confirmar / Selecionar | `Enter` ou `Espaço` | `HidNpadButton_A` |
| Cancelar / Desmarcar | `Backspace` ou `Esc` | `HidNpadButton_B` |
| Abrir Histórico de Votos | `H` ou `Tab` | `HidNpadButton_Y` |
| Avançar Fase / Confirmar Equipe | `Shift` ou `E` | `HidNpadButton_Plus` (`+`) |
| Menu de Pausa / Regras | `P` | `HidNpadButton_Minus` (`-`) |

---

## 8. PROMPT DE EXECUÇÃO PARA O ANTIGRAVITY (FASE 1 — PROTÓTIPO HTML OFFLINE)
> **Instrução para o Antigravity:**
> Com base integralmente nesta especificação (`THE_RESISTANCE_SWITCH_MASTER.md`), crie a **Fase 1** do projeto: um protótipo **100% offline em HTML5, CSS3 e JavaScript puro** (`index.html`, `style.css`, `game.js`, `rules.json`), sem dependências externas.
>
> **Requisitos obrigatórios da entrega:**
> 1. **Viewport estilo Switch TV:** Container centralizado em **1280x720** com escala automática para caber na tela do PC, usando a paleta **OLED Dark Mode** definida na Seção 5.
> 2. **Navegação 100% por Teclado (simulando 1 controle de Switch):** Foco visual claro (`#FACC15`) em todos os elementos interativos, barra inferior com ícones de botões `(A)`, `(B)`, `(Y)`, `(+)`, e suporte a mouse apenas como auxiliar.
> 3. **Fluxo Completo e Fiel:** Implemente todas as fases (`SETUP`, `ROLE_REVEAL` com segurar botão para revelar e trava de visualização única, `TEAM_PROPOSAL`, `TEAM_VOTE` rápido na sala, `MISSION_EXECUTION` com cartas anti-cola e `MISSION_REVEAL` com suspense e embaralhamento), respeitando a tabela de 5 a 10 jogadores e a regra de **2 sabotagens na Missão 4** para 7+ jogadores.
> 4. **Código Modular para Portabilidade:** Mantenha toda a máquina de estados, regras e interface `PlayerController` (preparada para futuros Bots) em `game.js` desacoplada da manipulação de HTML/CSS, facilitando a futura tradução direta para C++ / SDL2 (`devkitPro` + `libnx`) no Nintendo Switch.
