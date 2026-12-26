# Guia Completo: Instalar e Atualizar no Nintendo Switch OLED (`.nro`)

## 1. Instalar no Nintendo Switch OLED Hoje (Arquivo `.nro` Já Pronto!)
O executável **`the-resistance-switch.nro`** (modo **FAT**, 100% independente, com ícone `256×256`, metadados NACP e todos os 12 sprites embutidos no `romfs`) não precisa de `prod.keys`, nem de Wi-Fi, nem de nenhum arquivo extra no cartão SD.

### Como copiar para o Switch:
1. Conecte o Switch ao PC (via **DBI → Run MTP Responder**, **Hekate → Tools → USB Tools → SD Card**, ou leitor de cartão microSD).
2. Copie **`the-resistance-switch.nro`** para a pasta:
   ```text
   sdmc:/switch/the-resistance-switch.nro
   ```
3. No Nintendo Switch, segure o botão **`R`** ao abrir qualquer jogo instalado na Tela Inicial *(modo **Title Override** — libera memória completa e aceleração de vídeo para rodar liso a 30 FPS no Modo Portátil e na TV)*.
4. No Homebrew Menu, escolha **The Resistance** e bom jogo!

### Dica para aparecer direto na Tela Inicial do Switch (Ícone no Menu HOME):
- Se quiser o ícone do jogo na Tela Inicial do Switch **sem perder o sistema de atualização por Wi-Fi**, crie um **NRO Forwarder** (com ferramentas como *nsp-forwarder* / *SPHINX*) apontando para `sdmc:/switch/the-resistance-switch.nro` usando o arquivo `icon.jpg` do projeto.
- Assim, toda vez que você atualizar o `.nro` pelo Wi-Fi dentro do próprio jogo, o ícone da Tela Inicial já abre a versão nova automaticamente!

---

## 2. Atualizações dentro do jogo (GitHub, sem PC ligado)

No Switch, abra **The Resistance → ATUALIZAÇÕES → Verificar Atualização no GitHub → Baixar e Instalar**.
O jogo baixa a versão nova pelo Wi-Fi, confere o arquivo inteiro (tamanho + SHA-256),
guarda um backup jogável da versão atual (`sdmc:/switch/the-resistance/backup.nro`) e só então
troca o arquivo — exatamente o mesmo arquivo que o seu atalho da Tela Inicial abre.
Se cair a internet ou a energia no meio, o jogo atual continua intacto.
Depois de instalar, feche e abra o jogo de novo pelo atalho.

> Para isso funcionar, precisa existir o repositório **público só de downloads**
> `tennuca-star/the-resistance-switch-downloads` (sem código-fonte), com
> `manifest.json` na branch `main` apontando para o `.nro` de uma Release.
> O repositório do código continua privado.

### Plano B: atualizar pelo computador
Se o GitHub falhar: no PC, `npm run release:switch` e `npm run update-server`;
no Switch, **ATUALIZAÇÕES → Plano B**, digite o IP do PC, verifique e instale.
A instalação usa a mesma troca segura com backup.

---

## 3. Controles na Sala (1 a 8 Controles)
- **Até 8 controles conectados (`MULTI-CONTROLE`):** cada controle (`P1` a `P8`) vota simultaneamente na aprovação de equipe usando **`(A)` = Aprovar** e **`(B)` = Rejeitar**!
- **9 ou 10 jogadores (ou menos controles):** o jogo permite alternar rapidamente entre **1 Controle (Pass-and-Play)**, **Duplas (`C1..C4`)** ou **Multi-Controle (`P1..P8`)** em **3. SALA & CONFIG** ou apertando **`-`** a qualquer momento.

---

## 4. Pausa para Almoço / Descanso (Auto-Save)
- Aperte **`-`** (ou clique no analógico) em qualquer momento da partida para **Pausar**.
- O cronômetro de discussão para e a partida inteira (papéis secretos, placar, líder, rejeições e histórico) é **salva automaticamente** em `sdmc:/switch/the-resistance/save.json` (pasta única do jogo: log, save, backup e cache; só o `.nro` fica solto em `sdmc:/switch/`).
- Mesmo se vocês fecharem o jogo para almoçar ou colocarem o Switch em modo de descanso, ao abrir novamente aparecerá o botão verde **`CONTINUAR PARTIDA SALVA`** na Tela Inicial!

---

## 5. Preview Offline no PC
- Abra `dist/the-resistance-offline.html` direto no navegador (duplo clique, 100% offline).
- Para reconstruir após edições: `npm run build:web`.
