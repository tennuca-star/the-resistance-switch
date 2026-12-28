> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# The Resistance — Correções e sugestões (documento unificado)

> Junção de dois documentos: (1) correções/sugestões do Muse comparando o código v0.9.5 com o HTML aprovado v1.6 e (2) `MELHORIAS_UI_UX_THE_RESISTANCE_1_lrd5.md`, análise de UI/UX sobre o commit `693f1fc` e as 23 telas de `preview_real/`.
> Versão publicada: **v0.9.5** · correções aplicadas na **v0.9.6** (conflitos decididos pelo Thiago: pílulas mantidas, sem card Atualizar, foto colorida, Setup (−)/(X), margem 48px + Dock 1080p como escala do palco 720p). S2–S5 adiadas., repositório único público `tennuca-star/the-resistance-switch`.
> Fluxo do Thiago: editar → GitHub → Release → atualizar dentro do jogo (ZL+ZR).
> **Itens marcados ⚠️ CONFLITO precisam da decisão do Thiago antes de aplicar.** Todo o resto pode ser feito na ordem, um commit por item, com screenshot de aceite.

## Instruções para a IA que vai aplicar

1. Leia `GUIA_VISUAL_PARA_IA.md`, `AGENTS.md` e `native/src/ui_theme.h` antes de editar. Referência visual: `docs/v1.6-spec/` (HTML v1.6) + `preview_real/`.
2. Respeite as Regras de Ouro do guia e as regras travadas abaixo. Não mude as regras do jogo em `game_core.h`.
3. Um commit por item, na ordem. Compile e gere os previews depois de cada um.
4. Se o código atual já resolver um item ou contradisser este texto, não altere: avise.
5. Antes do `git push`, mostre o resumo das mudanças ao Thiago. Não crie release sem pedido dele.
6. Aceite de cada item: screenshot 1280×720 comparada com o HTML v1.6; conferir em 5, 6, 7 e 10 jogadores nas telas com grade; nenhum texto cortado nem em duas linhas; Thiago aprova antes do próximo item.

## Regras travadas pelo Thiago (não mudar)

- Botões: **(Y)** aprova/sucesso à esquerda, **(A)** rejeita/sabotar à direita, **(X)** dossiê, **(−)** pausa, **(+)** confirma, **ZL+ZR** atualizar na Home.
- **Anti-entrega na Execução:** SUCESSO (Y) e SABOTAR (A) sem cursor, idênticos para todos; Resistência apertando (A) grava SUCESSO em silêncio, sem diferença visual, sonora ou de vibração.
- **Voto secreto:** só o selo **VOTOU** depois de votar; APROVOU/REJEITOU só na revelação.
- Nome do jogador em evidência, foto preenchendo o card, selo verde **NA BATALHA**, dossiê por extenso sem abreviações.
- Fontes Saira Condensed + Barlow; foco branco-ciano com cantoneiras; sem barra amarela.
- Tabela 5–10 exata; M4 com 2 sabotagens em 7–10 jogadores.

---

## ⚠️ CONFLITOS — decisão do Thiago antes de aplicar

### ⚠️ CONFLITO 1 — Pílulas R1–R5 nos cards
- **Documento UI/UX (L2):** remover as cinco pílulas de cada card (ilegíveis, repetem placar e dossiê); no máximo "3 missões" em texto.
- **Decisão travada com o Muse:** Thiago pediu pílulas **ovais, maiores e visíveis** no lugar dos pontinhos, e aprovou o conceito.
- **Meio-termo possível:** manter as pílulas ovais só onde cabem legíveis (Convocação 5–8 jogadores e HUD) e tirar onde apertam (Votação/resultado com 9–10), sem perder o histórico.
- **Decisão do Thiago:** ☐ manter pílulas ovais em tudo · ☐ remover dos cards · ☐ meio-termo acima

### ⚠️ CONFLITO 2 — Card ATUALIZAR na Home
- **Documento UI/UX (A5):** manter o card "Atualizar", trocando o ícone de play por seta de download.
- **Decisão travada com o Muse:** remover o card; Home com 3 cards (REGRAS, NOVA PARTIDA, CONTINUAR) e atualizar só pelo **ZL+ZR** discreto no rodapé.
- **Decisão do Thiago:** ☐ remover o card (ZL+ZR) · ☐ manter o card com ícone novo

### ⚠️ CONFLITO 3 — Foto do jogador: cor, corte e nome
- **Documento UI/UX (C3+C4):** foto sempre 4:5 sem cortar rosto, nome em faixa abaixo da foto; fotos sempre em cinza durante a partida, cor só no selo/borda com ✓/✗, para azul/vermelho não parecerem revelar o time.
- **Decisão travada com o Muse:** foto preenchendo o banner do card, nome grande sobre a área do card, retratos coloridos dos agentes.
- **Meio-termo possível:** foto preenchendo sem cortar o rosto (enquadramento 4:5 dentro do banner), nome em faixa sólida na base do card (legível e em evidência) e selo VOTOU neutro branco sem tingir a foto — mantendo o retrato colorido.
- **Decisão do Thiago:** ☐ foto colorida preenchendo (meio-termo) · ☐ foto cinza durante a partida · ☐ como está hoje

### ⚠️ CONFLITO 4 — Botões do Setup
- **Documento UI/UX (A2):** no Setup, (−) troca o agente e (X) cria robô, mas (−)/(X) são Pausa/Dossiê no resto do jogo; propor outros botões (ex.: ZR agente, Y robô) e confirmar antes.
- **Observação:** Y já é aprovar; trocar sem pensar pode criar outro conflito. Qualquer troca precisa do ok do Thiago.
- **Decisão do Thiago:** ☐ manter (−)/(X) no Setup · ☐ trocar (definir quais)

### ⚠️ CONFLITO 5 — Margem lateral e modo Dock
- **Documento UI/UX (L4):** testar overscan na TV; se cortar, margem ~64px laterais no Dock.
- **Contrato HTML v1.6:** margem 48px, palco 1280×720; código atual usa 36px e tem modo Dock 1920×1080 fora do contrato.
- **Decisão do Thiago:** depois de testar na TV — ☐ margem 48px (contrato) · ☐ margem maior no Dock · ☐ manter Dock 1080p / ☐ voltar tudo a 720p

---

## Correções sem conflito (aplicar nesta ordem)

### Segurança do jogo secreto
- **C1. Papel secreto:** o texto promete "Solte o botão para esconder novamente", mas só esconde num novo toque em (A) (`ui_role.h`, `main.cpp`). Trocar o texto para "Depois de ler, aperte (A) para esconder" e conferir o "Esqueci meu Papel". Aceite: o texto descreve exatamente o que o botão faz.
- **C5. Luz da TV:** fundo neutro e escuro igual para os dois times na revelação do papel; cor só na borda fina, nome do papel e selo; luminosidade parecida nas duas versões (não refletir azul/vermelho na sala).
- **C2. Tiro final:** segurar (A) por ~1,2s com anel de progresso no alvo; soltar ou mover o foco zera; rodapé "Segure para atirar"; cobrir toque na tela. Aceite: um toque simples nunca encerra a partida.

### Telas (desvios do HTML v1.6)
- **Votação:** cards horizontais como na Convocação; selo NA BATALHA visível em 5–10 jogadores (hoje some em 7–10); "SUA VEZ!" sem âmbar cheio; voto aberto com a mesma estrutura do secreto mostrando a escolha.
- **Convocação 9–10:** manter horizontal (5+5), selo **NA BATALHA** completo e **PRÓXIMO LÍDER** por extenso (hoje vertical e abreviado).
- **Dossiê:** carta grande deslizando da direita ao apertar (X); rodada por rodada com líder, equipe, quem aprovou/rejeitou com nomes, placar da votação, resultado e nº de sabotagens, incluindo propostas rejeitadas; placar de famílias discreto; texto ≥15px, tudo por extenso.
- **Pausa:** item único **"Dossiê da partida"** por extenso (hoje "Dossiê / Regras & Config" duplicando caminho).
- **Nome longo:** encolher a fonte até caber em uma linha; nunca cortar letras.
- **Tokens/geometria:** margem 48px, HUD 0–110, rodapé y664 h56, cores exatas do HTML em `ui_theme.h` (sujeito ao CONFLITO 5 no Dock).

### Legibilidade a 3 metros
- **L1. Tamanhos mínimos (720p):** nome ≥30px e sempre o maior texto do card; instruções/subtítulos 22px; secundário 18px; nada essencial abaixo disso. Criar tokens em `ui_theme.h`. Revisar "REJEIÇÕES" (12px), abas do Setup, "P1…P10", dicas, listas do Dossiê, contador "2 de 6 já viram".
- **L3. Rejeições:** bolinhas maiores + "1 de 5"; na 5ª proposta mostrar **"ÚLTIMA CHANCE: se rejeitar, os Espiões vencem"** na Convocação e na Votação.

### Consistência e acabamento
- **A1.** Títulos sem retângulos translúcidos atravessando o texto; título, brilho suave e linha fina; respiro entre placar, título e subtítulo.
- **A3.** Rodapé: um termo só para a mesma ação — "Trocar aba".
- **A4.** "sabotagem(ns)" → "1 sabotagem" / "2 sabotagens".
- **A5 (parte sem conflito).** "Veja os papéis do jogo" → "Como jogar e papéis".
- **A6.** Cortina: "VOCÊ É O(A) AGENTE" → "É A SUA VEZ" (nome uma vez só, em evidência).
- **A7.** Reduzir espaço vazio nos cards da Home e do resultado, aumentando textos.

### Documentação e repositório
- `AGENTS.md`: remover o fluxo antigo `npm run publish:downloads`; vale repo único + Release + manifest.
- `SWITCH_INSTALL.md`: atualizar para o repositório único (sem exigir repo só de downloads).
- Rótulos "v0.9.4" → "v0.9.5" no `GUIA_VISUAL_PARA_IA.md` e no título de `docs/PREVIEW_VISUAL_ATUAL.html`.
- **Não deletar** `the-resistance-switch-downloads` (ponte de atualização de instalações antigas); arquivar como legado, se for o caso.
- **Previews:** `native/tests/render_preview.cpp` copia desenho e usa dados fixos (versão 0.9.1); mover o desenho para funções compartilhadas jogo/preview e ler a versão de uma fonte única.

### Estrutural (depende do Thiago)
- Versionar `native/romfs/` (fontes, ícones `v16_*`, retratos, fundos) — hoje no `.gitignore`, só existe no PC. Sem isso nenhuma IA compila a partir do GitHub. Depende do Thiago enviar a pasta.
- CI só publica .nro pré-compilado; avaliar compilar no CI depois dos assets versionados.
- Código antigo nx.js e o `1_GERAR_NOVO_NRO.bat` da raiz (compila o projeto antigo) confundem: mover para `legacy/` com aviso ou remover com aprovação.

## Sugestões opcionais (depois das correções, com aprovação)

- **S1.** Guia da rodada: frase fixa de quem faz o quê agora ("ANA, escolha 3 pessoas").
- **S2.** Cronômetro: últimos 10s com número grande e som discreto.
- **S3.** Suspense: virar as cartas da missão uma a uma, sabotagem sem posição previsível, sem ordem que indique quem jogou. (Manter o embaralhamento aprovado.)
- **S4.** Fim de jogo: vencedor e motivo primeiro; troféus numa segunda página, nomes/papéis maiores.
- **S5.** Tutorial curto de 3 telas na primeira partida, pulável.
- **S6.** Acessibilidade: ícone + texto sempre junto da cor; volume separado música/efeitos, se não houver.
- Execução no modo "1 controle para 2 pessoas" simultânea: logística é decisão em aberto do Thiago, não inventar.
- Retratos gerados por IA: mesmo estilo/proporção, sem texto dentro da imagem.
- Animações só alpha/posição/escala/rotação. Interface em código, arte em imagem.

## Checklist final no Switch OLED

- [ ] Portátil (720p) e Dock, sentado a 3 m da TV
- [ ] 5, 6, 8 e 10 jogadores, com um nome longo
- [ ] Papel secreto e "Esqueci meu Papel"
- [ ] Execução: visual, som e vibração iguais para Sucesso e Sabotar
- [ ] Votação não mostra escolhas antes do fim
- [ ] Controle único, controle dividido e vários controles
- [ ] ZL+ZR atualiza no lugar pelo atalho, sem cópia manual nem .nro extra
