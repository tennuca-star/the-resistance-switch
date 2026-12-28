// manifest_util.h — parser/sanitizacao do manifest de atualizacao.
// Header-only, sem Switch/SDL: testavel no host (tests/test_manifest.cpp).
// v0.3.5: bug da 0.3.2/0.3.3/0.3.4 — urlAllowed comparava sufixo de
// 25 chars, mas "/the-resistance-nativo.nro" tem 26: TODA URL valida
// era rejeitada ("manifest incompleto/invalido" com http=200 no log do
// aparelho). Agora o tamanho vem de strlen da constante, sem numero
// magico, e a rejeicao diz QUAL campo falhou.
#pragma once
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace manifestutil {

inline std::string jsonString(const std::string& body, const char* key) {
    std::string k = std::string("\"") + key + "\"";
    size_t p = body.find(k);
    if (p == std::string::npos) return "";
    size_t colon = body.find(':', p + k.size());
    if (colon == std::string::npos) return "";
    size_t q1 = body.find('"', colon + 1);
    if (q1 == std::string::npos) return "";
    std::string out;
    for (size_t i = q1 + 1; i < body.size(); i++) {
        if (body[i] == '\\' && i + 1 < body.size()) { out += body[++i]; continue; }
        if (body[i] == '"') break;
        out += body[i];
    }
    return out;
}

inline long long jsonNumber(const std::string& body, const char* key) {
    std::string k = std::string("\"") + key + "\"";
    size_t p = body.find(k);
    if (p == std::string::npos) return 0;
    size_t colon = body.find(':', p + k.size());
    if (colon == std::string::npos) return 0;
    return strtoll(body.c_str() + colon + 1, nullptr, 10);
}

// Comparacao numerica estrita X.Y.Z. Igual ou menor NUNCA e atualizacao
// (bug v0.9.4: kLocalVersion travado em 0.9.1 oferecia a propria 0.9.4).
// Malformada em qualquer lado = false (nao oferece nada).
inline bool parseVersion(const std::string& v, int out[3]) {
    char tail = 0;
    if (sscanf(v.c_str(), "%d.%d.%d%c", &out[0], &out[1], &out[2], &tail) != 3)
        return false;
    return out[0] >= 0 && out[1] >= 0 && out[2] >= 0;
}
inline bool versionGreater(const std::string& a, const std::string& b) {
    int av[3], bv[3];
    if (!parseVersion(a, av) || !parseVersion(b, bv)) return false;
    for (int i = 0; i < 3; i++) if (av[i] != bv[i]) return av[i] > bv[i];
    return false;
}

inline bool urlAllowed(const std::string& url) {
    static const char* kPrefix =
        "https://github.com/tennuca-star/the-resistance-switch/releases/download/";
    static const char* kSuffix = "/the-resistance-nativo.nro";
    const size_t suffixLen = strlen(kSuffix); // 26, nunca numero magico
    return url.rfind(kPrefix, 0) == 0 &&
           url.find("..") == std::string::npos &&
           url.size() > suffixLen &&
           url.compare(url.size() - suffixLen, suffixLen, kSuffix) == 0;
}

// v0.3.6: aceita tanto o .nro principal quanto os slots A/B (.atual)
// para que o jogo rodando a partir do slot A consiga atualizar para o slot B!
inline bool validRuntimeArgv0(const std::string& argv0) {
    static const char* kSdPrefix = "sdmc:/";
    static const char* kNroExt = ".nro";
    static const char* kSlotExt = ".atual";
    const size_t nroLen = strlen(kNroExt);
    const size_t slotLen = strlen(kSlotExt);
    if (argv0.rfind(kSdPrefix, 0) != 0 || argv0.find("..") != std::string::npos)
        return false;
    bool isNro = argv0.size() > strlen(kSdPrefix) + nroLen &&
                 argv0.compare(argv0.size() - nroLen, nroLen, kNroExt) == 0;
    bool isSlot = argv0.size() > strlen(kSdPrefix) + slotLen &&
                  argv0.compare(argv0.size() - slotLen, slotLen, kSlotExt) == 0;
    return isNro || isSlot;
}

// Retorna "" se o manifest esta saneado; senao o campo que falhou,
// p/ log detalhado (diag + log automatico + painel REDE).
inline std::string manifestRejectReason(const std::string& version,
                                        long long sizeBytes,
                                        const std::string& sha256,
                                        const std::string& url,
                                        bool checkGithubUrl) {
    int a = -1, b = -1, c = -1; char tail = 0;
    if (sscanf(version.c_str(), "%d.%d.%d%c", &a, &b, &c, &tail) != 3 ||
        a < 0 || b < 0 || c < 0 || a > 99 || b > 99 || c > 999)
        return "versao='" + version + "'";
    if (sizeBytes < 100000 || sizeBytes > 256LL * 1024 * 1024)
        return "tamanho=" + std::to_string(sizeBytes);
    if (sha256.size() != 64)
        return "sha256 tamanho=" + std::to_string(sha256.size());
    for (char ch : sha256)
        if (!isxdigit((unsigned char)ch)) return "sha256 nao-hex";
    if (checkGithubUrl && !urlAllowed(url))
        return "url='" + url + "'";
    return "";
}

} // namespace manifestutil
