# Guia de conversão HTML → Nintendo Switch (The Resistance)

## A resposta honesta sobre "100% idêntico"

Nenhum HTML vira jogo de Switch 100,00% idêntico sozinho — e quem prometer isso está vendendo ilusão. O que dá para garantir é um processo que deixa a conversão **visualmente indistinguível na TV**, porque tudo que o olho percebe fica travado por especificação, não por interpretação da outra IA.

### O que pode ficar idêntico
- **Posições e tamanhos**: o palco é fixo em 1280×720, a resolução nativa do Switch. Cada card, banner, cabeçalho (0..110) e rodapé (664..720) tem coordenada exata. No C++ é desenhar retângulo/texto nas mesmas coordenadas.
- **Cores**: todos os hexadecimais estão nos tokens `:root` do HTML. O conversor lê os valores, não "chuta" a cor.
- **Fontes**: Saira Condensed (600/700/800) e Barlow (500/600/700/800) são Google Fonts gratuitas. Baixando os mesmos `.ttf` para o `romfs`, o texto usa a mesma fonte, nos mesmos tamanhos.
- **Ícones**: cada ícone é um SVG vetorial `viewBox 0 0 256 256`. Rasterizando em PNG 256×256, entra no Switch nítido, sem pixelado. São ~20 assets no total.
- **Regras visuais**: foco branco-ciano com cantoneiras, selos, estados (VOTOU, NA EQUIPE, LÍDER), tudo descrito no HTML e nos comentários do código.

### O que pode diferir um pouco (e como controlar)
- **Antialiasing da fonte**: navegador e SDL_ttf suavizam a letra de forma ligeiramente diferente. Controla-se usando o mesmo `.ttf`, mesmo tamanho e conferindo na TV — a diferença fica abaixo do que o olho percebe a 3 metros.
- **Sombras e degradês**: sombra com blur e degradê complexo não existem iguais no SDL2. Por isso o design só usa sombra de 1–2 camadas (retângulo translúcido deslocado) e degradê linear de 2 cores; fundo e artes grandes viram **PNG pré-renderizado** a partir do próprio HTML — aí é literalmente a mesma imagem.
- **Cantos recortados (banner militar)**: no SDL2 é polígono preenchido; a borda pode ter serrilhado mínimo. Se incomodar, o banner também vira PNG pré-renderizado.
- **Animação**: tempos e easing estão documentados (ex.: foco 160ms, carta virando em scaleX, embaralhamento com posições/rotação/z de cada carta). A 60fps no Switch, reproduz o mesmo movimento; diferença de 1 frame não se percebe.

## O processo que dá a garantia prática

1. **Congelar o design**: aprovar o HTML tela por tela, estado por estado, com 5, 6 e 10 jogadores.
2. **Gerar as referências**: screenshots do HTML de cada tela/estado/quantidade (o preview aceita `?screen=...&players=...&state=...` justamente para isso). Essas imagens são o "gabarito".
3. **Entregar o pacote completo para a outra IA**: HTML único (v1.6 após check-up de duplicações e polimento de nome/foto/dossiê, fonte e ícones embutidos — abre offline; ler as seções CHECK-UP v1.5 e v1.6 no topo do HTML e não reintroduzir duplicações nem abreviações no dossiê) + este guia + `PACOTE-IA-DESIGN-COMPLETO.md` + screenshots de referência. Botões travados: (Y) aprova/sucesso à esquerda, (A) rejeita/sabotar à direita, (X) abre o dossiê (carta que desliza da direita), (−) pausa, (+) confirma.
4. **Converter tela por tela**, na ordem: Home → Setup → Papel → Convocação → Votação → Execução → Revelação → Tiro Final → Fim de Jogo → Pausa → Dossiê.
5. **Comparar lado a lado**: captura do Switch (handheld e TV) sobreposta à referência do HTML. Diferença de posição/cor/tamanho se corrige na hora, tela por tela, antes de seguir.
6. **Critério de aceite**: nenhuma tela com texto cortado, foco visível, rodapé alinhado e leitura confortável a 3 metros da TV; animações nos tempos documentados; regra anti-entrega da Execução intacta ((Y) SUCESSO / (A) SABOTAR, sem cursor, conversão silenciosa para a Resistência).

## O que pedir para a outra IA devolver a cada tela

- Screenshot da tela rodando no Switch (ou emulador em 1280×720).
- Lista dos assets gerados (PNGs de ícones/fundos) e das fontes incluídas no `romfs`.
- Qualquer desvio do HTML, declarado — nada de "melhorar" por conta própria.

Com esse ciclo de conferir e corrigir, o resultado final fica o mais perto de 100% que a tecnologia permite: o jogador na frente da TV não percebe diferença entre o HTML aprovado e o jogo rodando.
