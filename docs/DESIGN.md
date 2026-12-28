# DESIGN.md — The Resistance (Switch) · v0.13.0

Fonte única do visual do jogo, para pessoa humana e para IA. Atualizar a
cada versão nova, junto com README, MAPA_DOS_ARQUIVOS, CHANGELOG e os
previews (`preview_real/`, 25 telas). Se este documento brigar com o
código, o código + preview mandam — e este arquivo deve ser corrigido.

## 1. Princípios (TV a 3 metros, quem não lê também joga)

1. **Nome é o protagonista** de todo card de jogador: foto atrás, nome
   gigante na frente, uma linha, encolhe sem cortar nunca.
2. **Estado é cor no objeto**, não carimbo de texto: card verde = na
   batalha; âmbar pulsante = sua vez; branco com ✓ = votou; apagado =
   aguardando; verde/vermelho = aprovou/rejeitou. Ícone redondo no canto
   reforça (cor + ícone + posição, nunca só cor).
3. **Pouca escrita na tela do tabuleiro.** Momento importante ganha
   intersticial: ícone gigante + uma palavra + cor. Frase só onde a
   informação é a frase (dossiê, regras, pausa).
4. **Tudo arredondado na mesma linha**: card arredondado ⇒ foto, selos,
   pílulas, ícones e barras dentro dele também arredondados. Nada quadrado
   ou pontudo dentro do card.
5. **Botão pela posição, não pela letra** (estilo Nintendo Party): cruz
   ABXY com o botão certo pintado na posição dele.
6. **Segredo nunca vaza pelo visual**: VOTOU é neutro; execução sem
   cursor e idêntica dos dois lados; Resistência apertando SABOTAR vira
   SUCESSO em silêncio (anti-entrega). Animação nunca revela papel/voto.
7. Foco = borda branco-ciano + cantoneiras. **Nunca barra amarela.**
   Âmbar é só líder/alerta. Margem de segurança 48, palco 1280×720.

## 2. Fontes

| Uso | Fonte | Arquivo |
|---|---|---|
| Títulos, nomes, números grandes | Saira Condensed SemiBold/Bold/ExtraBold | `romfs/fonts/SairaCondensed-*.ttf` |
| Texto de interface, rodapé, selos | Barlow Medium/SemiBold/Bold/ExtraBold | `romfs/fonts/Barlow-*.ttf` |

Tamanhos mínimos a 3 m: nome do jogador 36–56 (conforme nº de jogadores),
título de momento 58–76, botão de escolha 58–64, rodapé 22, instrução 22,
secundário 18. `body.ttf`, `body-bold.ttf`, `display.ttf` são legadas
(sem uso, candidatas a remoção).

## 3. Cores (tokens em `native/src/ui_theme.h` — fonte única)

| Cor | Hex | Significado |
|---|---|---|
| Azul Resistência | `#2E9BFF` | time azul, sucesso de missão |
| Vermelho Espiões | `#E0333F` | time vermelho, sabotagem, rejeitar |
| Verde | `#2FBF71` | na batalha, aprovar, carta selada |
| Âmbar | `#E8B33C` | líder, sua vez, alerta |
| Ciano foco | `#7FE3FF` / `#EAF7FF` | foco, seleção, dossiê |
| Fundo | tons azul-marinho escuros | sala de guerra, OLED |

Mudar uma cor: editar o token em `ui_theme.h` — propaga para o jogo
inteiro. Nunca escrever hex solto numa tela.

## 4. Card do jogador (componente mais importante)

Arquivo: `native/src/ui_card.h` (`drawPlayerBanner` + `drawCardStateEffect`).

**Variações:** `Vertical` (foto cheia, nome na base — votação, execução,
tiro final), `Horizontal` (foto à esquerda, nome/infos à direita —
convocação, resultado, setup, fim de jogo), `Compact` (horizontal menor,
9–10 jogadores).

**Estados (`CardState`)** — degradê translúcido da cor sobre o card
inteiro + borda grossa arredondada + ícone redondo no canto superior
direito:

| Estado | Cor | Ícone | Onde |
|---|---|---|---|
| Battle | verde | espadas | convocado para a missão |
| Leader / NextLeader | âmbar / azul claro | coroa | convocação |
| YourTurn | âmbar pulsante | relógio | votação, execução |
| Voted | branco | ✓ | votação secreta (neutro!) |
| Waiting | véu escuro | relógio | aguardando a vez |
| Approved / Rejected | verde / vermelho | ✓ / ✗ | resultado da votação |
| Success / Sabotage | azul / vermelho | ✓ / ✗ | resultado da missão |

Na votação, quem está na batalha ganha ainda uma faixa verde arredondada
com espadas acima do nome (soma com o estado do voto). Histórico das
rodadas: pílulas ovais R1–R5 na base do card horizontal (foi+sucesso
azul ✓, foi+sabotagem vermelho ✗, atual verde ● na batalha / ○ fora,
passada sem ir "R1 —", futura só contorno).

## 5. Placar (HUD superior)

Brasão suave + número gigante + 3 pontinhos (faltam para vencer) de cada
lado; centro com pílulas R1–R5 grandes (rodada atual pulsa, futura mostra
tamanho da equipe "R3·4", sabotada mostra "R2 ✗2"); embaixo só as 5 bolas
de rejeições seguidas (vermelha = rejeição) e "ÚLTIMA CHANCE!" no perigo.
Sem frase embaixo do placar. Arquivos: `ui_scoreboard.h`,
`ui_scoreboard_screen.h`.

## 6. Rodapé — catálogo completo de botões

Arquivo: `native/src/ui_footer.h`. Altura 64, texto 22, ação principal
com rótulo brilhante + sublinhado arredondado. Ícones desenhados em vetor
(nítidos em 720p e 1080p, nada pixelado): cruz ABXY pintada por posição
(X azul em cima, Y âmbar à esquerda, A verde à direita, B vermelho
embaixo), D-Pad desenhado, +/− em círculo, ombros arredondados.

| Glifo | Significado travado | Textos usados |
|---|---|---|
| `Y` (esquerda) | aprovar / sucesso | APROVAR, SUCESSO (nos cartões grandes) |
| `A` (direita) | rejeitar / sabotar / confirmar | Convocar, Abrir, Confirmar, Continuar, Ir à missão, Próximo líder, Revanche, Pular contagem, Alternar voto, Editar nome, Selecionar, Alternar, Próximo passo, Entendi!, Procurar atualização |
| `B` (embaixo) | voltar / sair | Voltar, Fechar, Cancelar, Voltar ao jogo, Voltar ao menu, Voltar ao Setup, Sair |
| `X` (cima) | dossiê / ação secundária | Dossiê, Fechar dossiê, Tutorial, Robô |
| `+` | confirmar/start | Confirmar equipe, Confirmar votos |
| `−` | pausa | Pausar, Trocar agente (setup) |
| `D-Pad` | navegar/escolher | Escolher, Navegar, Escolher nome, Mirar alvo |
| `L` / `R` / `L/R` | trocar aba/rodada | Trocar aba, Trocar rodada |
| `ZL` / `ZR` / `ZL+ZR` | atualizar o jogo (só Home) | Atualizar o jogo |
| `SL` / `SR` / `SL+SR` | Joy-Con deitado: registrar/votar | (documentado em CONTROLES.md) |
| `Segurar A` | segurar para revelar/atirar | Revelar sua função secreta, Rever meu papel, Segure para atirar |

Regras: Y sempre à esquerda e A à direita nas decisões; pausa é `−`
(aceita `+` na pegada que não tem `−`, ver CONTROLES.md); atualizar só
na Home; toda tela mostra no rodapé os botões disponíveis.

## 7. Animações e intersticiais

Arquivo: `native/src/ui_anim.h`. Curvas `easeOutCubic`/`easeInOutCubic`,
pulso de 1,6 s. Tudo com alpha/posição/escala — barato e fluido a 60 fps
em 720p e 1080p.

| Animação | Onde | Duração |
|---|---|---|
| Transição de tela (véu + faixa de cor) | troca de tela/fase | 0,16 s fecha + 0,30 s abre |
| Intersticial EQUIPE (espadas, verde) | antes da convocação | 1,5 s, pulável |
| Intersticial VOTAÇÃO (pessoas, âmbar) | antes de votar | 1,5 s, pulável |
| Intersticial MISSÃO (escudo, verde) | antes da execução | 1,5 s, pulável |
| Intersticial REVELAÇÃO (olho, ciano) | antes de revelar cartas | 1,5 s, pulável |
| Intersticial TIRO FINAL (mira, vermelho) | antes do tiro | 1,5 s, pulável |
| Sua vez pulsante | card de quem age | contínuo |
| Embaralhar e virar cartas | revelação | já existente |
| Anel de segurar (A) | papel, tiro final | 0,65 s / 1,2 s |
| Partículas/tremer | fim de jogo, tiro | já existente |

Intersticial só anuncia QUAL momento vem — nunca resultado, papel ou
voto. Qualquer confirmar/voltar pula, e a entrada é consumida (nada vaza
para a fase seguinte).

## 8. Resolução e imagens

Palco 1280×720, escala lida da saída real: 1,0 portátil, 1,5 TV Full HD
(desenho nativo, sem esticar). Detalhes e limites honestos das imagens em
`docs/RESOLUCAO.md`. Regra: imagem nova ≥ tamanho exibido × 1,5.

## 9. Checklist a cada versão nova

1. Bump: `native/src/version.h` + `native/Makefile` + selo do README.
2. `CHANGELOG.md` (seção nova) + `changelog-nativo.txt` (frase curta).
3. Este DESIGN.md, `MAPA_DOS_ARQUIVOS.md`, `docs/CONTROLES.md`,
   `docs/RESOLUCAO.md`, `GUIA_VISUAL_PARA_IA.md` conferidos/atualizados.
4. Previews regenerados (`./preview_rapido.sh`, e `1 1080` p/ TV).
5. Testes host verdes (core + manifest + diagnóstico).
6. Push único → CI compila, publica Release e atualiza o manifest.
7. Documentos históricos levam aviso "HISTÓRICO" no topo e não são
   fonte da verdade (lista em MAPA_DOS_ARQUIVOS.md).

## Home inteligente (v0.14.3)

Ação principal grande à esquerda (CONTINUAR com resumo do save, ou NOVA PARTIDA com jogadores lembrados); secundárias quietas à direita; foco inicial na principal; rodapé mínimo Escolher/Abrir/Sair/ZL+ZR Atualizar; versão + conteúdo no canto.
