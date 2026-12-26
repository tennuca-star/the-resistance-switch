# The Resistance — Nintendo Switch OLED (Nativo C++ / SDL2)

Versão nativa em **C++ (`libnx` + `SDL2`)** de **The Resistance** feita especialmente para jogar em família na TV da sala (5 a 10 jogadores) e no modo portátil do **Nintendo Switch OLED**, a **60 fps** com memória estável e atualizações automáticas pelo próprio console.

---

## Principais Recursos (`v0.5.0`)

- **Modo TV (1080p) & Portátil (720p) a 60 fps:** Interface OLED de alto contraste pensada para leitura a 3 metros da TV, com ícones de botões em cruz (estilo Zelda — funciona igual com Joy-Con, Pro Controller e controles Xbox).
- **Regras Completas (5 a 10 jogadores):** Modo Clássico e Modo Completo (`Comandante`, `Guarda-Costas`, `Assassino`, `Falso Comandante`, `Espião Infiltrado`, `Espião Cego`), regra oficial das 2 sabotagens na Missão 4 (7+ jogadores), bots com IA heurística e salvamento automático.
- **3 Modos de Controle + 2 Modos de Votação:**
  - **1 controle (passa e joga)**, **Multi-controle (até 8 controles simultâneos)** e **Duplas (2 jogadores por controle)**.
  - **Votação na Sala (Joinha ao Vivo / Modo Juiz):** contagem `3... 2... 1... VOTEM AGORA!` + marcação rápida de quem rejeitou direto nos cards.
  - **Revelação dos Votos na Mesa:** todos os cards acendem em verde (`APROVOU`) ou vermelho (`REJEITOU`) ao final da votação.
- **Segredos Protegidos + Animações + Som + Vibração:**
  - Segurar `(A)` por `0,65s` com anel de progresso + banner gigante **`TIME AZUL — RESISTÊNCIA`** / **`TIME VERMELHO — ESPIÃO`**.
  - Terminal de missão **anti-cola** (duas cartas sempre visíveis em ordem aleatória) + **embaralhamento de cartas (`1,8s`)** antes da revelação.
  - **Áudio PCM nativo** (11 efeitos em SDL2) + **HD Rumble individual** por controle + **10 retratos de agentes** + **4 temas visuais** + **cronômetro opcional de debate**.
- **Atualizador Automático A/B no Console:** Busca a versão mais nova no repositório público de downloads, valida SHA-256 + cabeçalho `NRO0` e instala com rollback automático se algo falhar.

---

## Documentação do Projeto

- **[`docs/ARQUITETURA.md`](docs/ARQUITETURA.md)** — Mapa completo dos arquivos C++, fluxograma da partida, otimizações de performance e guia de build/publicação automática.
- **[`docs/COLETANEA-BASE.md`](docs/COLETANEA-BASE.md)** — Plano da base reaproveitável para a futura coletânea (Banco Imobiliário estilo RichUp + 50 jogos em 1).
- **[`native/README.md`](native/README.md)** — Histórico detalhado de versões e aprendizados reais no Switch OLED.
- **[`GUIA-COMPLETO-PARA-OUTRA-IA.md`](GUIA-COMPLETO-PARA-OUTRA-IA.md)** — Contexto histórico e diretrizes de segurança/privacidade do projeto.

---

## Como Instalar no Nintendo Switch
1. Baixe `the-resistance-nativo.nro` na Release mais recente do repositório público de downloads.
2. Copie para `sdmc:/switch/the-resistance-nativo.nro` e abra pelo hbmenu/Sphaira (modo completo, segurando `R` ao abrir um jogo).
3. As próximas atualizações são oferecidas e instaladas automaticamente pelo próprio jogo quando o Switch estiver conectado ao Wi-Fi.
