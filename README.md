# The Resistance — Nintendo Switch OLED (Nativo C++ / SDL2)

Versão nativa em **C++ (`libnx` + `SDL2`)** de **The Resistance** feita especialmente para jogar em família na TV da sala (5 a 10 jogadores) e no modo portátil do **Nintendo Switch OLED**, a **60 fps** com memória estável e atualizações automáticas pelo próprio console.

---

## Principais Recursos (`v0.9.8` — Repositório Único Público + Redesign Visual TV 3m)

> **Downloads diretos:** [Baixar a última Release (`the-resistance-nativo.nro`)](https://github.com/tennuca-star/the-resistance-switch/releases/latest) · **Visual atual para IAs/design:** [`GUIA_VISUAL_PARA_IA.md`](GUIA_VISUAL_PARA_IA.md) e [`docs/PREVIEW_VISUAL_ATUAL.html`](docs/PREVIEW_VISUAL_ATUAL.html)

- **Tipografia & Ícones Nítidos (Zero Pixelado):** Fontes oficiais **Saira Condensed** (600/700/800) e **Barlow** (500/600/700/800) embutidas no RomFS + **28 ícones SVG vetoriais** rasterizados em PNG `256×256` + fundos pré-renderizados (`bg_warroom_v16.png` e `bg_redalert_v16.png`).
- **Foco AAA Branco-Ciano & Rodapé Refinado:** Adeus barra amarela! Foco com borda fina `#EAF7FF`, 4 cantoneiras táticas, elevação suave e opacidade `77%` nos cards fora de foco; rodapé centralizado com `D-Pad`, `(A)/(Y)/(X)/(B)` e `ZL+ZR` para atualizar.
- **HUD & Cards Horizontais Full-Portrait:** Pílulas ovais `R1–R5` no topo e no rodapé de cada card, fotos proporcionais `4:5` com nome gigante em evidência, selo verde **`NA BATALHA`** com espadas cruzadas, **botões travados `(Y)` Aprovar/Sucesso à esquerda e `(A)` Rejeitar/Sabotar à direita** com **regra anti-entrega silenciosa na Execução Secreta**, **Dossiê da Partida em 5 colunas (`R1`–`R5`) no `(X)`** (sem abreviações) e **Menu de Pausa em 2 colunas**.
- **Votação, Execução Secreta & Dossiê Confidencial:**
  - **Revelação de Papel:** Olhos Fechados → Cortina horizontal com nome gigante → Banner de facção + card tático com **painel lateral direito de aliados/espiões conhecidos**.
  - **Votação de Equipe:** todos os cards verticais na tela simultaneamente com selo **`✓ VOTOU`** no card inteiro, botões gigantes `(Y) APROVAR EQUIPE` / `(A) REJEITAR EQUIPE` e revelação aberta.
  - **Execução Secreta:** cards dos convocados com carimbo **`CARTA SELADA`**, 2 cartas grandes (`SUCESSO (Y)` e `SABOTAR (A)`) sem cursor que entregue o voto, embaralhamento real e câmera lenta na última carta.
  - **Fim de Jogo:** Cabeçalho aberto de vitória, **3 troféus em destaque** (`MAIS CONVOCADO`, `MAIS DESCONFIADO`, `MAIS CONFIANTE`) com retrato e fileira de revelação de todos os papéis.
- **Personalização, Áudio PCM & Atualizador Automático A/B:** Renomear via `swkbd`, cor/retrato por jogador, vibração por facção (1/2/3 pulsos), 14 efeitos PCM e atualização direta pelo Wi-Fi do Switch com validação SHA-256 + `NRO0` (agora apontando diretamente para este repositório único público).

---

## Documentação do Projeto

- **[`MAPA_DOS_ARQUIVOS.md`](MAPA_DOS_ARQUIVOS.md)** — Onde fica cada tela e cada arquivo, para editar uma tela por vez (Home completa em `ui_home.h`) e o plano de desfragmentação.
- **[`GUIA_VISUAL_PARA_IA.md`](GUIA_VISUAL_PARA_IA.md)** — Galeria visual das 23 telas reais em `preview_real/`, mapa dos arquivos C++ e Regras de Ouro para análise por qualquer IA.
- **[`docs/PREVIEW_VISUAL_ATUAL.html`](docs/PREVIEW_VISUAL_ATUAL.html)** — Painel HTML interativo com as 23 telas reais renderizadas pelo motor C++ embutidas em um único arquivo.
- **[`docs/PACOTE-IA-DESIGN-COMPLETO.md`](docs/PACOTE-IA-DESIGN-COMPLETO.md)** — **Pacote único pronto** (com Contrato de Sincronização HTML ↔ C++ SDL2, todas as possibilidades de 5 a 10 jogadores, 11 telas e prompt pronto) para enviar junto com o preview HTML para outra IA redesenhar.
- **[`docs/preview-atual-v0.8.0.html`](docs/preview-atual-v0.8.0.html)** — Preview interativo `1280×720` da interface histórica `v0.8.0`.
- **[`docs/GUIA-MESTRE-TELAS-E-POSSIBILIDADES.md`](docs/GUIA-MESTRE-TELAS-E-POSSIBILIDADES.md)** — Enciclopédia completa de TODAS as telas, blocos, overlays, ícones e possibilidades (Modo Clássico e Completo, 5–10 jogadores) + guia para editar no Figma/Canva.
- **[`docs/figma-templates/`](docs/figma-templates/)** — 9 templates `.svg` (`1280×720`) editáveis em camadas para arrastar direto no **Figma Grátis** ou **Canva**.
- **[`docs/MAPA-ASSETS-E-POSSIBILIDADES.md`](docs/MAPA-ASSETS-E-POSSIBILIDADES.md)** — Mapa mental de todos os assets, possibilidades de 5 a 10 jogadores, fontes, cores e filtro do que gerar por IA vs. C++.
- **[`docs/SPEC-DESIGN-v0.8.0.md`](docs/SPEC-DESIGN-v0.8.0.md)** — Especificação completa de UI/UX e arquitetura visual AAA da versão `v0.8.0`.
- **[`docs/BRIEFING-UI-PARA-IAS.md`](docs/BRIEFING-UI-PARA-IAS.md)** — Briefing de fluxo e telas do jogo para geração de mockups.
- **[`docs/COMO-JOGAR.md`](docs/COMO-JOGAR.md)** — Guia rápido para jogadores: como funciona a partida, os papéis, a votação na sala e os controles.
- **[`docs/PLANO-v0.7.0.md`](docs/PLANO-v0.7.0.md)** — Plano mestre das 40 melhorias funcionais implementadas na base `v0.7.0`.
- **[`docs/ARQUITETURA.md`](docs/ARQUITETURA.md)** — Mapa completo dos arquivos C++, fluxograma da partida, otimizações de performance e guia de build/publicação automática.
- **[`docs/COLETANEA-BASE.md`](docs/COLETANEA-BASE.md)** — Plano da base reaproveitável para a futura coletânea (visão futura).
- **[`native/README.md`](native/README.md)** — Histórico detalhado de versões e aprendizados reais no Switch OLED.
- **[`GUIA-COMPLETO-PARA-OUTRA-IA.md`](GUIA-COMPLETO-PARA-OUTRA-IA.md)** — Contexto histórico e diretrizes de segurança/privacidade do projeto.

---

## Como Instalar no Nintendo Switch
1. Baixe `the-resistance-nativo.nro` na aba **[Releases](https://github.com/tennuca-star/the-resistance-switch/releases/latest)** deste mesmo repositório.
2. Copie para `sdmc:/switch/the-resistance-nativo.nro` e abra pelo hbmenu/Sphaira (modo completo, segurando `R` ao abrir um jogo).
3. As próximas atualizações são oferecidas e instaladas automaticamente pelo próprio jogo quando o Switch estiver conectado ao Wi-Fi (`ZL + ZR` ou card **Atualizar**).
