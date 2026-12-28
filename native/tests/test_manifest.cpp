// test_manifest.cpp — testes host do manifest_util.h (sem Switch/SDL).
// Compilar: g++ -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra
//   -I native/src native/tests/test_manifest.cpp -o /tmp/test_manifest
// Regressao v0.3.5: urlAllowed comparava sufixo de 25 chars (real: 26)
// e rejeitava toda URL valida; manifest real da 0.3.4 deve ACEITAR.
#include <cstdio>
#include <string>
#include "manifest_util.h"
#define CONTENT_TESTS_INCLUDED
#include "test_content.cpp"

using namespace manifestutil;
static int g_checks = 0, g_failures = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failures; \
  std::printf("FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

int main() {
    // Manifest do repositorio unificado publico (v0.9.5).
    const std::string real =
        "{\"buildDate\": \"2026-12-27\", \"changelog\": \"Nativo v0.9.5\", "
        "\"sha256\": \"4b2d846ad9400591b4fff21beef44ca423a375372dc14bcac28e16e4d87127b6\", "
        "\"sizeBytes\": 9642706, "
        "\"url\": \"https://github.com/tennuca-star/the-resistance-switch/releases/download/nativo-v0.9.5/the-resistance-nativo.nro\", "
        "\"version\": \"0.9.5\"}";
    std::string v = jsonString(real, "version");
    std::string url = jsonString(real, "url");
    std::string sha = jsonString(real, "sha256");
    long long size = jsonNumber(real, "sizeBytes");
    CHECK(v == "0.9.5");
    CHECK(size == 9642706);
    CHECK(sha.size() == 64);
    CHECK(urlAllowed(url));                       // o bug: era false
    CHECK(manifestRejectReason(v, size, sha, url, true).empty());

    // URLs invalidas devem rejeitar, com campo=url no motivo.
    const char* bad[] = {
        "https://github.com/outro/the-resistance-switch/releases/download/nativo-v0.9.5/the-resistance-nativo.nro",
        "http://github.com/tennuca-star/the-resistance-switch/releases/download/nativo-v0.9.5/the-resistance-nativo.nro",
        "https://github.com/tennuca-star/the-resistance-switch/releases/download/nativo-v0.9.5/outro.nro",
        "https://github.com/tennuca-star/the-resistance-switch/releases/download/../the-resistance-nativo.nro",
        "https://github.com/tennuca-star/the-resistance-switch-downloads/releases/download/nativo-v0.9.4/the-resistance-nativo.nro",
        "https://evil.example/the-resistance-nativo.nro",
        "",
    };
    for (const char* b : bad) {
        CHECK(!urlAllowed(b));
        CHECK(manifestRejectReason(v, size, sha, b, true).rfind("url=", 0) == 0);
    }

    // Cada campo invalido aponta o proprio campo.
    CHECK(manifestRejectReason("x", size, sha, url, true).rfind("versao=", 0) == 0);
    CHECK(manifestRejectReason("0.3", size, sha, url, true).rfind("versao=", 0) == 0);
    CHECK(manifestRejectReason(v, 10, sha, url, true).rfind("tamanho=", 0) == 0);
    CHECK(manifestRejectReason(v, 999LL*1024*1024, sha, url, true).rfind("tamanho=", 0) == 0);
    CHECK(manifestRejectReason(v, size, "abc", url, true).rfind("sha256", 0) == 0);
    CHECK(manifestRejectReason(v, size, std::string(64, 'z'), url, true).rfind("sha256", 0) == 0);
    // Sem checagem de URL (manifest via PC / meta local): aceita.
    CHECK(manifestRejectReason(v, size, sha, "http://192.168.0.19:48738/the-resistance-nativo.nro", false).empty());

    // Regressao v0.3.6: modelo A/B roda de jogo-a.atual / jogo-b.atual;
    // validRuntimeArgv0 deve aceitar .nro E .atual para nao travar a 2a atualizacao!
    CHECK(validRuntimeArgv0("sdmc:/switch/the-resistance-nativo.nro"));
    CHECK(validRuntimeArgv0("sdmc:/switch/the-resistance/jogo-a.atual"));
    CHECK(validRuntimeArgv0("sdmc:/switch/the-resistance/jogo-b.atual"));
    CHECK(!validRuntimeArgv0(""));
    CHECK(!validRuntimeArgv0("sdmc:/switch/../evil.nro"));
    CHECK(!validRuntimeArgv0("sdmc:/switch/outro.txt"));
    CHECK(!validRuntimeArgv0("https://evil.example/the-resistance-nativo.nro"));

    // Comparacao de versao: igual/menor/malformada NUNCA oferece update.
    CHECK(!versionGreater("0.9.4", "0.9.4"));   // o bug relatado
    CHECK(!versionGreater("0.9.3", "0.9.4"));
    CHECK(versionGreater("0.9.5", "0.9.4"));
    CHECK(versionGreater("0.9.9", "0.9.4"));    // salto de versao antiga
    CHECK(versionGreater("1.0.0", "0.9.9"));
    CHECK(!versionGreater("0.9.10", "0.10.0")); // numerico, nao texto
    CHECK(versionGreater("0.10.0", "0.9.10"));
    CHECK(!versionGreater("x", "0.9.4"));
    CHECK(!versionGreater("0.9.4", ""));
    CHECK(!versionGreater("0.9", "0.9.4"));
    CHECK(!versionGreater("0.9.4.1", "0.9.4"));


    // Versao estrita: sinal, espaco, gigante e vazio nunca passam.
    {
        int v[3] = {0, 0, 0};
        CHECK(parseVersion("0.10.0", v) && v[0] == 0 && v[1] == 10 && v[2] == 0);
        CHECK(!parseVersion("+1.0.0", v));
        CHECK(!parseVersion("-1.0.0", v));
        CHECK(!parseVersion(" 1.0.0", v));
        CHECK(!parseVersion("1.0.0 ", v));
        CHECK(!parseVersion("999999999999.0.0", v));  // sem overflow de sscanf
        CHECK(!parseVersion("1..0", v));
        CHECK(!parseVersion("", v));
        CHECK(!versionGreater("0.10.0", "0.10.0"));
        CHECK(versionGreater("10.0.0", "9.9.9"));
    }
    // URL: query/fragmento/barra invertida/espaco recusados (LAN idem:
    // http privado nao e URL de atualizacao valida).
    CHECK(!urlAllowed(url + "?token=1"));
    CHECK(!urlAllowed(url + "#x"));
    CHECK(!urlAllowed("https://github.com/tennuca-star/the-resistance-switch/releases/download//the-resistance-nativo.nro"));
    CHECK(!urlAllowed("http://192.168.0.19:48738/the-resistance-nativo.nro"));
    // Slots A/B e tentativas.
    CHECK(validSlotLetter("a") && validSlotLetter("b"));
    CHECK(!validSlotLetter("") && !validSlotLetter("c") && !validSlotLetter("principal"));
    CHECK(validPrevSlot("principal") && validPrevSlot("a"));
    CHECK(!validPrevSlot("x"));
    CHECK(inactiveSlotLetter("a") == "b");
    CHECK(inactiveSlotLetter("b") == "a");
    CHECK(inactiveSlotLetter("principal").empty());
    CHECK(inactiveSlotLetter("lixo").empty());
    CHECK(clampAttempts(-5) == 0);
    CHECK(clampAttempts(0) == 0);
    CHECK(clampAttempts(2) == 2);
    CHECK(clampAttempts(99) == 3);
    // Redacao de IP em log/painel.
    CHECK(redactIpv4("rede: ip=192.168.0.19 gateway=192.168.0.1 dns=8.8.8.8") ==
          "rede: ip=[ip] gateway=[ip] dns=[ip]");
    CHECK(redactIpv4("servidor em 10.0.0.5:48738 ok") == "servidor em [ip]:48738 ok");
    CHECK(redactIpv4("versao 0.10.0 tentativa 3") == "versao 0.10.0 tentativa 3");
    CHECK(redactIpv4("sem ip aqui") == "sem ip aqui");
    CHECK(redactIpv4("999.1.1.1 nao e ip") == "999.1.1.1 nao e ip");

    // --- v0.14.2: regressao homebrew (auditoria vs Sphaira/hb-appstore) ---
    // O deadlock v0.11-v0.14.0 era publishResult chamando a si mesma com o
    // mutex na mao. Trava estatica: o corpo de publishResult guarda o
    // resultado e NUNCA se chama; nifm nao e chamado (dialogo 2160-8007);
    // TLS verificado explicito + FAILONERROR presentes no curlCommon.
    {
        std::string src;
        const char* paths[2] = {"native/src/update_check.cpp",
                                "../native/src/update_check.cpp"};
        for (auto* path : paths) {
            FILE* f = std::fopen(path, "rb");
            if (!f) continue;
            char buf[8192]; size_t n;
            while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) src.append(buf, n);
            std::fclose(f);
            if (!src.empty()) break;
        }
        CHECK(!src.empty());
        size_t begin = src.find("static void publishResult");
        CHECK(begin != std::string::npos);
        if (begin != std::string::npos) {
            size_t end = src.find("\n}\n", begin);
            std::string body = src.substr(begin, end - begin);
            CHECK(body.find("g_result = r") != std::string::npos);
            CHECK(body.find("; publishResult(r)") == std::string::npos);
        }
        CHECK(src.find("nifmCreateRequest(") == std::string::npos);
        CHECK(src.find("nifmRequestSubmit(") == std::string::npos);
        CHECK(src.find("CURLOPT_SSL_VERIFYPEER, 1L") != std::string::npos);
        CHECK(src.find("CURLOPT_SSL_VERIFYHOST, 2L") != std::string::npos);
        CHECK(src.find("CURLOPT_FAILONERROR, 1L") != std::string::npos);
        CHECK(src.find("VERIFYPEER, 0") == std::string::npos);
    }
    // Modos de falha do download: corpo truncado/404/lixo nunca viram
    // "atualizacao valida" (parser rejeita, jogo mostra erro + retry).
    CHECK(jsonString("{\"version\": \"0.14", "version").empty() ||
          !versionGreater(jsonString("{\"version\": \"0.14", "version"), "0.14.1"));
    CHECK(!urlAllowed("https://github.com/tennuca-star/the-resistance-switch/releases/download/nativo-v0.14.2/outro.nro"));
    CHECK(!urlAllowed("http://github.com/tennuca-star/the-resistance-switch/releases/download/nativo-v0.14.2/the-resistance-nativo.nro"));


    int contentFailures = runContentTests();
    std::printf("test_manifest: %d verificacoes, %d falhas\n", g_checks, g_failures);
    return (g_failures || contentFailures) ? 1 : 0;
}
