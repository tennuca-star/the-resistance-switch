# Como Testar no PC e Instalar no Nintendo Switch OLED (`.nro` / `.nsp`)

## 1. Testar 100% offline no PC (Preview Portátil & TV)
- **Arquivo único pronto (sem servidor):** abra `dist/the-resistance-offline.html` com duplo clique em qualquer navegador (Chrome, Edge, Firefox).
- **Para regenerar após edições:**
  ```bash
  npm run sprites
  npm run build:web
  ```
- Conecte um **Joy-Con / Pro Controller via Bluetooth** no PC ou use o **teclado** (`Setas`/`WASD`, `Enter`/`Espaço` = `(A)`, `Esc` = `(B)`, `X`, `Y`/`H` = Histórico, `Q`/`E` = `L/R`, `Shift` = `(+)`, `M`/`P` = `(-)`).

---

## 2. Gerar o `.nro` para o Nintendo Switch OLED (Recomendado — sem `prod.keys`)
No computador com **Node.js 20+** instalado e acesso à internet:

```bash
# 1. Gera os sprites PNG + icon.jpg (256x256) e o bundle romfs/main.js
npm run sprites
npm run build:switch

# 2. Empacota um .nro independente (FAT — não precisa de Wi-Fi nem runtime extra no SD)
npm run nro:fat
```

*(Opcional para futura coletânea com vários joguinhos: use `npm run nro` para gerar o modo **slim**, onde vários apps compartilham um único runtime em `sdmc:/nx.js/`.)*

### Instalando no Switch OLED (Atmosphère)
1. Copie o arquivo `.nro` gerado para o cartão microSD em:
   ```text
   sdmc:/switch/the-resistance-switch.nro
   ```
2. No Nintendo Switch, abra o **Homebrew Menu segurando `R` ao abrir qualquer jogo instalado** *(modo Title Override — libera 3 GB de RAM e GPU completa Skia a 60 fps)*.
3. Selecione **The Resistance** e jogue com **1 controle** (1 Joy-Con na horizontal, par de Joy-Con ou Pro Controller)!

---

## 3. Opcional: Gerar `.nsp` Instalável na Tela Inicial
O projeto já inclui `icon.jpg` (`256×256`), metadados NACP e `titleId` em `package.json`.
Como assinar um `.nsp` exige o arquivo **`prod.keys`** extraído do seu próprio Nintendo Switch (por exemplo via *Lockpick_RCM*), rode no seu PC onde o `prod.keys` estiver configurado:

```bash
npm run build:switch
npx nxjs-nsp --fat
```

Depois instale o `.nsp` gerado pelo seu instalador homebrew de preferência (DBI, Awoo ou Tinfoil). Como alternativa rápida sem precisar de `nxjs-nsp`, você também pode criar um *NRO Forwarder* apontando para `sdmc:/switch/the-resistance-switch.nro`.
