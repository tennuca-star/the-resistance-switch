# Modo tabuleiro — o Switch vira o tabuleiro físico

Protótipo jogável (v0.15.0): em vez da TV, o Switch fica deitado na mesa,
todo mundo ao redor, sem papel físico. Na Home, o card **MODO TABULEIRO**
abre a preparação já nesse modo; **NOVA PARTIDA** continua sendo o modo
TV. Os três modos de controle existentes (um controle para todos, um par
para duas pessoas, até 8 controles) funcionam em paralelo com o toque.

## Referência: o jogo físico original

Pesquisa nas regras oficiais (Indie Boards & Cards / UltraBoardGames):

- **Score tableau** no centro da mesa, com a trilha das 5 missões e o
  marcador de rodada; marcadores azuis/vermelhos indicam sucesso/falha.
- **Trilha de voto** (vote track): conta quantas equipes foram rejeitadas
  na rodada; 5 rejeições = vitória dos Espiões.
- **Ficha de líder** (leader token) com quem propõe a equipe e **fichas
  de equipe** (team tokens) entregues aos convocados.
- **Cartas/fichas de voto** aprovar/rejeitar para cada jogador e **cartas
  de missão** sucesso/falha jogadas viradas para baixo, embaralhadas e
  reveladas.

## Adaptação para a tela de 7 polegadas

| Físico | No Switch (`native/src/ui_board.h`) |
|---|---|
| Tableau no centro | Placar central: 5 círculos de missão com o tamanho da equipe dentro, azul = sucesso, vermelho = falha, dourado = missão atual |
| Trilha de voto | 5 casas "EQUIPES REJEITADAS" no placar; a quinta é marcada |
| Ficha de líder | Selo dourado **LÍDER** no card + borda dourada |
| Fichas de equipe | Card convocado acende verde com espadas; tocar no card coloca/tira da equipe |
| Jogadores ao redor da mesa | Cards em elipse ao redor do placar, nome gigante, foto dos 18 agentes novos |
| Cartas de voto | Duas metades gigantes tocáveis **APROVAR** (verde, Y) / **REJEITAR** (vermelho, A) |
| Cartas de missão | Duas metades gigantes **SUCESSO** (Y) / **SABOTAR** (A), estrutura idêntica dos dois lados |

## Sigilo no aparelho único

- Votação e carta da missão sequenciais têm **cortina entre votantes**:
  depois de votar, aparece "CARTA SELADA — PASSE PARA \<nome\>" e só tocar
  no centro (ou apertar A) entrega a vez. A confirmação é neutra e igual
  dos dois lados; nada na tela revela o voto anterior.
- Anti-entrega igual ao modo TV: Resistência tocando em SABOTAR registra
  SUCESSO em silêncio, sem diferença visual, de som ou de vibração.
- Papel secreto, noite, tiro final e fim de jogo reusam as telas do modo
  TV (cortina de segurar A e toque já funcionam nelas).

## Limites do protótipo

- Os cards ao redor ficam todos "em pé" para quem está na frente do
  Switch; girar o card de quem está do outro lado da mesa fica para uma
  próxima rodada, depois do teste com os primos.
- O modo escolhido vale para a partida nova; continuar um save antigo
  abre no modo TV.
