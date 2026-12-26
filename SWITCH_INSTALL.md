# Guia Completo: Instalar e Atualizar no Nintendo Switch OLED (`.nro`)

## 1. Instalar no Nintendo Switch OLED Hoje (Arquivo `.nro` Já Pronto!)
O executável **`the-resistance-switch.nro`** (modo **FAT**, 100% independente, com ícone `256×256`, metadados NACP e todos os 12 sprites embutidos no `romfs`) não precisa de `prod.keys`, nem de Wi-Fi, nem de nenhum arquivo extra no cartão SD.

### Como copiar para o Switch:
1. Conecte o Switch ao PC (via **DBI → Run MTP Responder**, **Hekate → Tools → USB Tools → SD Card**, ou leitor de cartão microSD).
2. Copie **`the-resistance-switch.nro`** para a pasta:
   ```text
   sdmc:/switch/the-resistance-switch.nro
   ```
3. No Nintendo Switch, segure o botão **`R`** ao abrir qualquer jogo instalado na Tela Inicial *(modo **Title Override** — libera memória completa e aceleração de vídeo para rodar liso a 60 FPS no Modo Portátil e na TV)*.
4. No Homebrew Menu, escolha **The Resistance** e bom jogo!

### Dica para aparecer direto na Tela Inicial do Switch (Ícone no Menu HOME):
- Se quiser o ícone do jogo na Tela Inicial do Switch **sem perder o sistema de atualização por Wi-Fi**, crie um **NRO Forwarder** (com ferramentas como *nsp-forwarder* / *SPHINX*) apontando para `sdmc:/switch/the-resistance-switch.nro` usando o arquivo `icon.jpg` do projeto.
- Assim, toda vez que você atualizar o `.nro` pelo Wi-Fi dentro do próprio jogo, o ícone da Tela Inicial já abre a versão nova automaticamente!

---

## 2. Atualizações pelo Wi-Fi (Computador → Nintendo Switch)
Sempre que quiser adicionar um novo tema (ex.: Natal, Ano Novo), mudar cores, fontes ou regras:

1. No computador, aumente a versão em `package.json` (campo `"version"`, ex.: `"1.0.1"`) e em `src/platform/updater.js` (`APP_VERSION`), e rode:
   ```bash
   npm run release:switch
   ```
   *(Isso regenera os sprites, empacota `romfs/main.js` e cria o novo `the-resistance-switch.nro`.)*
2. Ainda no computador (conectado no **mesmo Wi-Fi** que o Switch), inicie o servidor local de atualização:
   ```bash
   npm run update-server
   ```
   O terminal vai mostrar o endereço IP do seu PC, por exemplo:
   ```text
   ->  192.168.1.25:8787
   ```
3. No **Nintendo Switch**, abra **The Resistance** → selecione **ATUALIZAÇÕES (PC -> SWITCH)** na tela inicial (ou aperte **`-`** → aba **ATUALIZAÇÕES**).
4. Digite o IP mostrado no computador, aperte **`(A)` em Verificar Atualização** e depois **`(A)` em Baixar e Instalar**.
5. O jogo valida a assinatura binária `NRO0` antes de gravar (para nunca corromper o aplicativo) e substitui `sdmc:/switch/the-resistance-switch.nro` automaticamente. Feche e abra novamente o jogo no Homebrew Menu para carregar a nova versão!

---

## 3. Controles na Sala (1 a 8 Controles)
- **Até 8 controles conectados (`MULTI-CONTROLE`):** cada controle (`P1` a `P8`) vota simultaneamente na aprovação de equipe usando **`(A)` = Aprovar** e **`(B)` = Rejeitar**!
- **9 ou 10 jogadores (ou menos controles):** o jogo permite alternar rapidamente entre **1 Controle (Pass-and-Play)**, **Duplas (`C1..C4`)** ou **Multi-Controle (`P1..P8`)** em **3. SALA & CONFIG** ou apertando **`-`** a qualquer momento.

---

## 4. Pausa para Almoço / Descanso (Auto-Save)
- Aperte **`-`** (ou clique no analógico) em qualquer momento da partida para **Pausar**.
- O cronômetro de discussão para e a partida inteira (papéis secretos, placar, líder, rejeições e histórico) é **salva automaticamente** em `sdmc:/switch/the-resistance-save.json`.
- Mesmo se vocês fecharem o jogo para almoçar ou colocarem o Switch em modo de descanso, ao abrir novamente aparecerá o botão verde **`CONTINUAR PARTIDA SALVA`** na Tela Inicial!

---

## 5. Preview Offline no PC
- Abra `dist/the-resistance-offline.html` direto no navegador (duplo clique, 100% offline).
- Para reconstruir após edições: `npm run build:web`.
