# Base Reutilizável — Coletânea de Jogos para Nintendo Switch OLED (50 em 1)

Esta arquitetura nativa em C++ (`libnx + SDL2`) foi desenhada para que **The Resistance** seja o primeiro jogo de uma base reutilizável para futuros jogos de família (Xadrez, Damas, Air Hockey, Tênis e, a longo prazo, uma coletânea estilo "50 jogos em 1").

## O que fica 100% reaproveitado em TODOS os jogos
1. **Motor de vídeo 60 FPS (Portátil 720p + Dock TV 1080p):**
   - `SDL_RenderSetLogicalSize(1280, 720)` + Safe Zone (`64..1216 × 36..684`) + cache de fontes `stb_truetype` + sprites `stb_image` + `FxEngine` (anéis, tremor, partículas).
2. **Entrada híbrida (1 controle, até 8 controles, Duplas e Touch no portátil):**
   - Navegação discreta por foco (D-Pad/analógico), ícones de botão em cruz por posição (Switch/Xbox), `SDL_FINGERDOWN` com `TouchHit` reverso (modais bloqueiam cliques abaixo) e vibração HD Rumble individual por controle (`Vibration`).
3. **Atualizador automático A/B + Chave (estilo CNX Updater):**
   - Lançador estável no atalho (`sdmc:/switch/<jogo>.nro`) + slots `jogo-a.atual` / `jogo-b.atual` + `chave.txt` + rollback automático por boot guard + consulta sem cache via GitHub API + `raw` + servidor LAN reserva.
   - Rede estável no Atmosphère: `socketInitializeDefault()` puro na `main()` + `nifm` somente leitura passiva (nunca submete `NifmRequest`, evitando conflito com anti-ban `ctest.cdn.nintendo.net`).

## Como criar o próximo jogo (ou juntar na coletânea)
- **Jogo separado (mesmo molde):** copie `native/`, troque o nome/pasta/manifest em `Makefile` e `update_check.cpp`, e substitua `src/game_core.h` + as telas de partida em `src/main.cpp`.
- **Coletânea "50 jogos em 1":** mantenha um único `.nro` com uma tela **Hub da Coletânea** escolhendo qual módulo `IGame` rodar (`resistance_core.h`, `richup_core.h`, `chess_core.h`, `checkers_core.h`, `solitaire_core.h`, etc.), compartilhando a mesma fonte, sistema de controles, vibração, Touch e o mesmo atualizador A/B!

## Jogos planejados pelo dono (ordem de prioridade)
1. **The Resistance** *(em produção — base principal, 5 a 10 primos na TV).*
2. **Banco Imobiliário moderno estilo RichUp (`richup.io`)** *(próximo grande jogo — visual limpo/moderno para jogar com os primos na TV).*
3. **Clássicos leves de tabuleiro e cartas:** Xadrez, Damas, Paciência, Spider, jogos de cartas rápidos, Air Hockey, Tênis e minigames leves de família (foco em 2 a 10 pessoas na TV + modo solo/bots).
