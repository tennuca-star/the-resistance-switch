> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# The Resistance — Edição Nintendo Switch OLED
## Guia completo para outra IA continuar o projeto

> **Para a IA que está lendo:** este arquivo é o handoff oficial do projeto.
> Leia ele inteiro antes de mexer em qualquer coisa. Depois leia, nesta ordem:
> `native/README.md` (histórico versão a versão do app nativo, com causas reais
> de cada falha), `RELATORIO-CORRECOES.md` (relatório longo desde a era nx.js)
> e o código em `native/src/`. Não redescubra o que já foi provado no aparelho:
> quase tudo aqui custou um teste real do dono no Switch dele.
>
> **Segredos:** este guia **não** contém tópico de log, IPs locais, tokens nem
> senhas. Onde cada segredo fica guardado está indicado sem revelar o valor.
> Nunca publique esses valores em repositório, Release, manifest ou mensagem pública.

---

## 1. O que é o jogo, quem é o dono e qual é o objetivo

- **Jogo:** "The Resistance — Edição Nintendo Switch OLED", homebrew `.nro`
  para Nintendo Switch OLED desbloqueado (Atmosphère). É o jogo de tabuleiro
  de dedução social *The Resistance* (Resistência azul × Espiões vermelhos),
  para **5 a 10 jogadores** na mesma tela, pensado para jogar com a família
  na TV da sala ou no modo portátil.
- **Dono:** Thiago José Silva Farias, de Campina Grande-PB, fuso
  `America/Sao_Paulo`. Designer gráfico / social media / editor de vídeo.
  Criou a primeira versão em 26/12/2026 com outra IA (Google Antigravity),
  acompanhando por um HTML no computador, e pediu ajuda para corrigir.
- **Objetivo:** jogar com os primos. **Não é produto para vender**, não tem
  monetização, não tem conta, não tem servidor próprio. O critério de tudo é
  **facilitar a vida dele**: se um primo comprar um Switch, a ideia é copiar
  um arquivo, criar o atalho uma vez e depois só aceitar o pop-up de
  atualização dentro do jogo.
- **Longo prazo dele:** fazer outros joguinhos no mesmo molde — xadrez, damas,
  air hockey, tênis. Por isso a base (launcher + atualização + log + telas)
  foi desenhada para ser **reutilizável**: troca-se pasta/nome/manifest/jogo,
  o mecanismo fica. Qualquer solução nova deve respeitar isso.

### Como falar com o Thiago (preferências que ele já cobrou)

- **Português brasileiro natural, com "você"**, informal, direto e conciso.
  Nunca português de Portugal ("tu aprovas" ele estranhou e corrigiu).
- Ele **aprende vendo**: protótipo/resultado fiel vale mais que explicação
  longa. Quando há excesso de sistema/texto, ele se perde — uma decisão por
  vez, linguagem simples, nome exato das coisas.
- **Silêncio não é aprovação.** Não repetir a mesma oferta/cobrança.
- Ele aprova com entusiasmo quando acerta e corrige sem rodeio quando fica
  genérico, lento, cortado ou com "cara de IA". Legibilidade e fidelidade no
  tamanho real são o critério.
- **Nitidez é inegociável:** ele rejeitou cache em meia resolução por ficar
  borrado ("parece 220p"). Render é 1280×720 cheio, sempre.
- **Fonte grande:** ele achou a fonte da v0.2.4 "bem pequena mesmo". Títulos
  grandes, corpo generoso, pouco texto por tela.
- **Sem contador e sem banner:** removidos a pedido dele na v0.2.3 (contador
  de cliques/memória/tempo e banner verde grande de versão). Versão só
  discreta num canto e nas configurações. Não reintroduzir.
- **Botões em cruz por posição** (estilo Zelda): quatro bolinhas na posição
  física do botão (X cima, Y esquerda, A direita, B baixo), a da posição
  destacada com a letrinha dentro. Motivo: os controles dele misturam layout
  Nintendo Switch e layout Xbox — **posição importa mais que letra**. Uma
  pessoa que nunca viu um console tem que entender na hora. L/R como ombro
  desenhado, D-Pad como cruzeta, +/− em círculo.
- **Vibração por papel** (ideia dele, mecânica oficial do jogo): na revelação
  do papel, o controle vibra no padrão do time/papel — **1 pulso curto =
  time azul (Resistência), 1 pulso forte = time vermelho (Espião), 2 pulsos =
  papel especial**. Todos os controles conectados vibram; em duplas, vibra
  no lado do controle do jogador. Explicado na tela de Controles.
- **Abrir pelo atalho normal** da Home (forwarder), não ficar abrindo pelo
  Sphaira. Ele quer o jogo como um jogo normal do console.
- **Atualizar só pelo pop-up/botão dentro do jogo**, direto pela internet,
  sem copiar arquivo, sem servidor no PC configurado, sem digitar IP.
  Entrega de versões do jogo é **só via GitHub, sem mandar `.nro` no chat**
  (pedido dele; exceções pontuais só com escolha dele).
- **Log automático:** ele não quer ficar mandando arquivo de log. O jogo envia
  diagnóstico sozinho e a IA coleta. Log local no cartão é só reserva.
- **Pasta única:** tudo do jogo dentro de `sdmc:/switch/the-resistance/`,
  no máximo 1–2 arquivos visíveis fora dela (o `.nro` principal em
  `sdmc:/switch/`). Nada de arquivos soltos bagunçando o cartão, e nada que
  o Sphaira liste como se fosse outro jogo (backup/pendente sem extensão
  `.nro`).
- **Foco só no Switch** para o porte nativo: sem HTML/preview no PC como
  requisito (decisão dele em 26/12/2026). O projeto JS antigo continua no
  repositório como modelo/referência; não apagar sem ele pedir.
- **Nunca prometer que uma versão resolve antes do teste no hardware dele.**
  Ser honesto sobre incerteza sem o aparelho/logs. Muita coisa aqui só o
  Switch dele confirma.
- Não empurrar gravar/aparecer em vídeo nem concurso público (contexto dele
  fora do jogo; não é assunto deste projeto).

---

## 2. Arquitetura: de onde veio e onde está

### 2.1 Era nx.js (v1.0.0–v1.1.8) — abandonada, e por quê

A primeira versão era um `.nro` via **nx.js** (runtime JavaScript com V8 +
Skia + FFmpeg embutidos, Canvas 2D 1280×720, preview offline no navegador).
O `.nro` tinha **~57 MB**. No aparelho, fechava sozinho em ~6–10 segundos,
sem tela de erro, mesmo com o visual aprovado no HTML.

Diagnóstico provado com logs reais do aparelho (não teoria):

- Boot leve (~107 MiB), mas **cada desenho de tela nova somava ~70–114 MiB
  permanentes** ao heap nativo do motor, que nunca voltava — GC forçada não
  liberava o arena. Na tela inicial redesenhando a 10 fps, a memória foi de
  106 → 853 → 1613 → 2317 → 3014 MiB em 4 segundos até
  `Out of memory (failed to allocate 2033192 bytes)`. Teto do processo em
  modo aplicação: ~3.110 MiB (Switch tem 4 GB de RAM total).
- Contenções sucessivas (não redesenhar tela parada, fonte do sistema,
  cache de telas em bitmap, base única + moldura de foco, renderer GPU com
  cache de 32 MiB, loading com pré-render) reduziram o ritmo, mas cada
  estado novo continuava custando dezenas de MiB permanentes. Uma partida
  completa tem dezenas de estados: a "sacola" (metáfora do Thiago) enche no
  meio da festa. Cache em meia resolução (640×360) foi rejeitado por borrão.
- Na v1.1.8 deu **tela de erro do Atmosphere** pela primeira vez. Aí o dono
  mandou um app que funciona (OQB Updater, ~12 MB) para comparar: ele é
  **C++ nativo** (libnx + Borealis + nanovg/OpenGL + libcurl). Conclusão:
  outros apps funcionam porque são nativos; o nosso embutia um "navegador
  disfarçado" que vaza memória a cada desenho.
- Alternativas avaliadas: continuar contornando o nx.js (remendo, rejeitado);
  LÖVE/Lua (lógica portaria do mesmo jeito, HTTPS/auto-update limitado);
  **reescrever nativo libnx + SDL2 (escolhido)** — SDL2 direto preserva o
  visual aprovado, Borealis imporia visual de "menu do Switch" e atrapalha
  um tabuleiro com visual próprio.

**Regra:** não voltar ao nx.js para o jogo. O código JS fica como modelo de
regras/visual e referência histórica. O canal de atualização antigo
(`manifest.json`, Releases `v1.1.x`) está congelado na v1.1.8 — **não mexer
nele** ao publicar versões nativas.

### 2.2 Era nativa (v0.1.0 em diante) — libnx + SDL2

- **Stack:** C++ nativo, libnx + SDL2 (renderer acelerado + vsync), desenho
  1280×720, texto via `stb_truetype` com cache de texturas, sprites PNG via
  `stb_image`, rede via libcurl + mbedtls com CA bundle Mozilla em
  `romfs/cacert.pem`, fontes Noto em `romfs/fonts/`, sprites em
  `romfs/sprites/`. Fonte/tema/sprites vão **dentro do `.nro`** (romfs):
  trocam junto com qualquer atualização, nunca ficam desencontrados.
- **Tamanho:** ~9,4–9,65 MB (meta < 15 MB). **Memória real no menu:
  ~116–135 MiB, estável, 60 fps**, boot até o menu em menos de 1 segundo —
  provado no aparelho desde a v0.1.1 ("isso sim é que é um porte", nas
  palavras dele). Meta de memória do porte: 50–150 MB; bem abaixo de 1 GiB
  sempre, para um jogo 2D simples.
- **Heap:** limitado a 256 MiB (`__nx_heap_size`). Atenção à armadilha: sem
  limite, o libnx reserva quase toda a RAM do processo para o heap logo no
  boot (log mostrava "usada=3185MiB" que era **reserva**, não uso real) e
  pode deixar GPU/socket sem espaço fora do heap. Medir uso real com
  `mallinfo`, não a reserva.
- **Build sem exceções/RTTI** (`-fno-exceptions -fno-rtti`): erros por retorno
  `bool`/`-1`, estado intocado em falha. `std::thread` sem `-lpthread`
  aborta o processo se a criação falhar (foi um dos bugs da v0.1.0) — rede
  usa thread do libnx com pilha explícita.
- **Safe zone:** tudo dentro de `x 64..1216, y 36..684`. Navegação só por
  foco discreto (D-Pad/analógico + botões), sem cursor. Precisa funcionar
  com **1 controle**; multi-controle é opcional. Rodapé de toda tela mostra
  os botões disponíveis (em cruz por posição). Textos em pt-BR. Zero emoji
  colorido desenhado (vira `□` no Switch).

### 2.3 Toolchain devkitPro e como compilar

Nesta máquina, o instalador oficial do devkitPro retornou **403 Cloudflare**
(`apt.devkitpro.org`/`pkg.devkitpro.org`) e não há Docker. A rota que
funcionou: baixar as camadas da imagem oficial `devkitpro/devkita64` direto
do registry do Docker Hub e extrair `/opt/devkitpro` para
`~/workspace/devkitpro/` (persistente, ~1,2 GB: devkitA64 gcc 15.2.0,
libnx, switch-tools, portlibs com SDL2/libcurl/mbedtls). Reprodução
documentada em `~/workspace/devkitpro-install/README.md` + `pull_image.py`.
Em outra máquina, o caminho normal é instalar o devkitPro oficial com os
pacotes de Switch (devkitA64, libnx, switch-tools, portlibs SDL2/curl).

```bash
export DEVKITPRO=$HOME/workspace/devkitpro
export DEVKITA64=$DEVKITPRO/devkitA64
export PATH=$DEVKITPRO/devkitA64/bin:$DEVKITPRO/tools/bin:$DEVKITPRO/portlibs/switch/bin:$PATH
cd ~/workspace/the-resistance-switch/native
make -j4        # gera the-resistance-nativo.nro (+ .elf/.nacp)
```

- O `Makefile` usa flags explícitas (os `*-config` dos portlibs embutem
  `/opt/devkitpro`); um symlink `ln -sfn $DEVKITPRO /opt/devkitpro` ajuda
  ferramentas auxiliares, se houver permissão.
- **Build limpo ao trocar versão:** NACP velho já fez a v0.1.1 aparecer como
  "0.1.0" no Sphaira. Conferir sempre, dentro do arquivo gerado: tamanho,
  SHA-256, magic `NRO0` (offset 0x10) e rótulo de versão do NACP
  (`APP_VERSION` no Makefile). O Thiago enxerga a troca pelo rótulo.
- Teste de sanidade que isolou empacotamento vs SDL:
  `native-sanidade/the-resistance-sanidade.nro` (228.426 bytes, só libnx,
  tela "Abriu!", sai com +). Abriu no aparelho — toolchain/empacotamento
  provados. Se um build novo fechar em ~2s sem tela, comparar com ele.

### 2.4 Estrutura de pastas e arquivos principais

```text
~/workspace/the-resistance-switch/
├── GUIA-COMPLETO-PARA-OUTRA-IA.md   ← este arquivo
├── AGENTS.md                        ← regras da era JS (Canvas, MODULE_ORDER…)
├── RELATORIO-CORRECOES.md           ← relatório longo, versão a versão
├── native/                          ← O JOGO ATUAL (nativo)
│   ├── README.md                    ← histórico detalhado v0.1.0→atual
│   ├── Makefile                     ← APP_VERSION, LIBS, romfs, ícone
│   ├── icon.jpg                     ← ícone do .nro/NACP
│   ├── the-resistance-nativo.nro    ← build mais recente (não versionar binário)
│   ├── log-topic.local.txt          ← SEGREDO: tópico do log automático (não publicar)
│   ├── romfs/
│   │   ├── cacert.pem               ← CA bundle p/ TLS do curl
│   │   ├── fonts/                   ← fontes Noto (OFL)
│   │   └── sprites/                 ← escudo, máscara, ícones de papel etc.
│   ├── src/
│   │   ├── main.cpp                 ← telas, desenho, entrada, vibração, fluxo
│   │   ├── game_core.h              ← núcleo de regras/bots/save (header-only)
│   │   ├── update_check.cpp/.h      ← rede, manifest, download, launcher A/B, log
│   │   ├── manifest_util.h          ← parser/sanitização do manifest (testável)
│   │   ├── dns_util.h               ← query DNS UDP manual + parse
│   │   └── stb_image.h / stb_truetype.h  ← bibliotecas de terceiros, não editar
│   └── tests/
│       ├── test_core.cpp            ← testes do núcleo (host, sem Switch)
│       └── test_manifest.cpp        ← testes do parser de manifest (host)
├── src/core/                        ← modelo JS original das regras
│   ├── rules.js                     ← tabela oficial, papéis, conhecimento
│   ├── game-engine.js               ← máquina de estados da partida
│   └── bot-ai.js                    ← IA dos bots
├── servidor-pc/                     ← servidor LAN reserva (zero config)
│   ├── servidor.py                  ← só stdlib Python
│   ├── abrir-servidor.bat
│   ├── README.md
│   └── log-topic.txt                ← SEGREDO: mesmo tópico (não publicar)
├── servidor-pc.zip                  ← pacote entregue ao dono (contém o tópico)
├── native-sanidade/                 ← .nro mínimo de sanidade
└── (resto: projeto JS nx.js — src/render, scripts, tests, dist…)

~/workspace/the-resistance-downloads-staging/
├── manifest-nativo.json             ← staging do canal nativo (próxima publicação)
├── manifest.json / README.md        ← canal antigo nx.js (congelado, não mexer)
└── RELEASE-nativo-vX.Y.Z.md         ← notas de cada Release nativa

~/workspace/devkitpro/               ← toolchain extraída (ver 2.3)
~/workspace/devkitpro-install/       ← como reproduzir a toolchain
```

No cartão do Switch:

```text
sdmc:/switch/the-resistance-nativo.nro     ← principal estável (atalho aponta aqui)
sdmc:/switch/the-resistance/               ← pasta única do jogo
    ├── chave.txt                          ← slot ativo A/B + versões (ver §5)
    ├── jogo-a.atual / jogo-b.atual        ← slots do jogo (sem extensão .nro)
    ├── diagnostico-nativo.log             ← log local (reserva)
    ├── partida-salva.txt                  ← auto-save da partida
    ├── configuracoes.txt                  ← vibração + modo de controles
    ├── rede-variante.txt                  ← variante de rede que funcionou (travada)
    ├── backup-nativo.bak                  ← backup jogável (não listado no Sphaira)
    └── … marcadores/jornal/pendentes temporários (limpos no boot)
```


---

## 3. Regras do jogo, modos, elenco, bots e fluxo de telas

### 3.1 Regras oficiais (conferidas na auditoria, não inventar)

- **5 a 10 jogadores**, 5 missões. Resistência vence com **3 missões de
  sucesso**; Espiões vencem com **3 missões sabotadas** ou **5 rejeições de
  equipe seguidas**.
- Tabela oficial (jogadores → Resistência/Espiões, tamanho da equipe por
  missão M1..M5, falhas necessárias por missão):

  | Jogadores | Resistência | Espiões | Equipes M1..M5 | Falhas p/ sabotar |
  |---|---|---|---|---|
  | 5 | 3 | 2 | 2, 3, 2, 3, 3 | 1, 1, 1, 1, 1 |
  | 6 | 4 | 2 | 2, 3, 4, 3, 4 | 1, 1, 1, 1, 1 |
  | 7 | 4 | 3 | 2, 3, 3, 4, 4 | 1, 1, 1, 2, 1 |
  | 8 | 5 | 3 | 3, 4, 4, 5, 5 | 1, 1, 1, 2, 1 |
  | 9 | 6 | 3 | 3, 4, 4, 5, 5 | 1, 1, 1, 2, 1 |
  | 10 | 6 | 4 | 3, 4, 4, 5, 5 | 1, 1, 1, 2, 1 |

  Ou seja: espiões **2/2/3/3/3/4**; na **4ª missão com 7+ jogadores são
  necessárias 2 falhas** para sabotar.
- **Líder** propõe a equipe; todos votam aprovar/rejeitar (maioria estrita
  aprova, empate rejeita). Rejeitou: líder passa, contador de rejeições
  sobe. Aprovou: quem está na equipe joga carta secreta de sucesso/falha.
  **Resistência nunca sabota** (só pode jogar sucesso); Espião escolhe.
  Cartas são embaralhadas e reveladas sem dizer quem jogou o quê.
- **Segredos exigem segurar (A)** e nunca podem vazar por toque, overlay ou
  tela errada: papel, conhecimento, voto secreto (cortina) e carta de missão
  só aparecem segurando o botão, na vez da pessoa certa.

### 3.2 Modos e papéis

- **Modo 1 — Clássico:** só Resistência × Espiões, sem papéis especiais.
- **Modo 2 — Completo:** papéis especiais ligáveis/desligáveis no setup:
  - **Comandante** (azul): sabe quem são os espiões (exceto o Infiltrado).
    Se a Resistência fizer 3 sucessos, o Assassino tem 1 tiro final nele.
  - **Guarda-Costas** (azul): vê dois candidatos a Comandante (o real e o
    Falso) e precisa proteger o verdadeiro.
  - **Assassino** (vermelho): ocupa 1 vaga de espião; no fim, se a
    Resistência vencer as missões, tenta matar o Comandante e virar o jogo.
  - **Falso Comandante** (vermelho): aparece como Comandante para o
    Guarda-Costas.
  - **Espião Infiltrado** (vermelho): invisível para o Comandante, mas
    conhece os aliados espiões.
  - **Espião Cego** (vermelho): não conhece os outros espiões (e eles não o
    conhecem), mas o Comandante sabe quem ele é.
- Reconciliação de papéis (`reconcileRoleOptions`): papéis extras de espião
  acima do limite da mesa são cortados em ordem inversa de prioridade
  (preferido > Falso Comandante > Infiltrado > Cego); com 5 jogadores,
  Guarda-Costas exige Falso Comandante ou Infiltrado. Avisos de ajuste são
  mostrados no setup. Não mudar essa lógica sem teste equivalente.
- **Ritual "olhos fechados"** (narração guiada na tela): espiões levantam o
  polegar, Comandante memoriza, Guarda-Costas vê os candidatos etc. As falas
  estão em `nightNarrationSteps` no núcleo.

### 3.3 Elenco fixo de 18 primos

O setup escolhe jogadores de um elenco fixo da família (ordem atual em
`kFamilyRoster`, `native/src/game_core.h`): Thiago, Bruna 1, Bruna 2,
Yasmin, Caio, Jennifer, Letícia, Mateus, João, Fernanda, Lara, Israel,
Juliane, Louro, Nana, Igor, Luana, Luan. São nomes reais da família do dono:
**não publicar essa lista em repositório público, Release ou manifest** (o
repo público de downloads não tem código nem nomes). Se ele pedir para trocar
nomes, trocar só no núcleo e nos testes.

### 3.4 Bots

- Bots opcionais por assento (no setup, alterna com X). Servem para completar
  a mesa e testar sozinho. Porte fiel de `src/core/bot-ai.js`:
  `botProposeTeam`, `botVote`, `botMissionCard`, `botAssassinationTarget`,
  com escores de suspeita a partir do histórico público (equipes, votos,
  resultados) e do conhecimento privado do papel.
- Cuidados já corrigidos e que não podem regredir: líder espião leva aliado
  na missão 4; bot conta sabotagem humana já submetida; conhecimento do
  Comandante não "decai"; Assassino não usa o Espião Cego como sinal;
  líder bot não limpa a própria seleção nem entra em loop.
- **Balanceamento conhecido:** em simulação só com bots, espiões vencem
  ~88–95% (probabilidades fiéis ao JS original). Registrado como
  balanceamento fraco, **sem correção feita** — só mexer se o Thiago pedir,
  e medindo antes/depois com a simulação.

### 3.5 Fluxo de telas (app nativo atual)

Telas principais em `main.cpp` (`SCR_TITLE`, `SCR_RULES`, `SCR_SETUP`,
`SCR_GAME`, `SCR_NET`) + modais de atualização:

1. **Home (hub de estratégia):** banner grandão escudo × máscara à esquerda
   (nome RESISTANCE gigante, sombra azul×vermelha, VS pulsando), cartões
   **horizontais** à direita — **Nova Partida** (ou Continuar, se há save)
   dominante e **Regras** grandes; Configurações / Verificar Atualização /
   Rede (Diagnóstico) / Sair menores e discretos. Entrada em cascata com
   ease-out, foco com pulso suave, ícone do cartão focado balançando.
   Pílula de status de rede com **ícone Wi-Fi colorido honesto** (ver §5.6).
   Versão discreta no canto.
2. **Regras / Papéis / Controles / Configurações:** abas com L/R, fonte
   grande, textos curtos. Controles explica os botões em cruz, os modos de
   controle (1 controle / multicontrole / duplas, com ícone desenhado) e o
   **código de vibração**. Configurações: **só vibração (ligado/desligado,
   vibra na hora como prova) e modo de controles** — volume e gráficos
   foram removidos a pedido dele (volume ele controla no Switch; o jogo é
   leve, não precisa de alto/baixo). Configurações persistem em
   `configuracoes.txt` entre versões.
3. **Setup da partida:** número de jogadores (5–10), elenco dos 18 primos,
   modo Clássico/Completo, papéis especiais liga/desliga, bots por assento.
4. **Partida:** revelação secreta do papel (segurar A, com conhecimento do
   papel e vibração no padrão) → ritual olhos fechados → líder monta equipe
   → votação secreta com cortina (pass-and-play com 1 controle; multi/duplas
   votam simultâneo pelos próprios controles) → missão secreta (azul só
   sucesso) → revelação das cartas embaralhadas → placar/trilha M1..M5 →
   assassinato (modo Completo) → fim com papéis abertos → revanche.
   **Pausa com (−)**, auto-save a cada passo em `partida-salva.txt` e
   **Continuar partida** na home.
5. **Rede (Diagnóstico):** painel com as linhas do diagnóstico de rede ao
   vivo, cores verde/vermelho/amarelo — ele fotografa a tela em vez de
   mandar arquivo. Discreto na home, mas não remover: é a ferramenta de
   diagnóstico quando a rede falha.
6. **Modais de atualização:** pop-up "nova versão, baixar agora? Sim/Não",
   tela de instalação mostrando o passo atual em pt-BR grande
   (preparando/conectando/baixando tentativa N/conferindo/gravando
   slot/virando chave/reabrindo) e, em falha, tela própria com passo + erro
   exato e botões (A) ENVIAR LOG DE NOVO / (B) FECHAR. Nada de toast
   genérico nem silêncio longo.

### 3.6 Núcleo testável e testes (obrigatórios)

- `native/src/game_core.h` é **header-only, sem SDL/Switch**: regras, deck,
  conhecimento, máquina de fases (`Title/Setup/RoleReveal/TeamProposal/
  TeamVote/MissionExecution/MissionReveal/Assassination/GameOver`), bots e
  save/load validado (string "TR1", chave=valor por linha; em falha de
  leitura, o estado de saída não é tocado). RNG injetável (`std::mt19937`)
  para teste determinístico.
- Testes no host (sem aparelho):

  ```bash
  cd ~/workspace/the-resistance-switch/native
  g++ -std=c++17 -Isrc tests/test_core.cpp -o /tmp/test_core && /tmp/test_core
  g++ -std=c++17 -Isrc tests/test_manifest.cpp -o /tmp/test_manifest && /tmp/test_manifest
  ```

  Estado conhecido: **480 partidas só de bots** (5–10 jogadores, Clássico e
  Completo, variantes de papéis), **2.290 verificações, 0 falhas** no núcleo;
  **24 verificações, 0 falhas** no manifest. Qualquer mudança em regra, bot,
  save ou parser de manifest precisa manter/estender esses testes e rodar
  antes de compilar o `.nro`.
- O projeto JS antigo tem os próprios testes (`npm test` na raiz, era nx.js).
  Eles valem para o modelo JS, não substituem os testes nativos.


---

## 4. Switch / Atmosphère: o que já foi provado no aparelho dele

- **Console:** Switch OLED desbloqueado, só Atmosphère (sem outro CFW).
  Testes recentes em modo portátil; ele joga também na TV. Tem ~5 perfis no
  console. Jogos oficiais mostram seleção de perfil; homebrew normalmente
  não — **a ausência de tela de perfil é normal e nunca foi causa de
  fechamento** (investigado a fundo; não reabrir essa hipótese).
- **Como ele abre o jogo:** atalho/forwarder na Home apontando para
  `sdmc:/switch/the-resistance-nativo.nro`, criado pelo Sphaira. Configuração
  do forwarder que ele usa: seleção de perfil desligada, espaço de endereço
  no padrão (16 bits), núcleo da CPU na pré-definição padrão (3), captura de
  tela/vídeo pode ficar ligada, SVC debug desligado. **Manter o padrão.**
  O forwarder guarda caminho (e nome/versão/ícone da época da criação): se o
  arquivo troca de conteúdo no mesmo caminho, o atalho abre a versão nova;
  o selo de versão do atalho pode ficar velho até recriar o forwarder.
- **Sphaira** é o gerenciador onde ele vê os `.nro`, cria forwarder e mexe em
  arquivos. Ele lista qualquer arquivo `.nro` que encontrar — por isso
  backup/pendente/slots **nunca** usam extensão `.nro` (senão aparecem como
  "várias versões do jogo", já aconteceu com 4 itens listados). A lista do
  Sphaira pode mostrar cache velho de versão; o que vale é a versão dentro
  do jogo.
- **Applet mode × aplicação:** abrir homebrew pelo álbum/applet dá pouca RAM
  (~200–400 MB); abrir em modo aplicação (title override segurando R sobre um
  jogo instalado, ou forwarder) dá quase toda a RAM (~3,1 GiB para o
  processo). Ele **não** abre em applet (reconhece o aviso) e já testou
  segurando R. O jogo nativo usa ~127 MB, então roda folgado nos dois, mas o
  caminho normal é aplicação/forwarder.
- **NPDM/permissões:** `.nro` homebrew não carrega NPDM (só ícone/NACP/romfs);
  permissão de serviço é herdada do processo que abre (Sphaira/hbmenu/
  forwarder). Comparação de metadados com o OQB Updater provou que
  empacotamento/permissão não era a causa das falhas de rede.
- **Vibração (HD Rumble via libnx hid):** `hidInitializeVibrationDevices` +
  `hidSendVibrationValues`, handles por controle/lado, padrões por segmentos
  com tempo (curto/forte/2 pulsos), respeitando o toggle das configurações e
  **falhando em silêncio** se o controle não suportar. Em duplas (Joy-Con
  separados), vibra no lado do jogador. Toggle nas configurações vibra na
  hora como prova — ele cobrou isso porque antes o botão não vibrava nada.
- **Memória:** ~116–135 MiB no menu/regras/config, estável navegando, 60 fps,
  boot < 1s. Se uma mudança fizer a memória crescer por clique/tela nova,
  é regressão grave: medir pelo log/contador interno antes de entregar.
- **Dock/TV:** render interno 1280×720 nítido; o console amplia para a TV.
  Não prometer 1080p interno sem verificar implementação e aparelho.

### Rede em camadas (por que "conectado" não quer dizer que o GitHub responde)

Explicação já dada ao dono e que continua valendo — são quatro degraus, e
qualquer um pode falhar sozinho:

1. **Wi-Fi associado** + endereço na rede de casa (o "conectado" do sistema).
2. **Traduzir o nome** (`github.com` → número do servidor): DNS. Foi o degrau
   que falhou nas primeiras versões: Wi-Fi 100%, IP/gateway/DNS presentes,
   mas o resolvedor do sistema (sfdnsres via `getaddrinfo`) não respondia ao
   jogo (timeout ~8s, `gai=11`, `errno=110`).
3. **Sair para a internet** pelo roteador. Já houve rede "zumbi": mostrava
   conectado, mas nada passava (nem gateway respondia, `errno=116` em tudo,
   broadcast saía e nada voltava). **Ligar/desligar o modo avião renegociou
   e destravou** — ritual prático conhecido dele.
4. **O servidor responder** com informação fresca. O GitHub tem cache de
   alguns minutos no arquivo de versão e o download redireciona para outro
   host no meio do caminho — cada redirecionamento é uma chance nova de
   falhar.

Agravante do Atmosphere: bloqueios de servidores da Nintendo (anti-ban) e o
caminho de rede do homebrew (diferente do dos jogos oficiais) podem
interferir de forma intermitente. Não é que o GitHub seja bloqueado de
propósito. A rede do jogo já funcionou perfeitamente em aberturas específicas
(pelo Sphaira com servidor no PC; pelo atalho após modo avião; manifest
respondendo em 0,07–0,36s) e já nasceu morta em outras, sem critério visível
— **rede intermitente é fato do ambiente dele**, e o jogo foi desenhado para
insistir sozinho (retry visível a cada ~20s por até ~10 min, botão para
forçar) em vez de culpar o usuário.

Inicialização de rede que funciona (não regredir):
`socketInitializeDefault()` **na main, antes do SDL e de qualquer thread**
(como os exemplos oficiais do libnx), `curl_global_init` 1× na main,
`nifmInitialize` + pedido de internet **mantido aberto** durante o uso da
rede (variante "2-pedido-nifm-aberto", travada em `rede-variante.txt` depois
de funcionar no aparelho), saída limpa com `nifmExit`/`socketExit` (sem
isso, o Sphaira mostrava "sem internet" depois de sair do jogo). Fechar o
pedido nifm antes de usar a rede derrubava a conexão (`ENETDOWN`).

---

## 5. Sistema de atualização completo (o coração do projeto)

Este sistema custou mais iterações que o jogo. Leia com atenção: cada regra
abaixo nasceu de uma falha real no aparelho.

### 5.1 Repositórios e canais

- **Código/modelo (privado):** `tennuca-star/the-resistance-switch` — código
  JS original + nativo. Privado porque tem o elenco da família e o código.
  O Switch **não** baixa dele (exigiria credencial; token embutido no jogo é
  proibido/inseguro — nunca fazer isso).
- **Downloads (público, só arquivos):**
  `tennuca-star/the-resistance-switch-downloads` — sem código-fonte, sem
  nomes dos primos. É a "vitrine" que o Switch baixa sem senha.
  - Canal antigo nx.js: `manifest.json` na main + Releases `v1.1.x`
    (Latest). **Congelado na v1.1.8. Não alterar.**
  - Canal nativo: **`manifest-nativo.json`** na main + Releases com tag
    **`nativo-vX.Y.Z`**, título `The Resistance Nativo vX.Y.Z`, asset com
    nome exato **`the-resistance-nativo.nro`**, **sem selo Latest** (para não
    deslocar a Release antiga).
- Publicação de Release/asset e edição do manifest público são feitas pelo
  navegador na conta do dono (o conector GitHub não cria repo nem Release —
  retornou 403). Código na main privada é publicado por snapshot só de
  arquivos de texto (sem `.nro`, `dist/`, `node_modules/` ou binários), com
  leitura de volta da versão no remoto.
- Organização/nomeação dos dois repos foi prometida ao dono e segue pendente;
  se fizer, não tornar o código público nem quebrar o canal de downloads.

### 5.2 Manifest nativo: campos e sanitização

`manifest-nativo.json` (um objeto JSON, campos atuais):

```json
{
  "buildDate": "2026-12-26",
  "changelog": "texto curto em pt-BR do que mudou",
  "sha256": "<64 hex minúsculos do .nro>",
  "sizeBytes": 9650898,
  "url": "https://github.com/tennuca-star/the-resistance-switch-downloads/releases/download/nativo-vX.Y.Z/the-resistance-nativo.nro",
  "version": "X.Y.Z"
}
```

O jogo saneia o manifest antes de confiar (`manifest_util.h`): versão no
formato X.Y.Z dentro de limites, `sizeBytes` entre 100 KB e 256 MB,
`sha256` com 64 caracteres hex, URL exatamente do repo público terminando em
`/the-resistance-nativo.nro` e sem `..`. Versão igual/menor nunca é
oferecida; pulo de várias versões instala direto a mais nova. Rejeição loga
**qual campo falhou** (desde a v0.3.5).

> **Lição do bug 25/26 (v0.3.2–v0.3.4):** a sanitização comparava o sufixo
> da URL com comprimento **25**, mas `/the-resistance-nativo.nro` tem **26**
> caracteres — toda URL válida era rejeitada como "manifest
> incompleto/inválido", mesmo com HTTP 200 e rede perfeita. O dono ficou sem
> conseguir atualizar e o log não dizia o campo. Correção na v0.3.5:
> comprimento via `strlen` da constante (sem número mágico), log do campo
> exato e teste host com o manifest real. **Regras que ficam:** nunca número
> mágico de comprimento; toda validação nova ganha teste com dado real;
> toda rejeição loga o motivo exato; e lembre que **uma versão instalada com
> bug no atualizador não consegue baixar a própria correção** — nesses casos
> é cópia manual única, dita com honestidade ao dono.

### 5.3 Modelo atual: launcher A/B + chave (desde a v0.3.3)

Trocar o arquivo `.nro` **em execução** (rename/sobrescrita do arquivo aberto
via forwarder) falhou repetido no aparelho (v0.2.1, v0.2.3, v0.3.2), mesmo
com promoção transacional, backup e verificação. O modelo atual é ideia do
dono ("chave ao fechar", pasta de atualizações), na linha de launchers/
updaters homebrew como o CNX Updater que ele citou: **quem atualiza não é o
arquivo rodando**.

- O **principal estável** `sdmc:/switch/the-resistance-nativo.nro` (o do
  atalho) é o launcher. Ao abrir, ele lê `the-resistance/chave.txt`
  (formato: `<slot> <versão> <slot-anterior> <versão-anterior>`) e faz
  chainload (`envSetNextLoad`) do slot ativo `jogo-a.atual` ou
  `jogo-b.atual`, com marcador de argumento para o slot saber que foi aberto
  pelo launcher. Sem chave, slot inválido ou sem suporte a chainload
  (`envHasNextLoad` falso): o principal roda o jogo ele mesmo
  (bootstrap/fallback honesto). Cópia manual mais nova por cima do principal
  vence chave velha (versão da chave ≤ principal = roda o principal).
- **Atualizar = gravar o slot INATIVO** (nunca o arquivo rodando nem o
  principal): baixa para temporário, confere tamanho exato + SHA-256 + magic
  `NRO0`, grava no slot parado, confere de novo, **vira a chave**
  (arquivo temporário + rename) e relança pelo principal. Falha antes de
  virar a chave = jogo atual intacto. O slot antigo continua lá como volta
  atrás imediata.
- Pendente encontrado no boot instala no slot inativo pelo mesmo caminho.
  Jornal de instalação, boot guard e rollback da v0.3.2 continuam valendo
  (ver matriz em 5.7).
- Hoje o slot troca o jogo inteiro (~9,6 MB, barato): atualização menor e
  "major" usam o mesmo caminho seguro. Se um jogo crescer muito (ele se
  preocupou com 100 MB gastando armazenamento), o passo seguinte combinado é
  pacote de arquivos específicos na pasta do jogo com manifest por arquivo
  (hash/tamanho) e a mesma chave virando a versão do pacote; major ocasional
  pode trocar o principal manualmente uma vez. Não baixar o arquivo inteiro
  à toa se ele crescer — foi prometido a ele.

### 5.4 Fluxo para o dono (o que ele vê)

1. Abre o jogo pelo atalho. Depois de ~5s de tela estável, o jogo verifica
   atualização sozinho em segundo plano (nunca trava o menu).
2. Se houver versão nova: **pop-up "nova versão, baixar agora? Sim/Não"**.
   Ele pode recusar; o botão **Verificar Atualização** força de novo e o
   pop-up reaparece mesmo após um "Não".
3. Aceitando: tela mostrando cada passo (baixando com progresso, conferindo,
   gravando slot, virando chave, reabrindo) e o jogo **relança sozinho** já
   na versão nova. Sem copiar arquivo, sem fechar/abrir na mão.
4. Sem internet/erro: status honesto no menu (ícone Wi-Fi por cor), retry
   automático visível, mensagem calma — nunca derruba o jogo nem a conexão
   do console, nunca silêncio longo sem explicação.

### 5.5 Rede da atualização: ordem, cache e download

- **GitHub direto primeiro** (manifest raw, DNS do sistema — caminho rápido
  que já respondeu em 0,07s); resolução em camadas (DNS UDP manual para
  DNS do sistema/8.8.8.8/1.1.1.1, depois DoH por IP literal com TLS
  verificado, resolvedor do sistema por último) só se o direto falhar.
  IP resolvido entra no curl via `CURLOPT_RESOLVE`, mantendo SNI/Host e
  verificação TLS — **TLS nunca é desligado, nenhum token embutido**.
- **Servidor no PC só como reserva** se o GitHub não responder (ver 5.8).
  Nunca perguntar ao PC primeiro: já aconteceu de o servidor servir manifest
  velho em cache e o pop-up nunca aparecer.
- **Cache do GitHub:** o raw pode servir o manifest antigo por alguns
  minutos mesmo com `?t=` de cache-bust; o jogo também manda
  `Cache-Control: no-cache`/`Pragma: no-cache`. Na prática, o dono já sabe:
  **esperar uns 2–5 minutos** depois de publicar para o pop-up aparecer.
  Não declarar "não funciona" antes disso, e conferir o manifest público
  por fora (sem login) antes de culpar o jogo.
- **Download:** tentativa 1 **sem pin de DNS** (igual ao manifest que
  funciona; pin do host de redirect `release-assets.githubusercontent.com`
  pode entregar IP velho do CDN e quebrar só o download), pin só na
  tentativa 2. Loga código curl, HTTP, redirects, bytes e host final **sem
  token assinado da URL**. Redirect só HTTPS e só para hosts do GitHub.
  Stream com teto no tamanho do manifest (não enche o cartão), espaço livre
  conferido antes (`statvfs`, exige ~3× o arquivo), B cancela.
- **Retry:** verificação repete a cada ~20s por até ~10 min enquanto o jogo
  estiver aberto, com status e contagem regressiva visíveis; cada tentativa
  re-pede a conexão ao sistema (pedido nifm novo, mantido aberto); 2 falhas
  seguidas no probe reinicializam o socket entre tentativas (só na thread de
  verificação; download e saída esperam essa thread terminar).

### 5.6 Status honesto de rede (v0.3.4)

`updateNetState()`: **verde só quando o GitHub respondeu** ("Conectado ·
atualizado" / "Nova versão"); **âmbar pulsante** verificando ou "GitHub sem
responder" (rede de pé, manifest mudo — exatamente o caso que ele viu e
reclamou); **vermelho com risco** "Sem rede" (probe falhando). Texto curto
na pílula da home, ícone Wi-Fi desenhado. Nunca dizer "conectado" antes da
verificação responder de verdade.

### 5.7 Matriz de cenários / rollback (auditoria da v0.3.2, continua valendo)

| Cenário | Comportamento esperado |
|---|---|
| Download parcial/corrompido | Tamanho exato + SHA-256 + magic `NRO0`; falhou, descarta temporário, versão atual intacta |
| Stream maior que o manifest | Teto na escrita aborta (não enche o cartão) |
| Cartão cheio | Espaço livre conferido antes (~3× o arquivo); erro de escrita aborta |
| Manifest velho/cache | Cache-bust + no-cache; versão igual/menor nunca oferece; pulo de versões instala a mais nova |
| Manifest corrompido/hostil | Sanitização de versão/tamanho/SHA/URL; rejeição loga o campo exato |
| Queda de energia/fechar no meio | Jornal `instalacao-jornal.txt` antes de mexer; boot seguinte conclui ou restaura; órfãos (`.part`, `.new`, pendente sem meta, meta sem pendente) limpos no boot, sem acumular e sem listar no Sphaira |
| Falha em rename/cópia | Fallback cópia/sobrescrita onde aplicável; verificação pós-troca; falha restaura backup/slot anterior |
| Pendente que sempre falha | Contador de tentativas na meta; na 3ª falha descarta o pendente (atual/backup intactos) |
| Meta corrompida | Descarta pendente+meta, mantém atual (não retenta pra sempre) |
| Versão nova crasha no boot | Marcador `boot-ok` quando o menu fica de pé; 2 boots sem marcador = rollback automático para a versão anterior + relança |
| `envSetNextLoad` indisponível | Tela honesta pedindo fechar/abrir; arquivo já trocado/chave já virada |
| `argv0` ≠ caminho do atalho | Promove/sincroniza o caminho estável `sdmc:/switch/the-resistance-nativo.nro` |
| Troca de versão/tema/fonte | Marcador `versao-instalada.txt` invalida caches conhecidos; save/config/log/variante de rede **nunca** são tocados |
| Janela sem arquivo original | No modelo A/B não existe (principal nunca é substituído); no fallback antigo, só entre dois renames seguidos — recuperação manual renomeando `backup-nativo.bak` no Sphaira |

Save (`partida-salva.txt`), configurações (`configuracoes.txt`), log e
variante de rede vivem na pasta única e **nunca** são tocados pela
atualização. Fonte/tema/sprites vão no romfs dentro do arquivo: trocam
junto, nunca desencontram.

### 5.8 Log automático e servidor no PC (reserva)

- **Log automático:** 1× por abertura depois da verificação e **reenviado
  após cada tentativa de instalação** (sucesso ou falha, com linhas de
  download/instalação/errno — antes ele só ia na verificação e a falha de
  instalação era invisível). POST só de diagnóstico técnico (versão,
  timestamp, diag de rede/instalação, trecho do log local), limite de
  tamanho, **IPs locais redigidos, sem nomes de jogadores, sem segredos**,
  falha silenciosa, em segundo plano. Canal: tópico longo/aleatório num
  serviço de notificação (ntfy). **O valor do tópico fica em
  `native/log-topic.local.txt`** (e em `servidor-pc/log-topic.txt`); não
  reproduzir em guia, Release, manifest, repo público ou mensagem pública.
  Limite honesto: o `.nro` público contém o tópico embutido (quem extrair,
  vê — por isso o log é só diagnóstico de baixo risco). Coleta já funcionou
  pelo navegador ao vivo; coleta direta de algumas máquinas pode ser
  bloqueada por proxy/política — verificar a rota antes de prometer.
  Log local em `sdmc:/switch/the-resistance/diagnostico-nativo.log` (com
  fsync a cada linha completa, para não perder o fim se ele sair antes) é a
  reserva; painel REDE na tela é a outra reserva (foto).
- **Servidor no PC (ideia dele, zero configuração):** programinha Python
  (só stdlib) em `servidor-pc/`; ele abre com duplo clique, sem digitar IP.
  O jogo grita na rede local (broadcast UDP de descoberta) e o PC responde
  sozinho; o servidor recebe o log (salva em `logs/` e encaminha para
  coleta), baixa manifest/arquivo do GitHub público **sempre fresco, sem
  cache** (cache de manifest já quebrou a prova de atualização uma vez),
  confere tamanho/SHA e serve ao Switch pela LAN, registrando cada pedido
  com hora. URL vinda do PC é validada no jogo (só IP privado + porta
  esperada + caminho exato) e o download LAN passa pelas mesmas conferências.
  Fora de casa/PC desligado, esse caminho não existe e vale o GitHub direto.
  **Não publicar servidor nem tópico no repo público.** FTP/MTP do Sphaira é
  só rede local e a IA não alcança — não é caminho de coleta.


---

## 6. Estado atual por versão (até a v0.3.5) e pendências

Resumo; o detalhe com logs reais está em `native/README.md` e
`RELATORIO-CORRECOES.md`. Todas as datas são 26/12/2026 (o projeto inteiro
nasceu e foi iterado nesse dia, com testes reais do dono entre versões).

### Era nx.js (jogo JS, arquivo `the-resistance-switch.nro`, ~57 MB)

- **v1.0.0:** versão original do dono. Fechava em ~10s no aparelho.
- **v1.1.0:** auditoria completa (regras conferidas, bugs de pausa apagando
  papéis, ritual que não revelava, voto secreto visível na TV, multi-controle
  travando, save sem validação etc.), teto ~30 fps de desenho, 72/72 testes.
  No aparelho: ~30% mais rápido, ainda fechava em ~7s.
- **v1.1.1:** modo seguro (CPU, JIT off) + log automático com heartbeat +
  contador na tela. Log provou vazamento de ~700 MiB/s na tela inicial.
- **v1.1.2:** GC forçada, redesenho só quando muda, emergência por memória,
  log detalhado. Durou ~12s; cada frame desenhado somava ~70 MiB permanentes.
- **v1.1.3:** tela parada não redesenha, fonte do sistema, heap do motor
  limitado. Parado estabilizou, mas cada tela nova acumulava (1.030→1.228 MiB
  abrindo regras/config).
- **v1.1.4:** cache de telas em bitmap + render econômico. 100+ cliques →
  1.835 MiB. Ainda acumulava.
- **v1.1.5:** loading pré-renderizando estados + cache versionado em pasta +
  meia resolução. Borrado (rejeitado), RAM alta, **mas o atualizador pela
  rede funcionou** pela primeira vez. Log: cache hit=0 sempre (chave incluía
  emergência/controles), +~100 MiB por desenho, 1,8 GiB em 17s.
- **v1.1.6:** resolução cheia 720p, renderer GPU, sem pré-render. Atualizar
  pelo botão falhou com erro de conexão naquela abertura.
- **v1.1.7:** chave de cache corrigida (hit=288, miss=16, hits custando 0),
  pasta única `the-resistance/`, log único com informações do sistema,
  atualizador com 3 tentativas. Cada estado novo ainda custava +~114 MiB.
- **v1.1.8:** base única por tela + foco como moldura. **Tela de erro do
  Atmosphere no aparelho.** Virada para o nativo decidida com o dono.

### Era nativa (arquivo `the-resistance-nativo.nro`, ~9,4–9,65 MB)

- **v0.1.0:** protótipo só do menu (libnx+SDL2). Fechou em ~2s sem mostrar a
  tela (log de 3 linhas). Faltava `-lpthread`, heap sem limite, rede cedo
  demais.
- **v0.1.1:** log passo a passo com fsync, tela mínima antes de tudo, heap
  256 MiB, rede atrasada e à prova de falha + `.nro` de sanidade separado.
  **Abriu e rodou com no máximo ~127 MB.** Caminho nativo provado.
- **v0.1.2:** atualizador completo no canal `manifest-nativo.json` (pop-up
  Sim/Não, download com progresso, conferências, backup, troca do arquivo
  aberto) + rótulo NACP correto. Rede: DNS do GitHub não resolvia.
- **v0.1.3:** socket padrão + nifm pedindo/esperando internet + diagnóstico
  de rede completo. Wi-Fi conectado 3/3 com IP/gateway/DNS, mas DNS do
  sistema não respondia ao jogo.
- **v0.1.4:** rede em camadas (DNS UDP manual, DoH por IP, sistema por
  último) + **log automático** (pedido dele). Log provou que nenhuma
  conexão saía do app naquela abertura (`ENETDOWN` progressivo) e o Sphaira
  ficava "sem internet" depois de sair.
- **v0.1.5:** 6 variantes de inicialização de rede, uma por abertura,
  avançando sozinhas e travando na que funcionasse. Log da época não tinha
  linhas de rede (diagnóstico só gravado no fim).
- **v0.1.6:** log incremental com fsync + **servidor no PC zero-config**
  (descoberta LAN automática, log e atualização pela rede de casa).
- **v0.1.7:** painel REDE na tela (foto em vez de arquivo), descoberta
  periódica, socket sempre na main antes do SDL, saída limpa de rede.
  **Sucesso:** pelo Sphaira tudo conectou (probe 0,02s, servidor achado,
  log chegou, variante 2 travada); pelo atalho, naquela abertura, nada
  voltava. Hipótese da época: forwarder sem rede — depois se viu que a rede
  é intermitente nos dois jeitos; não tratar atalho como causa única.
- **v0.1.8:** prova do pop-up (selo verde). Falhou: servidor no PC serviu
  manifest velho em cache e o GitHub direto nunca foi consultado.
- **v0.1.9:** GitHub direto primeiro, PC só reserva, servidor sem cache,
  status visível no menu, log direto primeiro.
- **v0.2.0:** retry persistente e visível (~20s, até ~10 min), status sempre
  na tela. **Prova real:** após modo avião, abriu pelo atalho normal e
  mostrou "jogo atualizado" — rede e atalho funcionando.
- **v0.2.1:** menu em cartinhas verticais + botão **Verificar Atualização**.
  Pop-up baixou, **instalação deu erro** (trocar arquivo em execução).
- **v0.2.2:** instalação adiada (baixa → fecha/abre instala → fecha/abre
  roda), errno em cada passo. Ele copiou manualmente e instalou.
- **v0.2.3:** sem contador, sem banner, cartinhas polidas, fecha sozinho
  para instalar. Instalação travou na tela mínima e não trocou o original;
  ele abriu o pendente direto pelo Sphaira e viu 4 itens listados.
- **v0.2.4:** redesign com skills de design + instalador em thread com tela
  "INSTALANDO...", backup/pendente escondidos do Sphaira. Instalou manual,
  abriu pelo atalho, gostou de animações/fonte dos cards; pediu fonte maior,
  configurações limpas e o jogo completo.
- **v0.3.0:** **jogo completo jogável** (núcleo portado e testado, setup com
  18 primos, partida de ponta a ponta, save/continuar, home hub banner +
  cartões horizontais, configurações sem volume/gráficos, vibração real com
  código por papel). Atualizador da época ainda falhava ao trocar o original.
- **v0.3.1:** promoção transacional + relançamento via `envSetNextLoad`.
  Instalada manualmente por ele; rede/manifest respondendo.
- **v0.3.2:** auditoria de todas as possibilidades do atualizador (matriz da
  §5.7): órfãos, espaço em disco, jornal de instalação, rollback por boot
  guard, configurações persistentes. **Introduziu sem querer o bug 25/26**
  na sanitização do manifest.
- **v0.3.3:** **launcher A/B + chave** (nunca troca o arquivo rodando),
  observabilidade total (tela de passos, erro exato, log pós-tentativa),
  download sem pin na tentativa 1, manifest no-cache. Instalada manualmente
  por ele como principal/lançador. Mas herdou o bug 25/26: manifest chegava
  HTTP 200 e era rejeitado, então o pop-up da v0.3.4 nunca apareceu.
- **v0.3.4:** status de rede honesto com ícone Wi-Fi por cor, home repaginada
  (nome gigante, Nova Partida dominante, motion), botões em cruz estilo
  Zelda por posição. Publicada, mas a v0.3.3 instalada não conseguiu
  enxergá-la pelo bug 25/26.
- **v0.3.5:** correção urgente do bug 25/26 (`manifest_util.h` testável, log
  do campo que falhou, teste com manifest real). Build de 9.650.898 bytes,
  staging pronto. **A v0.3.3 instalada não se atualiza sozinha por esse bug:
  cópia manual única da v0.3.5 por cima do principal.** Depois disso, a
  prova do pop-up/launcher A/B fica para a **v0.3.6**.

### Pendências e próximos passos combinados

1. **Instalar a v0.3.5 manualmente uma vez** (baixar da Release
   `nativo-v0.3.5` quando publicada e copiar por cima de
   `sdmc:/switch/the-resistance-nativo.nro`), abrir pelo atalho e confirmar
   versão/home/Wi-Fi/botões em cruz.
2. **Publicar uma v0.3.6 de prova** (mudança visível pequena) e testar o
   ciclo completo sem copiar nada: pop-up ou botão → baixa → grava slot
   inativo → vira chave → relança sozinho na versão nova, um arquivo só no
   Sphaira, log pós-tentativa chegando. Só depois disso declarar o
   atualizador provado.
3. **Jogar uma partida completa de verdade** com ele/família e colher o
   veredito: fluxo, fonte, motion, vibração do papel no controle, bots,
   multi-controle/duplas, save/continuar. Áudio nativo ainda é etapa futura
   do plano original (sons PCM via SDL), se ele quiser.
4. **Organizar/nomear os dois repositórios** do GitHub como prometido, sem
   tornar código público nem quebrar o canal de downloads.
5. Itens abertos sem cobrança repetida: crash report do Atmosphere da era
   nx.js nunca enviado (não é mais necessário); balanceamento dos bots
   (espiões vencendo demais em simulação) só se ele pedir; servidor no PC
   corrigido sem confirmação de instalação dele (é só reserva).

### Ideias futuras dele (registradas, não prometer prazo)

- Outros jogos na mesma base: **xadrez, damas, air hockey, tênis** —
  reutilizar launcher A/B + chave, manifest, log automático, tela de passos,
  botões em cruz, status Wi-Fi honesto e o molde de telas; trocar pasta do
  jogo, nome do arquivo, manifest/canal e o núcleo/regras.
- Primo instalando fácil: 1 arquivo copiado, atalho criado uma vez, depois
  só pop-up. Qualquer fricção nova nesse caminho é regressão.
- Atualizações menores por arquivos específicos se o jogo crescer, com
  "major" ocasional (ver §5.3). Tema/interface totalmente novos iterando a
  pedido dele, sempre atualizando pelo console.
- Como melhorar sem ele pedir: só sugestões pequenas e reversíveis, uma por
  vez, mostrando resultado. Ele pediu proatividade alta em geral, mas neste
  projeto o combinado é ele aprovar vendo; nada de empilhar sistema novo.

---

## 7. Checklist para outra IA fazer uma alteração segura

### Antes de mexer

- [ ] Ler este guia + `native/README.md` + o trecho relevante de
      `RELATORIO-CORRECOES.md` + o código que vai tocar.
- [ ] Confirmar qual versão está **instalada no aparelho dele** e qual está
      **publicada** no canal — são coisas diferentes, e bug na versão
      instalada pode impedir ela de baixar a correção.
- [ ] Reproduzir/entender a causa com evidência (log automático, painel REDE,
      foto da tela, teste host) antes de corrigir. Não culpar rede/internet
      dele sem evidência daquela abertura.
- [ ] Se a mudança é visual: comparar com a referência aprovada no tamanho
      real (720p handheld e TV), fonte grande, safe zone, foco óbvio, rodapé
      com botões em cruz. Nada genérico/cartunesco, nada borrado.

### Implementando

- [ ] Regra/bot/save/manifest: mexer no núcleo header-only ou no util
      testável, **com teste host novo/ajustado primeiro**; rodar
      `test_core` e `test_manifest` até 0 falhas.
- [ ] Tela/fluxo: manter 1 controle funcionando, segredos só segurando (A),
      cortina no voto secreto, pausa/save íntegros, vibração respeitando o
      toggle e falhando em silêncio.
- [ ] Rede/atualização: não regredir inicialização (socket na main antes do
      SDL, pedido nifm mantido aberto, saída limpa), GitHub direto primeiro,
      PC reserva, TLS sempre verificado, nenhum token/segredo embutido além
      do tópico de log já existente, log de cada passo com errno e motivo
      exato de qualquer rejeição.
- [ ] Nunca trocar o arquivo em execução nem o principal do atalho:
      atualizar é gravar slot inativo e virar a chave.
- [ ] Backup/pendente/slot nunca com extensão `.nro`; tudo do jogo na pasta
      única; save/config/log/variante nunca tocados pela atualização.
- [ ] Sem número mágico de comprimento/índice: usar `strlen`/constantes e
      teste com dado real (lição 25/26).

### Versão, build e staging

- [ ] Subir a versão em **todos** os pontos: `APP_VERSION` no
      `native/Makefile`, `kVersion` em `native/src/main.cpp`,
      `kLocalVersion`, User-Agent e mensagem de descoberta em
      `native/src/update_check.cpp`. Conferir no binário depois.
- [ ] Compilar com a toolchain (§2.3), build limpo se trocou versão/ícone/
      romfs. Conferir tamanho, SHA-256, magic `NRO0` e rótulo NACP.
- [ ] Atualizar `native/README.md` e `RELATORIO-CORRECOES.md` com o que
      mudou, por quê e qual evidência sustenta.
- [ ] Preparar staging em `~/workspace/the-resistance-downloads-staging/`:
      `manifest-nativo.json` (versão, URL da tag `nativo-vX.Y.Z`, tamanho e
      SHA exatos do build, changelog curto em pt-BR, buildDate) +
      `RELEASE-nativo-vX.Y.Z.md`. **Sem tópico, sem IPs, sem nomes da
      família** no staging público.

### Publicando (só com autorização do dono para aquela versão)

- [ ] Criar a Release `nativo-vX.Y.Z` no repo público de downloads, título
      `The Resistance Nativo vX.Y.Z`, notas curtas em pt-BR, asset com nome
      exato `the-resistance-nativo.nro`, **sem selo Latest**.
- [ ] Só depois da Release existir, atualizar `manifest-nativo.json` na main
      do repo público apontando para ela. **Não alterar `manifest.json`**
      antigo. Conferir o manifest público sem login (versão/tamanho/SHA/URL).
- [ ] Avisar o dono do cache: pop-up pode levar 2–5 minutos para aparecer.
      Roteiro para ele em passos curtos: abrir pelo atalho → pop-up ou botão
      Verificar → Sim → relança sozinho → conferir a mudança combinada.
- [ ] Coletar o log automático depois do teste dele e confirmar versão/rede/
      instalação pelas linhas reais — não declarar sucesso sem essa evidência
      ou sem o relato dele.

### O que nunca fazer

- Nunca embutir token, senha ou credencial no jogo; nunca desligar
  verificação TLS; nunca publicar código/nomes da família/tópico de log/IPs
  locais no repo público, em Release ou em manifest.
- Nunca mandar `.nro` no chat como caminho normal (só GitHub/pop-up; exceção
  pontual só com escolha dele) e nunca pedir para ele ficar mandando log
  manualmente se o automático pode coletar.
- Nunca apagar o projeto JS/modelo, o canal antigo ou arquivos do cartão
  dele sem ele pedir; nunca apagar o arquivo original antes de a troca estar
  provada (o atalho aponta para ele).
- Nunca reintroduzir contador/banner, fonte pequena, meia resolução,
  volume/gráficos nas configurações ou texto "(A)/(B)" sem a cruz por
  posição — tudo isso ele já pediu para tirar/trocar.
- Nunca prometer que resolveu antes do teste no hardware; se a versão
  instalada não consegue baixar a correção, dizer isso com honestidade e
  dar o roteiro manual único, curto e exato.

---

## 8. Resumo de uma página (para colar no começo de outra conversa)

The Resistance Switch é um homebrew nativo (libnx + SDL2, ~9,6 MB, ~127 MB de
RAM, 720p nítido) do Thiago para jogar dedução social com os primos, não para
vender. A era nx.js foi abandonada porque o motor vazava ~100 MiB por tela
nova e fechava o jogo; o núcleo de regras/bots foi portado de JS para
`native/src/game_core.h` com 480 simulações e 2.290 verificações. O jogo
completo funciona: setup com elenco fixo de 18 primos, modos Clássico/
Completo com papéis especiais, revelação secreta segurando (A) com vibração
por time/papel, equipe, votação com cortina, missões, assassinato, revanche,
pausa e auto-save. Home em hub com Nova Partida dominante, fonte grande,
botões em cruz por posição (controles Switch/Xbox), sem contador/banner,
status Wi-Fi honesto por cor. Atualização é o coração: launcher estável no
atalho + dois slots A/B + chave na pasta única — baixar grava o slot parado,
confere tamanho/SHA/magic, vira a chave e relança sozinho, nunca troca o
arquivo rodando; canal público é `manifest-nativo.json` + Releases
`nativo-vX.Y.Z` no repo `tennuca-star/the-resistance-switch-downloads`
(código fica no repo privado homônimo sem "-downloads"); GitHub direto
primeiro, servidor no PC zero-config só reserva, retry visível, log
automático de diagnóstico (tópico guardado em arquivo local, nunca
publicar), rollback por boot guard e matriz de cenários auditada. Rede no
Atmosphère dele é intermitente em camadas (Wi-Fi ≠ DNS ≠ saída ≠ cache do
GitHub; modo avião já destravou rede "zumbi"). Estado: v0.3.5 corrige o bug
25/26 que fazia o jogo rejeitar toda atualização válida; a v0.3.3 instalada
precisa de cópia manual única da v0.3.5, e a prova do pop-up/launcher fica
para a v0.3.6. Falar com ele em pt-BR com "você", direto e visual, uma
decisão por vez, sem prometer antes do teste no aparelho. A base deve servir
para os próximos jogos dele (xadrez, damas, air hockey, tênis) e para um
primo instalar copiando um arquivo e depois só aceitando o pop-up.
