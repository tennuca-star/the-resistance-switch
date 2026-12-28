> ⚠️ **HISTÓRICO — não é o estado atual do jogo.** Fonte da verdade: código em `native/src/`, `preview_real/`, `docs/DESIGN.md` e `MAPA_DOS_ARQUIVOS.md`.

# The Resistance — protótipo NATIVO do menu (libnx + SDL2)

Protótipo aprovado pelo dono em 26/12/2026, depois da tela de erro do
Atmosphere na v1.1.8 (nx.js). Objetivo: provar no aparelho que o caminho
nativo (o mesmo tipo de app do OQB Updater) navega sem fechar, com memória
baixa e estável. **Não substitui o jogo atual**: arquivo com nome distinto
(`the-resistance-nativo.nro`) para testar lado a lado.

## O que tem
- Menu inicial no visual aprovado (escudo/máscara, VS, botões com foco
  amarelo), **sem aba ATUALIZAÇÕES**.
- REGRAS E CONFIGURAÇÕES: abas REGRAS / PAPÉIS / CONTROLES /
  CONFIGURAÇÕES (L/R troca, B fecha; config alterna com A).
- NOVA PARTIDA: tela explicando que a partida entra na próxima etapa.
- Contador no canto: cliques, memória do processo (MiB) e tempo.
- Log em `sdmc:/switch/the-resistance/diagnostico-nativo.log` (pasta única):
  boot, heartbeat a cada 5 s, linha a cada 100 cliques, resultado da
  verificação de atualização.
- Atualização ao abrir: ~0,5 s depois da primeira tela, thread consulta o
  manifest público do GitHub (timeout de conexão 3 s / total 6 s). Sem
  internet ou erro: **silêncio total**. Com versão nova: modal
  "Nova versão vX.Y.Z encontrada. Baixar agora? (A) Sim (B) Agora não".
  Neste protótipo o Sim só registra a escolha — download liga na próxima
  etapa, com a instalação segura já usada (temporário, SHA-256, backup).
- 1 controle basta (D-Pad/analógico + A/B/L/R/+), pt-BR, safe zone
  x 64..1216 / y 36..684, rodapé com botões em toda tela, 1280×720.

## Build
Toolchain devkitPro em `~/workspace/devkitpro` (ver
`~/workspace/devkitpro-install/README.md` para como foi obtida/reproduzir;
`apt.devkitpro.org`/`pkg.devkitpro.org` retornaram 403 Cloudflare nesta
máquina, então a toolchain veio das camadas oficiais da imagem Docker
`devkitpro/devkita64`, extraídas sem Docker).

```bash
export DEVKITPRO=$HOME/workspace/devkitpro
export DEVKITA64=$DEVKITPRO/devkitA64
export PATH=$DEVKITPRO/devkitA64/bin:$DEVKITPRO/tools/bin:$DEVKITPRO/portlibs/switch/bin:$PATH
# sdl2-config/curl-config embutem /opt/devkitpro; o Makefile usa flags
# explícitas, mas um symlink ajuda ferramentas auxiliares:
#   ln -sfn $DEVKITPRO /opt/devkitpro
cd native && make -j4   # gera the-resistance-nativo.nro
```

## Resultado do build (26/12/2026)
- `the-resistance-nativo.nro`: **9.376.466 bytes** (~8,9 MiB; meta < 15 MB)
- SHA-256: `2a8c384ae16a1454d41c207633ddcf1987101538395a124d8f3bfdd65067b159`
- NACP: título "The Resistance (Nativo)", autor "Resistance Party", v0.1.0
- Não verificado sem o aparelho: abertura, navegação, memória real,
  modal de atualização e nitidez — é o teste do dono.

## Instalar para testar (lado a lado, sem apagar o jogo atual)
Copiar `the-resistance-nativo.nro` para `sdmc:/switch/` e abrir pelo
hbmenu/Sphaira (modo normal/completo, como ele já abre o jogo). O jogo
atual e o atalho dele ficam intactos.

## Roteiro de teste (critério de sucesso)
1. Abrir: menu aparece em poucos segundos, nítido, contador no canto.
2. Se houver internet, deve aparecer o modal de nova versão (o manifest
   público está na v1.1.8, maior que o protótipo v0.1.0) — testar (B)
   Agora não; fechar e abrir de novo e testar (A) Sim.
3. Navegar **500 cliques** (contador no canto): menu cima/baixo, entrar e
   sair de REGRAS E CONFIGURAÇÕES, trocar abas com L/R, alternar opções
   em CONFIGURAÇÕES, abrir NOVA PARTIDA e voltar.
4. Sucesso: sem fechar, sem tela de erro do Atmosphere, memória no
   contador estável e bem abaixo de 200 MiB.
5. Mandar `switch/the-resistance/diagnostico-nativo.log`.

## Notas técnicas
- Desenho: SDL2 (renderer acelerado + vsync), texto via stb_truetype com
  cache de texturas (teto de 600), sprites PNG via stb_image. Fontes Noto
  Sans (OFL) em `romfs/fonts/`; sprites reaproveitados do projeto JS.
- Rede: libcurl + mbedtls, CA bundle Mozilla em `romfs/cacert.pem`.
- Memória: `svcGetInfo(InfoType_UsedMemorySize)` do próprio processo.

## v0.1.1 — fechou em ~2s na v0.1.0 (log real do dono, 26/12/2026)
Log dele tinha só 3 linhas (boot, memória, argv0): morria logo depois,
antes de qualquer outro passo logado — ou seja, em controle/SDL/janela/
renderer/primeiros frames/thread de rede (não havia log entre eles).
Memória estranha explicada: `usada=3185MiB total=3189MiB` já no boot é a
**reserva** do heap do libnx (pega quase toda a RAM do processo), não uso
real — e pode deixar GPU/socket sem espaço fora do heap.

Correções v0.1.1:
- Log com `fsync` a **cada passo** de inicialização (passo 1..9: log,
  romfs, controle, SDL, janela, renderer+nome/flags, tela mínima, fontes,
  1º frame) + `appletType` e memória total no cabeçalho.
- Tela mínima (fundo + faixa amarela) apresentada **antes** de
  fontes/sprites/rede; renderer com fallbacks acelerado+vsync →
  acelerado → software.
- Heap limitado a 256 MiB (`__nx_heap_size`); contador/log agora medem
  uso real do heap (`mallinfo`), meta 50–150 MB do guia.
- Faltava `-lpthread` nas LIBS (o `sdl2-config` exige; SDL/EGL usam).
- Rede só depois de ~5 s de tela estável, thread do libnx com pilha
  explícita de 256 KB (std::thread + -fno-exceptions aborta se falhar),
  socket com buffers pequenos, qualquer falha = silêncio.
- Fonte/sprite faltando ou inválido nunca derruba (guards + teto 1024px,
  texturas 1x; sprites atuais 256×256).

Arquivos de teste (chat, autorizado; nada no GitHub):
1. `the-resistance-sanidade.nro` (228.426 bytes, só libnx, tela de texto
   "Abriu!") — testar PRIMEIRO: isola toolchain/empacotamento vs SDL.
   Log: `switch/the-resistance/diagnostico-sanidade.log`. Sai com (+).
2. `the-resistance-nativo.nro` v0.1.1 (9.376.466 bytes) — copiar por cima
   do anterior em `sdmc:/switch/`, abrir do mesmo jeito. Se fechar,
   mandar `diagnostico-nativo.log`: a última linha "passo N" diz onde.

## v0.1.2 — atualizador completo + rótulo correto (26/12/2026)
O protótipo v0.1.1 **abriu e rodou no aparelho com no máximo ~127 MB** —
o caminho nativo está provado. Decisões do dono: converter o jogo inteiro
para o nativo; antes de tudo, atualização via GitHub funcionando (ele não
quer mais copiar arquivo); iterar interface/tema depois, a pedido dele.

- Canal próprio: `manifest-nativo.json` no repo público de downloads
  (o `manifest.json` antigo do nx.js fica intacto). Campos: version, url,
  sizeBytes, sha256, changelog, buildDate.
- Ao abrir (~5 s de tela estável): verifica com retry (3x), oferece
  Sim/Não. Sim: baixa com barra de progresso (B cancela) para
  `sdmc:/switch/the-resistance/update.part`, confere **tamanho exato +
  SHA-256 + magic NRO0** (offset 0x10), grava backup jogável em
  `backup-nativo.nro`, troca exatamente o arquivo aberto (argv0) via
  rename com restauração se falhar, e avisa para fechar/abrir.
  URL só é aceita do repo público de downloads; redirect só HTTPS.
  Sem internet/erro: silêncio ou mensagem calma, nunca derruba.
- Rótulo NACP 0.1.2 (build limpo; conferido dentro do .nacp/.nro) —
  a v0.1.1 aparecia como 0.1.0 no Sphaira por NACP velho.
- Build: `the-resistance-nativo.nro` **9.401.042 bytes**, SHA-256
  `eedd4a217dda1137a94de65202ac1ea250baf84bf99b4390e4eb3d01d4bf5cad`.
- Staging em `~/workspace/the-resistance-downloads-staging/`:
  `manifest-nativo.json` + `RELEASE-nativo-v0.1.2.md`
  (tag sugerida `nativo-v0.1.2`, asset `the-resistance-nativo.nro`).
  Publicação pelo navegador (agente principal). Esta 0.1.2 ainda é
  copiada manualmente uma última vez (a 0.1.1 não baixava de verdade);
  da 0.1.3 em diante, só pelo console. Teste do atualizador: publicar
  a próxima versão e abrir o jogo — ele oferece, baixa e instala.

## Plano do porte completo (ordem testável, uma etapa por versão)
1. **v0.1.2** — atualizador completo (esta). Critério: instalar manual,
   abrir, memória ~127 MB, e na versão seguinte atualizar só pelo console.
2. **Núcleo**: portar regras/engine/bots do JS (`src/core/`, ~1.908 linhas
   puras) para C++ com os testes equivalentes; sem tela nova ainda.
3. **Setup da partida**: elenco de 18 primos, modos Clássico/Completo,
   bots, 1 controle pass-and-play.
4. **Partida**: revelação de papéis (segurar A), líder/equipe, votação,
   missão, trilha M1..M5, assassinato, fim de jogo/revanche.
5. **Pausa/save**: pausa com auto-save na pasta única, continuar partida.
6. **Áudio**: sons PCM nativos (SDL audio), volume das configurações.
7. **Multi-controle**: até 8 controles votando, duplas.
8. **Interface/tema**: iterações visuais a pedido do dono, sempre
   atualizando pelo console e conferindo memória no log.

## v0.1.3 — correção de rede/DNS do atualizador (26/12/2026)
Log real da v0.1.2 no aparelho: boot até o menu em 0,93 s, 60 fps,
154 cliques/56 s, memória 116→133,7 MiB estável, saída limpa — mas a
verificação de atualização falhou de novo após ~26 s:
`curl: Couldn't resolve host 'raw.githubusercontent.com'` (mesmo erro da
v0.1.1). O dono confirmou: **Wi-Fi ligado e conectado, IP local
atribuído** — não é Wi-Fi desligado; é a inicialização de rede/resolução
dentro do jogo.

Diagnóstico: o switch-curl do devkitPro resolve nomes pelo resolvedor do
sistema (getaddrinfo via sfdnsres do libnx; build sem c-ares/threaded
resolver), então DNS depende de socket inicializado do jeito padrão e de
conexão de internet estabelecida via nifm. A v0.1.2 usava config de
socket enxuta própria (sb_efficiency=1, buffers menores que o padrão) e
**não inicializava nifm nem pedia/esperava a conexão** — se o Wi-Fi não
estava associado naquele momento, o DNS só dava timeout (3 tentativas ×
8 s = ~26 s de silêncio, batendo com o log).

Correções v0.1.3:
- `socketInitializeDefault()` (config padrão, a mesma dos apps que
  funcionam) no lugar da config enxuta.
- `nifmInitialize(NifmServiceType_User)` + pedido oficial de internet
  (`nifmCreateRequest`/`nifmRequestSubmit`) com espera de até ~12 s pela
  conexão ficar pronta, antes de qualquer curl. Vale para verificação e
  download.
- Diagnóstico de rede completo no `diagnostico-nativo.log`: Wi-Fi
  ligado?, tipo/sinal/estado da conexão, IP/máscara/gateway/DNS1/DNS2,
  teste de DNS isolado (`getaddrinfo` de raw.githubusercontent.com e
  github.com, com tempo e erro detalhado) e cada tentativa do curl com
  código/HTTP — se falhar de novo, o log prova onde.
- Host alternativo na 2ª tentativa:
  `github.com/.../raw/main/manifest-nativo.json` (redireciona p/ raw);
  timeouts 5 s/10 s, espera de 2 s entre tentativas, IPv4 forçado.
- Rótulo NACP 0.1.3 conferido no arquivo. Memória: nada pesado novo
  (diagnóstico é texto na thread de rede).
- Build: `the-resistance-nativo.nro` **9.425.618 bytes**, SHA-256
  `d3dc821b8326f24c5933a22d48020688a9dbb4e70d04e899d35a7ccf49ac0042`.
- Staging: `manifest-nativo.json` (v0.1.3) +
  `RELEASE-nativo-v0.1.3.md` (tag `nativo-v0.1.3`). Publicação pelo
  agente principal. **Cópia manual necessária também nesta**: a v0.1.2
  instalada não resolve DNS, logo não consegue baixar a correção
  sozinha — a correção precisa estar na versão instalada para o
  download pelo console funcionar. Da v0.1.4 em diante, pelo console
  (se o DNS passar a resolver, como esperado).
- Teste: copiar por cima em `sdmc:/switch/`, abrir com Wi-Fi conectado,
  esperar ~15 s no menu e mandar o `diagnostico-nativo.log` — sucesso =
  linhas `rede: DNS raw.githubusercontent.com -> <IP>` e
  `manifest-nativo ok, remota=0.1.3` (sem oferta, pois é a mesma versão).

## v0.1.4 — rede em camadas + log automático (26/12/2026)
Log real da v0.1.3 (56 s, 65 cliques, memória ~128–130 MiB estável,
menu em 0,47 s, 60 fps): verificação iniciada em t=5,66 s e linhas de
rede só em t=49,61 s — **não foi uma espera única**: o diagnóstico é
acumulado e só entra no log no fim; os ~44 s são timeouts sequenciais
somados (2 probes DNS de 7,98 s + 3 tentativas curl com timeout de
resolução + esperas). socket/nifm rc=0, Wi-Fi ligado, conectado sinal
3/3, IP/gateway/DNS1/DNS2 presentes — mas `getaddrinfo`
(raw.githubusercontent.com e github.com) FALHOU gai=11 errno=110 em
7,98 s cada e o curl deu erro 6 nas 3 tentativas. Ou seja: **conexão
existe; o DNS do sistema (sfdnsres) não responde ao jogo** (roteador/
provedor podem bloquear/filtrar, ou o serviço não resolve neste
contexto; apps que funcionam podem usar resolução própria).

Estratégias v0.1.4 (todas logadas, menu nunca trava, timeouts curtos):
1. Pedido nifm de internet sempre (mesmo já conectado), espera curta.
2. **DNS direto via UDP** montando a query na mão (`src/dns_util.h`,
   parse com compressão/CNAME testado nesta máquina): DNS1/DNS2 do
   sistema, 8.8.8.8, 1.1.1.1 — 2 s cada.
3. **DoH por IP literal**: `https://1.1.1.1/dns-query?name=...&type=A`
   (depois 8.8.8.8), certificado válido p/ o IP, TLS verificado com o
   cacert do romfs; parse JSON testado e DoH real conferido da VM.
4. `getaddrinfo` do sistema por último (timeout dele ~8 s).
IP resolvido entra no curl via `CURLOPT_RESOLVE` (SNI/Host e TLS pelo
nome; verificação nunca desligada, nenhum token embutido). Hosts de
redirect do GitHub (release-assets/objects.githubusercontent.com)
também pré-resolvidos. Sem probes redundantes: 2 tentativas de
manifest no máximo.

**Log automático** (pedido do dono: não quer mandar arquivo sempre):
depois da verificação, 1x por abertura, em segundo plano, POST de só
diagnóstico (versão, timestamp, diag de rede, trecho do log local;
limite 3.500 bytes, IPs locais redigidos, sem nomes/segredos, falha
silenciosa) para tópico ntfy longo/aleatório. O tópico fica em
`native/log-topic.local.txt` (workspace, **fora** de Release/manifest);
coleta = GET `.../json?poll=1&since=12h` nesse tópico. Limites honestos:
o .nro público contém o tópico (quem extrair, vê — log é diagnóstico de
baixo risco) e **desta VM a coleta no ntfy.sh foi bloqueada** (proxy 403
e policy no browser.open em 26/12/2026): verificar a rota de coleta
antes de prometer ao dono. Log local no cartão continua como reserva.

- Rótulo NACP 0.1.4 conferido no arquivo.
- Build: `the-resistance-nativo.nro` **9.466.578 bytes**, SHA-256
  `2cacb962da380b6e8b09bfd2d197ed9e1f69eed5ad69237325f91162987eea9d`.
- Staging: `manifest-nativo.json` (v0.1.4) + `RELEASE-nativo-v0.1.4.md`
  (sem tópico/IPs). Não publicado (agente principal publica).
- **Cópia manual necessária também nesta**: a v0.1.3 instalada não
  resolve DNS, logo não baixa a correção sozinha. Se alguma estratégia
  da v0.1.4 funcionar no aparelho, da v0.1.5 em diante é pelo pop-up.
- Teste: copiar por cima em `sdmc:/switch/`, abrir com Wi-Fi conectado,
  esperar ~20 s no menu. Sucesso no log local: linha `DNS-UDP ... -> IP`
  ou `DoH ... -> IP`, depois `manifest-nativo ok, remota=0.1.4` (sem
  oferta, mesma versão). E conferir se o log automático chegou no tópico.

## v0.1.5 — variantes de inicialização de rede (26/12/2026)
Log real v0.1.4: menu 0,41s, 60fps, ~127MiB; socket/nifm rc=0, Wi-Fi
conectado 3/3, pedido nifm rc=0, IP/gateway/DNS presentes — mas NENHUMA
conectividade IP: DNS-UDP (sistema/8.8.8.8/1.1.1.1) timeout errno=11,
DoH 1.1.1.1 timeout curl=28, DoH 8.8.8.8 curl=7 errno=100 (ENETDOWN),
getaddrinfo gai=11 instantâneo. Dono: ao sair, Sphaira mostra "sem
internet" por um tempo e depois volta (app derruba/reinicia a conexão).
Metadados (parser em sandbox, sem executar): NACP nosso = OQB exceto
nome/autor/versão; nenhum dos dois tem NPDM (NRO = ícone/NACP/romfs) —
permissão herdada do hospedeiro, não é empacotamento. Exemplo oficial
libnx network/curl: só `socketInitializeDefault()` na main, sem nifm.
Hipóteses: pedido nifm fechado antes de usar a rede (v0.1.4), nifm
desnecessário, init na thread vs main, ordem, tipo de serviço bsd.
v0.1.5: 6 variantes, uma por abertura, avanço automático via
`sdmc:/switch/the-resistance/rede-variante.txt` (0 oficial sem nifm;
1 socket+nifm sem pedido; 2 pedido mantido aberto; 3 nifm antes do
socket; 4 config Auto buffers grandes; 5 socket na main antes do SDL).
Teste TCP cru 1.1.1.1:443 (errno+socketResult) decide: funcionou trava
a variante; falhou, próxima abertura tenta a seguinte. Probe falhando
encurta a resolução (sem ~13s de timeouts repetidos). Log automático e
pop-up mantidos. Build 9.487.058 bytes, SHA-256
50fc90e99e70972b0cc410dcb88ab3f8c1cbb3a8323afd3eabb0f9602c657f76,
rótulo NACP 0.1.5 conferido. Staging pronto, não publicado. Cópia manual
necessária (v0.1.4 não baixa); depois o dono só abre/espera ~15s/fecha,
repetindo até o log automático chegar ou o pop-up aparecer.

## v0.1.6 — log incremental + servidor no PC (LAN) (26/12/2026)
Log real v0.1.5 (5 aberturas, ~20-30s cada): boot ok, mem ~130MiB,
verificação iniciada t=5,67s, saída t=20,8s, NENHUMA linha de rede —
diag só gravado no fim e dono saiu antes; ntfy vazio. Correção: classe
`Diag` grava cada linha completa com fsync na hora (append no mesmo
diagnostico-nativo.log); main não duplica mais o detail no fim.
Ideia do dono aprovada: servidor no PC na mesma Wi-Fi, ZERO configuração
(sem digitar IP). Jogo: após TCP-probe externo (decisão da variante
intacta, rede-variante.txt não resetado), sonda TCP ao gateway:80
(recusado = alcançável; fallback :53; gateway lido via nifm só leitura
depois do probe), broadcast UDP 48737 `RESISTANCE-DISCOVER 1 v0.1.6`
(255.255.255.255 + broadcast da sub-rede, 3 rodadas), resposta
`RESISTANCE-SERVER 1 48738` com IP da origem. Achando servidor: manifest
via `http://<pc>:48738/manifest-nativo.json` (URL do .nro reescrita p/
LAN, validada: IP privado + porta 48738 + caminho exato), download LAN
com mesmas conferências (tamanho/SHA/magic/backup/troca), log POST
`/log` (até 24KB, IPs redigidos) e pula o envio externo; sem servidor,
fluxo GitHub direto igual. Tudo segundo plano, timeouts curtos, falha
silenciosa, cada sonda logada com resultado/errno/tempo.
Servidor PC em `../servidor-pc/` (Python stdlib único `servidor.py` +
`abrir-servidor.bat` + README pt-BR; tópico lido de `log-topic.txt` ao
lado, NÃO publicar servidor/tópico no repo público): escuta broadcast,
responde descoberta, recebe log (salva em logs/ + encaminha ao ntfy),
baixa manifest/.nro do GitHub público (cache + confere tamanho/SHA) e
serve ao Switch, imprime o que fez. Testado nesta VM: HTTP /log 200 +
salvou, /manifest-nativo.json buscou GitHub e reescreveu URL p/ LAN;
UDP não testável aqui (criação de socket UDP negada na VM).
Build 9.503.442 bytes, SHA-256
cf933d860f5ca53303176c1664c8532433e6621b17a2251bc5d6cf0caf5d4e3e,
rótulo NACP 0.1.6 conferido (DisplayVersion no .nacp). Staging pronto,
não publicado. Teste do dono: copiar 0.1.6 uma vez p/ sdmc:/switch/,
abrir servidor no PC (permitir firewall rede privada), abrir jogo ~30s
no menu na mesma Wi-Fi.

## v0.1.7 — painel de rede na tela + descoberta periódica (26/12/2026)
Teste real v0.1.6: servidor no PC não viu nada (descoberta LAN não
chegou), ntfy vazio; outros .nro funcionam no aparelho. Sem log local
novo, o diagnóstico precisa ser VISÍVEL: item novo no menu "REDE
(DIAGNÓSTICO)" com painel grande (fonte 19, 15 linhas, cores
verde/vermelho/amarelo) atualizado ao vivo via mutex a partir de cada
linha do Diag: variante, appletType, IP/gateway/DNS, TCP gateway,
broadcast descoberta (SO_BROADCAST/bind/sendto com errno), TCP externo
1.1.1.1, DNS, manifest — dono fotografa a tela, sem mandar arquivo.
Descoberta LAN repetida a cada ~10s por até ~10min (ou até log enviado/
sair): abrir o servidor depois do jogo ainda conecta, envia log e
oferece atualização. Revisão vs exemplos oficiais libnx e correções:
(1) socketInitializeDefault SEMPRE na main antes do SDL/thread (antes
só variante 5; demais inicializavam na thread após SDL/EGL) — variantes
agora só decidem nifm (0/4/5 sem, 1 sem pedido, 2/3 pedido aberto),
arquivo de variantes não resetado; (2) saída limpa: updateNetShutdown
para a thread periódica e faz nifmExit/socketExit (antes retornava sem
fechar — dono via Sphaira "sem internet" após sair); (3) errno do
sendto capturado na hora (antes lia valor velho) + SO_BROADCAST/bind
checados e logados; (4) curl_global_init 1x na main (não é thread-safe;
antes init/cleanup repetidos nas threads); (5) prioridade da thread de
rede 0x2C→0x30 (abaixo da main); download espera a thread de
verificação parar antes de usar a rede. Build 9.511.634 bytes, SHA-256
33a8d766e516b766fb8c492ad42caa879fcc4b45efda5bb04bb706c0283b221a,
rótulo NACP 0.1.7 conferido, magic NRO0 ok. Staging pronto, NÃO
publicado. Teste do dono: copiar 0.1.7 uma vez, abrir servidor no PC,
abrir jogo, entrar em REDE (DIAGNÓSTICO), esperar ~30s e fotografar.

## v0.1.8 — CAUSA RAIZ achada (forwarder) + prova do pop-up (26/12/2026)
**Sucesso no aparelho com a v0.1.7**: abrindo pelo **Sphaira** (não pelo
atalho/forwarder da Home), tudo conectou — TCP-probe OK em 0,02s, gateway
conectou, servidor no PC achado pela descoberta, manifest via PC
http=200, log automático chegou via PC e a variante
**2-pedido-nifm-aberto travou** (rede-variante.txt). **Causa raiz das
falhas anteriores: o atalho/forwarder da Home abria o jogo em modo sem
rede** (pacotes saíam e nada voltava: gateway/1.1.1.1 errno=116,
broadcast enviado sem resposta — fotos do painel REDE da v0.1.7);
pelo Sphaira a rede funciona. Regra prática: abrir sempre pelo Sphaira
(ou hbmenu em modo normal), não pelo atalho da Home.
v0.1.8 = **prova do atualizador por pop-up**: única mudança visível é o
selo verde no canto do menu "v0.1.8 — atualização pelo console
funcionou!"; resto igual (socket na main antes do SDL, variante travada
respeitada, log automático, servidor no PC, painel REDE, pop-up
Sim/Não). Build 9.511.634 bytes, SHA-256
322c820c25a32970926499f464752d5c0603a51402856ba39944fec5fb355bac,
rótulo NACP 0.1.8 e magic NRO0 conferidos no arquivo. Staging pronto,
NÃO publicado. Teste: publicar; dono abre a v0.1.7 pelo Sphaira com o
servidor no PC aberto, aceita o pop-up Sim, fecha/abre e confere o selo
verde da v0.1.8 no menu — sem copiar arquivo. Depois da prova, porte
completo na ordem: núcleo → setup → partida → pausa/save → áudio →
multi-controle → interface/tema.

## v0.1.9 — GitHub DIRETO primeiro + servidor sem cache (26/12/2026)
**Falha real da prova v0.1.8**: dono abriu a v0.1.7 pelo Sphaira, pop-up
NÃO apareceu, janela do servidor sem linha nova, nenhum log novo.
Causa: fluxo antigo perguntava ao servidor no PC PRIMEIRO e o servidor
cacheava o manifest por 60s — serviu a v0.1.7 velha (mesma versão
instalada), `hasUpdate=false`, e o GitHub direto nunca era consultado.
Correções: (1) **jogo**: verificação GitHub direto primeiro (manifest
raw, DNS do sistema; resolução em camadas só se falhar), pop-up
publicado ANTES de enviar log, timeouts curtos (probe 2s, manifest
connect 4s/total 8s), servidor no PC só reserva se o GitHub falhar;
log automático direto (ntfy) primeiro, PC reserva; descoberta
periódica só se o log não saiu; **status discreto no menu**
("Verificando atualizacao no GitHub..." / "Jogo atualizado" / "Nova
versao disponivel!") — nada de silêncio longo. Selo verde virou
"v0.1.9 — GitHub direto, sem depender do PC!". (2) **servidor PC**:
manifest SEMPRE fresco do GitHub (sem cache, cache-bust, no-cache),
janela registra com hora cada pedido (descoberta/manifest/arquivo/log
com IP do Switch) e mostra a versão do GitHub ao abrir; testado nesta
VM (2 pedidos seguidos = 2 buscas frescas, v0.1.8; POST /log 200).
Build 9.511.634 bytes, SHA-256
6f60b3356a10cde21b6d8d3bd1404dbdc35aca2937fbc25fdedc7216e83e27d8,
rótulo NACP 0.1.9 (offset 0x3060) e magic NRO0 conferidos. Staging
pronto, NÃO publicado. Teste: publicar; dono abre a v0.1.7 pelo
Sphaira (servidor do PC nem precisa estar aberto), vê o status no menu
e aceita o pop-up Sim; fecha/abre e confere o selo v0.1.9.

## v0.2.0 — retry persistente e visível (26/12/2026)
**Rede intermitente no aparelho**: pelo Sphaira às vezes funciona
perfeito (log 14:28), às vezes nasce morta (errno=116 em tudo, nem o
gateway responde), mesmo desligando/ligando o Wi-Fi. Dono pediu
"garantir que a internet vai estar funcionando". Resposta: o jogo
**insiste sozinho** — repete a verificação a cada ~20s por até
~10 min enquanto aberto, sem travar o menu. Cada tentativa: pedido
nifm **novo** (fecha o anterior, submete outro, mantém aberto) +
probe + GitHub direto primeiro + PC reserva. Se **2 tentativas
seguidas** falharem no probe, reinicializa o socket entre tentativas
(`socketExit`+`socketInitializeDefault`, só na thread de verificação;
download e saída esperam essa thread de verdade). Status sempre
visível no menu: "Verificando atualização... tentativa N" / "Sem rede
ainda, tentando de novo em Xs" / resultado; pop-up Sim/Não assim que
o manifest indicar versão nova, em qualquer tentativa. Log automático
na primeira tentativa que conectar (direto primeiro, PC reserva) com
histórico resumido das tentativas; painel REDE com tentativas
numeradas (`=== tentativa N ===`). Selo verde: "v0.2.0 — rede que
insiste até conectar!". Build 9.511.634 bytes, SHA-256
6c38373a2dc243d5185fce4344353f7f48cedc8d42e56499664b7c339db17309,
rótulo NACP 0.2.0 e magic NRO0 conferidos. Staging pronto, NÃO
publicado. Instalação: numa abertura em que a rede acordar, o pop-up
da v0.1.7 instalada oferece direto a v0.2.0 (pula 0.1.8/0.1.9).

## v0.2.1 — cartinhas verticais + botão VERIFICAR ATUALIZAÇÃO (26/12/2026)
**Prova real da v0.2.0**: dono instalou. ligou/desligou modo avião.
abriu pelo **atalho normal da Home** e o status mostrou "Jogo
atualizado (v0.2.0)" — rede + atalho funcionando (a rede estava
"zumbi": mostrava conectado mas não passava nada; modo avião
renegociou). Pedidos dele p/ v0.2.1: (1) **botão p/ forçar
atualização** e (2) **menu na vertical como cartinhas**. não os
bastões horizontais. Implementado: 5 cartinhas verticais lado a lado
(208×292. safe zone. foco levanta 14px + brilho amarelo. sprite +
rótulo em 2 linhas + sub). navegação esquerda/direita (cima/baixo
também). itens NOVA PARTIDA / REGRAS E CONFIGURAÇÕES / **VERIFICAR
ATUALIZAÇÃO** / REDE (DIAGNÓSTICO) / SAIR. Botão chama
`updateCheckForce()`: se a verificação automática ainda está no
retry. interrompe a contagem e tenta **agora**; se já terminou.
reinicia a thread (threadWaitForExit+threadClose antes de recriar);
main reseta `g_updateAnswered` p/ pop-up Sim/Não reaparecer mesmo
após um "Não". Automática ao abrir + retry + log automático
mantidos. Selo verde: "v0.2.1 — menu em cartinhas + botão
atualizar!". Build 9.515.730 bytes. SHA-256 76ceb85905a1b43dd95990fc4dfa2a5ace9b74e5f354a6d484118fc0beb4899c. rótulo NACP 0.2.1
(offset 0x3060 do .nacp) e magic NRO0 conferidos. Staging pronto.
NÃO publicado. Teste: publicar; dono abre a v0.2.0 (atalho normal).
aceita o pop-up Sim. fecha/abre e confere cartinhas + selo v0.2.1;
depois aperta VERIFICAR ATUALIZAÇÃO e vê o status reagir na hora.

## v0.2.2 — instalação adiada segura (26/12/2026)
**Teste real 0.2.0→0.2.1**: pop-up apareceu, dono aceitou, baixou,
mas a **instalação deu erro** (provável substituir o `.nro` em
execução). Sugestão dele: baixar, pedir pra fechar, instalar e abrir
já na nova. Implementado: download conferido (tamanho+SHA-256+magic
NRO0) vira `atualizacao-pendente.nro` + `atualizacao-pendente.json`
(meta versão/tamanho/sha) na pasta única — **não toca no arquivo em
execução**. Tela: "ATUALIZAÇÃO BAIXADA! Feche o jogo e abra de novo
para instalar. (A) ENTENDI". Na abertura seguinte, **antes do menu**,
`updateInstallPending(argv0)`: confere meta/pendente (versão maior,
tamanho, SHA, magic), backup jogável, `rename argv0->update.old`,
`rename pendente->argv0` (falha restaura), apaga old/meta; cada passo
logado com **errno** (log incremental + painel REDE). Código em
memória ainda é o velho, então tela honesta: "ATUALIZADO PARA vX!
Feche o jogo e abra de novo para rodar a versão nova." Cartinhas
verticais + botão VERIFICAR ATUALIZAÇÃO da v0.2.1 mantidos (dono
ainda não viu), retry/log automático mantidos. Selo verde: "v0.2.2 —
cartinhas + instala ao reabrir!". Build 9.515.730 bytes, SHA-256
80ec523e615a501998320d6bd29c9913aeb8f86bec22ebc5c19330d317617f66,
rótulo NACP 0.2.2 (offset 0x3060) e magic NRO0 conferidos. Staging
pronto, NÃO publicado. **Atenção**: dono está na v0.2.0, que ainda
instala do jeito velho — pop-up oferecendo a v0.2.2 pode dar o mesmo
erro de instalação; talvez precise copiar a v0.2.2 uma vez na mão
(ou o erro foi transitório e tentar de novo funciona). Da v0.2.2 em
diante o fluxo é baixar→fechar/abrir (instala)→fechar/abrir (roda).

## v0.2.3 — visual limpo + fecha sozinho p/ instalar (26/12/2026)
Dono instalou a v0.2.2 manualmente, gostou dos cards e da fonte.
Pedidos atendidos: **removidos** contador cliques/memória/tempo da
tela e banner verde grande de versão (versão só discreta no canto/
configurações); menu em cartinhas polido (sombra, fundo circular do
ícone, divisor, status de atualização em pílula discreta com ponto
verde). Fluxo de atualização: baixar → tela "ATUALIZAÇÃO BAIXADA! O
jogo vai fechar em 3s — abra de novo para instalar" com contagem e
(A) FECHAR AGORA → **fecha sozinho** → reabrir instala (pendente da
0.2.2) → tela "ATUALIZADO PARA vX!" com (A) FECHAR AGORA → reabrir
roda a nova. Botão VERIFICAR ATUALIZAÇÃO, retry, log automático e
painel REDE mantidos. Build 9515730 bytes, SHA-256 de05b67dac16303bf04b66af3004f497e22d7590881da3d946de1a770c6d1b30, rótulo NACP
0.2.3 e magic NRO0 conferidos; textos do banner/contador ausentes do
binário. Staging pronto, NÃO publicado. Teste: publicar; dono na
v0.2.2 aceita pop-up p/ 0.2.3 e confere fluxo completo.

## v0.2.4 — redesign com skills + instalador robusto (26/12/2026)
Teste real 0.2.2→0.2.3: pop-up/download OK, mas a instalação travou
na tela mínima azul com barra amarela e não trocou o arquivo do
atalho; dono abriu a 0.2.3 direto pelo pendente no Sphaira (funcionou)
e viu 4 "versões" listadas (0.2.2, backup 0.2.2, pendente 0.2.3,
antigo 1.1.7). Pediu redesign usando skills instaladas
(frontend-design, ui-taste, design-review, visual_build_delivery_gate,
adaptadas p/ SDL2 1280x720, sem HTML no jogo).
Visual: tokens (ink/panel/linha, azul Resistência x vermelho Espião,
amarelo só foco, verde só sucesso), escala 58/34/23/19/15,
espaçamento múltiplo de 8, faixa dupla azul/vermelha, um elemento
memorável (duelo escudo x máscara + cartinhas verticais com foco
suavizado que levanta), resto quieto. Home com subtítulo curto e
subs de 1 linha; regras em 4 linhas curtas; papéis nome+frase;
controles 6 linhas; configurações rótulo + pílula de valor; nova
partida enxuta; REDE discreta; modais unificados. Sem contador, sem
banner, versão discreta, fonte aprovada mantida, safe zone e rodapé.
Instalador: causa provável = instalação síncrona antes do menu
copiando o .nro em execução (via atalho) p/ backup + rename do
arquivo aberto, sem tela de progresso. Agora instala em thread com
tela "INSTALANDO ATUALIZAÇÃO..." e watchdog de 25s (libera menu com
explicação, jogo atual intacto); não copia o arquivo em execução
(backup = rename p/ backup-nativo.bak); prepara cópia
instalando.pendente, troca o arquivo original do atalho, fallback de
sobrescrita se rename falhar, restaura backup em falha; cada passo
logado antes de executar e incluído no log automático. Pendente vira
atualizacao-pendente.pendente e backup .bak (Sphaira não lista);
legados .nro migrados/limpos no boot. Pop-up Sim/Não, VERIFICAR,
retry, GitHub direto + PC reserva, conferências e fecha-sozinho
mantidos. Build 9515730 bytes, SHA-256
85b14de2b21ab1d1c5ee5c124bb981c77930001b531fc9ce855c66fea7148059,
NACP 0.2.4 e magic NRO0 conferidos. Staging pronto, NÃO publicado.

## v0.3.0 (2026-12-26) — jogo completo jogável
- Núcleo portado de `src/core/` para `src/game_core.h` (header-only, sem SDL/Switch): regras oficiais, modos Clássico/Completo, papéis especiais, bots, save/load validado. Testes host em `tests/test_core.cpp` (`g++ -std=c++17 -Isrc tests/test_core.cpp`): 480 partidas só de bots, 2290 verificações, 0 falhas.
- Partida de ponta a ponta: setup (elenco 18 primos, 5–10, modo, papéis, bots com X), revelação secreta segurar A + conhecimento do papel, ritual olhos fechados, líder/equipe, votação secreta pass-and-play (+ simultânea multi/duplas), missão secreta, revelação das cartas, assassinato, fim com papéis abertos, revanche, pausa (-) e auto-save (`partida-salva.txt`) com Continuar na home.
- Home hub: banner escudo x máscara à esquerda, cartões horizontais à direita (Nova Partida/Regras grandes; Configurações/Verificar/Rede/Sair menores), fonte maior que a 0.2.4.
- Configurações sem volume/gráficos; vibração real via libnx hid (toggle vibra na hora; código: curto=azul, forte=vermelho, 2 pulsos=especial, explicado em Controles); controles 1/multi/duplas com ícone.
- Atualizador/log automático da 0.2.4 mantidos. `.nro` 9.618.130 bytes.

## v0.3.1 (2026-12-26) — instalador definitivo (promoção + relançamento)
- Problema real: 0.2.4 baixou a 0.3.0, tela de instalar não trocou o arquivo original e ao reabrir pedia baixar de novo.
- Fluxo provado de homebrews que se atualizam: download conferido (tamanho/SHA/magic) vira pendente sem extensão listável; promoção transacional enquanto roda — pendente conferido -> `.new` ao lado do original (conferido) -> original vira `backup-nativo.bak` (rename) -> `.new` vira o original (rename; fallback cópia/sobrescrita) -> confere o original instalado (tamanho/SHA/magic); falha restaura o backup. Alvo = argv0 válido, sincronizando o caminho estável `sdmc:/switch/the-resistance-nativo.nro` do atalho se diferente.
- Após promover, `envSetNextLoad(alvo, alvo)` + saída limpa: hbloader relança já na versão nova (botão REABRIR AGORA ou automático em 3s). Sem suporte (`envHasNextLoad` falso): tela honesta fechar/abrir.
- Boot: limpa/migra legados (`atualizacao-pendente.nro`, `backup-nativo.nro`, `update.old`, `instalando.pendente`) com log; pendente válido de versão maior promove pelo mesmo fluxo, com tela INSTALANDO + watchdog de 25s.
- Cada passo logado antes/depois com errno (painel REDE, log incremental e log automático). Jogo completo da 0.3.0 intacto.
- Build 9.618.130 bytes, SHA-256 ad61b05330dbe89be0994a0d90985fbd2d5874272907503e73fc368f48362268, NACP 0.3.1, magic NRO0. Staging pronto, NÃO publicado.

## v0.3.2 (2026-12-26) — auditoria do atualizador: todas as possibilidades
Pedido do dono: pensar a longo prazo em tudo que pode acontecer ao
atualizar (função nova, trocar fonte, qualquer mudança) sem dar
problema. Fonte/tema/sprites vão no romfs dentro do .nro: trocam
junto com o arquivo, nunca ficam desencontrados. Save
(`partida-salva.txt`), configurações (agora persistidas em
`configuracoes.txt`: vibração + modo de controles), log e variante
de rede ficam na pasta única e NUNCA são tocados pela atualização.

Matriz de cenários (verificado/corrigido no código):
| Cenário | Comportamento |
|---|---|
| Download parcial/corrompido | tamanho exato + SHA-256 + magic NRO0; falhou, descarta `.part`, atual intacta |
| Stream maior que o manifest | teto na escrita aborta (não enche o cartão) |
| Cartão cheio | espaço livre (statvfs) conferido antes: precisa ~3x o arquivo; erro de escrita aborta |
| Manifest velho/cache | cache-bust + versão igual/menor nunca oferece; pulo de várias versões instala direto a mais nova |
| Manifest corrompido/hostil | saneamento: versão X.Y.Z, tamanho 100KB–256MB, SHA hex, URL exata do repo/arquivo |
| Queda de energia/fechar no meio | jornal `instalacao-jornal.txt` antes de mexer no original; boot seguinte conclui ou restaura backup; órfãos (`.part`, `.new`, pendente sem meta, meta sem pendente) limpos, sem acumular e sem listar no Sphaira |
| Falha em rename/cópia | fallback cópia/sobrescrita; verificação pós-troca; falha restaura `backup-nativo.bak` |
| Pendente que sempre falha | contador `attempts` na meta; na 3ª falha descarta pendente (atual/backup intactos) |
| Meta corrompida | descarta pendente+meta, atual mantida (não retenta pra sempre) |
| Versão nova crasha no boot | marcador `boot-ok` quando o menu fica de pé; 2 boots sem marcador = rollback automático pro backup + relança |
| `envSetNextLoad` indisponível | tela honesta fechar/abrir; arquivo já trocado |
| argv0 ≠ caminho do atalho | promove no argv0 e sincroniza `sdmc:/switch/the-resistance-nativo.nro` |
| Troca de versão/tema/fonte | marcador `versao-instalada.txt` invalida caches conhecidos; save/config preservados |
| Janela sem original | só entre os 2 renames seguidos (minimizada); se cair exatamente aí, recuperação manual: renomear `backup-nativo.bak` p/ `the-resistance-nativo.nro` no Sphaira |

Build 9.626.322 bytes, SHA-256
0652e62cb9b4e903330a26863dece15c5b3ee124cbbb5a85a1592fd29d43bcec,
NACP 0.3.2, magic NRO0, testes do núcleo 2290/0 falhas.
Staging pronto, NÃO publicado.

## v0.3.3 (2026-12-26) — launcher A/B + chave; observabilidade total
Falha real: 0.3.1 aceitou o pop-up da 0.3.2 (após o cache do GitHub
expirar) e não instalou; log automático não tinha linhas de
download/instalação (só era enviado na verificação). Trocar o arquivo
em execução via forwarder falhou repetido (0.2.1, 0.2.3, 0.3.2), então
o modelo mudou — ideia do dono ("chave ao fechar", pasta de
atualizações), mesma linha de launchers/updaters homebrew (CNX
Updater citado por ele: quem atualiza não é o arquivo rodando):

- **Principal estável** `sdmc:/switch/the-resistance-nativo.nro` (o do
  atalho) vira launcher: lê `the-resistance/chave.txt`
  (`<slot> <versão> <slot-anterior> <versão-anterior>`) e chainload
  (`envSetNextLoad`) o slot ativo `jogo-a.atual`/`jogo-b.atual` com
  marcador `resistencia-jogo`. Sem chave/slot inválido/sem chainload:
  o principal roda o jogo ele mesmo (bootstrap/fallback honesto).
  Cópia manual mais nova por cima do principal vence chave velha
  (versão da chave <= principal = roda principal).
- **Atualizar = gravar o slot INATIVO** (nunca o arquivo rodando nem o
  principal), conferir tamanho/SHA/magic, virar a chave (tmp+rename) e
  relançar pelo principal. Falha antes de virar a chave = jogo atual
  intacto. Rollback/boot guard e jornal da 0.3.2 mantidos; pendente no
  boot instala no slot inativo pelo mesmo caminho.
- **Observabilidade (pedido do dono)**: tela de atualização mostra o
  passo atual em pt-BR grande (preparando/conectando/baixando tentativa
  N/conferindo/gravando slot/virando chave/reabrindo); falha abre tela
  própria com passo + última linha de erro exata e botões
  (A) ENVIAR LOG DE NOVO / (B) FECHAR — sem toast genérico. Log
  automático é **reenviado após cada tentativa** (sucesso ou falha)
  com linhas de download/instalação/errno.
- Download: tentativa 1 sem pin de DNS (igual ao manifest que
  funcionou; pin UDP/DoH do CDN de redirect `release-assets` pode
  entregar IP velho e quebrar só o download), pin só na tentativa 2;
  loga curl/http/redirects/bytes/host final (sem token assinado).
  Manifest com `Cache-Control: no-cache` além do `?t=` (raw serviu
  velho mesmo com cache-bust).
- **Menor x major / próximos jogos**: hoje o slot troca o jogo inteiro
  (~9,6 MB, barato) — atualização menor e major usam o mesmo caminho
  seguro. Se um jogo crescer, o passo seguinte é pacote de arquivos
  específicos na pasta do jogo com manifest por arquivo (hash/tamanho)
  e a mesma chave virando a versão do pacote; major ocasional pode
  trocar o principal manualmente uma vez. A base (launcher A/B +
  chave + manifest + log automático + tela de passos) é reutilizável
  pros próximos jogos do dono (xadrez, damas, air hockey, tênis):
  troca-se pasta/nome/manifest, o mecanismo fica. Primo que instalar:
  copia 1 arquivo, cria atalho uma vez, depois só aceita o pop-up.
- Bootstrap: Thiago copia a 0.3.3 manualmente por cima do principal
  uma vez; da 0.3.4 em diante o pop-up instala no slot e relança.
Build 9.642.706 bytes, SHA-256
b0064670a7ef8ad41e5bee036b1abe017b01e94a8f1d145738cc2e3f3b28fb5b,
NACP 0.3.3, magic NRO0, núcleo 2290 verificações/0 falhas.
Staging pronto, NÃO publicado.

## v0.3.4 — rede honesta. home repaginada. botões em cruz (26/12/2026)
- **Status de rede honesto** (reclamação real: dizia conectado mas o
  GitHub não respondia): `updateNetState()` 0 verificando/2 GitHub sem
  responder = âmbar pulsante. 1 GitHub respondeu = verde. 3 sem rede =
  vermelho com risco. Texto curto na pílula da home; "Conectado" só
  após manifest responder. Probe OK + manifest mudo = âmbar
  "GitHub sem responder"; probe falhando = vermelho "Sem rede".
- **Home**: nome RESISTANCE 64px com sombra azul/vermelha. primeiro
  cartão (Nova Partida/Continuar) dominante 112px/40px. entrada em
  cascata com ease-out. foco com pulso. VS balançando. Skills
  frontend-design/ui-taste: um momento de motion. resto quieto.
- **Botões em cruz estilo Zelda** (`drawButtonCross`): 4 bolinhas na
  posição física (X cima. Y esquerda. A direita. B baixo). destacada
  com letrinha — controles Switch/Xbox do dono. Rodapé. home. modais.
  voto/missão e aba Controles; L/R como ombro. D-Pad como cruzeta.
- Launcher A/B + chave. log pós-tentativa e jogo intactos: esta é a
  prova do instalador via pop-up (0.3.3 instalada -> 0.3.4).
Build 9.642.706 bytes. SHA-256 4b2d846ad9400591b4fff21beef44ca423a375372dc14bcac28e16e4d87127b6.
NACP 0.3.4. magic NRO0. núcleo 2290 verificações/0 falhas.
Staging pronto. NÃO publicado.

## v0.3.5 — correção urgente do manifest (26/12/2026)
- **Causa raiz (log do aparelho)**: manifest http=200 mas sempre
  "incompleto/invalido" na 0.3.3. `urlAllowed()` comparava sufixo de
  25 chars; "/the-resistance-nativo.nro" tem 26 — toda URL válida era
  rejeitada. Bug da sanitização da 0.3.2.
- Correção: parser/sanitização em `src/manifest_util.h` (header-only),
  tamanho do sufixo via `strlen` da constante, sem número mágico.
  Rejeição agora loga o campo exato (`campo=versao=/tamanho=/sha256/
  url=`) no diag, painel REDE e log automático (GitHub, PC e meta).
- Teste host novo `tests/test_manifest.cpp`: manifest real da 0.3.4
  aceita, URLs inválidas rejeitam — 24 verificações/0 falhas.
  Núcleo: 480 simulações, 2290 verificações/0 falhas.
- **A 0.3.3 instalada não consegue se atualizar por esse bug**: cópia
  manual única da 0.3.5 por cima do principal; depois, prova do
  pop-up/launcher A/B na 0.3.6.
Build 9.650.898 bytes. SHA-256 51a13fd2d5631ec0223ccebeac2fe709633387ac7213669e26b565df2819c99d.
NACP 0.3.5, magic NRO0. Staging pronto. NÃO publicado.

## v0.3.6 — atualizador A/B blindado + visual v1.1.7 completo + Modo Dock + vibração individual (26/12/2026)
- **Atualizador A/B corrigido:**
  - `validRuntimeArgv0` em `src/manifest_util.h` (com testes host em `tests/test_manifest.cpp`: 31/31) agora aceita tanto `.nro` quanto os slots A/B (`.atual`) — antes, ao rodar a partir de `jogo-a.atual`, `validArgv0` recusava iniciar a atualização seguinte.
  - Rollback do Boot Guard em `updateCleanupLegacy()` agora vira `chave.txt` de volta para o slot anterior (ou volta ao principal estável) no modelo A/B.
  - `fetchManifestGitHub()` consulta primeiro a GitHub API raw (`Accept: application/vnd.github.raw`), evitando o cache de 5 minutos do `raw.githubusercontent.com`, com fallback para `raw.githubusercontent.com` e `github.com/raw` + DNS UDP/DoH e servidor LAN no PC.
- **Modo Dock (TV 1080p) + Portátil (720p):** `SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1")`, janela redimensionável, `SDL_RenderSetLogicalSize(g_ren, 1280, 720)` e consumo de eventos `SDL_PollEvent` a cada frame.
- **Visual completo da v1.1.7 portado para SDL2 (60 fps):**
  - HUD com placar Azul × Vermelho, 5 medalhões circulares grandes conectados, tag `2 SABOT.` na Missão 4 (7–10p) e trilha de rejeições `1/5..5/5`.
  - Cards dos jogadores com avatar circular colorido + inicial, barra dourada + coroa + tag `LÍDER`, trilha visual `M1..M5` por jogador, badge do último voto (`V`/`X`) e etiqueta `P1..P8` / `C1..C4` / `CPU`.
  - Anel circular de segurar `(A)` por 0,65s na revelação de papel (trava até soltar).
  - Terminal de Missão 100% anti-cola (duas cartas visualmente idênticas com ordem esquerda/direita sorteada a cada turno).
  - Overlay de Histórico de Dedução (`Y`) paginado com `L/R`.
  - Efeitos leves a 60 fps (`FxEngine`: anéis de pulso, tremor de tela em sabotagem/rejeição/assassinato, partículas na vitória).
- **Vibração individual & Multi-Controle (até 8):**
  - Corrigido o loop de votação simultânea (`startPad = 0` quando há 2+ controles conectados) + mesa ao vivo mostrando quem já votou sem revelar o voto.
  - Vibração individual no controle do primo escalado pelo Líder e nos votos simultâneos.
  - Botão "Testar vibração" agora dispara os 3 sinais reais em sequência (`VibPattern::DemoAll`: curto → forte → 2 pulsos).
- Build `10.407.798` bytes (`9,93 MB`), SHA-256 `51690557e565ff727a8463529c602e6f8218333d63d50786a2f7afa19e78c020`, NACP `0.3.6`, magic `NRO0`, `test_core` 2290/0, `test_manifest` 31/0.

## v0.3.7 — causa raiz do Wi-Fi no Atmosphère corrigida + Touch portátil + publicação automática (26/12/2026)
- **Rede estável sem precisar de Modo Avião:** removido `nifmCreateRequest`/`nifmRequestSubmit`/`nifmRequestClose` (acionava `ctest.cdn.nintendo.net` bloqueado pelo anti-ban do Atmosphère e derrubava o Wi-Fi ao sair). Agora usa `socketInitializeDefault()` puro na `main()` + `nifm` só leitura passiva, igual Sphaira e OQB Updater.
- **GitHub sempre tentado direto:** removido o bloqueio que impedia consultar o GitHub quando `1.1.1.1` não respondia; `tcpProbe` agora testa `1.1.1.1` e `8.8.8.8` apenas como diagnóstico.
- **Touch no Modo Portátil (`SDL_FINGERDOWN`):** suporte opcional ao toque em menus, abas, configurações, elenco no Setup, cards na mesa, Pausa e modais de atualização — preservando o segurar `(A)` na revelação de papel para não vazar segredos.
- **Pausa polida** com banner verde `PARTIDA SALVA AUTOMATICAMENTE` + documentação `docs/COLETANEA-BASE.md` para futuros jogos (Xadrez, Damas, Air Hockey, Tênis / 50 em 1).

## v0.4.0 — Áudio nativo, retratos fictícios, temas, cronômetro e animações (26/12/2026)
- **Áudio nativo PCM (`native/src/sound_fx.h`):** 11 efeitos sintetizados via SDL2 Audio (navegação, confirmação, voltar, convocação, embaralhamento, revelação, sucesso, sabotagem, vitória, derrota e tique do cronômetro), zero arquivos externos.
- **10 retratos originais de agentes (`agent_0.png .. agent_9.png`):** avatares sci-fi/noir desenhados via `scripts/generate-agents.py` (42 KB no total), exibidos nos cards dos jogadores em 60 fps.
- **4 temas visuais selecionáveis** em Configurações (`OLED Clássico`, `Ano Novo Dourado`, `Natal Festivo`, `Noite Neon`), salvos em `configuracoes.txt`.
- **Cronômetro opcional de debate** em Configurações (`Desligado`, `2 min`, `3 min`, `5 min`), visível na convocação com alerta visual/sonoro nos últimos 10s e pausa/retomada em `(X)`.
- **Clareza para iniciantes a 3 metros da TV:**
  - Banner gigante **`TIME AZUL — RESISTÊNCIA`** / **`TIME VERMELHO — ESPIÃO`** no topo do card de revelação.
  - **Animação de convocação:** card sobe suavemente (`convokeLift`), selo **`CONVOCADO`** em destaque, som `Sfx::Convoke` e vibração individual no controle do primo convocado (compatível com Joy-Con/Pro e controles Xbox).
  - **Embaralhamento de cartas (`1.8s`):** antes de virar as cartas da missão, elas orbitam e se misturam na tela (`EMBARALHANDO CARTAS EM SEGREDO...`) com som e vibração, seguido de revelação cadenciada (`1.2s` por carta), esperando `(A)` ao final.
- **Build:** `the-resistance-nativo.nro` **10.529.214 bytes**, NACP `0.4.0`, magic `NRO0`, SHA-256 `cc47aaa5fbd829b3c34818f0bf7e837af98bb8e5eb730444f6b83d685d1ef00d`.
- **Testes:** `test_core` (2.290 verificações, 0 falhas), `test_manifest` (31 verificações, 0 falhas).

## v0.5.0 — Arquitetura modular, 60fps otimizado, Votação na Sala (Joinha) e Revelação nos Cards (26/12/2026)
- **Modularização para longo prazo (pronta para RichUp / Coletânea 50 em 1):**
  - `native/src/ui_gfx.h` — kit gráfico reutilizável (temas OLED, fontes, formas otimizadas, FX, sprites, ícones de botões em cruz e `uiShutdown()` limpando todas as texturas na saída).
  - `native/src/vibration.h` — motor HD Rumble isolado para até 8 controles + Handheld (Switch e Xbox).
- **Otimizações de desempenho 60 fps (Tegra X1):**
  - `textWidth()` sem criar textura no cache (zero thrashing).
  - `fillCircle()` simétrico (metade dos `sqrt`) e `strokeCircle()`/`drawWifiIcon()` com `SDL_RenderFillRect`.
- **Votação na Sala (Joinha ao Vivo / Modo Juiz) + Revelação dos Votos na Mesa:**
  - Novo ajuste em Configurações: **`Votação da equipe: Na sala (joinha ao vivo)`** ou **`Secreta (passar controle)`**.
  - Na sala: contagem dramática `3... 2... 1... VOTEM AGORA!` com som/vibração e marcação rápida de quem rejeitou direto nos cards.
  - Ao confirmar a votação, todos os cards da mesa acendem em **Verde (`APROVOU`)** ou **Vermelho (`REJEITOU`)** para manter a energia da discussão na TV.
  - Legenda clara para o modo **Duplas (`C1..C4`)** e indicador sutil nos cards de quem participou da última missão sabotada.
- **12 ícones HD redesenhados (`scripts/generate-icons.py`)** + documentação completa no GitHub (`README.md`, `docs/ARQUITETURA.md`).
- **Build:** `the-resistance-nativo.nro` **10.315.858 bytes**, NACP `0.5.0`, magic `NRO0`, SHA-256 `dce94875e3cd37a41d6f95f17c43e2779445f38f10dff90535f4866a3f008e21`.
- **Testes:** `test_core` (2.290 verificações, 0 falhas), `test_manifest` (31 verificações, 0 falhas).

## v0.5.1 — Visual fiel ao HTML Preview OLED (Menu Centralizado, Setup em 3 Abas, Cards Verticais estilo LoL) (26/12/2026)
- **Fundo OLED atmosférico (`ui_gfx.h`):** textura em cache com gradiente obsidian, iluminação radial ciano (esquerda) e carmesim (direita), feixe diagonal sutil e partículas ambientes flutuando a 60 fps.
- **Menu Inicial centralizado:** emblemas Escudo vs Máscara no topo, título gigante `THE RESISTANCE`, botões largos centralizados com foco dourado e pílula discreta de status Wi-Fi.
- **Setup em 3 abas (`PREPARAR MESA`):** `1. MODO & PAPÉIS`, `2. PRIMOS (N/10)` em grade 3×6 com avatar + badge `HUMANO`/`[CPU]`, `3. SALA & CONFIG` (controles, votação, cronômetro, tema e vibração), mais botão verde **`(+) INICIAR`** acessível de qualquer aba.
- **Cards verticais centralizados (estilo LoL):** fileiras centralizadas com largura máx. `212px × 200px`, bevel superior sutil e barra de status full-width (`CONVOCADO`, `APROVOU`, `REJEITOU`, `VOTOU`).
- **Build:** `the-resistance-nativo.nro` **10.328.146 bytes**, NACP `0.5.1`, magic `NRO0`, SHA-256 `e92e50209713aa0a906392914719a11f7254713e4f9db38b75a65f5361a3933e`.

## v0.6.0 — Visual Console Pro: Arte de Estúdio, Anti-Aliasing GPU, Menu Vertical com Motion e Novo Ícone (26/12/2026)
- **Nome e Ícone oficiais do aplicativo:** título alterado de `The Resistance (Nativo)` para **`The Resistance`** no NACP e novo ícone `native/icon.jpg` em arte de estúdio (escudo ciano × máscara carmesim com raio dourado).
- **Zero pixelação (Anti-Aliasing real via GPU em `ui_gfx.h`):** círculos, anéis e cantos arredondados renderizados por texturas anti-aliased (`g_circleTex`/`g_ringTex` 128×128), eliminando todo serrilhado na TV e acelerando o desenho a 60 fps.
- **Emblemas de estúdio + 4× Supersampling:** novos `resistance_shield`, `spy_mask`, `leader_crown`, `card_success` e `card_sabotage` em arte de estúdio, e demais ícones de papéis renderizados em 1024→256 (`LANCZOS`).
- **Menu Inicial em Cards Verticais com Motion:** cards verticais lado a lado com topo colorido, arte de estúdio flutuante e elevação elástica (`-18px`) ao navegar com Esquerda/Direita.
- **Regras em 4 Cards Visuais Verticais:** `Passo 1: Objetivo`, `Passo 2: Equipe & Voto`, `Passo 3: Missão Secreta` e `Passo 4: Missão 4 & Tiro`.
- **Rodapé Console Pro:** pílulas limpas centralizadas com badges circulares anti-aliased coloridos (sem a cruz pixelada antiga).
- **Menu de Pausa completo:** adicionado botão vermelho **`ENCERRAR PARTIDA`** (apaga o save atual e volta ao menu sem precisar fechar o app), além de `CONTINUAR PARTIDA`, `REGRAS E CONFIGURAÇÕES` e `SALVAR E IR AO MENU`.
- **Build:** `the-resistance-nativo.nro` **11.024.671 bytes**, NACP **`The Resistance`** `0.6.0`, magic `NRO0`, SHA-256 `3c1a3f93911876064f04c3f6b1f23eeeffa16b22a2089f4631a3645e74ae3963`.
