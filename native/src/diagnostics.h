// diagnostics.h — Diagnostico LOCAL e ANONIMO da sessao (v0.10.0).
//
// O que e: um resumo agregado da sessao (desempenho, tempo por tela/fase,
// contagem de botoes, resultado de atualizacao/salvar/carregar, memoria)
// gravado num TXT no cartao SD: sdmc:/switch/the-resistance-diagnostico.txt
//
// Privacidade (regra dura, nao afrouxar):
//  - NUNCA grava nome de jogador, papel, voto, carta de missao, segredo,
//    placar da partida, ID de rede/conta, IP, serial ou caminho pessoal.
//  - So totais agregados da sessao inteira, sem ordem nem horario de cada
//    acao: nao da para reconstruir o que aconteceu numa partida.
//  - (A) e (Y) sao contados JUNTOS de proposito: separados, o total da
//    sessao poderia sugerir quantas aprovacoes houve na mesa.
//  - Nada sai do aparelho: sem rede, sem upload, sem token. O arquivo so
//    existe para o dono ler/enviar se ele quiser investigar um problema.
//
// Custo: frame() e so aritmetica em arrays fixos (zero alocacao, zero
// escrita em arquivo por frame). A escrita acontece na saida e num
// checkpoint periodico (main.cpp, a cada ~60s), reescrevendo o bloco da
// sessao atual. Teto ~112KB: blocos antigos sao descartados (rotacao),
// sempre mantendo as sessoes mais recentes.
//
// Sem SDL/libnx de proposito: compila e e testado no host
// (native/tests/test_diagnostics.cpp).
#pragma once
#include <cstdio>
#include <cstring>
#include <unistd.h>
#include <string>

namespace diag {

// Telas (indices estaveis; nomes genericos, nada de partida).
enum ScreenId {
    SCR_INICIO = 0, SCR_REGRAS, SCR_PREPARACAO, SCR_PARTIDA,
    SCR_REDE, SCR_TESTE_CONTROLES, SCR_ABERTURA, SCR_COUNT
};
// Fases da partida na MESMA ordem de game::Phase (game_core.h) + nenhuma.
enum PhaseId {
    PH_TITULO = 0, PH_PREPARACAO, PH_PAPEL, PH_PROPOSTA, PH_VOTACAO,
    PH_EXECUCAO, PH_REVELACAO, PH_TIRO_FINAL, PH_FIM, PH_NENHUMA, PH_COUNT
};
// Botoes agregados. A/Y juntos (ver privacidade acima); D-Pad e analogicos
// tambem agrupados (direcao nao interessa para diagnostico).
enum ButtonId {
    BTN_CONFIRMAR_AY = 0, BTN_B, BTN_X, BTN_L, BTN_R, BTN_ZL, BTN_ZR,
    BTN_MAIS, BTN_MENOS, BTN_DPAD, BTN_ANALOGICO, BTN_TOQUE, BTN_OUTRO,
    BTN_COUNT
};
enum EventId {
    EV_UPDATE_CHECK_OK = 0,   // manifest lido (com ou sem versao nova)
    EV_UPDATE_CHECK_FAIL,     // nao conseguiu verificar
    EV_UPDATE_OFFERED,        // versao nova oferecida
    EV_DOWNLOAD_OK,
    EV_DOWNLOAD_FAIL,
    EV_DOWNLOAD_CANCEL,
    EV_INSTALL_OK,
    EV_INSTALL_FAIL,
    EV_SAVE_OK,
    EV_SAVE_FAIL,
    EV_LOAD_OK,
    EV_LOAD_FAIL,             // arquivo existia mas nao abriu/validou
    EV_COUNT
};

inline const char* screenName(int i) {
    static const char* kNames[SCR_COUNT] = {
        "Inicio (Home)", "Regras / Papeis / Controles / Configuracoes",
        "Preparacao da partida", "Partida", "Rede / Atualizacao",
        "Teste de controles", "Abertura (intro)"
    };
    return (i >= 0 && i < SCR_COUNT) ? kNames[i] : "?";
}
inline const char* phaseName(int i) {
    static const char* kNames[PH_COUNT] = {
        "Titulo", "Preparacao", "Ver o papel", "Propor equipe", "Votacao",
        "Missao (cartas secretas)", "Revelar cartas", "Tiro final",
        "Fim de jogo", "Fora de partida"
    };
    return (i >= 0 && i < PH_COUNT) ? kNames[i] : "?";
}
inline const char* buttonName(int i) {
    static const char* kNames[BTN_COUNT] = {
        "A/Y (confirmar, juntos de proposito)", "B (voltar)", "X (dossie)",
        "L", "R", "ZL", "ZR", "+ (mais)", "- (menos)", "D-Pad (direcoes)",
        "Analogicos (direcoes/clique)", "Toque na tela", "Outros"
    };
    return (i >= 0 && i < BTN_COUNT) ? kNames[i] : "?";
}

// Teto do arquivo: acima disso os blocos de sessao mais antigos saem.
static const size_t kMaxFileBytes = 112 * 1024;
// Marcador de inicio de bloco (a rotacao procura por ele).
static const char* kBlockMarker = "=== Sessao ";

struct Diag {
    bool started = false;
    char version[24] = {0};
    char startedAt[32] = {0};       // "2026-12-27 22:50" (relogio do aparelho)
    unsigned long long sessionId = 0; // epoch do inicio; so p/ achar o bloco
    bool docked = false;
    long dockSwitches = 0, handheldSwitches = 0;

    double elapsed = 0.0;           // segundos de sessao (soma dos dt validos)
    long frames = 0;
    double frameTimeSum = 0.0;      // soma dos dt validos (<= 1s)
    double frameTimeMin = 0.0, frameTimeMax = 0.0;
    long spikes34 = 0;              // frames acima de 34ms (perdeu 2 quadros)
    long spikes50 = 0;              // frames acima de 50ms
    long pauses = 0;                // dt > 1s (suspensao/sono; fora das medias)
    // Histograma de tempo de frame (ms): <=8, <=12, <=17, <=25, <=34, <=50, <=100, >100
    long hist[8] = {0};

    double screenTime[SCR_COUNT] = {0};
    long screenVisits[SCR_COUNT] = {0};
    double phaseTime[PH_COUNT] = {0};
    long phaseVisits[PH_COUNT] = {0};
    int curScreen = -1, curPhase = -1;

    long buttons[BTN_COUNT] = {0};
    long events[EV_COUNT] = {0};

    // Medidores amostrados no checkpoint/saida (quem chama preenche).
    double memUsedMiB = -1.0, memTotalMiB = -1.0;
    long textCacheEntries = -1;

    void begin(const char* ver, const char* startedAtStr,
               unsigned long long sessionEpoch, bool isDocked) {
        *this = Diag();
        started = true;
        std::snprintf(version, sizeof(version), "%s", ver ? ver : "?");
        std::snprintf(startedAt, sizeof(startedAt), "%s",
                      startedAtStr ? startedAtStr : "?");
        sessionId = sessionEpoch;
        docked = isDocked;
    }

    // Chamado 1x por frame com o dt BRUTO (sem clamp). So aritmetica.
    void frame(double dt, int screen, int phase) {
        if (!started) return;
        if (screen < 0 || screen >= SCR_COUNT) screen = SCR_INICIO;
        if (phase < 0 || phase >= PH_COUNT) phase = PH_NENHUMA;
        if (screen != curScreen) { curScreen = screen; screenVisits[screen]++; }
        if (phase != curPhase) { curPhase = phase; phaseVisits[phase]++; }
        if (dt <= 0.0) return;
        if (dt > 1.0) { pauses++; return; } // sono/suspensao nao e lentidao
        elapsed += dt;
        frames++;
        frameTimeSum += dt;
        if (frameTimeMin == 0.0 || dt < frameTimeMin) frameTimeMin = dt;
        if (dt > frameTimeMax) frameTimeMax = dt;
        double ms = dt * 1000.0;
        if (ms > 34.0) spikes34++;
        if (ms > 50.0) spikes50++;
        int b = ms <= 8 ? 0 : ms <= 12 ? 1 : ms <= 17 ? 2 : ms <= 25 ? 3
              : ms <= 34 ? 4 : ms <= 50 ? 5 : ms <= 100 ? 6 : 7;
        hist[b]++;
        screenTime[screen] += dt;
        phaseTime[phase] += dt;
    }

    void button(int id) {
        if (started && id >= 0 && id < BTN_COUNT) buttons[id]++;
    }
    void event(int id) {
        if (started && id >= 0 && id < EV_COUNT) events[id]++;
    }
    void modeChanged(bool isDocked) {
        if (!started || isDocked == docked) return;
        docked = isDocked;
        if (isDocked) dockSwitches++; else handheldSwitches++;
    }

    double fpsAvg() const {
        return frameTimeSum > 0.0 ? double(frames) / frameTimeSum : 0.0;
    }
    double frameMsAvg() const {
        return frames > 0 ? frameTimeSum * 1000.0 / double(frames) : 0.0;
    }
    // Percentil aproximado pelo histograma (teto da faixa, em ms).
    double frameMsP95Approx() const {
        if (frames == 0) return 0.0;
        static const double kCeil[8] = {8, 12, 17, 25, 34, 50, 100, 100};
        long need = long(double(frames) * 0.95);
        long acc = 0;
        for (int i = 0; i < 8; i++) {
            acc += hist[i];
            if (acc >= need) return kCeil[i];
        }
        return 100.0;
    }

    // Bloco de texto da sessao (PT, legivel). Retorna bytes escritos.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-security" // fmt e sempre literal interno
    int format(char* out, size_t cap, const char* endReason) const {
        if (!out || cap == 0) return 0;
        size_t used = 0;
        auto add = [&](const char* fmt, auto... args) {
            if (used >= cap) return;
            int n = std::snprintf(out + used, cap - used, fmt, args...);
            if (n > 0) used += size_t(n) < cap - used ? size_t(n) : cap - used;
        };
        auto dur = [](double sec, char* buf, size_t n) {
            long s = long(sec + 0.5);
            if (s >= 3600) std::snprintf(buf, n, "%ldh%02ldmin", s / 3600, (s % 3600) / 60);
            else if (s >= 60) std::snprintf(buf, n, "%ldmin%02lds", s / 60, s % 60);
            else std::snprintf(buf, n, "%lds", s);
        };
        char dbuf[32];
        add("%s%llu ===\n", kBlockMarker, sessionId);
        add("The Resistance - diagnostico local (anonimo, so totais da sessao)\n");
        add("Nao contem nomes, papeis, votos, cartas nem dados de rede/conta.\n");
        add("Arquivo so no seu cartao SD; nada e enviado para a internet.\n\n");
        add("[Sessao]\n");
        add("Versao do jogo: %s\n", version);
        add("Inicio: %s\n", startedAt);
        dur(elapsed, dbuf, sizeof(dbuf));
        add("Duracao registrada: %s (%ld quadros)\n", dbuf, frames);
        add("Modo: %s (trocas p/ TV: %ld, p/ portatil: %ld)\n",
            docked ? "TV (dock)" : "Portatil", dockSwitches, handheldSwitches);
        add("Estado ao gravar: %s\n\n", endReason ? endReason : "em andamento");
        add("[Desempenho]\n");
        if (frames > 0) {
            add("FPS medio: %.1f | tempo medio por quadro: %.2f ms\n",
                fpsAvg(), frameMsAvg());
            add("Quadro mais rapido: %.2f ms | mais lento: %.1f ms | p95 aprox.: ate %.0f ms\n",
                frameTimeMin * 1000.0, frameTimeMax * 1000.0, frameMsP95Approx());
            add("Travadinhas acima de 34 ms: %ld | acima de 50 ms: %ld\n",
                spikes34, spikes50);
            add("Pausas longas (sono/suspensao, fora da media): %ld\n", pauses);
            add("Quadros por faixa (ms): <=8:%ld 9-12:%ld 13-17:%ld 18-25:%ld "
                "26-34:%ld 35-50:%ld 51-100:%ld >100:%ld\n",
                hist[0], hist[1], hist[2], hist[3], hist[4], hist[5], hist[6], hist[7]);
        } else {
            add("Sem quadros registrados ainda.\n");
        }
        if (memUsedMiB >= 0)
            add("Memoria do jogo: %.1f MiB usados de %.1f MiB\n", memUsedMiB, memTotalMiB);
        if (textCacheEntries >= 0)
            add("Textos em cache na GPU: %ld\n", textCacheEntries);
        add("\n[Tempo por tela] (visitas / tempo)\n");
        for (int i = 0; i < SCR_COUNT; i++) {
            if (screenVisits[i] == 0 && screenTime[i] <= 0.0) continue;
            dur(screenTime[i], dbuf, sizeof(dbuf));
            add("- %s: %ld visita(s), %s\n", screenName(i), screenVisits[i], dbuf);
        }
        add("\n[Tempo por fase da partida] (visitas / tempo, sem nenhum detalhe da partida)\n");
        for (int i = 0; i < PH_COUNT; i++) {
            if (phaseVisits[i] == 0 && phaseTime[i] <= 0.0) continue;
            dur(phaseTime[i], dbuf, sizeof(dbuf));
            add("- %s: %ld visita(s), %s\n", phaseName(i), phaseVisits[i], dbuf);
        }
        add("\n[Botoes apertados] (totais da sessao, sem ordem)\n");
        for (int i = 0; i < BTN_COUNT; i++)
            if (buttons[i] > 0) add("- %s: %ld\n", buttonName(i), buttons[i]);
        add("\n[Atualizacao]\n");
        add("- Verificacoes ok: %ld | falhas ao verificar: %ld | versao nova oferecida: %ld\n",
            events[EV_UPDATE_CHECK_OK], events[EV_UPDATE_CHECK_FAIL],
            events[EV_UPDATE_OFFERED]);
        add("- Downloads ok: %ld | falhas: %ld | cancelados: %ld\n",
            events[EV_DOWNLOAD_OK], events[EV_DOWNLOAD_FAIL],
            events[EV_DOWNLOAD_CANCEL]);
        add("- Instalacoes ok: %ld | falhas: %ld\n",
            events[EV_INSTALL_OK], events[EV_INSTALL_FAIL]);
        add("\n[Salvar / carregar]\n");
        add("- Salvamentos ok: %ld | falhas ao salvar: %ld\n",
            events[EV_SAVE_OK], events[EV_SAVE_FAIL]);
        add("- Carregamentos ok: %ld | falhas ao carregar: %ld\n",
            events[EV_LOAD_OK], events[EV_LOAD_FAIL]);
        add("\n");
        return int(used);
    }
#pragma GCC diagnostic pop

    // Grava o bloco desta sessao no arquivo, substituindo o bloco anterior
    // da MESMA sessao (checkpoint) e descartando sessoes antigas se passar
    // do teto. Escrita via arquivo temporario + rename (nunca corrompe o
    // que ja estava la se faltar energia no meio).
    bool writeToFile(const char* path, const char* endReason) const {
        if (!started || !path) return false;
        char block[6144];
        int blockLen = format(block, sizeof(block), endReason);
        if (blockLen <= 0) return false;

        std::string old;
        if (FILE* f = std::fopen(path, "rb")) {
            char buf[8192];
            size_t n;
            // Teto duro de leitura: arquivo adulterado gigante nao entra
            // inteiro na memoria (so o que a rotacao manteria).
            while (old.size() < kMaxFileBytes &&
                   (n = std::fread(buf, 1,
                                   sizeof(buf) < kMaxFileBytes - old.size()
                                       ? sizeof(buf)
                                       : kMaxFileBytes - old.size(),
                                   f)) > 0)
                old.append(buf, n);
            std::fclose(f);
        }
        // Remove o bloco anterior desta sessao, se existir.
        char marker[64];
        std::snprintf(marker, sizeof(marker), "%s%llu ===", kBlockMarker, sessionId);
        size_t pos = old.find(marker);
        if (pos != std::string::npos) {
            size_t next = old.find(kBlockMarker, pos + 1);
            old.erase(pos, next == std::string::npos ? std::string::npos : next - pos);
        }
        std::string content = old + std::string(block, size_t(blockLen));
        // Rotacao: descarta blocos mais antigos ate caber no teto.
        while (content.size() > kMaxFileBytes) {
            size_t first = content.find(kBlockMarker);
            size_t second = first == std::string::npos
                ? std::string::npos : content.find(kBlockMarker, first + 1);
            if (second == std::string::npos) break; // so resta esta sessao
            content.erase(0, second);
        }
        std::string tmp = std::string(path) + ".tmp";
        FILE* f = std::fopen(tmp.c_str(), "wb");
        if (!f) return false;
        bool ok = std::fwrite(content.data(), 1, content.size(), f) == content.size();
        if (std::fflush(f) != 0) ok = false;
        if (ok && fsync(fileno(f)) != 0) ok = false;
        if (std::fclose(f) != 0) ok = false;
        if (!ok) { std::remove(tmp.c_str()); return false; }
        if (std::rename(tmp.c_str(), path) == 0) return true;
        std::remove(path);  // FAT pode recusar rename sobre destino existente
        return std::rename(tmp.c_str(), path) == 0;
    }
};

} // namespace diag
