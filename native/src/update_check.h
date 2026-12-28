#pragma once
#include <string>
#include "content.h"
#include <vector>

// Atualizador nativo (v0.1.2): ao abrir, consulta manifest-nativo.json
// (canal proprio, sem quebrar o manifest.json antigo do nx.js) em segundo
// plano. Sem internet/erro: silencio. Com versao nova: UI oferece Sim/Nao.
// Sim: baixa com progresso para a pasta unica, confere tamanho exato +
// SHA-256 + magic NRO0 e guarda como atualizacao-pendente.pendente (v0.2.2:
// NAO substitui o .nro em execucao -- teste real 0.2.0->0.2.1 baixou e
// a instalacao deu erro). Na abertura seguinte, antes do menu, o
// pendente valido substitui o arquivo aberto (argv0) com backup; o
// codigo em memoria ainda e o velho, entao a tela pede fechar/abrir
// uma vez p/ rodar a versao nova. Falha: mantem atual e loga errno.
struct UpdateResult {
    bool checked = false;
    bool hasUpdate = false;
    bool manifestOk = false; // manifest lido: sem update = ja e a mais nova
    std::string remoteVersion;
    std::string url;
    long long sizeBytes = 0;
    std::string sha256;
    std::string changelog;
    std::string detail; // so log
};

enum class DownloadState { Idle, Downloading, Verifying, Installing, Done, Failed, Cancelled };
struct DownloadStatus {
    DownloadState state = DownloadState::Idle;
    long long downloaded = 0;
    long long total = 0;
    std::string detail; // so log
    std::string step;   // v0.3.3: passo atual em pt-BR p/ tela grande
};

// Socket na main antes do SDL (v0.1.7, como exemplos oficiais libnx).
void updateNetEarlyInit();
void updateNetShutdown();
// Linhas do painel de rede p/ desenhar na tela (v0.1.7).
std::vector<std::string> updateNetPanelLines();
// Status discreto p/ o menu (v0.1.9): dono ve o que esta acontecendo,
// nada de esperar dezenas de segundos em silencio.
std::string updateNetStatus();
// v0.3.4: estado HONESTO da rede p/ icone Wi-Fi colorido na home.
// 0 verificando (ambar), 1 GitHub respondeu (verde), 2 Wi-Fi/rede de pe
// mas GitHub ainda nao respondeu (ambar), 3 sem rede (vermelho/cinza).
// "Conectado" so quando a verificacao realmente respondeu (estado 1).
int updateNetState();
void updateCheckStart();
// v0.2.1: botao VERIFICAR ATUALIZACAO -- forca verificacao imediata
// (interrompe a contagem do retry ou reinicia a thread se ja acabou).
void updateCheckForce();
bool updateCheckPoll(UpdateResult& out);
// argv0 = caminho do .nro aberto; info = dados do manifest ja conferidos na oferta.
bool updateDownloadStart(const UpdateResult& info, const std::string& argv0);
// v0.2.2: instala atualizacao pendente (se houver e conferir) no boot,
// antes do menu. Retorna true se instalou (UI avisa p/ fechar/abrir);
// detail/version p/ tela e log. Sem pendente: false, detail vazio.
bool updateInstallPending(const std::string& argv0, std::string& versionOut, std::string& detailOut);
DownloadStatus updateDownloadPoll();
void updateDownloadCancel();

// v0.2.4: migra/limpa backup/pendente legados .nro (Sphaira) e diz se
// ha pendente p/ UI mostrar "INSTALANDO..." antes de instalar.
void updateCleanupLegacy(const std::string& argv0);
// v0.3.2: menu de pe = versao provada (boot-ok); rollback se crashar.
void updateBootOk();
bool updateRolledBack();
bool updateHasPending();
// v0.3.1: apos promover o .new sobre o arquivo original, pede ao
// hbloader (envSetNextLoad) p/ relancar ja na versao nova ao sair.
// false = ambiente sem suporte; UI pede fechar/abrir (honesto).
bool updateRelaunchInstalled();
std::string updateInstalledTarget();
// v0.3.3: modelo launcher A/B + chave (ideia do dono). O .nro principal
// (atalho) nao e mais substituido: ele le chave.txt e chainload o slot
// ativo jogo-a/jogo-b.atual; atualizar = gravar o slot INATIVO e virar
// a chave. Retorna true se pediu chainload (main sai na hora).
bool updateLauncherChainload(const std::string& argv0, const std::string& arg1);
// Log automatico p/ servidor/LAN DESATIVADO por seguranca (destino sem
// autenticacao; LAN idem p/ manifest/download). Mantido como no-op p/
// compatibilidade: nao envia nada. Diagnostico fica local no SD.
// Unico caminho de atualizacao: GitHub HTTPS + SHA-256 + slot inativo.
void updateSendInstallLog();
// v0.14.0: conteúdo editável sem recompilar (conteudo/conteudo.json).
// Baixado junto da verificação (ZL+ZR/boot), validado e guardado no SD;
// aplicado só na Home. Inválido/offline = mantém o anterior/padrões.
bool contentLoadStored(GameContent& out);   // lê do SD no boot (ou .bak)
bool contentTakePending(GameContent& out);  // conteúdo novo baixado, 1x
int contentStoredVersion();
