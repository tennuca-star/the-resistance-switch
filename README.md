# The Resistance — Edição Nintendo Switch OLED

Jogo de dedução social **The Resistance** (5 a 10 jogadores) feito para jogar com a família na TV da sala usando um **Nintendo Switch OLED desbloqueado** (homebrew `.nro`). Também roda como **preview offline no navegador** para testar o design.

- 2 modos: **Modo 1 Clássico** (só Resistência x Espiões) e **Modo 2 Completo** (Comandante, Guarda-Costas, Assassino, Falso Comandante, Espião Infiltrado, Espião Cego)
- Elenco fixo da família (18 primos) + Bots (CPU) opcionais
- Funciona com **1 controle** (pass-and-play) ou **até 8 controles** votando ao mesmo tempo
- **Pausa com Auto-Save** (pode fechar o jogo e continuar depois)
- **Atualização dentro do jogo**: um botão baixa a versão nova do GitHub pelo Wi-Fi (com backup automático); PC vira Plano B
- 30 FPS no Switch (controle responsivo, animações mantidas), Canvas 2D 1280×720, sons sintetizados, sem internet

---

## Só quero instalar no Switch

1. Abra a branch **[downloads](https://github.com/tennuca-star/the-resistance-switch/tree/downloads)**, clique em **`the-resistance-switch.nro`** e depois no botão **Download** (seta para baixo, canto direito).
2. Copie para o cartão microSD em: `sdmc:/switch/the-resistance-switch.nro`
3. No Switch, **segure `R` ao abrir qualquer jogo** → abre o Homebrew Menu → escolha **The Resistance**.

Guia detalhado (ícone na Tela Inicial, controles, pausa, Wi-Fi): **[SWITCH_INSTALL.md](SWITCH_INSTALL.md)**

---

## Desenvolver / atualizar pelo PC

Requisitos: **Node.js 20+**, **Python 3 + Pillow** (`pip install pillow`, só para regenerar sprites) e **Git**.

```bash
git clone https://github.com/tennuca-star/the-resistance-switch.git
cd the-resistance-switch
npm install

npm test                 # roda todos os testes automáticos
npm run build:web        # gera dist/the-resistance-offline.html (abra com duplo clique)
npm run release:switch   # gera the-resistance-switch.nro (sprites + bundle + .nro FAT)
npm run update-server    # Plano B: serve o .nro pelo Wi-Fi para a aba ATUALIZAÇÕES do Switch
```

No Windows também dá para usar os atalhos com duplo clique:
- `1_GERAR_NOVO_NRO.bat` — gera o `.nro`
- `2_SERVIDOR_WIFI_SWITCH.bat` — liga o servidor de atualização Wi-Fi

### Fluxo para lançar uma atualização (ex.: tema de Natal)

```bash
npm run version:bump -- minor "Tema de Natal"   # atualiza a versão em todos os lugares
npm test
npm run release:switch
npm run update-server                           # no Switch: ATUALIZAÇÕES -> Verificar -> Instalar
git add -A && git commit -m "feat: tema de Natal" && git push
npm run publish:downloads                       # atualiza o .nro na branch downloads do GitHub
```

---

## Mapa do projeto

O mapa completo de como o jogo funciona (arquitetura, telas, regras, como adicionar temas) está em **[docs/ARQUITETURA.md](docs/ARQUITETURA.md)**.

Assistentes de IA (Claude Code, Antigravity, Gemini, Copilot etc.) devem ler **[AGENTS.md](AGENTS.md)** antes de mexer no código.

| Pasta | O que tem |
|---|---|
| `src/core/` | Regras oficiais, máquina de estados da partida, IA dos Bots |
| `src/render/` | Tudo que é desenhado na tela (Canvas 2D): tema/cores, componentes, telas |
| `src/input/` | Controles do Switch / teclado (navegação por foco, sem cursor) |
| `src/audio/` | Efeitos sonoros sintetizados (PCM) + vibração |
| `src/platform/` | Ponte navegador ↔ Switch, salvamento, atualizador Wi-Fi |
| `src/app.js` | Controlador principal: liga entrada → regras → telas |
| `scripts/` | Build do HTML, build do Switch, sprites, servidor Wi-Fi, versão |
| `tests/` | Testes automáticos (`npm test`) |
| `docs/design/` | Documento mestre original, spec de design e plano de implementação |
