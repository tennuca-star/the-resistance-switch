> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Mapa Mental de Assets, Possibilidades e Direção de Arte — The Resistance (Switch)

Este documento é o seu **estudo completo e painel de filtros** para decidir, com calma e clareza, **o que vale a pena gerar por Inteligência Artificial**, **o que fica melhor desenhado via código C++ (SDL2)** e **todas as possibilidades reais de uma partida (de 5 a 10 jogadores)**.

---

## 1. A Regra de Ouro: Como Filtrar o que Gerar por IA?

Quando você olha uma tela de jogo, nem tudo precisa (nem deve) virar imagem gerada por IA. Use este filtro de **3 camadas**:

| Camada | O que entra aqui? | Por que fazer assim? |
| :--- | :--- | :--- |
| **1. SEMPRE gerar/curar por IA (Alto Impacto Visual)** | Retratos dos 10 personagens, 3–5 planos de fundo (16:9), brasões das facções/papéis, arte das cartas (`SUCESSO`, `SABOTAR`, verso) e artes dos 4 cards da Home. | São os elementos que dão **alma e identidade de jogo de estúdio** (e tiram 100% a "cara de app simples"). |
| **2. OPCIONAL por IA (Textura / Moldura)** | Banner de fundo atrás dos personagens, textura metálica de painel, carimbo `CARTA SELADA`, ícones de troféu, ícone do Switch (`icon.jpg`). | Deixa ainda mais cinematográfico, mas precisa ser limpo/escuro para não atrapalhar a leitura a 3m da TV. |
| **3. NUNCA gerar por IA (Fica melhor em C++ / SDL2)** | Textos, nomes dos jogadores, placar `0/3`, medalhões `M1..M5`, switches `LIGADO/DESLIGADO`, setas/botões `(A)(B)(X)(Y)`, borda dourada pulsante, cronômetro e barra DEFCON. | Precisam mudar em tempo real a **60 fps** sem borrar, além de economizar memória RAM do Switch. |

> **Dica prática para testar uma ideia:** antes de gerar um asset, pergunte: *"Isso tem texto variável ou muda de cor/estado toda hora?"* Se sim → **C++**. Se é uma ilustração fixa que dá atmosfera → **IA**.

---

## 2. Mapa Mental Visual (Todas as Camadas do Jogo)

```mermaid
flowchart LR
    ROOT["THE RESISTANCE<br/>Direção Visual & Assets"]

    ROOT --> CEN["1. CENÁRIOS<br/>(Planos de Fundo 1280x720)"]
    ROOT --> PER["2. PERSONAGENS<br/>(10 Retratos + Banner)"]
    ROOT --> BRA["3. BRASÕES & CARTAS<br/>(Emblemas PNG)"]
    ROOT --> UI["4. IDENTIDADE UI<br/>(Fontes + Cores)"]
    ROOT --> POS["5. POSSIBILIDADES<br/>(5 a 10 Jogadores)"]

    CEN --> C1["Mesa Tática<br/>(Home, Setup, Convocação)"]
    CEN --> C2["Sala de Comando 3D<br/>(Missão, Revelação, Vitória Azul)"]
    CEN --> C3["Alerta Vermelho<br/>(Tiro Final, Vitória Espião)"]
    CEN --> C4["Opcional: Fundo Noite /<br/>Fundo Vitória Azul"]

    PER --> P1["10 Retratos Retangulares<br/>(portrait_0..9)"]
    PER --> P2["10 Avatares Circulares<br/>(agent_0..9)"]
    PER --> P3["Banner atrás do Personagem<br/>(Cor da facção / textura)"]

    BRA --> B1["Facções (2)<br/>Resistência / Espião"]
    BRA --> B2["Papéis Especiais (6)<br/>Comandante, Guarda-Costas,<br/>Assassino, Falso Cmd,<br/>Infiltrado, Espião Cego"]
    BRA --> B3["Ação & Cartas (4+)<br/>Sucesso, Sabotagem,<br/>Coroa Líder, Alerta/Verso"]

    UI --> U1["Fontes (.ttf)<br/>Display / Body Bold / Body"]
    UI --> U2["Paleta de Cores<br/>Grafite, Azul, Carmesim,<br/>Ouro, Verde"]

    POS --> M5["5 a 6 Jogadores<br/>Grade 3+2 / 3+3"]
    POS --> M7["7 a 8 Jogadores<br/>Grade 4+3 / 4+4<br/>(M4 exige 2 sabotagens)"]
    POS --> M9["9 a 10 Jogadores<br/>Grade 5+4 / 5+5<br/>(M4 exige 2 sabotagens)"]
```

---

## 3. Estudo de Todas as Possibilidades da Partida (5 a 10 Jogadores)

Para planejar bem os assets e os layouts, aqui está **tudo que pode acontecer na tela** dependendo do número de pessoas na sala:

### 3.1. Tabela Oficial por Número de Jogadores

| Jogadores | Resistência (Azul) | Espiões (Vermelho) | Equipe por Missão (M1–M5) | Regra Especial M4 | Grade na TV (Convocação/Voto) | Fileira no Fim de Jogo |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **5** | 3 | 2 | `2 - 3 - 2 - 3 - 3` | 1 sabotagem | `3` em cima + `2` embaixo | 1 fileira (5 cards altos) |
| **6** | 4 | 2 | `2 - 3 - 4 - 3 - 4` | 1 sabotagem | `3` em cima + `3` embaixo | 1 fileira (6 cards altos) |
| **7** | 4 | 3 | `2 - 3 - 3 - 4* - 4` | **2 sabotagens!** | `4` em cima + `3` embaixo | 2 fileiras compactas (`4+3`) |
| **8** | 5 | 3 | `3 - 4 - 4 - 5* - 5` | **2 sabotagens!** | `4` em cima + `4` embaixo | 2 fileiras compactas (`4+4`) |
| **9** | 6 | 3 | `3 - 4 - 4 - 5* - 5` | **2 sabotagens!** | `5` em cima + `4` embaixo | 2 fileiras compactas (`5+4`) |
| **10** | 6 | 4 | `3 - 4 - 4 - 5* - 5` | **2 sabotagens!** | `5` em cima + `5` embaixo | 2 fileiras compactas (`5+5`) |

> **Impacto no design dos assets:** como em **9 e 10 jogadores** cabem 5 cards por linha (`204×216 px`), os retratos dos personagens precisam ter o **rosto bem centralizado e grande** (close-up do peito para cima), para continuar super reconhecível a 3 metros de distância!

### 3.2. Todas as Combinações de Papéis Possíveis

| Modo | Papéis Possíveis na Mesa | O que muda na tela secreta (Foto 6)? |
| :--- | :--- | :--- |
| **Clássico** | Apenas `Agente da Resistência` + `Espião` | Resistência vê só o próprio card (centralizado); Espiões veem o painel lateral direito com os outros espiões. |
| **Completo (Configurável)** | Liga/desliga livremente no Setup: **Comandante**, **Guarda-Costas**, **Assassino**, **Falso Comandante**, **Infiltrado** e **Espião Cego** | • **Comandante** vê painel lateral com espiões (menos Infiltrado)<br>• **Guarda-Costas** vê painel lateral com Comandante + Falso Comandante (sem saber qual é qual)<br>• **Espiões** veem outros espiões (menos Espião Cego)<br>• **Espião Cego** não vê ninguém (card centralizado) |

### 3.3. Todas as Fases e Estados Especiais que Exigem Visual Próprio

1. **Abertura / Home (Menu Principal):** 3 cards (ou 4 quando existe partida salva `CONTINUAR`).
2. **Setup da Partida:** Aba 1 (nº de jogadores, modo, papéis especiais, cronômetro, estilo de votação) + Aba 2 (nomes, cores, retratos, Bot CPU).
3. **Resumo da Operação:** Conferência rápida de quantos Azuis x Vermelhos antes da 1ª carta.
4. **Revelação Secreta de Papéis:** Cortina de privacidade ("Passe o controle para X") → Virada 3D do dossiê + painel de aliados → (opcional) Fase da Noite guiada.
5. **Convocação da Equipe:** Líder escolhe de **2 a 5 agentes**; opcionalmente com cronômetro de debate pulsando nos últimos 10s.
6. **Votação de Equipe (3 modos):**
   - *Na Sala (Joinha ao Vivo):* contagem `3, 2, 1, VOTEM!` + marcação de quem rejeitou.
   - *Na Mesa (1 Controle):* todos os cards na tela, voto discreto e revelação aberta simultânea.
   - *Multi-Controle (2 a 8 controles / Duplas):* todos votam ao mesmo tempo.
   - **Banner de Resultado:** `EQUIPE APROVADA!` (verde) ou `EQUIPE REJEITADA!` (vermelho + trilha DEFCON `1/5` até `5/5`).
7. **Execução Secreta da Missão:** **2 a 5 cards** de convocados com carimbo `CARTA SELADA` + 2 cartas grandes embaixo (`SUCESSO` e `SABOTAR`).
8. **Embaralhamento & Revelação:** **2 a 5 cartas** girando na mesa → virada 3D uma por uma → câmera lenta na última carta → tela treme + som de explosão se houver sabotagem!
9. **Tiro Final do Assassino (se Resistência fizer 3 pontos no Modo Completo):** fundo Alerta Vermelho, batimento cardíaco e mira sniper `ALVO MARCADO — COMANDANTE?`.
10. **Fim de Jogo (5 motivos possíveis):**
    - 3 missões cumpridas (Vitória Azul)
    - Assassino errou o tiro (Vitória Azul)
    - 3 missões sabotadas (Vitória Vermelha)
    - Assassino acertou o Comandante (Vitória Vermelha)
    - 5 rejeições seguidas / DEFCON 5 (Vitória Vermelha)
    - Exibe **3 troféus** (`MAIS CONVOCADO`, `MAIS DESCONFIADO`, `MAIS CONFIANTE`) + revelação de todos os papéis.
11. **Overlays (Sobrepostos):** Dossiê/Histórico (`Y`), Pausa (`-`), Esqueci meu Papel, Tutorial 30s (`X`), Teste de Controles e Atualização Wi-Fi.

---

## 4. Catálogo Completo de Assets (Marque o que Você Quer Gerar!)

Use as caixinhas abaixo para escolher o destino de cada asset. Você pode copiar os itens que marcar e me dizer direto no chat!

### A. Planos de Fundo (`native/romfs/backgrounds/` — `1280×720` PNG)

| # | Arquivo no Jogo | Onde Aparece | Status Atual (v0.8.0) | Seu Filtro |
| :-: | :--- | :--- | :--- | :--- |
| **BG-1** | `bg_tactical.png` | Home, Setup, Regras, Convocação, Votação, Revelação de Papel | Mesa tática escura com radar (extraído da Foto 9) | `[ ] Manter` `[ ] Gerar novo por IA` |
| **BG-2** | `bg_warroom.png` | Execução Secreta, Revelação das Cartas, Vitória da Resistência | Sala de comando 3D azul (extraído da Foto 11) | `[ ] Manter` `[ ] Gerar novo por IA` |
| **BG-3** | `bg_red_alert.png` | Tiro Final do Assassino e Vitória dos Espiões | Sala 3D em alerta vermelho carmesim | `[ ] Manter` `[ ] Gerar novo por IA` |
| **BG-4** | *(Novo opcional)* `bg_title_hero.png` | Fundo exclusivo da Tela Inicial (Home) | Usa `bg_tactical.png` | `[ ] Não usar` `[ ] Gerar por IA` |
| **BG-5** | *(Novo opcional)* `bg_victory_blue.png` | Fundo exclusivo da Vitória da Resistência (luzes azuis/douradas) | Usa `bg_warroom.png` | `[ ] Não usar` `[ ] Gerar por IA` |
| **BG-6** | *(Novo opcional)* `bg_night.png` | Fase da Noite / Cortina de Privacidade (clima noturno/sigilo) | Usa `bg_tactical.png` | `[ ] Não usar` `[ ] Gerar por IA` |

> **Regra para gerar fundos por IA:** sempre peça **"dark moody tactical background, low contrast center, vignette edges, no text, no characters, 16:9 widescreen"** — se o fundo for muito claro ou cheio de detalhes no meio, os cards dos jogadores somem na TV.

---

### B. Banners de Cena & Molduras (`native/romfs/sprites/`)

| # | Arquivo no Jogo | Tamanho | Onde Aparece | Seu Filtro |
| :-: | :--- | :---: | :--- | :--- |
| **BN-1** | `home_rules.png` | `340×260` | Card **REGRAS** no Menu Inicial (caderno/dossiê tático) | `[ ] Manter` `[ ] Gerar novo por IA` |
| **BN-2** | `home_play.png` | `340×260` | Card **NOVA PARTIDA** no Menu Inicial (mesa de guerra/mapa) | `[ ] Manter` `[ ] Gerar novo por IA` |
| **BN-3** | `home_continue.png` | `340×260` | Card **CONTINUAR** no Menu Inicial (monitor de operação ativa) | `[ ] Manter` `[ ] Gerar novo por IA` |
| **BN-4** | `home_updates.png` | `340×260` | Card **ATUALIZAR** no Menu Inicial (antena/satélite tático) | `[ ] Manter` `[ ] Gerar novo por IA` |
| **BN-5** | *(Novo opcional)* `banner_behind_blue.png` | `220×240` | **Banner atrás dos personagens** da Resistência (bandeira/textura azul) | `[ ] Deixar em C++` `[ ] Gerar por IA` |
| **BN-6** | *(Novo opcional)* `banner_behind_red.png` | `220×240` | **Banner atrás dos personagens** Espiões (textura carmesim/alerta) | `[ ] Deixar em C++` `[ ] Gerar por IA` |
| **BN-7** | *(Novo opcional)* `banner_behind_gold.png` | `220×240` | **Banner atrás do Líder / Focado** (brilho dourado tático) | `[ ] Deixar em C++` `[ ] Gerar por IA` |
| **BN-8** | `icon.jpg` (Switch Home) | `256×256` | Ícone do jogo no menu do Nintendo Switch (hbmenu/Sphaira) | `[ ] Manter` `[ ] Gerar novo por IA` |

---

### C. Personagens / Retratos dos 10 Agentes (`portrait_0..9.png` — `220×240` + `agent_0..9.png`)

Hoje o jogo suporta **10 perfis visuais** (que os jogadores escolhem com `(-)` no Setup). Para ficar parecendo um jogo comercial (tipo *Valorant*, *XCOM* ou *Overwatch*), o segredo é **gerar os 10 no mesmo estilo visual e com a mesma iluminação**!

| Slot | Arquétipo Sugerido | Estilo Visual / Detalhe Marcante | Seu Filtro |
| :-: | :--- | :--- | :--- |
| **P0** | Comandante Veterano | Jaqueta tática azul-marinho, rádio no ombro, expressão firme | `[ ] Manter` `[ ] Gerar novo` |
| **P1** | Estrategista / Hacker | Óculos táticos/visor sutil, fone de comunicação, olhar analítico | `[ ] Manter` `[ ] Gerar novo` |
| **P2** | Agente de Campo (Mulher) | Colete tático escuro, cabelo preso, iluminação lateral azul | `[ ] Manter` `[ ] Gerar novo` |
| **P3** | Especialista em Demolição | Casaco militar pesado, cicatriz discreta, postura confiante | `[ ] Manter` `[ ] Gerar novo` |
| **P4** | Infiltradora / Espiã | Gola alta escura, meio rosto na sombra, olhar misterioso | `[ ] Manter` `[ ] Gerar novo` |
| **P5** | Sniper / Reconhecimento | Capuz tático ou gorro, binóculo/mira no pescoço | `[ ] Manter` `[ ] Gerar novo` |
| **P6** | Diplomata / Negociador | Terno escuro com broche militar, sorriso enigmático | `[ ] Manter` `[ ] Gerar novo` |
| **P7** | Piloto / Operações Especiais | Jaqueta de aviador tática, headset no pescoço | `[ ] Manter` `[ ] Gerar novo` |
| **P8** | Engenheira de Comunicações | Tablet/luvas táticas, iluminação quente/âmbar | `[ ] Manter` `[ ] Gerar novo` |
| **P9** | Agente Fantasma (Sombra) | Máscara tática / balaclava estilizada, olhar intenso | `[ ] Manter` `[ ] Gerar novo` |

> **Dica de estilo (escolha 1 só para os 10):**
> - `[ ]` **Realista Cinematográfico** (estilo *Call of Duty / Rainbow Six*)
> - `[ ]` **Semi-realista Pintado** (estilo *Arcane / Valorant / LoL* — super legível na TV!)
> - `[ ]` **Comic Tático / Noir** (estilo *Metal Gear / Archer*)
> - `[ ]` **Futurista Cyberpunk** (neons sutis azul e vermelho)

---

### D. Brasões, Emblemas & Cartas (`native/romfs/sprites/` — `256×256` PNG transparente)

| # | Arquivo no Jogo | O que Representa | Onde Aparece | Seu Filtro |
| :-: | :--- | :--- | :--- | :--- |
| **EM-1** | `resistance_shield.png` | **Brasão da Resistência** (Escudo Azul + Estrela/Punho) | HUD topo esquerdo, Dossiê, Vitória Azul | `[ ] Manter` `[ ] Gerar novo` |
| **EM-2** | `spy_mask.png` | **Brasão dos Espiões** (Máscara/Caveira/Adaga Carmesim) | HUD topo direito, Dossiê, Vitória Espião | `[ ] Manter` `[ ] Gerar novo` |
| **EM-3** | `leader_crown.png` | **Coroa / Insígnia do Líder** (Ouro metálico) | Flutua sobre o card do Líder + Troféus | `[ ] Manter` `[ ] Gerar novo` |
| **EM-4** | `card_success.png` | **Carta SUCESSO** (Escudo luminoso azul / check tático) | Execução Secreta + Revelação de Missão | `[ ] Manter` `[ ] Gerar novo` |
| **EM-5** | `card_sabotage.png` | **Carta SABOTAGEM** (Explosão/engrenagem quebrada vermelha) | Execução Secreta + Revelação de Missão | `[ ] Manter` `[ ] Gerar novo` |
| **EM-6** | `commander_star.png` | **Brasão Comandante** (Estrela dourada/azul) | Setup, Dossiê, Fim de Jogo | `[ ] Manter` `[ ] Gerar novo` |
| **EM-7** | `bodyguard_shield.png` | **Brasão Guarda-Costas** (Escudo duplo reforçado) | Setup, Dossiê, Fim de Jogo | `[ ] Manter` `[ ] Gerar novo` |
| **EM-8** | `assassin_crosshair.png` | **Brasão Assassino** (Mira sniper vermelha) | Setup, Dossiê, Tiro Final, Fim de Jogo | `[ ] Manter` `[ ] Gerar novo` |
| **EM-9** | `false_commander.png` | **Brasão Falso Comandante** (Estrela rachada vermelha/roxa) | Setup, Dossiê, Fim de Jogo | `[ ] Manter` `[ ] Gerar novo` |
| **EM-10** | `deep_cover.png` | **Brasão Infiltrado** (Sombra/olho oculto + verso de carta) | Setup, Dossiê, Embaralhamento | `[ ] Manter` `[ ] Gerar novo` |
| **EM-11** | `blind_spy.png` | **Brasão Espião Cego** (Olho vendado/riscado) | Setup, Dossiê, Fim de Jogo | `[ ] Manter` `[ ] Gerar novo` |
| **EM-12** | `skull_alert.png` | **Ícone Alerta / DEFCON 5** (Caveira tática) | Aviso crítico / Rejeições | `[ ] Manter` `[ ] Gerar novo` |
| **EM-13** | *(Novo opcional)* `card_back.png` | **Verso exclusivo das Cartas de Missão** (em vez de `deep_cover`) | Animação de embaralhamento na mesa | `[ ] Não usar` `[ ] Gerar por IA` |
| **EM-14** | *(Novo opcional)* `trophy_gold.png` | **Troféu dedicado** (em vez da coroa nos 3 destaques finais) | Tela de Fim de Jogo | `[ ] Não usar` `[ ] Gerar por IA` |

---

### E. Tipografia (Fontes `.ttf` em `native/romfs/fonts/`)

O jogo usa **3 arquivos de fonte**. Todas precisam ter **acentos completos em Português (`Á, É, Í, Ó, Ú, Ã, Õ, Ç`)** e leitura fácil a 3m+ da TV:

| Slot | Arquivo | Função no Jogo | Opções Gratuitas Recomendadas (Google Fonts) |
| :--- | :--- | :--- | :--- |
| **Display (Títulos)** | `display.ttf` | Banners, placar `0/3`, nomes nos cards, `EQUIPE APROVADA!` | `[ ]` **Oswald / Bebas Neue** (militar condensada — padrão atual)<br>`[ ]` **Teko Bold** (tática quadrada estilo *Call of Duty*)<br>`[ ]` **Rajdhani Bold** (sci-fi tático estilo *Valorant/Rainbow Six*)<br>`[ ]` **Barlow Condensed ExtraBold** (moderna e super limpa) |
| **Body Bold (UI)** | `body-bold.ttf` | Botões, selos (`LÍDER`, `NA EQUIPE`), rodapé, switches | `[ ]` **Inter / Noto Sans Bold** (clássica ultra-legível)<br>`[ ]` **Chakra Petch Bold** (geométrica tática)<br>`[ ]` **Montserrat Bold** (ar de console AAA) |
| **Body (Textos)** | `body.ttf` | Regras, descrição dos papéis, tutorial, dossiê | `[ ]` **Inter / Noto Sans Regular** (melhor leitura na TV)<br>`[ ]` **Barlow Medium** (combina com Barlow Condensed) |

---

### F. Paleta de Cores (Tokens Visuais)

Em vez de escolher 50 cores soltas, o jogo inteiro obedece a **6 cores-chave** (trocando essas 6, toda a atmosfera muda junto):

| Papel da Cor | Atual (`Sala de Guerra`) | Alternativa 1 (`Ops Noturna / Cyber`) | Alternativa 2 (`Guerra Fria / Vintage`) |
| :--- | :--- | :--- | :--- |
| **Fundo / Mesa** | `#0F141B` (Grafite Aço) | `#080B14` (Azul Abissal) | `#171614` (Carvão Militar) |
| **Painel / Card** | `#1B2330` (Aço Escuro) | `#111827` (Ardósia) | `#24211D` (Oliva Escuro) |
| **Resistência (Azul)** | `#1D9BF0` (Azul Tático) | `#06B6D4` (Ciano Neon) | `#3B82F6` (Azul Real) |
| **Espiões (Vermelho)** | `#DC2626` (Carmesim) | `#F43F5E` (Rosa-Vermelho) | `#B91C1C` (Sangue Escuro) |
| **Foco / Líder (Ouro)** | `#EAB308` (Ouro Militar) | `#FACC15` (Amarelo Laser) | `#D97706` (Bronze/Âmbar) |
| **Aprovado / Selado** | `#22C55E` (Verde Tático) | `#10B981` (Esmeralda) | `#65A30D` (Verde Militar) |

---

## 5. Como Usar Este Estudo na Prática (Passo a Passo)

Para você não se perder com tantas opções, faça assim:

1. **Escolha primeiro o "Pacote de Estilo" (1 minuto):**
   - Qual estética geral? *(Ex: Sala de Guerra realista, Semi-realista estilo Valorant/Arcane, ou Sci-Fi tático).*
   - Qual fonte de títulos? *(Ex: `Rajdhani Bold` ou `Teko Bold`).*
   - Qual paleta? *(Ex: manter a atual `Sala de Guerra`).*
2. **Filtre só os grupos que você quer turbinar agora (não precisa trocar tudo de uma vez!):**
   - *Exemplo de filtro focado:* **"Quero gerar por IA só os 10 personagens novos + os 2 brasões principais + 1 verso de carta; o resto pode manter o da v0.8.0."**
3. **Se você mesmo for gerar imagens em outra IA (Gemini, Midjourney, ChatGPT):**
   - Me diga quais itens você marcou e eu gero os **prompts prontos em inglês** (com o mesmo estilo visual travado para todas as imagens combinarem entre si!).
   - Quando você mandar as imagens aqui, eu recorto/redimensiono no tamanho exato (`1280×720`, `220×240`, `256×256`), removo fundo quando for brasão, coloco no `romfs/` e compilo a nova versão pro Switch!

---

## 6. Simulações de Previews (O que Acontece na TV vs. Controle vs. Bastidores)

Mesmo em `.md`, dá para simular cada cena importante mostrando **exatamente o que aparece na TV**, **o que o jogador aperta no controle** e **o que o jogo faz nos bastidores (mecânicas anti-entrega)**.

### Simulação 1 — Round 1: Execução Secreta da Missão (Mecânica Anti-Entrega!)

**Situação:** 5 jogadores na sala. Alex (Líder) convocou **Alex** (Resistência) e **Bia** (Espiã) para a Missão 1.

```text
+----------------------------------------------------------------------+
| [RESISTÊNCIA 0/3]    (M1*) (M2) (M3) (M4) (M5)         [ESPIÕES 0/3] |
+----------------------------------------------------------------------+
|                EXECUÇÃO SECRETA — MISSÃO 1 (2 AGENTES)               |
|                                                                      |
|        +-------------------+            +-------------------+        |
|        |  [Retrato Alex]   |            |   [Retrato Bia]   |        |
|        |   (brilho sutil)  |            |                   |        |
|        |       ALEX        |            |        BIA        |        |
|        |   >> SUA VEZ <<   |            |   aguardando...   |        |
|        +-------------------+            +-------------------+        |
|                                                                      |
|   +-----------------------------+  +-----------------------------+   |
|   |   [Escudo Azul]    (A)      |  |   [Explosão Verm.]  (B)     |   |
|   |         SUCESSO             |  |         SABOTAR             |   |
|   |      Apoiar a missão        |  |     Fracassar a missão      |   |
|   +-----------------------------+  +-----------------------------+   |
+----------------------------------------------------------------------+
```

**O que acontece nos bastidores (REGRA ANTI-ENTREGA):**

| Quem está com o controle | O que vê na TV | Se apertar `(A)` | Se apertar `(B)` |
| :--- | :--- | :--- | :--- |
| **Alex (Resistência)** | As **2 cartas iguais** (`SUCESSO` e `SABOTAR`), sem nenhuma diferença visual | Grava **`SUCESSO`**, toca som neutro, vibra 1 pulso curto, carimba **`CARTA SELADA`** | **NÃO mostra erro nem toast!** Converte silenciosamente para **`SUCESSO`**, toca o **mesmo som neutro**, vibra o **mesmo pulso curto** e carimba **`CARTA SELADA`**. Ninguém na sala descobre que Alex é Resistência! |
| **Bia (Espiã)** | Exatamente as **mesmas 2 cartas** | Grava **`SUCESSO`** (blefe!), mesmo som, mesma vibração, **`CARTA SELADA`** | Grava **`SABOTAGEM`**, mesmo som, mesma vibração, **`CARTA SELADA`** |

> **Por que isso é genial na sala:** na versão anterior (`v0.8.0`), se um jogador da Resistência apertava `(B)` sem querer (ou testando), aparecia uma mensagem de erro na TV entregando para todo mundo que ele era Azul! Com essa mecânica, **todo botão apertado tem exatamente o mesmo comportamento externo**, mantendo 100% do sigilo e da tensão.

---

### Simulação 2 — Novo Sistema de Foco / Seleção (Adeus Barra Amarela!)

Na `v0.8.0`, o destaque de seleção usa uma barra/brilho amarelo chapado que fica visualmente pesado na TV. Aqui estão **3 opções modernas de console AAA** para você escolher qual prefere:

```text
OPÇÃO A — "Console Moderno" (Estilo PS5 / Valorant) [RECOMENDADA]
  + - - - - - - - - - - - +   <- Card sobe 6px suavemente + borda fina 2px branca/ciano
  | [┌]               [┐] |   <- 4 cantoneiras táticas finas nos cantos (respiram devagar)
  |     [Retrato HD]      |   <- Imagem fica 100% iluminada (cards não focados ficam 15% mais escuros)
  |        MARIA          |
  | [└]               [┘] |   <- Sombra suave embaixo (profundidade real, ZERO barra amarela!)
  + - - - - - - - - - - - +

OPÇÃO B — "Dossiê Militar" (Estilo Call of Duty / Rainbow Six)
  |=======================|   <- Filete fino de 3px no topo (branco ou azul tático)
  | >  NOVA PARTIDA       |   <- Seta minimalista `>` + texto aumenta levemente de brilho
  |    5 a 10 jogadores   |   <- Fundo vidro escuro translúcido (sem bloco amarelo!)
  |=======================|

OPÇÃO C — "Holograma Tático" (Estilo XCOM / Overwatch)
  ┌───────────────────────┐   <- Borda chanfrada ciano/prata com reflexo diagonal sutil
  │    [Retrato HD]       │
  │      JOÃO             │
  └───────────────────────┘
```

---

### Simulação 3 — Menu de Pausa Redesenhado (Overlay Tático de Console)

Em vez de uma caixa simples com botões amarelos empilhados, o Menu de Pausa vira um **painel lateral/central em vidro escuro (`glassmorphism`)** mantendo a mesa desfocada/escurecida ao fundo:

```text
+----------------------------------------------------------------------+
|  (Mesa da partida escurecida a 80% ao fundo)                         |
|                                                                      |
|   +--------------------------+    +------------------------------+   |
|   |  OPERAÇÃO EM ANDAMENTO   |    |  STATUS DA MESA              |   |
|   |  Missão 2 • Rodada 1     |    |  Resistência: 1  | Espiões: 0|   |
|   |--------------------------|    |  Rejeições: 1/5  | 6 Players |   |
|   |  >  CONTINUAR PARTIDA    |    |                              |   |
|   |     ESQUECI MEU PAPEL    |    |  ATALHOS RÁPIDOS             |   |
|   |     DOSSIÊ / HISTÓRICO   |    |  [Som: Normal]               |   |
|   |     ÁUDIO E VIBRAÇÃO     |    |  [Vibração: Ligada]          |   |
|   |     MAPA DE CONTROLES    |    |  [Modo Mediador: Ligado]     |   |
|   |--------------------------|    |                              |   |
|   |     ENCERRAR PARTIDA     |    |  (A) Selecionar  (B) Voltar  |   |
|   +--------------------------+    +------------------------------+   |
+----------------------------------------------------------------------+
```

---

### Simulação 4 — Comparativo Visual: 5 Jogadores vs. 10 Jogadores na TV

```text
5 JOGADORES (Cards grandes, folgados, leitura instantânea a 4 metros)
       [  P1  ]      [  P2  ]      [  P3  ]
              [  P4  ]      [  P5  ]

10 JOGADORES (Grade 5x2 compacta — por isso rosto tem que ser close-up!)
  [ P1 ]   [ P2 ]   [ P3 ]   [ P4 ]   [ P5 ]
  [ P6 ]   [ P7 ]   [ P8 ]   [ P9 ]   [ P10]
```

---

## 7. Diagnóstico Real do Switch (Feedback da `v0.8.0` → Próxima Reforma `v0.9.0`)

Pontos reais levantados testando a `v0.8.0` direto no Switch OLED para resolver de forma definitiva na próxima grande reforma:

| # | Problema Real Detectado no Switch | Solução Definitiva Planejada (`v0.9.0`) | Prioridade |
| :-: | :--- | :--- | :---: |
| **1** | **Resistência apertando `(B)` na Missão** mostra aviso de erro e entrega o papel na sala | Converter silenciosamente para `SUCESSO` com exatamente o mesmo som, vibração e `CARTA SELADA` (zero vazamento) | **P0 (Crítico)** |
| **2** | **Barra amarela de seleção** está feia e pesada em todas as telas | Substituir `focusGlow` amarelão por foco elegante (borda fina branca/ciano + cantoneiras + card sobe 6px + escurece cards não focados) | **P0 (Crítico)** |
| **3** | **Fontes atuais (`.ttf`)** não transmitem cara de jogo AAA | Trocar para par tipográfico profissional (`Barlow Condensed` ou `Rajdhani` para títulos + `Inter` para UI/textos) com suporte 100% PT-BR | **P0 (Crítico)** |
| **4** | **Menu de Pausa e Overlays** estão simples/desinteressantes | Refazer Pausa em 2 colunas (comandos à esquerda + status da mesa/atalhos à direita), Dossiê e Modais com estética de console | **P1 (Alto)** |
| **5** | **Qualidade das imagens/assets** (recortes e retratos ainda não estão no nível ideal) | Curadoria e geração limpa de novos retratos, brasões e fundos no **mesmo estilo visual escolhido por você** | **P1 (Alto)** |
