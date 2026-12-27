# The Resistance — Nintendo Switch OLED (Nativo C++ / SDL2)

Versão nativa em **C++ (`libnx` + `SDL2`)** de **The Resistance** feita especialmente para jogar em família na TV da sala (5 a 10 jogadores) e no modo portátil do **Nintendo Switch OLED**, a **60 fps** com memória estável e atualizações automáticas pelo próprio console.

---

## Principais Recursos (`v0.9.0` — Conversão do Design Aprovado `v1.6`)

- **Tipografia & Ícones Nítidos (Zero Pixelado):** Fontes oficiais **Saira Condensed** (600/700/800) e **Barlow** (500/600/700/800) embutidas no RomFS + **28 ícones SVG vetoriais** rasterizados em PNG `256×256` + fundos pré-renderizados (`bg_warroom_v16.png` e `bg_redalert_v16.png`).
- **Foco AAA Branco-Ciano & Rodapé Refinado:** Adeus barra amarela! Foco com borda fina `#EAF7FF`, 4 cantoneiras táticas, elevação suave e opacidade `77%` nos cards fora de foco; rodapé centralizado com `D-Pad`, `(A)/(Y)/(X)/(B)` e `ZL+ZR` para atualizar.
- **HUD & Cards Horizontais Full-Portrait:** Pílulas ovais `R1–R5` no topo e no rodapé de cada card, foto preenchendo toda a faixa esquerda, nome em evidência, selo verde **`NA BATALHA`** com espadas cruzadas, **botões travados `(Y)` Aprovar/Sucesso à esquerda e `(A)` Rejeitar/Sabotar à direita** com **regra anti-entrega silenciosa na Execução Secreta**, **Dossiê da Partida por extenso no `(X)`** (sem abreviações) e **Menu de Pausa em 2 colunas**.
- **Votação, Execução Secreta & Dossiê Confidencial:**
  - **Revelação de Papel:** Banner de facção + card tático com virada 3D + **painel lateral direito de aliados/espiões conhecidos** + faixa inferior de sigilo.
  - **Votação de Equipe:** todos os cards na tela simultaneamente, voto discreto e banner de impacto (`EQUIPE APROVADA!` / `EQUIPE REJEITADA!`) com revelação aberta.
  - **Execução Secreta:** cards verticais dos convocados com carimbo **`CARTA SELADA`**, 2 cartas grandes (`SUCESSO (A)` e `SABOTAR (B)`) sem cursor que entregue o voto, embaralhamento real e câmera lenta na última carta.
  - **Fim de Jogo:** Banner de vitória, **3 troféus em destaque** (`MAIS CONVOCADO`, `MAIS DESCONFIADO`, `MAIS CONFIANTE`) com retrato e fileira de revelação de todos os papéis.
- **Personalização, Áudio PCM & Atualizador Automático A/B:** Renomear via `swkbd`, cor/retrato por jogador, vibração por facção (1/2/3 pulsos), 14 efeitos PCM e atualização direta pelo Wi-Fi do Switch com validação SHA-256 + `NRO0`.

---

## Documentação do Projeto

- **[`docs/PACOTE-IA-DESIGN-COMPLETO.md`](docs/PACOTE-IA-DESIGN-COMPLETO.md)** — **Pacote único pronto** (com Contrato de Sincronização HTML ↔ C++ SDL2, todas as possibilidades de 5 a 10 jogadores, 11 telas e prompt pronto) para enviar junto com o preview HTML para outra IA redesenhar.
- **[`docs/preview-atual-v0.8.0.html`](docs/preview-atual-v0.8.0.html)** — Preview interativo `1280×720` da interface atual `v0.8.0` pronto para abrir no navegador ou enviar para redesenho.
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
1. Baixe `the-resistance-nativo.nro` na Release mais recente do repositório público de downloads.
2. Copie para `sdmc:/switch/the-resistance-nativo.nro` e abra pelo hbmenu/Sphaira (modo completo, segurando `R` ao abrir um jogo).
3. As próximas atualizações são oferecidas e instaladas automaticamente pelo próprio jogo quando o Switch estiver conectado ao Wi-Fi.
