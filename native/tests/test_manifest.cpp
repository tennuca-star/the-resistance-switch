// test_manifest.cpp — testes host do manifest_util.h (sem Switch/SDL).
// Compilar: g++ -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra
//   -I native/src native/tests/test_manifest.cpp -o /tmp/test_manifest
// Regressao v0.3.5: urlAllowed comparava sufixo de 25 chars (real: 26)
// e rejeitava toda URL valida; manifest real da 0.3.4 deve ACEITAR.
#include <cstdio>
#include <string>
#include "manifest_util.h"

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

    std::printf("test_manifest: %d verificacoes, %d falhas\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
