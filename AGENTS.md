# Instruções para Assistentes de IA (Claude Code, Antigravity, Gemini, Copilot…)

Projeto: **The Resistance — Edição Nintendo Switch OLED** (homebrew `.nro` nativo C++ `libnx`+`SDL2` em `native/`; código nx.js antigo é legado). Repositório único público `tennuca-star/the-resistance-switch`.
Dono: joga com os primos na TV da sala. **Responda sempre em português do Brasil.**

## Leia primeiro
0. `MAPA_DOS_ARQUIVOS.md` — onde fica cada tela/arquivo; desfragmentação geral feita na v0.9.8 (tela por arquivo + componentes/tokens compartilhados: mudar cor/banner/placar uma vez muda no jogo inteiro).
1. `docs/ARQUITETURA.md` — mapa completo (camadas, estados, controles, receitas, regras técnicas).
2. `docs/design/01-design-spec.md` — design aprovado (visual, interação, regras dos 2 modos).
3. `docs/design/00-documento-mestre-gemini.md` — visão original do dono.

## Comandos
```bash
npm install
npm test                 # obrigatório passar antes de qualquer entrega
npm run build:web        # dist/the-resistance-offline.html (preview)
npm run release:switch   # the-resistance-switch.nro (FAT, independente)
npm run update-server    # serve o .nro por Wi-Fi para o Switch (porta 8787)
npm run version:bump -- <patch|minor|major|X.Y.Z> "notas"
```

## Regras inegociáveis
- Um único **Canvas 2D 1280×720**, desenho limitado a ~30 FPS no Switch (input a cada frame; decisão do dono em 26/12/2026). **Zero HTML/CSS/DOM dentro do jogo.**
- **Zero emoji colorido** em `src/render/**` (vira `□` no Switch; há teste).
- Tudo dentro da Safe Zone `x 64..1216, y 36..684`.
- Navegação **só por foco discreto** (D-Pad/analógico + botões). Nada de cursor.
- O jogo **precisa funcionar com 1 controle**; multi-controle (até 8) é opcional.
- Áudio: só `AudioBufferSourceNode`/`GainNode` com PCM gerado; nunca `OscillatorNode`.
- Novo arquivo em `src/` → adicionar em `MODULE_ORDER` de `scripts/build-offline-html.mjs` **e** `scripts/build-switch.mjs`; não repetir nomes de nível superior entre arquivos (o build concatena tudo).
- Mudou versão → use `npm run version:bump` (sincroniza `package.json`, `nacp.version` e `APP_VERSION`).
- Segredos do jogo (papel, carta de missão) exigem "segurar (A)" e nunca podem vazar por toque/clique ou por overlays.
- Textos na tela em pt-BR. Rodapé de toda tela mostra os botões disponíveis.
- Fluxo: escreva/ajuste testes em `tests/` → implemente → `npm test` → build.

## Lançamento (repositório único)
1. Bump de versão: `APP_VERSION_STR` em `native/src/version.h` (fonte única) + `APP_VERSION` em `native/Makefile` + cabeçalhos de docs. Não mudar o formato de `manifest-nativo.json` (o CI regenera versão/changelog/sha).
2. Commit + push na `main` do repositório único `tennuca-star/the-resistance-switch`; Release com tag `nativo-vX.Y.Z` anexando `the-resistance-nativo.nro`. (O fluxo antigo de repo só de downloads está aposentado; ele fica só como ponte legada.)
3. No Switch: na Home, **ZL+ZR** atualiza dentro do jogo pelo Wi-Fi, no mesmo arquivo do atalho, sem cópia manual nem `.nro` extra.
