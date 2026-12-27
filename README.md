# The Resistance — Nintendo Switch OLED (Nativo C++ / SDL2)

Versão nativa em **C++ (`libnx` + `SDL2`)** de **The Resistance** feita especialmente para jogar em família na TV da sala (5 a 10 jogadores) e no modo portátil do **Nintendo Switch OLED**, a **60 fps** com memória estável e atualizações automáticas pelo próprio console.

---

## Principais Recursos (`v0.7.0`)

- **Direção de Arte "Sala de Guerra / WAR" (60 fps):** Superfícies em grafite/aço escovado com alto contraste 3m+ (`#1D9BF0` / `#DC2626` / `#EAB308`), mesa tática com iluminação dinâmica por fase, cantoneiras de mira tática animadas, trilha de rejeições DEFCON, relógio `HH:MM` no topo e **zero ícones pixelados** (todos os 12 emblemas + 10 retratos de agentes em arte de estúdio HD).
- **Personalização dos Primos direto no Switch:** Renomeie qualquer jogador pelo teclado oficial do Switch (`swkbd` com `(Y)`), personalize cor + retrato de agente (`(-)`) e salve automaticamente a **"Mesa de Hoje"** e o **Placar Histórico da Família** no cartão SD.
- **Votação & Missão com Todos os Cards na Tela:**
  - **Votação de Equipe (Aprovar/Rejeitar):** todos os jogadores visíveis ao mesmo tempo em cards verticais Dog Tag; voto discreto direto nos botões `(A)/(B)` e **revelação aberta de todos os votos na mesa** ao final (além do modo Joinha ao Vivo e Multi-Controle até 8 controles).
  - **Execução de Missão (Sucesso/Sabotar):** todos os convocados visíveis ao mesmo tempo em cards verticais (`CARTA SELADA`), voto **100% secreto** direto nos botões (inclusive simultâneo em Multi-Controle!), embaralhamento real na mesa, **virada 3D (`scaleX`)** e **câmera lenta dramática** na última carta decisiva.
- **Clareza para Iniciantes & Imersão de Estúdio:** Abertura cinematográfica (2s, pulável), Tutorial visual 30s (`(X)` no menu), Tela "Resumo da Sala", Modo Mediador (Guia de Ação em 1 frase no topo), opção segura **"Esqueci meu papel"** na Pausa, mini-cards de aliados na tela secreta, mira sniper + batimento cardíaco no Tiro Final, 3 troféus "Destaques da Partida" no Fim de Jogo e **Teste e Mapa de Controles ao vivo**.
- **Áudio Tático PCM + Vibração Inequívoca:** 14 efeitos sonoros com volume (`Silenciar / Normal / Alto`), micro-pulso tátil em todo clique e vibração por facção (**1 pulso** Resistência, **2 pulsos** Especial Azul, **3 pulsos fortes** Espião!).
- **Atualizador Automático A/B Aprimorado:** Baixa no console, valida SHA-256 + `NRO0`, fecha threads com segurança e relança direto no slot A/B atualizado.

---

## Documentação do Projeto

- **[`docs/COMO-JOGAR.md`](docs/COMO-JOGAR.md)** — Guia rápido para jogadores: como funciona a partida, os papéis, a votação na sala e os controles.
- **[`docs/PLANO-v0.7.0.md`](docs/PLANO-v0.7.0.md)** — Plano mestre estruturado da próxima grande atualização (`v0.7.0`: estética *Sala de Guerra / WAR*, fontes 3m+, 40 melhorias e fluxo para IA).
- **[`docs/ARQUITETURA.md`](docs/ARQUITETURA.md)** — Mapa completo dos arquivos C++, fluxograma da partida, otimizações de performance e guia de build/publicação automática.
- **[`docs/COLETANEA-BASE.md`](docs/COLETANEA-BASE.md)** — Plano da base reaproveitável para a futura coletânea (visão futura).
- **[`native/README.md`](native/README.md)** — Histórico detalhado de versões e aprendizados reais no Switch OLED.
- **[`GUIA-COMPLETO-PARA-OUTRA-IA.md`](GUIA-COMPLETO-PARA-OUTRA-IA.md)** — Contexto histórico e diretrizes de segurança/privacidade do projeto.

---

## Como Instalar no Nintendo Switch
1. Baixe `the-resistance-nativo.nro` na Release mais recente do repositório público de downloads.
2. Copie para `sdmc:/switch/the-resistance-nativo.nro` e abra pelo hbmenu/Sphaira (modo completo, segurando `R` ao abrir um jogo).
3. As próximas atualizações são oferecidas e instaladas automaticamente pelo próprio jogo quando o Switch estiver conectado ao Wi-Fi.
