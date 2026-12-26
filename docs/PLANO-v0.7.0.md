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
