# CI: push na main compila e publica sozinho

Workflow: `.github/workflows/build-release.yml`
(O antigo `publish-nativo.yml`, da branch `release-staging`, foi
desativado — só roda na mão e não publica nada. Pode apagar pela
interface do GitHub um dia.)

## O que acontece num push na main

Só dispara se o push tocar `native/**`, `icon.jpg`, `tools/**`,
`changelog-nativo.txt` ou o próprio workflow. Push só de docs não
compila nada.

1. **Testes host** — `native/tests/test_core.cpp` e
   `test_manifest.cpp` com g++ do runner. Se falhar, nada publica.
   (`render_preview.cpp` não roda: precisa de SDL2 do host e é só
   screenshot de preview.)
2. **Versão** — lida de `APP_VERSION` em `native/Makefile`. O CI
   confere que `kLocalVersion` em `native/src/update_check.cpp` é a
   mesma; se divergir, falha com mensagem clara (senão o jogo
   ofereceria o update para sempre, ou nunca).
3. **Assets** — `native/romfs/` (fontes, sprites, fundos, retratos,
   `cacert.pem`) e `native/icon.jpg` são versionados. Se um dia
   faltarem no repo, o CI baixa o `.nro` da release anterior pela URL
   do `manifest-nativo.json` (conferindo tamanho + SHA-256), extrai o
   romfs com `tools/extract_nro_romfs.py <arquivo.nro> <pasta>` e
   commita os assets de volta **uma vez** (commit do bot `[skip ci]`).
   Ícone: `native/icon.jpg` → `icon.jpg` da raiz → ícone embutido no
   `.nro` anterior → `NO_ICON=1` (ícone padrão do libnx, só aviso).
   Sem `romfs/cacert.pem` o CI falha de propósito: é o CA que o
   atualizador usa no HTTPS; sem ele o jogo nunca mais se atualiza.
4. **Build** — container oficial `devkitpro/devkita64`, com
   `dkp-pacman -Syu --needed switch-sdl2 switch-curl switch-mbedtls
   switch-mesa switch-zlib` (os portlibs que o Makefile linka:
   SDL2, curl, mbedtls, EGL/glapi/drm_nouveau via mesa, zlib; libnx
   vem na imagem). Gera `native/the-resistance-nativo.nro`, valida
   magic `NRO0` e o tamanho que o jogo aceita (100 KB–256 MB), e
   guarda como artefato do run por 14 dias.
5. **Publicação — só se a versão mudou:**
   - tag `nativo-v<versão>` não existe → cria a Release com o asset
     `the-resistance-nativo.nro` (modo `publish_new`);
   - tag existe mas o manifest não aponta para ela direito (ex.: um
     run morreu no meio) → conserta só o manifest a partir do asset
     já publicado, sem trocar o arquivo (modo `repair_manifest`);
   - versão já publicada e manifest confere → **não republica**
     (modo `skip`: só build + testes + artefato). Push sem bump de
     versão nunca gera release nova nem oferece update repetido.
   - manual: Actions → *Build e Release Nativo* → *Run workflow* com
     `force_republish` troca o asset da mesma versão (só para
     emergência; o normal é subir a versão).
6. **Manifest** — `manifest-nativo.json` na main é atualizado pelo bot
   (`version`, `url`, `sizeBytes`, `sha256`, `changelog`,
   `buildDate` em America/Sao_Paulo), no mesmo commit `[skip ci]` dos
   assets, se houver. É esse arquivo que o jogo instalado lê: ao abrir
   (ou ZL+ZR) ele oferece a versão nova no pop-up.

Anti-loop: commit do bot leva `[skip ci]`, push com `GITHUB_TOKEN` não
dispara workflow, e `manifest-nativo.json` não está nos `paths` do
trigger. Um run por vez (`concurrency`, sem cancelar quem publica).

## Para lançar uma versão nova

1. Subir `APP_VERSION` em `native/Makefile` **e** `kLocalVersion` em
   `native/src/update_check.cpp` (iguais).
2. Opcional: escrever o changelog (1 linha, sem aspas) em
   `changelog-nativo.txt` na raiz. Sem ele, o CI usa os assuntos dos
   commits desde a tag anterior.
3. Commit + push na main. Só isso.
4. No Switch: abrir o jogo e aceitar o pop-up de atualização (ou
   ZL+ZR para forçar a verificação).

## Se der errado

- **Run vermelho nos testes/build**: nada foi publicado; o manifest
  continua apontando para a versão anterior boa. Corrigir e dar push
  de novo (mesma versão serve, porque a tag ainda não existe).
- **Release criada mas manifest velho** (run morreu no commit do bot):
  o próximo push — ou rodar o workflow na mão — conserta sozinho
  (modo `repair_manifest`).
- **Versão menor que a do manifest**: o CI recusa (o jogo não oferece
  downgrade). Suba a versão.
- **Republicar a mesma versão** (asset quebrado): rodar o workflow na
  mão com `force_republish`. Quem já baixou a versão quebrada com o
  mesmo número **não** recebe oferta de novo (versão igual não é
  maior); nesse caso o certo é subir a versão.

## Conferência depois do primeiro push

1. Aba **Actions**: run *Build e Release Nativo* verde; no resumo do
   run, o modo (`publish_new` na primeira vez com versão nova).
2. Aba **Releases**: `nativo-v<versão>` com `the-resistance-nativo.nro`.
3. `manifest-nativo.json` na main com a versão nova e SHA-256 igual ao
   do resumo do run; commit do bot com `[skip ci]` (e, se o romfs foi
   extraído, `native/romfs/` aparecendo no repo nesse commit).
4. Nenhum run novo disparado pelo commit do bot.
5. No Switch (ZL+ZR / pop-up): oferece a versão nova, baixa, instala e
   reabre já nela — sem copiar arquivo.
6. Push seguinte sem bump de versão: run verde em modo `skip`, sem
   release nova.
