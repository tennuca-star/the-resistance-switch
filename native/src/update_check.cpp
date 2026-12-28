#include "update_check.h"
#include <switch.h>
#include <curl/curl.h>
#include <mbedtls/sha256.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <fcntl.h>
#include <sys/select.h>
#include <cerrno>
#include <map>
#include <mutex>
#include <vector>
#include <ctime>
#include "dns_util.h"
#include "manifest_util.h"
#include "version.h"
#include "content.h"

static const char* kLocalVersion = APP_VERSION_STR; // fonte única: version.h
static const char* kManifestUrl =
    "https://raw.githubusercontent.com/tennuca-star/the-resistance-switch/main/manifest-nativo.json";
static const char* kContentPath = "sdmc:/switch/the-resistance-conteudo.json";
static const char* kContentBakPath = "sdmc:/switch/the-resistance-conteudo.json.bak";
static const char* kContentTmpPath = "sdmc:/switch/the-resistance-conteudo.json.tmp";
static std::mutex g_contentMutex;
static bool g_contentPending = false;
static GameContent g_contentPendingValue;
static const char* kDir = "sdmc:/switch/the-resistance";
static const char* kPartPath = "sdmc:/switch/the-resistance/update.part";
static const char* kBackupPath = "sdmc:/switch/the-resistance/backup-nativo.bak";
// v0.3.1: pendente/backup SEM extensao .nro -- o Sphaira listava 4
// "versoes" do jogo (atual, backup, pendente, antigo). Legados .nro
// sao migrados/limpos no boot (updateCleanupLegacy).
static const char* kLegacyBackupPath = "sdmc:/switch/the-resistance/backup-nativo.nro";
static const char* kLegacyPendingPath = "sdmc:/switch/the-resistance/atualizacao-pendente.nro";
static const char* kStagePath = "sdmc:/switch/the-resistance/instalando.pendente";
static std::string g_installDetail; // detalhe local (log automatico desativado)
static std::mutex g_detailMutex;    // protege detail/resultado/instalado entre threads
// v0.3.1: instalacao ADIADA (sugestao do dono apos erro real na
// instalacao 0.2.0->0.2.1). Download conferido vira pendente + meta;
// quem substitui o argv0 e a abertura seguinte, antes do menu.
static const char* kPendingPath = "sdmc:/switch/the-resistance/atualizacao-pendente.pendente";
static const char* kPendingMetaPath = "sdmc:/switch/the-resistance/atualizacao-pendente.json";
// v0.3.1: caminho ESTAVEL do atalho/forwarder + .new ao lado dele
// (sem extensao .nro listavel). Promocao transacional .new -> original
// enquanto roda + envSetNextLoad p/ hbloader relancar a versao nova.
static const char* kStablePath = "sdmc:/switch/the-resistance-nativo.nro";
static const char* kUpdateOldPath = "sdmc:/switch/the-resistance/update.old";
// v0.3.2 (auditoria a pedido do dono: TODAS as possibilidades a longo
// prazo): jornal da instalacao (queda de energia/fechar no meio),
// marcador boot-ok + rollback se a versao nova crashar no boot,
// limpeza de orfaos e teto de tentativas (nunca acumula lixo).
static const char* kJournalPath = "sdmc:/switch/the-resistance/instalacao-jornal.txt";
static const char* kBootTryPath = "sdmc:/switch/the-resistance/boot-tentativa.txt";
static const char* kBootOkPath = "sdmc:/switch/the-resistance/boot-ok.txt";
static const char* kVersionMarkPath = "sdmc:/switch/the-resistance/versao-instalada.txt";
static std::string g_installedTarget;
static std::string g_installedSlotPath; // v0.9.1: relanca direto no slot A/B sem double-hop
static std::string g_installedVersion;
// v0.3.3 (falha real 0.3.1->0.3.2: pop-up aceito, nao instalou, log
// automatico sem linhas de download/instalacao): trocar o arquivo EM
// EXECUCAO via forwarder falhou repetido (0.2.1, 0.2.3, 0.3.2). Modelo
// novo A/B + chave, como launchers homebrew: principal estavel le a
// chave e chainload o slot ativo; update grava o slot inativo (nunca o
// arquivo rodando), confere, vira a chave e relanca pelo principal.
static const char* kSlotA = "sdmc:/switch/the-resistance/jogo-a.atual";
static const char* kSlotB = "sdmc:/switch/the-resistance/jogo-b.atual";
static const char* kKeyPath = "sdmc:/switch/the-resistance/chave.txt";
static std::mutex g_stepMutex;
static std::string g_step = "Preparando...";
static void setStep(const std::string& s); // fwd (panelPush abaixo)
// SEGURANCA: log automatico p/ servidor (ntfy/LAN) DESATIVADO. Diagnostico
// fica local no SD (diagnostics.h); nada sai do aparelho alem da consulta
// HTTPS ao GitHub. LAN nao autentica quem responde: manifest/download/log
// via rede local foram removidos (ver stubs lan* abaixo).

static std::atomic<bool> g_done{false}, g_consumed{false};
static UpdateResult g_result;
static std::atomic<int> g_dlState{0}; // DownloadState
static std::atomic<long long> g_dlBytes{0}, g_dlTotal{0};
static std::atomic<bool> g_dlCancel{false};
static std::string g_dlDetail;
static UpdateResult g_dlInfo;
static std::string g_argv0;
static Thread g_thread, g_dlThread;
static bool g_dlThreadCreated = false;
static std::mutex g_threadMutex; // join/close dos handles, 1 thread por vez
static std::atomic<bool> g_dlRunning{false};
static void joinCheckThread();
static void joinDownloadThread();
// Snapshots sob mutex: UI (main) le enquanto workers escrevem.
static void setInstallDetail(const std::string& v) {
    std::lock_guard<std::mutex> lk(g_detailMutex); g_installDetail = v;
}
static void appendInstallDetail(const std::string& v) {
    std::lock_guard<std::mutex> lk(g_detailMutex); g_installDetail += v;
}
static __attribute__((unused)) std::string getInstallDetail() {
    std::lock_guard<std::mutex> lk(g_detailMutex); return g_installDetail;
}
static void setDlDetail(const std::string& v) {
    std::lock_guard<std::mutex> lk(g_detailMutex); g_dlDetail = v;
}
static std::string getDlDetail() {
    std::lock_guard<std::mutex> lk(g_detailMutex); return g_dlDetail;
}
static void publishResult(const UpdateResult& r) {
    // v0.14.1: BUG GRAVE desde a v0.11.0 — aqui chamava publishResult(r)
    // de novo (recursao) segurando o mutex: a thread de rede travava para
    // sempre, o resultado nunca chegava a tela e sair do jogo pendurava
    // no join da thread. O certo e guardar o resultado.
    std::lock_guard<std::mutex> lk(g_detailMutex); g_result = r;
}
static void setInstalled(const std::string& target, const std::string& slotPath,
                         const std::string& version) {
    std::lock_guard<std::mutex> lk(g_detailMutex);
    g_installedTarget = target;
    if (!slotPath.empty()) g_installedSlotPath = slotPath;
    g_installedVersion = version;
}

// v0.1.6: log de rede INCREMENTAL. Log real v0.1.5: verificacao comecou
// t=5.67s e dono saiu t=20.8s sem NENHUMA linha de rede, porque o diag
// so entrava no arquivo no fim. Agora cada linha completa e gravada com
// fsync na hora (append no mesmo arquivo do log principal).
static u64 g_bootTickNet = 0;
// v0.1.7: painel de rede VISIVEL NA TELA (dono fotografa, sem mandar
// arquivo). Cada linha de diag entra aqui (mutex) e a UI desenha ao vivo.
static std::mutex g_panelMutex;
static std::vector<std::string> g_panelLines;
static void panelPush(const std::string& line) {
    std::lock_guard<std::mutex> lk(g_panelMutex);
    g_panelLines.push_back(manifestutil::redactIpv4(line)); // painel sem IP
    if (g_panelLines.size() > 60) g_panelLines.erase(g_panelLines.begin());
}
std::vector<std::string> updateNetPanelLines() {
    std::lock_guard<std::mutex> lk(g_panelMutex);
    return g_panelLines;
}
static void setStep(const std::string& s) {
    { std::lock_guard<std::mutex> lk(g_stepMutex); g_step = s; }
    panelPush("passo: " + s);
}
static std::string getStep() {
    std::lock_guard<std::mutex> lk(g_stepMutex); return g_step;
}
static std::atomic<bool> g_netStop{false}, g_checkThreadDone{false};
static std::atomic<bool> g_checkRunning{false}, g_forceCheck{false};
static bool g_threadCreated = false;
static std::mutex g_statusMutex;
static std::string g_status = "Verificando...";
static std::atomic<int> g_netState{0}; // v0.3.4: ver update_check.h
static void setStatus(const std::string& t, int state = -1) {
    { std::lock_guard<std::mutex> lk(g_statusMutex); g_status = t; }
    if (state >= 0) g_netState = state;
}
std::string updateNetStatus() {
    std::lock_guard<std::mutex> lk(g_statusMutex); return g_status;
}
int updateNetState() { return g_netState.load(); }
struct Diag {
    std::string all, pending;
    Diag& operator+=(const std::string& raw) {
        std::string t = manifestutil::redactIpv4(raw); // log nunca guarda IP
        all += t; pending += t;
        size_t nl;
        while ((nl = pending.find('\n')) != std::string::npos) {
            std::string line = pending.substr(0, nl);
            pending.erase(0, nl + 1);
            if (!line.empty()) {
                panelPush(line);
                mkdir(kDir, 0777);
                FILE* f = fopen("sdmc:/switch/the-resistance/diagnostico-nativo.log", "a");
                if (f) {
                    double t = g_bootTickNet ? double(armGetSystemTick() - g_bootTickNet) / armGetSystemTickFreq() : 0;
                    fprintf(f, "[t=%.2fs] atualizacao: %s\n", t, line.c_str());
                    fflush(f); fsync(fileno(f)); fclose(f);
                }
            }
        }
        return *this;
    }
    Diag& operator+=(const char* t) { return *this += std::string(t); }
    std::string str() const { return all; }
};

static size_t writeStringCb(char* ptr, size_t size, size_t nmemb, void* userdata) {
    auto* out = static_cast<std::string*>(userdata);
    size_t room = out->size() < 65536 ? 65536 - out->size() : 0;
    size_t take = size * nmemb < room ? size * nmemb : room;
    out->append(ptr, take);
    return size * nmemb;
}
// versionGreater: fonte unica em manifest_util.h (testada no host).
// v0.3.5: parser/sanitizacao em manifest_util.h (testavel no host).
// Bug corrigido: urlAllowed comparava sufixo de 25 chars; o sufixo
// real tem 26 -> toda URL valida rejeitada na 0.3.3 instalada, que
// por isso NAO consegue se atualizar (copia manual unica da 0.3.5).
using manifestutil::jsonString;
using manifestutil::jsonNumber;
using manifestutil::urlAllowed;
using manifestutil::versionGreater;
static std::string manifestRejectReason(const UpdateResult& r, bool githubUrl) {
    return manifestutil::manifestRejectReason(r.remoteVersion, r.sizeBytes,
                                              r.sha256, r.url, githubUrl);
}
// ---------- rede: variantes de inicializacao (v0.1.5) ----------
// Log real v0.1.4: NENHUMA conectividade IP sai do app. UDP DNS (sistema/
// 8.8.8.8/1.1.1.1) timeout errno=11; TCP p/ IP literal 1.1.1.1 timeout e
// 8.8.8.8 errno=100 (ENETDOWN, rede considerada caida pelo servico bsd);
// getaddrinfo instantaneo gai=11. Wi-Fi conectado 3/3, IP/gateway/DNS ok.
// Dono observou: ao sair do jogo o Sphaira mostra "sem internet" por um
// tempo e depois volta -> nosso app parece derrubar/reiniciar a conexao.
// Comparacao de metadados (parser em sandbox, sem executar): nosso .nro e
// o OQB que funciona tem NACP identico exceto nome/autor/versao e NENHUM
// dos dois tem NPDM (NRO so carrega icone/NACP/romfs) -> permissao de
// servico e herdada do processo hospedeiro, nao e empacotamento.
// Diferencas restantes vs exemplo oficial libnx (network/curl: so
// socketInitializeDefault() na main, sem nifm): (a) init na thread de
// rede depois do SDL/EGL; (b) nifmInitialize + pedido submetido e FECHADO
// antes de usar a rede (fechar o pedido pode liberar/derrubar a conexao);
// (c) tipo de servico bsd/buffers; (d) ordem nifm vs socket.
// Como nao da p/ testar no aparelho daqui, a v0.1.5 testa uma variante
// por abertura, avancando sozinha (arquivo rede-variante.txt na pasta
// unica): se o teste TCP p/ IP literal funcionar, a variante trava nela
// p/ sempre; se falhar, a proxima abertura usa a seguinte. Dono so abre
// o jogo, espera ~15s e fecha, ate o log automatico chegar (ou o pop-up
// aparecer). Variantes:
//  0 oficial: socketInitializeDefault, SEM nifm (exemplo libnx)
//  1 socket + nifmInitialize, sem pedido
//  2 socket + nifm + pedido submetido e MANTIDO ABERTO durante a rede
//  3 nifm+pedido aberto ANTES do socket
//  4 socketInitialize config Auto (bsd:s->bsd:u) buffers grandes, sem nifm
//  5 socketInitializeDefault na MAIN antes do SDL, sem nifm
static const char* kVariantPath = "sdmc:/switch/the-resistance/rede-variante.txt";
static const int kVariantCount = 6;
static int g_variant = 0;
static bool g_variantLocked = false;
static bool g_earlySocket = false;
static bool g_probeOk = false;   // variante 5: socket ja de pe (main)
static bool g_socketUp = false, g_nifmUp = false;
static NifmRequest g_nifmReq;
static bool g_nifmReqOpen = false;
static std::string g_sysDns1, g_sysDns2, g_gateway, g_localIp, g_broadcast;
static std::map<std::string,std::string> g_resolved;
static const char* variantName(int v) {
    switch (v) {
        case 0: return "0-oficial-sem-nifm";
        case 1: return "1-socket+nifm-sem-pedido";
        case 2: return "2-pedido-nifm-aberto";
        case 3: return "3-nifm-antes-do-socket";
        case 4: return "4-config-auto-buffers-grandes";
        case 5: return "5-socket-na-main-antes-sdl";
        default: return "?";
    }
}
static void variantLoad() {
    FILE* f = fopen(kVariantPath, "r");
    if (!f) { g_variant = 0; g_variantLocked = false; return; }
    int v = 0, locked = 0;
    if (fscanf(f, "%d %d", &v, &locked) < 1) v = 0;
    fclose(f);
    g_variant = ((v % kVariantCount) + kVariantCount) % kVariantCount;
    g_variantLocked = locked != 0;
}
static void variantSave(int v, bool locked) {
    mkdir(kDir, 0777);
    FILE* f = fopen(kVariantPath, "w");
    if (!f) return;
    fprintf(f, "%d %d\n", v, locked ? 1 : 0);
    fflush(f); fsync(fileno(f)); fclose(f);
}
// v0.1.7 (revisao vs exemplos oficiais libnx network/*): socket SEMPRE
// na main, ANTES do SDL e de qualquer thread -- e assim em todos os
// exemplos oficiais. Antes so a variante 5 fazia isso; as outras
// inicializavam na thread de rede depois do SDL/EGL. As variantes agora
// so decidem o comportamento do nifm (0/4/5 sem nifm, 1 sem pedido,
// 2/3 pedido mantido aberto); arquivo de variantes NAO e resetado.
void updateNetEarlyInit() {
    g_bootTickNet = armGetSystemTick();
    variantLoad();
    curl_global_init(CURL_GLOBAL_DEFAULT); // 1x, na main (nao e thread-safe)
    Result rc = socketInitializeDefault();
    if (R_SUCCEEDED(rc)) { g_earlySocket = true; g_socketUp = true; }
    char buf[192];
    snprintf(buf, sizeof(buf), "rede: socketInitializeDefault (main, antes do SDL) rc=0x%x variante=%s appletType=%d",
             (unsigned)rc, variantName(g_variant), int(appletGetAppletType()));
    panelPush(buf);
}
// Saida limpa (v0.1.7): antes o app retornava sem socketExit/nifmExit;
// dono via Sphaira "sem internet" apos sair. Para a thread periodica,
// espera ela terminar e fecha os servicos na ordem inversa.
void updateNetShutdown() {
    // v0.14.1: saida NUNCA pendura. Cancela tudo e espera no maximo ~3s
    // pelas threads; se alguma nao terminar (rede morta), sai mesmo
    // assim sem socketExit (o processo esta encerrando) em vez de
    // travar na tela e obrigar a fechar na mao.
    g_netStop = true;
    g_dlCancel = true;
    g_forceCheck = true; // acorda a contagem de nova tentativa
    for (int i = 0; i < 30 && (g_checkRunning.load() || g_dlRunning.load()); i++)
        svcSleepThread(100000000ULL); // ate ~3s
    if (!g_checkRunning.load()) joinCheckThread();
    if (!g_dlRunning.load()) joinDownloadThread();
    if (g_checkRunning.load() || g_dlRunning.load()) return; // sai sem fechar servicos
    if (g_socketUp) { socketExit(); g_socketUp = false; }
    curl_global_cleanup();
}
static __attribute__((unused)) std::string ipStr(u32 v) {
    const unsigned char* b = reinterpret_cast<const unsigned char*>(&v);
    char buf[16];
    snprintf(buf, sizeof(buf), "%u.%u.%u.%u", b[0], b[1], b[2], b[3]);
    return buf;
}
static __attribute__((unused)) void nifmDiag(Diag& diag) {
    bool wifiOn = false;
    if (R_SUCCEEDED(nifmIsWirelessCommunicationEnabled(&wifiOn)))
        diag += std::string("rede: wifi ligado=") + (wifiOn ? "sim" : "NAO") + "\n";
    NifmInternetConnectionType type; u32 strength = 0; NifmInternetConnectionStatus st;
    Result r2 = nifmGetInternetConnectionStatus(&type, &strength, &st);
    if (R_SUCCEEDED(r2))
        diag += std::string("rede: status tipo=") +
                (type == NifmInternetConnectionType_WiFi ? "wifi" : "ethernet") +
                " sinal=" + std::to_string(strength) + "/3 estado=" + std::to_string((int)st) + "\n";
    else
        diag += "rede: status rc=0x" + std::to_string((unsigned)r2) + "\n";
    u32 ip=0,mask=0,gw=0,dns1=0,dns2=0;
    if (R_SUCCEEDED(nifmGetCurrentIpConfigInfo(&ip,&mask,&gw,&dns1,&dns2))) {
        g_sysDns1 = ipStr(dns1); g_sysDns2 = ipStr(dns2);
        g_gateway = ipStr(gw); g_localIp = ipStr(ip); g_broadcast = ipStr(ip | ~mask);
        diag += "rede: ip=" + ipStr(ip) + " gateway=" + ipStr(gw) +
                " dns1=" + g_sysDns1 + " dns2=" + g_sysDns2 + "\n";
    }
}
static bool nifmUp(Diag& diag, bool /*submitRequest*/) {
    // v0.14.1: nifm REMOVIDO de vez. Nem leitura passiva: inicializar o
    // servico de rede do sistema dentro do jogo pode disparar o dialogo
    // de erro do sistema (2160-8007, servidor da Nintendo bloqueado no
    // desbloqueio) e derrubar/reiniciar a conexao. Socket puro, igual
    // Sphaira/OQB. DNS: 8.8.8.8/1.1.1.1 + DoH + resolvedor do sistema.
    diag += "rede: sem nifm (socket puro, sem dialogo do sistema)\n";
    return true;
#if 0
    // v0.3.7: NUNCA chamar nifmCreateRequest/nifmRequestSubmit no Atmosphere!
    // Submeter um NifmRequest aciona a checagem oficial da Nintendo
    // (ctest.cdn.nintendo.net), bloqueada pelo DNS MITM/anti-ban do Switch
    // desbloqueado, e fechar o pedido derruba o Wi-Fi ao sair (exigindo modo
    // aviao). Usamos nifm apenas para LEITURA passiva (sinal/IP/DNS) e
    // socketInitializeDefault() puro na main, igual Sphaira e OQB Updater.
    if (!g_nifmUp) {
        Result rc = nifmInitialize(NifmServiceType_User);
        diag += "rede: nifmInitialize (leitura passiva) rc=0x" + std::to_string((unsigned)rc) + "\n";
        if (R_FAILED(rc)) return true; // nao bloqueia o socket mesmo se nifm falhar
        g_nifmUp = true;
    }
    nifmDiag(diag);
    return true;
#endif
}
static bool socketUp(Diag& diag, int variant) {
    if (g_socketUp) { diag += "rede: socket ja inicializado (main)\n"; return true; }
    Result rc;
    if (variant == 4) {
        SocketInitConfig cfg = *socketGetDefaultInitConfig();
        cfg.tcp_tx_buf_size = 0x40000; cfg.tcp_rx_buf_size = 0x40000;
        cfg.tcp_tx_buf_max_size = 0x100000; cfg.tcp_rx_buf_max_size = 0x100000;
        cfg.sb_efficiency = 6; cfg.num_bsd_sessions = 3;
        cfg.bsd_service_type = BsdServiceType_Auto;
        rc = socketInitialize(&cfg);
        diag += "rede: socketInitialize(config auto) rc=0x" + std::to_string((unsigned)rc) + "\n";
    } else {
        rc = socketInitializeDefault();
        diag += "rede: socketInitializeDefault rc=0x" + std::to_string((unsigned)rc) + "\n";
    }
    if (R_FAILED(rc)) return false;
    g_socketUp = true;
    return true;
}
static bool netInit(Diag& diag) {
    static bool variantLoaded = false;
    if (!variantLoaded) { variantLoad(); variantLoaded = true; }
    diag += "rede: modo estavel v0.3.7 (socket puro na main + nifm leitura passiva)\n";
    bool ok = socketUp(diag, 0);
    if (ok) nifmUp(diag, false);
    return ok;
}
static void netExit() {
    if (g_nifmReqOpen) { nifmRequestClose(&g_nifmReq); g_nifmReqOpen = false; }
    if (g_nifmUp) { nifmExit(); g_nifmUp = false; }
    // v0.1.7: socket fica de pe p/ vida do processo (main); socketExit
    // so no updateNetShutdown, nao entre verificacao e download.
}
// Teste TCP cru p/ IP literal (sem DNS/TLS): testa 1.1.1.1 e fallback 8.8.8.8.
static double nowSecFwd();
static bool tcpProbeIp(const char* ip, Diag& diag) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        diag += "rede: TCP-probe socket falhou errno=" + std::to_string(errno) +
                " socketResult=0x" + std::to_string((unsigned)socketGetLastResult()) + "\n";
        return false;
    }
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    sockaddr_in dst{}; dst.sin_family = AF_INET; dst.sin_port = htons(443);
    inet_pton(AF_INET, ip, &dst.sin_addr);
    double t0 = nowSecFwd();
    int r = connect(fd, (sockaddr*)&dst, sizeof(dst));
    bool ok = false; int err = errno;
    if (r == 0) ok = true;
    else if (err == EINPROGRESS) {
        fd_set wf; FD_ZERO(&wf); FD_SET(fd, &wf);
        timeval tv{2, 0};
        if (select(fd + 1, nullptr, &wf, nullptr, &tv) > 0) {
            int soErr = 0; socklen_t len = sizeof(soErr);
            getsockopt(fd, SOL_SOCKET, SO_ERROR, &soErr, &len);
            err = soErr; ok = soErr == 0;
        } else err = ETIMEDOUT;
    }
    char line[256];
    snprintf(line, sizeof(line), "rede: TCP-probe %s:443 %s errno=%d socketResult=0x%x em %.2fs\n",
             ip, ok ? "OK" : "FALHOU", ok ? 0 : err,
             (unsigned)socketGetLastResult(), nowSecFwd() - t0);
    diag += line;
    close(fd);
    return ok;
}
static bool tcpProbe(Diag& diag) {
    return tcpProbeIp("1.1.1.1", diag) || tcpProbeIp("8.8.8.8", diag);
}
// Resultado da variante: funcionou -> trava; falhou -> proxima abertura
// tenta a seguinte (dono so abre/fecha, sem copiar arquivo nem mandar log).
static void variantReport(bool networkWorks, Diag& diag) {
    if (networkWorks) {
        variantSave(g_variant, true);
        diag += "rede: variante " + std::string(variantName(g_variant)) + " FUNCIONOU, travada\n";
    } else if (!g_variantLocked) {
        int next = (g_variant + 1) % kVariantCount;
        variantSave(next, false);
        diag += "rede: variante falhou; proxima abertura tenta " +
                std::string(variantName(next)) + "\n";
    }
}
// Teste de DNS isolado (separa "DNS quebrado" de "curl/HTTPS quebrado").
static void __attribute__((unused)) dnsProbe(const char* host, Diag& diag) {
    addrinfo hints{}; hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
    addrinfo* res = nullptr;
    u64 t0 = armGetSystemTick();
    int gai = getaddrinfo(host, "443", &hints, &res);
    double dt = double(armGetSystemTick() - t0) / armGetSystemTickFreq();
    char buf[256];
    if (gai == 0 && res) {
        char ip[64] = "?";
        inet_ntop(AF_INET, &((sockaddr_in*)res->ai_addr)->sin_addr, ip, sizeof(ip));
        snprintf(buf, sizeof(buf), "rede: DNS %s -> %s em %.2fs\n", host, ip, dt);
        freeaddrinfo(res);
    } else {
        snprintf(buf, sizeof(buf), "rede: DNS %s FALHOU gai=%d (%s) errno=%d socketResult=0x%x em %.2fs\n",
                 host, gai, gai_strerror(gai), errno, (unsigned)socketGetLastResult(), dt);
    }
    diag += buf;
}
static int netAbortCb(void*, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
    return (g_netStop.load() || g_dlCancel.load()) ? 1 : 0;
}
static void curlCommon(CURL* curl, const char* url, char* errbuf) {
    curl_easy_setopt(curl, CURLOPT_URL, url);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "TheResistance-Nativo/" APP_VERSION_STR);
    curl_easy_setopt(curl, CURLOPT_CAINFO, "romfs:/cacert.pem");
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errbuf);
    // Redirect so para HTTPS (o download do GitHub redireciona p/ CDN assinada).
    curl_easy_setopt(curl, CURLOPT_PROTOCOLS, (long)CURLPROTO_HTTPS);
    curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS, (long)CURLPROTO_HTTPS);
    curl_easy_setopt(curl, CURLOPT_IPRESOLVE, (long)CURL_IPRESOLVE_V4);
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    // v0.14.1: conexao morta nao segura a thread (nem a saida do jogo):
    // aborta se ficar abaixo de 100 B/s por 5s e respeita cancelamento.
    curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 100L);
    curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 5L);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, netAbortCb);
}


// ---------- resolucao em camadas (v0.1.4) ----------
// Log real v0.1.3: Wi-Fi conectado sinal 3/3, IP/gateway/DNS presentes,
// mas getaddrinfo (sfdnsres) deu timeout 7,98s p/ os dois hosts e o curl
// idem. Os ~44s foram timeouts sequenciais somados (2 probes + 3 curl +
// esperas), nao uma espera unica. Estrategias, da mais rapida p/ lenta:
// 1) DNS direto via UDP (DNS do sistema, 8.8.8.8, 1.1.1.1), 2s cada;
// 2) DoH por IP literal (https://1.1.1.1/dns-query, cert p/ o IP, TLS
//    verificado com o cacert do romfs);
// 3) getaddrinfo do sistema (ultimo recurso, timeout dele ~8s).
// IP resolvido entra no curl via CURLOPT_RESOLVE: SNI/Host e verificacao
// TLS continuam pelo nome. Nada de token, nada de TLS desligado.
static double nowSec() { return double(armGetSystemTick()) / armGetSystemTickFreq(); }
static double nowSecFwd() { return nowSec(); }
static std::string dnsUdp(const std::string& server, const std::string& host, Diag& diag) {
    if (server.empty() || server == "0.0.0.0") return "";
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) { diag += "rede: UDP socket falhou errno=" + std::to_string(errno) + "\n"; return ""; }
    timeval tv{2, 0};
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
    sockaddr_in dst{}; dst.sin_family = AF_INET; dst.sin_port = htons(53);
    inet_pton(AF_INET, server.c_str(), &dst.sin_addr);
    uint16_t id = uint16_t(armGetSystemTick() & 0xffff);
    std::vector<unsigned char> q;
    std::string ip;
    double t0 = nowSec();
    if (dnsutil::buildQuery(host, id, q) &&
        sendto(fd, q.data(), q.size(), 0, (sockaddr*)&dst, sizeof(dst)) == (ssize_t)q.size()) {
        unsigned char buf[2048];
        ssize_t n = recvfrom(fd, buf, sizeof(buf), 0, nullptr, nullptr);
        if (n > 0) ip = dnsutil::parseResponseA(buf, n, id);
        char line[256];
        snprintf(line, sizeof(line), "rede: DNS-UDP %s via %s %s em %.2fs (errno=%d)\n",
                 host.c_str(), server.c_str(), ip.empty() ? "FALHOU" : ("-> " + ip).c_str(),
                 nowSec() - t0, errno);
        diag += line;
    }
    close(fd);
    return ip;
}
static void curlCommon(CURL* curl, const char* url, char* errbuf); // fwd
static std::string dnsDoh(const std::string& serverIp, const std::string& host, Diag& diag) {
    std::string url = "https://" + serverIp + "/dns-query?name=" + host + "&type=A";
    CURL* curl = curl_easy_init();
    if (!curl) return "";
    std::string body; char errbuf[CURL_ERROR_SIZE] = {0};
    curlCommon(curl, url.c_str(), errbuf);
    curl_slist* headers = curl_slist_append(nullptr, "accept: application/dns-json");
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeStringCb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 4L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 6L);
    double t0 = nowSec();
    CURLcode res = curl_easy_perform(curl);
    long http = 0; curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    std::string ip = (res == CURLE_OK && http == 200) ? dnsutil::parseDohJson(body) : "";
    char line[320];
    snprintf(line, sizeof(line), "rede: DoH %s via %s %s curl=%d http=%ld em %.2fs %s\n",
             host.c_str(), serverIp.c_str(), ip.empty() ? "FALHOU" : ("-> " + ip).c_str(),
             (int)res, http, nowSec() - t0, errbuf);
    diag += line;
    return ip;
}
static std::string resolveHost(const std::string& host, Diag& diag) {
    auto it = g_resolved.find(host);
    if (it != g_resolved.end()) return it->second;
    std::string ip;
    if (g_probeOk) {
        const std::string servers[4] = {g_sysDns1, g_sysDns2, "8.8.8.8", "1.1.1.1"};
        for (auto& srv : servers) { ip = dnsUdp(srv, host, diag); if (!ip.empty()) break; }
        if (ip.empty()) ip = dnsDoh("1.1.1.1", host, diag);
        if (ip.empty()) ip = dnsDoh("8.8.8.8", host, diag);
    } else {
        // IP morto no probe: nao queimar ~13s em timeouts repetidos.
        ip = dnsUdp("1.1.1.1", host, diag);
    }
    if (ip.empty()) { // ultimo recurso: resolvedor do sistema
        addrinfo hints{}; hints.ai_family = AF_INET; hints.ai_socktype = SOCK_STREAM;
        addrinfo* res = nullptr; double t0 = nowSec();
        int gai = getaddrinfo(host.c_str(), "443", &hints, &res);
        if (gai == 0 && res) {
            char buf[64] = "?";
            inet_ntop(AF_INET, &((sockaddr_in*)res->ai_addr)->sin_addr, buf, sizeof(buf));
            ip = buf; freeaddrinfo(res);
        }
        char line[256];
        snprintf(line, sizeof(line), "rede: DNS-sistema %s %s gai=%d em %.2fs\n",
                 host.c_str(), ip.empty() ? "FALHOU" : ("-> " + ip).c_str(), gai, nowSec() - t0);
        diag += line;
    }
    if (!ip.empty()) g_resolved[host] = ip;
    return ip;
}
// Lista CURLOPT_RESOLVE p/ os hosts dados (inclui redirect do GitHub).
static curl_slist* buildResolve(const std::vector<std::string>& hosts, Diag& diag) {
    curl_slist* list = nullptr;
    for (auto& h : hosts) {
        std::string ip = resolveHost(h, diag);
        if (!ip.empty()) list = curl_slist_append(list, (h + ":443:" + ip).c_str());
    }
    return list;
}


// ---------- log automatico: DESATIVADO (seguranca) ----------
// Antes: POST p/ topico ntfy e/ou servidor LAN sem autenticacao do
// destino, com trecho do log local. Agora nada e enviado: o detalhe
// fica no arquivo local de diagnostico. Stub mantem os chamadores.
static __attribute__((unused)) bool sendLogAuto(const std::string&, Diag& diag) {
    diag += "rede: log automatico desativado (diagnostico so local)\n";
    return false;
}

// ---------- servidor no PC pela rede local (v0.1.6, ideia do dono) ----------
// Zero configuracao: o jogo grita na rede local (broadcast UDP 48737) e
// o servidor no PC (mesma Wi-Fi) responde com a porta HTTP dele. Sem IP
// digitado. Servidor recebe o log (e encaminha p/ internet) e serve a
// atualizacao baixada do GitHub. Fora de casa/PC desligado: silencio e o
// caminho GitHub direto continua valendo.
// LAN DESATIVADA p/ atualizacao/log: broadcast UDP + HTTP sem nenhuma
// autenticacao permitia a qualquer aparelho da rede servir um .nro
// (o SHA vinha do proprio manifest LAN, ou seja, nao provava nada) e
// receber o log. Unico caminho: manifest+download HTTPS do GitHub,
// com SHA-256 conferido. Stubs retornam "indisponivel".
static bool lanUrlAllowed(const std::string&) { return false; }
// TCP cru generico: 1=conectou, 0=recusado (host alcancavel!), -1=falhou.
static int tcpProbeTo(const std::string& ip, int port, int timeoutSec,
                      const char* label, Diag& diag) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        diag += std::string("rede: sonda ") + label + " socket falhou errno=" +
                std::to_string(errno) + "\n";
        return -1;
    }
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
    sockaddr_in dst{}; dst.sin_family = AF_INET; dst.sin_port = htons(port);
    inet_pton(AF_INET, ip.c_str(), &dst.sin_addr);
    double t0 = nowSec();
    int r = connect(fd, (sockaddr*)&dst, sizeof(dst));
    int err = errno, out = -1;
    if (r == 0) out = 1;
    else if (err == EINPROGRESS) {
        fd_set wf; FD_ZERO(&wf); FD_SET(fd, &wf);
        timeval tv{timeoutSec, 0};
        if (select(fd + 1, nullptr, &wf, nullptr, &tv) > 0) {
            int soErr = 0; socklen_t len = sizeof(soErr);
            getsockopt(fd, SOL_SOCKET, SO_ERROR, &soErr, &len);
            err = soErr;
            out = soErr == 0 ? 1 : (soErr == ECONNREFUSED ? 0 : -1);
        } else err = ETIMEDOUT;
    } else if (err == ECONNREFUSED) out = 0;
    char line[320];
    snprintf(line, sizeof(line), "rede: sonda %s %s:%d %s errno=%d socketResult=0x%x em %.2fs\n",
             label, ip.c_str(), port,
             out == 1 ? "CONECTOU" : out == 0 ? "RECUSADO(host alcancavel)" : "FALHOU",
             out == 1 ? 0 : err, (unsigned)socketGetLastResult(), nowSec() - t0);
    diag += line;
    close(fd);
    return out;
}
static void gatewayProbe(Diag& diag) {
    // v0.14.1: sem nifm, gateway desconhecido e normal; sonda pulada.
    if (g_gateway.empty() || g_gateway == "0.0.0.0") {
        diag += "rede: sonda gateway pulada (gateway desconhecido)\n";
        return;
    }
    int r = tcpProbeTo(g_gateway, 80, 2, "gateway", diag);
    if (r < 0) tcpProbeTo(g_gateway, 53, 2, "gateway-dns", diag);
}
static __attribute__((unused)) std::string lanDiscover(Diag& diag, bool verbose = true) {
    (void)verbose;
    diag += "rede: descoberta LAN desativada (so GitHub HTTPS)\n";
    return "";
}
static __attribute__((unused)) bool lanFetchManifest(const std::string&, UpdateResult&, Diag& diag) {
    diag += "rede: manifest via LAN desativado (so GitHub HTTPS)\n";
    return false;
}
static __attribute__((unused)) bool lanSendLog(const std::string&, const std::string&, Diag& diag) {
    diag += "rede: log via LAN desativado (diagnostico so local)\n";
    return false;
}


// ---------- conteúdo editável sem recompilar (v0.14.0) ----------
static bool readSmallFile(const char* path, std::string& out) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    char buf[8192]; size_t n;
    out.clear();
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        out.append(buf, n);
        if (out.size() > 65536) { fclose(f); return false; }
    }
    fclose(f);
    return !out.empty();
}
bool contentLoadStored(GameContent& out) {
    std::string body;
    if (readSmallFile(kContentPath, body) &&
        contentutil::parseContent(body, kLocalVersion, out).empty()) return true;
    // Rollback: arquivo principal ruim/ausente -> tenta a cópia anterior.
    if (readSmallFile(kContentBakPath, body) &&
        contentutil::parseContent(body, kLocalVersion, out).empty()) return true;
    return false;
}
int contentStoredVersion() {
    GameContent c;
    return contentLoadStored(c) ? c.versao : 0;
}
bool contentTakePending(GameContent& out) {
    std::lock_guard<std::mutex> lk(g_contentMutex);
    if (!g_contentPending) return false;
    out = g_contentPendingValue;
    g_contentPending = false;
    return true;
}
// Baixa conteudo.json (GitHub HTTPS, mesmo caminho do manifest), valida
// inteiro e só grava se a versão for maior que a guardada. Gravação
// atômica: .tmp -> anterior vira .bak -> .tmp vira principal.
static void fetchContentGitHub(Diag& diag) {
    const char* urls[2] = {
        "https://api.github.com/repos/tennuca-star/the-resistance-switch/contents/conteudo/conteudo.json",
        "https://raw.githubusercontent.com/tennuca-star/the-resistance-switch/main/conteudo/conteudo.json",
    };
    for (int attempt = 1; attempt <= 2; attempt++) {
        CURL* curl = curl_easy_init();
        if (!curl) return;
        std::string body; char errbuf[CURL_ERROR_SIZE] = {0};
        std::string url = std::string(urls[attempt - 1]) + "?t=" +
                          std::to_string((unsigned long long)armGetSystemTick());
        curlCommon(curl, url.c_str(), errbuf);
        curl_slist* headers = curl_slist_append(nullptr, "Cache-Control: no-cache");
        if (headers && attempt == 1)
            headers = curl_slist_append(headers, "Accept: application/vnd.github.raw");
        if (headers) curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeStringCb);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 4L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 8L);
        CURLcode res = curl_easy_perform(curl);
        long http = 0; curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http);
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        if (res != CURLE_OK || http != 200) continue;
        GameContent parsed;
        std::string reject = contentutil::parseContent(body, kLocalVersion, parsed);
        if (!reject.empty()) {
            diag += "conteudo: rejeitado campo=" + reject + " (mantem anterior)\n";
            return;
        }
        if (parsed.versao <= contentStoredVersion()) {
            diag += "conteudo: ja esta na versao " + std::to_string(parsed.versao) + "\n";
            return;
        }
        FILE* f = fopen(kContentTmpPath, "wb");
        if (!f) { diag += "conteudo: nao gravou tmp\n"; return; }
        bool ok = fwrite(body.data(), 1, body.size(), f) == body.size();
        fflush(f); fsync(fileno(f)); fclose(f);
        if (!ok) { remove(kContentTmpPath); return; }
        remove(kContentBakPath);
        rename(kContentPath, kContentBakPath); // pode nao existir: tudo bem
        if (rename(kContentTmpPath, kContentPath) != 0) {
            rename(kContentBakPath, kContentPath); // rollback
            diag += "conteudo: rename falhou, rollback\n";
            return;
        }
        {
            std::lock_guard<std::mutex> lk(g_contentMutex);
            g_contentPendingValue = parsed;
            g_contentPending = true;
        }
        diag += "conteudo: atualizado p/ versao " + std::to_string(parsed.versao) + "\n";
        return;
    }
    diag += "conteudo: sem resposta (mantem anterior)\n";
}

// ---------- verificacao ----------
static bool fetchManifestGitHub(UpdateResult& r, Diag& diag) {
    // v0.3.6: tentativa 1 usa GitHub API raw (sem cache de 5 min do CDN raw),
    // tentativa 2 usa raw.githubusercontent.com direto, tentativa 3 usa
    // github.com/raw com resolucao UDP/DoH se o DNS do sistema falhar.
    const char* urls[3] = {
        "https://api.github.com/repos/tennuca-star/the-resistance-switch/contents/manifest-nativo.json",
        kManifestUrl,
        "https://github.com/tennuca-star/the-resistance-switch/raw/main/manifest-nativo.json",
    };
    for (int attempt = 1; attempt <= 3; attempt++) {
        curl_slist* resolve = nullptr;
        if (attempt == 3) resolve = buildResolve({"raw.githubusercontent.com", "github.com", "api.github.com"}, diag);
        CURL* curl = curl_easy_init();
        if (!curl) { if (resolve) curl_slist_free_all(resolve); return false; }
        std::string body; char errbuf[CURL_ERROR_SIZE] = {0};
        std::string url = std::string(urls[attempt - 1]) + "?t=" +
                          std::to_string((unsigned long long)armGetSystemTick());
        curlCommon(curl, url.c_str(), errbuf);
        if (resolve) curl_easy_setopt(curl, CURLOPT_RESOLVE, resolve);
        curl_slist* headers = curl_slist_append(nullptr, "Cache-Control: no-cache");
        if (headers) headers = curl_slist_append(headers, "Pragma: no-cache");
        if (headers && attempt == 1)
            headers = curl_slist_append(headers, "Accept: application/vnd.github.raw");
        if (headers) curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeStringCb);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &body);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 4L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 8L);
        double t0 = nowSec();
        CURLcode res = curl_easy_perform(curl);
        long http = 0; curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http);
        curl_easy_cleanup(curl);
        curl_slist_free_all(headers);
        if (resolve) curl_slist_free_all(resolve);
        char line[384];
        snprintf(line, sizeof(line), "rede: manifest GitHub tentativa %d curl=%d (%s) http=%ld em %.2fs %s\n",
                 attempt, (int)res, curl_easy_strerror(res), http, nowSec() - t0, errbuf);
        diag += line;
        if (res != CURLE_OK || http != 200) continue;
        r.remoteVersion = jsonString(body, "version");
        r.url = jsonString(body, "url");
        r.sizeBytes = jsonNumber(body, "sizeBytes");
        r.sha256 = jsonString(body, "sha256");
        r.changelog = jsonString(body, "changelog");
        std::string reject = manifestRejectReason(r, true);
        if (!reject.empty()) {
            diag += "rede: manifest GitHub incompleto/invalido campo=" + reject + "\n";
            r.remoteVersion.clear();
            continue;
        }
        r.hasUpdate = versionGreater(r.remoteVersion, kLocalVersion);
        r.detail = "manifest GitHub ok (tentativa " + std::to_string(attempt) + "), remota=" + r.remoteVersion;
        return true;
    }
    return false;
}
// v0.2.0 (pedido do dono: "garantir que a internet vai estar
// funcionando"): rede intermitente no aparelho -- pelo Sphaira as
// vezes funciona perfeito (log 14:28), as vezes nasce morta
// (errno=116 em tudo, nem o gateway responde), sem criterio visivel.
// Em vez de desistir na primeira falha, o jogo INSISTE sozinho:
// repete a verificacao a cada ~20s por ate ~10 min enquanto estiver
// aberto, sem travar o menu. Cada tentativa re-pede a conexao ao
// sistema (pedido nifm novo, mantido aberto); se 2 tentativas
// seguidas falharem no probe, reinicializa o socket entre tentativas
// (socketExit + socketInitializeDefault) -- so nesta thread, e o
// download espera esta thread terminar antes de usar a rede.
// Status sempre visivel no menu com numero da tentativa e contagem
// regressiva; pop-up Sim/Nao assim que o manifest indicar versao
// nova, em qualquer tentativa. Log automatico na primeira tentativa
// que conectar, com o historico resumido das tentativas.
static bool waitRetryCountdown(int attempt, double deadline, bool semRede = true) {
    // Espera ~20s mostrando a contagem; false se pediram p/ parar.
    for (int remain = 20; remain > 0; remain--) {
        if (g_forceCheck.exchange(false)) { // botao VERIFICAR: agora, sem esperar
            setStatus("Verificando...", 0);
            return true;
        }
        if (g_netStop.load() || nowSec() >= deadline) return false;
        // v0.3.4: texto curto e honesto; cor do icone diz o estado.
        if (!semRede) setStatus("Conectado", 1);
        else if (g_probeOk) setStatus("GitHub sem responder · " + std::to_string(remain) + "s", 2);
        else setStatus("Sem rede · tentando em " + std::to_string(remain) + "s", 3);
        for (int i = 0; i < 10 && !g_netStop.load() && !g_forceCheck.load(); i++) svcSleepThread(100000000ULL);
    }
    return !g_netStop.load() && nowSec() < deadline;
}
static void socketReinit(Diag& diag) {
    // v0.14.1: NAO reinicializa mais o socket entre tentativas.
    // socketExit+socketInitialize derrubava a conexao do aparelho
    // (Sphaira mostrava "sem internet" depois) e podia disparar o
    // dialogo de erro do sistema. Socket nasce na main e vive ate sair;
    // entre tentativas so limpa o cache de DNS resolvido.
    g_resolved.clear();
    diag += "rede: nova tentativa sem reiniciar socket (conexao preservada)\n";
}
static void checkWorker() {
    g_checkRunning = true; g_checkThreadDone = false;
    UpdateResult r; r.checked = true;
    Diag diag;
    const double deadline = nowSec() + 600.0; // ~10 min insistindo
    std::string history; // resumo por tentativa p/ o detalhe local
    bool manifestOk = false, published = false;
    bool variantReported = false;
    int attempt = 0, probeFailsInRow = 0;
    while (!g_netStop.load() && nowSec() < deadline && !manifestOk) {
        attempt++;
        diag += "rede: === tentativa " + std::to_string(attempt) + " ===\n";
        setStatus("Verificando...", 0);
        if (attempt > 1 && probeFailsInRow >= 2) {
            socketReinit(diag);
            probeFailsInRow = 0;
        }
        if (!netInit(diag)) {
            diag += "rede: tentativa " + std::to_string(attempt) + " socket/nifm falhou\n";
            history += "tentativa " + std::to_string(attempt) + ": init falhou\n";
            probeFailsInRow++;
            if (!waitRetryCountdown(attempt, deadline)) break;
            continue;
        }
        g_probeOk = tcpProbe(diag);
        probeFailsInRow = g_probeOk ? 0 : probeFailsInRow + 1;
        std::string via;
        // v0.3.7: sempre tenta GitHub direto mesmo se 1.1.1.1/8.8.8.8 falharem no roteador
        if (!manifestOk && !g_netStop.load()) {
            manifestOk = fetchManifestGitHub(r, diag); // GitHub API + raw primeiro
            if (manifestOk) { via = "GitHub direto"; g_probeOk = true; probeFailsInRow = 0; }
        }
        if (!manifestOk && !g_netStop.load()) {
            setStatus(g_probeOk ? "GitHub sem responder" : "Sem rede", g_probeOk ? 2 : 3);
            gatewayProbe(diag); // sonda de diagnostico; LAN nao serve update
        }
        bool networkWorks = g_probeOk || manifestOk;
        if (networkWorks && !variantReported) { variantReport(true, diag); variantReported = true; }
        else if (!networkWorks && attempt == 1 && !variantReported) {
            variantReport(false, diag); variantReported = true;
        }
        history += "tentativa " + std::to_string(attempt) + ": probe=" +
                   (g_probeOk ? "OK" : "FALHOU") + " manifest=" +
                   (manifestOk ? ("OK via " + via) : "sem resposta") + "\n";
        if (manifestOk && !published) {
            if (r.hasUpdate)
                setStatus("Nova versão v" + r.remoteVersion, 1);
            else
                setStatus("Conectado · atualizado", 1);
            r.manifestOk = true;
            r.detail = diag.str() + r.detail;
            publishResult(r); g_consumed = false; g_done = true; // pop-up JA
            published = true;
        }
        if (manifestOk) { fetchContentGitHub(diag); break; }
        if (g_netStop.load() || nowSec() >= deadline) break;
        if (!waitRetryCountdown(attempt, deadline, !manifestOk)) break;
    }
    if (!published && !g_netStop.load()) {
        // ~10 min sem rede: avisa no menu e encerra (sem pop-up).
setStatus("Sem rede", 3);
        diag += "rede: desisti apos " + std::to_string(attempt) + " tentativas (~10 min)\n";
        r.detail = diag.str() + "historico de tentativas:\n" + history;
        publishResult(r); g_consumed = false; g_done = true;
    }
    netExit();
    g_checkRunning = false;
    g_checkThreadDone = true;
}
static void checkEntry(void*) { checkWorker(); }
// Join da thread de verificacao (1 por vez, sob mutex). Quem baixa chama
// isto ANTES de usar a rede: sem duas threads no socket/curl ao mesmo tempo.
static void joinCheckThread() {
    std::lock_guard<std::mutex> lk(g_threadMutex);
    if (g_threadCreated) {
        threadWaitForExit(&g_thread);
        threadClose(&g_thread);
        g_threadCreated = false;
    }
}
static void joinDownloadThread() {
    std::lock_guard<std::mutex> lk(g_threadMutex);
    if (g_dlThreadCreated) {
        threadWaitForExit(&g_dlThread);
        threadClose(&g_dlThread);
        g_dlThreadCreated = false;
    }
}
void updateCheckStart() {
    if (g_checkRunning.load() || g_dlRunning.load()) return;
    joinCheckThread(); // reaproveitar Thread exige fechar a anterior
    // Nova verificacao comeca limpa: download/shutdown anteriores ligaram
    // g_netStop e sem resetar a thread nova nascia morta.
    g_netStop = false; g_forceCheck = false;
    g_done = false; g_consumed = false; g_checkThreadDone = false;
    Result rc = threadCreate(&g_thread, checkEntry, nullptr, nullptr, 0x40000, 0x30, -2);
    if (R_FAILED(rc) || R_FAILED(threadStart(&g_thread))) {
        UpdateResult r; r.checked = true; r.detail = "thread de rede nao iniciou (silencio)";
        publishResult(r); g_done = true; g_checkThreadDone = true;
        setStatus("Sem rede", 3);
    } else g_threadCreated = true;
}
// v0.3.1 (pedido do dono): botao VERIFICAR ATUALIZACAO no menu.
// Se a verificacao automatica ainda esta no retry, interrompe a
// contagem e tenta AGORA; se ja terminou (atualizado/sem rede apos
// ~10 min), comeca uma verificacao nova do zero. Pop-up Sim/Nao
// aparece de novo se houver versao nova (main reseta a resposta).
void updateCheckForce() {
    if (g_checkRunning.load()) {
        g_forceCheck = true;
        setStatus("Verificando...", 0);
    } else {
        setStatus("Verificando...", 0);
        updateCheckStart();
    }
}
bool updateCheckPoll(UpdateResult& out) {
    if (!g_done.load() || g_consumed.exchange(true)) return false;
    std::lock_guard<std::mutex> lk(g_detailMutex);
    out = g_result; return true;
}

// ---------- download + instalacao segura ----------
static size_t writeFileCb(char* ptr, size_t size, size_t nmemb, void* userdata) {
    if (g_dlCancel.load()) return 0;
    // v0.3.2: teto no tamanho do manifest (stream maior = aborta, nao
    // enche o cartao) e erro de escrita (cartao cheio) aborta na hora.
    if (g_dlBytes.load() + (long long)(size * nmemb) > g_dlInfo.sizeBytes) return 0;
    size_t n = fwrite(ptr, size, nmemb, static_cast<FILE*>(userdata));
    g_dlBytes += (long long)(n * size);
    return n;
}
// v0.3.2: espaco livre via statvfs (devoptab do libnx suporta).
// Precisa caber: .part + pendente/.new + backup ~ 3x o arquivo.
static long long freeBytesSd() {
    struct statvfs v;
    if (statvfs("sdmc:/", &v) != 0) return -1;
    return (long long)v.f_bavail * (long long)v.f_frsize;
}
static int progressCb(void*, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
    return g_dlCancel.load() ? 1 : 0;
}
static bool sha256File(const char* path, std::string& hexOut, long long& sizeOut, bool& magicOk) {
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    mbedtls_sha256_context ctx; mbedtls_sha256_init(&ctx);
    mbedtls_sha256_starts(&ctx, 0);
    unsigned char buf[32768]; size_t n; sizeOut = 0; magicOk = false;
    bool first = true;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        if (first) { magicOk = n >= 0x14 && memcmp(buf + 0x10, "NRO0", 4) == 0; first = false; }
        mbedtls_sha256_update(&ctx, buf, n);
        sizeOut += (long long)n;
    }
    fclose(f);
    unsigned char digest[32]; mbedtls_sha256_finish(&ctx, digest); mbedtls_sha256_free(&ctx);
    char hex[65];
    for (int i = 0; i < 32; i++) snprintf(hex + i * 2, 3, "%02x", digest[i]);
    hexOut = hex;
    return true;
}
static bool copyFile(const std::string& src, const std::string& dst, int* errnoOut = nullptr) {
    if (errnoOut) *errnoOut = 0;
    FILE* in = fopen(src.c_str(), "rb");
    if (!in) { if (errnoOut) *errnoOut = errno; return false; }
    FILE* out = fopen(dst.c_str(), "wb");
    if (!out) { if (errnoOut) *errnoOut = errno; fclose(in); return false; }
    unsigned char buf[32768]; size_t n; bool ok = true;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
        if (fwrite(buf, 1, n, out) != n) { ok = false; if (errnoOut) *errnoOut = errno; break; }
    if (ok && ferror(in)) { ok = false; if (errnoOut) *errnoOut = errno; }
    if (fflush(out) != 0) { ok = false; if (errnoOut && !*errnoOut) *errnoOut = errno; }
    if (fsync(fileno(out)) != 0 && errnoOut && !*errnoOut) *errnoOut = errno;
    fclose(in);
    if (fclose(out) != 0) { ok = false; if (errnoOut && !*errnoOut) *errnoOut = errno; }
    return ok;
}
static bool validArgv0(const std::string& argv0) {
    return manifestutil::validRuntimeArgv0(argv0);
}
static void dlFail(const std::string& detail, bool cancelled = false); // fwd: reporta log (v0.3.3)

static bool fileExists(const char* path) {
    FILE* f = fopen(path, "rb"); if (f) fclose(f); return f != nullptr;
}
static void logRemove(Diag& dg, const char* path, const char* label) {
    if (!fileExists(path)) { dg += std::string("instala: ") + label + " ausente (ok)\n"; return; }
    int e = remove(path) != 0 ? errno : 0;
    dg += std::string("instala: remove ") + label + " " + path + " errno=" + std::to_string(e) + "\n";
}
static bool verifyFile(const char* path, long long wantSize, const std::string& wantSha,
                       Diag& dg, const char* label) {
    std::string sha; long long size = 0; bool magic = false;
    if (!sha256File(path, sha, size, magic)) {
        dg += std::string("instala: conferir ") + label + " FALHOU leitura errno=" + std::to_string(errno) + "\n";
        return false;
    }
    std::string wantLower = wantSha;
    for (auto& c : wantLower) c = tolower((unsigned char)c);
    bool ok = size == wantSize && magic && sha == wantLower;
    dg += std::string("instala: conferir ") + label + (ok ? " ok" : " FALHOU") +
          " tamanho=" + std::to_string(size) + "/" + std::to_string(wantSize) +
          " magic=" + (magic ? "NRO0" : "ausente") + " sha=" + (sha == wantLower ? "ok" : "difere") + "\n";
    return ok;
}
static bool writeSmallFile(const char* path, const std::string& text) {
    mkdir(kDir, 0777);
    FILE* f = fopen(path, "wb"); if (!f) return false;
    bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    if (fflush(f) != 0) ok = false;
    if (ok && fsync(fileno(f)) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    return ok;
}
static std::string readSmallFile(const char* path) {
    FILE* f = fopen(path, "rb"); if (!f) return "";
    std::string out; char buf[512]; size_t n;
    while (out.size() < 65536 &&
           (n = fread(buf, 1,
                      sizeof(buf) < 65536 - out.size() ? sizeof(buf)
                                                       : 65536 - out.size(),
                      f)) > 0)
        out.append(buf, n);
    fclose(f); return out;
}
static bool magicOkFile(const char* path) {
    FILE* f = fopen(path, "rb"); if (!f) return false;
    unsigned char h[0x14]; size_t n = fread(h, 1, sizeof(h), f); fclose(f);
    return n >= 0x14 && memcmp(h + 0x10, "NRO0", 4) == 0;
}
// Promocao transacional (v0.3.1): pendente conferido -> .new ao lado do
// original -> original vira backup .bak (rename) -> .new vira original
// (rename; fallback copia) -> confere o original instalado. Qualquer
// falha restaura o backup. Cada passo logado antes/depois com errno.
static __attribute__((unused)) bool promotePending(const std::string& version, long long wantSize,
                           const std::string& wantSha, const std::string& argv0, Diag& dg) {
    std::string target = validArgv0(argv0) ? argv0 : std::string(kStablePath);
    if (target == argv0 || target == kSlotA || target == kSlotB ||
        !versionGreater(version, kLocalVersion)) {
        dg += "instala: promocao recusada (alvo e o arquivo em execucao/slot "
              "ou versao nao e maior); use slot inativo A/B\n";
        setInstallDetail(dg.str());
        return false;
    }
    std::string newPath = target + ".new";
    std::string source = fileExists(kPendingPath) ? kPendingPath
                       : (fileExists(newPath.c_str()) ? newPath : kPendingPath);
    dg += "instala: promocao v" + version + " alvo=" + target + " estavel=" + kStablePath +
          " fonte=" + source + " argv0=" + argv0 + "\n";
    // v0.3.2: jornal ANTES de mexer no original. Se cair energia/fechar
    // no meio, o boot seguinte sabe o que estava acontecendo e conclui
    // ou restaura (updateCleanupLegacy). Janela sem original = so entre
    // os dois renames seguidos, minimizada de proposito.
    writeSmallFile(kJournalPath, "{\"version\": \"" + version + "\", \"sizeBytes\": " +
                   std::to_string(wantSize) + ", \"sha256\": \"" + wantSha +
                   "\", \"target\": \"" + target + "\"}\n");
    auto finish = [&](bool ok) {
        if (ok) remove(kJournalPath);
        setInstallDetail(dg.str()); return ok;
    };
    if (!verifyFile(source.c_str(), wantSize, wantSha, dg, "pendente"))
        return finish(false);
    int e = 0;
    if (source != newPath) {
        logRemove(dg, newPath.c_str(), ".new antigo");
        dg += "instala: copiando pendente -> " + newPath + "\n";
        if (!copyFile(source, newPath, &e)) {
            dg += "instala: copia p/ .new FALHOU errno=" + std::to_string(e) + "\n";
            return finish(false);
        }
        dg += "instala: copia p/ .new ok\n";
        if (!verifyFile(newPath.c_str(), wantSize, wantSha, dg, ".new")) {
            logRemove(dg, newPath.c_str(), ".new invalido");
            return finish(false);
        }
    }
    logRemove(dg, kBackupPath, "backup antigo");
    logRemove(dg, kLegacyBackupPath, "backup legado");
    dg += "instala: rename original -> backup .bak\n";
    bool movedOld = rename(target.c_str(), kBackupPath) == 0;
    e = movedOld ? 0 : errno;
    dg += "instala: rename original->backup " + std::string(movedOld ? "ok" : "FALHOU") +
          " errno=" + std::to_string(e) + "\n";
    bool installed = false;
    if (movedOld) {
        dg += "instala: rename .new -> original\n";
        if (rename(newPath.c_str(), target.c_str()) == 0) {
            dg += "instala: rename .new->original ok errno=0\n";
            installed = true;
        } else {
            e = errno;
            dg += "instala: rename .new->original FALHOU errno=" + std::to_string(e) +
                  "; fallback copia .new -> original\n";
            installed = copyFile(newPath, target, &e);
            dg += "instala: copia .new->original " + std::string(installed ? "ok" : "FALHOU") +
                  " errno=" + std::to_string(installed ? 0 : e) + "\n";
        }
    } else {
        // Original em execucao nao renomeou: backup por copia + sobrescrita.
        dg += "instala: fallback backup por copia do original\n";
        bool bak = copyFile(target, kBackupPath, &e);
        dg += "instala: backup por copia " + std::string(bak ? "ok" : "FALHOU") +
              " errno=" + std::to_string(bak ? 0 : e) + "\n";
        dg += "instala: fallback sobrescrevendo original com .new\n";
        installed = copyFile(newPath, target, &e);
        dg += "instala: sobrescrita do original " + std::string(installed ? "ok" : "FALHOU") +
              " errno=" + std::to_string(installed ? 0 : e) + "\n";
    }
    if (installed) installed = verifyFile(target.c_str(), wantSize, wantSha, dg, "original instalado");
    if (!installed) {
        dg += "instala: FALHOU; restaurando backup .bak -> original\n";
        int e2 = 0;
        bool restored = rename(kBackupPath, target.c_str()) == 0;
        if (!restored) { e2 = errno; restored = copyFile(kBackupPath, target, &e2); }
        dg += "instala: restauracao " + std::string(restored ? "ok" : "FALHOU") +
              " errno=" + std::to_string(restored ? 0 : e2) + "; pendente guardado p/ proxima abertura\n";
        return finish(false);
    }
    if (target != kStablePath && std::string(kStablePath) != argv0) {
        dg += "instala: sincronizando caminho estavel do atalho\n";
        bool sync = copyFile(target, kStablePath, &e) &&
                    verifyFile(kStablePath, wantSize, wantSha, dg, "estavel");
        dg += "instala: sincronizacao estavel " + std::string(sync ? "ok" : "FALHOU (original ja instalado)") +
              " errno=" + std::to_string(sync ? 0 : e) + "\n";
    }
    logRemove(dg, newPath.c_str(), ".new");
    logRemove(dg, kPendingPath, "pendente");
    logRemove(dg, kPendingMetaPath, "meta");
    logRemove(dg, kLegacyPendingPath, "pendente legado");
    logRemove(dg, kStagePath, "instalando legado");
    logRemove(dg, kUpdateOldPath, "update.old");
    setInstalled(target, "", version);
    dg += "instala: OK v" + version + " promovida sobre " + target + "\n";
    return finish(true);
}
std::string updateInstalledTarget() {
    std::lock_guard<std::mutex> lk(g_detailMutex); return g_installedTarget;
}
bool updateRelaunchInstalled() {
    Diag dg;
    bool has = envHasNextLoad();
    std::string slotPathSnap, targetSnap;
    {
        std::lock_guard<std::mutex> lk(g_detailMutex);
        slotPathSnap = g_installedSlotPath; targetSnap = g_installedTarget;
    }
    std::string target = !slotPathSnap.empty() ? slotPathSnap
                       : (targetSnap.empty() ? std::string(kStablePath) : targetSnap);
    std::string args = !slotPathSnap.empty()
        ? (slotPathSnap + " resistencia-jogo")
        : target;
    dg += "instala: relancar envHasNextLoad=" + std::string(has ? "sim" : "nao") + " alvo=" + target + "\n";
    if (!has) { appendInstallDetail(dg.str()); return false; }
    Result rc = envSetNextLoad(target.c_str(), args.c_str());
    char buf[160];
    snprintf(buf, sizeof(buf), "instala: envSetNextLoad rc=0x%x %s\n", unsigned(rc),
             R_SUCCEEDED(rc) ? "ok; hbloader relanca direto ao sair" : "FALHOU");
    dg += buf;
    appendInstallDetail(dg.str());
    return R_SUCCEEDED(rc);
}

// ---------- v0.3.3: slots A/B + chave ----------
struct KeyInfo { std::string slot, version, prevSlot, prevVersion; };
static KeyInfo readKey() {
    KeyInfo k; std::string t = readSmallFile(kKeyPath);
    char s1[8]={0}, v1[32]={0}, s2[8]={0}, v2[32]={0};
    int got = sscanf(t.c_str(), "%7s %31s %7s %31s", s1, v1, s2, v2);
    int vtmp[3];
    // Chave corrompida/adulterada nao vira slot: slot so "a"/"b" e versao
    // X.Y.Z valida; anterior invalido e descartado (rollback cai no principal).
    if (got >= 2 && manifestutil::validSlotLetter(s1) &&
        manifestutil::parseVersion(v1, vtmp)) {
        k.slot = s1; k.version = v1;
        if (got >= 4 && manifestutil::validPrevSlot(s2) &&
            manifestutil::parseVersion(v2, vtmp)) {
            k.prevSlot = s2; k.prevVersion = v2;
        }
    }
    return k;
}
static std::string slotPath(const std::string& s) {
    if (s == "a") return kSlotA;
    if (s == "b") return kSlotB;
    return ""; // invalido nunca vira slot A em silencio
}
static bool writeKey(const std::string& slot, const std::string& version,
                     const std::string& prevSlot, const std::string& prevVersion, Diag& dg) {
    int vtmp[3];
    if (!manifestutil::validSlotLetter(slot) ||
        !manifestutil::validPrevSlot(prevSlot) ||
        !manifestutil::parseVersion(version, vtmp) ||
        !manifestutil::parseVersion(prevVersion, vtmp)) {
        dg += "instala: chave recusada (slot/versao invalido)\n";
        return false;
    }
    std::string tmp = std::string(kKeyPath) + ".tmp";
    if (!writeSmallFile(tmp.c_str(),
                        slot + " " + version + " " + prevSlot + " " + prevVersion + "\n")) {
        dg += "instala: chave tmp nao gravou errno=" + std::to_string(errno) + "\n";
        remove(tmp.c_str());
        return false;
    }
    // Rename conferido; so remove a chave velha se o FAT recusar por cima.
    int e = 0;
    if (rename(tmp.c_str(), kKeyPath) != 0) {
        remove(kKeyPath);
        e = rename(tmp.c_str(), kKeyPath) != 0 ? errno : 0;
    }
    dg += "instala: chave virada p/ slot " + slot + " v" + version +
          " (anterior " + prevSlot + " v" + prevVersion + ") errno=" + std::to_string(e) + "\n";
    return e == 0;
}
bool updateLauncherChainload(const std::string& argv0, const std::string& arg1) {
    if (arg1 == "resistencia-jogo") return false; // ja somos o slot
    if (argv0.find("jogo-a.atual") != std::string::npos ||
        argv0.find("jogo-b.atual") != std::string::npos) return false;
    KeyInfo k = readKey();
    if (k.slot.empty() || k.version.empty()) return false; // bootstrap: principal joga
    // Copia manual mais nova por cima do principal vence a chave velha.
    if (!versionGreater(k.version, kLocalVersion)) return false;
    std::string slot = slotPath(k.slot);
    Diag dg;
    if (slot.empty()) return false;
    if (!magicOkFile(slot.c_str())) {
        dg += "instala: launcher: slot " + slot + " ausente/invalido; rodando principal\n";
        setInstallDetail(dg.str()); return false;
    }
    bool has = envHasNextLoad();
    dg += "instala: launcher: chave slot " + k.slot + " v" + k.version +
          " envHasNextLoad=" + (has ? "sim" : "nao") + " argv0=" + argv0 + "\n";
    setInstallDetail(dg.str());
    if (!has) return false; // forwarder sem chainload: principal joga (fallback)
    std::string args = slot + " resistencia-jogo";
    Result rc = envSetNextLoad(slot.c_str(), args.c_str());
    char rcBuf[96];
    snprintf(rcBuf, sizeof(rcBuf), "instala: launcher envSetNextLoad rc=0x%x\n", unsigned(rc));
    dg += rcBuf;
    setInstallDetail(dg.str());
    return R_SUCCEEDED(rc);
}
// Instala arquivo conferido (pendente ou .part) no slot INATIVO e vira
// a chave. Nunca toca no arquivo em execucao nem no principal.
static bool installToInactiveSlot(const std::string& source, const std::string& version,
                                  long long wantSize, const std::string& wantSha,
                                  const std::string& argv0, Diag& dg) {
    if (!versionGreater(version, kLocalVersion)) {
        dg += "instala: versao v" + version + " nao e maior que a atual; recusado\n";
        return false;
    }
    KeyInfo k = readKey();
    std::string running = argv0 == kSlotB ? "b" : argv0 == kSlotA ? "a" : "";
    // Ativo = slot em execucao (se houver), senao o da chave validada.
    std::string active = !running.empty() ? running : k.slot;
    std::string inactive = manifestutil::inactiveSlotLetter(active);
    if (inactive.empty()) inactive = "a"; // bootstrap: principal rodando
    std::string dest = slotPath(inactive);
    if (dest.empty() || dest == argv0 || source == dest) {
        dg += "instala: destino invalido ou igual ao arquivo em execucao; recusado\n";
        return false;
    }
    setStep("Gravando a versão nova no espaço livre (slot " + inactive + ")...");
    dg += "instala: slot inativo=" + inactive + " destino=" + dest +
          " ativo=" + (active.empty() ? std::string("principal") : active) +
          " rodando=" + (running.empty() ? std::string("principal") : running) + "\n";
    if (!verifyFile(source.c_str(), wantSize, wantSha, dg, "arquivo baixado")) return false;
    writeSmallFile(kJournalPath, "{\"version\": \"" + version + "\", \"sizeBytes\": " +
                   std::to_string(wantSize) + ", \"sha256\": \"" + wantSha +
                   "\", \"target\": \"" + dest + "\"}\n");
    int e = 0;
    logRemove(dg, dest.c_str(), "slot inativo antigo");
    bool ok = rename(source.c_str(), dest.c_str()) == 0;
    e = ok ? 0 : errno;
    dg += "instala: rename baixado->slot " + std::string(ok ? "ok" : "FALHOU") +
          " errno=" + std::to_string(e) + "\n";
    if (!ok) {
        ok = copyFile(source, dest, &e);
        dg += "instala: copia baixado->slot " + std::string(ok ? "ok" : "FALHOU") +
              " errno=" + std::to_string(ok ? 0 : e) + "\n";
    }
    if (ok) ok = verifyFile(dest.c_str(), wantSize, wantSha, dg, "slot gravado");
    if (!ok) { dg += "instala: slot FALHOU; chave NAO virada, jogo atual intacto\n"; return false; }
    setStep("Virando a chave para a versão nova...");
    std::string prevSlot = active.empty() ? "principal" : active;
    std::string prevVer = !k.version.empty() ? k.version : kLocalVersion;
    if (!manifestutil::validPrevSlot(prevSlot)) prevSlot = "principal";
    if (!writeKey(inactive, version, prevSlot, prevVer, dg)) return false;
    remove(kJournalPath);
    logRemove(dg, kPendingPath, "pendente");
    logRemove(dg, kPendingMetaPath, "meta");
    setInstalled(kStablePath, dest, version); // relanca direto no slot novo
    dg += "instala: OK v" + version + " no slot " + inactive + "; chave virada\n";
    return true;
}
static void reportInstallLog(const std::string& detail) {
    // Sem envio p/ servidor/LAN: detalhe fica local (painel + arquivo).
    setInstallDetail(detail);
}
void updateSendInstallLog() {
    // Desativado por seguranca (antes POST sem autenticacao do destino).
    // Mantido p/ compatibilidade da UI; nao envia nada.
}
static void dlFail(const std::string& detail, bool cancelled) {
    remove(kPartPath);
    setDlDetail(detail);
    setStep(cancelled ? "Atualização cancelada." : "A atualização não deu certo. Veja o passo abaixo.");
    reportInstallLog(detail);
    g_dlState = int(cancelled ? DownloadState::Cancelled : DownloadState::Failed);
}
static void downloadWorker() {
    g_dlState = int(DownloadState::Downloading);
    g_dlBytes = 0; g_dlTotal = g_dlInfo.sizeBytes;
    mkdir(kDir, 0777);
    setStep("Preparando a atualização v" + g_dlInfo.remoteVersion + "...");
    g_netStop = true; // para a verificacao antes de baixar
    joinCheckThread(); // join de verdade: 1 thread de rede por vez
    if (g_dlCancel.load()) return dlFail("cancelado antes de baixar", true);
    Diag diag;
    diag += "rede: download v" + g_dlInfo.remoteVersion + " argv0=" + g_argv0 +
            " envHasNextLoad=" + (envHasNextLoad() ? "sim" : "nao") + "\n";
    long long freeB = freeBytesSd();
    diag += "rede: espaco livre no cartao=" + std::to_string(freeB) +
            " necessario~" + std::to_string(g_dlInfo.sizeBytes * 3) + "\n";
    if (freeB >= 0 && freeB < g_dlInfo.sizeBytes * 3)
        return dlFail(diag.str() + "espaco insuficiente no cartao p/ atualizar com seguranca");
    setStep("Conectando para baixar...");
    if (!netInit(diag)) return dlFail(diag.str() + "socket falhou");
    g_probeOk = true; // variante ja provada na verificacao desta abertura
    diag += "rede: download via GitHub HTTPS (LAN desativada)\n";
    // v0.3.3: tentativa 1 SEM pin de DNS (igual ao manifest que
    // funcionou); pin via UDP/DoH pode entregar IP velho do CDN de
    // redirect (release-assets) e quebrar so o download. Pin so na 2.
    curl_slist* resolve = nullptr;
    bool downloaded = false; std::string lastErr;
    for (int attempt = 1; attempt <= 3 && !downloaded && !g_dlCancel.load(); attempt++) {
        setStep("Baixando a v" + g_dlInfo.remoteVersion + " (tentativa " +
                std::to_string(attempt) + " de 3)...");
        if (attempt == 2 && !resolve)
            resolve = buildResolve({"github.com", "release-assets.githubusercontent.com",
                                    "objects.githubusercontent.com"}, diag);
        FILE* out = fopen(kPartPath, "wb");
        if (!out) { lastErr = "nao abriu update.part"; break; }
        g_dlBytes = 0;
        CURL* curl = curl_easy_init();
        if (!curl) { fclose(out); lastErr = "curl_easy_init falhou"; break; }
        char errbuf[CURL_ERROR_SIZE] = {0};
        curlCommon(curl, g_dlInfo.url.c_str(), errbuf);
        if (resolve) curl_easy_setopt(curl, CURLOPT_RESOLVE, resolve);
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeFileCb);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, out);
        curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, progressCb);
        curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 5L);
        curl_easy_setopt(curl, CURLOPT_TIMEOUT, 300L);
        curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1024L);
        curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 20L);
        CURLcode res = curl_easy_perform(curl);
        long http = 0; curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http);
        long redirs = 0; curl_easy_getinfo(curl, CURLINFO_REDIRECT_COUNT, &redirs);
        char* eff = nullptr; curl_easy_getinfo(curl, CURLINFO_EFFECTIVE_URL, &eff);
        std::string effHost = eff ? eff : "?";
        size_t q = effHost.find('?'); if (q != std::string::npos) effHost = effHost.substr(0, q); // sem token assinado no log
        curl_easy_cleanup(curl);
        fflush(out); fsync(fileno(out)); fclose(out);
        diag += "rede: download tentativa " + std::to_string(attempt) + " curl=" +
                std::to_string((int)res) + " (" + curl_easy_strerror(res) + ") http=" +
                std::to_string(http) + " redirects=" + std::to_string(redirs) +
                " bytes=" + std::to_string(g_dlBytes.load()) + "/" +
                std::to_string(g_dlInfo.sizeBytes) + " destino=" + effHost + " " + errbuf + "\n";
        if (g_dlCancel.load()) break;
        if (res == CURLE_OK && http == 200) downloaded = true;
        else {
            lastErr = std::string("tentativa ") + std::to_string(attempt) + ": " +
                      curl_easy_strerror(res) + " http=" + std::to_string(http) + " " + errbuf;
            setStep("Download falhou na tentativa " + std::to_string(attempt) + ". Tentando de novo...");
            if (attempt < 3) svcSleepThread(1500000000ULL);
        }
    }
    if (resolve) curl_slist_free_all(resolve);
    if (g_dlCancel.load()) { netExit(); return dlFail(diag.str() + "cancelado pelo dono", true); }
    if (!downloaded) { netExit(); return dlFail(diag.str() + "download falhou: " + lastErr); }

    g_dlState = int(DownloadState::Verifying);
    setStep("Conferindo o arquivo baixado (tamanho e assinatura)...");
    std::string sha; long long size = 0; bool magic = false;
    if (!sha256File(kPartPath, sha, size, magic)) return dlFail(diag.str() + "conferir: nao leu update.part errno=" + std::to_string(errno));
    if (size != g_dlInfo.sizeBytes)
        return dlFail(diag.str() + "conferir: tamanho nao confere: " + std::to_string(size) + " != " + std::to_string(g_dlInfo.sizeBytes));
    if (!magic) return dlFail(diag.str() + "conferir: magic NRO0 ausente");
    std::string want = g_dlInfo.sha256;
    for (auto& c : want) c = tolower(c);
    if (sha != want) return dlFail(diag.str() + "conferir: sha256 nao confere");

    g_dlState = int(DownloadState::Installing);
    // v0.3.1: NAO tocar no .nro em execucao. Guarda pendente + meta;
    // instala na abertura seguinte (updateInstallPending, antes do menu).
    Diag idg;
    int e = 0;
    remove(kLegacyPendingPath);
    if (remove(kPendingPath) != 0) { e = errno; idg += "instala-adiada: remove pendente antigo errno=" + std::to_string(e) + " (ok se nao existia)\n"; }
    if (rename(kPartPath, kPendingPath) != 0) {
        e = errno;
        return dlFail(idg.str() + "instala-adiada: rename update.part->pendente FALHOU errno=" + std::to_string(e));
    }
    idg += "instala-adiada: pendente gravado " + std::string(kPendingPath) + "\n";
    std::string meta = "{\"version\": \"" + g_dlInfo.remoteVersion +
        "\", \"sizeBytes\": " + std::to_string(g_dlInfo.sizeBytes) +
        ", \"sha256\": \"" + want + "\", \"attempts\": 0}\n";
    if (!writeSmallFile(kPendingMetaPath, meta)) {
        e = errno; remove(kPendingPath);
        return dlFail(idg.str() + "instala-adiada: meta nao gravou errno=" + std::to_string(e) + "; pendente removido");
    }
    idg += "instala: meta gravada v" + g_dlInfo.remoteVersion + "\n";
    Diag pdg;
    bool installed;
    if (envHasNextLoad()) {
        // v0.3.3: slot inativo + chave; principal/rodando intactos.
        installed = installToInactiveSlot(kPendingPath, g_dlInfo.remoteVersion,
                                          g_dlInfo.sizeBytes, want, g_argv0, pdg);
    } else {
        // Sem chainload nao ha slot inativo: NAO sobrescreve o arquivo em
        // execucao. Pendente fica guardado; boot sem chainload descarta
        // com detalhe (updateInstallPending) em vez de tentar por cima.
        idg += "instala: sem chainload neste ambiente; nao instala sobre o "
               "arquivo em execucao (pendente guardado)\n";
        installed = false;
    }
    if (!installed) { netExit(); return dlFail(diag.str() + idg.str() + pdg.str() +
                      "instalacao falhou; pendente guardado, tenta ao reabrir"); }
    setStep("Versão nova instalada! Reabrindo o jogo...");
    setDlDetail(diag.str() + idg.str() + pdg.str() + "instalada v" +
                g_dlInfo.remoteVersion + "; relancando pelo principal");
    netExit();
    g_dlState = int(DownloadState::Done);
}
static void downloadEntry(void*) { downloadWorker(); g_dlRunning = false; }
bool updateDownloadStart(const UpdateResult& info, const std::string& argv0) {
    if (g_dlRunning.load()) return false;
    if (!validArgv0(argv0) && !envHasNextLoad()) return false;
    // So GitHub HTTPS, manifest saneado e versao estritamente maior.
    if (!urlAllowed(info.url)) return false;
    if (!manifestRejectReason(info, true).empty()) return false;
    if (!versionGreater(info.remoteVersion, kLocalVersion)) return false;
    g_dlInfo = info;
    g_argv0 = validArgv0(argv0) ? argv0 : std::string(kStablePath);
    g_dlCancel = false;
    g_dlState = int(DownloadState::Downloading); g_dlBytes = 0; g_dlTotal = info.sizeBytes;
    joinDownloadThread();
    g_dlRunning = true;
    Result rc = threadCreate(&g_dlThread, downloadEntry, nullptr, nullptr, 0x40000, 0x30, -2);
    if (R_FAILED(rc) || R_FAILED(threadStart(&g_dlThread))) {
        g_dlRunning = false;
        g_dlState = int(DownloadState::Failed);
        setDlDetail("thread de download nao iniciou");
        return false;
    }
    g_dlThreadCreated = true;
    return true;
}
DownloadStatus updateDownloadPoll() {
    DownloadStatus s;
    s.state = DownloadState(g_dlState.load());
    s.downloaded = g_dlBytes.load();
    s.total = g_dlTotal.load();
    s.detail = getDlDetail();
    s.step = getStep();
    return s;
}
void updateDownloadCancel() { g_dlCancel = true; }

// v0.3.1: limpeza de legados .nro (Sphaira listava backup/pendente
// como jogos) + deteccao de pendente p/ UI desenhar a tela de
// instalacao ANTES de instalar. Rapido: so renames.
// v0.3.2: boot guard completo. Retorna true se fez ROLLBACK (versao
// nova crashou no boot 2x -> backup restaurado; UI relanca).
static bool g_rolledBack = false;
bool updateRolledBack() { return g_rolledBack; }
void updateBootOk() {
    // Chamado quando o menu esta de pe: esta versao provou que abre.
    writeSmallFile(kBootOkPath, std::string(kLocalVersion) + "\n");
    remove(kBootTryPath);
    writeSmallFile(kVersionMarkPath, std::string(kLocalVersion) + "\n");
}
void updateCleanupLegacy(const std::string& argv0) {
    mkdir(kDir, 0777);
    Diag dg;
    std::string target = validArgv0(argv0) ? argv0 : std::string(kStablePath);
    dg += "instala: boot guard v" + std::string(kLocalVersion) + " alvo=" + target + "\n";
    // 1) Jornal de instalacao interrompida (energia/fechar no meio).
    std::string journal = readSmallFile(kJournalPath);
    if (!journal.empty()) {
        std::string jv = jsonString(journal, "version");
        long long js = jsonNumber(journal, "sizeBytes");
        std::string jsha = jsonString(journal, "sha256");
        for (auto& c : jsha) c = tolower(c);
        dg += "instala: jornal de instalacao interrompida v" + jv + "\n";
        if (js > 0 && jsha.size() == 64 && verifyFile(target.c_str(), js, jsha, dg, "original (jornal)")) {
            dg += "instala: jornal concluido: original ja e a versao nova; limpando restos\n";
            logRemove(dg, kPendingPath, "pendente"); logRemove(dg, kPendingMetaPath, "meta");
            logRemove(dg, (target + ".new").c_str(), ".new");
        } else if (fileExists(kBackupPath) && magicOkFile(kBackupPath) &&
                   (!fileExists(target.c_str()) || !magicOkFile(target.c_str()))) {
            int e = 0; bool ok = copyFile(kBackupPath, target, &e);
            dg += "instala: jornal: original quebrado/ausente; backup restaurado " +
                  std::string(ok ? "ok" : "FALHOU") + " errno=" + std::to_string(ok ? 0 : e) + "\n";
            if (ok && target != kStablePath) copyFile(target, kStablePath, &e);
            logRemove(dg, kPendingPath, "pendente"); logRemove(dg, kPendingMetaPath, "meta");
            logRemove(dg, (target + ".new").c_str(), ".new");
        } else {
            dg += "instala: jornal: original intacto (troca nao aconteceu); pendente fica p/ promover\n";
        }
        logRemove(dg, kJournalPath, "jornal");
    }
    // 2) Rollback: versao nova crashou antes do menu 2 boots seguidos.
    std::string bootOk = readSmallFile(kBootOkPath);
    if (bootOk.rfind(kLocalVersion, 0) != 0) {
        std::string tr = readSmallFile(kBootTryPath);
        int count = 0; char ver[32] = {0};
        if (sscanf(tr.c_str(), "%31s %d", ver, &count) < 1) count = 0;
        if (std::string(ver) != kLocalVersion) count = 0;
        if (count < 0) count = 0;
        if (count > 3) count = 3;
        count++;
        dg += "instala: boot sem marcador ok v" + std::string(kLocalVersion) +
              " tentativa=" + std::to_string(count) + "\n";
        if (count >= 3) {
            bool rolled = false;
            // v0.3.6: no modelo A/B, vira chave.txt de volta para o slot anterior (ou principal)!
            KeyInfo k = readKey();
            bool runningSlot = argv0.find("jogo-a.atual") != std::string::npos ||
                               argv0.find("jogo-b.atual") != std::string::npos;
            if (runningSlot && !k.slot.empty()) {
                if (k.prevSlot == "a" || k.prevSlot == "b") {
                    std::string prevPath = slotPath(k.prevSlot);
                    if (magicOkFile(prevPath.c_str())) {
                        rolled = writeKey(k.prevSlot, k.prevVersion.empty() ? "0.3.0" : k.prevVersion,
                                          "principal", "0.3.0", dg);
                    }
                }
                if (!rolled) {
                    remove(kKeyPath);
                    dg += "instala: ROLLBACK A/B: chave removida -> voltando ao principal estavel\n";
                    rolled = true;
                }
                if (rolled) {
                    setInstalled(kStablePath, "",
                                 k.prevVersion.empty() ? "anterior" : k.prevVersion);
                    g_rolledBack = true;
                }
            } else if (fileExists(kBackupPath) && magicOkFile(kBackupPath)) {
                int e = 0; bool ok = copyFile(kBackupPath, target, &e);
                dg += "instala: ROLLBACK p/ backup (versao nova crasha no boot) " +
                      std::string(ok ? "ok" : "FALHOU") + " errno=" + std::to_string(ok ? 0 : e) + "\n";
                if (ok) {
                    if (target != kStablePath) copyFile(target, kStablePath, &e);
                    setInstalled(target, "", "anterior");
                    g_rolledBack = true;
                    rolled = true;
                }
            }
            if (rolled) {
                remove(kBootTryPath); remove(kBootOkPath);
                logRemove(dg, kPendingPath, "pendente"); logRemove(dg, kPendingMetaPath, "meta");
            }
        } else {
            writeSmallFile(kBootTryPath, std::string(kLocalVersion) + " " + std::to_string(count) + "\n");
        }
    }
    // 3) Troca de versao: invalida caches conhecidos (fonte/tema vao no
    // romfs do .nro, trocam junto; save/config/log NUNCA sao tocados).
    std::string mark = readSmallFile(kVersionMarkPath);
    if (!mark.empty() && mark.rfind(kLocalVersion, 0) != 0) {
        dg += "instala: versao mudou (" + mark.substr(0, mark.find('\n')) + " -> " +
              kLocalVersion + "); caches invalidados, save/config preservados\n";
        logRemove(dg, "sdmc:/switch/the-resistance/cache-tema.txt", "cache tema");
    }
    // 4) Legados .nro (Sphaira listava como jogos).
    if (!fileExists(kPendingPath) && fileExists(kLegacyPendingPath)) {
        int e = rename(kLegacyPendingPath, kPendingPath) != 0 ? errno : 0;
        dg += "instala: migra pendente legado .nro -> .pendente errno=" + std::to_string(e) + "\n";
    }
    logRemove(dg, kLegacyPendingPath, "pendente legado");
    if (!fileExists(kBackupPath) && fileExists(kLegacyBackupPath)) {
        int e = rename(kLegacyBackupPath, kBackupPath) != 0 ? errno : 0;
        dg += "instala: migra backup legado .nro -> .bak errno=" + std::to_string(e) + "\n";
    }
    logRemove(dg, kLegacyBackupPath, "backup legado");
    logRemove(dg, kUpdateOldPath, "update.old");
    logRemove(dg, kStagePath, "instalando legado");
    // 5) Orfaos de interrupcao: nunca acumula, nunca lista no Sphaira.
    logRemove(dg, kPartPath, "update.part orfao");
    bool hasMeta = fileExists(kPendingMetaPath);
    bool hasPending = fileExists(kPendingPath);
    if (hasPending && !hasMeta) logRemove(dg, kPendingPath, "pendente sem meta");
    if (hasMeta && !hasPending &&
        !fileExists((target + ".new").c_str()) &&
        !fileExists((std::string(kStablePath) + ".new").c_str()))
        logRemove(dg, kPendingMetaPath, "meta sem pendente");
    if (!fileExists(kPendingMetaPath)) {
        logRemove(dg, (target + ".new").c_str(), ".new orfao");
        if (target != kStablePath)
            logRemove(dg, (std::string(kStablePath) + ".new").c_str(), ".new estavel orfao");
    }
    setInstallDetail(dg.str());
}
bool updateHasPending() {
    FILE* mf = fopen(kPendingMetaPath, "rb");
    if (!mf) return false;
    fclose(mf);
    return fileExists(kPendingPath) || fileExists(kLegacyPendingPath) ||
           fileExists((std::string(kStablePath) + ".new").c_str());
}

// v0.3.1: pendente valido de versao maior no boot promove pelo mesmo
// fluxo transacional do download (UI mostra INSTALANDO + watchdog;
// depois envSetNextLoad relanca a versao nova).
bool updateInstallPending(const std::string& argv0, std::string& versionOut, std::string& detailOut) {
    versionOut.clear(); detailOut.clear();
    if (!fileExists(kPendingMetaPath)) return false;
    std::string meta = readSmallFile(kPendingMetaPath); // teto 64 KiB
    Diag dg;
    std::string version = jsonString(meta, "version");
    long long wantSize = jsonNumber(meta, "sizeBytes");
    std::string wantSha = jsonString(meta, "sha256");
    for (auto& c : wantSha) c = tolower(c);
    versionOut = version;
    dg += "instala: boot meta v" + version + " tamanho=" + std::to_string(wantSize) + " argv0=" + argv0 + "\n";
    UpdateResult probe; probe.remoteVersion = version; probe.sizeBytes = wantSize; probe.sha256 = wantSha;
    std::string metaReject = manifestRejectReason(probe, false);
    if (!metaReject.empty()) {
        dg += "instala: meta corrompida/invalida campo=" + metaReject + "; descartando pendente+meta (atual mantida)\n";
        logRemove(dg, kPendingPath, "pendente"); logRemove(dg, kPendingMetaPath, "meta");
        logRemove(dg, kLegacyPendingPath, "pendente legado");
        detailOut = dg.str(); setInstallDetail(detailOut); return false;
    }
    long long attempts = manifestutil::clampAttempts(jsonNumber(meta, "attempts"));
    if (attempts >= 3) {
        dg += "instala: pendente falhou 3x; descartando (backup e atual intactos)\n";
        logRemove(dg, kPendingPath, "pendente"); logRemove(dg, kPendingMetaPath, "meta");
        detailOut = dg.str(); setInstallDetail(detailOut); return false;
    }
    if (!versionGreater(version, kLocalVersion)) {
        dg += "instala: pendente v" + version + " nao e mais nova que v" + kLocalVersion + "; removendo\n";
        logRemove(dg, kPendingPath, "pendente");
        logRemove(dg, kPendingMetaPath, "meta");
        logRemove(dg, kLegacyPendingPath, "pendente legado");
        detailOut = dg.str(); setInstallDetail(detailOut); return false;
    }
    if (!envHasNextLoad()) {
        // Sem chainload so restaria sobrescrever o arquivo em execucao:
        // recusado. Descarta o pendente p/ nao repetir a cada boot.
        dg += "instala: sem chainload; pendente descartado (nao instala "
              "sobre o arquivo em execucao)\n";
        logRemove(dg, kPendingPath, "pendente");
        logRemove(dg, kPendingMetaPath, "meta");
        logRemove(dg, kLegacyPendingPath, "pendente legado");
        detailOut = dg.str(); setInstallDetail(detailOut); return false;
    }
    bool ok = installToInactiveSlot(
        fileExists(kPendingPath) ? kPendingPath : kLegacyPendingPath,
        version, wantSize, wantSha, argv0, dg);
    if (!ok) { // conta a falha; na 3a o pendente e descartado no boot
        writeSmallFile(kPendingMetaPath, "{\"version\": \"" + version +
            "\", \"sizeBytes\": " + std::to_string(wantSize) + ", \"sha256\": \"" +
            wantSha + "\", \"attempts\": " +
            std::to_string(manifestutil::clampAttempts(attempts + 1)) + "}\n");
        dg += "instala: falha registrada attempts=" +
              std::to_string(manifestutil::clampAttempts(attempts + 1)) + "/3\n";
    }
    detailOut = dg.str();
    return ok;
}
