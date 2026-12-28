> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Pacote Completo para IA de Design — The Resistance (Nintendo Switch OLED)

> **Para a IA de Design que está recebendo este arquivo + `preview-atual-v0.8.0.html`:**
> Seu trabalho é **redesenhar completamente o visual do arquivo `preview-atual-v0.8.0.html`** mantendo 100% das telas, fluxos e regras descritas abaixo. Depois que o Thiago aprovar o HTML no navegador, um engenheiro C++ (`libnx + SDL2`) vai converter o seu HTML **pixel por pixel (99% idêntico)** para o jogo nativo do **Nintendo Switch OLED (`1280×720`, 60 fps)**.
>
> **Leia o Contrato de Sincronização (Seção 1) antes de escrever qualquer linha de CSS/HTML.** Tudo o que você fizer dentro dessas regras será reproduzido fielmente no Nintendo Switch — mesma fonte, mesmas cores, mesmos ícones nítidos, mesmo cabeçalho, mesmo rodapé e mesmo foco!

---

## 1. Contrato de Sincronização HTML ↔ C++ (`SDL2` no Nintendo Switch)

Para garantir **99% de fidelidade** entre o HTML que você criar e o jogo rodando na TV pelo Nintendo Switch (sem fonte errada, sem rodapé desalinhado e **ZERO ícones pixelados**):

1. **Palco Fixo Obrigatório (`1280 × 720` px):**
   - Toda a interface do jogo deve viver dentro de `#stage { width: 1280px; height: 720px; position: relative; overflow: hidden; }`.
   - A barra de controles de preview (trocar de tela e trocar de 5 a 10 jogadores) deve ficar **fora** de `#stage`.
   - Margem segura para TV: não encoste textos importantes nos últimos `28px` das bordas.
2. **Design Tokens Centralizados no `:root`:**
   - Declare TODAS as cores, raios de borda e fontes em `:root` (`--bg`, `--panel`, `--card`, `--border`, `--res`, `--res-deep`, `--spy`, `--spy-deep`, `--accent`, `--green`, `--text`, `--text2`, `--font-display`, `--font-ui`, `--font-body`).
   - O conversor C++ lerá esses valores hexadecimais diretamente.
3. **Fontes 100% Sincronizadas (`.ttf`):**
   - Use **exclusivamente Google Fonts gratuitas** com suporte completo a Português (`Á, É, Í, Ó, Ú, Ã, Õ, Ç`).
   - Escolha no máximo **2 famílias** (ex: `Rajdhani` ou `Barlow Condensed` para Display/Títulos + `Inter` ou `Montserrat` para UI/Corpo) e informe os pesos exatos usados (`600`, `700`, `800`). O Switch baixará exatamente os mesmos `.ttf`.
   - **Legibilidade na TV a 3m+:** corpo/botões `>= 15px`, nomes de jogadores `>= 22px`, títulos/banners `>= 30px`, placar `>= 36px`.
4. **ZERO Ícones Pixelados (SVG Vetorial Limpo):**
   - Todo brasão, escudo, máscara, coroa, mira sniper, ícone de carta (`SUCESSO`, `SABOTAR`), troféu e ícone de botão deve ser desenhado como **`<svg viewBox="0 0 256 256">` vetorial limpo** (ou `<symbol id="icon-...">`).
   - O conversor rasterizará cada `<svg>` em PNG HD (`256×256`) direto para o `romfs/sprites/` do Switch — garantindo nitidez absoluta na TV!
5. **Efeitos Compatíveis com `SDL2` (o que PODE e o que EVITAR):**
   - **PODE usar livremente:** cores sólidas, `rgba()` translúcido, `border-radius`, bordas finas, cantoneiras táticas, gradientes lineares simples (`linear-gradient`), sombras limpas (`box-shadow` de 1–2 camadas), elevação de card (`translateY`), escala sutil, virada 3D horizontal (`scaleX`).
   - **EVITE depender de:** `backdrop-filter: blur()` pesado (o SDL2 não faz blur gaussiano em tempo real; use vidro escuro `rgba(10,14,20,0.92)`), `mix-blend-mode` exótico ou animações SVG complexas com `filter`.
6. **Cabeçalho e Rodapé Padronizados:**
   - Defina uma altura fixa exata para o **Cabeçalho/HUD** (ex: `0..110px`) e uma altura fixa exata para o **Rodapé de Controles Switch** (ex: `664..720px`) e mantenha o mesmo padrão em todas as telas da partida.

---

## 2. O que o Thiago NÃO Gostou na Versão Atual (`v0.8.0`) — CORRIJA TUDO ISSO!

Feedback real testando na TV com o Nintendo Switch OLED:
- **ELIMINAR a barra/borda amarela grossa de seleção:** o destaque amarelo chapado está feio e amador. Substitua por um **foco elegante de console AAA** (ex: borda fina luminosa branca/ciano ou metálica + 4 cantoneiras sutis + card sobe `6px` + cards não focados ficam levemente escurecidos para dar contraste natural).
- **Trocar completamente as fontes:** a tipografia atual não tem cara de jogo AAA. Use um par moderno, forte e super legível a 3 metros da TV.
- **Refazer o Menu de Pausa por completo:** sair da caixinha empilhada simples e criar um **overlay tático de console em 2 colunas** (comandos à esquerda + status da partida, placar e atalhos rápidos de áudio/vibração à direita).
- **Melhorar drasticamente o Rodapé e os Botões do Switch:** botões `(A)`, `(B)`, `(X)`, `(Y)`, `(+)`, `(-)`, `D-Pad`, `L/R` bonitos, modernos e intuitivos para quem **nunca pegou um Nintendo Switch na vida**.
- **Tema "Sala de Guerra / Operações Táticas" (estilo *WAR* / *Rainbow Six* / *Valorant*):** atmosfera séria, imersiva, cinematográfica, sem cara de aplicativo genérico feito por IA.

---

## 3. Todas as Possibilidades do Jogo (5, 6, 7, 8, 9 e 10 Jogadores)

O seu HTML redesenhado **DEVE incluir um seletor interativo no topo (fora de `#stage`) para alternar entre `5 | 6 | 7 | 8 | 9 | 10` jogadores**, demonstrando que a grade de cards, o Setup, a Votação, o Tiro Final e o Fim de Jogo funcionam perfeitamente em **qualquer quantidade de pessoas** sem cortar texto nem encavalar!

### Tabela Oficial por Número de Jogadores

| Jogadores | Resistência (Azul) | Espiões (Vermelho) | Equipe por Missão (M1–M5) | Regra Especial M4 | Grade na TV (Convocação / Voto / Tiro Final) | Layout no Fim de Jogo |
| :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **5** | 3 | 2 | `2 - 3 - 2 - 3 - 3` | 1 sabotagem | 2 linhas: `3` em cima + `2` embaixo | 1 fileira alta (`5` cards) |
| **6** | 4 | 2 | `2 - 3 - 4 - 3 - 4` | 1 sabotagem | 2 linhas: `3` em cima + `3` embaixo | 1 fileira alta (`6` cards) |
| **7** | 4 | 3 | `2 - 3 - 3 - 4* - 4` | **2 sabotagens!** | 2 linhas: `4` em cima + `3` embaixo | 2 fileiras compactas (`4+3`) |
| **8** | 5 | 3 | `3 - 4 - 4 - 5* - 5` | **2 sabotagens!** | 2 linhas: `4` em cima + `4` embaixo | 2 fileiras compactas (`4+4`) |
| **9** | 6 | 3 | `3 - 4 - 4 - 5* - 5` | **2 sabotagens!** | 2 linhas: `5` em cima + `4` embaixo | 2 fileiras compactas (`5+4`) |
| **10** | 6 | 4 | `3 - 4 - 4 - 5* - 5` | **2 sabotagens!** | 2 linhas: `5` em cima + `5` embaixo | 2 fileiras compactas (`5+5`) |

> **Atenção:** em `7, 8, 9 e 10` jogadores, o medalhão `M4` no HUD superior precisa exibir um selo claro **`2 SABOT.`** (porque a Missão 4 só falha se tiver 2 sabotagens).

---

## 4. Modos de Jogo & Papéis (Clássico vs. Completo)

### Modo Clássico (Blefe Puro)
- Apenas **Agente da Resistência** (Azul) × **Espião** (Vermelho).
- Resistência não conhece ninguém; Espiões conhecem os outros Espiões.

### Modo Completo (6 Papéis Especiais Configuráveis com Switch `LIGADO / DESLIGADO`)
1. **Comandante** *(Azul)* — sabe quem são os Espiões (exceto o Infiltrado).
2. **Guarda-Costas** *(Azul)* — vê o Comandante e o Falso Comandante, sem saber qual é qual.
3. **Assassino** *(Vermelho)* — se a Resistência vencer 3 missões, ganha **1 tiro final** para tentar eliminar o Comandante e roubar a vitória!
4. **Falso Comandante** *(Vermelho)* — aparece para o Guarda-Costas como se fosse o Comandante.
5. **Infiltrado** *(Vermelho)* — invisível para o Comandante.
6. **Espião Cego** *(Vermelho)* — não conhece os outros Espiões (e eles não o conhecem).

---

## 5. Todas as Telas que Devem Existir no Preview HTML (11 Telas)

Mantenha e redesenhe **todas as telas abaixo** dentro do mesmo arquivo HTML interativo:

1. **`screen-home` — Menu Inicial:**
   - Topo: Título **THE RESISTANCE**, versão, status Wi-Fi, relógio `HH:MM`.
   - Cards grandes verticais com arte de cena: **REGRAS**, **NOVA PARTIDA** (destaque), **CONTINUAR** *(quando há save)* e **ATUALIZAR**.
   - Rodapé: `D-Pad Escolher` • `(A) Abrir` • `(X) Tutorial 30s` • `(-) Controles`.
2. **`screen-setup` — Configuração da Partida (2 Abas):**
   - **Aba 1 (Regras):** Coluna esquerda com botões `5..10`, resumo automático (`X Resistência • Y Espiões • Missões`), cards `CLÁSSICO` / `COMPLETO` e opções (Votação: *Na Mesa / Na Sala Joinha / Multi-Controle / Duplas*, Cronômetro de Debate, Fase da Noite, Modo Mediador). Coluna direita com os 6 Papéis Especiais e switches `LIGADO / DESLIGADO`.
   - **Aba 2 (Jogadores):** Grade com os `5..10` cards dos jogadores mostrando retrato, nome, cor, `HUMANO / BOT CPU`, com atalhos `(Y) Renomear`, `(-) Trocar Retrato/Cor`, `(X) Bot CPU`, `(+) Iniciar`.
3. **`screen-role` — Revelação Secreta de Papel (Dossiê Confidencial):**
   - **Estado 1 (Cortina):** *"Passe o controle para [NOME]"* + anel de progresso *"Segure (A)"*.
   - **Estado 2 (Revelado):** Banner de facção (`TIME AZUL` / `TIME VERMELHO`) + card principal (retrato + brasão + nome do papel + descrição) + **painel lateral direito** (`ESPIÕES CONHECIDOS` / `ALIADOS`) quando o papel conhece alguém + faixa inferior de sigilo (*"Todos os outros desviem o olhar da TV!"*).
4. **`screen-convoke` — Convocação da Equipe:**
   - HUD superior completo (`Resistência 0/3`, medalhões `M1..M5`, trilha `DEFCON 0..5`, `Espiões 0/3`, cronômetro circular de debate, relógio `HH:MM`).
   - Faixa de instrução clara (`LÍDER [NOME]: convoque X agentes`) + contador `SELECIONADOS: Y / X`.
   - Grade de `5..10` cards com retrato retangular, Dog Tag `P1..P10`, histórico vertical `M1..M5` em cada card, selo `LÍDER`, selo `NA EQUIPE` e o **novo foco elegante (sem barra amarela!)**.
5. **`screen-vote` — Votação de Equipe (Em Andamento e Revelada):**
   - Todos os `5..10` cards na tela ao mesmo tempo!
   - *Durante voto secreto:* destaca quem está votando agora, mostra `VOTOU` nos que já votaram (sem entregar a escolha).
   - *Resultado revelado:* Banner de impacto (`EQUIPE APROVADA!` verde ou `EQUIPE REJEITADA!` vermelho + placar `X × Y`) e cada card mostra claramente `APROVOU` (verde) ou `REJEITOU` (vermelho).
6. **`screen-mission` — Execução Secreta da Missão (REGRA ANTI-ENTREGA!):**
   - Banner superior `EXECUÇÃO SECRETA DA MISSÃO`.
   - Linha superior com os `2..5` cards verticais dos convocados (`CARTA SELADA` verde / `SUA VEZ!` / `AGUARDANDO`).
   - Parte inferior com **2 cartas grandes lado a lado** — **`SUCESSO (A)`** (Azul) e **`SABOTAR (B)`** (Vermelho) — **SEM nenhum cursor de seleção** e **visualmente 100% iguais para Resistência e Espiões** (se um jogador da Resistência apertar `(B)`, o jogo aceita com o mesmo som/vibração e grava `SUCESSO` em silêncio!).
7. **`screen-reveal` — Embaralhamento & Revelação das Cartas:**
   - Mostra as `2..5` cartas viradas revelando `SUCESSO` (azul) ou `SABOTAGEM` (vermelho) + banner de resultado da operação (`OPERAÇÃO X — CUMPRIDA!` / `SABOTADA!`).
8. **`screen-sniper` — Tiro Final do Assassino:**
   - Clima de Alerta Vermelho, banner dramático `TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE`, grade de jogadores com o Assassino apagado e **mira sniper elegante** sobre o alvo em foco (`ALVO MARCADO — COMANDANTE?`).
9. **`screen-gameover` — Fim de Jogo:**
   - Banner gigante de vitória (`A RESISTÊNCIA VENCEU!` ou `OS ESPIÕES VENCERAM!`) + motivo (3 missões, 3 sabotagens, 5 rejeições, Assassino acertou ou errou).
   - **3 Troféus Destaques da Partida** (`MAIS CONVOCADO`, `MAIS DESCONFIADO`, `MAIS CONFIANTE`).
   - Revelação de todos os `5..10` jogadores com seus papéis verdadeiros e brasões.
10. **`screen-pause` — Menu de Pausa AAA (Overlay em 2 Colunas):**
    - Esquerda: `Continuar Partida`, `Esqueci meu Papel`, `Dossiê / Histórico`, `Áudio`, `Vibração`, `Modo Mediador`, `Encerrar Partida`.
    - Direita: Status ao vivo da mesa (placar, missão atual, rejeições DEFCON, regras ativas).
11. **`screen-dossier` — Dossiê / Histórico de Rodadas (`Y`):**
    - Tabela limpa das rodadas anteriores (Líder, Equipe convocada, Votos, Resultado da Missão) + aba do Placar Histórico da Família.

---

## 6. Prompt Pronto para Você Colar na Outra IA (Junto com os 2 Arquivos)

> *"Estou anexando `preview-atual-v0.8.0.html` e `PACOTE-IA-DESIGN-COMPLETO.md`. Redesenhe COMPLETAMENTE o arquivo HTML para parecer um jogo AAA de console de sala de guerra/operações táticas no Nintendo Switch OLED (`1280×720` fixo). Siga 100% do Contrato de Sincronização (Seção 1) para que depois seja convertido 99% idêntico para C++ (`SDL2`): elimine a barra amarela de seleção criando um foco elegante moderno, troque as fontes por Google Fonts AAA legíveis a 3m da TV, crie todos os ícones/brasões em `<svg>` vetorial limpo (zero pixelado), refaça o cabeçalho, rodapé e Menu de Pausa em 2 colunas, inclua todas as 11 telas e um seletor no topo (fora do palco `1280×720`) para testar `5, 6, 7, 8, 9 e 10` jogadores. Me devolva o arquivo HTML único completo e funcional."*
