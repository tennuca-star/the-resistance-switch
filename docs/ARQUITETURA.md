# Arquitetura & Mapa Completo do Código — The Resistance (Nintendo Switch Nativo)

Este documento mapeia toda a arquitetura da versão nativa em **C++ (`libnx` + `SDL2`)** do projeto (a partir da **`v0.5.0`**), pensado para que qualquer desenvolvedor ou IA consiga entender, editar, compilar e publicar novas versões sem adivinhar nada.

---

## 1. Visão Geral do Repositório

| Repositório | Visibilidade | Função |
| :--- | :--- | :--- |
| `tennuca-star/the-resistance-switch` | **Público** | Repositório único: código-fonte C++, testes, scripts, documentações `.md`, previews reais (`preview_real/`), `manifest-nativo.json`, GitHub Actions e Releases `nativo-vX.Y.Z` com `the-resistance-nativo.nro`. |

> **Nota:** A partir da `v0.9.5`, tudo foi unificado em `tennuca-star/the-resistance-switch`. O antigo `the-resistance-switch-downloads` serve apenas como ponte única de migração Wi-Fi para quem ainda estava na `v0.9.1`/`v0.9.4`. O canal nativo usa `manifest-nativo.json` na `main` e Releases com tag `nativo-vX.Y.Z` marcadas como `Latest`.

---

## 2. Mapa de Arquivos (`native/src/`)

```text
native/
├── Makefile                  # Build devkitA64 (APP_VERSION sincronizado com o código)
├── icon.jpg                  # Ícone 256x256 do NRO no hbmenu/Sphaira
├── romfs/                    # Assets embutidos no .nro (gitignored; gerados pelos scripts)
│   ├── cacert.pem            # Bundle CA para libcurl + mbedtls
│   ├── fonts/                # display.ttf, body.ttf, body-bold.ttf
│   └── sprites/              # 12 ícones HD + agent_0.png .. agent_9.png
├── src/
│   ├── game_core.h           # Núcleo PURO de regras, papéis, bots IA e serialização (zero SDL/libnx)
│   ├── ui_gfx.h              # Kit gráfico 60fps: temas OLED, fontes, formas otimizadas, FX, sprites, botões
│   ├── vibration.h           # Motor HD Rumble individual para até 8 controles + Handheld (Switch + Xbox)
│   ├── sound_fx.h            # Sintetizador PCM nativo via SDL2 Audio (11 efeitos sem MP3/WAV externos)
│   ├── manifest_util.h       # Parser/validador de manifest JSON e caminhos A/B (.nro / .atual)
│   ├── dns_util.h            # Utilitários DNS puros (testáveis no host)
│   ├── update_check.h/.cpp   # Atualizador A/B seguro + rede pura (socketInitializeDefault, sem nifmCreateRequest)
│   └── main.cpp              # Máquina de telas, fluxo de partida, entrada (8 controles + Touch) e loop 60fps
└── tests/
    ├── test_core.cpp         # 2.290 verificações (regras 5-10p, Missão 4, papéis, bots, serialização)
    └── test_manifest.cpp     # 31 verificações (manifest, URLs seguras, slots A/B .nro/.atual)
```

---

## 3. Fluxo da Partida & Máquina de Estados

```mermaid
flowchart LR
    TITLE["SCR_TITLE\n(Menu Inicial)"] --> SETUP["SCR_SETUP\n(5-10 jogadores + bots)"]
    SETUP --> REVEAL["RoleReveal\n(Segurar A 0.65s + Banner Time)"]
    REVEAL --> NIGHT["Ritual Olhos Fechados\n(Modo Completo)"]
    NIGHT --> PROP["TeamProposal\n(Convocação + Cronômetro X)"]
    PROP --> VOTE["TeamVote\n(Joinha ao Vivo / Multi 8p / Secreta)"]
    VOTE -- "Rejeitada (<5)" --> PROP
    VOTE -- "5ª Rejeição" --> OVER["GameOver"]
    VOTE -- "Aprovada" --> EXEC["MissionExecution\n(Terminal Anti-Cola)"]
    EXEC --> MREV["MissionReveal\n(Embaralhamento 1.8s + 1.2s/carta)"]
    MREV -- "Próxima Missão" --> PROP
    MREV -- "3 Sucessos (Completo)" --> ASSASSIN["Assassination\n(Tiro Final no Comandante)"]
    ASSASSIN --> OVER
    MREV -- "3 Sabotagens ou Clássico" --> OVER
```

---

## 4. Decisões Críticas de Engenharia no Switch OLED

1. **Memória RAM controlada (`__nx_heap_size = 256 MiB`):** Uso real do heap fica em torno de ~120–135 MiB, estável em 60 fps no modo Dock (1080p com `SDL_RenderSetLogicalSize(1280, 720)`) e Portátil (720p).
2. **Wi-Fi estável no Atmosphere:** **Nunca** chamar `nifmCreateRequest` / `nifmRequestSubmit` (isso dispara o teste de conectividade bloqueado pelo anti-ban do Atmosphere e derruba o Wi-Fi ao fechar). Usar exclusivamente `socketInitializeDefault()` no `main()` e `nifmInitialize` somente leitura.
3. **Atualizador A/B seguro:** Baixa para `update.part`, confere tamanho exato + SHA-256 + magic `NRO0` no offset `0x10`, grava no slot inativo (`.atual`), troca `chave.txt` e faz boot-guard automático se a versão nova falhar ao abrir.
4. **Performance 60 fps em Tegra X1 (`ui_gfx.h`):**
   - `textWidth()` mede a largura via `stbtt_GetCodepointHMetrics` sem criar textura no cache.
   - `g_circleTex` e `g_ringTex` fazem anti-aliasing por GPU em `SDL_Texture` (eliminando serrilhado sem custo de CPU).
   - Fundo atmosférico cacheado por tema e `focusGlow(..., accent)` + `drawButtonPill()` para rodapés limpos.
   - `uiShutdown()` libera todas as texturas de texto, primitivas e sprites limpo na saída.
5. **Segredos protegidos na TV da sala:**
   - Revelação de papel exige **segurar `(A)` por `0,65s`** (Touch nunca fura segredos).
   - Terminal de missão exibe **sempre as duas cartas** (Sucesso e Sabotar) em ordem esquerda/direita aleatória para não entregar quem é espião pelo som dos cliques.
   - Cartas da missão são embaralhadas (`1,8s`) antes da revelação cadenciada (`1,2s`/carta).

---

## 5. Como Compilar, Testar e Publicar Automaticamente

### 5.1. Sincronizar Versão (5 lugares)
Antes de gerar uma nova versão `X.Y.Z`, atualize:
1. `native/Makefile` (`APP_VERSION`)
2. `native/src/main.cpp` (`kVersion`)
3. `native/src/update_check.cpp` (`kLocalVersion`, 2x `User-Agent`, `RESISTANCE-DISCOVER`)

### 5.2. Rodar Testes no Host
```bash
g++ -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra -Inative/src native/tests/test_core.cpp -o /tmp/test_core && /tmp/test_core
g++ -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra -Inative/src native/tests/test_manifest.cpp -o /tmp/test_manifest && /tmp/test_manifest
```

### 5.3. Compilar `.nro` via Docker (`devkitpro/devkita64:latest`)
```bash
docker run --rm -v "$PWD/native:/work" -w /work devkitpro/devkita64:latest bash -c 'make clean && make -j4'
```

### 5.4. Publicação Automática no GitHub
O repositório único público `tennuca-star/the-resistance-switch` contém `.github/workflows/publish-nativo.yml`. Basta enviar um commit órfão para a branch `release-staging` com:
- `.github/workflows/publish-nativo.yml`
- `the-resistance-nativo.nro`
- `manifest-nativo.json` (com `version`, `url`, `sizeBytes`, `sha256`, `changelog`, `buildDate`)

O GitHub Actions valida o cabeçalho `NRO0`, tamanho, SHA-256 e prefixo da URL, cria a Release `nativo-vX.Y.Z` marcada como `Latest`, anexa o `.nro` e atualiza `manifest-nativo.json` na `main` em ~11 segundos.

---

## 6. Como Expandir para a Coletânea (RichUp + 50 em 1)

Os módulos `ui_gfx.h`, `vibration.h`, `sound_fx.h` e `update_check.cpp` já são **independentes das regras do The Resistance**. Para adicionar um novo jogo (ex.: **Banco Imobiliário estilo RichUp**, Damas ou Xadrez), basta criar um novo header `games/<jogo>_core.h` puro + uma tela de jogo usando o mesmo kit gráfico/áudio/vibração e plugá-lo no Hub inicial (ver [`docs/COLETANEA-BASE.md`](COLETANEA-BASE.md)).
