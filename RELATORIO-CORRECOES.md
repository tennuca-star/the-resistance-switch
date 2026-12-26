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
