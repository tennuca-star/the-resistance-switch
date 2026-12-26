#pragma once
// Utilidades puras de DNS (sem socket): montar query A, ler resposta
// (com compressao de nomes) e extrair IP da resposta JSON de DoH.
// Separado para testar nesta maquina com pacote de exemplo.
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace dnsutil {

inline bool buildQuery(const std::string& host, uint16_t id, std::vector<unsigned char>& out) {
    out.clear();
    auto push16 = [&](uint16_t v) { out.push_back(v >> 8); out.push_back(v & 0xff); };
    push16(id); push16(0x0100); // RD
    push16(1); push16(0); push16(0); push16(0);
    size_t start = 0;
    while (start < host.size()) {
        size_t dot = host.find('.', start);
        std::string label = host.substr(start, dot == std::string::npos ? std::string::npos : dot - start);
        if (label.empty() || label.size() > 63) return false;
        out.push_back((unsigned char)label.size());
        out.insert(out.end(), label.begin(), label.end());
        if (dot == std::string::npos) break;
        start = dot + 1;
    }
    out.push_back(0);
    push16(1); // A
    push16(1); // IN
    return true;
}

inline bool skipName(const unsigned char* p, size_t n, size_t& off) {
    while (off < n) {
        unsigned char len = p[off];
        if (len == 0) { off += 1; return true; }
        if ((len & 0xC0) == 0xC0) { // ponteiro de compressao
            if (off + 2 > n) return false;
            off += 2; return true;
        }
        if (off + 1 + len > n) return false;
        off += 1 + len;
    }
    return false;
}

// Devolve o primeiro IPv4 (A) da resposta, ou "".
inline std::string parseResponseA(const unsigned char* p, size_t n, uint16_t expectId) {
    if (n < 12) return "";
    uint16_t id = (p[0] << 8) | p[1];
    if (id != expectId) return "";
    if (!(p[2] & 0x80)) return ""; // nao e resposta
    if ((p[3] & 0x0F) != 0) return ""; // rcode != 0
    uint16_t qd = (p[4] << 8) | p[5];
    uint16_t an = (p[6] << 8) | p[7];
    size_t off = 12;
    for (int i = 0; i < qd; i++) {
        if (!skipName(p, n, off) || off + 4 > n) return "";
        off += 4;
    }
    for (int i = 0; i < an; i++) {
        if (!skipName(p, n, off) || off + 10 > n) return "";
        uint16_t type = (p[off] << 8) | p[off + 1];
        uint16_t rdlen = (p[off + 8] << 8) | p[off + 9];
        off += 10;
        if (off + rdlen > n) return "";
        if (type == 1 && rdlen == 4) {
            char buf[16];
            snprintf(buf, sizeof(buf), "%u.%u.%u.%u", p[off], p[off + 1], p[off + 2], p[off + 3]);
            return buf;
        }
        off += rdlen; // CNAME etc.: segue para a proxima resposta
    }
    return "";
}

// DoH JSON (Cloudflare/Google): procura "type":1 ... "data":"a.b.c.d"
inline std::string parseDohJson(const std::string& body) {
    size_t pos = 0;
    while (true) {
        size_t t = body.find("\"type\"", pos);
        if (t == std::string::npos) return "";
        size_t colon = body.find(':', t);
        if (colon == std::string::npos) return "";
        long type = strtol(body.c_str() + colon + 1, nullptr, 10);
        size_t d = body.find("\"data\"", colon);
        if (d == std::string::npos) return "";
        size_t q1 = body.find('"', body.find(':', d) + 1);
        if (q1 == std::string::npos) return "";
        size_t q2 = body.find('"', q1 + 1);
        if (q2 == std::string::npos) return "";
        std::string data = body.substr(q1 + 1, q2 - q1 - 1);
        if (type == 1) {
            // valida formato IPv4 simples
            int parts = 0; bool ok = !data.empty();
            for (char c : data) { if (c == '.') parts++; else if (c < '0' || c > '9') ok = false; }
            if (ok && parts == 3) return data;
        }
        pos = q2 + 1;
    }
}

} // namespace dnsutil
