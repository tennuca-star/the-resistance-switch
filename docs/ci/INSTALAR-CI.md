> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# Instalar a automacao (uma unica vez, 1 minuto)

O aplicativo do Muse no GitHub nao tem permissao para criar arquivos em
`.github/workflows/` (erro 403 confirmado em 27/12/2026). Por isso o workflow
pronto esta guardado aqui em `docs/ci/build-release.yml` e precisa ser criado
uma unica vez pela interface do GitHub:

1. Abra https://github.com/tennuca-star/the-resistance-switch/new/main
2. No campo do nome do arquivo, digite: `.github/workflows/build-release.yml`
3. Abra `docs/ci/build-release.yml` no repo, copie todo o conteudo e cole.
4. Clique em "Commit changes" (commit direto na main).

Pronto: esse commit ja dispara o CI, que compila o .nro, publica a Release
nativo-v0.9.6, atualiza o manifest-nativo.json e versiona os assets
extraidos. Daí em diante, todo push na main com versao nova faz tudo sozinho;
voce so aprova e atualiza no Switch com ZL+ZR.

Opcional depois: substituir `.github/workflows/publish-nativo.yml` pelo
conteudo de `docs/ci/publish-nativo.yml` (aposentado) ou apagar o arquivo
antigo pela interface. Ele so roda na branch release-staging, nao atrapalha.
