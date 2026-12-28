# O jogo como homebrew de verdade — auditoria v0.14.2

Pesquisa feita em 2026-12-28 no código público dos homebrews que o
Thiago citou como referência (Sphaira, central de downloads) e nos
clássicos (Awoo Installer, DBI, Homebrew App Store, JKSV), conferindo
nosso jogo linha a linha contra eles. Onde o código não é público
(DBI), está marcado como não verificável — nada foi inventado.

## O que os homebrews provados fazem

| Prática | Quem faz | Nosso jogo |
|---|---|---|
| Socket iniciado na main, antes da interface, vivo até sair | Sphaira, hb-appstore (`socketInitializeDefault`) | ✅ igual desde sempre |
| `appletLockExit()` antes dos serviços, destravar no fim | Sphaira | ✅ v0.14.2 (todos os caminhos de saída destravam) |
| TLS verificado com CA embutido (`CURLOPT_CAINFO`) | hb-appstore | ✅ `romfs:/cacert.pem`; v0.14.2 explicita `VERIFYPEER=1`/`VERIFYHOST=2` |
| TLS **não** verificado (`VERIFYPEER=0`) | Sphaira ⚠️ | ❌ não copiado de propósito |
| `FAILONERROR`, seguir redirect só p/ HTTPS, timeouts, cancelar no meio | Sphaira, hb-appstore | ✅ v0.14.2 completou o `FAILONERROR` |
| Baixar p/ arquivo temporário, validar (SHA-256), só então promover, com backup e rollback | Sphaira | ✅ staging + SHA + slots A/B + `.bak` |
| Nunca sobrescrever o executável em execução antes de validar | Sphaira | ✅ |
| Relançar a versão nova com `envSetNextLoad` e sair limpo | Sphaira | ✅ |
| Sair limpo após atualizar (sem relançar) | hb-appstore | ✅ é o nosso fallback se não houver next-load |
| DNS pelo resolvedor do sistema, sem DNS próprio | todos | ⚠️ nosso jogo tenta DNS direto/DoH antes do sistema (histórico: o resolvedor do sistema já deu timeout de 8s no aparelho do Thiago); TLS continua verificado pelo nome |
| Serviço de rede do sistema (nifm) | Sphaira usa p/ leitura | ❌ removido na v0.14.1: no aparelho do Thiago disparava o diálogo 2160-8007 (servidor da Nintendo bloqueado no desbloqueio) |
| Thread de download com sinal de parada + espera com prazo antes de fechar socket | Sphaira | ✅ saída espera no máximo ~3s e nunca pendura |
| Detectar applet (Álbum) x application (forwarder/R num jogo) | Awoo, JKSV, hb-appstore | ✅ tipo registrado no log; buffers padrão são seguros nos dois modos; recomendado forwarder |
| Ícone + nome + versão no NACP | todos | ✅ `The Resistance` / versão sincronizada com `version.h` |

Fontes: código do [Sphaira](https://github.com/NaGaa95/sphaira)
(`main.cpp`, `download.cpp`, `main_menu.cpp`), do
[hb-appstore/libget](https://github.com/fortheusers/hb-appstore)
(`Utils.cpp`), do [Awoo](https://github.com/Huntereb/Awoo-Installer),
releases do [JKSV](https://github.com/J-D-K/JKSV/releases) e
[GameBrew/DBI](https://www.gamebrew.org/wiki/DBI_Switch) (DBI sem
fonte pública do app: internos não verificáveis).

## Proteção contra o erro voltar

O erro que travava atualização e saída (v0.11–v0.14.0) era uma função
chamando a si mesma segurando o cadeado da thread de rede. Na v0.14.2
isso virou **teste automático que roda no GitHub a cada subida**
(`native/tests/test_manifest.cpp`): se alguém reintroduzir a chamada
recursiva, chamar nifm, ou desligar a verificação TLS, a compilação
falha antes de publicar. Corpo truncado/404 também é testado: nunca
vira "atualização válida", vira erro simples com Tentar de novo.

## A ponte única v0.12.0 → v0.14.x (honesto)

Quem está numa versão com o bug (até v0.14.0) pode não conseguir se
atualizar sozinho: o defeito está **dentro** do arquivo instalado e
nenhuma versão nova conserta retroativamente o arquivo velho. É uma
ponte única, sem tirar o cartão e sem PC:

1. No Sphaira (ou na central de downloads), abrir o navegador/download
   e baixar `the-resistance-nativo.nro` da Release mais nova do GitHub
   (`github.com/tennuca-star/the-resistance-switch/releases`).
2. No gerenciador de arquivos do Sphaira, mover o baixado para
   `sdmc:/switch/the-resistance-nativo.nro`, substituindo o atual.
3. Abrir o jogo pelo atalho de sempre. Da v0.14.1 em diante o ZL+ZR
   atualiza sozinho — nenhuma cópia manual depois disso.

Se o ZL+ZR da versão velha funcionar de primeira (às vezes funciona),
nem a ponte é necessária.
