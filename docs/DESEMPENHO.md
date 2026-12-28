# Desempenho e diagnóstico local — auditoria v0.10.0 · v0.13.0

Auditoria dos caminhos executados **a cada frame** (1280×720 lógico,
1920×1080 na dock, vsync ligado) e as correções seguras aplicadas.
Regra desta rodada: **nenhuma mudança visual ou de gameplay** — cada
correção produz os mesmos pixels/valores de antes, provado renderizando
as 23 telas do `render_preview.cpp` com o código antigo e o novo:
**23/23 imagens idênticas byte a byte**.

## O que já estava certo (não mexer)

- Renderer acelerado com `SDL_RENDERER_PRESENTVSYNC`; fundo é 1 textura
  pré-renderizada (1 `RenderCopy`/frame), sem degradê procedural por frame.
- Texto, sprites e fundos têm cache; decode de PNG (`stbi_load`) só na
  primeira vez que cada imagem aparece.
- `g_hits.clear()` mantém a capacidade do vetor; partículas/anéis são
  poucos e limitados; polls do atualizador são só leitura de atômicos.
- Heap limitado a 256 MiB; memória já era registrada no log silencioso.

## Achados e correções aplicadas (v0.10.0)

### 1. Degradê dos cards: 1 chamada de desenho por linha — CORRIGIDO
`roundedRectGrad` fazia um `SDL_RenderFillRect` **por linha** do card:
painel de votação (446px de altura) = 446 chamadas/frame; grade de
10 jogadores ≈ milhares de chamadas/frame, cada uma com troca de cor.
Agora linhas consecutivas com a **mesma cor final** vão juntas num
`SDL_RenderFillRects` (pixels exatamente iguais):
painel 446→**48** chamadas, card ~300→**47**, pausa 556→**48**,
botão 60→**38**. Mesmo lote aplicado às cantoneiras de foco (8→1) e à
grade tática dos cards (dezenas→1).

### 2. Medir texto varria a fonte glifo a glifo, dezenas de vezes/frame — CORRIGIDO
`textWidth` alocava um `std::vector` por chamada e consultava métricas
da fonte por glifo; era chamado repetidamente por `fitFontPx` (nomes),
rodapé (cada pílula medida 2–3×/frame) e placar. Agora:
- decodificação UTF-8 sem alocação (resultado idêntico, conferido);
- **cache de larguras** (fonte+tamanho+texto → inteiro, teto 2048 com
  descarte parcial): medir de novo vira busca em mapa. Medido no host
  (CPU de PC, não é o Switch): 1 milhão de medidas 6,56s → 0,36s no
  acerto de cache (~18×); só tirar a alocação dava ~8%.
- rodapé mede cada pílula **uma vez** por frame; `measureGlyph` não
  cria mais substrings para tokens como `ZL+ZR`.

### 3. Cache de texto apagava tudo de uma vez (travadinha periódica) — CORRIGIDO
Ao passar de 750 textos, o cache inteiro era destruído e tudo
re-renderizado nos frames seguintes — textos dinâmicos (relógio,
contagem, %) empurravam o cache até lá de tempos em tempos. Agora a
limpeza descarta primeiro o que não é desenhado há ~15s e depois os
mais antigos até voltar a 600; o que está na tela nunca é descartado.
A busca no cache também deixou de construir `std::string` a cada
`drawText` (chave em buffer de pilha + `string_view`), idem sprites e
fundos; `drawSpriteCover` não chama mais `SDL_QueryTexture`/frame
(dimensões ficam no cache).

### 4. Reconstruções por frame na Home — CORRIGIDO
Os cards da Home (vetor + strings) eram reconstruídos a cada frame,
tanto no desenho quanto na leitura de entrada. Agora ficam em cache e
só refazem quando o save/descrição muda. O relógio `HH:MM` também
virou cache por minuto (antes `localtime_r` a cada frame nas telas com
painel).

### 5. `fsync` no SD a cada 5 segundos — CORRIGIDO
O heartbeat do log silencioso fazia `fflush` + `fsync` a cada 5s no
meio da partida; `fsync` em cartão SD pode custar milissegundos e virar
travadinha ritmada. Heartbeat agora é só `fflush` (linhas importantes
continuam com `fsync`).

### 6. Sem vsync, o loop giraria livre — CORRIGIDO (fallback)
Se o renderer acelerado com vsync falhar, o jogo caía para um renderer
sem vsync e **sem nenhum limite de ritmo** (CPU/bateria no talo). Agora
esse caminho espera até ~16ms por frame (mesmo ritmo de 60fps). Com
vsync (caminho normal) nada muda.

### 7. Vazamento pequeno no decode de imagem — CORRIGIDO
Se um PNG tivesse dimensão inválida, o buffer decodificado não era
liberado. Agora libera sempre.

## Diagnóstico local anônimo (novo)

`native/src/diagnostics.h` + integração mínima no `main.cpp`:
- Arquivo **só local**: `sdmc:/switch/the-resistance-diagnostico.txt`.
  Sem rede, sem upload, sem token. Na Pausa há uma linha discreta com o
  FPS médio e o nome do arquivo.
- **Só totais agregados da sessão**: versão, início, duração, TV/portátil
  e trocas, FPS médio, tempo médio/mínimo/máximo por quadro, p95
  aproximado, travadinhas >34ms/>50ms, histograma de quadros, tempo e
  visitas por tela e por fase, contagem de botões, resultados de
  atualização (verificar/baixar/instalar), salvar/carregar, memória e
  tamanho do cache de texto.
- **Privacidade**: nunca nome, papel, voto, carta, placar, ID de
  rede/conta ou caminho pessoal; sem ordem nem horário de cada ação.
  **(A) e (Y) são contados juntos de propósito** — separados, o total
  da sessão poderia sugerir quantas aprovações houve na mesa.
- Custo por frame: só aritmética em arrays fixos, zero alocação e zero
  escrita. Grava na saída, antes de relançar para versão nova e num
  checkpoint a cada ~60s (se travar, o resumo já está no SD), via
  arquivo temporário + rename, sem `fsync`. Teto ~112KB com rotação:
  sessões antigas saem, as recentes ficam (cada sessão ≈1,5KB).
- Testado no host: `native/tests/test_diagnostics.cpp` (170 verificações:
  agregados, formato, checkpoint substituindo o bloco da sessão,
  rotação sob o teto).

## Medido aqui × precisa do aparelho

Medido no host (PC): contagem de chamadas do degradê (acima), tempo de
`textWidth` com/sem cache, telas pixel-idênticas, testes de regras
(2.290), manifest (44) e diagnóstico (170) passando.

**Só o Switch confirma**: FPS real por tela/fase e travadinhas (o novo
diagnóstico registra exatamente isso — jogar uma partida e ler o TXT),
custo real das chamadas de desenho na GPU do aparelho, tempo de decode
na primeira visita a cada tela e comportamento dock↔portátil. Nenhum
número de FPS do aparelho é afirmado neste documento.

## Restante, em ordem de provável impacto (não feito: exige aparelho ou muda visual)

1. **Textura de degradê em cache** por tamanho/cores: trocaria as ~48
   chamadas restantes por 1 `RenderCopy` por card. Risco: alfa animado
   (pulso de foco) geraria muitas texturas; precisa medir no aparelho
   se as 48 chamadas ainda pesam depois do lote.
2. **Pré-carregar sprites/fundos** na abertura (ou na Home) para tirar o
   decode da primeira visita a cada tela — troca uma espera inicial por
   ausência de travadinha depois; decisão de experiência, medir tempos.
3. **`drawWrapped`** monta strings candidatas por palavra a cada frame
   (regras/dossiê). Cache de linhas quebradas por texto+largura é seguro,
   mas essas telas são estáticas e já rodam a 60fps no papel.
4. **Texto dinâmico** (contagem regressiva, %) cria textura nova a cada
   mudança de dígito — inevitável com cache por texto; o descarte
   gradual novo já evita o pico de limpeza.
5. **`appletGetOperationMode()` a cada frame** (troca dock/portátil):
   uma chamada de sistema por frame; espaçar para ~15 frames atrasaria a
   troca em até 0,25s. Só vale se o diagnóstico mostrar custo.
6. **Fontes**: 7 pesos carregados inteiros na abertura (~romfs total
   7,7MB). Reduzir pesos é decisão visual — fora do escopo.
