# Instruções para Assistentes de IA (Claude Code, Antigravity, Gemini, Copilot…)

Projeto: **The Resistance — Edição Nintendo Switch OLED** (homebrew `.nro` via nx.js + preview offline no navegador).
Dono: joga com os primos na TV da sala. **Responda sempre em português do Brasil.**

## Leia primeiro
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

## Lançamento
1. `npm run version:bump -- minor "descrição"` → `npm test` → `npm run release:switch`.
2. Commit + push na `main`. Depois `npm run publish:downloads` (publica o `.nro` na branch `downloads`, sempre com 1 commit só). Também pode anexar o `.nro` numa Release do GitHub se o ambiente permitir upload.
3. No Switch: aba **ATUALIZAÇÕES** com `npm run update-server` rodando no PC, ou copiar o `.nro` para `sdmc:/switch/`.
