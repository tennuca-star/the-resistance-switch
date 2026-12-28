> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# The Resistance (Switch) — Relatório de correções v1.1.0

Data: 26/12/2026 · Publicação aprovada pelo Thiago em 26/12/2026: ele baixa
esta versão do GitHub, copia para o Switch uma vez na mão e, a partir dela,
atualiza só pelo botão dentro do jogo (sem servidor no PC).

## O que o jogo é e como funciona

É o jogo de dedução social **The Resistance** para jogar com os primos na TV:
5 a 10 jogadores, elenco fixo de 18 primos (dá para trocar nomes e colocar
bots), 2 modos (Clássico e Completo, com Comandante, Guarda-Costas, Assassino,
Falso Comandante, Espião Infiltrado e Espião Cego). Funciona com 1 controle
passando de mão em mão ou com até 8 controles votando ao mesmo tempo. Tem
pausa com salvamento automático (pode fechar e continuar depois) e roda como
homebrew `.nro` no Switch OLED desbloqueado, com o mesmo visual do HTML que
você aprovou no PC.

## O problema nº 1: travava e fechava em ~10 segundos

**Não era falta de memória RAM.** Você abre no modo completo (pelo atalho),
onde sobra memória. O problema era o jogo redesenhar a tela inteira 60 vezes
por segundo do jeito mais pesado possível:

- O fundo com degradês era recalculado do zero a cada frame (2,65 telas de
  pintura por frame; na TV, em 1080p, mais que o dobro).
- O brilho dourado do botão focado usava um efeito de borrão (`shadowBlur`)
  refeito a cada frame — um dos efeitos mais caros que existem.
- As letras eram pedidas com uma lista enorme de fontes que nem existem no
  Switch, dezenas de vezes por frame.
- Se qualquer erro acontecesse, o jogo congelava/fechava para sempre, porque
  o loop principal não tinha proteção. Um suspeito forte: o som, que nasce
  no primeiro aperto de botão.
- O arquivo de configuração `nxjs.ini` estava na pasta errada e vazio — ou
  seja, não servia para nada.

### O que foi corrigido (sem mudar o visual que você aprovou)

1. **Fundo pré-desenhado**: o fundo bonito agora é desenhado 1 vez e reaproveitado.
2. **Brilho sem borrão**: mesmo brilho dourado, feito com camadas transparentes leves.
3. **Degradês e fontes reaproveitados**, com nomes de fonte curtos que o Switch entende.
4. **Loop blindado**: se der um erro, o jogo não fecha mais; ele anota o erro
   em `sdmc:/switch/the-resistance-erro.log` e continua respondendo ao controle.
5. **Desenho limitado a ~30 fps no Switch** (você autorizou em 26/12/2026):
   é um jogo de tabuleiro com pouca animação, então desenhar 60 vezes por
   segundo só pesava no aparelho. As animações continuam existindo, o
   controle continua respondendo a cada instante — só o desenho cai para
   30 vezes por segundo, metade do trabalho.
6. **Sprites** carregam 2 por vez (antes eram 12 de uma vez na abertura) e são
   desenhados em posições inteiras.
7. **`nxjs.ini` de verdade** dentro do `.nro`, com as seções que o nx.js lê.

## O problema nº 2: atualização do jeito que você queria

Antes: precisava deixar o PC ligado rodando um servidor e digitar o IP dele
no Switch. E pior: a atualização gravava por cima do único arquivo do jogo,
sem cópia de segurança — se caísse no meio, o jogo morria.

Agora, dentro do jogo: **ATUALIZAÇÕES → Verificar Atualização no GitHub →
Baixar e Instalar**. Um botão, sem PC. E a instalação ficou à prova de falha:

1. Baixa para um arquivo temporário, sem tocar no jogo atual.
2. Confere tamanho exato e a "impressão digital" (SHA-256) do arquivo.
3. Guarda a versão atual como backup jogável
   (`the-resistance-switch-backup.nro`, aparece no Homebrew Menu).
4. Só então troca — e troca exatamente o arquivo que o seu atalho abre.
5. Se qualquer coisa falhar no meio, o jogo anterior continua intacto.

O servidor do PC virou **Plano B** (continua existindo, na mesma tela).

### Decisão que só você pode tomar (importante)

Seu repositório do código é **privado**, então o Switch não consegue baixar
dele sem senha — e colocar senha/token dentro do jogo é proibido, porque
qualquer pessoa extrai do arquivo. A solução pronta no código é um
**repositório público só de downloads** (sem código-fonte e sem os nomes dos
primos), chamado `the-resistance-switch-downloads`, com um `manifest.json`
apontando para o `.nro` publicado. Enquanto ele não existir, o botão mostra
erro de conexão e o Plano B (PC) funciona. Alternativas: tornar o repositório
atual público (expõe código e nomes da família — não recomendo) ou seguir só
com o Plano B.

## Outros problemas sérios encontrados e corrigidos

1. **Mexer no volume na pausa apagava os papéis de todo mundo** e quebrava a
   partida (e o salvamento). Corrigido: configurações não mexem mais no elenco
   no meio do jogo.
2. **Modo "olhos fechados"**: ninguém sabia o próprio papel. Agora cada um vê
   o papel no controle primeiro, e o ritual vem depois.
3. **Voto secreto aparecia na TV** enquanto a pessoa escolhia. Agora tem a
   mesma cortina dos outros segredos: passe o controle e segure (A).
4. **Multi-controle travado**: com 1 controle só, a votação emperrava; com
   9–10 jogadores, os últimos nunca votavam; nas duplas, os dois votavam
   sempre igual. Tudo corrigido (duplas: A/B = primeiro, X/Y = segundo).
5. **Save corrompido** podia travar o jogo em loop. Agora ele é conferido por
   inteiro ao retomar; se estiver ruim, é descartado sem quebrar nada.
   Retomar também não troca mais o elenco na revanche.
6. **Fechar no meio da fase** repetia decisões secretas (dava até para trocar
   a carta de missão). Agora salva após cada decisão secreta.
7. **Líder bot** podia montar equipe errada se alguém tocasse na tela durante
   a espera, e até travar a partida. Corrigido.
8. **Bots mais espertos e justos**: líder espião agora leva aliado na missão 4
   (antes era impossível sabotar), bot não sabota em dobro quando um humano já
   sabotou, Comandante bot não "esquece" espião conhecido, e o Assassino bot
   não usa informação que ele não tem.
9. **Builds protegidos**: os scripts agora conferem sintaxe, nomes repetidos
   e arquivos esquecidos antes de gerar qualquer coisa; os atalhos `.bat`
   param e avisam se algo falhar (antes diziam "Pronto!" mesmo com erro).

## O que foi testado

- Testes automáticos: **72/72 passando** (antes eram 33). Entraram 39 testes
  novos cobrindo desempenho, atualizador seguro, regras, save, bots e builds.
- Simulação de centenas de partidas completas (5–10 jogadores, 2 modos):
  nenhuma travou.
- Builds gerados: HTML offline (819 KB) e `.nro` v1.1.0 já com o limite de
  30 fps (57.118.278 bytes, SHA-256
  `cfe361eedd073c07ad4c9c78cc763e406534a180842cb44d8fd686b7bb8b0a9c`).
  Os 57 MB são o motor nx.js embutido; o jogo em si tem menos de 1 MB.
- Todos os 77 arquivos do repositório foram baixados, incluindo ícone e
  sprites (nada faltou).

## O que NÃO deu para testar sem o seu Switch

- Se o travamento sumiu de verdade no aparelho (só o hardware confirma).
- Se o fundo pré-desenhado usa o caminho rápido no nx.js do seu Switch
  (se não usar, o jogo volta ao desenho direto automaticamente, sem quebrar).
- O download direto do GitHub no aparelho (precisa do repositório público de
  downloads criado e do Wi-Fi do Switch).
- 1 Joy-Con deitado (horizontal): as direções podem ficar trocadas; só
  testando no aparelho para saber.

### Perguntas-teste para você (quando testar a v1.1.0)

1. Abrindo pelo seu atalho, o jogo passa de 1 minuto na tela inicial sem
   travar/fechar? E navegando nos menus?
2. Se ainda fechar: existe o arquivo `sdmc:/switch/the-resistance-erro.log`
   ou `sdmc:/switch/nxjs-debug.log`? Me mande o conteúdo que eu descubro a causa.
3. Você joga mais no portátil ou na TV (dock)? Isso muda o peso da tela.

## Como instalar esta versão (uma última vez na mão)

1. Baixe `the-resistance-switch.nro` do repositório público de downloads
   (`the-resistance-switch-downloads`, aba Releases) — ou use o arquivo
   entregue junto deste relatório.
2. Copie para o cartão microSD em `sdmc:/switch/the-resistance-switch.nro`,
   substituindo o arquivo atual (o seu atalho continua valendo, porque ele
   aponta para esse mesmo arquivo).
3. Abra pelo seu atalho e deixe o jogo aberto por 1 minuto na tela inicial,
   navegando nos menus: ele não pode travar nem fechar.
4. Se ainda fechar, me mande o conteúdo de
   `sdmc:/switch/the-resistance-erro.log` (e/ou `nxjs-debug.log`), se existir.
5. Da próxima versão em diante, nada de copiar na mão: dentro do jogo,
   **ATUALIZAÇÕES → Verificar Atualização no GitHub → Baixar e Instalar**.
   Tem atualização, atualiza; não tem, ele avisa e não mexe em nada.

---

## v1.1.1 — modo seguro + log automático (26/12/2026)

### O que o teste real da v1.1.0 mostrou

- Pelo atalho: o jogo ficou ~30% mais rápido, mas fechava limpo em ~7s,
  sem responder ao controle e sem tela de erro do sistema.
- Segurando R sobre o próprio jogo (portátil): deu para entrar nas
  configurações, mas a tela congelou, os controles pararam de ser
  reconhecidos e as animações sumiram. O menu de energia do sistema
  abria normalmente — ou seja, não era o console inteiro travado.
- A falta da tela de seleção de perfil é normal em homebrew e não é a causa.

Hipótese: o caminho pesado do motor nx.js (JIT completo + desenho por GPU,
com cache gráfico de até 512 MiB) satura/morre por dentro no aparelho e o
processo sai limpo, sem erro do sistema.

### O que mudou na v1.1.1

1. **Modo seguro padrão**: desenho por CPU e motor sem JIT
   (`romfs/nxjs.ini`: `mode=cpu`, `jit=off`). Trade-off: um pouco mais
   lento por dentro, mas é jogo de tabuleiro a 30 fps — estabilidade primeiro.
2. **Log automático** em `sdmc:/switch/the-resistance-diagnostico.log`:
   novo a cada abertura, 1 linha por segundo no primeiro minuto e depois
   a cada 10s até 10min — tempo aberto, tela, frames desenhados, último
   botão, nº de controles, erros e memória (se o motor informar).
3. **Contador na tela** (inicial e configurações): segundos aberto e
   último botão reconhecido, ex.: `diag 12s - botao: Baixo`.
4. **Sprites adiados** em 2,5s para não decodificar imagens junto com o
   primeiro desenho; o desenho vetorial cobre o começo.

Testes: 78/78. `.nro` v1.1.1: 57.125.782 bytes, SHA-256
`f1db3fb38619c50d8ef6d5d2de6a7e663163a67ae641c13585e302e1d06a7e3e`.

### Como testar a v1.1.1

1. Instale por cima do arquivo atual em
   `sdmc:/switch/the-resistance-switch.nro` (ou atualize pelo botão,
   quando a Release v1.1.1 estiver publicada).
2. No portátil, abra pelo atalho e observe o contador no canto superior
   esquerdo: ele precisa passar de 60s e o botão mostrado precisa mudar
   quando você apertar direcional/A/B. Entre nas configurações também.
3. Repita abrindo segurando R sobre o jogo e compare.
4. Se travar/fechar, anote o último número do contador e mande o conteúdo
   de `sdmc:/switch/the-resistance-diagnostico.log` (e, se existirem,
   `the-resistance-erro.log` e `nxjs-debug.log`).

---

## v1.1.2 — vazamento de memória confirmado e corrigido (26/12/2026)

### O log real da v1.1.1 (portátil, tela inicial)

```
t=0s tela=TITLE frames=0  botao=nenhum controles=0 memoria=externalMemory=2MiB,nativeHeapUsed=106MiB
t=1s tela=TITLE frames=10 botao=nenhum controles=1 memoria=externalMemory=33MiB,nativeHeapUsed=853MiB
t=2s tela=TITLE frames=20 botao=nenhum controles=1 memoria=externalMemory=80MiB,nativeHeapUsed=1613MiB
t=3s tela=TITLE frames=30 botao=Baixo  controles=1 memoria=externalMemory=76MiB,nativeHeapUsed=2317MiB
t=4s tela=TITLE frames=40 botao=Cima   controles=1 memoria=externalMemory=72MiB,nativeHeapUsed=3014MiB
nota: erro em render: Out of memory (failed to allocate 2033192 bytes)
```

Leitura: o heap **nativo** crescia ~700 MiB/s (~70 MiB por frame desenhado,
só 10 fps efetivos) até estourar em ~5-6s. Os controles funcionavam
(Baixo/Cima registrados) e a memória externa ficou estável. Ou seja: não era
GPU/JIT (o modo seguro da v1.1.1 não resolveu) — era vazamento/acúmulo
nativo por frame desenhado.

### Causa

Auditoria do frame da tela inicial (medido com ctx instrumentado): 1
`drawImage` de tela cheia (fundo pré-renderizado 1280x720 = 3,5 MiB),
~36 paths, 34 fills, 18 textos, 0 gradientes novos. Nada em JS soma
70 MiB/frame: o acúmulo é nativo, dentro do nx.js/Skia. Objetos nativos
mortos do canvas (superfícies/cópias) só são liberados quando o GC do V8
roda, e ele quase não roda sozinho — comportamento já documentado em outro
jogo nx.js (heap nativo até ~3,1 GB, resolvido forçando GC periódico).
A maior alocação repetida por frame era a superfície offscreen do fundo +
a cópia de tela cheia a cada desenho, somada às demais operações.

### O que mudou na v1.1.2 (defesa em camadas)

1. **GC forçado periódico**: `flags=--expose-gc` no `romfs/nxjs.ini`; o jogo
   chama `gc()` quando o heap nativo cresce >96 MiB desde a última coleta
   (ou a cada 2s se cresceu), liberando os objetos nativos mortos.
2. **Fundo direto no Switch**: sem canvas offscreen 1280x720 e sem
   `drawImage` de tela cheia por frame; gradientes em cache reutilizados.
   Visual igual (mesmos gradientes/brilhos/faixa). Preview web mantém o
   bitmap pré-renderizado.
3. **Desenho sob demanda**: só redesenha quando algo muda; animação
   quantizada em passos de 100ms (no aparelho já só alcançava ~10 fps,
   então o visual não piora). Frame idêntico não aloca nada.
4. **Modo de emergência**: se o heap nativo passar de ~1,2 GiB ou crescer
   >250 MiB/s, o jogo degrada (sem partículas/brilhos/dots, sprites
   vetoriais, animação a 250ms) e registra no log — melhor degradar do
   que fechar.
5. **Log muito mais rico** (pedido do dono): boot passo a passo com
   timestamps e memória, heartbeat a cada 250ms nos primeiros 10s (depois
   1s até 60s, 10s até 10min), memória completa (todas as chaves), delta
   MiB/s, fps, tempo de frame médio/máx, contagem de GC e se está exposto,
   emergência, sprites carregados, contadores acumulados de operações de
   desenho (drawImage/textos/paths/gradientes/offscreen/fundo/sprites) e
   erros com stack. Contador na tela agora mostra também a memória.

Testes: 90/90 (12 novos). `.nro` v1.1.2: 57.143.382 bytes, SHA-256
`8013e396668b6b8368805ad1f1e8874ae89f8868fd3a83346894409f65646728`.
HTML offline: 856.416 bytes.

Incerteza honesta: sem o aparelho, não dá para provar qual operação exata
do Skia/nx.js retém a memória; as camadas acima atacam o mecanismo
confirmado (acúmulo nativo por frame sem GC) por todos os lados. Se ainda
falhar, o log novo mostra delta de memória, GC, emergência e contadores
para isolar a operação culpada.

### Como testar a v1.1.2

1. Instale por cima em `sdmc:/switch/the-resistance-switch.nro`.
2. No portátil, abra pelo atalho e deixe na tela inicial por **2 minutos**:
   o contador precisa passar de 120s e a memória mostrada (`mem=...MiB`)
   precisa ficar estável (não subir sem parar).
3. Navegue: configurações, nova partida, volte. Aperte direcional/A/B e
   confira o botão no contador.
4. Se fechar/travar ou aparecer `EMERGENCIA` no contador, mande o
   `sdmc:/switch/the-resistance-diagnostico.log` inteiro (e o
   `nxjs-debug.log`, se existir).

---

## v1.1.3 — memória contida (26/12/2026)

### Teste real da v1.1.2

Aguentou ~12s (antes ~6s), com ~290 MB visíveis no contador, mas ainda
fechou. Contenção parcial: GC a cada +96 MiB e emergência só a 1,2 GiB
eram tarde demais, e a baseline do GC era o pico pré-coleta (catraca: cada
ciclo exigia crescer acima do pico anterior).

### O que a internet/GitHub diz (pesquisa pedida pelo dono)

1. **Documentação oficial do nx.js — Configuration**
   (https://nxjs.n8.io/runtime/configuration): o `nxjs.ini` em
   `romfs/` é lido antes do V8 subir e aceita `[memory] heap_limit`
   (limite do heap do V8), `[v8] jit/flags`, `[renderer] mode/gpu_cache`
   e `[threadpool] size/stack_size`. Modo aplicação = ~3 GiB e GPU por
   padrão; applet = ~380 MiB, interpretador e CPU. Valores não honrados
   são anotados em `sdmc:/switch/nxjs-debug.log`.
2. **Your Turn To Die no Switch (yttd-nx, GBAtemp/GameBrew)**: mesmo
   sintoma — heap nativo até ~3,1 GB porque superfícies mortas do canvas
   só são liberadas quando o GC do V8 roda, e ele quase não roda sozinho.
   Correção deles: GC completo forçado periódico (30s, depois 5min
   quando o vazamento ficou lento) e retry após GC em falha de alocação.
   No nosso caso o vazamento é ~700 MiB/s, então a cadência precisa ser
   de frações de segundo, não de dezenas de segundos.
3. **Releases do nx.js** (github.com/TooTallNate/nx.js): runtime beta
   (1.0.0-beta.x, V8 + Skia), com correções contínuas de vazamento em
   canvas/strings; `Switch.memoryUsage()` expõe `nativeHeapUsed` etc.
   para diagnóstico. Não há API pública `Switch.gc()` — o caminho é
   `flags=--expose-gc` + `globalThis.gc()`.

### O que mudou na v1.1.3

1. **`heap_limit=128MiB`** no `nxjs.ini`: heap pequeno gera pressão
   constante e o V8 coleta sozinho com frequência, em vez de deixar os
   objetos nativos mortos acumularem até o OOM. O JS do jogo usa poucos
   MB; sprites são externos ao heap. Build agora exige esse valor.
2. **GC frequente e medido**: coleta a cada +24 MiB desde a última (era
   +96), a cada 500ms se cresceu ≥8 MiB, e a cada +12 MiB na emergência.
   Baseline = memória **depois** da coleta (fim da catraca). O log mostra
   `gcLiberou=...MiB` e `gcMs=media/max`, com nota detalhada dos 3
   primeiros GCs (antes/depois) — se `gcLiberou` ficar ~0, a fonte é
   outra e o log prova.
3. **Emergência cedo**: teto de 512 MiB (era ~1,2 GiB) ou crescimento
   ≥150 MiB/s acima de 256 MiB.
4. **Metade dos redesenhos**: animação quantizada a 200ms (500ms na
   emergência); foco/botão redesenha na hora. Dots ambientes em 2 fills
   (um por cor) em vez de 20 paths. Frame da TITLE medido: 19 paths,
   17 fills, 18 textos, 0 gradientes novos, 0 drawImage (antes 37/35).
5. **`[threadpool] size=2`**: menos reserva nativa de workers.

Testes: 98/98 (8 novos em `tests/memory-v113.test.mjs`).
`.nro` v1.1.3: 57.146.390 bytes, SHA-256
`29cec574c74978d90f36b7face4e5540731ab76b993246e6e972099edd3838f8`.
HTML offline: 857.719 bytes.

### Como testar a v1.1.3

1. Instale por cima em `sdmc:/switch/the-resistance-switch.nro` e
   confira no Sphaira se está **1.1.3** (a v1.1.2 fecha antes de dar
   tempo de atualizar pelo botão, então esta ainda vai na mão).
2. Portátil, pelo atalho: **2 minutos na tela inicial**. O contador
   precisa passar de 120s e o `mem=...MiB` deve ficar em serra estável
   (sobe um pouco, cai, sobe, cai) sem disparar.
3. Navegue: configurações, nova partida, volte. Se ficar estável,
   teste **ATUALIZAÇÕES → Verificar** (deve dizer que já está na última
   ou baixar sem fechar no meio).
4. Se fechar/travar/`EMERGENCIA`: mande o
   `the-resistance-diagnostico.log` inteiro — agora ele mostra quanto
   cada GC liberou, que é a prova de onde a memória está presa.

### Correção pelo log real da v1.1.2 (decisivo)

O log completo do aparelho mudou o diagnóstico: boot limpo (arena
110 MiB, heap JS 5-7 MiB), e **cada frame desenhado somava ~70 MiB ao
arena nativo**, linear até 2.935 MiB em 40 frames/15,3s. O GC rodou 39
vezes e **não devolveu o arena** (só `externalMemory` caía 35→0 MiB).
Sem desenhar, a memória ficou plana (frames=9 parado entre 3,17-3,44s,
arena estável, mesmo com sprites decodificando). Frame custava
150-183ms desenhando só a TITLE (18 textos, 5 measureText, ~16 paths,
14 fills, 13 strokes, 0 drawImage/offscreen/gradiente novo).

Ou seja: heap_limit/GC sozinhos não resolvem — a defesa principal da
v1.1.3 passou a ser **não desenhar à toa**:

1. **Tela parada não redesenha**: animação ambiente (bob/dots) e o
   contador de diagnóstico saíram da chave de frame. Só redesenha por
   mudança real (foco, tela, sprites que chegaram) ou animação
   transiente curta (partículas/anéis/shake/fade/virada/segurar).
   Trade-off honesto: o fundo/título ficam parados entre interações e o
   contador só atualiza quando algo redesenha (o log continua gravando).
2. **Fonte sem fallback inexistente**: no Switch a fonte de display é só
   `sans-serif` do sistema ("Bahnschrift" não existe no console e o
   fallback por fillText é suspeito); preview web mantém Bahnschrift.
3. **Sem measureText repetido**: largura da barra de controles em cache
   e contador com largura fixa.

`.nro` v1.1.3 final: 57.148.294 bytes, SHA-256
`c196905f820064c733ad11788c68e8c0b38db8489a07c9664b48b45bd66ed317`.
Testes: 99/99. HTML offline: 859.453 bytes.

Roteiro ajustado: 2 minutos na tela inicial **sem apertar nada** — o
contador pode parecer parado (é o esperado agora); aperte Baixo/Cima
algumas vezes para ver o foco mover e o contador atualizar, e confira
no log que `frames` ficou baixo e a memória plana. Depois navegue e
teste ATUALIZAÇÕES.

---

## v1.1.4 — atacar o acúmulo por desenho na raiz (26/12/2026)

### Teste real da v1.1.3

Estabilizou parado: 54s na tela inicial sem fechar. Mas o contador já
mostrava `mem=1030MiB EMERGENCIA` e cada interação acumulava mais
(abrir regras/configurações: 1030 → 1228 MiB). Leitura do dono, correta:
a memória só acumula como uma sacola, nunca esquece o desenho anterior;
com cliques suficientes estoura — inclusive no meio da tela de progresso
da atualização, se ela redesenhar sem parar.

### O que mudou na v1.1.4

1. **Cache de telas em bitmap reutilizável** (defesa principal): cada
   estado de cena é desenhado uma única vez num `OffscreenCanvas` de um
   pool limitado (6 canvases 1280x720, LRU com reuso do canvas evictado —
   superfície nova por estado também acumularia). Revisitar um estado
   (foco pra cima/baixo, abrir/fechar regras e configurações, voltar de
   tela) vira **1 drawImage + contador de diagnóstico ao vivo**, sem
   redesenho completo. Animação transiente (partículas/anéis/shake/
   fade/virada/segurar/contagem) desenha direto, como antes. Se
   OffscreenCanvas/drawImage falhar no motor, o cache desliga sozinho e
   volta ao desenho direto. A chave de cena é completa (estado do jogo +
   foco + overlay + teclado + atualizador + áudio), então não mostra
   tela velha; de quebra, seleção de equipe/voto e mensagem do
   atualizador agora também disparam redesenho (faltavam na chave).
2. **Render econômico no Switch**: fundo chapado (1 fillRect sólido, sem
   gradientes radiais/faixa/dots), glow de foco único (era 3 fills
   empilhados), fills sólidos no lugar de gradientes em HUD/cards/barra,
   sprites só vetoriais (sem decode nem drawImage de PNG), Path2D em
   cache por geometria (limitado, com fallback se o motor não aceitar
   `fill(path)`) e `ctx.font` sem reatribuir a mesma fonte. Preview web
   mantém o visual aprovado.
3. **Bisseção por camada no log**: nos primeiros 24 desenhos e no
   primeiro de cada tela, o log registra
   `desenho#N tela=X delta=+YMiB camadas fundo=.. tela=.. overlay=.. diag=.. cache=hit=..,miss=..`
   — se ainda acumular, o próximo log aponta a camada/operação culpada e
   quanto custa um hit de cache (drawImage) vs um desenho completo.
4. **Atualizador sem redesenho por chunk**: download em fluxo para
   buffer pré-alocado, progresso reportado no máximo a cada 500ms ou
   +5% (troca de etapa sempre), e a mensagem na tela só muda nesse
   ritmo — a tela de progresso não acumula memória durante o download.

Testes: 109/109 (10 novos em `tests/memory-v114.test.mjs`).
`.nro` v1.1.4: 57.162.694 bytes, SHA-256
`c783f8c07ec7539ec2fd7c6828684e11bcb8c5044d9ff24d4bde4821a4b4ff77`.
HTML offline: 871.452 bytes.

Incerteza honesta: sem o aparelho, não dá para provar se o drawImage de
tela cheia também acumula (e quanto). Se acumular, o log mostra o delta
dos hits de cache separado do desenho completo, e a próxima defesa seria
redesenho parcial (só a região do foco) ou renderer GPU. O aquecimento
do cache (primeira visita a cada estado) ainda custa um desenho completo
por estado distinto — por isso a memória pode subir no começo e deve
parar de subir ao revisitar estados.

### Como testar a v1.1.4

1. Instale por cima em `sdmc:/switch/the-resistance-switch.nro` e
   confira no Sphaira se está **1.1.4** (esta ainda vai na mão).
2. Portátil, pelo atalho: **navegue muito — 50+ cliques** entre tela
   inicial, regras, configurações e atualizações, subindo e descendo o
   foco. A memória no contador pode subir nas primeiras visitas a cada
   tela, mas tem que **parar de subir** ao revisitar as mesmas telas.
3. Depois teste **ATUALIZAÇÕES → Verificar** e, havendo versão nova,
   **Baixar e Instalar** — o progresso anda de 5% em 5% sem fechar.
4. Se fechar/travar ou a memória continuar subindo sem parar, mande o
   `the-resistance-diagnostico.log` inteiro: as linhas `desenho#N`
   mostram o custo por desenho e por camada.

---

## v1.1.5 — loading + cache versionado + meia resolução (26/12/2026)

### Teste real da v1.1.4

100+ cliques navegando e a memória chegou a 1835 MiB: o cache de telas
reduziu o ritmo, mas cada estado novo/cópia ainda acumulava. O dono
propôs o desenho certo: loading inicial lendo tudo, pasta de cache do
jogo dentro da pasta `switch` (tipo shader cache), memória estável e
baixa, atualizar só pelo console a partir da v1.1.5/1.1.6 e, depois,
trocar tema/interface com o cache sendo refeito.

### Pesquisa (fontes)

- Documentação do nx.js (https://nxjs.n8.io/runtime/configuration):
  ~3 GiB em modo aplicação, ~380 MiB em applet; `heap_limit` e
  `gpu_cache` configuráveis no `nxjs.ini` — o cache GPU automático em
  modo aplicação chega a 512 MiB, exagero para jogo de tabuleiro.
- Outro jogo nx.js (Your Turn To Die, GameBrew) morreu igual e forçou
  GC periodicamente — contenção, não arquitetura (nossos logs provaram
  que GC não devolve o arena acumulado por desenho).
- Releases do nx.js (github.com/TooTallNate/nx.js): motor beta, com
  correções contínuas de vazamento em desenho/texto.

### O que mudou na v1.1.5

1. **Loading inicial**: tela simples desenhada uma vez ("Carregando...
   preparando o cache do jogo") enquanto o jogo pré-renderiza os
   estados frequentes (5 focos do menu + 3 abas de regras). Depois
   disso, navegar entre eles é só hit de cache.
2. **Cache versionado no SD**: `sdmc:/switch/the-resistance/cache/v1.1.5/manifest.json`
   (poucos KB, sem imagens pesadas). Versão ou tema mudou, o manifest
   antigo não valida e o cache é refeito — pronto para a troca de
   interface futura. Tudo best-effort: SD falhando não trava o boot.
3. **Telas em meia resolução**: bitmaps do cache em 640x360 (1/4 da
   superfície) com pool de 18 estados, exibidos escalados. Menos
   memória por tela guardada e por cópia.
4. **`gpu_cache=32`** no `nxjs.ini`: mesmo se um dia voltar para GPU,
   o cache gráfico fica limitado a 32 MiB.
5. Log mantido, com `escala=0.5,preparo=8` e a linha de boot do
   loading/cache para provar o comportamento no aparelho.

Testes: 114/114 (5 novos em `tests/memory-v115.test.mjs`).
`.nro` v1.1.5: 57.169.974 bytes, SHA-256
`ffc347a0be6c4724f40897fe094ff6406df3fb1e3401e5d3e90250df2b5c3849`.
HTML offline: 876.923 bytes.

### Como testar a v1.1.5

1. Instale por cima em `sdmc:/switch/the-resistance-switch.nro` e
   confira no Sphaira se está **1.1.5** (esta ainda vai na mão).
2. Ao abrir, deve aparecer o **loading** por um instante e cair no
   menu. Confira no cartão a pasta
   `switch/the-resistance/cache/v1.1.5/`.
3. **Navegue 100+ cliques** entre menu, regras, configurações e
   atualizações. Meta: memória estável e baixa (ideal abaixo de
   ~400-600 MiB), sem subir a cada clique.
4. Depois **ATUALIZAÇÕES → Verificar**: tem que responder sem fechar;
   havendo versão nova, atualizar só pelo botão.
5. Se a memória continuar subindo, mande o
   `the-resistance-diagnostico.log` inteiro.

---

## v1.1.6 — resolução cheia + GPU + sem pré-render (26/12/2026)

### Teste real da v1.1.5

O dono testou no aparelho: a meia resolução deixou o jogo drasticamente
borrado (abaixo de 720p, inaceitável) e a RAM continuou muito alta.
Ponto positivo: o atualizador pela rede funcionou — ele atualizou pelo
console, então daqui pra frente a entrega é só pelo GitHub/botão, sem
arquivo no chat; ele manda os logs para acompanhar a RAM. Pediu 720p
nítido no portátil e 1080p no dock se o motor permitir.

### O que mudou na v1.1.6

1. **Resolução cheia de volta**: cache de telas em 1280x720, cópia 1:1
   sem escalar (sem reamostragem = sem borrão). O nx.js desenha sempre
   em 1280x720 e o console amplia para a TV no dock — não existe 1080p
   interno nesse motor, e renderizar maior só gastaria memória.
2. **Renderer GPU** (`mode=gpu`, `gpu_cache=32`, JIT continua off): o
   caminho CPU raster das v1.1.1-v1.1.5 acumulava dezenas de MiB por
   desenho sem liberar; na GPU as superfícies são reutilizadas pelo
   cache limitado de 32 MiB. Se a GPU não iniciar, o motor cai sozinho
   para CPU (doc oficial nxjs.n8.io/runtime/configuration).
3. **Sem pré-render no loading**: preparar 8 estados já nascia com
   ~8 desenhos vazados. Loading continua (tela + pasta
   `cache/v1.1.6/`), mas as telas são guardadas sob demanda na
   primeira visita; revisitar é hit de cache.
4. Pool de 12 estados em resolução cheia (~44 MiB de bitmaps) e GC
   logo após cada desenho completo e a cada 20 hits.
5. Log mantido, com cabeçalho `renderer=gpu...resolucao-cheia` e custo
   por desenho/camada para provar no aparelho se o acúmulo parou.

Testes: 116/116 (2 novos em `tests/memory-v116.test.mjs`).
`.nro` v1.1.6: 57.170.982 bytes, SHA-256
`267796b03d0459de4dbb23efd7be202eda172ac297ce1bee3112ea44f4f773dc`.

### Como testar a v1.1.6

1. Atualize pelo botão dentro do jogo (ATUALIZAÇÕES) — sem arquivo
   manual.
2. Confira a nitidez no menu e nas regras (720p cheio, sem borrão).
3. Navegue 100+ cliques de olho no contador de memória: meta estável
   e baixa, sem subir a cada clique.
4. Mande o `the-resistance-diagnostico.log` inteiro: as linhas
   `desenho#N` provam se a GPU parou o acúmulo.

## v1.1.7 — cache que acerta + pasta única + atualizador robusto (26/12/2026)

### Log real da v1.1.5 (decisivo)

Boot 107 MiB; loading preparando 8 estados → 902 MiB; cada desenho
completo +~100 MiB (camada tela), overlay de regras +~105 MiB;
**hit=0 sempre**, miss a cada clique mesmo revisitando, pool 8→13,
1,8 GiB em 17 s. GC liberava só o externalMemory (~60 MiB); o arena
nativo nunca voltava. O atualizador da v1.1.5 também falhou com erro
de conexão (manifest público estava certo) e o dono segue na v1.1.5.

**Causa do hit=0:** a chave do cache incluía o modo de emergência e a
contagem de controles conectados. O preparo do loading era feito com
emergência=não/controles=0; o uso real, com emergência=SIM (RAM já
alta) e controles=1 — nenhum estado preparado casava, e cada clique
redesenhava tudo. Campos invisíveis (aba de regras com overlay
fechado, foco atrás do overlay, mensagem do atualizador fora da aba
dele) também multiplicavam estados e expulsavam bitmaps do pool.

### O que mudou na v1.1.7

1. **Chave estável do cache**: só o que muda a imagem de forma estável
   (estado, foco visível, overlay/aba, teclado aberto, atualizador na
   aba dele). Fora emergência, controles (exceto onde o número aparece
   escrito), contador de diagnóstico e tempo. Revisitar = hit, zero
   desenho completo — provado em teste automatizado (preparo sem
   emergência/0 controles, uso com emergência/1 controle: 9 misses,
   resto hit). Pool limitado com despejo LRU e canvas reutilizado.
2. **Pasta única** `sdmc:/switch/the-resistance/`: log único
   `diagnostico.log` (heartbeat + erros + atualizador no mesmo
   arquivo), `save.json`, `backup.nro`, `update.part` temporário e
   `cache/v1.1.7/`. Só o `.nro` fica solto em `sdmc:/switch/`. Save
   antigo solto é migrado e removido; logs antigos soltos removidos.
3. **Log com sistema**: cabeçalho coleta modo portátil/dock, resolução,
   regime aplicação/applet (inferido pela RAM), RAM total/livre,
   motor, renderer/JIT/heap/gpu_cache, controles, espaço livre no SD
   (se a API expuser) e caminho do `.nro`/pasta. Erros do atualizador
   com URL, tentativa, status e causa no mesmo log.
4. **Atualizador robusto**: 3 tentativas com espera crescente no
   manifest e no download, cache-bust `?t=` no manifest (raw do
   GitHub serve cache velho), timeout legível, erro na tela com
   tentativas e causa. Manifest compatível com o da v1.1.5 (mesmos
   campos), para ele pular direto da 1.1.5 para a 1.1.7 pelo botão
   ou por download manual da Release.
5. Base v1.1.6 mantida: resolução cheia 1280×720 nítida, renderer GPU
   com gpu_cache=32, sem pré-render no loading, GC após desenho
   completo. Meta: jogo 2D simples bem abaixo de 1 GiB, estável.

Testes: 122/122 (6 novos em `tests/memory-v117.test.mjs`).
`.nro` v1.1.7: 57.182.310 bytes, SHA-256
`bd20fee7c0920605690ee0dda1c8102c7388f274588572389aaf9c83436fc0a1`.

### Como testar a v1.1.7

1. Na v1.1.5: feche e abra o jogo, vá direto em ATUALIZAÇÕES →
   Verificar → Baixar e Instalar (deve achar a v1.1.7; se o botão
   falhar, baixe o `.nro` da Release v1.1.7 no GitHub e copie por
   cima de `sdmc:/switch/the-resistance-switch.nro`).
2. Confira a pasta `switch/the-resistance/` no cartão (log, save,
   backup, cache) e a nitidez cheia.
3. Navegue 100+ cliques: no contador/log, `hit=` deve subir e a
   memória ficar estável e baixa.
4. Se algo falhar, mande a pasta `the-resistance/` (ou só o
   `diagnostico.log` de dentro dela).

## v1.1.8 — base + foco (foco não é tela nova)

Log real da v1.1.7 (`diagnostico.log` do aparelho): o cache acerta —
hit=288, miss=16, hit com delta=0. Mas cada miss/desenho completo custa
+~114 MiB permanentes (camada tela +99,8 MiB), mesmo em GPU: 16 estados
novos levaram a arena a ~1.333 MiB e o pico de nativeHeapUsed a
2.173 MiB. Boot 184 MiB, regime aplicação, RAM total 3.110 MiB. Uma
superfície 720p tem ~3,5 MiB; o custo constante por desenho (~100 MiB
independente da complexidade da tela) aponta para arena/recording do
motor retido por desenho completo, não para os pixels. Defesa: desenhar
completo o mínimo de vezes.

1. **Base estática 1x por tela/aba, foco como moldura**: título, abas
   de regras (incl. PAUSA & CONFIG e ATUALIZAÇÕES) e abas do setup têm
   1 bitmap-base cada, desenhado com foco neutro. Trocar de foco =
   drawImage da base (hit, delta=0 no log) + moldura pequena (glow +
   tinta + borda) só sobre o botão/linha/card focado. Sem bitmap
   fullscreen por foco, sem offscreen novo por estado de foco.
2. **Chave da base sem foco** (titleFocus/setupFocus/pauseFocus/
   updateFocus fora); a chave de frame continua mudando com o foco
   para redesenhar a moldura na hora. Preparo (prewarm) prepara bases:
   título + 5 abas.
3. Mantidos: resolução cheia 1280×720 nítida, GPU gpu_cache=32, pasta
   única `sdmc:/switch/the-resistance/` com log único + sistema,
   atualizador com 3 tentativas e erro detalhado, GC após desenho
   completo, pool de 12 bases com canvas reutilizado no despejo.

Meta mensurável no log: navegar menu + regras + config + atualizações
(+ setup) com misses de um dígito (1 título + 5 abas + 3 setup = 9) e
arena final < 600 MiB. Provado em teste automatizado o teto de misses
(200 navegações, misses <= 9, hits > 180); o número final de arena só
o aparelho confirma.

Testes: 126/126 (4 novos em `tests/memory-v118.test.mjs`; expectativas
v114/v115/v117 atualizadas para base+foco).
`.nro` v1.1.8: 57.185.222 bytes, SHA-256
`8569197f10bae7e68f8b5b24724d8fe98ba09013c4fd22292520d02931bec2f0`.

### Como testar a v1.1.8

1. Atualize pelo botão (ATUALIZAÇÕES → Verificar → Baixar e Instalar)
   ou baixe o `.nro` da Release v1.1.8 e copie por cima de
   `sdmc:/switch/the-resistance-switch.nro`.
2. Navegue 100+ cliques entre menu, regras, config, atualizações e
   setup. No contador/log: `miss=` de um dígito, `hit=` subindo,
   memória estável e bem abaixo de 1 GiB.
3. Confira a moldura amarela acompanhando o foco e a nitidez cheia.
4. Mande a pasta `the-resistance/` (ou só o `diagnostico.log`).
