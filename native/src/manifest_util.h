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
// Malformada em qualquer lado = false (nao oferece nada). Parser manual:
// sscanf("%d") aceitava sinal/espaco e transbordava em numero gigante.
inline bool parseVersion(const std::string& v, int out[3]) {
    size_t pos = 0;
    for (int part = 0; part < 3; part++) {
        if (pos >= v.size() || !isdigit((unsigned char)v[pos])) return false;
        long value = 0;
        int digits = 0;
        while (pos < v.size() && isdigit((unsigned char)v[pos])) {
            value = value * 10 + (v[pos] - '0');
            if (value > 9999 || ++digits > 4) return false;
            pos++;
        }
        out[part] = int(value);
        if (part < 2) {
            if (pos >= v.size() || v[pos] != '.') return false;
            pos++;
        }
    }
    return pos == v.size();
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
    if (url.rfind(kPrefix, 0) != 0) return false;
    // Sem query/fragmento/barra invertida/espaco/controle: a URL do
    // manifest e um caminho puro de release do GitHub, nada alem disso.
    for (char ch : url) {
        unsigned char c = (unsigned char)ch;
        if (c <= ' ' || c == 0x7f || ch == '?' || ch == '#' || ch == '\\' ||
            ch == '"' || ch == '<' || ch == '>')
            return false;
    }
    std::string middle = url.substr(strlen(kPrefix));
    return url.find("..") == std::string::npos &&
           middle.find("//") == std::string::npos &&
           middle.size() > suffixLen + 1 && // tag nao vazia antes do arquivo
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
    int v[3] = {-1, -1, -1};
    if (!parseVersion(version, v) || v[0] > 99 || v[1] > 99 || v[2] > 999)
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

// ---- slots A/B, tentativas e redacao de log (testaveis no host) ----
// Slot valido e SOMENTE "a" ou "b" (antes qualquer texto != "b" virava
// o slot A em silencio, inclusive chave.txt corrompido/adulterado).
inline bool validSlotLetter(const std::string& s) { return s == "a" || s == "b"; }
inline bool validPrevSlot(const std::string& s) {
    return validSlotLetter(s) || s == "principal";
}
inline std::string inactiveSlotLetter(const std::string& active) {
    if (active == "a") return "b";
    if (active == "b") return "a";
    return ""; // ativo desconhecido: chamador decide (bootstrap = "a")
}
// Tentativas de instalacao do pendente: sempre 0..3, venha o que vier
// do meta (negativo nao vira "tentativas infinitas", gigante nao estoura).
inline long long clampAttempts(long long attempts) {
    if (attempts < 0) return 0;
    if (attempts > 3) return 3;
    return attempts;
}
// Redige qualquer IPv4 pontuado em texto de log/painel (IP local, gateway,
// DNS, servidor descoberto, host efetivo). Log nao precisa de IP nenhum.
inline std::string redactIpv4(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size();) {
        // Tenta casar d+.d+.d+.d+ comecando em i (fronteira nao numerica).
        bool boundary = i == 0 || !(isdigit((unsigned char)text[i - 1]) ||
                                    text[i - 1] == '.');
        size_t j = i;
        int groups = 0;
        bool ok = boundary && isdigit((unsigned char)text[i]);
        while (ok && groups < 4) {
            int digits = 0, value = 0;
            while (j < text.size() && isdigit((unsigned char)text[j]) && digits < 4) {
                value = value * 10 + (text[j] - '0');
                j++; digits++;
            }
            if (digits == 0 || digits > 3 || value > 255) { ok = false; break; }
            groups++;
            if (groups < 4) {
                if (j >= text.size() || text[j] != '.') { ok = false; break; }
                j++;
            }
        }
        if (ok && groups == 4 &&
            (j >= text.size() || !(isdigit((unsigned char)text[j]) || text[j] == '.'))) {
            out += "[ip]";
            i = j;
        } else {
            out += text[i++];
        }
    }
    return out;
}

} // namespace manifestutil
