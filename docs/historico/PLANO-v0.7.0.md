> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Plano Mestre de Execução — The Resistance (`v0.7.0`)

> **Status:** Planejado em **26/12/2026** para execução completa na próxima sessão após autorização do Thiago.
> **Diretriz principal:** Manter o aplicativo **100% focado em *The Resistance*** (sem Hub de coletânea). Eliminar qualquer visual com "cara de app feito por IA" — tudo precisa parecer um jogo nativo de estúdio para console, **extremamente intuitivo para quem nunca usou videogame** e legível a **3 metros da TV**.

---

## 0. Contexto, Visão & Princípios Inegociáveis

- **Público-alvo:** 5 a 10 primos reunidos na sala, olhando para uma TV comum a **3m+ de distância**. Muitos nunca pegaram um controle de Switch na mão.
- **Objetivo do app:** Substituir o jogo de cartas físico mantendo a gritaria, as acusações e o olho no olho da sala.
- **Ritmo humano:** Nunca apressado como a versão online oficial; cada etapa espera o tempo da mesa conversar, sem esconder o que está acontecendo.
- **Restrições técnicas obrigatórias:**
  - Resolução lógica `1280×720` (Dock 1080p + Portátil OLED 720p) a **60 fps cravados**.
  - Safe zone obrigatória: `x: 64..1216`, `y: 36..684`.
  - Sem emojis coloridos em texto renderizado (usar apenas texto limpo + sprites/ícones vetoriais).
  - Semântica posicional Nintendo/Zelda (`A` direita confirma, `B` baixo volta, `X` cima, `Y` esquerda).
  - Segredos protegidos atrás de **segurar `(A)` por `0,65s`** (Touch nunca fura segredos).
  - **Nunca** chamar `nifmCreateRequest` / `nifmRequestSubmit` (derruba Wi-Fi no Atmosphere).
  - **Nunca** publicar nomes da família, código-fonte ou IPs locais no repositório público de downloads.

---

## 1. Como a IA Deve Trabalhar Antes de Codar

Antes de alterar qualquer linha de C++, a IA deve executar esta fase de preparação visual:

1. **Pesquisa de Referências Reais (`google_search` / `google_browse`):**
   - Buscar referências visuais do jogo oficial *The Resistance* (online e tabuleiro físico) para estudar paleta tática, layout do tabuleiro de missões, cartas de sucesso/sabotagem e hierarquia de informação.
   - Buscar referências de UI/UX de console e jogos táticos/sociais:
     - *WAR* / *XCOM* / *Metal Gear Solid* (estética de sala de comando, dossiês, grafite, aço escovado, carimbos militares).
     - *Persona 5* / *Hades* (banners diagonais dinâmicos, energia de transição, contraste forte).
     - *Mario Party Superstars* / *Jackbox* / *Among Us* (clareza absoluta para iniciantes na TV, troféus de fim de jogo, votação imediata).
     - *League of Legends* (cards verticais de personagens com moldura, retrato, cor e destaque).
   - **Regra:** Criar **arte 100% original** inspirada nessas referências — nunca copiar assets com direitos autorais.
2. **Moodboard & Assets de Estúdio (`generate_image` + Python):**
   - Gerar os **7 papéis restantes** + **10 retratos de agentes** em arte de estúdio ilustrada (sem pixelação).
   - Converter e empacotar tudo em `native/romfs/sprites/` com **4× supersampling** e canal alpha limpo.
3. **Definir Design Tokens no `ui_gfx.h` antes de mexer nas telas:**
   - Centralizar paleta, tamanhos de fonte 3m+, espaçamentos, raios de borda e helpers de card/botão para garantir consistência em 100% das telas.

---

## 2. Design System — "Sala de Guerra / WAR"

### 2.1. Paleta de Alto Contraste (sem neon cansativo)
- **Fundo Principal (Sala de Comando):** Cinza chumbo / grafite texturizado (`#12151A` → `#1B2028`), com marcações sutis de mapa tático/coordenadas e holofote central.
- **Superfície de Card / Dossiê:** Grafite elevado (`#1F252F`) com borda dupla metálica (`#333D4B`) e sombra projetada suave.
- **Azul Operações (Resistência):** `#1D9BF0` (texto/badge claro `#93C5FD`).
- **Vermelho Alerta (Espiões):** `#DC2626` (texto/badge claro `#FCA5A5`).
- **Ouro / Âmbar Comando (Líder & Seleção):** `#EAB308`.
- **Ação Principal (Confirmar / Avançar):** Verde tático pulsante (`#16A34A` / `#22C55E`).

### 2.2. Tipografia Legível a 3m+
- **Títulos de Tela / Fase (`display.ttf`):** `38px – 46px` (ex.: `OPERAÇÃO 03`).
- **Nomes dos Primos nos Cards (`body-bold.ttf`):** `26px – 30px` (nunca menor que `24px`).
- **Banner de Ação Atual no Topo:** `24px – 26px` em 1 frase direta.
- **Legendas de Botões / Rodapé:** `20px – 22px` com ícones grandes e nítidos.

### 2.3. Componentes Padrão
- **Card Vertical de Jogador:** Retrato ilustrado com moldura estilo *Dog Tag / Patente*, número de assento (`#01..#10`), cor escolhida pelo primo, nome grande, estado (`LÍDER`, `CONVOCADO`, `SUSPEITO`, `VOTOU`) e cantoneiras douradas animadas no cursor.
- **Rodapé / Barra de Ações:** Pílulas limpas com espaçamento generoso e **destaque pulsante** no botão principal da etapa (ex.: `[A] CONVOCAR`, `[+] CONFIRMAR EQUIPE`).
- **Cortina de Segredo ("Dossiê CONFIDENCIAL"):** Fundo escuro com carimbo `CONFIDENCIAL — SÓ [NOME]` e anel de progresso ao segurar `(A)` por `0,65s`.

---

## 3. Fases de Execução Ordenadas (40 Itens)

### Fase P0 — Estabilidade, Atualizador A/B & Wi-Fi
- **Objetivo:** Garantir que o jogo atualize no Switch sem fechar com erro e nunca trave por rede.
- **Arquivos:** `native/src/update_check.cpp`, `native/src/main.cpp`, `native/src/manifest_util.h`.
- **Itens cobertos:**
  - **Auditoria do `envSetNextLoad` / `updateRelaunchInstalled`:** Comparar com homebrews consolidados (*AIO-Switch-Updater*, *Sphaira*, *CNX Updater*) para corrigir o fechamento brusco/erro ao reabrir após instalar atualização no slot A/B.
  - **Robustez de Wi-Fi & GitHub:** Revisar timeouts, retentativas silenciosas, detecção de rede e validação de `manifest-nativo.json` (SHA-256 + `NRO0`).
- **Critério de aceite:** Atualização A/B testada com validação de logs/caminhos; `test_manifest` passando 100%; zero chamadas a `nifmCreateRequest`.

---

### Fase P1 — Design System "Sala de Guerra" & Assets de Estúdio
- **Objetivo:** Eliminar qualquer ícone pixelado e aplicar a identidade visual de guerra/combate em toda a base gráfica.
- **Arquivos:** `native/src/ui_gfx.h`, `native/scripts/`, `native/romfs/sprites/`.
- **Itens cobertos:**
  - **#1** Relógio `HH:MM` no canto superior direito ao lado do ícone de Wi-Fi.
  - **#2** Menu Inicial limpo: remover subtítulo `"5 A 10 JOGADORES • DEDUÇÃO SOCIAL NA TV • 60 FPS"`, manter cards verticais lado a lado com sombras projetadas e movimento elástico.
  - **#3** Zero ícones pixelados: gerar em **arte de estúdio** os 7 papéis restantes (`Comandante`, `Guarda-Costas`, `Assassino`, `Falso Comandante`, `Espião Infiltrado`, `Espião Cego`, `Alerta 5 Rejeições`) + ícones de layout (controles, Wi-Fi, setas, rodapé) em 4× supersampling.
  - **#4** 10 retratos de agentes em arte de estúdio ilustrada.
  - **#21–#28** Mesa Tática como tabuleiro principal; cartas com textura grafite e cantos chanfrados; tipografia militar 3m+; medalhões de missão como carimbos (`CUMPRIDA` / `SABOTADA`); trilha de rejeições estilo **Nível de Alerta DEFCON** (`1` cinza → `4` vermelho piscando `ÚLTIMA CHANCE!`); paleta `#1D9BF0` / `#DC2626` / `#EAB308`; cortina `Dossiê CONFIDENCIAL`; retratos com moldura `Dog Tag / Patente`.
- **Critério de aceite:** Zero sprites pixelados; todas as fontes de nomes `>= 26px`; fundo de sala de comando renderizando a 60 fps sem queda de frame.

---

### Fase P2 — Telas, Personalização & Clareza para Iniciantes
- **Objetivo:** Qualquer primo que nunca usou um Switch entende o que fazer em segundos.
- **Arquivos:** `native/src/main.cpp`, `native/src/game_core.h`.
- **Itens cobertos:**
  - **#5** Renomear primos direto no Switch (`swkbd` ao apertar `(Y)` no Setup), salvando no SD (`sdmc:/switch/the-resistance/`).
  - **#6** Escolher **cor de destaque** e **retrato de agente** por primo no Setup.
  - **#7** Cards verticais consistentes em todas as telas da partida.
  - **#8** Revelação de papel com **mini-cards verticais** (foto + cor + nome) dos aliados espiões ou possíveis comandantes.
  - **#9** Opção segura **"Esqueci meu papel"** (via Pausa ou atalho protegido por cortina + segurar `(A)` `0,65s`).
  - **#10** Destaque automático dos **"Suspeitos da Rodada"** (quem participou da última missão sabotada).
  - **#11** **Modo Mediador / Guia na TV** (opcional) no topo.
  - **#12** **Tutorial visual rápido ("Primeira vez jogando?")** em 3 passos (< 30s).
  - **#35–#40** Botões grandes com destaque pulsante no botão principal; banner de **"Ação Atual"** em 1 frase simples no topo; histórico visual estilo **Dossiê de Guerra (`Y`)**; confirmação `(A) Sim / (B) Cancelar` em ações destrutivas; perfis rápidos **"Mesa de Hoje"** salvos no SD; tela **"Resumo da Sala"** antes da 1ª carta.
- **Critério de aceite:** Fluxo completo jogável sem ler manual; `test_core` passando 100%.

---

### Fase P3 — Motion, Áudio PCM & Vibração Inequívoca
- **Objetivo:** Sensação cinematográfica de estúdio a 60 fps + feedback tátil e sonoro em todo clique.
- **Arquivos:** `native/src/main.cpp`, `native/src/sound_fx.h`, `native/src/vibration.h`, `native/src/ui_gfx.h`.
- **Itens cobertos:**
  - **#13** Transições suaves *fade + slide* (`0,22s`) entre todas as telas e modais.
  - **#14** Virada de carta em 3D simulado (`scaleX` flip) com brilho metálico no meio do giro.
  - **#15** Passagem animada da Coroa do Líder até o próximo card com pulso dourado e som.
  - **#16** Fundo dinâmico reagindo à fase (convocação, votação, Tiro Final, vitória/derrota).
  - **#17** Tiro Final dramático do Assassino (escurecimento, mira vermelha seguindo o cursor, batimento cardíaco).
  - **#18** Fim de Jogo com **"Destaques da Partida"** (3 troféus: *Mais Convocado*, *Mais Desconfiado*, *Sabotador Furtivo*).
  - **#19** **Padrão de vibração inequívoco:**
    - Resistência (Azul comum): **1 pulso curto suave**.
    - Papel Especial Azul (Comandante / Guarda-Costas): **2 pulsos**.
    - Espião (Vermelho): **3 pulsos fortes (vibração tripla)**.
    - + Micro-pulso tátil + som mecânico/rádio em **todo clique** no D-Pad e confirmação.
  - **#20 (áudio)** Áudio PCM mais rico + controle rápido de volume (`Silenciar / Normal / Alto`).
  - **#29–#34** Abertura cinematográfica rápida (`2s`, pulável com `A`); cursor vivo com cantoneiras de mira; animação `CONVOCADO` com linha luminosa; embaralhamento de cartas com efeito de mesa real; câmera lenta dramática (`+0,6s`) na última carta decisiva; banner diagonal de virada de rodada (`1,1s`).
- **Critério de aceite:** 60 fps constantes durante animações; vibração 1/2/3 pulsos distinta; áudio sem clipping.

---

### Fase P4 — Multi-Controle, Teste ao Vivo & Estatísticas da Família
- **Objetivo:** Suporte robusto para até 8 controles e memória das noites de jogo.
- **Arquivos:** `native/src/main.cpp`, `native/src/vibration.h`, `native/src/game_core.h`.
- **Itens cobertos:**
  - **#20 (controles & stats):**
    - Execução de Missão em **Multi-Controle** (só os controles dos convocados vibram na vez deles).
    - Tela **"Teste e Mapa de Controles"** ao vivo (`P1..P8` / `C1..C4`, acende e vibra ao apertar qualquer botão, Nintendo + Xbox).
    - **Placar Histórico da Família** salvo no SD (vitórias Azul × Vermelho e estatísticas entre noites).
- **Critério de aceite:** Persistência no SD testada; zero vazamento de segredo no modo multi-controle.

---

## 4. Checklist de Verificação & Publicação

1. **Sincronizar versão `0.7.0` em 5 lugares:** `native/Makefile`, `native/src/main.cpp`, `native/src/update_check.cpp` (`kLocalVersion`, 2× `User-Agent`, `RESISTANCE-DISCOVER`).
2. **Testes no host:**
   - `test_core.cpp` (todas as verificações passando).
   - `test_manifest.cpp` (todas as verificações passando).
3. **Build `.nro` via Docker (`devkitpro/devkita64:latest`):** `make clean && make -j4` sem warnings novos.
4. **Validação binária do `.nro`:** conferir magic `NRO0` no offset `0x10`, string `0.7.0\0`, tamanho e SHA-256.
5. **Publicação automática:** enviar para `release-staging` no repo público de downloads, acompanhar GitHub Actions (`gh run watch`) e validar HTTP 200 no `manifest-nativo.json` e no `.nro`.
6. **Atualizar documentação no GitHub** (`README.md`, `docs/ARQUITETURA.md`, `native/README.md`).
7. **Honestidade de hardware:** informar claramente o que foi validado no build/host e o que depende do teste físico do Thiago no Switch OLED.

---

## 5. Visão Futura (`v0.8.0+`) — Modo "Mesa Sem TV" & Controle Compartilhado
- **Modo "Mesa Sem TV":** quando não houver TV por perto, colocar o **Nintendo Switch OLED no centro da mesa** e girar/passar o console como um tabuleiro físico digital completo (cartas em tamanho físico na tela OLED com Touch + Joy-Con).
- **2 Jogadores por 1 Controle (R1/L1 vs Botões Frontais):** permitir que 1 único controle comande 2 jogadores de forma ergonômica (ex.: gatilhos `L1/R1` ou `X/B` para Jogador 1 e `Y/A` ou botões frontais para Jogador 2) nas fases de votação.

> **Execução v0.7.0 concluída em 27/12/2026:** Build validado (`11.935.615` bytes, SHA-256 `c88939322d88e780fa6fbb9603f93ea18daabbaf21e81943265099c65cd66fc8`) e publicado em `nativo-v0.7.0`.
