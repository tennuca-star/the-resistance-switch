# Guia de Edição Visual para o Muse — The Resistance (Switch v0.19.2)

Este guia define o fluxo oficial entre **Muse (design e revisões em HTML/CSS)**, **Thiago (aprovação visual no navegador)** e **Antigravity (conversão 1:1 para C++ / RmlUi no Nintendo Switch e publicação do `.nro`)**.

---

## 1. Arquivo Oficial para Editar

- **Arquivo principal:** [`docs/ui/jogo_completo_editor.html`](./jogo_completo_editor.html) (~290 KB, limpo, sem base64)
- **Versão atual rodando no Switch:** `v0.19.2` (`native/romfs/ui/*.rml` e `*.rcss`, motor nativo `libnx + SDL2 + RmlUi`)
- **Arquivo legado (apenas histórico, NÃO editar):** `docs/ui/jogo_completo.html` (1,52 MB com fotos em base64 e bugs já corrigidos)

### O que já foi limpo e corrigido no `jogo_completo_editor.html`
1. **81% mais leve (1,52 MB → 290 KB):** o bloco de 1,25 MB em base64 foi removido. As 18 fotos dos agentes carregam de `../../native/romfs/ui/agents/agente_01.jpg` até `agente_18.jpg` (com fallback automático para `raw.githubusercontent.com` se o HTML for aberto isolado fora do repositório).
2. **Fontes reais:** `Saira Condensed` (600/700/800) e `Barlow` (500/600/700) carregadas de `../../native/romfs/fonts/` + fallback Google Fonts.
3. **Bugs visuais corrigidos e verificados em 21 telas (0 invasões de área segura):**
   - Selo **`EM BREVE`** em *Modo Tabuleiro* em pílula compacta (não estica mais na largura do card).
   - **`Regras da Partida` (`COMO VOTAR`)**: `"Ninguém vê o voto"`, `"Recomendado"` e `"Aberta / Todo mundo vê na hora"` alinhados sem colisão nem corte.
   - **`Fim de Jogo` (5–10 jogadores)**: cards compactos que não invadem o placar nem os botões; selos de papel em 1 única linha sem tampar o rosto; papéis especiais da Resistência (**Comandante** e **Guarda-Costas**) em **azul** e Espiões em **vermelho**.
   - **Votação / Resultado (8–10 jogadores)**: os 10 mini-cards cabem com folga na largura de `1920px`.
   - **Barra de teclado do PC** desativada por padrão (não cobre mais o rodapé).
4. **Painel de Prévia / QA embutido (tecla `H` ou botão no canto superior esquerdo):**
   - Permite pular direto para qualquer uma das 27 telas (Parte 1 e Parte 2).
   - Alterna entre **5 a 10 jogadores**, **Com/Sem Save**, **Clássico/Completo**, **Votação Secreta/Aberta**.
   - Alterna visualização **TV Dock `1920×1080`** e **Portátil `1280×720`**.
   - Botão **`Área Segura`** desenha faixas tracejadas mostrando exatamente onde ficam topo e rodapé.
   - Abrir com `?shot=1` oculta o painel QA para capturas limpas.

---

## 2. Contrato Obrigatório de Conversão 1:1 para o Switch (RmlUi)

Para que **100% do que o Muse editar apareça idêntico no Nintendo Switch**, siga estas 7 regras:

### 2.1. Palco Fixo e Área Segura
| Zona | Altura fixa (em `1920×1080`) | Regra |
|---|---|---|
| Cabeçalho de menu (`.app-header` / `.appHeader`) | `128px` | Nenhum card/texto pode subir atrás dele |
| Placar da partida (`#score`) | `216px` | Nenhum card/botão pode subir atrás dele |
| Rodapé (`.app-footer` / `.foot`) | `112px` | Nenhum conteúdo pode descer atrás dele |
| **Área útil — Menus** | **`840px`** (`1080 - 128 - 112`) | Tudo precisa caber sem scroll vertical |
| **Área útil — Partida** | **`752px`** (`1080 - 216 - 112`) | Testar SEMPRE com **5, 8 e 10 jogadores** |

> No modo portátil do Switch (`1280×720`), o motor aplica escala `2/3` (`dp_ratio`). Tudo que cabe limpo em `1920×1080` com texto legível a 3 metros da TV escala perfeitamente em `1280×720`.

### 2.2. Paleta e Tipografia Travadas
- **Fontes únicas:** `Saira Condensed` (600, 700, 800) para títulos/nomes/badges e `Barlow` (500, 600, 700) para textos/rodapé.
- **Cores oficiais:**
  - Fundo/placa: `#111926` → `#050910` | Barras: `#060B11` | Divisória: `#313842`
  - Borda neutra: `#737373` | Dourado: `#E8B33C` | Seleção/Foco: `#F6D588`
  - Verde (Aprovar / OK): `#2FBF71` | Vermelho (Infiltrado / Sabotar): `#FF2E31`
  - Azul (Resistência / Sucesso): `#2E9BFF` | Texto: `#FFFFFF`, `#C7D2E0`, `#A6B3C4`

### 2.3. Compatibilidade CSS com RmlUi (Switch)
- **Use livremente:** `display: flex`, `display: grid` (colunas simples), `border-radius`, `linear-gradient`, `radial-gradient`, `border`, `box-shadow`, `opacity`, `transform`, `transition`, SVG simples ou PNG em `native/romfs/ui/`.
- **Evite (o RmlUi não renderiza igual):**
  - `backdrop-filter: blur(...)` (use fundo escuro semi-opaco `rgba(5,9,16,.88)`).
  - `filter: drop-shadow()` complexo ou `mix-blend-mode`.
  - Fotos embutidas em `data:image/...;base64` (use sempre os caminhos `../../native/romfs/ui/agents/agente_XX.jpg`).

### 2.4. Regras do Jogo que NUNCA Podem Quebrar
1. **Botões por POSIÇÃO (4 bolinhas), sem letras A/B/X/Y nos ícones:**
   - Esquerda (`Y`): Aprovar / Sucesso / Histórico (Dossiê)
   - Direita (`A`): Rejeitar / Sabotar / Confirmar (em menus)
   - Cima (`X`): Confirmar equipe (na convocação) / Dossiê
   - Baixo (`B`): Voltar / Sair (funciona em todas as telas)
   - `+` / `−`: Pausa
   - **Botões de trás (ZL/ZR) nunca aparecem em tela nenhuma.** Atualizar é card na Home.
2. **Execução Secreta 100% simétrica:** os dois lados (*Sucesso* à esquerda, *Sabotar* à direita) são idênticos para todos. Se um jogador da Resistência apertar Sabotar, o jogo grava Sucesso em silêncio — sem diferença visual, sonora ou de vibração.
3. **Votação Secreta:** mostra apenas `✓ VOTOU` até o último voto; nunca revela quem votou o quê antes da tela de resultado.
4. **Atualizador:** nunca oferece a mesma versão; nenhuma credencial no código.

---

## 3. Onde Mexer — Mapa Rápido de Telas no HTML

| Seção no HTML | Telas |
|---|---|
| **Parte 1 — Pré-jogo e Menus** (`#scr-*`) | `scr-home`, `scr-modo`, `scr-quantidade`, `scr-controles`, `scr-testar`, `scr-regras-partida`, `scr-continuar`, `scr-regras`, `scr-ajustes` (abas Som, Controles, Agentes, Conexão), `scr-atualizar` |
| **Parte 2 — Partida na TV** (`#p2host` Shadow DOM) | `scrQuem` (Quem vai jogar), `scrPreJogo`, `scrCortina`, `scrPapel`, `scrDebate`, `scrRodadaIntro`, `scrEquipe`, `dossierHTML`, `scrVotacao`, `voteResult`, `scrMissao`, `scrRevelacao`, `scrTiro`, `scrFim`, `scrPausa` |
| **Parte 3 — Futuro** | **Modo Tabuleiro** (jogar no Switch deitado na mesa com toque e metades gigantes — desenhado e jogável em `scr-tabuleiro`, junto de `scr-tutorial` e `scr-som`) |

### Divisão de Papéis (sem sobrescrever trabalho)
- **Muse:** edita `docs/ui/jogo_completo_editor.html` (e documentação em `docs/`). **Não toca em C++ (`native/src/**`) nem em `native/romfs/ui/*.rml`.**
- **Antigravity:** lê o diff aprovado pelo Thiago em `docs/ui/jogo_completo_editor.html`, converte 1:1 para `native/romfs/ui/*.rml/.rcss` + C++, testa em 1080p/720p, compila o `.nro` no devkitPro e publica a nova release para o Switch atualizar pelo Wi-Fi.

---

## 4. Prompt Pronto para o Thiago Colar no Muse

Copie e cole o bloco abaixo no Muse sempre que quiser pedir revisões ou novas telas:

```text
Vamos revisar e evoluir o design do meu jogo The Resistance para Nintendo Switch (versão atual no Switch: v0.19.2).

Repositório GitHub: https://github.com/tennuca-star/the-resistance-switch (branch main)

Leia primeiro estes dois arquivos do repositório:
1. docs/ui/GUIA_MUSE.md — contrato de conversão 1:1 para o Switch (RmlUi), áreas seguras e regras que não podem quebrar.
2. docs/ui/jogo_completo_editor.html — HTML completo, limpo e leve (290 KB, sem base64) com todas as 27 telas funcionando e painel de prévia (tecla H).

Regras importantes para suas edições:
- Edite diretamente o docs/ui/jogo_completo_editor.html (NÃO toque em arquivos C++ nem em native/romfs/ui/*.rml — o Antigravity faz a conversão 1:1 depois que eu aprovar).
- NÃO cole imagens em base64: mantenha os caminhos externos ../../native/romfs/ui/agents/agente_01.jpg .. agente_18.jpg.
- Respeite a área segura do palco 1920×1080 (topo 128px nos menus / 216px no placar, rodapé 112px) e teste com 5, 8 e 10 jogadores usando o painel "Prévia / Telas (H)" + botão "Área Segura".
- Mantenha a paleta oficial, fontes Saira Condensed + Barlow, botões por posição (4 bolinhas sem letra) e execução secreta 100% simétrica.

O que eu quero melhorar / adicionar agora:
[DESCREVA AQUI O QUE VOCÊ QUER MUDAR — ex: melhorar a tela de Controles, ajustar textos/espaçamentos, desenhar o Modo Tabuleiro, etc.]
```
