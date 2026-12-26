# Plano Mestre de Evolução — The Resistance (`v0.7.0`)

Documento consolidado com todas as decisões e preferências do Thiago em **26/12/2026** para execução direta na próxima sessão.

> **Diretriz principal:** Manter o aplicativo **100% focado em *The Resistance*** (sem Hub de coletânea por enquanto). Eliminar qualquer visual com "cara de app feito por IA" — tudo precisa parecer um jogo nativo de console (estilo *Mario Party Superstars*, *League of Legends*, *Persona 5* e *Jackbox*), **extremamente intuitivo para quem nunca usou videogame** e legível a 3 metros da TV.

---

## 1. Ajustes Diretos de Interface, Relógio e Limpeza Visual
1. **Relógio no topo (estilo Nintendo Switch):** exibir a hora atual do sistema (`HH:MM`) no canto superior direito, ao lado do ícone de Wi-Fi.
2. **Menu Inicial mais limpo e premium:**
   - Remover o subtítulo técnico `"5 A 10 JOGADORES • DEDUÇÃO SOCIAL NA TV • 60 FPS"`.
   - Manter os **cards verticais lado a lado** com os novos ícones de estúdio (`Nova Partida`, `Regras`, `Atualizações`), aprimorando ainda mais as sombras projetadas, o brilho de seleção e o movimento elástico.
3. **Zero ícones pixelados em toda a interface:**
   - Gerar em **arte de estúdio** os 7 papéis restantes (`Comandante`, `Guarda-Costas`, `Assassino`, `Falso Comandante`, `Espião Infiltrado`, `Espião Cego` e `Alerta de 5 Rejeições`).
   - Substituir os ícones de layout pixelados (controles, Wi-Fi, setas, rodapé) por **texturas anti-aliased em alta definição (4× supersampling)**.
   - Refazer o **rodapé inferior** para ficar ainda mais limpo, espaçado e fácil de entender até por quem não conhece botões de controle.
4. **10 retratos de agentes em arte de estúdio ilustrada:** substituir os avatares geométricos por retratos estilizados de alta qualidade.

---

## 2. Personalização dos Primos (Nomes, Cores e Avatares)
5. **Renomear primos direto no Switch (`swkbd`):** apertar `(Y)` no Setup abre o teclado oficial do Nintendo Switch para editar ou criar nomes na hora, salvando automaticamente no cartão SD (`sdmc:/switch/the-resistance/`).
6. **Cor e retrato por primo:** permitir escolher a **cor de destaque** e o **retrato de agente** de cada primo no Setup para todo mundo se reconhecer de longe na TV só pela cor/foto.

---

## 3. Cards Verticais em Todo o Jogo & Clareza para Iniciantes
7. **Uso consistente de Cards Verticais durante a partida:**
   - Sombras suaves, contraste forte, hierarquia visual clara e feedback imediato de quem está selecionado, convocado, líder ou votou.
8. **Revelação de Papel com Mini-Cards de Aliados:**
   - Em vez de apenas uma frase de texto, mostrar **mini-cards verticais com foto + cor + nome** dos aliados espiões (ou dos dois possíveis comandantes para o Guarda-Costas) dentro da tela secreta.
9. **Opção segura "Esqueci meu papel":**
   - Permitir que um jogador que esqueceu sua identidade reveja seu papel em segurança (pelo Menu de Pausa ou atalho protegido com cortina preta + aviso *"Todos desviem o olhar"* + segurar `(A)` por `0,65s`), sem estragar a partida nem vazar segredos.
10. **Destaque automático dos "Suspeitos da Rodada":**
    - Jogadores que participaram da última missão sabotada ganham um indicador visual discreto nos cards durante a próxima convocação.
11. **Modo Mediador / Guia na TV (opcional):**
    - Faixa curta e clara no topo indicando quem fala agora e o que fazer na etapa, ajudando quem está conduzindo a mesa.
12. **Tutorial visual rápido ("Primeira vez jogando?"):**
    - Guia animado em 3 passos curtos para explicar o jogo a primos novos em menos de 30 segundos antes da partida.

---

## 4. Animações, Motion, Som e Vibração Inequívoca
13. **Transições suaves entre telas e fases:** *fade + slide* rápido (`0,22s`) em todas as trocas de tela e aberturas de modal.
14. **Virada de carta em 3D simulado (`scaleX` flip):** na revelação de papéis e ao revelar cada carta da missão, com brilho metálico no meio do giro.
15. **Passagem animada da Coroa do Líder:** a coroa desliza suavemente pela tela até o card do próximo líder com pulso dourado e som.
16. **Fundo dinâmico por momento da partida:** iluminação ambiente reage à fase (convocação, votação, Tiro Final do Assassino, vitória/derrota).
17. **Tiro Final dramático do Assassino:** tela escurece com mira vermelha seguindo o cursor sobre os cards + som de batimento cardíaco.
18. **Tela de Fim de Jogo com "Destaques da Partida" (estilo *Mario Party*):** além da revelação de todos os papéis com fotos, 3 troféus divertidos da rodada (*Mais Convocado*, *Mais Desconfiado*, *Sabotador Furtivo*).
19. **Novo padrão de vibração inequívoco (pedido do Thiago):**
    - **Resistência (Azul comum):** **1 pulso curto suave**.
    - **Papel Especial Azul (Comandante / Guarda-Costas):** **2 pulsos**.
    - **Espião (Vermelho):** **3 pulsos fortes (vibração tripla!)** — impossível confundir na mão.
    - + Feedback tátil sincronizado no embaralhamento, convocação e sabotagem.
20. **Áudio PCM aprimorado + Controles & Estabilidade:**
    - Sons mais ricos (tensão na votação, batimento no Tiro Final, fanfarra de vitória) + controle rápido de volume (`Silenciar / Normal / Alto`).
    - **Execução de Missão em Multi-Controle (até 8 controles):** só os controles dos convocados vibram na vez deles.
    - **Tela "Teste e Mapa de Controles" ao vivo:** mostra os 8 slots (`P1..P8` / `C1..C4`), acende e vibra cada controle (Nintendo + Xbox) ao apertar qualquer botão.
    - **Placar Histórico da Família salvo no SD** (vitórias Azul × Vermelho e estatísticas entre noites de jogo).
    - **Refinamento da reabertura pós-atualização (`envSetNextLoad`)** para eliminar o fechamento brusco após baixar uma versão nova.

---

## 5. Direção de Arte "Sala de Guerra / WAR" & Imersão na TV (Atualização Final)
- **Identidade visual de Guerra / Combate / Resistência (estilo *WAR* / *XCOM* / Sala de Comando):**
  - Substituir o visual "neon futurista genérico" por uma **estética tática de guerra**: superfícies em **cinza chumbo, aço escovado e grafite com textura sutil** (mapa tático / metal militar), mantendo alto contraste na TV com **Azul Operações (Resistência)**, **Vermelho Alerta (Espiões)** e **Ouro/Âmbar de Comando (Líder)**.
  - **Ícones 100% temáticos de guerra e resistência (zero pixelação):** insígnia/escudo militar, capacete/máscara tática de infiltrado, medalha de comando, carga/detonador de sabotagem, mira de sniper, rádio/radar de operações, selo de missão cumprida — tudo em arte de estúdio para a mesa sentir *"estamos num jogo de guerra"*.
- **Feedback tátil e sonoro em TODO clique:**
  - Cada movimento no D-Pad e cada confirmação no controle gera um **micro-pulso tátil curto** + **som tático mecânico** (clique metálico/rádio de comando), além da vibração diferenciada por facção (1 pulso Azul, 2 pulsos Especial Azul, **3 pulsos fortes Espião**).
- **Foco total em quem nunca pegou num Switch (gritaria e imersão na sala):**
  - Textos e comandos ultra-diretos na tela para qualquer primo pegar o controle pela primeira vez sem ficar perdido.
  - **Histórico de batalhas e convocações** sempre acessível e cristalino para a galera toda discutir, acusar e gritar olhando para a TV.
  - Revisão completa de todas as animações (embaralhamento de cartas, convocação para a batalha, revelação e transições) garantindo **60 fps cravados** e leitura imediata.

---

## 6. Referência Visual Oficial, Fontes 3m+ e Redesign Completo de Botões
- **Pesquisa de referência visual antes de desenhar a `v0.7.0`:**
  - Consultar referências visuais do jogo oficial *The Resistance* (online/tabuleiro) para inspiração na paleta tática, layout do tabuleiro de missões, estética das cartas e clareza visual (sem copiar assets com direitos autorais — criando arte original equivalente).
  - **Diferença essencial:** manter o **ritmo humano e cadenciado** (nunca apressado como a versão online, para ninguém se perder na sala).
- **Legibilidade garantida a 3m+ em TV de tamanho comum:**
  - Aumentar consideravelmente os tamanhos de fonte (títulos, nomes dos primos, instruções e legendas de botões), evitando qualquer texto miúdo que exija chegar perto da TV.
- **Redesign total dos botões e da barra inferior:**
  - Refazer os botões de ação e os ícones de controle com estética de console de verdade (acabamento limpo, contraste forte, proporção generosa e leitura instantânea para quem nunca jogou no Switch).

---

## 7. Auditoria do Atualizador A/B, Wi-Fi e Polimento Cinematográfico
- **Reabertura limpa pós-atualização (sem erro ao fechar/reabrir):**
  - Auditar o fluxo `updateInstallPending` / `updateRelaunchInstalled` / `envSetNextLoad` comparando com homebrews consolidados do Nintendo Switch (ex.: *AIO-Switch-Updater*, *Sphaira*, *CNX Updater*) para garantir que após baixar e trocar o slot A/B, o jogo feche e reabra **100% liso**, sem tela de erro ou fechamento brusco.
- **Robustez de Wi-Fi & GitHub:**
  - Revisar timeouts, retentativas silenciosas, detecção de rede e verificação de `manifest-nativo.json` (garantindo que nunca trave o jogo sem internet e sempre baixe com SHA-256 + `NRO0` conferidos).
- **Acabamento cinematográfico / de estúdio:**
  - Tratar cada tela, transição, som, vibração e iluminação como um jogo de console de estúdio — fluido a 60 fps, imersivo, coeso e sem cara de protótipo.

---

## 8. Mais 20 Melhorias de Qualidade, Estética "Sala de Guerra" & UX (Itens 21–40)

### A. Estética "Sala de Guerra / WAR" & Acabamento Visual
21. **Mesa Tática como Tabuleiro Principal:** mesa de operações central com marcações sutis de coordenadas, cantoneiras metálicas e holofote central (estilo mapa de guerra).
22. **Cartas com Textura Tática + Cantos Chanfrados (*Metal Gear / XCOM*):** visual de dossiê militar (borda dupla metálica, micro-textura grafite, sombra projetada suave para altura 3D real).
23. **Tipografia Militar + Hierarquia 3m+:** fonte condensada forte para títulos/números (`MISSÃO 04`) e fonte gorda (`26px+`) para nomes dos primos.
24. **Medalhões de Missão como "Carimbos de Operação":** carimbo animado com impacto (`CUMPRIDA` azul / `SABOTADA` vermelho) + leve tremor e faíscas.
25. **Trilha de Rejeições estilo "Nível de Alerta DEFCON":** barra de alerta crescente (`1` cinza → `2` amarelo → `3` laranja → `4` vermelho piscando `ÚLTIMA CHANCE!` → `5` vitória dos Espiões).
26. **Paleta de Facção de Alto Contraste Real (sem neon cansativo):** Azul Operações (`#1D9BF0`), Carmesim Alerta (`#DC2626`) e Ouro/Âmbar Comando (`#EAB308`).
27. **Cortina estilo "Dossiê CONFIDENCIAL":** pasta tática fechada com carimbo `CONFIDENCIAL — SÓ [NOME]` ao passar o controle.
28. **Retratos com Moldura de "Dog Tag / Patente":** foto ilustrada, cor escolhida pelo primo e número de assento (`#01..#10`) gravado como placa militar.

### B. Motion, Micro-Interações & Sensação de Filme
29. **Abertura Cinematográfica Rápida (2s, pulável com `A`):** escudo tático e máscara de espião se chocam no centro com clarão dourado e som grave revelando `THE RESISTANCE`.
30. **Cursor Vivo com Cantoneiras de Mira Tática:** 4 cantoneiras douradas animadas (mira travada) respirando suavemente + elevação elástica (`-12px`).
31. **Animação de "Convocado para a Batalha":** carimbo `CONVOCADO` com impacto, linha luminosa ligando o Líder ao agente e clique tátil firme.
32. **Embaralhamento de Cartas com Efeito de Mesa Real:** cartas se empilham no centro, fazem corte/embaralhamento com som real + vibração rítmica, e abrem em leque antes de virar.
33. **Câmera Lenta Dramática na Última Carta Decisiva:** `+0,6s` de suspense + som grave crescente antes de virar a carta que define a missão.
34. **Banner de Virada de Rodada (Estilo Filme / *Persona*):** faixa diagonal rápida (`OPERAÇÃO 03 — 4 AGENTES`) por `1,1s` com som tático entre missões.

### C. Usabilidade para Iniciantes & Qualidade de Vida na Sala
35. **Botões de Ação Grandes com Destaque Pulsante no Botão Principal:** legendas grandes e botão principal da etapa pulsando em verde (`[A] CONVOCAR`, `[+] CONFIRMAR EQUIPE`) para quem nunca usou Switch saber na hora o que apertar.
36. **Banner de "Ação Atual" no Topo em 1 Frase Simples:** instrução direta sem jargão técnico (ex.: *"THIAGO, escolha 3 pessoas com as setinhas e aperte A. Quando terminar, aperte +."*).
37. **Histórico Visual estilo Dossiê de Guerra (`Y`):** cada missão em uma linha visual com foto do líder, mini-avatares dos convocados, bolinhas verdes/vermelhas dos votos e carimbo final.
38. **Confirmação Inteligente contra Clique Acidental:** confirmação rápida `(A) Sim / (B) Cancelar` ao `ENCERRAR PARTIDA` ou `APAGAR SAVE`.
39. **Perfis Rápidos de Grupo ("Mesa de Hoje"):** salva automaticamente a última combinação de primos, cores, modo e regras para começar em 2 cliques na próxima jogatina.
40. **Tela "Resumo da Sala" Antes da 1ª Carta:** quadro rápido antes de distribuir papéis mostrando todos os escalados, quantos Azuis/Vermelhos há na mesa e os papéis especiais ativos.

---

## 9. Visão Futura (`v0.8.0+`) — Modo "Mesa Sem TV" (Switch no Centro da Mesa)
- **Cenário:** quando não houver TV por perto, colocar o **Nintendo Switch OLED no centro da mesa** e girar/passar o console como um tabuleiro físico digital completo.
- **Ideias para essa fase futura:** cartas em tamanho físico na tela OLED (Touch + Joy-Con), visualização rotacionável/adaptada para mesa e modo 100% substituto do jogo de cartas físico em qualquer lugar.
