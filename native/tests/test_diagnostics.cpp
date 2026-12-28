// test_diagnostics.cpp — testes host do diagnostics.h (sem Switch/SDL).
// Compilar: g++ -std=c++17 -fno-exceptions -fno-rtti -Wall -Wextra
//   -I native/src native/tests/test_diagnostics.cpp -o /tmp/test_diagnostics
// Garante: formato legivel, agregados corretos, rotacao com teto,
// checkpoint substituindo o bloco da mesma sessao e NENHUM dado pessoal
// (a API nem recebe nome/papel/voto — so contadores).
#include <cstdio>
#include <cstring>
#include <string>
#include "diagnostics.h"

using namespace diag;
static int g_checks = 0, g_failures = 0;
#define CHECK(cond) do { ++g_checks; if (!(cond)) { ++g_failures; \
  std::printf("FALHA %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while (0)

static std::string readFile(const char* path) {
    std::string out;
    if (FILE* f = std::fopen(path, "rb")) {
        char buf[4096]; size_t n;
        while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) out.append(buf, n);
        std::fclose(f);
    }
    return out;
}
static int countOccur(const std::string& hay, const char* needle) {
    int c = 0; size_t p = 0;
    while ((p = hay.find(needle, p)) != std::string::npos) { c++; p++; }
    return c;
}

int main() {
    const char* path = "/tmp/test-diagnostico.txt";
    std::remove(path);

    Diag d;
    d.begin("0.10.0", "2026-12-27 22:50", 1799999999ULL, true);
    // 120 frames a 60fps na Home + 60 na partida/votacao + 1 travadinha
    for (int i = 0; i < 120; i++) d.frame(1.0 / 60.0, SCR_INICIO, PH_NENHUMA);
    for (int i = 0; i < 60; i++) d.frame(1.0 / 60.0, SCR_PARTIDA, PH_VOTACAO);
    d.frame(0.080, SCR_PARTIDA, PH_VOTACAO);   // spike > 50ms
    d.frame(5.0, SCR_PARTIDA, PH_VOTACAO);     // sono: fora da media
    d.button(BTN_CONFIRMAR_AY); d.button(BTN_CONFIRMAR_AY);
    d.button(BTN_DPAD); d.button(999);         // invalido: ignorado
    d.event(EV_UPDATE_CHECK_OK); d.event(EV_UPDATE_OFFERED);
    d.event(EV_SAVE_OK); d.event(EV_LOAD_FAIL);
    d.modeChanged(false); d.modeChanged(false); // 1 troca real p/ portatil
    d.memUsedMiB = 90.5; d.memTotalMiB = 256.0; d.textCacheEntries = 321;

    CHECK(d.frames == 181);
    CHECK(d.spikes34 == 1 && d.spikes50 == 1 && d.pauses == 1);
    CHECK(d.fpsAvg() > 55.0 && d.fpsAvg() < 60.5);
    CHECK(d.screenVisits[SCR_INICIO] == 1 && d.screenVisits[SCR_PARTIDA] == 1);
    CHECK(d.phaseVisits[PH_VOTACAO] == 1);
    CHECK(d.buttons[BTN_CONFIRMAR_AY] == 2 && d.buttons[BTN_DPAD] == 1);
    CHECK(d.handheldSwitches == 1 && d.dockSwitches == 0 && !d.docked);
    CHECK(d.frameMsP95Approx() <= 17.0);

    char buf[6144];
    int len = d.format(buf, sizeof(buf), "em andamento (checkpoint)");
    std::string text(buf, size_t(len));
    CHECK(len > 500 && len < 6144);
    CHECK(text.find("Versao do jogo: 0.10.0") != std::string::npos);
    CHECK(text.find("[Desempenho]") != std::string::npos);
    CHECK(text.find("FPS medio:") != std::string::npos);
    CHECK(text.find("Travadinhas acima de 34 ms: 1") != std::string::npos);
    CHECK(text.find("Votacao: 1 visita(s)") != std::string::npos);
    CHECK(text.find("A/Y (confirmar, juntos de proposito): 2") != std::string::npos);
    CHECK(text.find("versao nova oferecida: 1") != std::string::npos);
    CHECK(text.find("falhas ao carregar: 1") != std::string::npos);
    CHECK(text.find("90.5 MiB") != std::string::npos);
    // Privacidade: o relatorio nao tem onde guardar dado da partida.
    CHECK(text.find("papel de") == std::string::npos);
    CHECK(text.find("votou") == std::string::npos);

    // Checkpoint 2x na mesma sessao: um bloco so, atualizado.
    CHECK(d.writeToFile(path, "em andamento (checkpoint)"));
    d.frame(1.0 / 60.0, SCR_PARTIDA, PH_VOTACAO);
    CHECK(d.writeToFile(path, "sessao encerrada normalmente"));
    std::string file = readFile(path);
    CHECK(countOccur(file, kBlockMarker) == 1);
    CHECK(file.find("sessao encerrada normalmente") != std::string::npos);
    CHECK(file.find("182 quadros") != std::string::npos);

    // Sessao nova anexa; rotacao mantem o arquivo sob o teto.
    for (int s = 0; s < 140; s++) {
        Diag e;
        e.begin("0.10.0", "2026-12-28 10:00", 1800000000ULL + s, false);
        for (int i = 0; i < 600; i++) e.frame(1.0 / 60.0, SCR_PARTIDA, PH_EXECUCAO);
        CHECK(e.writeToFile(path, "sessao encerrada normalmente"));
    }
    file = readFile(path);
    CHECK(file.size() <= kMaxFileBytes);
    CHECK(countOccur(file, kBlockMarker) >= 2);          // historico mantido
    CHECK(file.find("1800000139") != std::string::npos); // sessao mais nova fica
    CHECK(file.find("1799999999") == std::string::npos); // mais antiga rotacionou
    std::remove(path);

    // Sem begin(), nada e gravado nem contado.
    Diag off;
    off.frame(1.0 / 60.0, SCR_INICIO, PH_NENHUMA);
    off.button(BTN_B); off.event(EV_SAVE_OK);
    CHECK(off.frames == 0 && !off.writeToFile(path, "x"));

    std::printf("diagnostics: %d verificacoes, %d falhas\n", g_checks, g_failures);
    return g_failures ? 1 : 0;
}
