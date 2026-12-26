// The Resistance — App NATIVO para Nintendo Switch OLED (libnx + SDL2).
// Arquitetura modular (v0.5.0):
//  - ui_gfx.h     : motor gráfico 60fps (temas OLED, fontes, formas, FX, sprites, botões)
//  - vibration.h  : HD Rumble individual para até 8 controles + Handheld
//  - sound_fx.h   : sintetizador PCM nativo via SDL2 Audio
//  - game_core.h  : regras puras, IA/bots e serialização (testável no host)
//  - update_check : atualizador A/B seguro + rede pura sem nifmCreateRequest
#include <switch.h>
#include <SDL2/SDL.h>
#include <cstdio>
#include <cstring>
#include <cmath>
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <sys/stat.h>
#include <unistd.h>
#include <malloc.h>
#include <pthread.h>
#include <atomic>
#include <random>
#include <algorithm>

// Heap limitado a 256MiB para manter sobra confortável para GPU/socket no Switch.
extern "C" { size_t __nx_heap_size = 256 * 1024 * 1024; }

#include "update_check.h"
#include "game_core.h"
#include "sound_fx.h"
#include "ui_gfx.h"
#include "vibration.h"

static const char* kVersion = "0.6.0";
static SoundEngine g_sfx;
static Vibration g_vib;

// Touch opcional no modo portátil (hit-test reverso, nunca fura segurar A)
enum HitKind {
    HIT_BLOCK = 0, HIT_TITLE_ITEM, HIT_RULES_TAB, HIT_CONFIG_ITEM,
    HIT_SETUP_ITEM, HIT_SETUP_TAB, HIT_SETUP_START, HIT_GRID_CARD, HIT_PAUSE_ITEM,
    HIT_MODAL_A, HIT_MODAL_B, HIT_BACK, HIT_ADVANCE, HIT_HISTORY,
};
struct TouchHit { int x, y, w, h; int kind; int arg; };
static std::vector<TouchHit> g_hits;
static void addHit(int x, int y, int w, int h, int kind, int arg = 0) {
    g_hits.push_back({x, y, w, h, kind, arg});
}
static inline void drawPanelShell(const std::string& title, const std::string& sub) {
    drawPanelShell(title, sub, kVersion);
}

// ---------- log e telemetria de memória ----------
static FILE* g_log = nullptr;
static u64 g_bootTick = 0;
static double elapsedSec() { return double(armGetSystemTick() - g_bootTick) / armGetSystemTickFreq(); }
static void logLine(const std::string& s) {
    if (!g_log) return;
    fprintf(g_log, "[t=%.2fs] %s\n", elapsedSec(), s.c_str());
    fflush(g_log);
    fsync(fileno(g_log));
}
static double memUsedMiB() { return mallinfo().uordblks / 1048576.0; }
static double memTotalMiB() {
    u64 v = 0;
    if (R_SUCCEEDED(svcGetInfo(&v, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0)))
        return v / 1048576.0;
    return -1;
}

// ---------- estado da UI ----------
enum Screen { SCR_TITLE, SCR_RULES, SCR_SETUP, SCR_GAME, SCR_NET };
static Screen g_screen = SCR_TITLE;
static int g_titleFocus = 0;
static int g_rulesTab = 0;            // 0 regras, 1 papéis, 2 controles, 3 config
static int g_setupTab = 0;            // 0 modo & papéis, 1 primos, 2 sala & config
static int g_configFocus = 0;
static long g_clicks = 0;
static bool g_rumble = true;
static int g_controlMode = 0;         // 0 1 controle, 1 multi, 2 duplas
static int g_themeIdx = 0;            // 0 OLED, 1 Ano Novo, 2 Natal, 3 Neon
static int g_timerOption = 0;         // 0 Desligado, 1 2min, 2 3min, 3 5min
static int g_voteStyle = 0;           // 0 Na Sala (joinha ao vivo), 1 Secreta (passa controle)
static const char* kTimerLabels[4] = {"Desligado", "2 min", "3 min", "5 min"};
static const char* kVoteStyleLabels[2] = {"Na sala (joinha ao vivo)", "Secreta (passar controle)"};
static int timerSecondsForOption(int opt) {
    if (opt == 1) return 120;
    if (opt == 2) return 180;
    if (opt == 3) return 300;
    return 0;
}
static double g_timerRem = 0.0;
static bool g_timerPaused = false;
static int g_timerLastBeep = -1;
static int g_shuffleLastSound = -1;
static int g_roomVoteCountBeep = -1;
static bool g_roomVoteReady = false;  // true após contagem 3..2..1..VOTEM!
static bool g_updateModal = false, g_updateAnswered = false;
static std::string g_remoteVersion, g_toast, g_argv0;
static UpdateResult g_updateInfo;
static bool g_downloading = false, g_updateDone = false;
static bool g_updateFailed = false; static std::string g_updateFailStep, g_updateFailDetail;
static double g_updateDoneAt = 0;
static bool g_pendingModal = false; static std::string g_pendingVersion;
static std::atomic<bool> g_installing{false}, g_installDone{false}, g_installOk{false};
static std::string g_installDetail, g_installVersion;
static double g_installStart = 0; static bool g_installTimedOut = false;
static void* installThread(void*) {
    std::string pv, pd;
    bool ok = updateInstallPending(g_argv0, pv, pd);
    g_installVersion = pv; g_installDetail = pd; g_installOk = ok; g_installDone = true;
    return nullptr;
}
static DownloadStatus g_dlStatus;
static double g_toastUntil = 0;
static void toast(const std::string& s, double secs = 4) { g_toast = s; g_toastUntil = elapsedSec() + secs; }

// ---------- partida ----------
static std::mt19937 g_rng;
static game::GameState g_game;
static bool g_hasGame = false;
static bool g_hasSave = false;
static bool g_sel[18] = {1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0};
static bool g_botFlag[18] = {};
static int g_setupFocus = 0;          // 0..17 elenco, 18 modo, 19..22 papéis, 23 começar
static game::Mode g_setupMode = game::Mode::Complete;
static game::RoleOptions g_setupOpts;
// fluxo na partida
static bool g_revealShown = false; static int g_revealVibratedFor = -1;
static double g_revealHold = 0.0; static bool g_revealHoldLocked = false;
static bool g_nightActive = false; static int g_nightStep = 0;
static std::vector<game::NarrationStep> g_nightSteps;
static int g_gridFocus = 0;
static std::vector<int> g_voteQueue; static int g_voteCursor = 0; static bool g_voteCurtain = true;
static std::vector<int> g_missionQueueUi; static int g_missionCursorUi = 0; static bool g_missionCurtain = true;
static bool g_missionSwapped = false;
static int g_missionChoice = -1;
static int g_missionRevealLastShown = 0;
static bool g_historyOpen = false; static int g_historyPage = 0;
static double g_botTimer = 0; static bool g_botActed = false;
static bool g_paused = false; static int g_pauseFocus = 0;
static double g_phaseStart = 0;

static const char* kSavePath = "sdmc:/switch/the-resistance/partida-salva.txt";
static const char* kConfigPath = "sdmc:/switch/the-resistance/configuracoes.txt";
static void loadConfig() {
    FILE* f = fopen(kConfigPath, "rb"); if (!f) return;
    int r = 1, c = 0, th = 0, tm = 0, vs = 0;
    int got = fscanf(f, "%d %d %d %d %d", &r, &c, &th, &tm, &vs);
    if (got >= 1) {
        g_rumble = r != 0;
        if (got >= 2 && c >= 0 && c <= 2) g_controlMode = c;
        if (got >= 3 && th >= 0 && th <= 3) g_themeIdx = th;
        if (got >= 4 && tm >= 0 && tm <= 3) g_timerOption = tm;
        if (got >= 5 && vs >= 0 && vs <= 1) g_voteStyle = vs;
    }
    fclose(f);
    applyTheme(g_themeIdx);
}
static void saveConfig() {
    std::string tmp = std::string(kConfigPath) + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w"); if (!f) return;
    fprintf(f, "%d %d %d %d %d\n", g_rumble ? 1 : 0, g_controlMode, g_themeIdx, g_timerOption, g_voteStyle);
    fflush(f); fsync(fileno(f)); fclose(f);
    remove(kConfigPath); rename(tmp.c_str(), kConfigPath);
}
static void autoSave() {
    if (!g_hasGame || g_game.phase == game::Phase::GameOver) return;
    FILE* f = fopen(kSavePath, "w");
    if (!f) return;
    std::string s = game::serialize(g_game);
    fwrite(s.data(), 1, s.size(), f); fflush(f); fsync(fileno(f)); fclose(f);
    g_hasSave = true;
}
static void clearSave() { remove(kSavePath); g_hasSave = false; }
static bool loadSave() {
    FILE* f = fopen(kSavePath, "rb");
    if (!f) return false;
    std::string s; char buf[4096]; size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) s.append(buf, n);
    fclose(f);
    game::GameState st;
    if (!game::deserialize(s, st)) return false;
    g_game = st; g_hasGame = true;
    g_setupMode = st.mode; g_setupOpts = st.roleOptions;
    return true;
}
static int selectedCount() { int c = 0; for (bool b : g_sel) if (b) c++; return c; }
static void startNewMatch() {
    std::vector<int> fam; std::vector<bool> bots;
    for (int i = 0; i < 18; i++) if (g_sel[i]) { fam.push_back(i); bots.push_back(g_botFlag[i]); }
    g_game = game::GameState();
    g_game.mode = g_setupMode; g_game.roleOptions = g_setupOpts;
    g_game.players = game::makePlayers(fam, bots);
    if (!game::startMatch(g_game, g_rng)) { toast("Não consegui começar. Confira o elenco (5 a 10)."); return; }
    g_hasGame = true; g_revealShown = false; g_revealVibratedFor = -1;
    g_nightActive = false; g_botActed = false; g_paused = false;
    g_screen = SCR_GAME; g_phaseStart = elapsedSec();
    autoSave();
    logLine("partida: comecou jogadores=" + std::to_string(g_game.players.size()));
}
static VibPattern patternForRole(game::Role r) {
    using namespace game;
    if (r == Role::Resistance) return VibPattern::Short;
    if (r == Role::Spy) return VibPattern::LongStrong;
    return VibPattern::Double;
}
static void vibrateForPlayer(int seat, VibPattern p) {
    if (g_controlMode == 1) g_vib.pulse(seat, p);
    else if (g_controlMode == 2) g_vib.pulse(seat / 2, p, seat % 2);
    else g_vib.pulse(0, p);
}
static Color roleColor(game::Role r) {
    const char* c = game::roleMeta(r).color;
    unsigned v = 0; sscanf(c + 1, "%x", &v); return hex(v);
}
static bool wasInLastFailedMission(int playerId) {
    for (int m = 4; m >= 0; m--) {
        const auto& mr = g_game.missionResults[m];
        if (mr.completed && mr.outcome == game::Faction::Spy) {
            return std::find(mr.teamIds.begin(), mr.teamIds.end(), playerId) != mr.teamIds.end();
        }
    }
    return false;
}

static void drawScoreBar(double t = 0.0) {
    // v0.3.6 HUD estilo v1.1.7: placar Azul x Vermelho, 5 medalhoes grandes
    // conectados por linha, tag 2 SABOTAGENS na M4 (7-10p) e trilha 1/5..5/5.
    const int hx = 64, hy = 42, hw = 1152, hh = 98;
    roundedRect(hx, hy, hw, hh, 14, C_HEADER, C_BORDER, 2);

    // Placar Resistencia (esquerda)
    roundedRect(hx + 14, hy + 14, 210, 70, 12, C_RES_DEEP, C_RES, 2);
    drawSprite("resistance_shield", hx + 24, hy + 27, 44);
    drawText(g_fontBodyBold, "RESISTÊNCIA", 14, C_CMD, hx + 76, hy + 34);
    drawText(g_fontDisplay, std::to_string(g_game.resistanceScore) + " / 3", 28, C_TEXT, hx + 76, hy + 62);

    // Placar Espioes (direita)
    roundedRect(hx + hw - 224, hy + 14, 210, 70, 12, C_SPY_DEEP, C_SPY, 2);
    drawSprite("spy_mask", hx + hw - 68, hy + 27, 44);
    drawText(g_fontBodyBold, "ESPIÕES", 14, hex(0xFCA5A5), hx + hw - 80, hy + 34, 2);
    drawText(g_fontDisplay, std::to_string(g_game.spyScore) + " / 3", 28, C_TEXT, hx + hw - 80, hy + 62, 2);

    // 5 Medalhoes de Missao no centro (y = 77)
    const int cy = hy + 36;
    const int spacing = 104;
    const int startX = W / 2 - 2 * spacing;
    setColor(C_BORDER);
    SDL_Rect line{startX + g_shakeOx, cy - 2 + g_shakeOy, 4 * spacing, 4};
    SDL_RenderFillRect(g_ren, &line);

    int nPlayers = std::max(5, int(g_game.players.size()));
    for (int i = 0; i < 5; i++) {
        int mx = startX + i * spacing;
        auto& r = g_game.missionResults[i];
        bool cur = i == g_game.missionIndex && g_game.phase != game::Phase::GameOver;
        game::MissionConfig mc; game::missionConfig(nPlayers, i, mc);

        if (mc.failsRequired > 1) {
            roundedRect(mx - 44, hy + 2, 88, 16, 6, hex(0x451A03), C_AMBER, 1);
            drawText(g_fontBodyBold, "2 SABOT.", 10, C_FOCUS, mx, hy + 10, 1);
        }

        if (cur) {
            double pulse = 0.70 + 0.30 * sin(t * 4.0);
            Color glow = C_FOCUS; glow.a = Uint8(160 * pulse);
            strokeCircle(mx, cy, 27, 4, glow);
        }
        Color fill = !r.completed ? C_CARD : (r.outcome == game::Faction::Resistance ? C_RES : C_SPY);
        Color rim = cur ? C_FOCUS : (!r.completed ? C_LINE : (r.outcome == game::Faction::Resistance ? C_CMD : hex(0xFCA5A5)));
        fillCircle(mx, cy, 23, rim);
        fillCircle(mx, cy, 20, fill);
        drawText(g_fontDisplay, std::to_string(mc.teamSize), 22,
                 r.completed ? C_DARK : (cur ? C_FOCUS : C_TEXT), mx + g_shakeOx, cy + 1 + g_shakeOy, 1);
    }

    // Trilha de Rejeicoes (1..5) abaixo dos medalhoes
    const int ry = hy + 78;
    drawText(g_fontBodyBold, "REJEIÇÕES:", 14, C_TEXT2, W / 2 - 196, ry, 2);
    for (int k = 0; k < 5; k++) {
        int rx = W / 2 - 172 + k * 72;
        bool active = k < g_game.consecutiveRejections;
        bool fifth = k == 4;
        Color fill = active ? C_SPY : (fifth ? hex(0x2A0E16) : C_CARD);
        Color border = active ? hex(0xFCA5A5) : (fifth ? C_SPY : C_LINE);
        roundedRect(rx, ry - 11, 60, 22, 10, fill, border, active || fifth ? 2 : 1);
        std::string lbl = fifth ? "5/5!" : (std::to_string(k + 1) + "/5");
        drawText(g_fontBodyBold, lbl, 13, active ? C_DARK : (fifth ? C_SPY : C_MUTED), rx + 30, ry + 1, 1);
    }
}

// ---------- HOME: cards VERTICAIS lado a lado com motion elástico (v0.6.0) ----------
struct HomeItem { std::string label; std::string sub; std::string sprite; Color accent; Color headerBg; int action; };
static std::vector<HomeItem> homeItems() {
    std::vector<HomeItem> v;
    if (g_hasSave) {
        v.push_back({"CONTINUAR",
                     "Retoma a partida salva com os mesmos papéis e placar.",
                     "card_success", C_GREEN, hex(0x0B2E22), 5});
    }
    v.push_back({"NOVA PARTIDA",
                 "Escolha o elenco, o modo e comece na TV.",
                 "resistance_shield", C_RES, hex(0x0A2742), 0});
    v.push_back({"REGRAS & CONFIG",
                 "Guia visual rápido, 8 controles, temas e vibração.",
                 "leader_crown", C_AMBER, hex(0x2E2109), 1});
    v.push_back({"ATUALIZAÇÕES",
                 std::string("v") + kVersion + "  •  Baixar versão nova pelo Wi-Fi.",
                 "commander_star", hex(0x38BDF8), hex(0x0C2A3B), 2});
    return v;
}
static void drawTitle(double t) {
    const int cx = W / 2;
    int bob = int(sin(t * 2.2) * 4);

    // Pílula discreta de status Wi-Fi no canto superior direito
    int net = updateNetState();
    Color netCol = net == 1 ? C_GREEN : net == 3 ? C_SPY : C_AMBER;
    if (net == 0 || net == 2) netCol.a = Uint8(255 * (0.65 + 0.35 * sin(t * 4.0)));
    std::string st = updateNetStatus();
    int pillW = std::min(310, textWidth(g_fontBodyBold, st, 14) + 56);
    int pillX = 1216 - pillW, pillY = 38;
    roundedRect(pillX, pillY, pillW, 32, 16, C_HEADER, C_BORDER, 1);
    drawWifiIcon(pillX + 22, pillY + 12, netCol, net == 3);
    drawText(g_fontBodyBold, st, 14, net == 1 ? C_GREEN : C_TEXT2, pillX + 44, pillY + 17);

    // Cabeçalho compacto com emblemas de estúdio + título forte
    drawSprite("resistance_shield", cx - 356, 52 + bob, 98);
    drawSprite("spy_mask", cx + 258, 52 - bob, 98);
    drawText(g_fontDisplay, "THE RESISTANCE", 56, hex(0x075985), cx - 3, 98, 1);
    drawText(g_fontDisplay, "THE RESISTANCE", 56, hex(0x7F1D1D), cx + 3, 98, 1);
    drawText(g_fontDisplay, "THE RESISTANCE", 56, C_TEXT, cx, 96, 1);
    drawText(g_fontDisplay, "5 A 10 JOGADORES  •  DEDUÇÃO SOCIAL NA TV  •  60 FPS",
             16, C_CMD, cx, 146, 1);

    // Cards VERTICAIS lado a lado (estilo Mario Party / League of Legends) com elevação suave!
    auto items = homeItems();
    int count = int(items.size());
    int gap = count >= 4 ? 22 : 28;
    int cw = count >= 4 ? 264 : 334;
    int ch = 376;
    int totalW = count * cw + (count - 1) * gap;
    int startX = (W - totalW) / 2;
    int baseY = 204;

    static double cardLift[4] = {};
    for (int i = 0; i < count; i++) {
        bool f = g_titleFocus == i;
        double targetLift = f ? -18.0 : 0.0;
        cardLift[i] += (targetLift - cardLift[i]) * 0.22;
        int bx = startX + i * (cw + gap);
        int by = baseY + int(cardLift[i]);

        if (f) {
            double pulse = 0.78 + 0.22 * sin(t * 3.6);
            Color glow = C_FOCUS; glow.a = Uint8(52 * pulse);
            roundedRect(bx - 8, by - 8, cw + 16, ch + 16, 24, glow, glow, 0);
        }

        // Corpo vertical da carta
        roundedRect(bx, by, cw, ch, 20, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : items[i].accent, f ? 4 : 2);
        // Topo colorido da carta (área da arte)
        roundedRect(bx + 3, by + 3, cw - 6, 166, 17, items[i].headerBg, items[i].headerBg, 0);
        // Faixa de acento brilhante no topo
        roundedRect(bx + 24, by + 3, cw - 48, 6, 3, items[i].accent, items[i].accent, 0);

        // Arte de estúdio centralizada com leve flutuação quando focado
        int artSz = 122;
        int artBob = f ? int(sin(t * 3.4) * 5) : 0;
        drawSprite(items[i].sprite, bx + (cw - artSz) / 2, by + 26 + artBob, artSz);

        // Título + descrição limpa
        drawText(g_fontDisplay, items[i].label, count >= 4 ? 22 : 25,
                 f ? C_FOCUS : C_TEXT, bx + cw / 2, by + 206, 1);
        drawWrapped(g_fontBody, items[i].sub, 15, C_TEXT2, bx + cw / 2, by + 244, cw - 36, 22, 1);

        // Botão inferior da carta
        int btnY = by + ch - 54;
        roundedRect(bx + 22, btnY, cw - 44, 38, 19,
                    f ? items[i].accent : hex(0x162236),
                    f ? C_TEXT : C_BORDER, f ? 2 : 1);
        drawText(g_fontDisplay, f ? "ABRIR  (A)" : "SELECIONAR", 15,
                 f ? C_DARK : C_TEXT2, bx + cw / 2, btnY + 20, 1);

        addHit(bx, by, cw, ch, HIT_TITLE_ITEM, i);
    }
    drawFooter({{"D-Pad", "Escolher"}, {"A", "Abrir"}, {"+", "Começar Rápido"}, {"-", "Rede"}, {"B", "Sair"}});
}
static void drawRules() {
    drawPanelShell("Regras e configurações", "L e R trocam de aba. B volta.");
    const char* tabs[4] = {"REGRAS", "PAPÉIS", "CONTROLES", "CONFIGURAÇÕES"};
    for (int i = 0; i < 4; i++) {
        int tw = 262, tx = 96 + i * (tw + 14), ty = 138;
        bool active = g_rulesTab == i;
        roundedRect(tx, ty, tw, 46, 12, active ? C_RES : C_TAB, active ? hex(0xBAE6FD) : C_LINE, 2);
        drawText(g_fontDisplay, tabs[i], 18, active ? C_DARK : C_TEXT2, tx + tw / 2, ty + 24, 1);
        addHit(tx, ty, tw, 46, HIT_RULES_TAB, i);
    }
    int bx = 96, by = 204, bw = 1088;
    if (g_rulesTab == 0) {
        // 4 cards VERTICAIS visuais lado a lado — legíveis a 3m da TV, zero muro de texto!
        struct RuleCard { const char* num; const char* title; const char* desc; const char* spr; Color accent; Color topBg; };
        RuleCard cards[4] = {
            {"PASSO 1", "OBJETIVO",
             "Time Azul vence 3 missões. Time Vermelho sabota 3 missões ou força 5 rejeições seguidas.",
             "resistance_shield", C_RES, hex(0x0A2742)},
            {"PASSO 2", "EQUIPE & VOTO",
             "O Líder convoca os agentes. Todos votam: maioria aprova; empate rejeita e o líder passa.",
             "leader_crown", C_FOCUS, hex(0x2E2109)},
            {"PASSO 3", "MISSÃO SECRETA",
             "Só quem foi escalado joga carta oculta. Em geral, 1 única sabotagem já derruba a missão.",
             "card_sabotage", C_SPY, hex(0x360C14)},
            {"PASSO 4", "MISSÃO 4 & TIRO",
             "Com 7 a 10 jogadores, a Missão 4 exige 2 sabotagens. No Completo, o Assassino tem 1 tiro final!",
             "assassin_crosshair", hex(0xA855F7), hex(0x211138)},
        };
        int gap = 18;
        int cw = (bw - 3 * gap) / 4;
        int ch = 398;
        for (int i = 0; i < 4; i++) {
            int cx = bx + i * (cw + gap);
            roundedRect(cx, by, cw, ch, 18, C_CARD, cards[i].accent, 2);
            roundedRect(cx + 3, by + 3, cw - 6, 156, 15, cards[i].topBg, cards[i].topBg, 0);
            roundedRect(cx + 22, by + 12, 92, 24, 12, cards[i].accent, cards[i].accent, 0);
            drawText(g_fontBodyBold, cards[i].num, 12, C_DARK, cx + 68, by + 24, 1);
            drawSprite(cards[i].spr, cx + (cw - 104) / 2, by + 44, 104);
            drawText(g_fontDisplay, cards[i].title, 21, cards[i].accent, cx + cw / 2, by + 190, 1);
            drawWrapped(g_fontBody, cards[i].desc, 16, C_TEXT, cx + cw / 2, by + 234, cw - 30, 24, 1);
        }
    } else if (g_rulesTab == 1) {
        game::Role roles[8] = {game::Role::Resistance, game::Role::Commander, game::Role::Bodyguard,
            game::Role::Spy, game::Role::Assassin, game::Role::FalseCommander,
            game::Role::DeepCover, game::Role::BlindSpy};
        for (int i = 0; i < 8; i++) {
            int col = i % 2, row = i / 2;
            int rx = bx + col * (bw / 2 + 8), ry = by + row * 104, rw = bw / 2 - 8;
            auto meta = game::roleMeta(roles[i]);
            roundedRect(rx, ry, rw, 92, 12, C_CARD, C_LINE, 1);
            drawSprite(meta.spriteKey, rx + 14, ry + 16, 60);
            drawText(g_fontDisplay, meta.name, 23, roleColor(roles[i]), rx + 90, ry + 28);
            drawWrapped(g_fontBody, meta.summary, 17, C_TEXT2, rx + 90, ry + 56, rw - 110, 21);
        }
    } else if (g_rulesTab == 2) {
        struct R { const char* k; const char* d; };
        R rows[5] = {
            {"D-Pad / Analógico", "Navegar e escolher (toque na tela funciona no portátil)"},
            {"A", "Confirmar (botão da direita). Segurar revela seu papel"},
            {"B", "Voltar (botão de baixo) ou rejeitar voto"},
            {"(+) / (-) / Y", "Confirmar equipe  •  Pausar e salvar  •  Histórico (Y)"},
            {"L / R", "Trocar de aba e páginas do histórico"},
        };
        for (int i = 0; i < 5; i++) {
            int ry = by + i * 62;
            roundedRect(bx, ry, bw, 52, 12, C_CARD, C_LINE, 1);
            if (std::string(rows[i].k) == "A" || std::string(rows[i].k) == "B")
                drawButtonCross(bx + 56, ry + 26, rows[i].k[0], 13);
            else if (std::string(rows[i].k) == "L / R") drawShoulderIcon(bx + 56, ry + 26, "L/R");
            else if (std::string(rows[i].k).rfind("D-Pad", 0) == 0) drawDpadIcon(bx + 56, ry + 26);
            else drawText(g_fontDisplay, rows[i].k, 21, C_FOCUS, bx + 26, ry + 27);
            drawText(g_fontBody, rows[i].d, 19, C_TEXT, bx + 380, ry + 27);
        }
        int ry = by + 5 * 62 + 6;
        roundedRect(bx, ry, bw, 92, 12, hex(0x14102A), hex(0xA855F7), 2);
        drawText(g_fontDisplay, "Vibração conta seu time (individual por controle!)", 24, hex(0xC084FC), bx + 26, ry + 28);
        drawText(g_fontBody, "1 pulso curto = azul  •  1 pulso forte = vermelho  •  2 pulsos = papel especial",
                 20, C_TEXT, bx + 26, ry + 64);
    } else {
        const char* ctrl[3] = {"1 controle (passa e joga)", "Multi-controle (até 8)", "Duplas (2 por controle)"};
        std::string labels[7] = {"Vibração", "Controles", "Votação da equipe", "Tema visual", "Cronômetro", "Testar vibração", "Apagar partida salva"};
        std::string values[7] = {
            g_rumble ? "Ligada" : "Desligada",
            ctrl[g_controlMode],
            kVoteStyleLabels[g_voteStyle],
            kThemeNames[g_themeIdx],
            kTimerLabels[g_timerOption],
            "Sentir os 3 sinais",
            g_hasSave ? "Existe uma salva" : "Nenhuma"
        };
        for (int i = 0; i < 7; i++) {
            int ry = by - 2 + i * 58;
            bool f = g_configFocus == i;
            if (f) focusGlow(bx + 60, ry, bw - 120, 50, 12);
            roundedRect(bx + 60, ry, bw - 120, 50, 12, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_LINE, f ? 3 : 1);
            if (i == 1) drawPadIcon(bx + 124, ry + 25, 1, C_CMD, g_controlMode == 2);
            drawText(g_fontDisplay, labels[i], 21, f ? C_FOCUS : C_TEXT, bx + (i == 1 ? 186 : 92), ry + 26);
            int vw = textWidth(g_fontBodyBold, values[i], 17) + 32;
            roundedRect(bx + bw - 92 - vw, ry + 9, vw, 32, 16, C_PANEL, C_LINE, 1);
            drawText(g_fontBodyBold, values[i], 17, C_TEXT, bx + bw - 92 - vw / 2, ry + 26, 1);
            addHit(bx + 60, ry, bw - 120, 50, HIT_CONFIG_ITEM, i);
        }
    }
    addHit(64, 644, 1152, 40, HIT_BACK, 0);
    drawFooter({{"L/R", "Trocar aba"}, {"D-Pad", "Navegar"}, {"A", "Selecionar"}, {"B", "Voltar"}});
}
static void drawNet() {
    drawPanelShell("Rede — diagnóstico", "Fotografe esta tela se algo não conectar.");
    auto lines = updateNetPanelLines();
    if (lines.empty()) drawText(g_fontBody, "Aguardando as sondas de rede...", 20, C_TEXT2, 96, 200);
    int start = lines.size() > 14 ? int(lines.size()) - 14 : 0;
    int y = 196;
    for (int i = start; i < int(lines.size()); i++, y += 30) {
        std::string line = lines[i];
        if (line.size() > 104) line = line.substr(0, 104);
        Color col = C_TEXT2;
        if (line.find("FALHOU") != std::string::npos || line.find("sem servidor") != std::string::npos) col = hex(0xFCA5A5);
        else if (line.find("OK") != std::string::npos || line.find("FUNCIONOU") != std::string::npos) col = hex(0x86EFAC);
        else if (line.find("instala-pendente") != std::string::npos) col = C_FOCUS;
        drawText(g_fontBody, line, 17, col, 96, y);
    }
    addHit(64, 644, 1152, 40, HIT_BACK, 0);
    drawFooter({{"B", "Voltar"}});
}
// ---------- SETUP EM 3 ABAS (fiel ao HTML Preview OLED) ----------
static void adjustPlayerCountTo(int target) {
    target = std::max(5, std::min(10, target));
    while (selectedCount() < target) {
        for (int i = 0; i < 18 && selectedCount() < target; i++) if (!g_sel[i]) g_sel[i] = true;
    }
    while (selectedCount() > target) {
        for (int i = 17; i >= 0 && selectedCount() > target; i--) if (g_sel[i]) g_sel[i] = false;
    }
    auto rec = game::reconcileRoleOptions(selectedCount(), g_setupMode, g_setupOpts);
    g_setupOpts = rec.options;
}

static void drawSetup() {
    int n = selectedCount();
    game::MissionTableRow row; game::missionTable(std::max(5, std::min(10, n)), row);

    // Header de 70px com titulo, 3 abas e botao verde (+) INICIAR
    roundedRect(64, 38, 1152, 70, 16, C_HEADER, C_BORDER, 2);
    drawText(g_fontDisplay, "PREPARAR MESA", 23, C_TEXT, 86, 73);

    std::string tabs[3] = {
        "1. MODO & PAPÉIS",
        "2. PRIMOS (" + std::to_string(n) + "/10)",
        "3. SALA & CONFIG"
    };
    for (int i = 0; i < 3; i++) {
        int tw = 224, tx = 326 + i * (tw + 14), ty = 51;
        bool active = g_setupTab == i;
        roundedRect(tx, ty, tw, 44, 10, active ? C_RES : C_TAB, active ? hex(0xBAE6FD) : hex(0x334155), 2);
        drawText(g_fontDisplay, tabs[i], 15, active ? C_DARK : C_TEXT, tx + tw / 2, ty + 23, 1);
        addHit(tx, ty, tw, 44, HIT_SETUP_TAB, i);
    }

    int startX = 1216 - 170, startY = 51;
    roundedRect(startX, startY, 154, 44, 10, C_GREEN, hex(0x86EFAC), 2);
    drawText(g_fontDisplay, "(+) INICIAR", 15, C_DARK, startX + 77, startY + 23, 1);
    addHit(startX, startY, 154, 44, HIT_SETUP_START, 0);

    // Corpo principal
    int bx = 64, by = 120, bw = 1152, bh = 506;
    roundedRect(bx, by, bw, bh, 16, C_PANEL, C_BORDER, 2);
    int ix = bx + 24, iy = by + 18, iw = bw - 48;

    if (g_setupTab == 0) {
        bool complete = g_setupMode == game::Mode::Complete;
        std::string mStr = std::to_string(row.missions[0]) + " - " + std::to_string(row.missions[1]) + " - "
            + std::to_string(row.missions[2]) + " - " + std::to_string(row.missions[3]) + " - " + std::to_string(row.missions[4]);
        struct Row { std::string label, value, sub, sprite; bool disabled; Color col; };
        Row rows[6] = {
            {"NÚMERO DE JOGADORES", "◄   " + std::to_string(n) + " JOGADORES   ►",
             "Resistência: " + std::to_string(row.resistance) + " (Azuis)  •  Espiões: " + std::to_string(row.spies) +
             " (Vermelhos)  •  Missões: " + mStr, "", false, C_CMD},
            {"MODO DE JOGO", complete ? "MODO 2: COMPLETO (PAPÉIS ESPECIAIS)" : "MODO 1: CLÁSSICO (SIMPLES)",
             complete ? "Inclui Comandante (Resistência) + Assassino (Espião) e papéis opcionais abaixo."
                      : "Blefe puro sem papéis especiais: apenas Resistência vs Espiões.", "", false, complete ? C_FOCUS : C_RES},
            {"GUARDA-COSTAS (\"SALVA-VIDAS\")", g_setupOpts.bodyguard ? "ATIVADO" : "DESATIVADO",
             game::roleMeta(game::Role::Bodyguard).summary, "bodyguard_shield", !complete, hex(0x14B8A6)},
            {"FALSO COMANDANTE (\"INTRUSO\")", g_setupOpts.falseCommander ? "ATIVADO" : "DESATIVADO",
             game::roleMeta(game::Role::FalseCommander).summary, "false_commander", !complete, hex(0xA855F7)},
            {"ESPIÃO INFILTRADO", g_setupOpts.deepCover ? "ATIVADO" : "DESATIVADO",
             game::roleMeta(game::Role::DeepCover).summary, "deep_cover", !complete, hex(0xF97316)},
            {"ESPIÃO CEGO", g_setupOpts.blindSpy ? "ATIVADO" : "DESATIVADO",
             game::roleMeta(game::Role::BlindSpy).summary, "blind_spy", !complete, hex(0xEC4899)},
        };
        for (int i = 0; i < 6; i++) {
            int ry = iy + i * 76, rh = 66;
            bool f = g_setupFocus == i;
            if (f) focusGlow(ix, ry, iw, rh, 12);
            roundedRect(ix, ry, iw, rh, 12, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_BORDER, f ? 3 : 1);
            int tx = rows[i].sprite.empty() ? ix + 20 : ix + 72;
            if (!rows[i].sprite.empty()) drawSprite(rows[i].sprite, ix + 14, ry + 11, 44);
            drawText(g_fontDisplay, rows[i].label, 18, rows[i].disabled ? C_MUTED : (f ? C_FOCUS : C_TEXT), tx, ry + 23);
            drawText(g_fontBody, rows[i].sub, 13, rows[i].disabled ? hex(0x475569) : C_TEXT2, tx, ry + 47);
            int badgeW = i <= 1 ? 396 : 148;
            int px = ix + iw - badgeW - 16;
            bool isOn = (i <= 1) || (rows[i].value == "ATIVADO" && !rows[i].disabled);
            roundedRect(px, ry + 15, badgeW, 36, 8, isOn ? hex(0x0E2A44) : hex(0x1E293B),
                        isOn ? rows[i].col : hex(0x475569), 2);
            drawText(g_fontDisplay, rows[i].value, 15, isOn ? C_TEXT : C_MUTED, px + badgeW / 2, ry + 34, 1);
            addHit(ix, ry, iw, rh, HIT_SETUP_ITEM, i);
        }
        drawFooter({{"D-Pad", "Navegar"}, {"A", "Alternar"}, {"L/R", "Trocar Aba"}, {"+", "Iniciar Partida"}, {"B", "Voltar"}});
    } else if (g_setupTab == 1) {
        drawText(g_fontBodyBold, "ELENCO DA FAMÍLIA (" + std::to_string(n) +
                 " selecionados — mín. 5, máx. 10)  •  (A) Na Mesa  •  (X) Bot CPU", 15, C_TEXT2, ix, iy + 10);
        int cols = 3, gapX = 14, gapY = 10;
        int cw = (iw - gapX * (cols - 1)) / cols, ch = 64;
        // Pre-computa posicao na mesa (#1..#10)
        int seatOf[18]; int seatIdx = 0;
        for (int i = 0; i < 18; i++) seatOf[i] = g_sel[i] ? (++seatIdx) : 0;
        for (int i = 0; i < 18; i++) {
            int col = i % cols, r = i / cols;
            int px = ix + col * (cw + gapX), py = iy + 30 + r * (ch + gapY);
            bool on = g_sel[i], f = g_setupFocus == i;
            if (f) focusGlow(px, py, cw, ch, 11);
            roundedRect(px, py, cw, ch, 11, f ? C_CARD_FOCUS : (on ? hex(0x112238) : hex(0x0E1422)),
                        f ? C_FOCUS : (on ? C_RES : C_LINE), f ? 3 : (on ? 2 : 1));
            Color av = on ? C_AVATAR[(seatOf[i] - 1) % 10] : hex(0x334155);
            fillCircle(px + 30, py + ch / 2, 19, av);
            std::string nm = game::kFamilyRoster[i];
            drawText(g_fontDisplay, nm.substr(0, 1), 17, C_DARK, px + 30, py + ch / 2 + 1, 1);
            drawText(g_fontDisplay, nm, 20, on ? C_TEXT : C_MUTED, px + 60, py + 23);
            drawText(g_fontBodyBold, on ? ("NA MESA (#" + std::to_string(seatOf[i]) + ")") : "FORA DA RODADA",
                     12, on ? C_CMD : hex(0x475569), px + 60, py + 45);
            if (on) {
                int botX = px + cw - 96, botY = py + 16;
                roundedRect(botX, botY, 84, 32, 7, g_botFlag[i] ? hex(0x312E81) : hex(0x064E3B),
                            g_botFlag[i] ? hex(0x818CF8) : C_GREEN, 2);
                drawText(g_fontBodyBold, g_botFlag[i] ? "[CPU]" : "HUMANO", 12, C_TEXT, botX + 42, botY + 17, 1);
            }
            addHit(px, py, cw, ch, HIT_SETUP_ITEM, i);
        }
        drawFooter({{"D-Pad", "Mover"}, {"A", "Na Mesa"}, {"X", "Humano / Bot"}, {"L/R", "Trocar Aba"}, {"+", "Iniciar"}, {"B", "Voltar"}});
    } else {
        const char* ctrl[3] = {"1 CONTROLE (PASSA E JOGA)", "MULTI-CONTROLE (ATÉ 8)", "DUPLAS (2 POR CONTROLE)"};
        struct Row { std::string label, value, sub; };
        Row rows[6] = {
            {"ESQUEMA DE CONTROLES NO SWITCH", ctrl[g_controlMode],
             "No Switch OLED cabem até 8 controles! Multi-Controle e Duplas votam simultaneamente com (A)/(B)."},
            {"MODO DE VOTAÇÃO DA EQUIPE", kVoteStyleLabels[g_voteStyle],
             "Na sala faz contagem 3-2-1 e joinha ao vivo; Secreta passa o controle com voto oculto."},
            {"CRONÔMETRO DE DEBATE", kTimerLabels[g_timerOption],
             "Mantém a discussão dinâmica na convocação. Aperte (X) para pausar/retomar na rodada."},
            {"TEMA VISUAL OLED", kThemeNames[g_themeIdx],
             "Escolha entre OLED Clássico, Ano Novo Dourado, Natal Festivo e Noite Neon."},
            {"VIBRAÇÃO (HD RUMBLE)", g_rumble ? "LIGADA" : "DESLIGADA",
             "1 pulso curto = azul  •  1 pulso forte = vermelho  •  2 pulsos = papel especial."},
            {"TESTAR VIBRAÇÃO", "SENTIR OS 3 SINAIS",
             "Testa agora no controle os 3 padrões de vibração (funciona em Joy-Con, Pro e Xbox)."},
        };
        for (int i = 0; i < 6; i++) {
            int ry = iy + i * 76, rh = 66;
            bool f = g_setupFocus == i;
            if (f) focusGlow(ix, ry, iw, rh, 12);
            roundedRect(ix, ry, iw, rh, 12, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_BORDER, f ? 3 : 1);
            drawText(g_fontDisplay, rows[i].label, 18, f ? C_FOCUS : C_TEXT, ix + 20, ry + 23);
            drawText(g_fontBody, rows[i].sub, 13, C_TEXT2, ix + 20, ry + 47);
            int badgeW = 360;
            int px = ix + iw - badgeW - 16;
            roundedRect(px, ry + 15, badgeW, 36, 8, hex(0x0E2A44), C_CMD, 2);
            drawText(g_fontDisplay, rows[i].value, 14, C_TEXT, px + badgeW / 2, ry + 34, 1);
            addHit(ix, ry, iw, rh, HIT_SETUP_ITEM, i);
        }
        drawFooter({{"D-Pad", "Navegar"}, {"A", "Alternar"}, {"L/R", "Trocar Aba"}, {"+", "Iniciar Partida"}, {"B", "Voltar"}});
    }
}

// ---------- PARTIDA (cards verticais centralizados estilo LoL / HTML Preview) ----------
static void drawPlayerGrid(int focus, const std::vector<int>& marked, Color markColor,
                           const std::vector<int>& dimmed, int topY = 192, double t = 0.0,
                           int voteGridMode = 0) {
    static double convokeLift[10] = {};
    int n = int(g_game.players.size());
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int maxCols = std::max(1, std::max(topCount, botCount));
    int gapX = 18, gapY = 18;
    int w = std::min(212, (1152 - (maxCols - 1) * gapX) / maxCols);
    int h = 200;
    for (int i = 0; i < n; i++) {
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int startX = 64 + (1152 - rowW) / 2;

        auto& p = g_game.players[i];
        bool isMarked = std::find(marked.begin(), marked.end(), i) != marked.end();
        bool isDim = std::find(dimmed.begin(), dimmed.end(), i) != dimmed.end();
        bool isLeader = (i == g_game.leaderIndex);
        bool f = focus == i;
        int curVote = (voteGridMode == 2) ? (g_game.voteBannerActive ? p.lastVote : g_game.votes[i]) : -1;
        double liftTarget = (voteGridMode == 0 && isMarked) ? -8.0 : 0.0;
        if (i < 10) convokeLift[i] += (liftTarget - convokeLift[i]) * 0.24;
        int x = startX + col * (w + gapX), y = topY + r * (h + gapY) + (i < 10 ? int(convokeLift[i]) : 0);
        int cx = x + w / 2;

        if (f) {
            double pulse = 0.72 + 0.28 * sin(t * 4.2);
            for (int k = 2; k >= 1; k--) {
                Color c = C_FOCUS; c.a = Uint8(28 * k * pulse);
                roundedRect(x - 4 * k, y - 4 * k, w + 8 * k, h + 8 * k, 14 + 4 * k, c, c, 0);
            }
        }
        Color bg = isMarked ? hex(0x0E2E4D) : (f ? C_CARD_FOCUS : C_CARD);
        Color border = f ? C_FOCUS : (isMarked ? markColor : (isLeader ? hex(0xA16207) : C_BORDER));
        int bw = f ? 3 : (isMarked ? 3 : (isLeader ? 2 : 1));
        if (voteGridMode == 2 && curVote >= 0) {
            bg = curVote == 1 ? hex(0x0A2B1B) : hex(0x330D14);
            if (!f) { border = curVote == 1 ? C_GREEN : C_SPY; bw = 3; }
        }
        roundedRect(x, y, w, h, 14, bg, border, bw);
        // Bevel superior sutil (efeito gradiente vertical de carta)
        if (!(voteGridMode == 2 && curVote >= 0)) {
            Color topShade = isMarked ? hex(0x133C63) : C_CARD_TOP;
            roundedRect(x + 2, y + 2, w - 4, 86, 12, topShade, topShade, 0);
        }

        // Barra superior: Lider dourado, Convocado ciano, ou resultado do voto
        if (voteGridMode == 2 && curVote >= 0) {
            Color vc = curVote == 1 ? C_GREEN : C_SPY;
            roundedRect(x + 2, y + 2, w - 4, 6, 3, vc, vc, 0);
        } else if (isLeader) {
            roundedRect(x + 2, y + 2, w - 4, 6, 3, C_FOCUS, C_FOCUS, 0);
        } else if (isMarked) {
            roundedRect(x + 2, y + 2, w - 4, 6, 3, markColor, markColor, 0);
        }

        // Badge canto superior esquerdo: CPU ou P1..P8 / C1..C4
        if (p.isBot) {
            roundedRect(x + 10, y + 12, 42, 20, 6, hex(0x1E293B), hex(0x64748B), 1);
            drawText(g_fontBodyBold, "CPU", 11, hex(0xCBD5E1), x + 31, y + 22, 1);
        } else if (g_controlMode == 1 && i < 8) {
            roundedRect(x + 10, y + 12, 38, 20, 6, hex(0x0F2A44), C_CMD, 1);
            drawText(g_fontBodyBold, "P" + std::to_string(i + 1), 11, C_CMD, x + 29, y + 22, 1);
        } else if (g_controlMode == 2 && i < 8) {
            roundedRect(x + 10, y + 12, 38, 20, 6, hex(0x0F2A44), C_CMD, 1);
            drawText(g_fontBodyBold, "C" + std::to_string(i / 2 + 1), 11, C_CMD, x + 29, y + 22, 1);
        }

        // Badge do ultimo voto no canto superior direito (V verde / X vermelho)
        if (p.lastVote >= 0) {
            Color vc = p.lastVote == 1 ? C_GREEN : C_SPY;
            fillCircle(x + w - 20, y + 22, 11, vc);
            drawText(g_fontBodyBold, p.lastVote == 1 ? "V" : "X", 13, C_DARK,
                     x + w - 20 + g_shakeOx, y + 23 + g_shakeOy, 1);
        } else if (wasInLastFailedMission(p.id)) {
            Color sc = C_SPY; sc.a = Uint8(170 + 80 * sin(t * 4.0));
            fillCircle(x + w - 18, y + 22, 7, sc);
        }

        // Retrato ficticio do agente (agent_0..agent_9) com moldura
        int avY = y + 58;
        Color avCol = isDim ? C_MUTED : C_AVATAR[p.id % 10];
        Color ringCol = isLeader ? C_FOCUS : (isMarked ? markColor : avCol);
        if (voteGridMode == 2 && curVote >= 0) ringCol = curVote == 1 ? C_GREEN : C_SPY;
        fillCircle(cx, avY, 31, ringCol);
        std::string agKey = "agent_" + std::to_string(p.id % 10);
        if (sprite(agKey)) {
            drawSprite(agKey, cx - 28 + g_shakeOx, avY - 28 + g_shakeOy, 56);
        } else {
            fillCircle(cx, avY, 26, avCol);
            std::string init = p.name.empty() ? "?" : p.name.substr(0, 1);
            drawText(g_fontDisplay, init, 26, C_DARK, cx + g_shakeOx, avY + 1 + g_shakeOy, 1);
        }

        if (isLeader) {
            drawSprite("leader_crown", cx - 15 + g_shakeOx, y + 4 + g_shakeOy, 30);
            roundedRect(cx - 38, y + 81, 76, 17, 5, hex(0x422006), C_FOCUS, 1);
            drawText(g_fontBodyBold, "LÍDER", 11, C_FOCUS, cx, y + 90, 1);
        }

        // Nome do primo (legivel a 3m da TV)
        std::string disp = p.name.size() > 12 ? p.name.substr(0, 11) : p.name;
        drawText(g_fontDisplay, disp, 21, isDim ? C_MUTED : C_TEXT, cx + g_shakeOx, y + 114 + g_shakeOy, 1);

        // Trilha visual M1..M5 (deducao imediata)
        int pillW = 28, pillGap = 5;
        int totalW = 5 * pillW + 4 * pillGap;
        int sx = cx - totalW / 2;
        int ty = y + 134;
        for (int m = 0; m < 5; m++) {
            const auto& mr = g_game.missionResults[m];
            bool inMission = mr.completed &&
                std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
            Color pFill = hex(0x0B1220);
            Color pBorder = hex(0x1E293B);
            Color pTxt = hex(0x475569);
            if (inMission) {
                if (mr.outcome == game::Faction::Resistance) {
                    pFill = C_RES; pBorder = hex(0x7DD3FC); pTxt = C_DARK;
                } else {
                    pFill = C_SPY; pBorder = hex(0xFCA5A5); pTxt = C_DARK;
                }
            }
            int px = sx + m * (pillW + pillGap);
            roundedRect(px, ty, pillW, 19, 5, pFill, pBorder, 1);
            drawText(g_fontBodyBold, "M" + std::to_string(m + 1), 11, pTxt,
                     px + pillW / 2 + g_shakeOx, ty + 10 + g_shakeOy, 1);
        }

        // Barra inferior full-width estilo carta LoL: APROVOU/REJEITOU, VOTOU, ou CONVOCADO
        if (voteGridMode == 2 && curVote >= 0) {
            bool app = curVote == 1;
            roundedRect(x + 12, y + h - 38, w - 24, 28, 8, app ? C_GREEN : C_SPY, C_TEXT, 1);
            drawText(g_fontBodyBold, app ? "APROVOU" : "REJEITOU", 14, C_DARK, cx, y + h - 24, 1);
        } else if (voteGridMode == 1 && g_game.votes[i] >= 0) {
            roundedRect(x + 12, y + h - 38, w - 24, 28, 8, hex(0x14532D), C_GREEN, 2);
            drawText(g_fontBodyBold, "VOTOU", 14, hex(0xDCFCE7), cx, y + h - 24, 1);
        } else if (isMarked) {
            roundedRect(x + 12, y + h - 38, w - 24, 28, 8, markColor, hex(0xBAE6FD), 2);
            drawText(g_fontBodyBold, "CONVOCADO", 14, C_DARK, cx, y + h - 24, 1);
        } else if (voteGridMode == 1) {
            drawText(g_fontBody, "aguardando...", 13, C_MUTED, cx, y + h - 24, 1);
        }
        addHit(x, y, w, h, HIT_GRID_CARD, i);
    }
}
static void drawCurtain(const std::string& who, const std::string& hint, double holdProgress = -1.0) {
    roundedRect(240, 162, 800, 446, 20, C_PANEL, C_BORDER, 2);
    drawSprite("spy_mask", W / 2 - 58, 184, 116);
    drawText(g_fontBodyBold, "PASSE O CONTROLE PARA", 20, C_TEXT2, W / 2, 322, 1);
    drawText(g_fontDisplay, who, 48, C_FOCUS, W / 2, 376, 1);
    drawText(g_fontBody, hint, 20, C_TEXT, W / 2, 428, 1);
    if (holdProgress >= 0.0) {
        drawHoldRing(W / 2, 506, 40, holdProgress, C_FOCUS);
        drawText(g_fontBody, "Ninguém mais deve olhar a tela.", 16, C_MUTED, W / 2, 578, 1);
    } else {
        drawText(g_fontBody, "Ninguém mais deve olhar a tela.", 18, C_MUTED, W / 2, 482, 1);
    }
}
static void drawHistoryOverlay() {
    setColor({3, 5, 10, 232}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(64, 42, 1152, 586, 18, C_PANEL, C_FOCUS, 2);
    drawText(g_fontDisplay, "HISTÓRICO DE DEDUÇÃO E VOTOS", 28, C_FOCUS, 96, 82);

    int perPage = 7;
    int totalPages = std::max(1, (int(g_game.history.size()) + perPage - 1) / perPage);
    if (g_historyPage >= totalPages) g_historyPage = totalPages - 1;
    if (g_historyPage < 0) g_historyPage = 0;
    drawText(g_fontBodyBold, "Página " + std::to_string(g_historyPage + 1) + " / " + std::to_string(totalPages),
             17, C_TEXT2, 1184, 82, 2);

    int hy = 126;
    drawText(g_fontBodyBold, "MISSÃO", 14, C_TEXT2, 92, hy);
    drawText(g_fontBodyBold, "LÍDER", 14, C_TEXT2, 178, hy);
    drawText(g_fontBodyBold, "EQUIPE ESCALADA", 14, C_TEXT2, 304, hy);
    drawText(g_fontBodyBold, "APROVARAM", 14, C_GREEN, 594, hy);
    drawText(g_fontBodyBold, "REJEITARAM", 14, C_SPY, 820, hy);
    drawText(g_fontBodyBold, "RESULTADO", 14, C_TEXT2, 1040, hy);

    if (g_game.history.empty()) {
        drawText(g_fontBody, "Nenhuma votação registrada ainda nesta partida.", 22, C_MUTED, W / 2, 340, 1);
    } else {
        auto joinNames = [&](const std::vector<int>& ids, size_t maxChars) {
            std::string s;
            for (size_t i = 0; i < ids.size(); i++) {
                if (i) s += ", ";
                int id = ids[i];
                std::string nm = (id >= 0 && id < int(g_game.players.size())) ? g_game.players[id].name : "?";
                if (nm.size() > 8) nm = nm.substr(0, 8);
                s += nm;
            }
            if (s.empty()) return std::string("-");
            return s.size() > maxChars ? s.substr(0, maxChars - 1) + "." : s;
        };
        int start = g_historyPage * perPage;
        int end = std::min(int(g_game.history.size()), start + perPage);
        for (int idx = start; idx < end; idx++) {
            const auto& e = g_game.history[idx];
            int ry = 172 + (idx - start) * 60;
            roundedRect(86, ry - 22, 1108, 48, 10, (idx % 2 == 0) ? C_CARD : C_HEADER, C_LINE, 1);
            drawText(g_fontDisplay, "M" + std::to_string(e.missionNumber), 17, C_TEXT, 98, ry + 2);
            std::string ldr = (e.leaderId >= 0 && e.leaderId < int(g_game.players.size()))
                ? g_game.players[e.leaderId].name : "?";
            drawText(g_fontBodyBold, ldr.size() > 10 ? ldr.substr(0, 10) : ldr, 15, C_TEXT, 178, ry + 2);
            drawText(g_fontBody, joinNames(e.teamIds, 28), 15, C_CMD, 304, ry + 2);
            drawText(g_fontBody, joinNames(e.approverIds, 22), 14, hex(0x86EFAC), 594, ry + 2);
            drawText(g_fontBody, joinNames(e.rejecterIds, 22), 14, hex(0xFCA5A5), 820, ry + 2);

            std::string res = "REJEITADA";
            Color rc = C_SPY;
            if (e.approved) {
                if (e.hasMissionOutcome) {
                    if (e.missionOutcome == game::Faction::Resistance) {
                        res = "SUCESSO (" + std::to_string(e.sabotageCount) + "X)";
                        rc = C_RES;
                    } else {
                        res = "SABOTADA (" + std::to_string(e.sabotageCount) + "X)";
                        rc = C_SPY;
                    }
                } else {
                    res = "APROVADA";
                    rc = C_GREEN;
                }
            }
            drawText(g_fontDisplay, res, 15, rc, 1040, ry + 2);
        }
    }
    drawFooter({{"L/R", "Mudar página"}, {"Y", "Fechar histórico"}, {"B", "Voltar"}});
}
static void drawGame(double t) {
    using namespace game;
    drawScoreBar(t);
    Phase ph = g_game.phase;
    if (g_nightActive) {
        auto& st = g_nightSteps[g_nightStep];
        unsigned v = 0; sscanf(st.accent.c_str() + 1, "%x", &v);
        roundedRect(180, 162, 920, 446, 20, C_PANEL, hex(v), 2);
        drawText(g_fontBodyBold, st.badge + "  •  PASSO " + std::to_string(g_nightStep + 1) +
                 " DE " + std::to_string(g_nightSteps.size()), 18, hex(v), W / 2, 198, 1);
        drawSprite(st.spriteKey, W / 2 - 74, 224, 148);
        drawWrapped(g_fontDisplay, st.title, 32, C_TEXT, 230, 404, 820, 40);
        drawWrapped(g_fontBody, st.script, 21, C_TEXT2, 230, 494, 820, 28);
        drawFooter({{"A", "Próximo passo"}, {"-", "Pausar"}});
        return;
    }
    if (ph == Phase::RoleReveal) {
        int seat = g_game.revealQueue[g_game.revealCursor];
        auto& p = g_game.players[seat];
        if (!g_revealShown) {
            drawCurtain(p.name, "Segure o botão da direita (A) até completar o anel.", g_revealHold / 0.65);
            drawFooter({{"Segurar A", "Revelar papel"}, {"-", "Pausar"}});
        } else {
            auto meta = roleMeta(p.role);
            Color c = roleColor(p.role);
            bool isSpy = p.faction == Faction::Spy;
            Color bg = isSpy ? C_SPY_DEEP : C_RES_DEEP;
            Color teamCol = isSpy ? C_SPY : C_RES;
            roundedRect(250, 152, 780, 470, 20, bg, teamCol, 4);
            // Banner gigante de faccao p/ iniciantes a 3m da TV
            roundedRect(280, 166, 720, 44, 12, teamCol, C_FOCUS, 2);
            drawText(g_fontDisplay, isSpy ? "TIME VERMELHO — ESPIÃO" : "TIME AZUL — RESISTÊNCIA",
                     24, C_DARK, W / 2, 189, 1);
            drawSprite(meta.spriteKey, W / 2 - 58, 220, 116);
            drawText(g_fontBodyBold, p.name + ", SEU PAPEL SECRETO:", 17, C_TEXT2, W / 2, 354, 1);
            drawText(g_fontDisplay, meta.name, 40, c, W / 2, 396, 1);
            drawWrapped(g_fontBody, meta.summary, 18, C_TEXT, 300, 442, 680, 24);
            auto know = knowledgeFor(p, g_game.players);
            std::string line = know.headline;
            if (!know.known.empty()) {
                line += ": ";
                for (size_t i = 0; i < know.known.size(); i++) { if (i) line += ", "; line += know.known[i].name; }
            }
            roundedRect(290, 518, 700, 78, 12, C_HEADER, C_FOCUS, 2);
            drawWrapped(g_fontBodyBold, line, 18, C_FOCUS, 310, 544, 660, 24);
            drawFooter({{"A", "Memorizei, esconder"}, {"-", "Pausar"}});
        }
        return;
    }
    if (ph == Phase::TeamProposal) {
        MissionConfig mc; currentMissionConfig(g_game, mc);
        auto& leader = g_game.players[g_game.leaderIndex];
        roundedRect(64, 146, 1152, 38, 10, C_PANEL, C_LINE, 1);
        std::string ribbon = leader.isBot
            ? (leader.name + " (CPU) está escolhendo a equipe da Missão " + std::to_string(g_game.missionIndex + 1) + "...")
            : ("LÍDER " + leader.name + ": convoque " + std::to_string(mc.teamSize) + " agentes (" +
               std::to_string(g_game.proposedTeam.size()) + "/" + std::to_string(mc.teamSize) + ")");
        drawText(g_fontDisplay, ribbon, 20, C_TEXT, 86, 166);
        int rightX = 1196;
        if (g_timerOption > 0) {
            int remSec = std::max(0, int(ceil(g_timerRem)));
            char tbuf[32];
            if (g_timerPaused) snprintf(tbuf, sizeof(tbuf), "PAUSADO %02d:%02d", remSec / 60, remSec % 60);
            else if (remSec == 0) snprintf(tbuf, sizeof(tbuf), "TEMPO ESGOTADO!");
            else snprintf(tbuf, sizeof(tbuf), "DEBATE %02d:%02d", remSec / 60, remSec % 60);
            bool urgent = !g_timerPaused && remSec <= 10;
            bool warn = !g_timerPaused && remSec <= 30;
            Color tCol = urgent ? C_SPY : (warn ? C_AMBER : C_GREEN);
            if (urgent && int(t * 4.0) % 2 == 0) tCol = C_FOCUS;
            int tw = textWidth(g_fontBodyBold, tbuf, 16) + 28;
            roundedRect(rightX - tw, 151, tw, 28, 10, urgent ? C_SPY_DEEP : C_HEADER, tCol, 2);
            drawText(g_fontBodyBold, tbuf, 16, urgent ? C_TEXT : tCol, rightX - tw / 2, 166, 1);
            rightX -= tw + 14;
        }
        if (g_controlMode > 0) {
            std::string padInfo = std::to_string(g_vib.connectedCount()) + "/8 controles";
            drawText(g_fontBodyBold, padInfo, 16, C_CMD, rightX, 166, 2);
        } else if (mc.failsRequired > 1) {
            drawText(g_fontBodyBold, "Missão 4 exige 2 sabotagens!", 16, C_AMBER, rightX, 166, 2);
        }
        drawPlayerGrid(leader.isBot ? -1 : g_gridFocus, g_game.proposedTeam, C_RES, {}, 192, t, 0);
        if (g_timerOption > 0)
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar"}, {"X", "Pausar tempo"}, {"Y", "Histórico"}});
        else
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar equipe"}, {"Y", "Histórico"}, {"-", "Pausar"}});
        return;
    }
    if (ph == Phase::TeamVote) {
        if (g_game.voteBannerActive) {
            // v0.5.0: Revelacao dos votos DIRETO NOS CARDS DA MESA (verde APROVOU / vermelho REJEITOU)!
            auto& vr = g_game.lastVoteResult;
            Color barBg = vr.approved ? hex(0x0B2A1A) : C_SPY_DEEP;
            Color barCol = vr.approved ? C_GREEN : C_SPY;
            roundedRect(64, 146, 1152, 38, 10, barBg, barCol, 2);
            std::string msg = (vr.approved ? "EQUIPE APROVADA!  " : "EQUIPE REJEITADA!  ")
                + std::to_string(vr.approvals) + " Aprovaram  x  " + std::to_string(vr.rejections) + " Rejeitaram";
            drawText(g_fontDisplay, msg, 20, barCol, 86, 166);
            if (!vr.approved) {
                drawText(g_fontBodyBold, "Rejeições: " + std::to_string(g_game.consecutiveRejections) + "/5",
                         17, C_AMBER, 1196, 166, 2);
            } else {
                drawText(g_fontBodyBold, "Veja quem aprovou ou rejeitou!", 16, C_TEXT2, 1196, 166, 2);
            }
            drawPlayerGrid(-1, vr.teamIds, C_RES, {}, 192, t, 2);
            drawFooter({{"A", vr.approved ? "Ir à missão" : "Próximo líder"}, {"Y", "Histórico"}, {"-", "Pausar"}});
            return;
        }
        // Em Multi-Controle com 2+ controles conectados, mostra a mesa ao vivo enquanto todos votam simultaneamente!
        if (g_controlMode > 0 && g_vib.connectedCount() >= 2) {
            roundedRect(64, 146, 1152, 38, 10, C_PANEL, C_CMD, 1);
            if (g_controlMode == 2) {
                drawText(g_fontDisplay, "VOTAÇÃO EM DUPLAS (C1..C4): Esq (A) Aprova/(B) Rejeita  •  Dir (X) Aprova/(Y) Rejeita",
                         17, C_TEXT, 86, 166);
            } else {
                drawText(g_fontDisplay, "VOTAÇÃO SIMULTÂNEA (" + std::to_string(g_vib.connectedCount()) +
                         "/8 CONTROLES): cada controle aperta (A) Aprovar ou (B) Rejeitar!", 18, C_TEXT, 86, 166);
            }
            drawPlayerGrid(-1, g_game.proposedTeam, C_RES, {}, 192, t, 1);
            drawFooter({{"A", "Aprovar (seu controle)"}, {"B", "Rejeitar (seu controle)"}, {"Y", "Histórico"}, {"-", "Pausar"}});
            return;
        }
        // v0.5.0: Modo Na Sala (Joinha ao Vivo / Modo Juiz) — 3..2..1..VOTEM! + marca rapido quem rejeitou!
        if (g_voteStyle == 0) {
            double el = std::max(0.0, t - g_phaseStart);
            if (!g_roomVoteReady && el < 2.6) {
                int step = int(el / 0.65); // 0->3, 1->2, 2->1, 3->VOTEM!
                if (step != g_roomVoteCountBeep) {
                    g_roomVoteCountBeep = step;
                    if (step < 3) { g_sfx.play(Sfx::Tick); g_vib.pulseAll(VibPattern::Short); }
                    else { g_sfx.play(Sfx::Convoke); g_vib.pulseAll(VibPattern::Double); }
                }
                roundedRect(220, 168, 840, 420, 22, C_PANEL, step >= 3 ? C_GREEN : C_FOCUS, 3);
                drawText(g_fontBodyBold, "VOTAÇÃO AO VIVO NA SALA — PREPARE O JOINHA!", 20, C_TEXT2, W / 2, 226, 1);
                std::string team;
                for (size_t i = 0; i < g_game.proposedTeam.size(); i++) {
                    if (i) team += ", ";
                    team += g_game.players[g_game.proposedTeam[i]].name;
                }
                drawText(g_fontBodyBold, "Equipe proposta: " + team, 22, C_CMD, W / 2, 268, 1);
                const char* big = step == 0 ? "3" : (step == 1 ? "2" : (step == 2 ? "1" : "VOTEM AGORA!"));
                drawText(g_fontDisplay, big, step >= 3 ? 64 : 112, step >= 3 ? C_GREEN : C_FOCUS, W / 2, 396, 1);
                drawText(g_fontBody, "Joinha pra cima = APROVA   •   Joinha pra baixo = REJEITA", 19, C_TEXT2, W / 2, 526, 1);
                drawFooter({{"A", "Pular contagem"}, {"-", "Pausar"}});
                return;
            }
            g_roomVoteReady = true;
            roundedRect(64, 146, 1152, 38, 10, C_PANEL, C_GREEN, 2);
            drawText(g_fontDisplay, "VOTAÇÃO NA SALA: aperte (A) em quem REJEITOU (joinha pra baixo), depois (+)", 18, C_TEXT, 86, 166);
            drawPlayerGrid(g_gridFocus, g_game.proposedTeam, C_RES, {}, 192, t, 2);
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Alternar Aprovou/Rejeitou"}, {"+", "Confirmar votos"}, {"Y", "Histórico"}});
            return;
        }
        if (g_voteCursor < int(g_voteQueue.size())) {
            int seat = g_voteQueue[g_voteCursor];
            if (g_voteCurtain) {
                std::string team;
                for (size_t i = 0; i < g_game.proposedTeam.size(); i++) { if (i) team += ", "; team += g_game.players[g_game.proposedTeam[i]].name; }
                drawCurtain(g_game.players[seat].name, "Equipe proposta: " + team);
                drawFooter({{"A", "Votar em segredo"}, {"Y", "Histórico"}, {"-", "Pausar"}});
            } else {
                roundedRect(240, 182, 800, 390, 20, C_PANEL, C_BORDER, 2);
                drawText(g_fontDisplay, g_game.players[seat].name + ", seu voto secreto", 36, C_TEXT, W / 2, 248, 1);
                roundedRect(310, 326, 300, 130, 16, hex(0x0B2A1A), C_GREEN, 3);
                drawButtonCross(380, 391, 'A', 15); drawText(g_fontDisplay, "APROVO", 30, C_GREEN, 496, 392, 1);
                roundedRect(670, 326, 300, 130, 16, C_SPY_DEEP, C_SPY, 3);
                drawButtonCross(740, 391, 'B', 15); drawText(g_fontDisplay, "REJEITO", 30, C_SPY, 856, 392, 1);
                drawFooter({{"A", "Aprovar"}, {"B", "Rejeitar"}});
            }
        } else {
            drawText(g_fontDisplay, "Contando os votos...", 36, C_TEXT, W / 2, 330, 1);
            drawFooter({{"-", "Pausar"}});
        }
        return;
    }
    if (ph == Phase::MissionExecution) {
        if (g_missionCursorUi < int(g_missionQueueUi.size())) {
            int seat = g_missionQueueUi[g_missionCursorUi];
            if (g_missionCurtain) {
                drawCurtain(g_game.players[seat].name, "Você foi à missão. Jogue sua carta em segredo.");
                drawFooter({{"A", "Abrir terminal"}, {"-", "Pausar"}});
            } else {
                // v0.3.6 ANTI-COLA (v1.1.7): duas cartas sempre IDENTICAS visualmente
                // com ordem esquerda/direita sorteada, evitando vazar faccao pelo layout!
                roundedRect(190, 168, 900, 434, 20, C_PANEL, C_BORDER, 2);
                drawText(g_fontDisplay, g_game.players[seat].name + " — TERMINAL DE MISSÃO", 30, C_TEXT, W / 2, 214, 1);
                drawText(g_fontBody, "Use Esquerda/Direita para escolher e aperte (A) para confirmar.", 18, C_TEXT2, W / 2, 250, 1);

                bool leftIsSuccess = !g_missionSwapped;
                for (int side = 0; side < 2; side++) {
                    bool isSuccess = (side == 0) ? leftIsSuccess : !leftIsSuccess;
                    int cx = side == 0 ? 300 : 680;
                    int cy = 286, cw = 300, ch = 264;
                    bool f = (g_missionChoice == side);
                    if (f) focusGlow(cx, cy, cw, ch, 16);
                    roundedRect(cx, cy, cw, ch, 16, isSuccess ? C_RES_DEEP : C_SPY_DEEP,
                                f ? C_FOCUS : (isSuccess ? C_RES : C_SPY), f ? 4 : 2);
                    drawSprite(isSuccess ? "card_success" : "card_sabotage", cx + cw / 2 - 58, cy + 32, 116);
                    drawText(g_fontDisplay, isSuccess ? "SUCESSO" : "SABOTAR", 30,
                             isSuccess ? C_RES : C_SPY, cx + cw / 2, cy + 186, 1);
                    drawText(g_fontBodyBold, f ? "APERTE (A) PARA ENVIAR" : "SELECIONE COM D-PAD", 15,
                             f ? C_FOCUS : C_TEXT2, cx + cw / 2, cy + 228, 1);
                }
                drawFooter({{"D-Pad", "Escolher carta"}, {"A", "Confirmar envio"}});
            }
        } else {
            drawText(g_fontDisplay, "A missão está acontecendo...", 36, C_TEXT, W / 2, 330, 1);
            drawFooter({{"-", "Pausar"}});
        }
        return;
    }
    if (ph == Phase::MissionReveal) {
        bool ok = g_game.missionRevealOutcome == Faction::Resistance;
        int n = int(g_game.missionRevealCards.size());
        const double kShuffleDur = 1.8;
        double elapsed = std::max(0.0, t - g_phaseStart);
        bool shuffling = elapsed < kShuffleDur;
        if (shuffling) {
            int sTick = int(elapsed / 0.52);
            if (sTick != g_shuffleLastSound) {
                g_shuffleLastSound = sTick;
                g_sfx.play(Sfx::Shuffle);
                g_vib.pulseAll(VibPattern::Short);
            }
            drawText(g_fontDisplay, "EMBARALHANDO CARTAS EM SEGREDO...", 36, C_FOCUS, W / 2, 188, 1);
            drawText(g_fontBody, "A ordem é misturada para ninguém saber quem jogou o quê.", 20, C_TEXT2, W / 2, 226, 1);
            double prog = elapsed / kShuffleDur;
            double spread = sin(prog * 3.14159265);
            for (int i = 0; i < n; i++) {
                double base = W / 2 - n * 82 + i * 164;
                double orbX = sin(elapsed * 9.5 + i * 1.65) * 150.0 * spread;
                double orbY = cos(elapsed * 8.0 + i * 2.1) * 34.0 * spread;
                int x = int(base * (1.0 - spread * 0.55) + (W / 2 - 72) * (spread * 0.55) + orbX);
                int y = 266 + int(orbY);
                roundedRect(x, y, 144, 214, 16, C_CARD, C_FOCUS, 3);
                drawSprite("deep_cover", x + 22, y + 36, 100);
                drawText(g_fontDisplay, "?", 28, C_FOCUS, x + 72, y + 174, 1);
            }
            drawFooter({{"Y", "Histórico"}, {"-", "Pausar"}});
            return;
        }
        int shown = std::min(n, int((elapsed - kShuffleDur) / 1.2) + 1);
        if (shown > g_missionRevealLastShown && shown <= n) {
            g_missionRevealLastShown = shown;
            bool isSuc = g_game.missionRevealCards[shown - 1] == 1;
            int cardX = W / 2 - n * 82 + (shown - 1) * 164 + 72;
            g_fx.pulse(cardX, 365, isSuc ? C_RES : C_SPY, 130, 0.45);
            if (!isSuc) {
                g_sfx.play(Sfx::Sabotage);
                g_fx.shake(11.0, 0.32);
                g_vib.pulseAll(VibPattern::LongStrong);
            } else {
                g_sfx.play(Sfx::Success);
                g_vib.pulseAll(VibPattern::Short);
            }
        }
        drawText(g_fontDisplay, "MISSÃO " + std::to_string(g_game.missionIndex + 1) +
                 (shown >= n ? (ok ? " — SUCESSO DA RESISTÊNCIA!" : " — SABOTADA PELOS ESPIÕES!") : " — REVELANDO CARTAS..."),
                 38, shown >= n ? (ok ? C_RES : C_SPY) : C_FOCUS, W / 2, 188, 1);
        for (int i = 0; i < n; i++) {
            int x = W / 2 - n * 82 + i * 164;
            bool success = g_game.missionRevealCards[i] == 1;
            bool vis = i < shown;
            roundedRect(x, 250, 144, 214, 16, vis ? (success ? C_RES_DEEP : C_SPY_DEEP) : C_CARD,
                        vis ? (success ? C_RES : C_SPY) : C_LINE, 3);
            drawSprite(vis ? (success ? "card_success" : "card_sabotage") : "deep_cover", x + 22, 286, 100);
            drawText(g_fontDisplay, vis ? (success ? "SUCESSO" : "SABOTAGEM") : "?", 18,
                     vis ? (success ? C_RES : C_SPY) : C_MUTED, x + 72, 424, 1);
        }
        if (shown >= n)
            drawText(g_fontBodyBold, std::to_string(g_game.missionRevealSabotages) + " sabotagem(ns). " +
                     (g_game.missionRevealFailsRequired > 1 ? "Esta missão precisava de 2 para falhar." : ""),
                     22, C_TEXT, W / 2, 514, 1);
        drawFooter({{"A", shown >= n ? "Continuar" : "Aguarde revelar..."}, {"Y", "Histórico"}, {"-", "Pausar"}});
        return;
    }
    if (ph == Phase::Assassination) {
        auto& assassin = g_game.players[g_game.assassinId];
        roundedRect(64, 148, 1152, 36, 10, C_SPY_DEEP, C_SPY, 2);
        drawText(g_fontDisplay, assassin.isBot
                 ? ("TIRO FINAL: " + assassin.name + " (CPU) está mirando no Comandante...")
                 : ("TIRO FINAL — " + assassin.name + ": descubra o Comandante (1 tiro só)!"),
                 20, C_TEXT, 86, 167);
        drawPlayerGrid(assassin.isBot ? -1 : g_gridFocus, {}, C_SPY, {g_game.assassinId}, 192, t, false);
        drawFooter({{"D-Pad", "Mirar"}, {"A", "Atirar"}, {"Y", "Histórico"}, {"-", "Pausar"}});
        return;
    }
    if (ph == Phase::GameOver) {
        bool blue = g_game.winner == Faction::Resistance;
        drawSprite(blue ? "resistance_shield" : "spy_mask", W / 2 - 54, 152, 108);
        drawText(g_fontDisplay, blue ? "A RESISTÊNCIA VENCEU!" : "OS ESPIÕES VENCERAM!", 42,
                 blue ? C_RES : C_SPY, W / 2, 284, 1);
        const char* why = "";
        switch (g_game.winReason) {
            case WinReason::FiveRejections: why = "Cinco equipes rejeitadas seguidas."; break;
            case WinReason::ThreeSabotagedMissions: why = "Três missões sabotadas."; break;
            case WinReason::ThreeSuccessfulMissions: why = "Três missões de sucesso."; break;
            case WinReason::CommanderAssassinated: why = "O Assassino acertou o Comandante!"; break;
            case WinReason::AssassinationMissed: why = "O Assassino errou o tiro."; break;
            default: break;
        }
        drawText(g_fontBody, why, 21, C_TEXT2, W / 2, 326, 1);
        int n = int(g_game.players.size());
        int cols = n <= 6 ? 3 : (n <= 8 ? 4 : 5);
        int gw = (1152 - (cols - 1) * 14) / cols;
        for (int i = 0; i < n; i++) {
            int col = i % cols, r = i / cols;
            int x = 64 + col * (gw + 14), y = 362 + r * 124;
            auto& p = g_game.players[i];
            auto meta = roleMeta(p.role);
            roundedRect(x, y, gw, 110, 12, p.faction == Faction::Spy ? C_SPY_DEEP : C_RES_DEEP, roleColor(p.role), 2);
            drawSprite(meta.spriteKey, x + 12, y + 23, 64);
            drawText(g_fontDisplay, p.name, 20, C_TEXT, x + 86, y + 38);
            drawText(g_fontBodyBold, meta.shortName, 17, roleColor(p.role), x + 86, y + 72);
        }
        drawFooter({{"A", "Revanche"}, {"Y", "Histórico"}, {"B", "Voltar ao menu"}});
        return;
    }
    drawText(g_fontDisplay, "Preparando a mesa...", 34, C_TEXT, W / 2, 330, 1);
    drawFooter({{"-", "Pausar"}});
}
static void drawPause() {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({3, 5, 10, 230}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(350, 114, 580, 492, 22, C_PANEL, C_FOCUS, 3);
    drawText(g_fontDisplay, "PAUSA", 38, C_TEXT, W / 2, 162, 1);
    roundedRect(408, 194, 464, 32, 16, hex(0x0B2E22), C_GREEN, 1);
    drawText(g_fontBodyBold, "PARTIDA SALVA AUTOMATICAMENTE", 14, hex(0x86EFAC), W / 2, 211, 1);
    struct PItem { const char* label; Color acc; };
    PItem items[4] = {
        {"CONTINUAR PARTIDA", C_GREEN},
        {"REGRAS E CONFIGURAÇÕES", C_CMD},
        {"SALVAR E IR AO MENU", C_AMBER},
        {"ENCERRAR PARTIDA", C_SPY},
    };
    for (int i = 0; i < 4; i++) {
        int y = 250 + i * 82;
        bool f = g_pauseFocus == i;
        if (f) focusGlow(406, y, 468, 66, 14, items[i].acc);
        roundedRect(406, y, 468, 66, 14, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : items[i].acc, f ? 3 : 2);
        roundedRect(408, y + 2, 10, 62, 4, items[i].acc, items[i].acc, 0);
        drawText(g_fontDisplay, items[i].label, 21, f ? C_FOCUS : C_TEXT, W / 2, y + 34, 1);
        addHit(406, y, 468, 66, HIT_PAUSE_ITEM, i);
    }
}

// ---------- modais de atualizacao (mantidos da 0.2.4 + Touch) ----------
static void drawModalShell(Color accent) {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
    setColor({3, 5, 10, 224}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(280, 210, 720, 300, 20, C_PANEL, accent, 2);
}
static void drawModalButton(int x, int y, int w, const std::string& label, bool primary) {
    roundedRect(x, y, w, 60, 12, primary ? C_GREEN : C_CARD, primary ? C_GREEN : C_LINE, 1);
    std::string text = label; char letter = 0;
    if (label.size() > 4 && label[0] == '(' && label[2] == ')') { letter = label[1]; text = label.substr(4); }
    int tw = textWidth(g_fontDisplay, text, 22);
    int startX = x + (w - tw - (letter ? 66 : 0)) / 2;
    if (letter) drawButtonCross(startX + 26, y + 30, letter, 13, primary ? C_DARK : C_FOCUS);
    drawText(g_fontDisplay, text, 22, primary ? C_DARK : C_TEXT, startX + (letter ? 66 : 0), y + 31);
    addHit(x, y, w, 60, letter == 'B' ? HIT_MODAL_B : HIT_MODAL_A, 0);
}
static void drawInstalling(double t) {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "INSTALANDO ATUALIZAÇÃO", 32, C_TEXT, W / 2, 282, 1);
    drawText(g_fontBody, "Trocando o arquivo do jogo. Não feche o Switch.", 18, C_TEXT2, W / 2, 332, 1);
    int dots = int(t * 2) % 4; std::string d = "Aguarde";
    for (int i = 0; i < dots; i++) d += ".";
    drawText(g_fontBody, d, 17, C_FOCUS, W / 2, 386, 1);
    roundedRect(420, 424, 440, 10, 5, C_CARD, C_CARD, 0);
    int px = 420 + int((sin(t * 2.2) * 0.5 + 0.5) * 320);
    roundedRect(px, 424, 120, 10, 5, C_FOCUS, C_FOCUS, 0);
}
static void drawDownloadModal() {
    drawModalShell(C_FOCUS);
    if (g_updateDone) {
        drawText(g_fontDisplay, "Atualização instalada!", 34, C_GREEN, W / 2, 282, 1);
        drawText(g_fontBody, "Versão v" + g_remoteVersion + " instalada no arquivo do jogo.", 19, C_TEXT, W / 2, 336, 1);
        int resta = std::max(0, 3 - int(elapsedSec() - g_updateDoneAt));
        drawText(g_fontBody, "O jogo reabre sozinho em " + std::to_string(resta) + "s, já na versão nova.", 17, C_TEXT2, W / 2, 372, 1);
        drawModalButton(500, 412, 280, "(A) REABRIR AGORA", true);
        return;
    }
    const char* phase = g_dlStatus.state == DownloadState::Verifying ? "Conferindo o arquivo..."
        : g_dlStatus.state == DownloadState::Installing ? "Instalando a versão nova..." : "Baixando atualização...";
    drawText(g_fontDisplay, phase, 32, C_TEXT, W / 2, 262, 1);
    if (!g_dlStatus.step.empty())
        drawText(g_fontBodyBold, g_dlStatus.step, 19, C_FOCUS, W / 2, 302, 1);
    double frac = g_dlStatus.total > 0 ? double(g_dlStatus.downloaded) / double(g_dlStatus.total) : 0;
    if (frac > 1) frac = 1;
    roundedRect(360, 330, 560, 28, 14, C_CARD, C_LINE, 1);
    if (frac > 0) roundedRect(364, 334, int(552 * frac), 20, 10, C_GREEN, C_GREEN, 0);
    char buf[128];
    snprintf(buf, sizeof(buf), "%.1f de %.1f MB  (%d%%)", g_dlStatus.downloaded / 1048576.0,
             g_dlStatus.total / 1048576.0, int(frac * 100));
    drawText(g_fontBody, buf, 18, C_TEXT2, W / 2, 392, 1);
    drawText(g_fontBody, "Não feche o jogo. O botão de baixo (B) cancela.", 15, C_MUTED, W / 2, 452, 1);
}
static void drawUpdateFailedModal() {
    drawModalShell(hex(0xEF4444));
    drawText(g_fontDisplay, "A atualização não deu certo", 32, C_TEXT, W / 2, 262, 1);
    drawText(g_fontBodyBold, g_updateFailStep, 19, C_FOCUS, W / 2, 306, 1);
    // ultima linha util do detalhe (passo/erro exatos), cortada p/ caber
    std::string last = g_updateFailDetail;
    size_t nl = last.find_last_not_of("\n");
    if (nl != std::string::npos) last = last.substr(0, nl + 1);
    size_t p = last.rfind('\n');
    if (p != std::string::npos) last = last.substr(p + 1);
    if (last.size() > 88) last = last.substr(0, 88);
    drawText(g_fontBody, last, 15, C_TEXT2, W / 2, 344, 1);
    drawText(g_fontBody, "Seu jogo atual continua intacto. O log já foi enviado sozinho.", 16, C_TEXT, W / 2, 382, 1);
    drawModalButton(330, 412, 300, "(A) ENVIAR LOG DE NOVO", true);
    drawModalButton(660, 412, 240, "(B) FECHAR", false);
}
static void drawUpdateModal() {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "Nova versão disponível", 34, C_TEXT, W / 2, 282, 1);
    drawText(g_fontBody, "A v" + g_remoteVersion + " chegou. Baixar agora?", 20, C_TEXT, W / 2, 336, 1);
    drawText(g_fontBody, "Baixa, instala e reabre sozinho na versão nova.", 16, C_TEXT2, W / 2, 370, 1);
    drawModalButton(370, 412, 240, "(A) SIM", true);
    drawModalButton(670, 412, 240, "(B) AGORA NÃO", false);
}
static void drawPendingModal() {
    drawModalShell(C_GREEN);
    if (g_installTimedOut && !g_installDone) {
        drawText(g_fontDisplay, "A instalação demorou demais", 32, C_FOCUS, W / 2, 282, 1);
        drawText(g_fontBody, "Seu jogo atual continua intacto.", 19, C_TEXT, W / 2, 336, 1);
        drawText(g_fontBody, "Veja Rede — diagnóstico ou tente abrir de novo.", 16, C_TEXT2, W / 2, 370, 1);
        drawModalButton(500, 412, 280, "(A) IR AO MENU", true);
        return;
    }
    drawText(g_fontDisplay, "Atualizado para v" + g_pendingVersion + "!", 34, C_GREEN, W / 2, 282, 1);
    drawText(g_fontBody, "Instalado no arquivo do seu atalho.", 19, C_TEXT, W / 2, 336, 1);
    drawText(g_fontBody, "O jogo reabre sozinho já na versão nova.", 17, C_TEXT2, W / 2, 370, 1);
    drawModalButton(500, 412, 280, "(A) REABRIR AGORA", true);
}
// ---------- fluxo da partida ----------
static void enterPhase() {
    using namespace game;
    g_phaseStart = elapsedSec(); g_botActed = false; g_botTimer = elapsedSec();
    g_gridFocus = g_game.leaderIndex >= 0 ? g_game.leaderIndex : 0;
    g_revealHold = 0.0; g_revealHoldLocked = true;
    g_missionRevealLastShown = 0;
    g_shuffleLastSound = -1;
    g_timerRem = double(timerSecondsForOption(g_timerOption));
    g_timerPaused = false;
    g_timerLastBeep = -1;
    g_roomVoteCountBeep = -1;
    g_roomVoteReady = false;
    g_historyOpen = false;
    if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
        for (auto& p : g_game.players) if (p.isBot) castVote(g_game, p.id, botVote(g_game, p.id, g_rng));
        bool liveMulti = (g_controlMode > 0 && g_vib.connectedCount() >= 2);
        if (!liveMulti && g_voteStyle == 0) {
            // Modo Na Sala (joinha ao vivo): todos humanos comecam APROVOU (1);
            // quem segura o controle so marca quem deu joinha pra baixo e aperta (+).
            for (auto& p : g_game.players) if (!p.isBot) g_game.votes[p.id] = 1;
            g_voteQueue.clear();
            g_voteCursor = 0; g_voteCurtain = false;
            g_gridFocus = 0;
        } else {
            g_voteQueue.clear();
            for (auto& p : g_game.players) if (!p.isBot && g_game.votes[p.id] < 0) g_voteQueue.push_back(p.id);
            g_voteCursor = 0; g_voteCurtain = true;
            if (g_voteQueue.empty() && allVotesCast(g_game)) resolveVote(g_game);
        }
    }
    if (g_game.phase == Phase::MissionExecution) {
        int planned = 0;
        for (int id : g_game.missionQueue) {
            auto& p = g_game.players[id];
            if (p.isBot) {
                bool success = botMissionCard(g_game, id, g_rng, planned);
                if (!success) planned++;
                submitMissionCard(g_game, id, success);
            }
        }
        g_missionQueueUi.clear();
        for (int i = 0; i < int(g_game.missionQueue.size()); i++)
            if (!g_game.players[g_game.missionQueue[i]].isBot && g_game.missionCards[i] < 0)
                g_missionQueueUi.push_back(g_game.missionQueue[i]);
        g_missionCursorUi = 0; g_missionCurtain = true;
        g_missionSwapped = (g_rng() & 1) != 0;
        g_missionChoice = -1;
        if (g_missionQueueUi.empty() && allMissionCardsIn(g_game)) resolveMission(g_game, g_rng);
    }
    if (g_game.phase == Phase::Assassination) {
        g_sfx.play(Sfx::Sabotage);
        g_fx.shake(10.0, 0.35);
        g_vib.pulseAll(VibPattern::LongStrong);
    }
    if (g_game.phase == Phase::GameOver) {
        bool blue = g_game.winner == Faction::Resistance;
        g_sfx.play(blue ? Sfx::Victory : Sfx::Defeat);
        g_fx.burst(W / 2, 260, blue ? C_RES : C_SPY, 40);
        g_vib.pulseAll(blue ? VibPattern::Double : VibPattern::LongStrong);
    }
    autoSave();
}
static void afterPhaseChange(game::Phase before) {
    if (g_game.phase != before) enterPhase(); else autoSave();
}
static void botStep() {
    using namespace game;
    double now = elapsedSec();
    if (g_botActed || now - g_botTimer < 1.4) return;
    Phase ph = g_game.phase;
    if (ph == Phase::TeamProposal && g_game.players[g_game.leaderIndex].isBot) {
        auto team = botProposeTeam(g_game, g_game.leaderIndex, g_rng);
        g_game.proposedTeam.clear();
        for (int id : team) toggleTeamMember(g_game, id);
        g_botActed = true; g_botTimer = now; // mostra a equipe 1.4s, depois confirma
        autoSave();
    } else if (ph == Phase::TeamProposal && g_botActed) {
        // nao chega aqui (botActed tratado abaixo)
    }
    if (ph == Phase::Assassination && g_game.assassinId >= 0 && g_game.players[g_game.assassinId].isBot) {
        int target = botAssassinationTarget(g_game, g_game.assassinId, g_rng);
        if (target >= 0) {
            Phase before = g_game.phase;
            assassinate(g_game, target); g_botActed = true; clearSave(); afterPhaseChange(before);
        }
    }
}
// confirmacao tardia do lider bot (segundo tempo)
static void botConfirmStep() {
    using namespace game;
    if (g_game.phase == Phase::TeamProposal && g_botActed &&
        g_game.players[g_game.leaderIndex].isBot && elapsedSec() - g_botTimer > 1.6) {
        Phase before = g_game.phase;
        if (confirmTeam(g_game)) afterPhaseChange(before);
        g_botActed = false;
    }
}
static int gridCols() { int n = int(g_game.players.size()); return std::max(1, (n + 1) / 2); }
static void gridMove(u64 down) {
    int n = int(g_game.players.size()), cols = gridCols();
    if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) g_gridFocus = std::min(n - 1, g_gridFocus + 1);
    if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) g_gridFocus = std::max(0, g_gridFocus - 1);
    if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) g_gridFocus = std::min(n - 1, g_gridFocus + cols);
    if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) g_gridFocus = std::max(0, g_gridFocus - cols);
}
// votos simultaneos de TODOS os controles conectados (P1..P8 em multi / C1..C4 em duplas)
static void simultaneousInput(PadState* pads) {
    using namespace game;
    if (g_controlMode == 0) return;
    bool liveMulti = g_vib.connectedCount() >= 2;
    int startPad = liveMulti ? 0 : 1;
    for (int i = startPad; i < 8; i++) {
        u64 d = padGetButtonsDown(&pads[i]);
        if (!d) continue;
        if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
            if (g_controlMode == 1) {
                int seat = i;
                if (seat < int(g_game.players.size()) && !g_game.players[seat].isBot && g_game.votes[seat] < 0) {
                    if (d & HidNpadButton_A) { castVote(g_game, seat, true); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & HidNpadButton_B) { castVote(g_game, seat, false); vibrateForPlayer(seat, VibPattern::Short); }
                }
            } else {
                for (int half = 0; half < 2; half++) {
                    int seat = i * 2 + half;
                    if (seat >= int(g_game.players.size()) || g_game.players[seat].isBot || g_game.votes[seat] >= 0) continue;
                    u64 yes = half == 0 ? HidNpadButton_A : HidNpadButton_X;
                    u64 no = half == 0 ? HidNpadButton_B : HidNpadButton_Y;
                    if (d & yes) { castVote(g_game, seat, true); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & no) { castVote(g_game, seat, false); vibrateForPlayer(seat, VibPattern::Short); }
                }
            }
            // tira da fila quem ja votou pelo proprio controle
            while (g_voteCursor < int(g_voteQueue.size()) &&
                   g_game.votes[g_voteQueue[g_voteCursor]] >= 0) { g_voteCursor++; g_voteCurtain = true; }
            if (allVotesCast(g_game) && !g_game.voteBannerActive) {
                resolveVote(g_game);
                if (!g_game.lastVoteResult.approved) g_fx.shake(8.0, 0.25);
                autoSave();
            }
        }
    }
}

int main(int argc, char* argv[]) {
    g_bootTick = armGetSystemTick();
    g_rng.seed(unsigned(armGetSystemTick() ^ (armGetSystemTick() >> 32)));
    mkdir("sdmc:/switch/the-resistance", 0777);
    g_log = fopen("sdmc:/switch/the-resistance/diagnostico-nativo.log", "w");
    logLine(std::string("=== The Resistance NATIVO v") + kVersion + " ===");
    char buf[256];
    snprintf(buf, sizeof(buf), "memoria usada=%.1fMiB total=%.1fMiB appletType=%d",
             memUsedMiB(), memTotalMiB(), int(appletGetAppletType()));
    logLine(buf);
    g_argv0 = (argc > 0 && argv[0]) ? argv[0] : "";
    logLine(std::string("argv0=") + (g_argv0.empty() ? "?" : g_argv0));
    // v0.3.3 launcher A/B: principal le a chave e abre o slot ativo.
    if (updateLauncherChainload(g_argv0, argc > 1 && argv[1] ? argv[1] : "")) {
        logLine("launcher: abrindo slot ativo pela chave; saindo p/ chainload");
        if (g_log) fclose(g_log);
        return 0;
    }
    logLine(std::string("romfsInit rc=") + std::to_string(unsigned(romfsInit())));
    updateNetEarlyInit();
    padConfigureInput(8, HidNpadStyleSet_NpadStandard);
    PadState pads[8];
    padInitialize(&pads[0], HidNpadIdType_No1, HidNpadIdType_Handheld);
    for (int i = 1; i < 8; i++) padInitialize(&pads[i], HidNpadIdType(i));
    PadState& pad = pads[0];
    loadConfig();
    g_vib.init(g_rumble);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { logLine(std::string("SDL_Init FALHOU: ") + SDL_GetError()); return 1; }
    g_sfx.init();
    // v0.3.6: Modo Dock (TV 1080p) + Portatil (720p) perfeitos com escala logica 1280x720 nitida
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_Window* win = SDL_CreateWindow("The Resistance", 0, 0, W, H, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!win) return 1;
    g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!g_ren) { logLine(std::string("renderer FALHOU: ") + SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(g_ren, W, H);
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
    drawBackdrop(); SDL_RenderPresent(g_ren);
    bool f1 = g_fontDisplay.load("romfs:/fonts/display.ttf");
    bool f2 = g_fontBody.load("romfs:/fonts/body.ttf");
    bool f3 = g_fontBodyBold.load("romfs:/fonts/body-bold.ttf");
    snprintf(buf, sizeof(buf), "fontes display=%d body=%d bold=%d", f1, f2, f3);
    logLine(buf);
    { FILE* sf = fopen(kSavePath, "rb"); if (sf) { g_hasSave = true; fclose(sf); } }
    updateCleanupLegacy(g_argv0);
    if (updateRolledBack()) { g_pendingModal = true; g_pendingVersion = "anterior (a nova falhava ao abrir)"; }
    if (updateHasPending()) {
        g_installing = true; g_installStart = elapsedSec();
        pthread_t th;
        if (pthread_create(&th, nullptr, installThread, nullptr) == 0) pthread_detach(th);
        else { g_installDone = true; g_installOk = false; g_installTimedOut = true; }
    }
    bool updateStarted = false, running = true, bootOkMarked = false;
    long frames = 0;
    double lastFrameSec = elapsedSec();
    double lastHeartbeat = 0, fpsWindowStart = elapsedSec(); long fpsWindowFrames = 0; double fps = 0;

    while (appletMainLoop() && running) {
        u64 touchDown = 0;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_FINGERDOWN) {
                int tx = int(ev.tfinger.x * W);
                int ty = int(ev.tfinger.y * H);
                for (int i = int(g_hits.size()) - 1; i >= 0; i--) {
                    const auto& hb = g_hits[i];
                    if (tx >= hb.x && tx <= hb.x + hb.w && ty >= hb.y && ty <= hb.y + hb.h) {
                        if (hb.kind == HIT_BLOCK) break;
                        if (hb.kind == HIT_TITLE_ITEM) { g_titleFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_RULES_TAB) { g_rulesTab = hb.arg; }
                        else if (hb.kind == HIT_CONFIG_ITEM) { g_configFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_SETUP_ITEM) { g_setupFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_SETUP_TAB) { g_setupTab = hb.arg; g_setupFocus = 0; g_sfx.play(Sfx::Move); }
                        else if (hb.kind == HIT_SETUP_START) { touchDown |= HidNpadButton_Plus; }
                        else if (hb.kind == HIT_GRID_CARD) { g_gridFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_PAUSE_ITEM) { g_pauseFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_MODAL_A) { touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_MODAL_B) { touchDown |= HidNpadButton_B; }
                        else if (hb.kind == HIT_BACK) { touchDown |= HidNpadButton_B; }
                        else if (hb.kind == HIT_ADVANCE) { touchDown |= HidNpadButton_Plus; }
                        else if (hb.kind == HIT_HISTORY) { touchDown |= HidNpadButton_Y; }
                        break;
                    }
                }
            }
        }
        double nowSec = elapsedSec();
        double dt = std::min(0.05, std::max(0.0, nowSec - lastFrameSec));
        lastFrameSec = nowSec;
        g_fx.update(dt);

        for (int i = 0; i < 8; i++) padUpdate(&pads[i]);
        g_vib.update();
        u64 down = padGetButtonsDown(&pad) | touchDown;
        u64 held = padGetButtons(&pad);
        if (down) g_clicks++;
        using namespace game;

        if (!bootOkMarked && !g_installing && frames > 30) { updateBootOk(); bootOkMarked = true; }
        if (g_installing) {
            // sem entrada durante a instalacao
        } else if (g_pendingModal) {
            if (down & HidNpadButton_A) {
                if (g_installTimedOut && !g_installDone) { g_pendingModal = false; g_installTimedOut = false; }
                else { updateRelaunchInstalled(); running = false; }
            }
        } else if (g_updateFailed) {
            if (down & HidNpadButton_A) { updateSendInstallLog(); toast("Log enviado. Obrigado!", 4); g_updateFailed = false; }
            else if (down & HidNpadButton_B) g_updateFailed = false;
        } else if (g_downloading) {
            if (g_updateDone) { if (down & HidNpadButton_A) { updateRelaunchInstalled(); running = false; } }
            else if (down & HidNpadButton_B) updateDownloadCancel();
        } else if (g_updateModal) {
            if (down & HidNpadButton_A) {
                g_updateModal = false; g_updateAnswered = true;
                if (updateDownloadStart(g_updateInfo, g_argv0)) { g_downloading = true; g_updateDone = false; }
                else toast("Não consegui começar a atualização. O jogo segue normal.", 5);
            } else if (down & HidNpadButton_B) { g_updateModal = false; g_updateAnswered = true; }
        } else if (g_historyOpen) {
            int totalPages = std::max(1, (int(g_game.history.size()) + 6) / 7);
            if (down & (HidNpadButton_B | HidNpadButton_Y)) g_historyOpen = false;
            else if (down & (HidNpadButton_L | HidNpadButton_Left)) g_historyPage = std::max(0, g_historyPage - 1);
            else if (down & (HidNpadButton_R | HidNpadButton_Right)) g_historyPage = std::min(totalPages - 1, g_historyPage + 1);
        } else if (g_paused) {
            if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_pauseFocus = (g_pauseFocus + 1) % 4; g_sfx.play(Sfx::Move); }
            if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_pauseFocus = (g_pauseFocus + 3) % 4; g_sfx.play(Sfx::Move); }
            if (down & (HidNpadButton_B | HidNpadButton_Minus)) { g_sfx.play(Sfx::Back); g_paused = false; }
            if (down & HidNpadButton_A) {
                g_sfx.play(Sfx::Confirm);
                if (g_pauseFocus == 0) g_paused = false;
                else if (g_pauseFocus == 1) { g_paused = false; g_screen = SCR_RULES; }
                else if (g_pauseFocus == 2) { autoSave(); g_paused = false; g_screen = SCR_TITLE; g_titleFocus = 0; }
                else { clearSave(); g_hasGame = false; g_paused = false; g_screen = SCR_TITLE; g_titleFocus = 0; toast("Partida encerrada."); }
            }
        } else if (g_screen == SCR_TITLE) {
            auto items = homeItems();
            if (g_titleFocus >= int(items.size())) g_titleFocus = int(items.size()) - 1;
            if (down & (HidNpadButton_Down | HidNpadButton_Right | HidNpadButton_StickLDown | HidNpadButton_StickLRight)) {
                g_titleFocus = std::min(int(items.size()) - 1, g_titleFocus + 1);
                g_sfx.play(Sfx::Move);
            }
            if (down & (HidNpadButton_Up | HidNpadButton_Left | HidNpadButton_StickLUp | HidNpadButton_StickLLeft)) {
                g_titleFocus = std::max(0, g_titleFocus - 1);
                g_sfx.play(Sfx::Move);
            }
            if (down & HidNpadButton_Plus) { g_sfx.play(Sfx::Confirm); g_screen = SCR_SETUP; g_setupTab = 0; g_setupFocus = 0; }
            else if (down & HidNpadButton_Minus) { g_sfx.play(Sfx::Confirm); g_screen = SCR_NET; }
            else if (down & HidNpadButton_B) running = false;
            else if (down & HidNpadButton_A) {
                g_sfx.play(Sfx::Confirm);
                int act = items[std::min(g_titleFocus, int(items.size()) - 1)].action;
                if (act == 0) { g_screen = SCR_SETUP; g_setupTab = 0; g_setupFocus = 0; }
                else if (act == 1) { g_screen = SCR_RULES; g_rulesTab = 0; }
                else if (act == 2) { g_updateAnswered = false; updateCheckForce(); toast("Verificando atualização no GitHub agora..."); }
                else if (act == 5) {
                    if (loadSave()) { g_screen = SCR_GAME; g_revealShown = false; g_nightActive = false; enterPhase(); }
                    else { toast("A partida salva não abriu. Comece uma nova."); clearSave(); }
                }
                else running = false;
            }
        } else if (g_screen == SCR_RULES) {
            if (down & HidNpadButton_R) { g_rulesTab = (g_rulesTab + 1) % 4; g_sfx.play(Sfx::Move); }
            if (down & HidNpadButton_L) { g_rulesTab = (g_rulesTab + 3) % 4; g_sfx.play(Sfx::Move); }
            if (down & HidNpadButton_B) {
                g_sfx.play(Sfx::Back);
                g_screen = g_hasGame && g_game.phase != Phase::GameOver ? SCR_GAME : SCR_TITLE;
            }
            if (g_rulesTab == 3) {
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_configFocus = (g_configFocus + 1) % 7; g_sfx.play(Sfx::Move); }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_configFocus = (g_configFocus + 6) % 7; g_sfx.play(Sfx::Move); }
                if (down & HidNpadButton_A) {
                    g_sfx.play(Sfx::Confirm);
                    if (g_configFocus == 0) { g_rumble = !g_rumble; g_vib.onToggleChanged(g_rumble); saveConfig(); }
                    else if (g_configFocus == 1) { g_controlMode = (g_controlMode + 1) % 3; saveConfig(); }
                    else if (g_configFocus == 2) {
                        g_voteStyle = (g_voteStyle + 1) % 2;
                        saveConfig();
                        toast(std::string("Votação da equipe: ") + kVoteStyleLabels[g_voteStyle], 3);
                    } else if (g_configFocus == 3) {
                        g_themeIdx = (g_themeIdx + 1) % 4;
                        applyTheme(g_themeIdx);
                        saveConfig();
                        toast(std::string("Tema aplicado: ") + kThemeNames[g_themeIdx], 3);
                    } else if (g_configFocus == 4) {
                        g_timerOption = (g_timerOption + 1) % 4;
                        g_timerRem = double(timerSecondsForOption(g_timerOption));
                        g_timerPaused = false;
                        saveConfig();
                        toast(std::string("Cronômetro de debate: ") + kTimerLabels[g_timerOption], 3);
                    } else if (g_configFocus == 5) {
                        if (!g_rumble) toast("A vibração está desligada nas configurações.");
                        else { g_vib.pulse(0, VibPattern::DemoAll); toast("Sentindo os 3 sinais: curto (azul) -> forte (vermelho) -> 2 pulsos (especial)!", 5); }
                    } else { clearSave(); toast("Partida salva apagada."); }
                }
            }
        } else if (g_screen == SCR_SETUP) {
            if (down & HidNpadButton_R) { g_setupTab = (g_setupTab + 1) % 3; g_setupFocus = 0; g_sfx.play(Sfx::Move); }
            else if (down & HidNpadButton_L) { g_setupTab = (g_setupTab + 2) % 3; g_setupFocus = 0; g_sfx.play(Sfx::Move); }
            else if (down & HidNpadButton_B) { g_sfx.play(Sfx::Back); g_screen = SCR_TITLE; }
            else if (down & HidNpadButton_Plus) {
                if (selectedCount() < 5 || selectedCount() > 10) { g_sfx.play(Sfx::Back); toast("Escolha de 5 a 10 jogadores."); }
                else { g_sfx.play(Sfx::Confirm); startNewMatch(); }
            } else if (g_setupTab == 0) {
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_setupFocus = (g_setupFocus + 1) % 6; g_sfx.play(Sfx::Move); }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_setupFocus = (g_setupFocus + 5) % 6; g_sfx.play(Sfx::Move); }
                if (g_setupFocus == 0 && (down & (HidNpadButton_Left | HidNpadButton_StickLLeft))) {
                    adjustPlayerCountTo(selectedCount() - 1); g_sfx.play(Sfx::Confirm);
                } else if (g_setupFocus == 0 && (down & (HidNpadButton_Right | HidNpadButton_StickLRight))) {
                    adjustPlayerCountTo(selectedCount() + 1); g_sfx.play(Sfx::Confirm);
                } else if (down & HidNpadButton_A) {
                    g_sfx.play(Sfx::Confirm);
                    if (g_setupFocus == 0) adjustPlayerCountTo(selectedCount() >= 10 ? 5 : selectedCount() + 1);
                    else if (g_setupFocus == 1) g_setupMode = (g_setupMode == Mode::Complete) ? Mode::Classic : Mode::Complete;
                    else {
                        if (g_setupMode == Mode::Classic) toast("Papéis especiais são do Modo 2 (Completo).");
                        else {
                            bool* flags[4] = {&g_setupOpts.bodyguard, &g_setupOpts.falseCommander,
                                              &g_setupOpts.deepCover, &g_setupOpts.blindSpy};
                            *flags[g_setupFocus - 2] = !*flags[g_setupFocus - 2];
                            auto rec = reconcileRoleOptions(selectedCount(), g_setupMode, g_setupOpts);
                            g_setupOpts = rec.options;
                            if (!rec.warnings.empty()) toast(rec.warnings[0], 5);
                        }
                    }
                }
            } else if (g_setupTab == 1) {
                int prevF = g_setupFocus;
                if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) g_setupFocus = std::min(17, g_setupFocus + 1);
                if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) g_setupFocus = std::max(0, g_setupFocus - 1);
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) g_setupFocus = std::min(17, g_setupFocus + 3);
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) g_setupFocus = std::max(0, g_setupFocus - 3);
                if (g_setupFocus != prevF) g_sfx.play(Sfx::Move);
                if ((down & HidNpadButton_X) && g_setupFocus < 18 && g_sel[g_setupFocus]) {
                    g_botFlag[g_setupFocus] = !g_botFlag[g_setupFocus];
                    g_sfx.play(Sfx::Confirm);
                }
                if (down & HidNpadButton_A) {
                    g_sfx.play(Sfx::Confirm);
                    int f = g_setupFocus;
                    if (g_sel[f] && selectedCount() <= 5) toast("Precisa de pelo menos 5 jogadores.");
                    else if (!g_sel[f] && selectedCount() >= 10) toast("No máximo 10 jogadores.");
                    else g_sel[f] = !g_sel[f];
                }
            } else {
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_setupFocus = (g_setupFocus + 1) % 6; g_sfx.play(Sfx::Move); }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_setupFocus = (g_setupFocus + 5) % 6; g_sfx.play(Sfx::Move); }
                if (down & (HidNpadButton_A | HidNpadButton_Right | HidNpadButton_Left)) {
                    g_sfx.play(Sfx::Confirm);
                    if (g_setupFocus == 0) { g_controlMode = (g_controlMode + 1) % 3; saveConfig(); }
                    else if (g_setupFocus == 1) { g_voteStyle = (g_voteStyle + 1) % 2; saveConfig(); }
                    else if (g_setupFocus == 2) {
                        g_timerOption = (g_timerOption + 1) % 4;
                        g_timerRem = double(timerSecondsForOption(g_timerOption));
                        g_timerPaused = false; saveConfig();
                    } else if (g_setupFocus == 3) {
                        g_themeIdx = (g_themeIdx + 1) % 4;
                        applyTheme(g_themeIdx); saveConfig();
                    } else if (g_setupFocus == 4) {
                        g_rumble = !g_rumble; g_vib.onToggleChanged(g_rumble); saveConfig();
                    } else if (g_setupFocus == 5) {
                        if (!g_rumble) toast("A vibração está desligada.");
                        else { g_vib.pulse(0, VibPattern::DemoAll); toast("Sentindo os 3 sinais: curto (azul) -> forte (vermelho) -> 2 pulsos (especial)!", 5); }
                    }
                }
            }
        } else if (g_screen == SCR_NET) {
            if (down & HidNpadButton_B) { g_sfx.play(Sfx::Back); g_screen = SCR_TITLE; }
        } else if (g_screen == SCR_GAME) {
            bool secretOpen = (g_game.phase == Phase::RoleReveal && g_revealShown) ||
                              (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive && g_voteStyle == 1 && !g_voteCurtain && !(g_controlMode > 0 && g_vib.connectedCount() >= 2)) ||
                              (g_game.phase == Phase::MissionExecution && !g_missionCurtain);
            if (!secretOpen && (down & HidNpadButton_Minus)) { g_sfx.play(Sfx::Back); g_paused = true; g_pauseFocus = 0; autoSave(); }
            else if (!secretOpen && g_game.phase != Phase::RoleReveal && !g_nightActive && (down & HidNpadButton_Y)) {
                g_sfx.play(Sfx::Confirm);
                g_historyOpen = true;
                g_historyPage = std::max(0, (int(g_game.history.size()) - 1) / 7);
            } else {
                simultaneousInput(pads);
                botStep(); botConfirmStep();
                Phase ph = g_game.phase;
                if (g_nightActive) {
                    if (down & HidNpadButton_A) {
                        g_sfx.play(Sfx::Confirm);
                        g_nightStep++;
                        if (g_nightStep >= int(g_nightSteps.size())) {
                            g_nightActive = false;
                            enterPhase();
                        }
                    }
                } else if (ph == Phase::RoleReveal) {
                    int seat = g_game.revealQueue[g_game.revealCursor];
                    if (!g_revealShown) {
                        if (!(held & HidNpadButton_A)) {
                            g_revealHoldLocked = false;
                            g_revealHold = 0.0;
                        } else if (!g_revealHoldLocked) {
                            g_revealHold += dt;
                            if (g_revealHold >= 0.65) {
                                g_revealShown = true;
                                g_revealHold = 0.0;
                                g_revealHoldLocked = true;
                                g_sfx.play(Sfx::RevealCard);
                                if (g_revealVibratedFor != seat) {
                                    g_revealVibratedFor = seat;
                                    vibrateForPlayer(seat, patternForRole(g_game.players[seat].role));
                                }
                            }
                        }
                    } else if (down & HidNpadButton_A) {
                        g_sfx.play(Sfx::Confirm);
                        g_revealShown = false;
                        g_revealHold = 0.0;
                        g_revealHoldLocked = true;
                        Phase before = ph;
                        confirmRevealSeen(g_game);
                        if (g_game.phase != before) {
                            // ritual olhos fechados antes da primeira equipe
                            g_nightSteps = nightNarrationSteps(g_game.mode, g_game.roleOptions);
                            g_nightStep = 0; g_nightActive = true; autoSave();
                        } else autoSave();
                    }
                } else if (ph == Phase::TeamProposal) {
                    if (g_timerOption > 0 && !g_timerPaused && g_timerRem > 0.0) {
                        g_timerRem = std::max(0.0, g_timerRem - dt);
                        int remSec = int(ceil(g_timerRem));
                        if (remSec <= 10 && remSec > 0 && remSec != g_timerLastBeep) {
                            g_timerLastBeep = remSec;
                            g_sfx.play(Sfx::Tick);
                        } else if (remSec == 0 && g_timerLastBeep != 0) {
                            g_timerLastBeep = 0;
                            g_sfx.play(Sfx::Sabotage);
                            g_vib.pulseAll(VibPattern::Double);
                        }
                    }
                    if (!g_game.players[g_game.leaderIndex].isBot) {
                        int prevG = g_gridFocus;
                        gridMove(down);
                        if (g_gridFocus != prevG) g_sfx.play(Sfx::Move);
                        if (g_timerOption > 0 && (down & HidNpadButton_X)) {
                            g_timerPaused = !g_timerPaused;
                            g_sfx.play(Sfx::Confirm);
                        }
                        if (down & HidNpadButton_A) {
                            if (toggleTeamMember(g_game, g_gridFocus)) {
                                bool nowIn = std::find(g_game.proposedTeam.begin(), g_game.proposedTeam.end(), g_gridFocus) != g_game.proposedTeam.end();
                                g_sfx.play(nowIn ? Sfx::Convoke : Sfx::Back);
                                int cols = gridCols();
                                int gw = (1152 - (cols - 1) * 16) / cols;
                                int cx = 64 + (g_gridFocus % cols) * (gw + 16) + gw / 2;
                                int cy = 192 + (g_gridFocus / cols) * (198 + 18) + 99;
                                g_fx.pulse(cx, cy, nowIn ? C_RES : C_MUTED, 95, 0.36);
                                // Vibra individualmente o controle do primo convocado!
                                if (g_controlMode > 0) vibrateForPlayer(g_gridFocus, VibPattern::Short);
                                else g_vib.pulse(0, VibPattern::Short);
                            }
                            autoSave();
                        }
                        if (down & HidNpadButton_Plus) {
                            Phase before = ph;
                            if (confirmTeam(g_game)) { g_sfx.play(Sfx::Confirm); afterPhaseChange(before); }
                            else { g_sfx.play(Sfx::Back); toast("A equipe ainda não está cheia."); }
                        }
                    }
                } else if (ph == Phase::TeamVote) {
                    if (g_game.voteBannerActive) {
                        if (down & HidNpadButton_A) {
                            g_sfx.play(Sfx::Confirm);
                            Phase before = ph;
                            finishVoteBanner(g_game);
                            if (g_game.phase == Phase::GameOver) clearSave();
                            afterPhaseChange(before);
                        }
                    } else if (!(g_controlMode > 0 && g_vib.connectedCount() >= 2) && g_voteStyle == 0) {
                        if (!g_roomVoteReady) {
                            if (down & HidNpadButton_A) { g_roomVoteReady = true; g_sfx.play(Sfx::Confirm); }
                        } else {
                            int prevG = g_gridFocus;
                            gridMove(down);
                            if (g_gridFocus != prevG) g_sfx.play(Sfx::Move);
                            if (down & HidNpadButton_A) {
                                if (g_gridFocus >= 0 && g_gridFocus < int(g_game.players.size())) {
                                    if (g_game.players[g_gridFocus].isBot) {
                                        g_sfx.play(Sfx::Back);
                                        toast("O voto do BOT já foi definido automaticamente.");
                                    } else {
                                        g_game.votes[g_gridFocus] = (g_game.votes[g_gridFocus] == 1) ? 0 : 1;
                                        g_sfx.play(g_game.votes[g_gridFocus] == 1 ? Sfx::Confirm : Sfx::Back);
                                        g_vib.pulse(0, VibPattern::Short);
                                    }
                                }
                            }
                            if (down & HidNpadButton_Plus) {
                                resolveVote(g_game);
                                if (!g_game.lastVoteResult.approved) { g_sfx.play(Sfx::Sabotage); g_fx.shake(8.0, 0.25); }
                                else g_sfx.play(Sfx::Success);
                                g_vib.pulseAll(g_game.lastVoteResult.approved ? VibPattern::Short : VibPattern::LongStrong);
                                autoSave();
                            }
                        }
                    } else if (!(g_controlMode > 0 && g_vib.connectedCount() >= 2) && g_voteCursor < int(g_voteQueue.size())) {
                        int seat = g_voteQueue[g_voteCursor];
                        if (g_voteCurtain) { if (down & HidNpadButton_A) { g_sfx.play(Sfx::Confirm); g_voteCurtain = false; } }
                        else if (down & (HidNpadButton_A | HidNpadButton_B)) {
                            castVote(g_game, seat, (down & HidNpadButton_A) != 0);
                            g_sfx.play(Sfx::Confirm);
                            vibrateForPlayer(seat, VibPattern::Short);
                            g_voteCursor++; g_voteCurtain = true;
                            while (g_voteCursor < int(g_voteQueue.size()) &&
                                   g_game.votes[g_voteQueue[g_voteCursor]] >= 0) g_voteCursor++;
                            if (allVotesCast(g_game)) {
                                resolveVote(g_game);
                                if (!g_game.lastVoteResult.approved) { g_sfx.play(Sfx::Sabotage); g_fx.shake(8.0, 0.25); }
                                else g_sfx.play(Sfx::Success);
                            }
                            autoSave();
                        }
                    }
                } else if (ph == Phase::MissionExecution) {
                    if (g_missionCursorUi < int(g_missionQueueUi.size())) {
                        int seat = g_missionQueueUi[g_missionCursorUi];
                        if (g_missionCurtain) {
                            if (down & HidNpadButton_A) {
                                g_sfx.play(Sfx::Confirm);
                                g_missionCurtain = false;
                                g_missionSwapped = (g_rng() & 1) != 0;
                                g_missionChoice = -1;
                            }
                        } else {
                            if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) { g_missionChoice = 0; g_sfx.play(Sfx::Move); }
                            else if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) { g_missionChoice = 1; g_sfx.play(Sfx::Move); }
                            else if ((down & HidNpadButton_A) && g_missionChoice >= 0) {
                                bool leftIsSuccess = !g_missionSwapped;
                                bool success = (g_missionChoice == 0) ? leftIsSuccess : !leftIsSuccess;
                                if (!success && g_game.players[seat].faction == Faction::Resistance) {
                                    g_sfx.play(Sfx::Back);
                                    toast("Protocolo bloqueado: time azul só envia SUCESSO.");
                                } else {
                                    submitMissionCard(g_game, seat, success);
                                    g_sfx.play(Sfx::Confirm);
                                    vibrateForPlayer(seat, VibPattern::Short);
                                    g_missionCursorUi++; g_missionCurtain = true; g_missionChoice = -1;
                                    if (allMissionCardsIn(g_game)) {
                                        resolveMission(g_game, g_rng);
                                        g_phaseStart = elapsedSec();
                                        g_missionRevealLastShown = 0;
                                        g_shuffleLastSound = -1;
                                    }
                                    autoSave();
                                }
                            }
                        }
                    }
                } else if (ph == Phase::MissionReveal) {
                    int nCards = int(g_game.missionRevealCards.size());
                    if ((down & HidNpadButton_A) && g_missionRevealLastShown >= nCards) {
                        g_sfx.play(Sfx::Confirm);
                        Phase before = ph;
                        finishMissionReveal(g_game);
                        if (g_game.phase == Phase::GameOver) clearSave();
                        afterPhaseChange(before);
                    }
                } else if (ph == Phase::Assassination) {
                    if (g_game.assassinId >= 0 && !g_game.players[g_game.assassinId].isBot) {
                        int prevG = g_gridFocus;
                        gridMove(down);
                        if (g_gridFocus != prevG) g_sfx.play(Sfx::Move);
                        if (down & HidNpadButton_A) {
                            Phase before = ph;
                            if (g_gridFocus == g_game.assassinId) { g_sfx.play(Sfx::Back); toast("Você não pode atirar em si mesmo."); }
                            else if (assassinate(g_game, g_gridFocus)) { clearSave(); afterPhaseChange(before); }
                            else { g_sfx.play(Sfx::Back); toast("Esse alvo não vale. Escolha alguém do time azul... se souber quem é."); }
                        }
                    }
                } else if (ph == Phase::GameOver) {
                    if (down & HidNpadButton_A) { // revanche, mesmo elenco
                        g_sfx.play(Sfx::Confirm);
                        std::vector<int> fam; std::vector<bool> bots;
                        for (auto& p : g_game.players) { fam.push_back(p.familyId); bots.push_back(p.isBot); }
                        Mode m = g_game.mode; RoleOptions o = g_game.roleOptions;
                        g_game = GameState(); g_game.mode = m; g_game.roleOptions = o;
                        g_game.players = makePlayers(fam, bots);
                        if (startMatch(g_game, g_rng)) {
                            g_revealShown = false; g_revealVibratedFor = -1; g_nightActive = false;
                            g_revealHold = 0.0; g_revealHoldLocked = true;
                            g_phaseStart = elapsedSec(); autoSave();
                        }
                    }
                    if (down & HidNpadButton_B) { g_sfx.play(Sfx::Back); g_screen = SCR_TITLE; g_hasGame = false; }
                }
            }
        }

        g_hits.clear();
        double t = elapsedSec();
        drawBackdrop(t);
        if (g_screen == SCR_TITLE) drawTitle(t);
        else if (g_screen == SCR_RULES) drawRules();
        else if (g_screen == SCR_SETUP) drawSetup();
        else if (g_screen == SCR_NET) drawNet();
        else drawGame(t);
        g_fx.render();
        if (g_historyOpen) drawHistoryOverlay();
        if (g_paused) drawPause();
        if (g_installing) drawInstalling(t);
        else if (g_pendingModal) drawPendingModal();
        else if (g_updateFailed) drawUpdateFailedModal();
        else if (g_downloading) drawDownloadModal();
        else if (g_updateModal) drawUpdateModal();
        if (!g_toast.empty() && t < g_toastUntil) {
            int tw = std::min(textWidth(g_fontBodyBold, g_toast, 18) + 52, 1100);
            roundedRect((W - tw) / 2, 596, tw, 44, 12, hex(0x14532D), C_GREEN, 2);
            drawText(g_fontBodyBold, g_toast, 18, hex(0xDCFCE7), W / 2, 619, 1);
        }
        SDL_RenderPresent(g_ren);
        frames++; fpsWindowFrames++;

        if (g_installing && g_installDone) {
            g_installing = false;
            if (g_installOk) { g_pendingModal = true; g_pendingVersion = g_installVersion; g_installStart = t; }
            else toast("A atualização não instalou. Seu jogo segue normal.", 6);
        } else if (g_installing && t - g_installStart > 25.0) {
            g_installing = false; g_installTimedOut = true; g_pendingModal = true;
        }
        if (g_pendingModal && g_installDone && g_installOk && t - g_installStart >= 3.0) {
            updateRelaunchInstalled(); running = false;
        }
        if (!updateStarted && frames >= 300) { updateStarted = true; updateCheckStart(); }
        UpdateResult ur;
        if (updateCheckPoll(ur)) {
            logLine(std::string("atualizacao: resultado ") + (ur.hasUpdate ? "(OFERECER)" : "(sem oferta)"));
            if (ur.hasUpdate && !g_updateAnswered && g_screen == SCR_TITLE) {
                g_remoteVersion = ur.remoteVersion; g_updateInfo = ur; g_updateModal = true;
            }
        }
        if (g_downloading && !g_updateDone) {
            DownloadStatus ds = updateDownloadPoll();
            g_dlStatus = ds;
            if (ds.state == DownloadState::Done) { g_updateDone = true; g_updateDoneAt = elapsedSec(); }
            else if (ds.state == DownloadState::Failed || ds.state == DownloadState::Cancelled) {
                g_downloading = false;
                if (ds.state == DownloadState::Cancelled)
                    toast("Download cancelado. O jogo segue na versão atual.", 6);
                else {
                    g_updateFailStep = ds.step; g_updateFailDetail = ds.detail;
                    g_updateFailed = true; // tela com passo/erro + enviar log
                }
            }
        }
        if (g_downloading && g_updateDone && elapsedSec() - g_updateDoneAt >= 3.0) { updateRelaunchInstalled(); running = false; }
        if (t - fpsWindowStart >= 1.0) { fps = fpsWindowFrames / (t - fpsWindowStart); fpsWindowStart = t; fpsWindowFrames = 0; }
        if (t - lastHeartbeat >= 5.0) {
            lastHeartbeat = t;
            snprintf(buf, sizeof(buf), "heartbeat cliques=%ld mem=%.1fMiB fps=%.0f tela=%d fase=%d",
                     g_clicks, memUsedMiB(), fps, int(g_screen), g_hasGame ? int(g_game.phase) : -1);
            logLine(buf);
        }
    }
    snprintf(buf, sizeof(buf), "saindo: cliques=%ld mem=%.1fMiB tempo=%.0fs", g_clicks, memUsedMiB(), elapsedSec());
    logLine(buf);
    g_vib.shutdown();
    g_sfx.shutdown();
    updateNetShutdown();
    if (g_log) fclose(g_log);
    uiShutdown();
    SDL_DestroyRenderer(g_ren); SDL_DestroyWindow(win); SDL_Quit(); romfsExit();
    return 0;
}
