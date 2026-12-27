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

static const char* kVersion = "0.7.0";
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
enum Screen { SCR_TITLE, SCR_RULES, SCR_SETUP, SCR_GAME, SCR_NET, SCR_PADTEST };
static Screen g_screen = SCR_TITLE;
static double g_screenChangeAt = -10.0;
static void setScreen(Screen s) { g_screen = s; g_screenChangeAt = elapsedSec(); }

static bool g_introActive = true;
static double g_introStart = 0.0;
static bool g_introSoundPlayed = false;

static bool g_tutorialOpen = false;
static int g_tutorialStep = 0;

static bool g_confirmOpen = false;
static int g_confirmAction = 0; // 1 = Encerrar partida, 2 = Apagar save
static std::string g_confirmTitle, g_confirmSub;

static int g_titleFocus = 0;
static int g_rulesTab = 0;            // 0 regras, 1 papéis, 2 controles, 3 config
static int g_setupTab = 0;            // 0 modo & papéis, 1 primos, 2 sala & config
static int g_configFocus = 0;
static long g_clicks = 0;
static bool g_rumble = true;
static int g_controlMode = 0;         // 0 1 controle, 1 multi, 2 duplas
static int g_themeIdx = 0;            // 0 Sala de Guerra, 1 OLED, 2 Ano Novo, 3 Natal
static int g_timerOption = 0;         // 0 Desligado, 1 2min, 2 3min, 3 5min
static int g_voteStyle = 1;           // 0 Na Sala (joinha ao vivo), 1 Na Mesa (voto discreto -> revela todos)
static int g_volumeLevel = 1;         // 0 Silenciar, 1 Normal, 2 Alto
static bool g_mediatorMode = true;    // Banner de guia/ação atual no topo
static const char* kTimerLabels[4] = {"Desligado", "2 min", "3 min", "5 min"};
static const char* kVoteStyleLabels[2] = {"Na sala (joinha ao vivo)", "Na mesa (voto discreto)"};
static const char* kVolumeLabels[3] = {"Silenciar", "Normal", "Alto"};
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
static bool g_roomVoteReady = false;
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

// ---------- personalização dos primos (nomes swkbd, cor, retrato) + placar família ----------
static std::string g_customNames[18];
static int g_customColor[18];
static int g_customAvatar[18];
static int g_statsResWins = 0, g_statsSpyWins = 0, g_statsGames = 0;
static bool g_statsRecordedForMatch = false;

static void initDefaultProfiles() {
    for (int i = 0; i < 18; i++) {
        g_customNames[i] = game::kFamilyRoster[i];
        g_customColor[i] = i % 10;
        g_customAvatar[i] = i % 10;
    }
}
static std::string playerDisplayName(int famIdx) {
    if (famIdx >= 0 && famIdx < 18 && !g_customNames[famIdx].empty()) return g_customNames[famIdx];
    if (famIdx >= 0 && famIdx < game::kFamilyRosterSize) return game::kFamilyRoster[famIdx];
    return "Agente";
}
static Color playerAccentColor(const game::Player& p) {
    int fi = p.familyId;
    if (fi >= 0 && fi < 18) return C_AVATAR[g_customColor[fi] % 10];
    return C_AVATAR[p.id % 10];
}
static std::string playerAvatarKey(const game::Player& p) {
    int fi = p.familyId;
    int idx = (fi >= 0 && fi < 18) ? (g_customAvatar[fi] % 10) : (p.id % 10);
    return "agent_" + std::to_string(idx);
}
static bool editNameWithSwkbd(const std::string& initial, std::string& out) {
    SwkbdConfig kbd;
    if (R_FAILED(swkbdCreate(&kbd, 0))) return false;
    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetHeaderText(&kbd, "Nome do Agente / Primo");
    swkbdConfigSetGuideText(&kbd, "Digite o nome (até 14 letras)");
    swkbdConfigSetInitialText(&kbd, initial.c_str());
    swkbdConfigSetStringLenMax(&kbd, 14);
    char buf[64] = {0};
    Result rc = swkbdShow(&kbd, buf, sizeof(buf));
    swkbdClose(&kbd);
    if (R_SUCCEEDED(rc) && buf[0] != '\0') {
        out = buf;
        return true;
    }
    return false;
}

// ---------- partida ----------
static std::mt19937 g_rng;
static game::GameState g_game;
static bool g_hasGame = false;
static bool g_hasSave = false;
static bool g_sel[18] = {1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0};
static bool g_botFlag[18] = {};
static int g_setupFocus = 0;
static game::Mode g_setupMode = game::Mode::Complete;
static game::RoleOptions g_setupOpts;
// fluxo na partida
static bool g_preMatchSummary = false;
static bool g_revealShown = false; static double g_revealShownAt = 0.0;
static int g_revealVibratedFor = -1;
static double g_revealHold = 0.0; static bool g_revealHoldLocked = false;
// "Esqueci meu papel" (via Pausa)
static int g_peekStage = 0; // 0=off, 1=escolher jogador, 2=cortina segurar A, 3=mostrando papel
static int g_peekTarget = 0;
static double g_peekShownAt = 0.0;
// Banner diagonal de virada de rodada + animação de coroa + batimento tiro final
static double g_roundBannerUntil = 0.0;
static std::string g_roundBannerText, g_roundBannerSub;
static double g_crownX = W / 2.0, g_crownY = 260.0;
static bool g_crownInit = false;
static double g_lastHeartbeatAt = 0.0;
static double g_padTestFlash[8] = {};
static std::string g_padTestLastBtn[8];

static bool g_nightActive = false; static int g_nightStep = 0;
static std::vector<game::NarrationStep> g_nightSteps;
static int g_gridFocus = 0;
static std::vector<int> g_voteQueue; static int g_voteCursor = 0; static bool g_voteCurtain = false;
static std::vector<int> g_missionQueueUi; static int g_missionCursorUi = 0; static bool g_missionCurtain = false;
static bool g_missionSwapped = false;
static int g_missionChoice = -1;
static int g_missionRevealLastShown = 0;
static bool g_historyOpen = false; static int g_historyPage = 0;
static double g_botTimer = 0; static bool g_botActed = false;
static bool g_paused = false; static int g_pauseFocus = 0;
static double g_phaseStart = 0;

static const char* kSavePath = "sdmc:/switch/the-resistance/partida-salva.txt";
static const char* kConfigPath = "sdmc:/switch/the-resistance/configuracoes.txt";
static const char* kProfilesPath = "sdmc:/switch/the-resistance/primos-perfis.txt";
static const char* kStatsPath = "sdmc:/switch/the-resistance/placar-familia.txt";

static void loadProfiles() {
    initDefaultProfiles();
    FILE* f = fopen(kProfilesPath, "r");
    if (!f) return;
    char line[256];
    int idx = 0;
    while (fgets(line, sizeof(line), f)) {
        if (strncmp(line, "MESA:", 5) == 0) {
            int m = 1, bg = 1, fc = 1, dc = 0, bs = 0;
            if (sscanf(line + 5, "%d %d %d %d %d", &m, &bg, &fc, &dc, &bs) == 5) {
                g_setupMode = (m == 0) ? game::Mode::Classic : game::Mode::Complete;
                g_setupOpts.bodyguard = bg != 0;
                g_setupOpts.falseCommander = fc != 0;
                g_setupOpts.deepCover = dc != 0;
                g_setupOpts.blindSpy = bs != 0;
            }
            continue;
        }
        if (idx < 18) {
            int sel = 0, bot = 0, col = idx % 10, av = idx % 10;
            char nm[64] = {0};
            if (sscanf(line, "%d %d %d %d %63[^\r\n]", &sel, &bot, &col, &av, nm) >= 4) {
                g_sel[idx] = sel != 0;
                g_botFlag[idx] = bot != 0;
                g_customColor[idx] = ((col % 10) + 10) % 10;
                g_customAvatar[idx] = ((av % 10) + 10) % 10;
                if (nm[0] != '\0') g_customNames[idx] = nm;
            }
            idx++;
        }
    }
    fclose(f);
}
static void saveProfiles() {
    std::string tmp = std::string(kProfilesPath) + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w"); if (!f) return;
    for (int i = 0; i < 18; i++) {
        fprintf(f, "%d %d %d %d %s\n", g_sel[i] ? 1 : 0, g_botFlag[i] ? 1 : 0,
                g_customColor[i] % 10, g_customAvatar[i] % 10, g_customNames[i].c_str());
    }
    fprintf(f, "MESA:%d %d %d %d %d\n", g_setupMode == game::Mode::Classic ? 0 : 1,
            g_setupOpts.bodyguard ? 1 : 0, g_setupOpts.falseCommander ? 1 : 0,
            g_setupOpts.deepCover ? 1 : 0, g_setupOpts.blindSpy ? 1 : 0);
    fflush(f); fsync(fileno(f)); fclose(f);
    remove(kProfilesPath); rename(tmp.c_str(), kProfilesPath);
}
static void loadFamilyStats() {
    FILE* f = fopen(kStatsPath, "r"); if (!f) return;
    fscanf(f, "%d %d %d", &g_statsResWins, &g_statsSpyWins, &g_statsGames);
    fclose(f);
}
static void saveFamilyStats() {
    std::string tmp = std::string(kStatsPath) + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w"); if (!f) return;
    fprintf(f, "%d %d %d\n", g_statsResWins, g_statsSpyWins, g_statsGames);
    fflush(f); fsync(fileno(f)); fclose(f);
    remove(kStatsPath); rename(tmp.c_str(), kStatsPath);
}
static void loadConfig() {
    FILE* f = fopen(kConfigPath, "rb"); if (!f) { applyTheme(g_themeIdx); return; }
    int r = 1, c = 0, th = 0, tm = 0, vs = 1, vol = 1, med = 1;
    int got = fscanf(f, "%d %d %d %d %d %d %d", &r, &c, &th, &tm, &vs, &vol, &med);
    if (got >= 1) {
        g_rumble = r != 0;
        if (got >= 2 && c >= 0 && c <= 2) g_controlMode = c;
        if (got >= 3 && th >= 0 && th <= 3) g_themeIdx = th;
        if (got >= 4 && tm >= 0 && tm <= 3) g_timerOption = tm;
        if (got >= 5 && vs >= 0 && vs <= 1) g_voteStyle = vs;
        if (got >= 6 && vol >= 0 && vol <= 2) g_volumeLevel = vol;
        if (got >= 7) g_mediatorMode = med != 0;
    }
    fclose(f);
    applyTheme(g_themeIdx);
    g_sfx.setVolumeLevel(g_volumeLevel);
}
static void saveConfig() {
    std::string tmp = std::string(kConfigPath) + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w"); if (!f) return;
    fprintf(f, "%d %d %d %d %d %d %d\n", g_rumble ? 1 : 0, g_controlMode, g_themeIdx,
            g_timerOption, g_voteStyle, g_volumeLevel, g_mediatorMode ? 1 : 0);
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
    g_preMatchSummary = false;
    g_statsRecordedForMatch = false;
    return true;
}
static int selectedCount() { int c = 0; for (bool b : g_sel) if (b) c++; return c; }
static void startNewMatch() {
    std::vector<int> fam; std::vector<bool> bots;
    for (int i = 0; i < 18; i++) if (g_sel[i]) { fam.push_back(i); bots.push_back(g_botFlag[i]); }
    g_game = game::GameState();
    g_game.mode = g_setupMode; g_game.roleOptions = g_setupOpts;
    g_game.players = game::makePlayers(fam, bots);
    for (auto& p : g_game.players) p.name = playerDisplayName(p.familyId);
    if (!game::startMatch(g_game, g_rng)) { toast("Não consegui começar. Confira o elenco (5 a 10)."); return; }
    saveProfiles();
    g_hasGame = true; g_preMatchSummary = true;
    g_revealShown = false; g_revealVibratedFor = -1;
    g_nightActive = false; g_botActed = false; g_paused = false; g_peekStage = 0;
    g_statsRecordedForMatch = false;
    setScreen(SCR_GAME); g_phaseStart = elapsedSec();
    autoSave();
    logLine("partida: comecou jogadores=" + std::to_string(g_game.players.size()));
}
// Padrão inequívoco v0.7.0: 1 pulso Azul, 2 pulsos Especial Azul, 3 pulsos fortes Espião!
static VibPattern patternForRole(game::Role r) {
    using namespace game;
    if (r == Role::Resistance) return VibPattern::Short;
    if (r == Role::Commander || r == Role::Bodyguard) return VibPattern::Double;
    return VibPattern::TripleSpy;
}
static void vibrateForPlayer(int seat, VibPattern p) {
    if (g_controlMode == 1) g_vib.pulse(seat, p);
    else if (g_controlMode == 2) g_vib.pulse(seat / 2, p, seat % 2);
    else g_vib.pulse(0, p);
}
static void clickFeedback(Sfx sfx = Sfx::Move) {
    g_sfx.play(sfx);
    g_vib.pulse(0, VibPattern::Click);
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
    const int hx = 64, hy = 34, hw = 1152, hh = 104;
    roundedRect(hx, hy, hw, hh, 14, C_HEADER, C_BORDER, 2);
    drawTacticalCorners(hx + 4, hy + 4, hw - 8, hh - 8, 10, C_LINE, 2);

    // Placar Resistencia (esquerda)
    roundedRect(hx + 14, hy + 14, 218, 76, 12, C_RES_DEEP, C_RES, 2);
    drawSprite("resistance_shield", hx + 22, hy + 28, 48);
    drawText(g_fontBodyBold, "RESISTÊNCIA", 15, C_CMD, hx + 78, hy + 34);
    drawText(g_fontDisplay, std::to_string(g_game.resistanceScore) + " / 3", 30, C_TEXT, hx + 78, hy + 65);

    // Placar Espioes (direita)
    roundedRect(hx + hw - 232, hy + 14, 218, 76, 12, C_SPY_DEEP, C_SPY, 2);
    drawSprite("spy_mask", hx + hw - 70, hy + 28, 48);
    drawText(g_fontBodyBold, "ESPIÕES", 15, hex(0xFCA5A5), hx + hw - 80, hy + 34, 2);
    drawText(g_fontDisplay, std::to_string(g_game.spyScore) + " / 3", 30, C_TEXT, hx + hw - 80, hy + 65, 2);

    // 5 Medalhoes de Missao no centro ("Carimbos de Operação")
    const int cy = hy + 38;
    const int spacing = 108;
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
            roundedRect(mx - 46, hy + 1, 92, 17, 6, hex(0x451A03), C_AMBER, 1);
            drawText(g_fontBodyBold, "2 SABOT.", 11, C_FOCUS, mx, hy + 10, 1);
        }

        if (cur) {
            double pulse = 0.70 + 0.30 * sin(t * 4.2);
            Color glow = C_FOCUS; glow.a = Uint8(180 * pulse);
            strokeCircle(mx, cy, 28, 4, glow);
        }
        Color fill = !r.completed ? C_CARD : (r.outcome == game::Faction::Resistance ? C_RES : C_SPY);
        Color rim = cur ? C_FOCUS : (!r.completed ? C_LINE : (r.outcome == game::Faction::Resistance ? hex(0xBAE6FD) : hex(0xFCA5A5)));
        fillCircle(mx, cy, 24, rim);
        fillCircle(mx, cy, 20, fill);
        if (r.completed) {
            drawText(g_fontDisplay, r.outcome == game::Faction::Resistance ? "OK" : "X", 22, C_DARK, mx + g_shakeOx, cy + 1 + g_shakeOy, 1);
        } else {
            drawText(g_fontDisplay, std::to_string(mc.teamSize), 24, cur ? C_FOCUS : C_TEXT, mx + g_shakeOx, cy + 1 + g_shakeOy, 1);
        }
    }

    // Trilha de Rejeicoes estilo Nível de Alerta DEFCON (1 cinza -> 2 amarelo -> 3 laranja -> 4 vermelho piscando -> 5 caveira!)
    const int ry = hy + 82;
    drawText(g_fontBodyBold, "ALERTA:", 14, C_TEXT2, W / 2 - 208, ry, 2);
    Color defconCols[5] = {hex(0x64748B), hex(0xEAB308), hex(0xF97316), hex(0xEF4444), hex(0xDC2626)};
    for (int k = 0; k < 5; k++) {
        int rx = W / 2 - 190 + k * 78;
        bool active = k < g_game.consecutiveRejections;
        bool danger4 = (k == 3 && g_game.consecutiveRejections == 4);
        bool fifth = k == 4;
        Color col = defconCols[k];
        if (danger4 && int(t * 5.0) % 2 == 0) col = C_FOCUS;
        Color fill = active ? col : (fifth ? hex(0x2D0B10) : C_CARD);
        Color border = active ? C_TEXT : (fifth ? C_SPY : C_LINE);
        roundedRect(rx, ry - 12, 68, 24, 10, fill, border, active || fifth ? 2 : 1);
        std::string lbl = fifth ? "5/5!" : (danger4 ? "ÚLT!" : (std::to_string(k + 1) + "/5"));
        drawText(g_fontBodyBold, lbl, 13, active ? C_DARK : (fifth ? hex(0xFCA5A5) : C_MUTED), rx + 34, ry + 1, 1);
    }
    // Relógio HH:MM discreto no canto superior direito da barra
    drawText(g_fontBodyBold, currentClockHHMM(), 13, C_MUTED, hx + hw - 16, hy + 8, 2);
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
static void drawIntro(double t) {
    double el = std::max(0.0, t - g_introStart);
    if (!g_introSoundPlayed) { g_introSoundPlayed = true; g_sfx.play(Sfx::Intro); g_vib.pulseAll(VibPattern::Short); }
    double p = std::min(1.0, el / 0.85);
    double ease = 1.0 - (1.0 - p) * (1.0 - p) * (1.0 - p);
    int leftX = int(-140 + (W / 2 - 220 + 140) * ease);
    int rightX = int(W + 20 - (W + 20 - (W / 2 + 80)) * ease);
    drawSprite("resistance_shield", leftX, 210, 140);
    drawSprite("spy_mask", rightX, 210, 140);
    if (el > 0.65) {
        double flash = std::max(0.0, 1.0 - (el - 0.65) / 0.45);
        if (flash > 0.01) {
            Color fl = C_FOCUS; fl.a = Uint8(flash * 140);
            fillCircle(W / 2, 280, int(180 + (1.0 - flash) * 160), fl);
        }
        drawText(g_fontDisplay, "THE RESISTANCE", 68, C_TEXT, W / 2, 412, 1);
        drawText(g_fontBodyBold, "OPERAÇÃO TÁTICA NA SALA", 20, C_FOCUS, W / 2, 466, 1);
    }
    drawText(g_fontBody, "Aperte (A) para pular", 16, C_MUTED, W / 2, 650, 1);
    if (el >= 2.0) g_introActive = false;
}

static void drawTutorialOverlay() {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({6, 9, 14, 236}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(140, 86, 1000, 520, 20, C_PANEL, C_FOCUS, 3);
    drawTacticalCorners(148, 94, 984, 504, 18, C_FOCUS, 2);
    struct TStep { const char* badge; const char* title; const char* body; const char* spr; Color col; };
    TStep steps[3] = {
        {"PASSO 1 DE 3  •  SEU TIME", "QUEM É VOCÊ NA MESA?",
         "Todos recebem um papel secreto (segure A por 0,65s). Time Azul (Resistência) quer vencer 3 missões. Time Vermelho (Espiões) quer sabotar 3 missões sem ser descoberto!",
         "resistance_shield", C_RES},
        {"PASSO 2 DE 3  •  VOTAÇÃO NA SALA", "DEBATA, ACUSE E VOTE!",
         "Em cada rodada, o Líder escolhe quem vai na missão. Todo mundo vota se APROVA ou REJEITA. O voto é aberto no final para a galera descobrir quem está mentindo!",
         "leader_crown", C_FOCUS},
        {"PASSO 3 DE 3  •  MISSÃO SECRETA", "SUCESSO OU SABOTAGEM!",
         "Apenas quem foi na missão joga uma carta secreta. A Resistência sempre envia SUCESSO. Espiões podem SABOTAR! As cartas são embaralhadas para manter o mistério.",
         "card_sabotage", C_SPY},
    };
    const auto& st = steps[g_tutorialStep % 3];
    roundedRect(430, 114, 420, 34, 17, C_HEADER, st.col, 2);
    drawText(g_fontBodyBold, st.badge, 15, st.col, W / 2, 132, 1);
    drawSprite(st.spr, W / 2 - 74, 168, 148);
    drawText(g_fontDisplay, st.title, 36, C_TEXT, W / 2, 356, 1);
    drawWrapped(g_fontBody, st.body, 22, C_TEXT2, W / 2, 412, 860, 32, 1);
    drawFooter({{"A", g_tutorialStep < 2 ? "Próximo passo" : "Entendi!"}, {"B", "Fechar"}}, 0, elapsedSec());
}

static void drawPadTest(double t) {
    drawPanelShell("Teste e Mapa de Controles (ao vivo)",
                   "Aperte qualquer botão em qualquer controle conectado (Joy-Con, Pro ou Xbox) para acender e vibrar.");
    int cols = 4, gapX = 20, gapY = 20;
    int cw = (1088 - 3 * gapX) / 4, ch = 192;
    for (int i = 0; i < 8; i++) {
        int col = i % cols, row = i / cols;
        int x = 96 + col * (cw + gapX), y = 166 + row * (ch + gapY);
        bool conn = g_vib.isSlotConnected(i) || (i == 0 && g_vib.isSlotConnected(8));
        bool lit = (t - g_padTestFlash[i]) < 0.65;
        Color border = lit ? C_GREEN : (conn ? C_RES : C_LINE);
        Color bg = lit ? hex(0x113621) : (conn ? C_CARD : hex(0x12161E));
        roundedRect(x, y, cw, ch, 16, bg, border, lit ? 4 : 2);
        if (lit) drawTacticalCorners(x - 5, y - 5, cw + 10, ch + 10, 14, C_GREEN, 3);
        std::string slotLbl = (g_controlMode == 2 && i < 4)
            ? ("CONTROLE C" + std::to_string(i + 1))
            : ("CONTROLE P" + std::to_string(i + 1));
        drawText(g_fontDisplay, slotLbl, 21, lit ? C_GREEN : (conn ? C_TEXT : C_MUTED), x + cw / 2, y + 34, 1);
        drawPadIcon(x + cw / 2, y + 92, 2, lit ? C_GREEN : (conn ? C_CMD : C_MUTED), g_controlMode == 2 && i < 4);
        std::string st = lit ? ("BOTÃO: " + g_padTestLastBtn[i]) : (conn ? "CONECTADO" : "Desconectado");
        drawText(g_fontBodyBold, st, 16, lit ? hex(0xDCFCE7) : (conn ? C_CMD : C_MUTED), x + cw / 2, y + 156, 1);
    }
    drawFooter({{"B", "Voltar"}}, 0, t);
}

static void drawTitle(double t) {
    const int cx = W / 2;
    int bob = int(sin(t * 2.2) * 4);

    // Placar Histórico da Família discreto no canto superior esquerdo (se já jogaram)
    if (g_statsGames > 0) {
        std::string stFam = "PLACAR FAMÍLIA  •  AZUL " + std::to_string(g_statsResWins) +
                            " × " + std::to_string(g_statsSpyWins) + " VERM.";
        int fw = textWidth(g_fontBodyBold, stFam, 14) + 32;
        roundedRect(64, 34, fw, 34, 17, C_HEADER, C_BORDER, 1);
        drawText(g_fontBodyBold, stFam, 14, C_TEXT2, 64 + fw / 2, 52, 1);
    }

    // Relógio HH:MM + Pílula de Wi-Fi no canto superior direito (estilo Switch)
    int net = updateNetState();
    Color netCol = net == 1 ? C_GREEN : net == 3 ? C_SPY : C_AMBER;
    if (net == 0 || net == 2) netCol.a = Uint8(255 * (0.65 + 0.35 * sin(t * 4.0)));
    std::string clk = currentClockHHMM();
    std::string st = updateNetStatus();
    std::string topRight = st + "   •   " + clk;
    int pillW = std::min(380, textWidth(g_fontBodyBold, topRight, 15) + 56);
    int pillX = 1216 - pillW, pillY = 34;
    roundedRect(pillX, pillY, pillW, 34, 17, C_HEADER, C_BORDER, 1);
    drawWifiIcon(pillX + 22, pillY + 13, netCol, net == 3);
    drawText(g_fontBodyBold, topRight, 15, net == 1 ? C_TEXT : C_TEXT2, pillX + 44, pillY + 18);

    // Cabeçalho limpo de estúdio (sem subtítulo técnico!)
    drawSprite("resistance_shield", cx - 364, 58 + bob, 102);
    drawSprite("spy_mask", cx + 262, 58 - bob, 102);
    drawText(g_fontDisplay, "THE RESISTANCE", 60, hex(0x0B2840), cx - 3, 112, 1);
    drawText(g_fontDisplay, "THE RESISTANCE", 60, hex(0x450A0A), cx + 3, 112, 1);
    drawText(g_fontDisplay, "THE RESISTANCE", 60, C_TEXT, cx, 109, 1);

    // Cards VERTICAIS lado a lado com sombra projetada + cantoneiras de mira tática + elevação elástica!
    auto items = homeItems();
    int count = int(items.size());
    int gap = count >= 4 ? 22 : 28;
    int cw = count >= 4 ? 264 : 334;
    int ch = 392;
    int totalW = count * cw + (count - 1) * gap;
    int startX = (W - totalW) / 2;
    int baseY = 194;

    static double cardLift[4] = {};
    for (int i = 0; i < count; i++) {
        bool f = g_titleFocus == i;
        double targetLift = f ? -16.0 : 0.0;
        cardLift[i] += (targetLift - cardLift[i]) * 0.22;
        int bx = startX + i * (cw + gap);
        int by = baseY + int(cardLift[i]);

        // Sombra projetada real
        roundedRect(bx + 6, by + 10, cw, ch, 20, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);
        if (f) {
            focusGlow(bx, by, cw, ch, 20, C_FOCUS);
        }

        // Corpo vertical da carta estilo dossiê metálico
        roundedRect(bx, by, cw, ch, 20, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : items[i].accent, f ? 4 : 2);
        roundedRect(bx + 3, by + 3, cw - 6, 174, 17, items[i].headerBg, items[i].headerBg, 0);
        roundedRect(bx + 24, by + 3, cw - 48, 6, 3, items[i].accent, items[i].accent, 0);

        int artSz = 128;
        int artBob = f ? int(sin(t * 3.4) * 5) : 0;
        drawSprite(items[i].sprite, bx + (cw - artSz) / 2, by + 26 + artBob, artSz);

        drawText(g_fontDisplay, items[i].label, count >= 4 ? 24 : 27,
                 f ? C_FOCUS : C_TEXT, bx + cw / 2, by + 214, 1);
        drawWrapped(g_fontBody, items[i].sub, 17, C_TEXT2, bx + cw / 2, by + 254, cw - 34, 24, 1);

        int btnY = by + ch - 56;
        roundedRect(bx + 22, btnY, cw - 44, 40, 20,
                    f ? items[i].accent : hex(0x161E29),
                    f ? C_TEXT : C_BORDER, f ? 2 : 1);
        drawText(g_fontDisplay, f ? "ABRIR  (A)" : "SELECIONAR", 17,
                 f ? C_DARK : C_TEXT2, bx + cw / 2, btnY + 21, 1);

        addHit(bx, by, cw, ch, HIT_TITLE_ITEM, i);
    }
    drawFooter({{"D-Pad", "Escolher"}, {"A", "Abrir"}, {"X", "Tutorial 30s"}, {"+", "Começar"}, {"B", "Sair"}}, 1, t);
}

static void drawRules() {
    drawPanelShell("Regras e configurações", "L e R trocam de aba. B volta.");
    const char* tabs[4] = {"REGRAS", "PAPÉIS", "CONTROLES", "CONFIGURAÇÕES"};
    for (int i = 0; i < 4; i++) {
        int tw = 262, tx = 96 + i * (tw + 14), ty = 138;
        bool active = g_rulesTab == i;
        roundedRect(tx, ty, tw, 46, 12, active ? C_RES : C_TAB, active ? hex(0xBAE6FD) : C_LINE, 2);
        drawText(g_fontDisplay, tabs[i], 19, active ? C_DARK : C_TEXT2, tx + tw / 2, ty + 24, 1);
        addHit(tx, ty, tw, 46, HIT_RULES_TAB, i);
    }
    int bx = 96, by = 204, bw = 1088;
    if (g_rulesTab == 0) {
        struct RuleCard { const char* num; const char* title; const char* desc; const char* spr; Color accent; Color topBg; };
        RuleCard cards[4] = {
            {"PASSO 1", "OBJETIVO",
             "Time Azul vence 3 missões. Time Vermelho sabota 3 missões ou força 5 rejeições seguidas.",
             "resistance_shield", C_RES, hex(0x0B2840)},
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
            drawText(g_fontBodyBold, cards[i].num, 13, C_DARK, cx + 68, by + 24, 1);
            drawSprite(cards[i].spr, cx + (cw - 108) / 2, by + 42, 108);
            drawText(g_fontDisplay, cards[i].title, 22, cards[i].accent, cx + cw / 2, by + 190, 1);
            drawWrapped(g_fontBody, cards[i].desc, 17, C_TEXT, cx + cw / 2, by + 234, cw - 28, 25, 1);
        }
    } else if (g_rulesTab == 1) {
        game::Role roles[8] = {game::Role::Resistance, game::Role::Commander, game::Role::Bodyguard,
            game::Role::Spy, game::Role::Assassin, game::Role::FalseCommander,
            game::Role::DeepCover, game::Role::BlindSpy};
        for (int i = 0; i < 8; i++) {
            int col = i % 2, row = i / 2;
            int rx = bx + col * (bw / 2 + 8), ry = by + row * 102, rw = bw / 2 - 8;
            auto meta = game::roleMeta(roles[i]);
            roundedRect(rx, ry, rw, 92, 12, C_CARD, C_LINE, 1);
            drawSprite(meta.spriteKey, rx + 12, ry + 14, 64);
            drawText(g_fontDisplay, meta.name, 23, roleColor(roles[i]), rx + 90, ry + 26);
            drawWrapped(g_fontBody, meta.summary, 17, C_TEXT2, rx + 90, ry + 56, rw - 104, 21);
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
            int ry = by + i * 60;
            roundedRect(bx, ry, bw, 50, 12, C_CARD, C_LINE, 1);
            if (std::string(rows[i].k) == "A" || std::string(rows[i].k) == "B")
                drawButtonCross(bx + 56, ry + 25, rows[i].k[0], 14);
            else if (std::string(rows[i].k) == "L / R") drawShoulderIcon(bx + 56, ry + 25, "L/R");
            else if (std::string(rows[i].k).rfind("D-Pad", 0) == 0) drawDpadIcon(bx + 56, ry + 25);
            else drawText(g_fontDisplay, rows[i].k, 21, C_FOCUS, bx + 26, ry + 26);
            drawText(g_fontBody, rows[i].d, 19, C_TEXT, bx + 380, ry + 26);
        }
        int ry = by + 5 * 60 + 8;
        roundedRect(bx, ry, bw, 92, 12, hex(0x2B1115), C_SPY, 2);
        drawText(g_fontDisplay, "Vibração inequívoca por facção (individual por controle!)", 24, C_FOCUS, bx + 26, ry + 28);
        drawText(g_fontBodyBold, "1 pulso curto = Resistência (Azul)  •  2 pulsos = Especial Azul  •  3 pulsos fortes = ESPIÃO!",
                 19, C_TEXT, bx + 26, ry + 64);
    } else {
        const char* ctrl[3] = {"1 controle (passa e joga)", "Multi-controle (até 8)", "Duplas (2 por controle)"};
        std::string labels[9] = {"Vibração", "Volume do som", "Controles", "Votação da equipe", "Tema visual",
                                 "Cronômetro", "Modo Mediador (Guia)", "Teste e Mapa de Controles", "Apagar partida salva"};
        std::string values[9] = {
            g_rumble ? "Ligada" : "Desligada",
            kVolumeLabels[g_volumeLevel],
            ctrl[g_controlMode],
            kVoteStyleLabels[g_voteStyle],
            kThemeNames[g_themeIdx],
            kTimerLabels[g_timerOption],
            g_mediatorMode ? "Ligado" : "Desligado",
            "Abrir ao vivo (" + std::to_string(g_vib.connectedCount()) + "/8)",
            g_hasSave ? "Existe uma salva" : "Nenhuma"
        };
        for (int i = 0; i < 9; i++) {
            int ry = by - 6 + i * 46;
            bool f = g_configFocus == i;
            if (f) focusGlow(bx + 40, ry, bw - 80, 40, 10);
            roundedRect(bx + 40, ry, bw - 80, 40, 10, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_LINE, f ? 3 : 1);
            drawText(g_fontDisplay, labels[i], 20, f ? C_FOCUS : C_TEXT, bx + 68, ry + 21);
            int vw = textWidth(g_fontBodyBold, values[i], 16) + 28;
            roundedRect(bx + bw - 68 - vw, ry + 5, vw, 30, 15, C_PANEL, f ? C_FOCUS : C_LINE, 1);
            drawText(g_fontBodyBold, values[i], 16, C_TEXT, bx + bw - 68 - vw / 2, ry + 21, 1);
            addHit(bx + 40, ry, bw - 80, 40, HIT_CONFIG_ITEM, i);
        }
    }
    addHit(64, 634, 1152, 50, HIT_BACK, 0);
    drawFooter({{"L/R", "Trocar aba"}, {"D-Pad", "Navegar"}, {"A", "Selecionar"}, {"B", "Voltar"}}, -1, elapsedSec());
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
    addHit(64, 634, 1152, 50, HIT_BACK, 0);
    drawFooter({{"B", "Voltar"}}, 0, elapsedSec());
}

// ---------- SETUP EM 3 ABAS (Personalização swkbd + cor + retrato + Mesa de Hoje) ----------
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
    saveProfiles();
}

static void drawSetup() {
    int n = selectedCount();
    game::MissionTableRow row; game::missionTable(std::max(5, std::min(10, n)), row);

    roundedRect(64, 34, 1152, 72, 16, C_HEADER, C_BORDER, 2);
    drawText(g_fontDisplay, "PREPARAR MESA", 24, C_TEXT, 86, 70);

    std::string tabs[3] = {
        "1. MODO & PAPÉIS",
        "2. PRIMOS (" + std::to_string(n) + "/10)",
        "3. SALA & CONFIG"
    };
    for (int i = 0; i < 3; i++) {
        int tw = 224, tx = 326 + i * (tw + 14), ty = 48;
        bool active = g_setupTab == i;
        roundedRect(tx, ty, tw, 44, 10, active ? C_RES : C_TAB, active ? hex(0xBAE6FD) : C_BORDER, 2);
        drawText(g_fontDisplay, tabs[i], 16, active ? C_DARK : C_TEXT, tx + tw / 2, ty + 23, 1);
        addHit(tx, ty, tw, 44, HIT_SETUP_TAB, i);
    }

    int startX = 1216 - 172, startY = 48;
    roundedRect(startX, startY, 156, 44, 10, C_GREEN, hex(0x86EFAC), 2);
    drawText(g_fontDisplay, "(+) INICIAR", 16, C_DARK, startX + 78, startY + 23, 1);
    addHit(startX, startY, 156, 44, HIT_SETUP_START, 0);

    int bx = 64, by = 116, bw = 1152, bh = 508;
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
            int ry = iy + i * 78, rh = 68;
            bool f = g_setupFocus == i;
            if (f) focusGlow(ix, ry, iw, rh, 12);
            roundedRect(ix, ry, iw, rh, 12, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_BORDER, f ? 3 : 1);
            int tx = rows[i].sprite.empty() ? ix + 20 : ix + 74;
            if (!rows[i].sprite.empty()) drawSprite(rows[i].sprite, ix + 14, ry + 10, 48);
            drawText(g_fontDisplay, rows[i].label, 20, rows[i].disabled ? C_MUTED : (f ? C_FOCUS : C_TEXT), tx, ry + 23);
            drawText(g_fontBody, rows[i].sub, 15, rows[i].disabled ? hex(0x526072) : C_TEXT2, tx, ry + 48);
            int badgeW = i <= 1 ? 404 : 156;
            int px = ix + iw - badgeW - 16;
            bool isOn = (i <= 1) || (rows[i].value == "ATIVADO" && !rows[i].disabled);
            roundedRect(px, ry + 16, badgeW, 36, 8, isOn ? hex(0x0E2A44) : hex(0x1E293B),
                        isOn ? rows[i].col : hex(0x475569), 2);
            drawText(g_fontDisplay, rows[i].value, 16, isOn ? C_TEXT : C_MUTED, px + badgeW / 2, ry + 35, 1);
            addHit(ix, ry, iw, rh, HIT_SETUP_ITEM, i);
        }
        drawFooter({{"D-Pad", "Navegar"}, {"A", "Alternar"}, {"L/R", "Trocar Aba"}, {"+", "Iniciar Partida"}, {"B", "Voltar"}}, 3, elapsedSec());
    } else if (g_setupTab == 1) {
        drawText(g_fontBodyBold, "ELENCO (" + std::to_string(n) +
                 "/10)  •  (A) Na Mesa  •  (Y) Renomear  •  (-) Cor/Foto  •  (X) Bot CPU", 16, C_FOCUS, ix, iy + 10);
        int cols = 3, gapX = 14, gapY = 10;
        int cw = (iw - gapX * (cols - 1)) / cols, ch = 64;
        int seatOf[18]; int seatIdx = 0;
        for (int i = 0; i < 18; i++) seatOf[i] = g_sel[i] ? (++seatIdx) : 0;
        for (int i = 0; i < 18; i++) {
            int col = i % cols, r = i / cols;
            int px = ix + col * (cw + gapX), py = iy + 30 + r * (ch + gapY);
            bool on = g_sel[i], f = g_setupFocus == i;
            if (f) focusGlow(px, py, cw, ch, 11);
            Color pCol = C_AVATAR[g_customColor[i] % 10];
            roundedRect(px, py, cw, ch, 11, f ? C_CARD_FOCUS : (on ? hex(0x182738) : hex(0x12161E)),
                        f ? C_FOCUS : (on ? pCol : C_LINE), f ? 3 : (on ? 2 : 1));
            fillCircle(px + 30, py + ch / 2, 22, on ? pCol : hex(0x334155));
            drawSprite("agent_" + std::to_string(g_customAvatar[i] % 10), px + 10, py + ch / 2 - 20, 40);
            std::string nm = playerDisplayName(i);
            drawText(g_fontDisplay, nm, 22, on ? C_TEXT : C_MUTED, px + 60, py + 23);
            std::string sub = on ? ("#" + std::to_string(seatOf[i]) + "  •  " + std::string(kColorNames[g_customColor[i] % 10])) : "FORA DA MESA";
            drawText(g_fontBodyBold, sub, 13, on ? pCol : hex(0x526072), px + 60, py + 47);
            if (on) {
                int botX = px + cw - 92, botY = py + 16;
                roundedRect(botX, botY, 82, 32, 7, g_botFlag[i] ? hex(0x312E81) : hex(0x064E3B),
                            g_botFlag[i] ? hex(0x818CF8) : C_GREEN, 2);
                drawText(g_fontBodyBold, g_botFlag[i] ? "[CPU]" : "HUMANO", 12, C_TEXT, botX + 41, botY + 17, 1);
            }
            addHit(px, py, cw, ch, HIT_SETUP_ITEM, i);
        }
        drawFooter({{"A", "Na Mesa"}, {"Y", "Renomear"}, {"-", "Cor/Foto"}, {"X", "Bot"}, {"+", "Iniciar"}}, 4, elapsedSec());
    } else {
        const char* ctrl[3] = {"1 CONTROLE (PASSA E JOGA)", "MULTI-CONTROLE (ATÉ 8)", "DUPLAS (2 POR CONTROLE)"};
        struct Row { std::string label, value, sub; };
        Row rows[7] = {
            {"ESQUEMA DE CONTROLES NO SWITCH", ctrl[g_controlMode],
             "Multi-Controle e Duplas votam simultaneamente com (A)/(B) nos próprios controles!"},
            {"MODO DE VOTAÇÃO DA EQUIPE", kVoteStyleLabels[g_voteStyle],
             "Na mesa: todos os cards visíveis + voto discreto -> revela todos! Na sala: joinha ao vivo."},
            {"CRONÔMETRO DE DEBATE", kTimerLabels[g_timerOption],
             "Mantém a discussão dinâmica na convocação. Aperte (X) para pausar/retomar na rodada."},
            {"TEMA VISUAL", kThemeNames[g_themeIdx],
             "Sala de Guerra (WAR) padrão em grafite/aço, ou OLED Clássico, Ano Novo e Natal."},
            {"VOLUME DO SOM / MODO MEDIADOR", std::string(kVolumeLabels[g_volumeLevel]) + "  •  " + (g_mediatorMode ? "Guia ON" : "Guia OFF"),
             "Aperte (A) muda volume (Silenciar/Normal/Alto). Aperte (X) alterna o Guia de Ação no topo."},
            {"VIBRAÇÃO (1 AZUL / 2 ESP. / 3 ESPIÃO)", g_rumble ? "LIGADA" : "DESLIGADA",
             "1 pulso curto = Resistência  •  2 pulsos = Especial Azul  •  3 pulsos fortes = ESPIÃO!"},
            {"TESTE DE CONTROLES & VIBRAÇÃO", "ABRIR TESTE AO VIVO (" + std::to_string(g_vib.connectedCount()) + "/8)",
             "Abre o mapa ao vivo dos 8 controles ou aperte (X) aqui para sentir os 3 sinais de vibração."},
        };
        for (int i = 0; i < 7; i++) {
            int ry = iy - 4 + i * 67, rh = 60;
            bool f = g_setupFocus == i;
            if (f) focusGlow(ix, ry, iw, rh, 11);
            roundedRect(ix, ry, iw, rh, 11, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_BORDER, f ? 3 : 1);
            drawText(g_fontDisplay, rows[i].label, 18, f ? C_FOCUS : C_TEXT, ix + 18, ry + 20);
            drawText(g_fontBody, rows[i].sub, 14, C_TEXT2, ix + 18, ry + 43);
            int badgeW = 368;
            int px = ix + iw - badgeW - 14;
            roundedRect(px, ry + 12, badgeW, 36, 8, hex(0x0E2A44), C_CMD, 2);
            drawText(g_fontDisplay, rows[i].value, 14, C_TEXT, px + badgeW / 2, ry + 31, 1);
            addHit(ix, ry, iw, rh, HIT_SETUP_ITEM, i);
        }
        drawFooter({{"D-Pad", "Navegar"}, {"A", "Alternar"}, {"L/R", "Trocar Aba"}, {"+", "Iniciar Partida"}, {"B", "Voltar"}}, 3, elapsedSec());
    }
}

// ---------- PARTIDA (Cards Verticais Dossiê / Dog Tag legíveis a 3m+) ----------
static void drawPlayerGrid(int focus, const std::vector<int>& marked, Color markColor,
                           const std::vector<int>& dimmed, int topY = 192, double t = 0.0,
                           int voteGridMode = 0, int activeSeat = -1, bool sniperMode = false) {
    static double convokeLift[10] = {};
    int n = int(g_game.players.size());
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int maxCols = std::max(1, std::max(topCount, botCount));
    int gapX = 18, gapY = 16;
    int w = std::min(216, (1152 - (maxCols - 1) * gapX) / maxCols);
    int h = 204;
    double targetCrownX = g_crownX, targetCrownY = g_crownY;
    bool hasCrownTarget = false;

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
        bool isTurn = (i == activeSeat);
        bool f = (focus == i) || isTurn;
        int curVote = (voteGridMode == 2) ? (g_game.voteBannerActive ? p.lastVote : g_game.votes[i]) : -1;
        double liftTarget = ((voteGridMode == 0 && isMarked) || isTurn) ? -10.0 : 0.0;
        if (i < 10) convokeLift[i] += (liftTarget - convokeLift[i]) * 0.24;
        int x = startX + col * (w + gapX), y = topY + r * (h + gapY) + (i < 10 ? int(convokeLift[i]) : 0);
        int cx = x + w / 2;

        if (isLeader) {
            targetCrownX = double(cx - 16);
            targetCrownY = double(y + 4);
            hasCrownTarget = true;
        }

        // Sombra projetada suave (profundidade 3D)
        roundedRect(x + 4, y + 6, w, h, 14, {0, 0, 0, 115}, {0, 0, 0, 0}, 0);

        if (f) {
            Color fc = sniperMode ? C_SPY : C_FOCUS;
            double pulse = 0.72 + 0.28 * sin(t * 4.5);
            Color glow = fc; glow.a = Uint8(42 * pulse);
            roundedRect(x - 5, y - 5, w + 10, h + 10, 18, glow, glow, 0);
            drawTacticalCorners(x - 7, y - 7, w + 14, h + 14, 16, fc, 3);
        }

        Color bg = isMarked ? hex(0x102E47) : (f ? C_CARD_FOCUS : C_CARD);
        Color border = f ? (sniperMode ? C_SPY : C_FOCUS) : (isMarked ? markColor : (isLeader ? hex(0xA16207) : C_BORDER));
        int bw = f ? 3 : (isMarked ? 3 : (isLeader ? 2 : 1));
        if (voteGridMode == 2 && curVote >= 0) {
            bg = curVote == 1 ? hex(0x0B2D1B) : hex(0x360C12);
            if (!f) { border = curVote == 1 ? C_GREEN : C_SPY; bw = 3; }
        }
        roundedRect(x, y, w, h, 14, bg, border, bw);
        if (!(voteGridMode == 2 && curVote >= 0)) {
            Color topShade = isMarked ? hex(0x153B5E) : C_CARD_TOP;
            roundedRect(x + 2, y + 2, w - 4, 88, 12, topShade, topShade, 0);
        }

        // Barra superior de status
        if (voteGridMode == 2 && curVote >= 0) {
            Color vc = curVote == 1 ? C_GREEN : C_SPY;
            roundedRect(x + 2, y + 2, w - 4, 6, 3, vc, vc, 0);
        } else if (isLeader) {
            roundedRect(x + 2, y + 2, w - 4, 6, 3, C_FOCUS, C_FOCUS, 0);
        } else if (isMarked) {
            roundedRect(x + 2, y + 2, w - 4, 6, 3, markColor, markColor, 0);
        }

        // Placa Dog Tag (#01..#10) ou CPU / P1..P8 no canto superior esquerdo
        std::string tag = p.isBot ? "CPU"
            : (g_controlMode == 1 && i < 8 ? ("P" + std::to_string(i + 1))
            : (g_controlMode == 2 && i < 8 ? ("C" + std::to_string(i / 2 + 1))
            : ("#" + std::to_string(i + 1))));
        roundedRect(x + 9, y + 12, 42, 20, 6, hex(0x131922), p.isBot ? hex(0x64748B) : C_BORDER, 1);
        drawText(g_fontBodyBold, tag, 12, p.isBot ? hex(0xCBD5E1) : C_TEXT2, x + 30, y + 22, 1);

        // Indicador de SUSPEITO da última missão sabotada (ou último voto V/X)
        bool suspect = wasInLastFailedMission(p.id);
        if (p.lastVote >= 0 && voteGridMode != 2) {
            Color vc = p.lastVote == 1 ? C_GREEN : C_SPY;
            fillCircle(x + w - 20, y + 22, 11, vc);
            drawText(g_fontBodyBold, p.lastVote == 1 ? "V" : "X", 13, C_DARK,
                     x + w - 20 + g_shakeOx, y + 23 + g_shakeOy, 1);
        } else if (suspect && voteGridMode == 0) {
            roundedRect(x + w - 72, y + 12, 64, 20, 6, hex(0x3B0D12), C_SPY, 1);
            drawText(g_fontBodyBold, "SUSP.", 11, hex(0xFCA5A5), x + w - 40, y + 22, 1);
        }

        // Retrato HD ilustrado com moldura Dog Tag da cor escolhida pelo primo
        int avY = y + 58;
        Color avCol = isDim ? C_MUTED : playerAccentColor(p);
        Color ringCol = isLeader ? C_FOCUS : (isMarked ? markColor : avCol);
        if (voteGridMode == 2 && curVote >= 0) ringCol = curVote == 1 ? C_GREEN : C_SPY;
        fillCircle(cx, avY, 33, ringCol);
        std::string agKey = playerAvatarKey(p);
        if (sprite(agKey)) {
            drawSprite(agKey, cx - 29 + g_shakeOx, avY - 29 + g_shakeOy, 58);
        } else {
            fillCircle(cx, avY, 27, avCol);
            std::string init = p.name.empty() ? "?" : p.name.substr(0, 1);
            drawText(g_fontDisplay, init, 26, C_DARK, cx + g_shakeOx, avY + 1 + g_shakeOy, 1);
        }

        if (isLeader) {
            roundedRect(cx - 40, y + 83, 80, 18, 6, hex(0x422006), C_FOCUS, 1);
            drawText(g_fontBodyBold, "LÍDER", 12, C_FOCUS, cx, y + 92, 1);
        }

        // Nome do primo em fonte GRANDE legível a 3m+ da TV (25px)
        std::string disp = p.name.size() > 11 ? p.name.substr(0, 10) : p.name;
        drawText(g_fontDisplay, disp, 25, isDim ? C_MUTED : C_TEXT, cx + g_shakeOx, y + 118 + g_shakeOy, 1);

        // Trilha M1..M5
        int pillW = 30, pillGap = 4;
        int totalW = 5 * pillW + 4 * pillGap;
        int sx = cx - totalW / 2;
        int ty = y + 139;
        for (int m = 0; m < 5; m++) {
            const auto& mr = g_game.missionResults[m];
            bool inMission = mr.completed &&
                std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
            Color pFill = hex(0x0E131B);
            Color pBorder = hex(0x283242);
            Color pTxt = hex(0x5A687C);
            if (inMission) {
                if (mr.outcome == game::Faction::Resistance) {
                    pFill = C_RES; pBorder = hex(0xBAE6FD); pTxt = C_DARK;
                } else {
                    pFill = C_SPY; pBorder = hex(0xFCA5A5); pTxt = C_DARK;
                }
            }
            int px = sx + m * (pillW + pillGap);
            roundedRect(px, ty, pillW, 19, 5, pFill, pBorder, 1);
            drawText(g_fontBodyBold, "M" + std::to_string(m + 1), 11, pTxt,
                     px + pillW / 2 + g_shakeOx, ty + 10 + g_shakeOy, 1);
        }

        // Barra inferior full-width: APROVOU/REJEITOU, VEZ DE VOTAR, VOTOU, ou CONVOCADO
        if (voteGridMode == 2 && curVote >= 0) {
            bool app = curVote == 1;
            roundedRect(x + 10, y + h - 38, w - 20, 29, 8, app ? C_GREEN : C_SPY, C_TEXT, 1);
            drawText(g_fontBodyBold, app ? "APROVOU" : "REJEITOU", 15, C_DARK, cx, y + h - 23, 1);
        } else if (isTurn && voteGridMode == 1) {
            roundedRect(x + 10, y + h - 38, w - 20, 29, 8, C_FOCUS, C_TEXT, 2);
            drawText(g_fontBodyBold, "SUA VEZ!", 15, C_DARK, cx, y + h - 23, 1);
        } else if (voteGridMode == 1 && g_game.votes[i] >= 0) {
            roundedRect(x + 10, y + h - 38, w - 20, 29, 8, hex(0x14532D), C_GREEN, 2);
            drawText(g_fontBodyBold, "VOTOU", 15, hex(0xDCFCE7), cx, y + h - 23, 1);
        } else if (isMarked) {
            roundedRect(x + 10, y + h - 38, w - 20, 29, 8, markColor, hex(0xBAE6FD), 2);
            drawText(g_fontBodyBold, "CONVOCADO", 15, C_DARK, cx, y + h - 23, 1);
        } else if (voteGridMode == 1) {
            drawText(g_fontBody, "aguardando...", 14, C_MUTED, cx, y + h - 23, 1);
        }

        // Mira sniper vermelha sobre o card focado no Tiro Final
        if (sniperMode && f) {
            strokeCircle(cx, avY, 44 + int(sin(t * 7.0) * 3), 3, C_SPY);
            drawSprite("assassin_crosshair", cx - 22, avY - 22, 44);
        }
        addHit(x, y, w, h, HIT_GRID_CARD, i);
    }

    // Passagem animada suave da Coroa do Líder
    if (hasCrownTarget) {
        if (!g_crownInit) { g_crownX = targetCrownX; g_crownY = targetCrownY; g_crownInit = true; }
        else {
            g_crownX += (targetCrownX - g_crownX) * 0.16;
            g_crownY += (targetCrownY - g_crownY) * 0.16;
        }
        drawSprite("leader_crown", int(g_crownX) + g_shakeOx, int(g_crownY) + g_shakeOy, 32);
    }
}

static void drawCurtain(const std::string& who, const std::string& hint, double holdProgress = -1.0) {
    roundedRect(210, 154, 860, 456, 20, C_PANEL, C_FOCUS, 3);
    drawTacticalCorners(218, 162, 844, 440, 18, C_FOCUS, 2);
    // Carimbo Dossiê CONFIDENCIAL
    roundedRect(440, 174, 400, 34, 8, hex(0x3B0D12), C_SPY, 2);
    drawText(g_fontBodyBold, "DOSSIÊ CONFIDENCIAL  •  SECRETO", 15, hex(0xFCA5A5), W / 2, 192, 1);
    drawSprite("spy_mask", W / 2 - 54, 218, 108);
    drawText(g_fontBodyBold, "PASSE O CONTROLE PARA", 20, C_TEXT2, W / 2, 344, 1);
    drawText(g_fontDisplay, who, 52, C_FOCUS, W / 2, 398, 1);
    drawText(g_fontBodyBold, hint, 20, C_TEXT, W / 2, 448, 1);
    if (holdProgress >= 0.0) {
        drawHoldRing(W / 2, 524, 40, holdProgress, C_FOCUS);
        drawText(g_fontBody, "Todos os outros desviem o olhar da TV!", 17, C_MUTED, W / 2, 588, 1);
    } else {
        drawText(g_fontBody, "Todos os outros desviem o olhar da TV!", 19, C_MUTED, W / 2, 502, 1);
    }
}

static void drawHistoryOverlay() {
    setColor({5, 8, 12, 236}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(64, 38, 1152, 586, 18, C_PANEL, C_FOCUS, 2);
    drawTacticalCorners(70, 44, 1140, 574, 16, C_FOCUS, 2);
    drawText(g_fontDisplay, "DOSSIÊ DE GUERRA — HISTÓRICO DE OPERAÇÕES", 28, C_FOCUS, 96, 78);

    int perPage = 6;
    int totalPages = std::max(1, (int(g_game.history.size()) + perPage - 1) / perPage);
    if (g_historyPage >= totalPages) g_historyPage = totalPages - 1;
    if (g_historyPage < 0) g_historyPage = 0;
    drawText(g_fontBodyBold, "Página " + std::to_string(g_historyPage + 1) + " / " + std::to_string(totalPages),
             18, C_TEXT2, 1184, 78, 2);

    int hy = 122;
    drawText(g_fontBodyBold, "OP.", 15, C_TEXT2, 92, hy);
    drawText(g_fontBodyBold, "LÍDER", 15, C_TEXT2, 164, hy);
    drawText(g_fontBodyBold, "EQUIPE ESCALADA", 15, C_TEXT2, 316, hy);
    drawText(g_fontBodyBold, "APROVARAM", 15, C_GREEN, 610, hy);
    drawText(g_fontBodyBold, "REJEITARAM", 15, C_SPY, 820, hy);
    drawText(g_fontBodyBold, "CARIMBO", 15, C_TEXT2, 1030, hy);

    if (g_game.history.empty()) {
        drawText(g_fontBody, "Nenhuma votação registrada ainda nesta partida.", 24, C_MUTED, W / 2, 340, 1);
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
            int ry = 174 + (idx - start) * 70;
            roundedRect(86, ry - 26, 1108, 56, 10, (idx % 2 == 0) ? C_CARD : C_HEADER, C_LINE, 1);
            drawText(g_fontDisplay, "M" + std::to_string(e.missionNumber), 19, C_FOCUS, 98, ry + 2);
            if (e.leaderId >= 0 && e.leaderId < int(g_game.players.size())) {
                const auto& lp = g_game.players[e.leaderId];
                drawSprite(playerAvatarKey(lp), 144, ry - 18, 36);
                std::string ldr = lp.name.size() > 9 ? lp.name.substr(0, 9) : lp.name;
                drawText(g_fontBodyBold, ldr, 16, C_TEXT, 188, ry + 2);
            }
            drawText(g_fontBodyBold, joinNames(e.teamIds, 26), 16, C_CMD, 316, ry + 2);
            drawText(g_fontBody, joinNames(e.approverIds, 20), 15, hex(0x86EFAC), 610, ry + 2);
            drawText(g_fontBody, joinNames(e.rejecterIds, 20), 15, hex(0xFCA5A5), 820, ry + 2);

            std::string res = "REJEITADA";
            Color rc = C_SPY, rbg = C_SPY_DEEP;
            if (e.approved) {
                if (e.hasMissionOutcome) {
                    if (e.missionOutcome == game::Faction::Resistance) {
                        res = "CUMPRIDA (" + std::to_string(e.sabotageCount) + "X)";
                        rc = C_RES; rbg = C_RES_DEEP;
                    } else {
                        res = "SABOTADA (" + std::to_string(e.sabotageCount) + "X)";
                        rc = C_SPY; rbg = C_SPY_DEEP;
                    }
                } else {
                    res = "APROVADA";
                    rc = C_GREEN; rbg = hex(0x0B2E1B);
                }
            }
            roundedRect(1018, ry - 16, 164, 34, 8, rbg, rc, 2);
            drawText(g_fontBodyBold, res, 14, rc, 1100, ry + 2, 1);
        }
    }
    drawFooter({{"L/R", "Mudar página"}, {"Y", "Fechar dossiê"}, {"B", "Voltar"}}, 2, elapsedSec());
}
static void drawRoleCardSecret(const game::Player& p, double shownAge, bool isPeek, double t) {
    using namespace game;
    auto meta = roleMeta(p.role);
    Color c = roleColor(p.role);
    bool isSpy = p.faction == Faction::Spy;
    Color bg = isSpy ? C_SPY_DEEP : C_RES_DEEP;
    Color teamCol = isSpy ? C_SPY : C_RES;

    // Virada de carta em 3D simulado (scaleX flip em 0.36s) com clarão metálico no meio
    double flipP = std::min(1.0, std::max(0.0, shownAge / 0.36));
    double scaleX = fabs(cos((1.0 - flipP) * 3.14159265 * 0.5));
    if (scaleX < 0.08) scaleX = 0.08;
    int fullW = 840;
    int curW = int(fullW * scaleX);
    int cx = W / 2;
    int x = cx - curW / 2;
    int y = 148, h = 474;

    roundedRect(x + 6, y + 8, curW, h, 20, {0, 0, 0, 130}, {0, 0, 0, 0}, 0);
    roundedRect(x, y, curW, h, 20, bg, teamCol, 4);
    if (flipP < 0.55) {
        // Clarão metálico no meio do giro
        Color gl = C_FOCUS; gl.a = Uint8((1.0 - flipP / 0.55) * 160);
        roundedRect(x + 8, y + 8, std::max(4, curW - 16), h - 16, 16, gl, gl, 0);
        return;
    }

    drawTacticalCorners(x + 8, y + 8, curW - 16, h - 16, 18, teamCol, 2);
    // Banner gigante de facção legível a 3m+
    roundedRect(cx - 380, y + 14, 760, 48, 12, teamCol, C_FOCUS, 2);
    drawText(g_fontDisplay, isSpy ? "TIME VERMELHO — ESPIÃO" : "TIME AZUL — RESISTÊNCIA",
             26, C_DARK, cx, y + 39, 1);

    drawSprite(meta.spriteKey, cx - 58, y + 70, 116);
    drawText(g_fontBodyBold, p.name + ", SEU PAPEL SECRETO:", 18, C_TEXT2, cx, y + 202, 1);
    drawText(g_fontDisplay, meta.name, 42, c, cx, y + 244, 1);
    drawWrapped(g_fontBody, meta.summary, 18, C_TEXT, cx, y + 288, 720, 24, 1);

    // Mini-cards verticais de aliados / conhecidos (foto + cor + nome!)
    auto know = knowledgeFor(p, g_game.players);
    roundedRect(cx - 380, y + 344, 760, 114, 14, C_HEADER, C_FOCUS, 2);
    drawText(g_fontBodyBold, know.headline, 16, C_FOCUS, cx, y + 364, 1);
    if (!know.known.empty()) {
        int kn = int(know.known.size());
        int mw = std::min(168, (720 - (kn - 1) * 12) / kn);
        int totW = kn * mw + (kn - 1) * 12;
        int sx = cx - totW / 2;
        for (int i = 0; i < kn; i++) {
            int kid = know.known[i].id;
            const auto& kp = g_game.players[kid];
            int mx = sx + i * (mw + 12), my = y + 380;
            Color ac = playerAccentColor(kp);
            roundedRect(mx, my, mw, 68, 10, C_CARD, ac, 2);
            fillCircle(mx + 30, my + 34, 22, ac);
            drawSprite(playerAvatarKey(kp), mx + 10, my + 14, 40);
            std::string knm = kp.name.size() > 9 ? kp.name.substr(0, 9) : kp.name;
            drawText(g_fontDisplay, knm, 18, C_TEXT, mx + 60, my + 26);
            drawText(g_fontBodyBold, know.known[i].label, 12, ac, mx + 60, my + 49);
        }
    } else {
        drawText(g_fontBody, "Nenhum outro jogador revelado para o seu papel.", 18, C_TEXT2, cx, y + 414, 1);
    }

    drawFooter({{"A", isPeek ? "Esconder e voltar à partida" : "Memorizei, esconder"}, {"-", "Pausar"}}, 0, t);
}

static void drawGame(double t) {
    using namespace game;
    drawScoreBar(t);

    // Tela "Resumo da Sala" antes da 1ª carta (Item #40)
    if (g_preMatchSummary) {
        int n = int(g_game.players.size());
        MissionTableRow row; missionTable(n, row);
        roundedRect(64, 148, 1152, 474, 18, C_PANEL, C_FOCUS, 2);
        drawTacticalCorners(72, 156, 1136, 458, 18, C_FOCUS, 2);
        drawText(g_fontDisplay, "RESUMO DA OPERAÇÃO — CONFIRA A MESA", 32, C_FOCUS, W / 2, 188, 1);

        // Resumo Azuis x Vermelhos + Papéis ativos
        roundedRect(108, 220, 320, 56, 12, C_RES_DEEP, C_RES, 2);
        drawText(g_fontDisplay, std::to_string(row.resistance) + " AGENTES DA RESISTÊNCIA", 20, C_CMD, 268, 249, 1);
        roundedRect(452, 220, 320, 56, 12, C_SPY_DEEP, C_SPY, 2);
        drawText(g_fontDisplay, std::to_string(row.spies) + " ESPIÕES INFILTRADOS", 20, hex(0xFCA5A5), 612, 249, 1);
        roundedRect(796, 220, 376, 56, 12, C_HEADER, C_FOCUS, 2);
        drawText(g_fontDisplay, g_game.mode == Mode::Complete ? "MODO COMPLETO (ESPECIAIS)" : "MODO CLÁSSICO (BLEFE PURO)",
                 19, C_FOCUS, 984, 249, 1);

        // Mini-cards de todos os escalados
        int cols = std::min(5, n);
        int gapX = 14, gapY = 14;
        int cw = (1064 - (cols - 1) * gapX) / cols, ch = 128;
        for (int i = 0; i < n; i++) {
            int col = i % cols, r = i / cols;
            int px = 108 + col * (cw + gapX), py = 296 + r * (ch + gapY);
            const auto& p = g_game.players[i];
            Color ac = playerAccentColor(p);
            roundedRect(px, py, cw, ch, 12, C_CARD, ac, 2);
            fillCircle(px + cw / 2, py + 44, 30, ac);
            drawSprite(playerAvatarKey(p), px + cw / 2 - 27, py + 17, 54);
            std::string nm = p.name.size() > 11 ? p.name.substr(0, 10) : p.name;
            drawText(g_fontDisplay, nm, 22, C_TEXT, px + cw / 2, py + 94, 1);
            drawText(g_fontBodyBold, p.isBot ? "[BOT CPU]" : ("ASSENTO #" + std::to_string(i + 1)), 12, ac, px + cw / 2, py + 116, 1);
        }
        drawFooter({{"A", "Começar distribuição de papéis"}, {"B", "Voltar ao Setup"}}, 0, t);
        return;
    }

    Phase ph = g_game.phase;
    if (g_nightActive) {
        auto& st = g_nightSteps[g_nightStep];
        unsigned v = 0; sscanf(st.accent.c_str() + 1, "%x", &v);
        roundedRect(160, 156, 960, 456, 20, C_PANEL, hex(v), 3);
        drawTacticalCorners(168, 164, 944, 440, 18, hex(v), 2);
        drawText(g_fontBodyBold, st.badge + "  •  PASSO " + std::to_string(g_nightStep + 1) +
                 " DE " + std::to_string(g_nightSteps.size()), 19, hex(v), W / 2, 194, 1);
        drawSprite(st.spriteKey, W / 2 - 74, 220, 148);
        drawWrapped(g_fontDisplay, st.title, 34, C_TEXT, W / 2, 404, 860, 42, 1);
        drawWrapped(g_fontBody, st.script, 22, C_TEXT2, W / 2, 496, 860, 30, 1);
        drawFooter({{"A", "Próximo passo"}, {"-", "Pausar"}}, 0, t);
        return;
    }

    if (ph == Phase::RoleReveal) {
        int seat = g_game.revealQueue[g_game.revealCursor];
        auto& p = g_game.players[seat];
        if (!g_revealShown) {
            drawCurtain(p.name, "Segure o botão da direita (A) até completar o anel.", g_revealHold / 0.65);
            drawFooter({{"Segurar A", "Revelar papel"}, {"-", "Pausar"}}, 0, t);
        } else {
            drawRoleCardSecret(p, t - g_revealShownAt, false, t);
        }
        return;
    }

    if (ph == Phase::TeamProposal) {
        MissionConfig mc; currentMissionConfig(g_game, mc);
        auto& leader = g_game.players[g_game.leaderIndex];
        roundedRect(64, 144, 1152, 42, 10, C_PANEL, C_FOCUS, 2);
        std::string ribbon;
        if (leader.isBot) {
            ribbon = leader.name + " (CPU) está escolhendo a equipe da Operação " + std::to_string(g_game.missionIndex + 1) + "...";
        } else if (g_mediatorMode) {
            ribbon = leader.name + ", escolha " + std::to_string(mc.teamSize) + " agentes com as setinhas + (A) (" +
                     std::to_string(g_game.proposedTeam.size()) + "/" + std::to_string(mc.teamSize) + ") e aperte (+)";
        } else {
            ribbon = "LÍDER " + leader.name + ": convoque " + std::to_string(mc.teamSize) + " agentes (" +
                     std::to_string(g_game.proposedTeam.size()) + "/" + std::to_string(mc.teamSize) + ")";
        }
        drawText(g_fontDisplay, ribbon, 19, C_TEXT, 84, 166);
        int rightX = 1198;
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
            roundedRect(rightX - tw, 150, tw, 30, 10, urgent ? C_SPY_DEEP : C_HEADER, tCol, 2);
            drawText(g_fontBodyBold, tbuf, 16, urgent ? C_TEXT : tCol, rightX - tw / 2, 166, 1);
            rightX -= tw + 12;
        }
        if (mc.failsRequired > 1) {
            drawText(g_fontBodyBold, "2 sabotagens!", 15, C_AMBER, rightX, 166, 2);
        }
        drawPlayerGrid(leader.isBot ? -1 : g_gridFocus, g_game.proposedTeam, C_RES, {}, 194, t, 0);
        bool teamFull = int(g_game.proposedTeam.size()) == mc.teamSize;
        if (g_timerOption > 0)
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar equipe"}, {"X", "Tempo"}, {"Y", "Dossiê"}}, teamFull ? 2 : 1, t);
        else
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar"}, {"+", "Confirmar equipe"}, {"Y", "Dossiê"}, {"-", "Pausar"}}, teamFull ? 2 : 1, t);
        return;
    }

    if (ph == Phase::TeamVote) {
        if (g_game.voteBannerActive) {
            auto& vr = g_game.lastVoteResult;
            Color barBg = vr.approved ? hex(0x0B2D1B) : C_SPY_DEEP;
            Color barCol = vr.approved ? C_GREEN : C_SPY;
            roundedRect(64, 144, 1152, 42, 10, barBg, barCol, 2);
            std::string msg = (vr.approved ? "EQUIPE APROVADA!  " : "EQUIPE REJEITADA!  ")
                + std::to_string(vr.approvals) + " Aprovaram  ×  " + std::to_string(vr.rejections) + " Rejeitaram";
            drawText(g_fontDisplay, msg, 21, barCol, 86, 166);
            drawText(g_fontBodyBold, vr.approved ? "Todos os votos revelados na mesa!" : ("Rejeições: " + std::to_string(g_game.consecutiveRejections) + "/5"),
                     17, vr.approved ? C_TEXT2 : C_AMBER, 1196, 166, 2);
            drawPlayerGrid(-1, vr.teamIds, C_RES, {}, 194, t, 2);
            drawFooter({{"A", vr.approved ? "Ir à missão" : "Próximo líder"}, {"Y", "Dossiê"}, {"-", "Pausar"}}, 0, t);
            return;
        }
        // Multi-Controle simultâneo (2+ controles): TODOS os jogadores na mesa votam ao mesmo tempo!
        if (g_controlMode > 0 && g_vib.connectedCount() >= 2) {
            roundedRect(64, 144, 1152, 42, 10, C_PANEL, C_CMD, 2);
            if (g_controlMode == 2) {
                drawText(g_fontDisplay, "VOTAÇÃO EM DUPLAS: Esq (A) Aprova/(B) Rejeita  •  Dir (X) Aprova/(Y) Rejeita", 18, C_TEXT, 86, 166);
            } else {
                drawText(g_fontDisplay, "VOTAÇÃO SIMULTÂNEA (" + std::to_string(g_vib.connectedCount()) +
                         "/8 CONTROLES): cada controle aperta (A) Aprovar ou (B) Rejeitar!", 18, C_TEXT, 86, 166);
            }
            drawPlayerGrid(-1, g_game.proposedTeam, C_RES, {}, 194, t, 1);
            drawFooter({{"A", "Aprovar (seu controle)"}, {"B", "Rejeitar (seu controle)"}, {"Y", "Dossiê"}, {"-", "Pausar"}}, -1, t);
            return;
        }
        // Modo Na Sala (Joinha ao Vivo)
        if (g_voteStyle == 0) {
            double el = std::max(0.0, t - g_phaseStart);
            if (!g_roomVoteReady && el < 2.6) {
                int step = int(el / 0.65);
                if (step != g_roomVoteCountBeep) {
                    g_roomVoteCountBeep = step;
                    if (step < 3) { g_sfx.play(Sfx::Tick); g_vib.pulseAll(VibPattern::Short); }
                    else { g_sfx.play(Sfx::Convoke); g_vib.pulseAll(VibPattern::Double); }
                }
                roundedRect(220, 162, 840, 430, 22, C_PANEL, step >= 3 ? C_GREEN : C_FOCUS, 3);
                drawText(g_fontBodyBold, "VOTAÇÃO AO VIVO NA SALA — PREPARE O JOINHA!", 21, C_TEXT2, W / 2, 220, 1);
                std::string team;
                for (size_t i = 0; i < g_game.proposedTeam.size(); i++) {
                    if (i) team += ", ";
                    team += g_game.players[g_game.proposedTeam[i]].name;
                }
                drawText(g_fontBodyBold, "Equipe proposta: " + team, 23, C_CMD, W / 2, 266, 1);
                const char* big = step == 0 ? "3" : (step == 1 ? "2" : (step == 2 ? "1" : "VOTEM AGORA!"));
                drawText(g_fontDisplay, big, step >= 3 ? 64 : 116, step >= 3 ? C_GREEN : C_FOCUS, W / 2, 396, 1);
                drawText(g_fontBody, "Joinha pra cima = APROVA   •   Joinha pra baixo = REJEITA", 20, C_TEXT2, W / 2, 526, 1);
                drawFooter({{"A", "Pular contagem"}, {"-", "Pausar"}}, 0, t);
                return;
            }
            g_roomVoteReady = true;
            roundedRect(64, 144, 1152, 42, 10, C_PANEL, C_GREEN, 2);
            drawText(g_fontDisplay, "VOTAÇÃO NA SALA: aperte (A) em quem REJEITOU (joinha pra baixo), depois (+)", 19, C_TEXT, 86, 166);
            drawPlayerGrid(g_gridFocus, g_game.proposedTeam, C_RES, {}, 194, t, 2);
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Alternar voto"}, {"+", "Confirmar votos"}, {"Y", "Dossiê"}}, 2, t);
            return;
        }
        // NOVO v0.7.0 (pedido do Thiago): TODOS OS JOGADORES NA MESA AO MESMO TEMPO com voto discreto!
        // Quem vota aperta (A) Aprovar ou (B) Rejeitar direto (sem entregar qual escolheu);
        // ao final TODOS os votos são revelados abertamente na mesa!
        int activeSeat = (g_voteCursor < int(g_voteQueue.size())) ? g_voteQueue[g_voteCursor] : -1;
        roundedRect(64, 144, 1152, 42, 10, C_PANEL, C_FOCUS, 2);
        if (activeSeat >= 0) {
            drawText(g_fontDisplay, "VOTAÇÃO NA MESA — VEZ DE " + g_game.players[activeSeat].name +
                     ": aperte (A) APROVAR ou (B) REJEITAR em segredo!", 19, C_FOCUS, 86, 166);
            int doneCnt = 0;
            for (int v : g_game.votes) if (v >= 0) doneCnt++;
            drawText(g_fontBodyBold, std::to_string(doneCnt) + "/" + std::to_string(g_game.players.size()) + " votaram",
                     17, C_TEXT2, 1196, 166, 2);
        } else {
            drawText(g_fontDisplay, "Contando os votos da mesa...", 21, C_TEXT, 86, 166);
        }
        drawPlayerGrid(-1, g_game.proposedTeam, C_RES, {}, 194, t, 1, activeSeat);
        drawFooter({{"A", "APROVAR equipe"}, {"B", "REJEITAR equipe"}, {"Y", "Dossiê"}, {"-", "Pausar"}}, -1, t);
        return;
    }

    if (ph == Phase::MissionExecution) {
        // NOVO v0.7.0 (pedido do Thiago): TODOS OS CONVOCADOS VISÍVEIS AO MESMO TEMPO em cards verticais!
        // Voto 100% SECRETO (nunca mostra na tela qual carta cada pessoa escolheu).
        bool liveMulti = (g_controlMode == 1 && g_vib.connectedCount() >= 2);
        int activeSeat = (!liveMulti && g_missionCursorUi < int(g_missionQueueUi.size())) ? g_missionQueueUi[g_missionCursorUi] : -1;

        roundedRect(64, 144, 1152, 42, 10, C_PANEL, C_RES, 2);
        if (liveMulti) {
            drawText(g_fontDisplay, "EXECUÇÃO SECRETA (MULTI-CONTROLE): convocados apertam (A) SUCESSO ou (B) SABOTAR!", 18, C_TEXT, 86, 166);
        } else if (activeSeat >= 0) {
            drawText(g_fontDisplay, "EXECUÇÃO SECRETA — VEZ DE " + g_game.players[activeSeat].name +
                     ": jogue sua carta em segredo sem olhar o cursor!", 19, C_FOCUS, 86, 166);
        } else {
            drawText(g_fontDisplay, "Todas as cartas foram depositadas...", 20, C_TEXT, 86, 166);
        }

        // Linha superior: cards verticais de TODOS os convocados da rodada ao mesmo tempo
        int qn = int(g_game.missionQueue.size());
        int gap = 18;
        int cw = std::min(210, (1152 - std::max(0, qn - 1) * gap) / std::max(1, qn));
        int ch = 196;
        int totalW = qn * cw + std::max(0, qn - 1) * gap;
        int sx = (W - totalW) / 2;
        int cyTop = 198;

        for (int i = 0; i < qn; i++) {
            int seat = g_game.missionQueue[i];
            const auto& p = g_game.players[seat];
            bool submitted = (g_game.missionCards[i] >= 0);
            bool isTurn = (seat == activeSeat) || (liveMulti && !submitted && !p.isBot);
            int x = sx + i * (cw + gap);
            int y = cyTop + (isTurn ? -8 : 0);
            Color ac = playerAccentColor(p);
            roundedRect(x + 4, y + 6, cw, ch, 14, {0, 0, 0, 115}, {0, 0, 0, 0}, 0);
            if (isTurn) focusGlow(x, y, cw, ch, 14, C_FOCUS);
            Color bg = submitted ? hex(0x132920) : (isTurn ? C_CARD_FOCUS : C_CARD);
            Color bd = submitted ? C_GREEN : (isTurn ? C_FOCUS : C_BORDER);
            roundedRect(x, y, cw, ch, 14, bg, bd, isTurn || submitted ? 3 : 2);
            fillCircle(x + cw / 2, y + 54, 32, submitted ? C_GREEN : ac);
            drawSprite(playerAvatarKey(p), x + cw / 2 - 28, y + 26, 56);
            std::string nm = p.name.size() > 11 ? p.name.substr(0, 10) : p.name;
            drawText(g_fontDisplay, nm, 24, C_TEXT, x + cw / 2, y + 114, 1);

            if (submitted) {
                roundedRect(x + 12, y + ch - 42, cw - 24, 30, 8, hex(0x14532D), C_GREEN, 2);
                drawText(g_fontBodyBold, "CARTA SELADA", 14, hex(0xDCFCE7), x + cw / 2, y + ch - 27, 1);
            } else if (isTurn) {
                roundedRect(x + 12, y + ch - 42, cw - 24, 30, 8, C_FOCUS, C_TEXT, 2);
                drawText(g_fontBodyBold, liveMulti ? "VOTE AGORA!" : "SUA VEZ!", 14, C_DARK, x + cw / 2, y + ch - 27, 1);
            } else {
                drawText(g_fontBody, "aguardando...", 14, C_MUTED, x + cw / 2, y + ch - 27, 1);
            }
        }

        // Painel inferior: 2 cartas verticais lado a lado (voto direto por botão — NENHUM cursor entrega a escolha!)
        int cardY = 412, cardH = 204, cardW = 340;
        int leftX = W / 2 - cardW - 28;
        int rightX = W / 2 + 28;
        roundedRect(leftX, cardY, cardW, cardH, 16, C_RES_DEEP, C_RES, 3);
        drawSprite("card_success", leftX + 24, cardY + 34, 116);
        drawButtonCross(leftX + 236, cardY + 64, 'A', 20, C_GREEN);
        drawText(g_fontDisplay, "SUCESSO", 30, C_RES, leftX + 236, cardY + 124, 1);
        drawText(g_fontBodyBold, "APERTE (A)", 16, C_TEXT2, leftX + 236, cardY + 162, 1);

        roundedRect(rightX, cardY, cardW, cardH, 16, C_SPY_DEEP, C_SPY, 3);
        drawSprite("card_sabotage", rightX + 24, cardY + 34, 116);
        drawButtonCross(rightX + 236, cardY + 64, 'B', 20, C_SPY);
        drawText(g_fontDisplay, "SABOTAR", 30, C_SPY, rightX + 236, cardY + 124, 1);
        drawText(g_fontBodyBold, "APERTE (B) • SÓ ESPIÃO", 15, hex(0xFCA5A5), rightX + 236, cardY + 162, 1);

        drawFooter({{"A", "Enviar SUCESSO (secreto)"}, {"B", "Enviar SABOTAR (só Espião)"}, {"-", "Pausar"}}, -1, t);
        return;
    }

    if (ph == Phase::MissionReveal) {
        bool ok = g_game.missionRevealOutcome == Faction::Resistance;
        int n = int(g_game.missionRevealCards.size());
        const double kShuffleDur = 1.9;
        double elapsed = std::max(0.0, t - g_phaseStart);
        bool shuffling = elapsed < kShuffleDur;
        if (shuffling) {
            int sTick = int(elapsed / 0.45);
            if (sTick != g_shuffleLastSound) {
                g_shuffleLastSound = sTick;
                g_sfx.play(Sfx::Shuffle);
                g_vib.pulseAll(VibPattern::Click);
            }
            drawText(g_fontDisplay, "EMBARALHANDO CARTAS NA MESA...", 36, C_FOCUS, W / 2, 186, 1);
            drawText(g_fontBody, "A ordem é misturada para manter o sigilo absoluto de quem jogou o quê.", 20, C_TEXT2, W / 2, 224, 1);
            double prog = elapsed / kShuffleDur;
            double spread = sin(prog * 3.14159265);
            for (int i = 0; i < n; i++) {
                double base = W / 2 - n * 86 + i * 172;
                double orbX = sin(elapsed * 10.5 + i * 1.7) * 160.0 * spread;
                double orbY = cos(elapsed * 8.5 + i * 2.1) * 38.0 * spread;
                int x = int(base * (1.0 - spread * 0.62) + (W / 2 - 74) * (spread * 0.62) + orbX);
                int y = 264 + int(orbY);
                roundedRect(x + 4, y + 6, 148, 220, 16, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);
                roundedRect(x, y, 148, 220, 16, C_CARD, C_FOCUS, 3);
                drawSprite("deep_cover", x + 24, y + 36, 100);
                drawText(g_fontDisplay, "?", 30, C_FOCUS, x + 74, y + 176, 1);
            }
            drawFooter({{"Y", "Dossiê"}, {"-", "Pausar"}}, -1, t);
            return;
        }
        // Câmera lenta dramática (+0.6s extra de suspense antes da última carta decisiva!)
        double post = elapsed - kShuffleDur;
        int shown = 0;
        for (int i = 0; i < n; i++) {
            double revealAt = i * 1.15 + ((i == n - 1 && n >= 2) ? 0.60 : 0.0);
            if (post >= revealAt) shown = i + 1;
        }
        if (shown > g_missionRevealLastShown && shown <= n) {
            g_missionRevealLastShown = shown;
            bool isSuc = g_game.missionRevealCards[shown - 1] == 1;
            int cardX = W / 2 - n * 86 + (shown - 1) * 172 + 74;
            g_fx.pulse(cardX, 368, isSuc ? C_RES : C_SPY, 136, 0.45);
            if (!isSuc) {
                g_sfx.play(Sfx::Sabotage);
                g_fx.shake(12.0, 0.34);
                g_vib.pulseAll(VibPattern::LongStrong);
            } else {
                g_sfx.play(Sfx::Success);
                g_vib.pulseAll(VibPattern::Short);
            }
        }
        drawText(g_fontDisplay, "OPERAÇÃO " + std::to_string(g_game.missionIndex + 1) +
                 (shown >= n ? (ok ? " — CUMPRIDA PELA RESISTÊNCIA!" : " — SABOTADA PELOS ESPIÕES!") : " — REVELANDO CARTAS..."),
                 36, shown >= n ? (ok ? C_RES : C_SPY) : C_FOCUS, W / 2, 186, 1);
        for (int i = 0; i < n; i++) {
            int cx = W / 2 - n * 86 + i * 172 + 74;
            bool success = g_game.missionRevealCards[i] == 1;
            double revealAt = i * 1.15 + ((i == n - 1 && n >= 2) ? 0.60 : 0.0);
            bool vis = i < shown;
            double flipAge = vis ? (post - revealAt) : 0.0;
            double scaleX = vis ? std::max(0.10, fabs(cos((1.0 - std::min(1.0, flipAge / 0.32)) * 1.5707963))) : 1.0;
            int cw = int(148 * scaleX);
            int x = cx - cw / 2;
            roundedRect(x + 4, 256, cw, 220, 16, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);
            roundedRect(x, 250, cw, 220, 16, vis ? (success ? C_RES_DEEP : C_SPY_DEEP) : C_CARD,
                        vis ? (success ? C_RES : C_SPY) : C_LINE, 3);
            if (cw > 60) {
                int sw = std::min(100, cw - 20);
                drawSpriteRect(vis ? (success ? "card_success" : "card_sabotage") : "deep_cover",
                               cx - sw / 2, 286, sw, 100);
                if (cw > 110) {
                    drawText(g_fontDisplay, vis ? (success ? "SUCESSO" : "SABOTAGEM") : "?", 18,
                             vis ? (success ? C_RES : C_SPY) : C_MUTED, cx, 428, 1);
                }
            }
        }
        if (shown >= n) {
            drawText(g_fontBodyBold, std::to_string(g_game.missionRevealSabotages) + " sabotagem(ns). " +
                     (g_game.missionRevealFailsRequired > 1 ? "Esta missão exigia 2 sabotagens para falhar." : ""),
                     22, C_TEXT, W / 2, 518, 1);
        }
        drawFooter({{"A", shown >= n ? "Continuar" : "Aguarde revelar..."}, {"Y", "Dossiê"}, {"-", "Pausar"}}, shown >= n ? 0 : -1, t);
        return;
    }

    if (ph == Phase::Assassination) {
        if (t - g_lastHeartbeatAt >= 1.05) {
            g_lastHeartbeatAt = t;
            g_sfx.play(Sfx::Heartbeat);
            g_vib.pulseAll(VibPattern::Click);
        }
        auto& assassin = g_game.players[g_game.assassinId];
        roundedRect(64, 144, 1152, 42, 10, C_SPY_DEEP, C_SPY, 2);
        drawText(g_fontDisplay, assassin.isBot
                 ? ("TIRO FINAL: " + assassin.name + " (CPU) está mirando no Comandante...")
                 : ("TIRO FINAL — " + assassin.name + ": mire no Comandante (1 tiro só)!"),
                 21, C_TEXT, 86, 166);
        drawPlayerGrid(assassin.isBot ? -1 : g_gridFocus, {}, C_SPY, {g_game.assassinId}, 194, t, 0, -1, true);
        drawFooter({{"D-Pad", "Mirar"}, {"A", "Atirar"}, {"Y", "Dossiê"}, {"-", "Pausar"}}, 1, t);
        return;
    }

    if (ph == Phase::GameOver) {
        bool blue = g_game.winner == Faction::Resistance;
        drawSprite(blue ? "resistance_shield" : "spy_mask", 110, 148, 86);
        drawText(g_fontDisplay, blue ? "A RESISTÊNCIA VENCEU!" : "OS ESPIÕES VENCERAM!", 40,
                 blue ? C_RES : C_SPY, 214, 174);
        const char* why = "";
        switch (g_game.winReason) {
            case WinReason::FiveRejections: why = "Cinco equipes rejeitadas seguidas (DEFCON 5)."; break;
            case WinReason::ThreeSabotagedMissions: why = "Três operações sabotadas pelos espiões."; break;
            case WinReason::ThreeSuccessfulMissions: why = "Três operações cumpridas com sucesso."; break;
            case WinReason::CommanderAssassinated: why = "O Assassino acertou o Comandante!"; break;
            case WinReason::AssassinationMissed: why = "O Assassino errou o tiro final!"; break;
            default: break;
        }
        drawText(g_fontBody, why, 20, C_TEXT2, 214, 212);

        // 3 Troféus "Destaques da Partida" (estilo Mario Party!)
        int n = int(g_game.players.size());
        std::vector<int> convCount(n, 0), rejCount(n, 0), appCount(n, 0);
        for (const auto& h : g_game.history) {
            for (int id : h.teamIds) if (id >= 0 && id < n) convCount[id]++;
            for (int id : h.rejecterIds) if (id >= 0 && id < n) rejCount[id]++;
            for (int id : h.approverIds) if (id >= 0 && id < n) appCount[id]++;
        }
        int bestConv = 0, bestRej = 0, bestApp = 0;
        for (int i = 1; i < n; i++) {
            if (convCount[i] > convCount[bestConv]) bestConv = i;
            if (rejCount[i] > rejCount[bestRej]) bestRej = i;
            if (appCount[i] > appCount[bestApp]) bestApp = i;
        }
        struct Trophy { const char* title; std::string name; std::string stat; Color col; };
        Trophy tr[3] = {
            {"MAIS CONVOCADO", g_game.players[bestConv].name, std::to_string(convCount[bestConv]) + " missões", C_CMD},
            {"MAIS DESCONFIADO", g_game.players[bestRej].name, std::to_string(rejCount[bestRej]) + " rejeições", C_SPY},
            {"MAIS CONFIANTE", g_game.players[bestApp].name, std::to_string(appCount[bestApp]) + " aprovações", C_GREEN},
        };
        for (int k = 0; k < 3; k++) {
            int tx = 64 + k * 389, ty = 246;
            roundedRect(tx, ty, 374, 72, 12, C_CARD, tr[k].col, 2);
            drawSprite("leader_crown", tx + 14, ty + 16, 40);
            drawText(g_fontBodyBold, tr[k].title, 13, tr[k].col, tx + 64, ty + 23);
            drawText(g_fontDisplay, tr[k].name + " (" + tr[k].stat + ")", 19, C_TEXT, tx + 64, ty + 49);
        }

        // Revelação de todos os papéis com fotos HD
        int cols = n <= 6 ? 3 : (n <= 8 ? 4 : 5);
        int gw = (1152 - (cols - 1) * 14) / cols;
        for (int i = 0; i < n; i++) {
            int col = i % cols, r = i / cols;
            int x = 64 + col * (gw + 14), y = 334 + r * 142;
            auto& p = g_game.players[i];
            auto meta = roleMeta(p.role);
            roundedRect(x, y, gw, 128, 12, p.faction == Faction::Spy ? C_SPY_DEEP : C_RES_DEEP, roleColor(p.role), 2);
            drawSprite(playerAvatarKey(p), x + 12, y + 14, 54);
            drawSprite(meta.spriteKey, x + gw - 58, y + 14, 46);
            drawText(g_fontDisplay, p.name, 22, C_TEXT, x + 14, y + 86);
            drawText(g_fontBodyBold, meta.shortName, 17, roleColor(p.role), x + 14, y + 110);
        }
        drawFooter({{"A", "Revanche"}, {"Y", "Dossiê"}, {"B", "Voltar ao menu"}}, 0, t);
        return;
    }
    drawText(g_fontDisplay, "Preparando a mesa...", 34, C_TEXT, W / 2, 330, 1);
    drawFooter({{"-", "Pausar"}}, -1, t);
}

static void drawRoundBannerOverlay(double t) {
    if (t >= g_roundBannerUntil || g_roundBannerText.empty()) return;
    double rem = g_roundBannerUntil - t;
    double alpha = std::min(1.0, rem * 3.0);
    setColor({10, 14, 20, Uint8(215 * alpha)});
    SDL_Rect band{0, H / 2 - 74, W, 148};
    SDL_RenderFillRect(g_ren, &band);
    setColor({234, 179, 8, Uint8(255 * alpha)});
    SDL_Rect topL{0, H / 2 - 74, W, 5}; SDL_RenderFillRect(g_ren, &topL);
    SDL_Rect botL{0, H / 2 + 69, W, 5}; SDL_RenderFillRect(g_ren, &botL);
    drawText(g_fontDisplay, g_roundBannerText, 48, C_FOCUS, W / 2, H / 2 - 16, 1);
    drawText(g_fontBodyBold, g_roundBannerSub, 22, C_TEXT, W / 2, H / 2 + 34, 1);
}

static void drawPeekOverlay(double t) {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({4, 7, 11, 244}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    if (g_peekStage == 1) {
        roundedRect(240, 82, 800, 520, 20, C_PANEL, C_FOCUS, 3);
        drawText(g_fontDisplay, "ESQUECI MEU PAPEL — QUEM É VOCÊ?", 28, C_FOCUS, W / 2, 126, 1);
        drawText(g_fontBody, "Escolha seu nome e passe o controle com segurança.", 18, C_TEXT2, W / 2, 160, 1);
        int n = int(g_game.players.size());
        int cols = 2, cw = 350, ch = 66, gapX = 24, gapY = 12;
        for (int i = 0; i < n; i++) {
            int col = i % cols, r = i / cols;
            int x = 278 + col * (cw + gapX), y = 192 + r * (ch + gapY);
            bool f = (g_peekTarget == i);
            const auto& p = g_game.players[i];
            if (f) focusGlow(x, y, cw, ch, 12);
            roundedRect(x, y, cw, ch, 12, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : playerAccentColor(p), f ? 3 : 1);
            drawSprite(playerAvatarKey(p), x + 12, y + 11, 44);
            drawText(g_fontDisplay, p.name, 22, f ? C_FOCUS : C_TEXT, x + 70, y + 34);
        }
        drawFooter({{"D-Pad", "Escolher nome"}, {"A", "Confirmar"}, {"B", "Cancelar"}}, 1, t);
    } else if (g_peekStage == 2) {
        const auto& p = g_game.players[g_peekTarget];
        drawCurtain(p.name, "Segure (A) por 0,65s para rever seu papel com segurança.", g_revealHold / 0.65);
        drawFooter({{"Segurar A", "Rever meu papel"}, {"B", "Cancelar"}}, 0, t);
    } else if (g_peekStage == 3) {
        const auto& p = g_game.players[g_peekTarget];
        drawRoleCardSecret(p, t - g_peekShownAt, true, t);
    }
}

static void drawConfirmOverlay() {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({4, 7, 11, 232}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(280, 200, 720, 310, 20, C_PANEL, C_SPY, 3);
    drawTacticalCorners(288, 208, 704, 294, 16, C_SPY, 2);
    drawText(g_fontDisplay, g_confirmTitle, 32, C_TEXT, W / 2, 266, 1);
    drawWrapped(g_fontBody, g_confirmSub, 20, C_TEXT2, W / 2, 326, 620, 28, 1);
    roundedRect(350, 412, 260, 60, 12, C_SPY, hex(0xFCA5A5), 2);
    drawText(g_fontDisplay, "(A) SIM, CONFIRMAR", 20, C_TEXT, 480, 443, 1);
    roundedRect(670, 412, 260, 60, 12, C_CARD, C_BORDER, 2);
    drawText(g_fontDisplay, "(B) CANCELAR", 20, C_TEXT, 800, 443, 1);
}

static void drawPause() {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({4, 7, 11, 234}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(340, 84, 600, 548, 22, C_PANEL, C_FOCUS, 3);
    drawTacticalCorners(348, 92, 584, 532, 18, C_FOCUS, 2);
    drawText(g_fontDisplay, "PAUSA", 38, C_TEXT, W / 2, 130, 1);
    roundedRect(408, 162, 464, 30, 15, hex(0x0B2E22), C_GREEN, 1);
    drawText(g_fontBodyBold, "PARTIDA SALVA AUTOMATICAMENTE", 14, hex(0x86EFAC), W / 2, 178, 1);
    struct PItem { const char* label; Color acc; };
    PItem items[5] = {
        {"CONTINUAR PARTIDA", C_GREEN},
        {"ESQUECI MEU PAPEL (SEGURO)", C_FOCUS},
        {"REGRAS E CONFIGURAÇÕES", C_CMD},
        {"SALVAR E IR AO MENU", C_AMBER},
        {"ENCERRAR PARTIDA", C_SPY},
    };
    for (int i = 0; i < 5; i++) {
        int y = 212 + i * 78;
        bool f = g_pauseFocus == i;
        if (f) focusGlow(396, y, 488, 62, 14, items[i].acc);
        roundedRect(396, y, 488, 62, 14, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : items[i].acc, f ? 3 : 2);
        roundedRect(398, y + 2, 10, 58, 4, items[i].acc, items[i].acc, 0);
        drawText(g_fontDisplay, items[i].label, 21, f ? C_FOCUS : C_TEXT, W / 2, y + 32, 1);
        addHit(396, y, 488, 62, HIT_PAUSE_ITEM, i);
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
    if (g_game.phase == Phase::TeamProposal) {
        MissionConfig mc; currentMissionConfig(g_game, mc);
        g_roundBannerText = "OPERAÇÃO 0" + std::to_string(g_game.missionIndex + 1) + "  —  " + std::to_string(mc.teamSize) + " AGENTES";
        g_roundBannerSub = "Líder da vez: " + g_game.players[g_game.leaderIndex].name +
            (mc.failsRequired > 1 ? "   •   EXIGE 2 SABOTAGENS!" : "");
        g_roundBannerUntil = elapsedSec() + 1.15;
        g_sfx.play(Sfx::RoundBanner);
    }
    if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
        for (auto& p : g_game.players) if (p.isBot) castVote(g_game, p.id, botVote(g_game, p.id, g_rng));
        bool liveMulti = (g_controlMode > 0 && g_vib.connectedCount() >= 2);
        if (!liveMulti && g_voteStyle == 0) {
            for (auto& p : g_game.players) if (!p.isBot) g_game.votes[p.id] = 1;
            g_voteQueue.clear();
            g_voteCursor = 0; g_voteCurtain = false;
            g_gridFocus = 0;
        } else {
            g_voteQueue.clear();
            for (auto& p : g_game.players) if (!p.isBot && g_game.votes[p.id] < 0) g_voteQueue.push_back(p.id);
            g_voteCursor = 0; g_voteCurtain = false;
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
        g_missionCursorUi = 0; g_missionCurtain = false;
        g_missionSwapped = (g_rng() & 1) != 0;
        g_missionChoice = -1;
        // Multi-Controle: vibra APENAS os controles dos convocados!
        if (g_controlMode == 1 && g_vib.connectedCount() >= 2) {
            for (int seat : g_missionQueueUi) vibrateForPlayer(seat, VibPattern::Double);
        }
        if (g_missionQueueUi.empty() && allMissionCardsIn(g_game)) resolveMission(g_game, g_rng);
    }
    if (g_game.phase == Phase::Assassination) {
        g_lastHeartbeatAt = elapsedSec();
        g_sfx.play(Sfx::Sabotage);
        g_fx.shake(10.0, 0.35);
        g_vib.pulseAll(VibPattern::LongStrong);
    }
    if (g_game.phase == Phase::GameOver) {
        bool blue = g_game.winner == Faction::Resistance;
        if (!g_statsRecordedForMatch) {
            g_statsRecordedForMatch = true;
            g_statsGames++;
            if (blue) g_statsResWins++; else g_statsSpyWins++;
            saveFamilyStats();
        }
        g_sfx.play(blue ? Sfx::Victory : Sfx::Defeat);
        g_fx.burst(W / 2, 240, blue ? C_RES : C_SPY, 44);
        g_vib.pulseAll(blue ? VibPattern::Double : VibPattern::TripleSpy);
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
        g_botActed = true; g_botTimer = now;
        autoSave();
    }
    if (ph == Phase::Assassination && g_game.assassinId >= 0 && g_game.players[g_game.assassinId].isBot) {
        int target = botAssassinationTarget(g_game, g_game.assassinId, g_rng);
        if (target >= 0) {
            Phase before = g_game.phase;
            assassinate(g_game, target); g_botActed = true; clearSave(); afterPhaseChange(before);
        }
    }
}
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
// Votos simultâneos de TODOS os controles conectados (TeamVote + MissionExecution em Multi-Controle!)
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
                    if (d & HidNpadButton_A) { castVote(g_game, seat, true); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & HidNpadButton_B) { castVote(g_game, seat, false); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                }
            } else {
                for (int half = 0; half < 2; half++) {
                    int seat = i * 2 + half;
                    if (seat >= int(g_game.players.size()) || g_game.players[seat].isBot || g_game.votes[seat] >= 0) continue;
                    u64 yes = half == 0 ? HidNpadButton_A : HidNpadButton_X;
                    u64 no = half == 0 ? HidNpadButton_B : HidNpadButton_Y;
                    if (d & yes) { castVote(g_game, seat, true); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & no) { castVote(g_game, seat, false); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                }
            }
            while (g_voteCursor < int(g_voteQueue.size()) &&
                   g_game.votes[g_voteQueue[g_voteCursor]] >= 0) { g_voteCursor++; }
            if (allVotesCast(g_game) && !g_game.voteBannerActive) {
                resolveVote(g_game);
                if (!g_game.lastVoteResult.approved) { g_sfx.play(Sfx::Sabotage); g_fx.shake(8.0, 0.25); }
                else g_sfx.play(Sfx::Success);
                autoSave();
            }
        } else if (g_game.phase == Phase::MissionExecution && g_controlMode == 1 && liveMulti) {
            int seat = i;
            if (seat < int(g_game.players.size()) && !g_game.players[seat].isBot) {
                auto it = std::find(g_game.missionQueue.begin(), g_game.missionQueue.end(), seat);
                if (it != g_game.missionQueue.end()) {
                    int idx = int(it - g_game.missionQueue.begin());
                    if (g_game.missionCards[idx] < 0 && (d & (HidNpadButton_A | HidNpadButton_B))) {
                        bool wantSuccess = (d & HidNpadButton_A) != 0;
                        // Anti-cola total: se Resistência apertar B, envia Sucesso silenciosamente sem vazar na TV!
                        if (!wantSuccess && g_game.players[seat].faction == Faction::Resistance) wantSuccess = true;
                        submitMissionCard(g_game, seat, wantSuccess);
                        g_sfx.play(Sfx::Confirm);
                        vibrateForPlayer(seat, VibPattern::Short);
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
    loadProfiles();
    loadFamilyStats();
    g_vib.init(g_rumble);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { logLine(std::string("SDL_Init FALHOU: ") + SDL_GetError()); return 1; }
    g_sfx.init();
    g_sfx.setVolumeLevel(g_volumeLevel);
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
    g_introStart = lastFrameSec;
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
                        else if (hb.kind == HIT_RULES_TAB) { g_rulesTab = hb.arg; clickFeedback(Sfx::Move); }
                        else if (hb.kind == HIT_CONFIG_ITEM) { g_configFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_SETUP_ITEM) { g_setupFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_SETUP_TAB) { g_setupTab = hb.arg; g_setupFocus = 0; clickFeedback(Sfx::Move); }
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
        } else if (g_introActive) {
            if (down & (HidNpadButton_A | HidNpadButton_B | HidNpadButton_Plus)) g_introActive = false;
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
        } else if (g_confirmOpen) {
            if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); g_confirmOpen = false; }
            else if (down & HidNpadButton_A) {
                clickFeedback(Sfx::Confirm);
                if (g_confirmAction == 1) {
                    clearSave(); g_hasGame = false; g_paused = false; g_preMatchSummary = false;
                    setScreen(SCR_TITLE); g_titleFocus = 0; toast("Partida encerrada.");
                } else if (g_confirmAction == 2) {
                    clearSave(); toast("Partida salva apagada.");
                }
                g_confirmOpen = false;
            }
        } else if (g_tutorialOpen) {
            if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); g_tutorialOpen = false; }
            else if (down & HidNpadButton_A) {
                clickFeedback(Sfx::Confirm);
                g_tutorialStep++;
                if (g_tutorialStep >= 3) { g_tutorialOpen = false; g_tutorialStep = 0; }
            }
        } else if (g_peekStage > 0) {
            int n = int(g_game.players.size());
            if (g_peekStage == 1) {
                if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) { g_peekTarget = std::min(n - 1, g_peekTarget + 1); clickFeedback(); }
                if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) { g_peekTarget = std::max(0, g_peekTarget - 1); clickFeedback(); }
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_peekTarget = std::min(n - 1, g_peekTarget + 2); clickFeedback(); }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_peekTarget = std::max(0, g_peekTarget - 2); clickFeedback(); }
                if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); g_peekStage = 0; }
                else if (down & HidNpadButton_A) {
                    clickFeedback(Sfx::Confirm);
                    g_peekStage = 2; g_revealHold = 0.0; g_revealHoldLocked = true;
                }
            } else if (g_peekStage == 2) {
                if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); g_peekStage = 0; }
                else if (!(held & HidNpadButton_A)) { g_revealHoldLocked = false; g_revealHold = 0.0; }
                else if (!g_revealHoldLocked) {
                    g_revealHold += dt;
                    if (g_revealHold >= 0.65) {
                        g_peekStage = 3; g_peekShownAt = nowSec;
                        g_revealHold = 0.0; g_revealHoldLocked = true;
                        g_sfx.play(Sfx::RevealCard);
                        vibrateForPlayer(g_peekTarget, patternForRole(g_game.players[g_peekTarget].role));
                    }
                }
            } else if (g_peekStage == 3) {
                if (down & (HidNpadButton_A | HidNpadButton_B)) {
                    clickFeedback(Sfx::Confirm);
                    g_peekStage = 0; g_paused = false;
                }
            }
        } else if (g_historyOpen) {
            int totalPages = std::max(1, (int(g_game.history.size()) + 5) / 6);
            if (down & (HidNpadButton_B | HidNpadButton_Y)) { clickFeedback(Sfx::Back); g_historyOpen = false; }
            else if (down & (HidNpadButton_L | HidNpadButton_Left)) { g_historyPage = std::max(0, g_historyPage - 1); clickFeedback(); }
            else if (down & (HidNpadButton_R | HidNpadButton_Right)) { g_historyPage = std::min(totalPages - 1, g_historyPage + 1); clickFeedback(); }
        } else if (g_paused) {
            if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_pauseFocus = (g_pauseFocus + 1) % 5; clickFeedback(); }
            if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_pauseFocus = (g_pauseFocus + 4) % 5; clickFeedback(); }
            if (down & (HidNpadButton_B | HidNpadButton_Minus)) { clickFeedback(Sfx::Back); g_paused = false; }
            if (down & HidNpadButton_A) {
                clickFeedback(Sfx::Confirm);
                if (g_pauseFocus == 0) g_paused = false;
                else if (g_pauseFocus == 1) { g_peekStage = 1; g_peekTarget = 0; }
                else if (g_pauseFocus == 2) { g_paused = false; setScreen(SCR_RULES); }
                else if (g_pauseFocus == 3) { autoSave(); g_paused = false; setScreen(SCR_TITLE); g_titleFocus = 0; }
                else {
                    g_confirmOpen = true; g_confirmAction = 1;
                    g_confirmTitle = "ENCERRAR PARTIDA?";
                    g_confirmSub = "A partida atual será apagada e você voltará ao menu inicial.";
                }
            }
        } else if (g_screen == SCR_PADTEST) {
            for (int i = 0; i < 8; i++) {
                u64 d = padGetButtonsDown(&pads[i]);
                if (d) {
                    g_padTestFlash[i] = nowSec;
                    g_padTestLastBtn[i] = (d & HidNpadButton_A) ? "A" : (d & HidNpadButton_B) ? "B"
                        : (d & HidNpadButton_X) ? "X" : (d & HidNpadButton_Y) ? "Y"
                        : (d & HidNpadButton_Plus) ? "+" : (d & HidNpadButton_Minus) ? "-"
                        : (d & HidNpadButton_L) ? "L" : (d & HidNpadButton_R) ? "R" : "D-Pad";
                    g_sfx.play(Sfx::Confirm);
                    g_vib.pulse(i, VibPattern::Short);
                }
            }
            if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); setScreen(SCR_RULES); }
        } else if (g_screen == SCR_TITLE) {
            auto items = homeItems();
            if (g_titleFocus >= int(items.size())) g_titleFocus = int(items.size()) - 1;
            if (down & (HidNpadButton_Down | HidNpadButton_Right | HidNpadButton_StickLDown | HidNpadButton_StickLRight)) {
                g_titleFocus = std::min(int(items.size()) - 1, g_titleFocus + 1);
                clickFeedback();
            }
            if (down & (HidNpadButton_Up | HidNpadButton_Left | HidNpadButton_StickLUp | HidNpadButton_StickLLeft)) {
                g_titleFocus = std::max(0, g_titleFocus - 1);
                clickFeedback();
            }
            if (down & HidNpadButton_X) { clickFeedback(Sfx::Confirm); g_tutorialOpen = true; g_tutorialStep = 0; }
            else if (down & HidNpadButton_Plus) { clickFeedback(Sfx::Confirm); setScreen(SCR_SETUP); g_setupTab = 0; g_setupFocus = 0; }
            else if (down & HidNpadButton_Minus) { clickFeedback(Sfx::Confirm); setScreen(SCR_NET); }
            else if (down & HidNpadButton_B) running = false;
            else if (down & HidNpadButton_A) {
                clickFeedback(Sfx::Confirm);
                int act = items[std::min(g_titleFocus, int(items.size()) - 1)].action;
                if (act == 0) { setScreen(SCR_SETUP); g_setupTab = 0; g_setupFocus = 0; }
                else if (act == 1) { setScreen(SCR_RULES); g_rulesTab = 0; }
                else if (act == 2) { g_updateAnswered = false; updateCheckForce(); toast("Verificando atualização no GitHub agora..."); }
                else if (act == 5) {
                    if (loadSave()) { setScreen(SCR_GAME); g_revealShown = false; g_nightActive = false; enterPhase(); }
                    else { toast("A partida salva não abriu. Comece uma nova."); clearSave(); }
                }
                else running = false;
            }
        } else if (g_screen == SCR_RULES) {
            if (down & HidNpadButton_R) { g_rulesTab = (g_rulesTab + 1) % 4; clickFeedback(); }
            if (down & HidNpadButton_L) { g_rulesTab = (g_rulesTab + 3) % 4; clickFeedback(); }
            if (down & HidNpadButton_B) {
                clickFeedback(Sfx::Back);
                setScreen(g_hasGame && g_game.phase != Phase::GameOver ? SCR_GAME : SCR_TITLE);
            }
            if (g_rulesTab == 3) {
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_configFocus = (g_configFocus + 1) % 9; clickFeedback(); }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_configFocus = (g_configFocus + 8) % 9; clickFeedback(); }
                if (down & HidNpadButton_A) {
                    clickFeedback(Sfx::Confirm);
                    if (g_configFocus == 0) { g_rumble = !g_rumble; g_vib.onToggleChanged(g_rumble); saveConfig(); }
                    else if (g_configFocus == 1) { g_volumeLevel = (g_volumeLevel + 1) % 3; g_sfx.setVolumeLevel(g_volumeLevel); saveConfig(); }
                    else if (g_configFocus == 2) { g_controlMode = (g_controlMode + 1) % 3; saveConfig(); }
                    else if (g_configFocus == 3) { g_voteStyle = (g_voteStyle + 1) % 2; saveConfig(); }
                    else if (g_configFocus == 4) { g_themeIdx = (g_themeIdx + 1) % 4; applyTheme(g_themeIdx); saveConfig(); }
                    else if (g_configFocus == 5) {
                        g_timerOption = (g_timerOption + 1) % 4;
                        g_timerRem = double(timerSecondsForOption(g_timerOption));
                        g_timerPaused = false; saveConfig();
                    } else if (g_configFocus == 6) { g_mediatorMode = !g_mediatorMode; saveConfig(); }
                    else if (g_configFocus == 7) { setScreen(SCR_PADTEST); }
                    else {
                        if (!g_hasSave) toast("Não há partida salva.");
                        else {
                            g_confirmOpen = true; g_confirmAction = 2;
                            g_confirmTitle = "APAGAR PARTIDA SALVA?";
                            g_confirmSub = "O progresso salvo no cartão SD será removido.";
                        }
                    }
                }
            }
        } else if (g_screen == SCR_SETUP) {
            if (down & HidNpadButton_R) { g_setupTab = (g_setupTab + 1) % 3; g_setupFocus = 0; clickFeedback(); }
            else if (down & HidNpadButton_L) { g_setupTab = (g_setupTab + 2) % 3; g_setupFocus = 0; clickFeedback(); }
            else if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); saveProfiles(); setScreen(SCR_TITLE); }
            else if (down & HidNpadButton_Plus) {
                if (selectedCount() < 5 || selectedCount() > 10) { clickFeedback(Sfx::Back); toast("Escolha de 5 a 10 jogadores."); }
                else { clickFeedback(Sfx::Confirm); startNewMatch(); }
            } else if (g_setupTab == 0) {
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_setupFocus = (g_setupFocus + 1) % 6; clickFeedback(); }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_setupFocus = (g_setupFocus + 5) % 6; clickFeedback(); }
                if (g_setupFocus == 0 && (down & (HidNpadButton_Left | HidNpadButton_StickLLeft))) {
                    adjustPlayerCountTo(selectedCount() - 1); clickFeedback(Sfx::Confirm);
                } else if (g_setupFocus == 0 && (down & (HidNpadButton_Right | HidNpadButton_StickLRight))) {
                    adjustPlayerCountTo(selectedCount() + 1); clickFeedback(Sfx::Confirm);
                } else if (down & HidNpadButton_A) {
                    clickFeedback(Sfx::Confirm);
                    if (g_setupFocus == 0) adjustPlayerCountTo(selectedCount() >= 10 ? 5 : selectedCount() + 1);
                    else if (g_setupFocus == 1) { g_setupMode = (g_setupMode == Mode::Complete) ? Mode::Classic : Mode::Complete; saveProfiles(); }
                    else {
                        if (g_setupMode == Mode::Classic) toast("Papéis especiais são do Modo 2 (Completo).");
                        else {
                            bool* flags[4] = {&g_setupOpts.bodyguard, &g_setupOpts.falseCommander,
                                              &g_setupOpts.deepCover, &g_setupOpts.blindSpy};
                            *flags[g_setupFocus - 2] = !*flags[g_setupFocus - 2];
                            auto rec = reconcileRoleOptions(selectedCount(), g_setupMode, g_setupOpts);
                            g_setupOpts = rec.options;
                            saveProfiles();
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
                if (g_setupFocus != prevF) clickFeedback();
                if ((down & HidNpadButton_X) && g_setupFocus < 18 && g_sel[g_setupFocus]) {
                    g_botFlag[g_setupFocus] = !g_botFlag[g_setupFocus];
                    saveProfiles(); clickFeedback(Sfx::Confirm);
                }
                if ((down & HidNpadButton_Y) && g_setupFocus < 18) {
                    std::string edited;
                    if (editNameWithSwkbd(playerDisplayName(g_setupFocus), edited)) {
                        g_customNames[g_setupFocus] = edited;
                        saveProfiles();
                        toast("Nome atualizado: " + edited, 3);
                    }
                }
                if ((down & HidNpadButton_Minus) && g_setupFocus < 18) {
                    g_customColor[g_setupFocus] = (g_customColor[g_setupFocus] + 1) % 10;
                    g_customAvatar[g_setupFocus] = (g_customAvatar[g_setupFocus] + 1) % 10;
                    saveProfiles(); clickFeedback(Sfx::Confirm);
                }
                if (down & HidNpadButton_A) {
                    clickFeedback(Sfx::Confirm);
                    int f = g_setupFocus;
                    if (g_sel[f] && selectedCount() <= 5) toast("Precisa de pelo menos 5 jogadores.");
                    else if (!g_sel[f] && selectedCount() >= 10) toast("No máximo 10 jogadores.");
                    else { g_sel[f] = !g_sel[f]; saveProfiles(); }
                }
            } else {
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) { g_setupFocus = (g_setupFocus + 1) % 7; clickFeedback(); }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) { g_setupFocus = (g_setupFocus + 6) % 7; clickFeedback(); }
                if (g_setupFocus == 4 && (down & HidNpadButton_X)) {
                    g_mediatorMode = !g_mediatorMode; saveConfig(); clickFeedback(Sfx::Confirm);
                } else if (g_setupFocus == 6 && (down & HidNpadButton_X)) {
                    if (!g_rumble) toast("A vibração está desligada.");
                    else { g_vib.pulse(0, VibPattern::DemoAll); toast("1 pulso (Azul) -> 2 pulsos (Especial) -> 3 pulsos fortes (ESPIÃO!)", 5); }
                } else if (down & (HidNpadButton_A | HidNpadButton_Right | HidNpadButton_Left)) {
                    clickFeedback(Sfx::Confirm);
                    if (g_setupFocus == 0) { g_controlMode = (g_controlMode + 1) % 3; saveConfig(); }
                    else if (g_setupFocus == 1) { g_voteStyle = (g_voteStyle + 1) % 2; saveConfig(); }
                    else if (g_setupFocus == 2) {
                        g_timerOption = (g_timerOption + 1) % 4;
                        g_timerRem = double(timerSecondsForOption(g_timerOption));
                        g_timerPaused = false; saveConfig();
                    } else if (g_setupFocus == 3) {
                        g_themeIdx = (g_themeIdx + 1) % 4; applyTheme(g_themeIdx); saveConfig();
                    } else if (g_setupFocus == 4) {
                        g_volumeLevel = (g_volumeLevel + 1) % 3; g_sfx.setVolumeLevel(g_volumeLevel); saveConfig();
                    } else if (g_setupFocus == 5) {
                        g_rumble = !g_rumble; g_vib.onToggleChanged(g_rumble); saveConfig();
                    } else if (g_setupFocus == 6) {
                        setScreen(SCR_PADTEST);
                    }
                }
            }
        } else if (g_screen == SCR_NET) {
            if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); setScreen(SCR_TITLE); }
        } else if (g_screen == SCR_GAME) {
            if (g_preMatchSummary) {
                if (down & HidNpadButton_A) { clickFeedback(Sfx::Confirm); g_preMatchSummary = false; g_revealHold = 0.0; g_revealHoldLocked = true; }
                else if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); g_preMatchSummary = false; setScreen(SCR_SETUP); }
            } else {
                bool secretOpen = (g_game.phase == Phase::RoleReveal && g_revealShown);
                if (!secretOpen && (down & HidNpadButton_Minus)) { clickFeedback(Sfx::Back); g_paused = true; g_pauseFocus = 0; autoSave(); }
                else if (!secretOpen && g_game.phase != Phase::RoleReveal && !g_nightActive && (down & HidNpadButton_Y)) {
                    clickFeedback(Sfx::Confirm);
                    g_historyOpen = true;
                    g_historyPage = std::max(0, (int(g_game.history.size()) - 1) / 6);
                } else {
                    simultaneousInput(pads);
                    botStep(); botConfirmStep();
                    Phase ph = g_game.phase;
                    if (g_nightActive) {
                        if (down & HidNpadButton_A) {
                            clickFeedback(Sfx::Confirm);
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
                                    g_revealShownAt = nowSec;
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
                            clickFeedback(Sfx::Confirm);
                            g_revealShown = false;
                            g_revealHold = 0.0;
                            g_revealHoldLocked = true;
                            Phase before = ph;
                            confirmRevealSeen(g_game);
                            if (g_game.phase != before) {
                                g_nightSteps = nightNarrationSteps(g_game.mode, g_game.roleOptions);
                                g_nightStep = 0; g_nightActive = true; autoSave();
                            } else autoSave();
                        }
                    } else if (ph == Phase::TeamProposal) {
                        if (g_timerOption > 0 && !g_timerPaused && g_timerRem > 0.0) {
                            g_timerRem = std::max(0.0, g_timerRem - dt);
                            int remSec = int(ceil(g_timerRem));
                            if (remSec <= 10 && remSec > 0 && remSec != g_timerLastBeep) {
                                g_timerLastBeep = remSec; g_sfx.play(Sfx::Tick);
                            } else if (remSec == 0 && g_timerLastBeep != 0) {
                                g_timerLastBeep = 0; g_sfx.play(Sfx::Sabotage); g_vib.pulseAll(VibPattern::Double);
                            }
                        }
                        if (!g_game.players[g_game.leaderIndex].isBot) {
                            int prevG = g_gridFocus;
                            gridMove(down);
                            if (g_gridFocus != prevG) clickFeedback();
                            if (g_timerOption > 0 && (down & HidNpadButton_X)) {
                                g_timerPaused = !g_timerPaused; clickFeedback(Sfx::Confirm);
                            }
                            if (down & HidNpadButton_A) {
                                if (toggleTeamMember(g_game, g_gridFocus)) {
                                    bool nowIn = std::find(g_game.proposedTeam.begin(), g_game.proposedTeam.end(), g_gridFocus) != g_game.proposedTeam.end();
                                    g_sfx.play(nowIn ? Sfx::Convoke : Sfx::Back);
                                    int cols = gridCols();
                                    int gw = (1152 - (cols - 1) * 18) / cols;
                                    int cx = 64 + (g_gridFocus % cols) * (gw + 18) + gw / 2;
                                    int cy = 194 + (g_gridFocus / cols) * (204 + 16) + 102;
                                    g_fx.pulse(cx, cy, nowIn ? C_RES : C_MUTED, 100, 0.36);
                                    if (g_controlMode > 0) vibrateForPlayer(g_gridFocus, VibPattern::Short);
                                    else g_vib.pulse(0, VibPattern::Short);
                                }
                                autoSave();
                            }
                            if (down & HidNpadButton_Plus) {
                                Phase before = ph;
                                if (confirmTeam(g_game)) { clickFeedback(Sfx::Confirm); afterPhaseChange(before); }
                                else { clickFeedback(Sfx::Back); toast("A equipe ainda não está cheia."); }
                            }
                        }
                    } else if (ph == Phase::TeamVote) {
                        if (g_game.voteBannerActive) {
                            if (down & HidNpadButton_A) {
                                clickFeedback(Sfx::Confirm);
                                Phase before = ph;
                                finishVoteBanner(g_game);
                                if (g_game.phase == Phase::GameOver) clearSave();
                                afterPhaseChange(before);
                            }
                        } else if (!(g_controlMode > 0 && g_vib.connectedCount() >= 2) && g_voteStyle == 0) {
                            if (!g_roomVoteReady) {
                                if (down & HidNpadButton_A) { g_roomVoteReady = true; clickFeedback(Sfx::Confirm); }
                            } else {
                                int prevG = g_gridFocus;
                                gridMove(down);
                                if (g_gridFocus != prevG) clickFeedback();
                                if (down & HidNpadButton_A) {
                                    if (g_gridFocus >= 0 && g_gridFocus < int(g_game.players.size())) {
                                        if (g_game.players[g_gridFocus].isBot) {
                                            clickFeedback(Sfx::Back);
                                            toast("O voto do BOT já foi definido automaticamente.");
                                        } else {
                                            g_game.votes[g_gridFocus] = (g_game.votes[g_gridFocus] == 1) ? 0 : 1;
                                            clickFeedback(g_game.votes[g_gridFocus] == 1 ? Sfx::Confirm : Sfx::Back);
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
                            // NOVO v0.7.0: Voto direto na mesa com todos os cards visíveis (A = Aprova, B = Rejeita)
                            int seat = g_voteQueue[g_voteCursor];
                            if (down & (HidNpadButton_A | HidNpadButton_B)) {
                                castVote(g_game, seat, (down & HidNpadButton_A) != 0);
                                g_sfx.play(Sfx::Confirm);
                                vibrateForPlayer(seat, VibPattern::Short);
                                g_voteCursor++;
                                while (g_voteCursor < int(g_voteQueue.size()) &&
                                       g_game.votes[g_voteQueue[g_voteCursor]] >= 0) g_voteCursor++;
                                if (allVotesCast(g_game)) {
                                    resolveVote(g_game);
                                    if (!g_game.lastVoteResult.approved) { g_sfx.play(Sfx::Sabotage); g_fx.shake(8.0, 0.25); }
                                    else g_sfx.play(Sfx::Success);
                                    g_vib.pulseAll(g_game.lastVoteResult.approved ? VibPattern::Short : VibPattern::LongStrong);
                                }
                                autoSave();
                            }
                        }
                    } else if (ph == Phase::MissionExecution) {
                        bool liveMulti = (g_controlMode == 1 && g_vib.connectedCount() >= 2);
                        if (!liveMulti && g_missionCursorUi < int(g_missionQueueUi.size())) {
                            // NOVO v0.7.0: Todos os convocados visíveis + voto direto secreto (A = Sucesso, B = Sabotar)
                            int seat = g_missionQueueUi[g_missionCursorUi];
                            if (down & (HidNpadButton_A | HidNpadButton_B)) {
                                bool success = (down & HidNpadButton_A) != 0;
                                if (!success && g_game.players[seat].faction == Faction::Resistance) {
                                    clickFeedback(Sfx::Back);
                                    toast("Time Azul (Resistência) só pode enviar SUCESSO (A).");
                                } else {
                                    submitMissionCard(g_game, seat, success);
                                    g_sfx.play(Sfx::Confirm);
                                    vibrateForPlayer(seat, VibPattern::Short);
                                    g_missionCursorUi++;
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
                    } else if (ph == Phase::MissionReveal) {
                        int nCards = int(g_game.missionRevealCards.size());
                        if ((down & HidNpadButton_A) && g_missionRevealLastShown >= nCards) {
                            clickFeedback(Sfx::Confirm);
                            Phase before = ph;
                            finishMissionReveal(g_game);
                            if (g_game.phase == Phase::GameOver) clearSave();
                            afterPhaseChange(before);
                        }
                    } else if (ph == Phase::Assassination) {
                        if (g_game.assassinId >= 0 && !g_game.players[g_game.assassinId].isBot) {
                            int prevG = g_gridFocus;
                            gridMove(down);
                            if (g_gridFocus != prevG) clickFeedback();
                            if (down & HidNpadButton_A) {
                                Phase before = ph;
                                if (g_gridFocus == g_game.assassinId) { clickFeedback(Sfx::Back); toast("Você não pode atirar em si mesmo."); }
                                else if (assassinate(g_game, g_gridFocus)) { clearSave(); afterPhaseChange(before); }
                                else { clickFeedback(Sfx::Back); toast("Esse alvo não vale. Escolha alguém do time azul!"); }
                            }
                        }
                    } else if (ph == Phase::GameOver) {
                        if (down & HidNpadButton_A) {
                            clickFeedback(Sfx::Confirm);
                            std::vector<int> fam; std::vector<bool> bots;
                            for (auto& p : g_game.players) { fam.push_back(p.familyId); bots.push_back(p.isBot); }
                            Mode m = g_game.mode; RoleOptions o = g_game.roleOptions;
                            g_game = GameState(); g_game.mode = m; g_game.roleOptions = o;
                            g_game.players = makePlayers(fam, bots);
                            for (auto& p : g_game.players) p.name = playerDisplayName(p.familyId);
                            if (startMatch(g_game, g_rng)) {
                                g_preMatchSummary = false; g_statsRecordedForMatch = false;
                                g_revealShown = false; g_revealVibratedFor = -1; g_nightActive = false;
                                g_revealHold = 0.0; g_revealHoldLocked = true;
                                g_phaseStart = elapsedSec(); autoSave();
                            }
                        }
                        if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); setScreen(SCR_TITLE); g_hasGame = false; }
                    }
                }
            }
        }

        g_hits.clear();
        double t = elapsedSec();
        int mood = 0;
        if (g_screen == SCR_GAME && g_hasGame) {
            if (g_game.phase == Phase::Assassination) mood = 3;
            else if (g_game.phase == Phase::TeamVote) mood = 2;
            else if (g_game.phase == Phase::MissionExecution) mood = 1;
            else if (g_game.phase == Phase::GameOver) mood = 4;
        }
        drawBackdrop(t, mood);
        if (g_introActive) {
            drawIntro(t);
        } else {
            if (g_screen == SCR_TITLE) drawTitle(t);
            else if (g_screen == SCR_RULES) drawRules();
            else if (g_screen == SCR_SETUP) drawSetup();
            else if (g_screen == SCR_NET) drawNet();
            else if (g_screen == SCR_PADTEST) drawPadTest(t);
            else drawGame(t);
        }
        g_fx.render();
        if (g_screen == SCR_GAME && !g_paused && !g_historyOpen && g_peekStage == 0) drawRoundBannerOverlay(t);
        if (g_historyOpen) drawHistoryOverlay();
        if (g_paused && g_peekStage == 0) drawPause();
        if (g_peekStage > 0) drawPeekOverlay(t);
        if (g_tutorialOpen) drawTutorialOverlay();
        if (g_confirmOpen) drawConfirmOverlay();
        if (g_installing) drawInstalling(t);
        else if (g_pendingModal) drawPendingModal();
        else if (g_updateFailed) drawUpdateFailedModal();
        else if (g_downloading) drawDownloadModal();
        else if (g_updateModal) drawUpdateModal();
        drawScreenFade(t - g_screenChangeAt);
        if (!g_toast.empty() && t < g_toastUntil) {
            int tw = std::min(textWidth(g_fontBodyBold, g_toast, 19) + 56, 1120);
            roundedRect((W - tw) / 2, 586, tw, 44, 12, hex(0x14532D), C_GREEN, 2);
            drawText(g_fontBodyBold, g_toast, 19, hex(0xDCFCE7), W / 2, 609, 1);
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
                    g_updateFailed = true;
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
