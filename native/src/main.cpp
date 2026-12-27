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
#include "ui_home.h"
#include "vibration.h"

static const char* kVersion = "0.9.1";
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

static int g_titleFocus = 1;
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
static std::string playerPortraitKey(const game::Player& p) {
    int fi = p.familyId;
    int idx = (fi >= 0 && fi < 18) ? (g_customAvatar[fi] % 10) : (p.id % 10);
    return "portrait_" + std::to_string(idx);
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

// ---------- HUD SUPERIOR AAA (estilo Foto2 / Foto3) ----------
static void drawScoreBar(double t = 0.0) {
    // HUD v1.6: y=0..110, fundo rgba(8,12,19,0.94), borda inferior 1px #2B3A4F
    setColor({8, 12, 19, 240});
    SDL_Rect topBg{0, 0, W, 110};
    SDL_RenderFillRect(g_ren, &topBg);
    setColor(C_BORDER);
    SDL_Rect botBorder{0, 109, W, 1};
    SDL_RenderFillRect(g_ren, &botBorder);

    // Asa esquerda: RESISTÊNCIA (w=348, padding 48)
    setColor({11, 43, 74, 155});
    SDL_Rect leftWing{0, 0, 348, 107}; SDL_RenderFillRect(g_ren, &leftWing);
    setColor(C_RES);
    SDL_Rect leftLine{0, 107, 348, 3}; SDL_RenderFillRect(g_ren, &leftLine);
    roundedRect(48, 24, 62, 62, 14, {46, 155, 255, 42}, C_RES, 2);
    drawSpriteTinted("v16_shield", 58, 34, 42, 42, C_ACCENT);
    drawText(g_fontUi800, "RESISTÊNCIA", 15, C_CMD, 126, 36);
    drawText(g_fontDisp800, std::to_string(g_game.resistanceScore), 42, C_TEXT, 126, 72);
    int swBlue = textWidth(g_fontDisp800, std::to_string(g_game.resistanceScore), 42);
    drawText(g_fontDisp700, " / 3", 24, C_MUTED, 126 + swBlue + 2, 78);

    // Asa direita: ESPIÕES (w=348, padding 48)
    setColor({58, 14, 21, 155});
    SDL_Rect rightWing{W - 348, 0, 348, 107}; SDL_RenderFillRect(g_ren, &rightWing);
    setColor(C_SPY);
    SDL_Rect rightLine{W - 348, 107, 348, 3}; SDL_RenderFillRect(g_ren, &rightLine);
    roundedRect(W - 48 - 62, 24, 62, 62, 14, {224, 51, 63, 42}, C_SPY, 2);
    drawSpriteTinted("v16_mask", W - 48 - 52, 34, 42, 42, hex(0xFF9AA3));
    int spyTextRight = W - 48 - 62 - 16;
    drawText(g_fontUi800, "ESPIÕES", 15, hex(0xFF9AA3), spyTextRight, 36, 2);
    int swSlash = textWidth(g_fontDisp700, " / 3", 24);
    drawText(g_fontDisp700, " / 3", 24, C_MUTED, spyTextRight, 78, 2);
    drawText(g_fontDisp800, std::to_string(g_game.spyScore), 42, C_TEXT, spyTextRight - swSlash - 2, 72, 2);

    // Centro: RODADA N + 5 pílulas ovais R1..R5 (68x30) + DEFCON
    int roundNum = std::min(5, g_game.missionIndex + 1);
    std::string rLbl = "RODADA " + std::to_string(roundNum);
    drawText(g_fontUi800, rLbl, 15, C_TEXT2, W / 2, 20, 1);

    const int pw = 68, ph = 30, pgap = 12;
    int totalPw = 5 * pw + 4 * pgap;
    int px0 = (W - totalPw) / 2;
    for (int i = 0; i < 5; i++) {
        auto& r = g_game.missionResults[i];
        bool cur = (i == g_game.missionIndex && g_game.phase != game::Phase::GameOver);
        int st = 0;
        if (r.completed) st = (r.outcome == game::Faction::Resistance) ? 1 : 2;
        else if (cur) st = 3;
        int extra = cur ? int(round(2.5 * (0.5 + 0.5 * sin(t * 3.9)))) : 0;
        drawRoundPillV16(px0 + i * (pw + pgap) - extra, 36 - extra / 2, pw + extra * 2, ph + extra, i + 1, st, false);
    }

    // Linha inferior discreta: DEFCON (ou cronômetro de debate quando ativo)
    if (g_timerOption > 0 && g_game.phase == game::Phase::TeamProposal) {
        int remSec = std::max(0, int(ceil(g_timerRem)));
        char tbuf[32]; snprintf(tbuf, sizeof(tbuf), "DEBATE %02d:%02d", remSec / 60, remSec % 60);
        Color tc = (!g_timerPaused && remSec <= 10) ? C_SPY : C_TEXT2;
        drawText(g_fontUi800, g_timerPaused ? "DEBATE PAUSADO" : tbuf, 13, tc, W / 2 - 108, 88, 2);
    }
    int dStartX = W / 2 - 54;
    drawText(g_fontUi800, "REJEIÇÕES", 12, C_MUTED, dStartX - 10, 88, 2);
    for (int k = 0; k < 5; k++) {
        bool on = k < g_game.consecutiveRejections;
        int dx = dStartX + k * 20;
        fillCircle(dx, 88, 7, on ? hex(0xFFC2C8) : hex(0x46586E));
        fillCircle(dx, 88, 5, on ? C_SPY : hex(0x1B2839));
    }
}

// ---------- HOME v1.6 (conversão 1:1 via ui_home.h) ----------
static std::string homeSaveDesc() {
    if (!g_hasGame) return "Retomar partida salva";
    return "Rodada " + std::to_string(g_game.missionIndex + 1) + " · Resistência " +
           std::to_string(g_game.resistanceScore) + " × " + std::to_string(g_game.spyScore);
}
static std::vector<HomeCardSpec> homeItems() {
    return buildHomeCards(g_hasSave, homeSaveDesc());
}

static void drawIntro(double t) {
    double el = std::max(0.0, t - g_introStart);
    if (!g_introSoundPlayed) { g_introSoundPlayed = true; g_sfx.play(Sfx::Intro); g_vib.pulseAll(VibPattern::Short); }
    double p = std::min(1.0, el / 0.85);
    double ease = 1.0 - (1.0 - p) * (1.0 - p) * (1.0 - p);
    int leftX = int(-140 + (W / 2 - 220 + 140) * ease);
    int rightX = int(W + 20 - (W + 20 - (W / 2 + 80)) * ease);
    drawSprite("resistance_shield", leftX, 200, 140);
    drawSprite("spy_mask", rightX, 200, 140);
    if (el > 0.65) {
        double flash = std::max(0.0, 1.0 - (el - 0.65) / 0.45);
        if (flash > 0.01) {
            Color fl = C_FOCUS; fl.a = Uint8(flash * 140);
            fillCircle(W / 2, 270, int(180 + (1.0 - flash) * 160), fl);
        }
        drawText(g_fontDisplay, "THE RESISTANCE", 68, C_TEXT, W / 2, 404, 1);
        drawText(g_fontBodyBold, "CONSELHO DE GUERRA", 22, C_FOCUS, W / 2, 458, 1);
    }
    drawText(g_fontBody, "Aperte (A) para pular", 16, C_MUTED, W / 2, 650, 1);
    if (el >= 2.0) g_introActive = false;
}

static void drawTutorialOverlay() {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({6, 9, 14, 238}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(140, 82, 1000, 536, 18, C_PANEL, C_FOCUS, 3);
    drawMetalRivets(140, 82, 1000, 536);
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
    roundedRect(430, 110, 420, 34, 17, C_HEADER, st.col, 2);
    drawText(g_fontBodyBold, st.badge, 15, st.col, W / 2, 128, 1);
    drawSprite(st.spr, W / 2 - 74, 166, 148);
    drawText(g_fontDisplay, st.title, 36, C_TEXT, W / 2, 356, 1);
    drawWrapped(g_fontBody, st.body, 22, C_TEXT2, W / 2, 412, 860, 32, 1);
    drawFooter({{"A", g_tutorialStep < 2 ? "Próximo passo" : "Entendi!"}, {"B", "Fechar"}}, 0, elapsedSec());
}

static void drawPadTest(double t) {
    drawPanelShell("TESTE E MAPA DE CONTROLES (AO VIVO)",
                   "Aperte qualquer botão em qualquer controle conectado (Joy-Con, Pro ou Xbox) para acender e vibrar.");
    int cols = 4, gapX = 20, gapY = 20;
    int cw = (1140 - 3 * gapX) / 4, ch = 220;
    for (int i = 0; i < 8; i++) {
        int col = i % cols, row = i / cols;
        int x = 70 + col * (cw + gapX), y = 132 + row * (ch + gapY);
        bool conn = g_vib.isSlotConnected(i) || (i == 0 && g_vib.isSlotConnected(8));
        bool lit = (t - g_padTestFlash[i]) < 0.65;
        Color border = lit ? C_GREEN : (conn ? C_RES : C_BORDER);
        Color bg = lit ? hex(0x113621) : (conn ? C_CARD : hex(0x12161E));
        roundedRect(x, y, cw, ch, 14, bg, border, lit ? 4 : 2);
        drawMetalRivets(x, y, cw, ch);
        if (lit) focusGlow(x, y, cw, ch, 14, C_GREEN, t);
        std::string slotLbl = (g_controlMode == 2 && i < 4)
            ? ("CONTROLE C" + std::to_string(i + 1))
            : ("CONTROLE P" + std::to_string(i + 1));
        drawText(g_fontDisplay, slotLbl, 22, lit ? C_GREEN : (conn ? C_TEXT : C_MUTED), x + cw / 2, y + 38, 1);
        drawPadIcon(x + cw / 2, y + 106, 2, lit ? C_GREEN : (conn ? C_CMD : C_MUTED), g_controlMode == 2 && i < 4);
        std::string st = lit ? ("BOTÃO: " + g_padTestLastBtn[i]) : (conn ? "CONECTADO" : "Desconectado");
        drawText(g_fontBodyBold, st, 17, lit ? hex(0xDCFCE7) : (conn ? C_CMD : C_MUTED), x + cw / 2, y + 178, 1);
    }
    drawFooter({{"B", "Voltar"}}, 0, t);
}

static void drawTitle(double t) {
    renderHomeV16(t, g_titleFocus, g_hasSave, homeSaveDesc(), kVersion,
                  [](int bx, int by, int cw, int ch, int i) { addHit(bx, by, cw, ch, HIT_TITLE_ITEM, i); });
}

static void drawRules() {
    drawPanelShell("REGRAS E CONFIGURAÇÕES", "Use L / R para trocar de aba e B para voltar.");
    const char* tabs[4] = {"REGRAS", "PAPÉIS", "CONTROLES", "CONFIGURAÇÕES"};
    for (int i = 0; i < 4; i++) {
        int tw = 276, tx = 56 + i * (tw + 16), ty = 110;
        bool active = g_rulesTab == i;
        roundedRect(tx, ty, tw, 46, 10, active ? hex(0x2D2614) : C_TAB, active ? C_FOCUS : C_BORDER, active ? 3 : 2);
        if (active) drawTacticalCorners(tx - 4, ty - 4, tw + 8, 54, 12, C_FOCUS, 2);
        drawText(g_fontDisplay, tabs[i], 19, active ? C_FOCUS : C_TEXT2, tx + tw / 2, ty + 24, 1);
        addHit(tx, ty, tw, 46, HIT_RULES_TAB, i);
    }
    int bx = 56, by = 176, bw = 1168;
    if (g_rulesTab == 0) {
        struct RuleCard { const char* num; const char* title; const char* desc; const char* spr; Color accent; Color topBg; };
        RuleCard cards[4] = {
            {"PASSO 1", "OBJETIVO",
             "Time Azul vence 3 missões. Time Vermelho sabota 3 missões ou força 5 rejeições seguidas.",
             "resistance_shield", C_RES, hex(0x0B243B)},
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
        int cw = (bw - 3 * gap) / 4, ch = 456;
        for (int i = 0; i < 4; i++) {
            int cx = bx + i * (cw + gap);
            roundedRect(cx + 4, by + 6, cw, ch, 16, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);
            roundedRect(cx, by, cw, ch, 16, C_CARD, cards[i].accent, 2);
            roundedRect(cx + 3, by + 3, cw - 6, 178, 13, cards[i].topBg, cards[i].topBg, 0);
            roundedRect(cx + 22, by + 14, 96, 26, 13, cards[i].accent, cards[i].accent, 0);
            drawText(g_fontBodyBold, cards[i].num, 13, C_DARK, cx + 70, by + 27, 1);
            drawSprite(cards[i].spr, cx + (cw - 116) / 2, by + 48, 116);
            drawText(g_fontDisplay, cards[i].title, 24, cards[i].accent, cx + cw / 2, by + 218, 1);
            drawWrapped(g_fontBody, cards[i].desc, 19, C_TEXT, cx + cw / 2, by + 266, cw - 30, 28, 1);
        }
    } else if (g_rulesTab == 1) {
        game::Role roles[8] = {game::Role::Resistance, game::Role::Commander, game::Role::Bodyguard,
            game::Role::Spy, game::Role::Assassin, game::Role::FalseCommander,
            game::Role::DeepCover, game::Role::BlindSpy};
        for (int i = 0; i < 8; i++) {
            int col = i % 2, row = i / 2;
            int rx = bx + col * (bw / 2 + 10), ry = by + row * 114, rw = bw / 2 - 10;
            auto meta = game::roleMeta(roles[i]);
            roundedRect(rx, ry, rw, 102, 12, C_CARD, C_BORDER, 2);
            drawSprite(meta.spriteKey, rx + 14, ry + 17, 68);
            drawText(g_fontDisplay, meta.name, 24, roleColor(roles[i]), rx + 96, ry + 30);
            drawWrapped(g_fontBody, meta.summary, 18, C_TEXT2, rx + 96, ry + 62, rw - 112, 22);
        }
    } else if (g_rulesTab == 2) {
        struct R { const char* k; const char* d; };
        R rows[5] = {
            {"D-Pad / Analógico", "Navegar e escolher (toque na tela funciona no portátil)"},
            {"A", "Confirmar (botão da direita). Segurar revela seu papel"},
            {"B", "Voltar (botão de baixo) ou rejeitar voto"},
            {"(+) / (-) / Y", "Confirmar equipe  •  Pausar e salvar  •  Dossiê (Y)"},
            {"L / R", "Trocar de aba e páginas do dossiê"},
        };
        for (int i = 0; i < 5; i++) {
            int ry = by + i * 68;
            roundedRect(bx, ry, bw, 56, 12, C_CARD, C_BORDER, 2);
            if (std::string(rows[i].k) == "A" || std::string(rows[i].k) == "B")
                drawButtonCross(bx + 56, ry + 28, rows[i].k[0], 15);
            else if (std::string(rows[i].k) == "L / R") drawShoulderIcon(bx + 56, ry + 28, "L/R");
            else if (std::string(rows[i].k).rfind("D-Pad", 0) == 0) drawDpadIcon(bx + 56, ry + 28);
            else drawText(g_fontDisplay, rows[i].k, 22, C_FOCUS, bx + 26, ry + 29);
            drawText(g_fontBody, rows[i].d, 20, C_TEXT, bx + 380, ry + 29);
        }
        int ry = by + 5 * 68 + 12;
        roundedRect(bx, ry, bw, 98, 14, hex(0x2B1115), C_SPY, 2);
        drawText(g_fontDisplay, "Vibração inequívoca por facção (individual por controle!)", 25, C_FOCUS, bx + 28, ry + 30);
        drawText(g_fontBodyBold, "1 pulso curto = Resistência (Azul)  •  2 pulsos = Especial Azul  •  3 pulsos fortes = ESPIÃO!",
                 20, C_TEXT, bx + 28, ry + 68);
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
            int ry = by - 4 + i * 52;
            bool f = g_configFocus == i;
            if (f) focusGlow(bx + 36, ry, bw - 72, 44, 10, C_FOCUS, elapsedSec());
            roundedRect(bx + 36, ry, bw - 72, 44, 10, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_BORDER, f ? 3 : 1);
            drawText(g_fontDisplay, labels[i], 21, f ? C_FOCUS : C_TEXT, bx + 68, ry + 23);
            int vw = textWidth(g_fontBodyBold, values[i], 17) + 32;
            roundedRect(bx + bw - 68 - vw, ry + 6, vw, 32, 16, C_HEADER, f ? C_FOCUS : C_BORDER, 1);
            drawText(g_fontBodyBold, values[i], 17, C_TEXT, bx + bw - 68 - vw / 2, ry + 23, 1);
            addHit(bx + 36, ry, bw - 72, 44, HIT_CONFIG_ITEM, i);
        }
    }
    addHit(0, 662, W, 58, HIT_BACK, 0);
    drawFooter({{"L/R", "Trocar aba"}, {"D-Pad", "Navegar"}, {"A", "Selecionar"}, {"B", "Voltar"}}, -1, elapsedSec());
}

static void drawNet() {
    drawPanelShell("REDE — DIAGNÓSTICO", "Fotografe esta tela se algo não conectar.");
    auto lines = updateNetPanelLines();
    if (lines.empty()) drawText(g_fontBody, "Aguardando as sondas de rede...", 20, C_TEXT2, 72, 160);
    int start = lines.size() > 15 ? int(lines.size()) - 15 : 0;
    int y = 148;
    for (int i = start; i < int(lines.size()); i++, y += 32) {
        std::string line = lines[i];
        if (line.size() > 104) line = line.substr(0, 104);
        Color col = C_TEXT2;
        if (line.find("FALHOU") != std::string::npos || line.find("sem servidor") != std::string::npos) col = hex(0xFCA5A5);
        else if (line.find("OK") != std::string::npos || line.find("FUNCIONOU") != std::string::npos) col = hex(0x86EFAC);
        else if (line.find("instala-pendente") != std::string::npos) col = C_FOCUS;
        drawText(g_fontBody, line, 18, col, 72, y);
    }
    addHit(0, 662, W, 58, HIT_BACK, 0);
    drawFooter({{"B", "Voltar"}}, 0, elapsedSec());
}

// ---------- SETUP AAA EM 3 ABAS (Aba 1 fiel à Foto5: 2 colunas + botões 5-10 + switches!) ----------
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
    double t = elapsedSec();

    // Barra superior metálica (Foto5)
    setColor({15, 20, 28, 240});
    SDL_Rect topBar{0, 0, W, 54}; SDL_RenderFillRect(g_ren, &topBar);
    setColor(C_BORDER);
    SDL_Rect topLine{0, 54, W, 2}; SDL_RenderFillRect(g_ren, &topLine);
    drawText(g_fontDisplay, "A RESISTÊNCIA — PREPARAR MESA", 23, C_TEXT, 54, 28);
    drawText(g_fontBodyBold, currentClockHHMM(), 19, C_TEXT2, W - 54, 28, 2);

    // Barra de 3 abas com L / R + Botão Verde (+) INICIAR PARTIDA (Foto5)
    drawShoulderIcon(68, 92, "L", C_TEXT2);
    std::string tabs[3] = {
        "1. MODO & PAPÉIS",
        "2. JOGADORES (" + std::to_string(n) + "/10)",
        "3. SALA & CONFIG"
    };
    for (int i = 0; i < 3; i++) {
        int tw = 248, tx = 104 + i * (tw + 14), ty = 69;
        bool active = g_setupTab == i;
        roundedRect(tx, ty, tw, 46, 10, active ? hex(0x2E2614) : C_TAB, active ? C_FOCUS : C_BORDER, active ? 3 : 2);
        if (active) drawTacticalCorners(tx - 4, ty - 4, tw + 8, 54, 12, C_FOCUS, 2);
        drawText(g_fontDisplay, tabs[i], 18, active ? C_FOCUS : C_TEXT2, tx + tw / 2, ty + 24, 1);
        addHit(tx, ty, tw, 46, HIT_SETUP_TAB, i);
    }
    drawShoulderIcon(898, 92, "R", C_TEXT2);

    int startX = 992, startY = 69;
    roundedRect(startX, startY, 236, 46, 10, hex(0x15803D), C_GREEN, 3);
    drawText(g_fontDisplay, "(+) INICIAR PARTIDA", 18, C_TEXT, startX + 118, startY + 24, 1);
    addHit(startX, startY, 236, 46, HIT_SETUP_START, 0);

    if (g_setupTab == 0) {
        // LAYOUT EM 2 COLUNAS FIEL À FOTO5!
        bool complete = g_setupMode == game::Mode::Complete;
        std::string mStr = std::to_string(row.missions[0]) + " – " + std::to_string(row.missions[1]) + " – "
            + std::to_string(row.missions[2]) + " – " + std::to_string(row.missions[3]) + " – " + std::to_string(row.missions[4]);

        // --- COLUNA ESQUERDA (x = 54..686) ---
        int lx = 54, lw = 632;
        roundedRect(lx + 166, 144, 300, 32, 8, C_HEADER, C_BORDER, 2);
        drawText(g_fontDisplay, "NÚMERO DE JOGADORES", 18, C_TEXT, lx + lw / 2, 160, 1);

        // 6 Botões Quadrados Gigantes: 5, 6, 7, 8, 9, 10
        int qGap = 14, qw = (lw - 5 * qGap) / 6, qh = 84, qy = 192;
        bool row0Focus = (g_setupFocus == 0);
        for (int k = 0; k < 6; k++) {
            int val = 5 + k;
            int qx = lx + k * (qw + qGap);
            bool sel = (n == val);
            if (sel && row0Focus) focusGlow(qx, qy, qw, qh, 12, C_FOCUS, t);
            roundedRect(qx, qy, qw, qh, 12, sel ? hex(0x362C14) : C_CARD,
                        sel ? C_FOCUS : (row0Focus ? C_CMD : C_BORDER), sel ? 3 : 2);
            drawMetalRivets(qx, qy, qw, qh);
            drawText(g_fontDisplay, std::to_string(val), 40, sel ? C_FOCUS : C_TEXT, qx + qw / 2, qy + qh / 2, 1);
            if (sel) {
                roundedRect(qx - 46, qy + qh + 8, qw + 92, 24, 8, C_FOCUS, C_FOCUS, 0);
                drawText(g_fontBodyBold, std::to_string(val) + " JOGADORES SELECIONADOS", 12, C_DARK, qx + qw / 2, qy + qh + 20, 1);
            }
        }
        addHit(lx, qy, lw, qh, HIT_SETUP_ITEM, 0);

        // Box de resumo automático (Azuis x Vermelhos + Missões)
        int sumY = 316;
        roundedRect(lx, sumY, lw, 86, 12, hex(0x161E2A, 242), C_BORDER, 2);
        drawSprite("resistance_shield", lx + 36, sumY + 14, 28);
        drawText(g_fontDisplay, std::to_string(row.resistance) + " AZUIS (RESISTÊNCIA)", 20, C_CMD, lx + 72, sumY + 29);
        drawText(g_fontDisplay, "×", 20, C_MUTED, lx + 324, sumY + 29, 1);
        drawSprite("spy_mask", lx + 344, sumY + 14, 28);
        drawText(g_fontDisplay, std::to_string(row.spies) + " VERMELHOS (ESPIÕES)", 20, hex(0xFCA5A5), lx + 380, sumY + 29);
        std::string mInfo = "Missões: " + mStr + (n >= 7 ? "   •   (M4 exige 2 sabotagens)" : "");
        drawText(g_fontBodyBold, mInfo, 17, C_FOCUS, lx + lw / 2, sumY + 62, 1);

        // Seletor de MODO DE JOGO: 2 Cards Grandes lado a lado (Clássico vs Completo)
        roundedRect(lx + 196, 424, 240, 32, 8, C_HEADER, C_BORDER, 2);
        drawText(g_fontDisplay, "MODO DE JOGO", 18, C_TEXT, lx + lw / 2, 440, 1);
        bool row1Focus = (g_setupFocus == 1);
        int mw = (lw - 20) / 2, mh = 152, my = 472;
        for (int m = 0; m < 2; m++) {
            int mx = lx + m * (mw + 20);
            bool sel = (m == 0) ? !complete : complete;
            if (sel && row1Focus) focusGlow(mx, my, mw, mh, 14, C_FOCUS, t);
            roundedRect(mx, my, mw, mh, 14, sel ? hex(0x2E2614) : C_CARD,
                        sel ? C_FOCUS : (row1Focus ? C_CMD : C_BORDER), sel ? 3 : 2);
            drawMetalRivets(mx, my, mw, mh);
            drawText(g_fontDisplay, m == 0 ? "MODO CLÁSSICO" : "MODO COMPLETO", 24, sel ? C_FOCUS : C_TEXT, mx + mw / 2, my + 44, 1);
            if (m == 1) drawText(g_fontBodyBold, "(Papéis Especiais)", 16, C_FOCUS, mx + mw / 2, my + 72, 1);
            drawWrapped(g_fontBody, m == 0 ? "Apenas Agentes e Espiões simples. Ideal para iniciantes."
                                           : "Comandante, Assassino e papéis táticos com Tiro Final.",
                        16, C_TEXT2, mx + mw / 2, m == 0 ? my + 84 : my + 102, mw - 36, 22, 1);
        }
        addHit(lx, my, lw, mh, HIT_SETUP_ITEM, 1);

        // --- COLUNA DIREITA (x = 716..1228): PAPÉIS ESPECIAIS + SWITCHES ---
        int rx = 716, rw = 512, ryTop = 144, rhPanel = 480;
        roundedRect(rx, ryTop, rw, rhPanel, 14, hex(0x161E2A, 242), C_BORDER, 2);
        drawText(g_fontDisplay, "PAPÉIS ESPECIAIS (MODO COMPLETO)", 20, C_TEXT, rx + rw / 2, ryTop + 28, 1);
        setColor(C_LINE);
        SDL_Rect sep{rx + 18, ryTop + 50, rw - 36, 2}; SDL_RenderFillRect(g_ren, &sep);

        struct PRow { const char* name; const char* sub; const char* spr; bool on; Color col; };
        PRow prows[4] = {
            {"GUARDA-COSTAS", "Vê o Comandante e o Falso Comandante.", "bodyguard_shield", g_setupOpts.bodyguard, hex(0x14B8A6)},
            {"FALSO COMANDANTE", "Confunde o Guarda-Costas como falso líder.", "false_commander", g_setupOpts.falseCommander, hex(0xA855F7)},
            {"ESPIÃO INFILTRADO", "Espião invisível para o Comandante.", "deep_cover", g_setupOpts.deepCover, hex(0xF97316)},
            {"ESPIÃO CEGO", "Não conhece os outros espiões.", "blind_spy", g_setupOpts.blindSpy, hex(0xEC4899)},
        };
        for (int i = 0; i < 4; i++) {
            int iy = ryTop + 66 + i * 100;
            bool f = (g_setupFocus == i + 2);
            if (f) focusGlow(rx + 16, iy, rw - 32, 86, 12, C_FOCUS, t);
            roundedRect(rx + 16, iy, rw - 32, 86, 12, f ? C_CARD_FOCUS : C_CARD,
                        f ? C_FOCUS : (!complete ? C_LINE : C_BORDER), f ? 3 : 2);
            drawSprite(prows[i].spr, rx + 26, iy + 13, 60);
            drawText(g_fontDisplay, prows[i].name, 20, !complete ? C_MUTED : (f ? C_FOCUS : C_TEXT), rx + 96, iy + 28);
            drawWrapped(g_fontBody, prows[i].sub, 14, !complete ? hex(0x526072) : C_TEXT2, rx + 96, iy + 54, 240, 18);
            drawSwitchToggle(rx + rw - 160, iy + 26, prows[i].on, !complete);
            addHit(rx + 16, iy, rw - 32, 86, HIT_SETUP_ITEM, i + 2);
        }
        drawFooter({{"L/R", "Trocar Aba"}, {"A", "Selecionar / Alternar"}, {"B", "Voltar"}, {"+", "Iniciar Jogo"}}, 3, t);
    } else if (g_setupTab == 1) {
        int bx = 54, by = 132, bw = 1172;
        drawText(g_fontBodyBold, "ELENCO DA MESA (" + std::to_string(n) +
                 "/10)  •  (A) Na Mesa  •  (Y) Renomear  •  (-) Cor/Foto  •  (X) Bot CPU", 17, C_FOCUS, bx, by + 8);
        int cols = 3, gapX = 16, gapY = 12;
        int cw = (bw - gapX * (cols - 1)) / cols, ch = 72;
        int seatOf[18]; int seatIdx = 0;
        for (int i = 0; i < 18; i++) seatOf[i] = g_sel[i] ? (++seatIdx) : 0;
        for (int i = 0; i < 18; i++) {
            int col = i % cols, r = i / cols;
            int px = bx + col * (cw + gapX), py = by + 32 + r * (ch + gapY);
            bool on = g_sel[i], f = g_setupFocus == i;
            if (f) focusGlow(px, py, cw, ch, 11, C_FOCUS, t);
            Color pCol = C_AVATAR[g_customColor[i] % 10];
            roundedRect(px, py, cw, ch, 11, f ? C_CARD_FOCUS : (on ? hex(0x182534) : hex(0x12161E)),
                        f ? C_FOCUS : (on ? pCol : C_LINE), f ? 3 : (on ? 2 : 1));
            drawSpriteRect("portrait_" + std::to_string(g_customAvatar[i] % 10), px + 8, py + 6, 54, 60);
            std::string nm = playerDisplayName(i);
            drawText(g_fontDisplay, nm, 23, on ? C_TEXT : C_MUTED, px + 74, py + 26);
            std::string sub = on ? ("#" + std::to_string(seatOf[i]) + "  •  " + std::string(kColorNames[g_customColor[i] % 10])) : "FORA DA MESA";
            drawText(g_fontBodyBold, sub, 14, on ? pCol : hex(0x526072), px + 74, py + 52);
            if (on) {
                int botX = px + cw - 94, botY = py + 20;
                roundedRect(botX, botY, 84, 32, 7, g_botFlag[i] ? hex(0x312E81) : hex(0x064E3B),
                            g_botFlag[i] ? hex(0x818CF8) : C_GREEN, 2);
                drawText(g_fontBodyBold, g_botFlag[i] ? "[CPU]" : "HUMANO", 13, C_TEXT, botX + 42, botY + 17, 1);
            }
            addHit(px, py, cw, ch, HIT_SETUP_ITEM, i);
        }
        drawFooter({{"A", "Na Mesa"}, {"Y", "Renomear"}, {"-", "Cor/Foto"}, {"X", "Bot"}, {"+", "Iniciar"}}, 4, t);
    } else {
        int bx = 54, by = 138, bw = 1172;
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
             "Sala de Guerra (AAA) com fundos táticos reais, ou OLED Clássico, Ano Novo e Natal."},
            {"VOLUME DO SOM / MODO MEDIADOR", std::string(kVolumeLabels[g_volumeLevel]) + "  •  " + (g_mediatorMode ? "Guia ON" : "Guia OFF"),
             "Aperte (A) muda volume (Silenciar/Normal/Alto). Aperte (X) alterna o Guia de Ação no topo."},
            {"VIBRAÇÃO (1 AZUL / 2 ESP. / 3 ESPIÃO)", g_rumble ? "LIGADA" : "DESLIGADA",
             "1 pulso curto = Resistência  •  2 pulsos = Especial Azul  •  3 pulsos fortes = ESPIÃO!"},
            {"TESTE DE CONTROLES & VIBRAÇÃO", "ABRIR TESTE AO VIVO (" + std::to_string(g_vib.connectedCount()) + "/8)",
             "Abre o mapa ao vivo dos 8 controles ou aperte (X) aqui para sentir os 3 sinais de vibração."},
        };
        for (int i = 0; i < 7; i++) {
            int ry = by + i * 72, rh = 64;
            bool f = g_setupFocus == i;
            if (f) focusGlow(bx, ry, bw, rh, 11, C_FOCUS, t);
            roundedRect(bx, ry, bw, rh, 11, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_BORDER, f ? 3 : 2);
            drawText(g_fontDisplay, rows[i].label, 19, f ? C_FOCUS : C_TEXT, bx + 20, ry + 22);
            drawText(g_fontBody, rows[i].sub, 15, C_TEXT2, bx + 20, ry + 46);
            int badgeW = 376;
            int px = bx + bw - badgeW - 16;
            roundedRect(px, ry + 14, badgeW, 36, 8, hex(0x0E2A44), C_CMD, 2);
            drawText(g_fontDisplay, rows[i].value, 15, C_TEXT, px + badgeW / 2, ry + 33, 1);
            addHit(bx, ry, bw, rh, HIT_SETUP_ITEM, i);
        }
        drawFooter({{"D-Pad", "Navegar"}, {"A", "Alternar"}, {"L/R", "Trocar Aba"}, {"+", "Iniciar Partida"}, {"B", "Voltar"}}, 3, t);
    }
}

// ---------- PARTIDA AAA: Cards Verticais Full-Card + Dog Tag (Fotos 2, 4, 7, 8) ----------
static void drawPlayerGrid(int focus, const std::vector<int>& marked, Color /*markColor*/,
                           const std::vector<int>& dimmed, int topY = 174, double t = 0.0,
                           int voteGridMode = 0, int activeSeat = -1, bool sniperMode = false) {
    static double convokeLift[10] = {};
    int n = int(g_game.players.size());

    // Modo Tiro Final (sniperMode): cards VERTICAIS em largura total (5=5x1, 6=6x1, 7-8=4x2, 9-10=5x2)
    if (sniperMode) {
        int cols = (n == 5) ? 5 : (n == 6 ? 6 : (n <= 8 ? 4 : 5));
        int rows = (n <= 6) ? 1 : 2;
        int gapX = 16, gapY = 14;
        int w = (n == 5) ? 224 : (n == 6 ? 184 : (n <= 8 ? 284 : 224));
        int h = (rows == 1) ? 400 : 196;
        int topCount = (rows == 1) ? n : ((n + 1) / 2);
        int botCount = n - topCount;

        for (int i = 0; i < n; i++) {
            int r = (i < topCount) ? 0 : 1;
            int col = (r == 0) ? i : (i - topCount);
            int rowCount = (r == 0) ? topCount : botCount;
            int rowW = rowCount * w + (rowCount - 1) * gapX;
            int startX = (W - rowW) / 2;
            auto& p = g_game.players[i];
            bool isDim = std::find(dimmed.begin(), dimmed.end(), i) != dimmed.end();
            bool f = (focus == i);
            double liftTarget = f ? -6.0 : 0.0;
            if (i < 10) convokeLift[i] += (liftTarget - convokeLift[i]) * 0.24;
            int x = startX + col * (w + gapX);
            int y = topY + r * (h + gapY) + (i < 10 ? int(convokeLift[i]) : 0);
            int cx = x + w / 2;
            Uint8 alpha = isDim ? 148 : (f ? 255 : 196);

            if (f) focusGlow(x, y, w, h, 14, hex(0xFFC2C8), t);
            else roundedRect(x + 2, y + 8, w, h, 14, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

            Color bd = f ? hex(0xFFC2C8) : C_BORDER;
            roundedRectGrad(x, y, w, h, 14, hex(0x1C2C46), hex(0x111D2F), bd, 2, alpha);

            int imgH = h - 62;
            drawSpriteRect(playerPortraitKey(p), x + 4, y + 4, w - 8, imgH);
            if (isDim) {
                setColor({8, 12, 19, 140});
                SDL_Rect ov{x + 4, y + 4, w - 8, imgH}; SDL_RenderFillRect(g_ren, &ov);
            }
            // Dog Tag P1..P10
            roundedRect(x + 10, y + 10, 38, 28, 8, {8, 13, 21, 224}, hex(0x5B718C), 1);
            drawText(g_fontUi800, "P" + std::to_string(i + 1), 14, C_TEXT, x + 29, y + 24, 1);

            if (isDim) {
                roundedRect(x + w - 92, y + 10, 82, 24, 7, C_SPY, C_SPY, 0);
                drawText(g_fontUi800, "ATIRADOR", 12, C_TEXT, x + w - 51, y + 22, 1);
            } else if (f) {
                roundedRect(x + w - 116, y + 10, 106, 24, 7, C_SPY, C_SPY, 0);
                drawText(g_fontUi800, "COMANDANTE?", 12, C_TEXT, x + w - 63, y + 22, 1);
                int crossSz = (h >= 300) ? 104 : 72;
                drawSpriteTinted("v16_crosshair", cx - crossSz / 2, y + 4 + (imgH - crossSz) / 2,
                                 crossSz, crossSz, hex(0xFFD7DB));
            }

            // Rodapé do card
            setColor({8, 12, 19, 242});
            SDL_Rect bot{x + 2, y + h - 58, w - 4, 56}; SDL_RenderFillRect(g_ren, &bot);
            int namePx = (w >= 220) ? 30 : 25;
            drawText(g_fontDisp800, p.name, namePx, isDim ? C_MUTED : C_TEXT, cx, y + h - 38, 1);
            drawText(g_fontUi800, isDim ? "FORA DA MIRA" : (f ? "ALVO MARCADO" : "SUSPEITO"),
                     13, f ? hex(0xFF9AA3) : C_MUTED, cx, y + h - 14, 1);
            addHit(x, y, w, h, HIT_GRID_CARD, i);
        }
        return;
    }

    // Cards HORIZONTAIS v1.6 em largura total (1184px): 5=3+2, 6=3+3, 7=4+3, 8=4+4, 9=5+4, 10=5+5
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = 16;
    int gapY = (voteGridMode == 1) ? 12 : 16;
    int w = (cols == 3) ? 384 : (cols == 4 ? 284 : 224);
    int h = (voteGridMode == 1) ? 164 : ((voteGridMode == 2) ? 208 : 228);
    int nextLeader = (n > 0) ? ((g_game.leaderIndex + 1) % n) : -1;

    for (int i = 0; i < n; i++) {
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int startX = (W - rowW) / 2;

        auto& p = g_game.players[i];
        bool isMarked = std::find(marked.begin(), marked.end(), i) != marked.end();
        bool isLeader = (i == g_game.leaderIndex);
        bool isNextLeader = (i == nextLeader && voteGridMode == 0);
        bool isTurn = (i == activeSeat);
        bool f = (focus == i) || isTurn;
        int curVote = (voteGridMode == 2) ? (g_game.voteBannerActive ? p.lastVote : g_game.votes[i]) : -1;

        double liftTarget = f ? -6.0 : 0.0;
        if (i < 10) convokeLift[i] += (liftTarget - convokeLift[i]) * 0.24;
        int x = startX + col * (w + gapX);
        int y = topY + r * (h + gapY) + (i < 10 ? int(convokeLift[i]) : 0);

        bool bright = f || isMarked || voteGridMode == 2;
        Uint8 alpha = bright ? 255 : 196;

        if (f) focusGlow(x, y, w, h, 14, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, w, h, 14, {0, 0, 0, 115}, {0, 0, 0, 0}, 0);

        Color bd = C_BORDER;
        Color bgTop = hex(0x1C2C46), bgBot = hex(0x111D2F);
        if (voteGridMode == 2 && curVote >= 0) {
            bd = (curVote == 1) ? C_GREEN : C_SPY;
            bgTop = (curVote == 1) ? hex(0x103322) : hex(0x3A1118);
            bgBot = (curVote == 1) ? hex(0x0B1E16) : hex(0x210B10);
        } else if (f) {
            bd = C_FOCUS;
        } else if (isMarked) {
            bd = C_RES;
        }
        roundedRectGrad(x, y, w, h, 14, bgTop, bgBot, bd, 2, alpha);

        // Faixa inferior do card: pílulas ovais R1..R5 (38px de altura)
        int histH = 38;
        int mainH = h - histH;
        // Foto preenchendo TODA a faixa esquerda do card (cover)
        int strip = (w < 240) ? 84 : (w < 300 ? 112 : (h < 180 ? 128 : 150));
        drawSpriteRect(playerPortraitKey(p), x + 2, y + 2, strip - 2, mainH - 2);
        if (!bright) {
            setColor({8, 12, 19, 60});
            SDL_Rect veil{x + 2, y + 2, strip - 2, mainH - 2}; SDL_RenderFillRect(g_ren, &veil);
        }

        // Dog Tag P1..P10 no canto superior esquerdo da foto
        roundedRect(x + 8, y + 8, 36, 26, 7, {8, 13, 21, 224}, isLeader ? C_AMBER : hex(0x5B718C), 1);
        drawText(g_fontUi800, "P" + std::to_string(i + 1), 13, isLeader ? hex(0xF5D488) : C_TEXT, x + 26, y + 21, 1);

        // Selo verde de espadas cruzadas (v16_swords) no canto inferior direito da foto quando convocado!
        if (isMarked) {
            int sSz = (strip >= 112) ? 38 : 30;
            int sx = x + strip - sSz - 6;
            int sy = y + mainH - sSz - 6;
            roundedRect(sx, sy, sSz, sSz, 10, hex(0x0E3D24, 240), C_GREEN, 2);
            drawSpriteTinted("v16_swords", sx + 6, sy + 6, sSz - 12, sSz - 12, hex(0xB9F4D2));
        }

        // Área direita: NOME GIGANTE em evidência + chips + status
        int ix = x + strip + 12;
        int iw = w - strip - 20;
        int namePx = (w >= 350) ? (h >= 210 ? 44 : 36) : (w >= 260 ? 34 : 28);
        Color nCol = C_TEXT; nCol.a = alpha;
        std::string nm = p.name;
        while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > iw) nm.pop_back();
        drawText(g_fontDisp800, nm, namePx, nCol, ix, y + 28, 0);

        // Chips (LÍDER, PRÓXIMO LÍDER, NA BATALHA)
        int chipY = y + (h >= 200 ? 60 : 50);
        if (isLeader && voteGridMode == 0) {
            roundedRect(ix, chipY, 84, 24, 7, C_AMBER, C_AMBER, 0);
            drawSpriteTinted("v16_crown", ix + 6, chipY + 4, 16, 16, hex(0x241A02));
            drawText(g_fontUi800, "LÍDER", 13, hex(0x241A02), ix + 26, chipY + 12, 0);
        } else if (isNextLeader) {
            int cw2 = std::min(iw, 126);
            roundedRect(ix, chipY, cw2, 24, 7, hex(0x16283E), hex(0x5B718C), 1);
            drawText(g_fontUi800, w >= 260 ? "PRÓX. LÍDER" : "PRÓXIMO", 12, C_TEXT2, ix + cw2 / 2, chipY + 12, 1);
        } else if (voteGridMode >= 1 && isMarked) {
            int cw2 = std::min(iw, 114);
            roundedRect(ix, chipY, cw2, 24, 7, hex(0x0E3D24), C_GREEN, 1);
            drawSpriteTinted("v16_swords", ix + 6, chipY + 4, 15, 15, hex(0xB9F4D2));
            drawText(g_fontUi800, "NA BATALHA", 11, hex(0xB9F4D2), ix + 24, chipY + 12, 0);
        }

        // Selo de status grande na parte inferior da coluna de info
        int stY = y + mainH - 38;
        int stH = 30;
        std::string stTxt = "DISPONÍVEL";
        const char* stIco = nullptr;
        Color stBg = hex(0x0D1522, 220), stBd = C_BORDER, stCol = C_MUTED;
        if (voteGridMode == 2 && curVote >= 0) {
            bool app = (curVote == 1);
            stTxt = app ? "APROVOU" : "REJEITOU";
            stIco = app ? "v16_check" : "v16_x";
            stBg = app ? hex(0x0E3D24) : hex(0x4A121B);
            stBd = app ? C_GREEN : C_SPY;
            stCol = app ? hex(0x7DE8AE) : hex(0xFF9AA3);
        } else if (voteGridMode == 1 && isTurn) {
            stTxt = "SUA VEZ";
            stIco = "v16_pass";
            stBg = hex(0x3B2B08); stBd = C_AMBER; stCol = hex(0xF5D488);
        } else if (voteGridMode == 1 && g_game.votes[i] >= 0) {
            // Voto secreto: mostra SOMENTE "VOTOU" (nunca revela a escolha!)
            stTxt = "VOTOU";
            stIco = "v16_lock";
            stBg = hex(0x0E3054); stBd = C_RES; stCol = C_CMD;
        } else if (voteGridMode == 1) {
            stTxt = "AGUARDANDO";
        } else if (isMarked) {
            stTxt = "NA BATALHA";
            stIco = "v16_swords";
            stBg = hex(0x0E3D24); stBd = C_GREEN; stCol = hex(0x7DE8AE);
        }
        roundedRect(ix, stY, iw, stH, 8, stBg, stBd, 1);
        int stFont = (w < 240) ? 12 : 14;
        if (stIco && iw >= 110) {
            int tw = textWidth(g_fontUi800, stTxt, stFont);
            int tot = 16 + 5 + tw;
            int tx = ix + (iw - tot) / 2;
            drawSpriteTinted(stIco, tx, stY + (stH - 16) / 2, 16, 16, stCol);
            drawText(g_fontUi800, stTxt, stFont, stCol, tx + 21, stY + stH / 2 + 1, 0);
        } else {
            drawText(g_fontUi800, stTxt, stFont, stCol, ix + iw / 2, stY + stH / 2 + 1, 1);
        }

        // Faixa inferior do card: 5 pílulas ovais R1..R5 (54x27 / 46x25 / 38x24)
        setColor({8, 12, 19, 235});
        SDL_Rect hBar{x + 2, y + mainH, w - 4, histH - 2}; SDL_RenderFillRect(g_ren, &hBar);
        setColor(C_BORDER);
        SDL_Rect hLine{x + 2, y + mainH, w - 4, 1}; SDL_RenderFillRect(g_ren, &hLine);
        int pillW = (w >= 350) ? 54 : (w >= 260 ? 46 : 38);
        int pillH = (w >= 350) ? 26 : (w >= 260 ? 24 : 22);
        int pGap = (w - 16 - 5 * pillW) / 4;
        if (pGap < 4) pGap = 4;
        int pTot = 5 * pillW + 4 * pGap;
        int pStart = x + (w - pTot) / 2;
        for (int m = 0; m < 5; m++) {
            const auto& mr = g_game.missionResults[m];
            int pst = 0;
            if (mr.completed) {
                bool inM = std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
                if (inM) pst = (mr.outcome == game::Faction::Resistance) ? 1 : 2;
            } else if (m == g_game.missionIndex) {
                pst = isMarked ? 3 : 4;
            }
            drawRoundPillV16(pStart + m * (pillW + pGap), y + mainH + (histH - pillH) / 2, pillW, pillH, m + 1, pst, true);
        }
        addHit(x, y, w, h, HIT_GRID_CARD, i);
    }
}

static void drawCurtain(const std::string& who, const std::string& /*hint*/, double holdProgress = -1.0) {
    // Cortina v1.6 centrada em linguagem simples ("É A SUA VEZ" + nome gigante UMA vez só)
    int cx = W / 2, cw = 680, ch = 468, x = cx - cw / 2, y = 148;
    roundedRect(x + 4, y + 10, cw, ch, 20, {0, 0, 0, 145}, {0, 0, 0, 0}, 0);
    roundedRectGrad(x, y, cw, ch, 20, hex(0x1C2C46), hex(0x111D2F), C_FOCUS, 2);
    drawTacticalCorners(x - 8, y - 8, cw + 16, ch + 16, 20, C_FOCUS, 3);

    // Retrato do jogador se encontrado
    int seatIdx = -1;
    for (int i = 0; i < int(g_game.players.size()); i++) {
        if (g_game.players[i].name == who) { seatIdx = i; break; }
    }
    if (seatIdx >= 0) {
        drawSpriteRect(playerPortraitKey(g_game.players[seatIdx]), cx - 72, y + 26, 144, 174);
        roundedRect(cx - 72, y + 170, 38, 26, 7, {8, 13, 21, 230}, C_AMBER, 1);
        drawText(g_fontUi800, "P" + std::to_string(seatIdx + 1), 13, hex(0xF5D488), cx - 53, y + 183, 1);
    } else {
        drawSpriteTinted("v16_eye_off", cx - 54, y + 48, 108, 108, C_ACCENT);
    }

    drawText(g_fontUi800, "É A SUA VEZ · SEU PERSONAGEM É", 15, C_TEXT2, cx, y + 224, 1);
    drawText(g_fontDisp800, who, 58, C_TEXT, cx, y + 276, 1);

    if (holdProgress >= 0.0) {
        drawHoldRing(cx - 150, y + 368, 36, holdProgress, C_FOCUS);
        drawText(g_fontUi800, "SEGURE (A) PARA VER SEU PAPEL", 18, C_TEXT, cx - 92, y + 356, 0);
        drawText(g_fontUi600, "Solte para esconder de novo", 15, C_TEXT2, cx - 92, y + 382, 0);
    } else {
        drawText(g_fontUi700, "Todos os outros desviem o olhar da TV", 18, C_TEXT2, cx, y + 368, 1);
    }
}

static std::string listNamesFull(const std::vector<int>& ids) {
    if (ids.empty()) return "Ninguém";
    std::string out;
    for (size_t i = 0; i < ids.size(); i++) {
        int id = ids[i];
        std::string nm = (id >= 0 && id < int(g_game.players.size())) ? g_game.players[id].name : "?";
        if (i > 0) out += (i + 1 == ids.size()) ? " e " : ", ";
        out += nm;
    }
    return out;
}

static void drawHistoryOverlay() {
    // Dossiê da partida v1.6: carta grande deslizando da direita (SEM abreviações!)
    setColor({4, 7, 11, 185});
    SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);

    int dw = 890, dx = W - dw, dy = 0, dh = H;
    roundedRect(dx, dy, dw, dh, 0, hex(0x0D1522, 250), C_BORDER, 0);
    setColor(C_ACCENT);
    SDL_Rect leftEdge{dx, 0, 2, H}; SDL_RenderFillRect(g_ren, &leftEdge);

    // Cabeçalho do Dossiê
    drawSpriteTinted("v16_dossier", dx + 32, 24, 30, 30, C_ACCENT);
    drawText(g_fontDisp800, "DOSSIÊ DA PARTIDA", 34, C_TEXT, dx + 74, 39);
    drawGlyph(W - 148, 39, "X");
    drawText(g_fontUi700, "Fechar", 16, C_TEXT2, W - 106, 40);

    // 4 Chips de resumo por extenso
    int nPlayers = std::max(5, int(g_game.players.size()));
    std::string ldrName = (g_game.leaderIndex >= 0 && g_game.leaderIndex < int(g_game.players.size()))
        ? g_game.players[g_game.leaderIndex].name : "-";
    std::string nxtName = (g_game.leaderIndex >= 0 && g_game.leaderIndex < int(g_game.players.size()))
        ? g_game.players[(g_game.leaderIndex + 1) % nPlayers].name : "-";

    roundedRect(dx + 32, 76, 404, 36, 10, hex(0x131F31), C_BORDER, 1);
    drawText(g_fontUi700, "Placar: Resistência " + std::to_string(g_game.resistanceScore) +
             " × " + std::to_string(g_game.spyScore) + " Espiões", 15, C_TEXT, dx + 46, 94);
    roundedRect(dx + 448, 76, 410, 36, 10, hex(0x131F31), C_BORDER, 1);
    drawText(g_fontUi700, "Rodada " + std::to_string(std::min(5, g_game.missionIndex + 1)) +
             " de 5  ·  Rejeições seguidas: " + std::to_string(g_game.consecutiveRejections) + " de 5", 15, C_TEXT, dx + 462, 94);

    roundedRect(dx + 32, 120, 826, 34, 10, hex(0x131F31), C_BORDER, 1);
    drawText(g_fontUi700, "Líder desta rodada: " + ldrName + "  ·  Próximo líder: " + nxtName +
             "  ·  Placar da família: Azul " + std::to_string(g_statsResWins) + " × " + std::to_string(g_statsSpyWins) + " Espiões",
             14, C_TEXT2, dx + 46, 137);

    // Rodadas 1..5 por extenso (sem siglas nem iniciais!)
    for (int r = 0; r < 5; r++) {
        int ry = 170 + r * 102;
        int rh = 92;
        const auto& mr = g_game.missionResults[r];
        game::MissionConfig mc; game::missionConfig(nPlayers, r, mc);

        // Procurar último registro aprovado/mais recente desta rodada no histórico
        const game::HistoryEntry* lastH = nullptr;
        for (const auto& he : g_game.history) {
            if (he.missionNumber == r + 1) lastH = &he;
        }

        bool isCur = (r == g_game.missionIndex && !mr.completed);
        Color rBd = mr.completed ? (mr.outcome == game::Faction::Resistance ? C_RES : C_SPY)
                                 : (isCur ? C_ACCENT : C_BORDER);
        Color rBg = mr.completed ? (mr.outcome == game::Faction::Resistance ? hex(0x0D243C) : hex(0x321017))
                                 : (isCur ? hex(0x152336) : hex(0x101826));
        roundedRect(dx + 32, ry, 826, rh, 12, rBg, rBd, isCur ? 2 : 1);

        // Badge "Rodada N"
        roundedRect(dx + 44, ry + 12, 94, 28, 8, hex(0x0A111C), rBd, 1);
        drawText(g_fontUi800, "Rodada " + std::to_string(r + 1), 14, C_TEXT, dx + 91, ry + 26, 1);

        if (!mr.completed && !lastH) {
            std::string fut = "Equipe de " + std::to_string(mc.teamSize) + " agentes  ·  " +
                              (isCur ? "Rodada em andamento" : "Ainda não aconteceu");
            if (mc.failsRequired > 1) fut += "  ·  Precisa de 2 sabotagens para a missão falhar";
            drawText(g_fontUi600, fut, 15, isCur ? C_TEXT : C_MUTED, dx + 152, ry + 46);
        } else {
            std::string ldr = (lastH && lastH->leaderId >= 0 && lastH->leaderId < int(g_game.players.size()))
                ? g_game.players[lastH->leaderId].name : "-";
            std::string teamStr = listNamesFull(lastH ? lastH->teamIds : mr.teamIds);
            drawText(g_fontUi700, "Líder: " + ldr + "  ·  Equipe: " + teamStr, 15, C_TEXT, dx + 152, ry + 24);

            std::string resStr = "Aguardando a missão";
            Color resCol = C_ACCENT;
            if (mr.completed) {
                if (mr.outcome == game::Faction::Resistance) { resStr = "Missão cumprida"; resCol = hex(0x7DE8AE); }
                else { resStr = "Missão sabotada"; resCol = hex(0xFF9AA3); }
            } else if (lastH && !lastH->approved) {
                resStr = "Equipe rejeitada"; resCol = hex(0xFF9AA3);
            }
            drawText(g_fontUi800, resStr, 14, resCol, W - 46, ry + 24, 2);

            if (lastH) {
                std::string appLine = (lastH->approverIds.size() == 1 ? "Aprovou a equipe (1): "
                    : "Aprovaram a equipe (" + std::to_string(lastH->approverIds.size()) + "): ") + listNamesFull(lastH->approverIds);
                std::string rejLine = (lastH->rejecterIds.size() == 1 ? "Rejeitou a equipe (1): "
                    : "Rejeitaram a equipe (" + std::to_string(lastH->rejecterIds.size()) + "): ") + listNamesFull(lastH->rejecterIds);
                if (mr.completed) {
                    rejLine += (lastH->sabotageCount == 0) ? "  ·  Nenhuma carta de sabotagem"
                        : ("  ·  " + std::to_string(lastH->sabotageCount) + " carta(s) de sabotagem");
                }
                drawText(g_fontUi600, appLine, 14, hex(0x86EFAC), dx + 152, ry + 50);
                drawText(g_fontUi600, rejLine, 14, hex(0xFCA5A5), dx + 152, ry + 73);
            }
        }
    }
}
static void drawRoleCardSecret(const game::Player& p, double shownAge, bool isPeek, double t) {
    using namespace game;
    auto meta = roleMeta(p.role);
    Color c = roleColor(p.role);
    bool isSpy = p.faction == Faction::Spy;
    Color bg = isSpy ? C_SPY_DEEP : C_RES_DEEP;
    Color teamCol = isSpy ? C_SPY : C_RES;
    auto know = knowledgeFor(p, g_game.players);
    bool hasAllies = !know.known.empty();

    // Banner de impacto superior estilo Foto6
    drawImpactBanner(W / 2, 120, 1024, 64, bg, teamCol,
                     isSpy ? "TIME VERMELHO — ESPIÃO" : "TIME AZUL — A RESISTÊNCIA",
                     "DOSSIÊ CONFIDENCIAL  •  APENAS PARA SEUS OLHOS");

    // Virada de carta em 3D simulado (scaleX flip em 0.36s) com clarão metálico no meio
    double flipP = std::min(1.0, std::max(0.0, shownAge / 0.36));
    double scaleX = fabs(cos((1.0 - flipP) * 3.14159265 * 0.5));
    if (scaleX < 0.08) scaleX = 0.08;

    int fullW = hasAllies ? 592 : 820;
    int targetCx = hasAllies ? 424 : (W / 2);
    int curW = int(fullW * scaleX);
    int x = targetCx - curW / 2;
    int y = 198, h = 404;

    roundedRect(x + 6, y + 8, curW, h, 18, {0, 0, 0, 150}, {0, 0, 0, 0}, 0);
    roundedRect(x, y, curW, h, 18, bg, teamCol, 4);
    if (flipP < 0.55) {
        Color gl = C_FOCUS; gl.a = Uint8((1.0 - flipP / 0.55) * 170);
        roundedRect(x + 8, y + 8, std::max(4, curW - 16), h - 16, 14, gl, gl, 0);
        return;
    }

    drawTacticalCorners(x + 10, y + 10, curW - 20, h - 20, 18, teamCol, 2);
    drawMetalRivets(x, y, curW, h);

    // Cabeçalho interno com retrato do jogador + emblema do papel
    int px = x + 36, py = y + 32;
    roundedRect(px - 3, py - 3, 146, 156, 12, C_DARK, playerAccentColor(p), 2);
    drawSpriteRect(playerPortraitKey(p), px, py, 140, 150);
    drawSprite(meta.spriteKey, x + curW - 156, y + 34, 120);

    int infoCx = x + curW / 2;
    drawText(g_fontBodyBold, p.name + ", SEU PAPEL:", 17, C_TEXT2, infoCx, y + 210, 1);
    drawText(g_fontDisplay, meta.name, 40, c, infoCx, y + 252, 1);
    drawWrapped(g_fontBody, meta.summary, 18, C_TEXT, infoCx, y + 296, curW - 72, 24, 1);

    if (!hasAllies) {
        roundedRect(x + 36, y + h - 54, curW - 72, 36, 10, C_HEADER, C_BORDER, 1);
        drawText(g_fontBodyBold, "Nenhum outro jogador revelado para o seu papel.", 16, C_TEXT2, infoCx, y + h - 36, 1);
    } else {
        // Painel lateral direito estilo Foto6 ("ESPIÕES CONHECIDOS" / "ALIADOS")
        int rx = 744, ry = 198, rw = 408, rh = 404;
        roundedRect(rx + 4, ry + 6, rw, rh, 16, {0, 0, 0, 140}, {0, 0, 0, 0}, 0);
        roundedRect(rx, ry, rw, rh, 16, hex(0x131924, 246), teamCol, 3);
        drawMetalRivets(rx, ry, rw, rh);
        roundedRect(rx + 14, ry + 14, rw - 28, 42, 10, isSpy ? C_SPY_DEEP : C_RES_DEEP, teamCol, 2);
        drawText(g_fontDisplay, know.headline, 18, C_FOCUS, rx + rw / 2, ry + 36, 1);

        int kn = int(know.known.size());
        int cardH = std::min(78, (rh - 78 - std::max(0, kn - 1) * 10) / std::max(1, kn));
        for (int i = 0; i < kn; i++) {
            int kid = know.known[i].id;
            const auto& kp = g_game.players[kid];
            int cy = ry + 68 + i * (cardH + 10);
            Color ac = isSpy ? C_SPY : playerAccentColor(kp);
            roundedRect(rx + 16, cy, rw - 32, cardH, 10, C_CARD, ac, 2);
            int pSz = std::max(44, cardH - 12);
            drawSpriteRect(playerPortraitKey(kp), rx + 24, cy + (cardH - pSz) / 2, pSz, pSz);
            std::string knm = kp.name.size() > 14 ? kp.name.substr(0, 13) : kp.name;
            drawText(g_fontDisplay, knm, 22, C_TEXT, rx + 34 + pSz, cy + cardH / 2 - 10);
            drawText(g_fontBodyBold, know.known[i].label, 14, ac, rx + 34 + pSz, cy + cardH / 2 + 14);
            // Ícone de alerta "!" à direita
            fillCircle(rx + rw - 42, cy + cardH / 2, 14, isSpy ? C_SPY : C_FOCUS);
            drawText(g_fontDisplay, "!", 18, C_DARK, rx + rw - 42, cy + cardH / 2 + 1, 1);
        }
    }

    // Faixa inferior de alerta âmbar estilo Foto6
    roundedRect(128, 614, 1024, 36, 10, hex(0x451A03, 235), C_AMBER, 2);
    drawText(g_fontBodyBold, "ATENÇÃO: Todos os outros jogadores desviem o olhar da TV!", 17, hex(0xFEF08A), W / 2, 633, 1);

    drawFooter({{"A", isPeek ? "Esconder e voltar à partida" : "Memorizei, esconder"}, {"-", "Pausar"}}, 0, t);
}

static void drawGame(double t) {
    using namespace game;
    drawScoreBar(t);

    // Tela "Resumo da Sala" antes da 1ª carta (Item #40)
    if (g_preMatchSummary) {
        int n = int(g_game.players.size());
        MissionTableRow row; missionTable(n, row);
        drawImpactBanner(W / 2, 122, 920, 56, hex(0x161E2B, 245), C_FOCUS,
                         "RESUMO DA OPERAÇÃO — CONFIRA A MESA");

        roundedRect(96, 194, 336, 52, 12, C_RES_DEEP, C_RES, 2);
        drawText(g_fontDisplay, std::to_string(row.resistance) + " AGENTES DA RESISTÊNCIA", 20, C_CMD, 264, 221, 1);
        roundedRect(452, 194, 336, 52, 12, C_SPY_DEEP, C_SPY, 2);
        drawText(g_fontDisplay, std::to_string(row.spies) + " ESPIÕES INFILTRADOS", 20, hex(0xFCA5A5), 620, 221, 1);
        roundedRect(808, 194, 376, 52, 12, C_HEADER, C_FOCUS, 2);
        drawText(g_fontDisplay, g_game.mode == Mode::Complete ? "MODO COMPLETO (ESPECIAIS)" : "MODO CLÁSSICO (BLEFE PURO)",
                 19, C_FOCUS, 996, 221, 1);

        int cols = std::min(5, n);
        int gapX = 16, gapY = 16;
        int cw = (1088 - (cols - 1) * gapX) / cols, ch = 172;
        for (int i = 0; i < n; i++) {
            int col = i % cols, r = i / cols;
            int px = 96 + col * (cw + gapX), py = 266 + r * (ch + gapY);
            const auto& p = g_game.players[i];
            Color ac = playerAccentColor(p);
            roundedRect(px + 3, py + 5, cw, ch, 12, {0, 0, 0, 140}, {0, 0, 0, 0}, 0);
            roundedRect(px, py, cw, ch, 12, C_CARD, ac, 2);
            drawSpriteRect(playerPortraitKey(p), px + 6, py + 6, cw - 12, ch - 52);
            setColor({10, 14, 20, 220});
            SDL_Rect strip{px + 2, py + ch - 48, cw - 4, 46}; SDL_RenderFillRect(g_ren, &strip);
            std::string nm = p.name.size() > 11 ? p.name.substr(0, 10) : p.name;
            drawText(g_fontDisplay, nm, 22, C_TEXT, px + cw / 2, py + ch - 30, 1);
            drawText(g_fontBodyBold, p.isBot ? "[BOT CPU]" : ("ASSENTO #" + std::to_string(i + 1)), 12, ac, px + cw / 2, py + ch - 11, 1);
        }
        drawFooter({{"A", "Começar distribuição de papéis"}, {"B", "Voltar ao Setup"}}, 0, t);
        return;
    }

    Phase ph = g_game.phase;
    if (g_nightActive) {
        auto& st = g_nightSteps[g_nightStep];
        unsigned v = 0; sscanf(st.accent.c_str() + 1, "%x", &v);
        roundedRect(160, 148, 960, 476, 20, hex(0x131924, 245), hex(v), 3);
        drawTacticalCorners(168, 156, 944, 460, 18, hex(v), 2);
        drawMetalRivets(160, 148, 960, 476);
        drawText(g_fontBodyBold, st.badge + "  •  PASSO " + std::to_string(g_nightStep + 1) +
                 " DE " + std::to_string(g_nightSteps.size()), 19, hex(v), W / 2, 188, 1);
        drawSprite(st.spriteKey, W / 2 - 74, 214, 148);
        drawWrapped(g_fontDisplay, st.title, 34, C_TEXT, W / 2, 398, 860, 42, 1);
        drawWrapped(g_fontBody, st.script, 22, C_TEXT2, W / 2, 490, 860, 30, 1);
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
        // Faixa v1.6: "Escolha N agentes para a batalha" + contador "X DE Y NA BATALHA"
        roundedRect(48, 120, 1184, 46, 12, hex(0x141F31, 240), C_BORDER, 1);
        std::string ribbon = leader.isBot
            ? (leader.name + " (CPU) está escolhendo a equipe...")
            : ("Escolha " + std::to_string(mc.teamSize) + " agentes para a batalha");
        drawText(g_fontDisp700, ribbon, 28, C_TEXT, 72, 144);

        bool teamFull = int(g_game.proposedTeam.size()) == mc.teamSize;
        std::string cntTxt = std::to_string(g_game.proposedTeam.size()) + " DE " + std::to_string(mc.teamSize) + " NA BATALHA";
        int cntW = 24 + textWidth(g_fontUi800, cntTxt, 15) + 28;
        roundedRect(1214 - cntW, 127, cntW, 32, 16, teamFull ? hex(0x0E3D24) : hex(0x0A1422), teamFull ? C_GREEN : C_ACCENT, 2);
        drawSpriteTinted("v16_swords", 1214 - cntW + 12, 134, 18, 18, teamFull ? hex(0x7DE8AE) : C_ACCENT);
        drawText(g_fontUi800, cntTxt, 15, teamFull ? hex(0x7DE8AE) : C_ACCENT, 1214 - cntW + 36, 144, 0);

        if (mc.failsRequired > 1) {
            drawText(g_fontUi800, "Rodada 4: exige 2 sabotagens", 14, C_AMBER, 1198 - cntW, 144, 2);
        }
        drawPlayerGrid(leader.isBot ? -1 : g_gridFocus, g_game.proposedTeam, C_RES, {}, 174, t, 0);
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Convocar / Remover"}, {"+", "Confirmar equipe"}, {"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
        return;
    }

    if (ph == Phase::TeamVote) {
        std::string teamNames = listNamesFull(g_game.proposedTeam);
        if (g_game.voteBannerActive) {
            auto& vr = g_game.lastVoteResult;
            Color barBg = vr.approved ? hex(0x0C3520, 245) : hex(0x3A0E15, 245);
            Color barCol = vr.approved ? C_GREEN : C_SPY;
            std::string sub = std::to_string(vr.approvals) + " APROVARAM × " + std::to_string(vr.rejections) +
                              " REJEITARAM · EQUIPE: " + listNamesFull(vr.teamIds);
            drawImpactBanner(W / 2, 118, 960, 62, barBg, barCol,
                             vr.approved ? "EQUIPE APROVADA!" : "EQUIPE REJEITADA!", sub);
            drawPlayerGrid(-1, vr.teamIds, C_RES, {}, 196, t, 2);
            drawFooter({{"A", vr.approved ? "Ir à missão" : "Próximo líder"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 0, t);
            return;
        }
        if (g_voteStyle == 0 && !(g_controlMode > 0 && g_vib.connectedCount() >= 2)) {
            double el = std::max(0.0, t - g_phaseStart);
            if (!g_roomVoteReady && el < 2.6) {
                int step = int(el / 0.65);
                if (step != g_roomVoteCountBeep) {
                    g_roomVoteCountBeep = step;
                    if (step < 3) { g_sfx.play(Sfx::Tick); g_vib.pulseAll(VibPattern::Short); }
                    else { g_sfx.play(Sfx::Convoke); g_vib.pulseAll(VibPattern::Double); }
                }
                roundedRectGrad(220, 154, 840, 446, 20, hex(0x1C2C46), hex(0x111D2F), step >= 3 ? C_GREEN : C_FOCUS, 2);
                drawText(g_fontUi800, "VOTAÇÃO AO VIVO NA SALA — PREPARE O JOINHA!", 20, C_TEXT2, W / 2, 212, 1);
                drawText(g_fontUi800, "Equipe: " + teamNames, 22, C_ACCENT, W / 2, 258, 1);
                const char* big = step == 0 ? "3" : (step == 1 ? "2" : (step == 2 ? "1" : "VOTEM AGORA!"));
                drawText(g_fontDisp800, big, step >= 3 ? 64 : 116, step >= 3 ? C_GREEN : C_FOCUS, W / 2, 390, 1);
                drawText(g_fontUi600, "Joinha pra cima = APROVA   ·   Joinha pra baixo = REJEITA", 19, C_TEXT2, W / 2, 524, 1);
                drawFooter({{"A", "Pular contagem"}, {"-", "Pausar"}}, 0, t);
                return;
            }
            g_roomVoteReady = true;
            drawImpactBanner(W / 2, 118, 960, 58, hex(0x141F31, 245), C_GREEN,
                             "VOTAÇÃO NA SALA", "Aperte (A) em quem REJEITOU (joinha pra baixo), depois (+)");
            drawPlayerGrid(g_gridFocus, g_game.proposedTeam, C_RES, {}, 196, t, 2);
            drawFooter({{"D-Pad", "Escolher"}, {"A", "Alternar voto"}, {"+", "Confirmar votos"}, {"X", "Dossiê"}}, -1, t);
            return;
        }
        bool liveMulti = (g_controlMode > 0 && g_vib.connectedCount() >= 2);
        int activeSeat = (!liveMulti && g_voteCursor < int(g_voteQueue.size())) ? g_voteQueue[g_voteCursor] : -1;
        int doneCnt = 0;
        for (int v : g_game.votes) if (v >= 0) doneCnt++;
        std::string sub = "EQUIPE: " + teamNames + " · " + std::to_string(doneCnt) + " DE " +
                          std::to_string(g_game.players.size()) + " JÁ VOTARAM";
        drawImpactBanner(W / 2, 118, 960, 58, hex(0x16233A, 245), C_BORDER, "VOTAÇÃO SECRETA", sub);

        // Grade horizontal compacta (h=164) no meio + 2 cartões grandes (Y) APROVAR / (A) REJEITAR embaixo!
        drawPlayerGrid(-1, g_game.proposedTeam, C_RES, {}, 192, t, 1, activeSeat);

        int optY = 552, optH = 96, optW = 460;
        int lx = W / 2 - optW - 18, rx = W / 2 + 18;
        // Esquerda: (Y) APROVAR (Verde)
        roundedRectGrad(lx, optY, optW, optH, 14, hex(0x103B24), hex(0x0A2416), C_GREEN, 2);
        drawGlyph(lx + 26, optY + optH / 2, "Y");
        drawText(g_fontDisp800, "APROVAR", 34, hex(0x7DE8AE), lx + 80, optY + 34);
        drawText(g_fontUi600, "Sem ninguém ver", 15, C_TEXT2, lx + 80, optY + 66);
        drawSpriteTinted("v16_check", lx + optW - 64, optY + 26, 44, 44, hex(0x7DE8AE));

        // Direita: (A) REJEITAR (Vermelho)
        roundedRectGrad(rx, optY, optW, optH, 14, hex(0x47121A), hex(0x2B0A10), C_SPY, 2);
        drawGlyph(rx + 26, optY + optH / 2, "A");
        drawText(g_fontDisp800, "REJEITAR", 34, hex(0xFF9AA3), rx + 80, optY + 34);
        drawText(g_fontUi600, "Sem ninguém ver", 15, C_TEXT2, rx + 80, optY + 66);
        drawSpriteTinted("v16_x", rx + optW - 64, optY + 26, 44, 44, hex(0xFF9AA3));

        // Rodapé limpo (não repete Y/A que já estão grandes na tela — CHECK-UP v1.5!)
        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
        return;
    }

    if (ph == Phase::MissionExecution) {
        // v1.6: (Y) SUCESSO à esquerda, (A) SABOTAR à direita — 100% iguais para Resistência e Espiões, SEM cursor!
        bool liveMulti = (g_controlMode == 1 && g_vib.connectedCount() >= 2);
        int activeSeat = (!liveMulti && g_missionCursorUi < int(g_missionQueueUi.size())) ? g_missionQueueUi[g_missionCursorUi] : -1;
        int sealedCnt = 0;
        for (int c : g_game.missionCards) if (c >= 0) sealedCnt++;

        roundedRect(190, 120, 900, 44, 12, hex(0x141F31, 240), C_BORDER, 1);
        drawText(g_fontDisp700, "EXECUÇÃO SECRETA", 26, C_TEXT, 218, 142);
        std::string cntS = std::to_string(sealedCnt) + " DE " + std::to_string(g_game.missionQueue.size()) + " CARTAS SELADAS";
        int cwS = textWidth(g_fontUi800, cntS, 14) + 28;
        roundedRect(1072 - cwS, 127, cwS, 30, 15, hex(0x0A1422), C_ACCENT, 1);
        drawText(g_fontUi800, cntS, 14, C_ACCENT, 1072 - cwS / 2, 142, 1);

        // Linha superior: cards verticais menores (144x228) dos convocados com faixa NA BATALHA + CARTA SELADA
        int qn = int(g_game.missionQueue.size());
        int gap = 20, cw = 156, ch = 224;
        int totalW = qn * cw + std::max(0, qn - 1) * gap;
        int sx = (W - totalW) / 2;
        int cyTop = 178;

        for (int i = 0; i < qn; i++) {
            int seat = g_game.missionQueue[i];
            const auto& p = g_game.players[seat];
            bool submitted = (g_game.missionCards[i] >= 0);
            bool isTurn = (seat == activeSeat) || (liveMulti && !submitted && !p.isBot);
            int x = sx + i * (cw + gap);
            int y = cyTop + (isTurn ? -6 : 0);
            Uint8 alpha = (submitted || isTurn) ? 255 : 178;

            if (isTurn) focusGlow(x, y, cw, ch, 14, C_FOCUS, t);
            else roundedRect(x + 2, y + 8, cw, ch, 14, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

            Color bd = submitted ? C_GREEN : (isTurn ? C_FOCUS : C_BORDER);
            roundedRectGrad(x, y, cw, ch, 14, hex(0x1C2C46), hex(0x111D2F), bd, 2, alpha);
            drawSpriteRect(playerPortraitKey(p), x + 4, y + 4, cw - 8, ch - 64);

            // Faixa NA BATALHA na base da foto
            roundedRect(x + 6, y + ch - 84, cw - 12, 22, 6, hex(0x0E3D24, 230), C_GREEN, 1);
            drawText(g_fontUi800, "NA BATALHA", 11, hex(0xB9F4D2), x + cw / 2, y + ch - 73, 1);

            if (submitted) {
                setColor({8, 30, 20, 155});
                SDL_Rect veil{x + 4, y + 4, cw - 8, ch - 64}; SDL_RenderFillRect(g_ren, &veil);
                roundedRect(x + 8, y + 66, cw - 16, 36, 8, hex(0x0A2E1A, 245), C_GREEN, 2);
                drawText(g_fontDisp800, "CARTA SELADA", 17, hex(0xB9F4D2), x + cw / 2, y + 84, 1);
            } else if (isTurn) {
                roundedRect(x + 18, y + 8, cw - 36, 22, 6, C_AMBER, C_AMBER, 0);
                drawText(g_fontUi800, liveMulti ? "VOTE AGORA!" : "SUA VEZ!", 12, hex(0x241A02), x + cw / 2, y + 19, 1);
            }

            setColor({8, 12, 19, 240});
            SDL_Rect bot{x + 2, y + ch - 58, cw - 4, 56}; SDL_RenderFillRect(g_ren, &bot);
            drawText(g_fontDisp800, p.name, 26, C_TEXT, x + cw / 2, y + ch - 38, 1);
            drawText(g_fontUi800, submitted ? "CONFIRMADO" : (isTurn ? "SUA CARTA" : "AGUARDANDO"),
                     12, submitted ? hex(0x7DE8AE) : (isTurn ? C_ACCENT : C_MUTED), x + cw / 2, y + ch - 14, 1);
        }

        // Cartas protagonistas embaixo: (Y) SUCESSO (esquerda) e (A) SABOTAR (direita) — SEM cursor!
        int cardY = 420, cardH = 224, cardW = 468;
        int leftX = W / 2 - cardW - 22;
        int rightX = W / 2 + 22;

        roundedRectGrad(leftX, cardY, cardW, cardH, 16, hex(0x113B66), hex(0x091F38), C_RES, 2);
        roundedRect(leftX + 26, cardY + 54, 116, 116, 20, {46, 155, 255, 42}, C_RES, 2);
        drawSpriteTinted("v16_check", leftX + 48, cardY + 76, 72, 72, C_ACCENT);
        drawText(g_fontDisp800, "SUCESSO", 42, C_TEXT, leftX + 166, cardY + 74);
        drawText(g_fontUi700, "APOIAR A MISSÃO", 16, C_CMD, leftX + 166, cardY + 114);
        drawGlyph(leftX + 166, cardY + 162, "Y");
        drawText(g_fontUi700, "Aperte para enviar em segredo", 15, C_TEXT2, leftX + 208, cardY + 163);

        roundedRectGrad(rightX, cardY, cardW, cardH, 16, hex(0x52131E), hex(0x2E0A11), C_SPY, 2);
        roundedRect(rightX + 26, cardY + 54, 116, 116, 20, {224, 51, 63, 42}, C_SPY, 2);
        drawSpriteTinted("v16_x", rightX + 48, cardY + 76, 72, 72, hex(0xFF9AA3));
        drawText(g_fontDisp800, "SABOTAR", 42, C_TEXT, rightX + 166, cardY + 74);
        drawText(g_fontUi700, "FRACASSAR A MISSÃO", 16, hex(0xFF9AA3), rightX + 166, cardY + 114);
        drawGlyph(rightX + 166, cardY + 162, "A");
        drawText(g_fontUi700, "Aperte para enviar em segredo", 15, C_TEXT2, rightX + 208, cardY + 163);

        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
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
            drawImpactBanner(W / 2, 126, 860, 62, hex(0x161E2B, 245), C_FOCUS,
                             "EMBARALHANDO CARTAS NA MESA...",
                             "Ordem misturada para sigilo absoluto de quem jogou o quê.");
            double prog = elapsed / kShuffleDur;
            double spread = sin(prog * 3.14159265);
            for (int i = 0; i < n; i++) {
                double base = W / 2 - n * 86 + i * 172;
                double orbX = sin(elapsed * 10.5 + i * 1.7) * 160.0 * spread;
                double orbY = cos(elapsed * 8.5 + i * 2.1) * 38.0 * spread;
                int x = int(base * (1.0 - spread * 0.62) + (W / 2 - 74) * (spread * 0.62) + orbX);
                int y = 264 + int(orbY);
                roundedRect(x + 4, y + 6, 148, 226, 16, {0, 0, 0, 140}, {0, 0, 0, 0}, 0);
                roundedRect(x, y, 148, 226, 16, C_CARD, C_FOCUS, 3);
                drawMetalRivets(x, y, 148, 226);
                drawSprite("deep_cover", x + 24, y + 36, 100);
                drawText(g_fontDisplay, "?", 34, C_FOCUS, x + 74, y + 182, 1);
            }
            drawFooter({{"Y", "Dossiê"}, {"-", "Pausar"}}, -1, t);
            return;
        }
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
        Color banBg = shown >= n ? (ok ? C_RES_DEEP : C_SPY_DEEP) : hex(0x161E2B, 245);
        Color banBd = shown >= n ? (ok ? C_RES : C_SPY) : C_FOCUS;
        drawImpactBanner(W / 2, 126, 940, 62, banBg, banBd,
                         "OPERAÇÃO " + std::to_string(g_game.missionIndex + 1) +
                         (shown >= n ? (ok ? " — CUMPRIDA!" : " — SABOTADA!") : " — REVELANDO CARTAS..."),
                         shown >= n ? (std::to_string(g_game.missionRevealSabotages) + " sabotagem(ns) revelada(s)" +
                                       (g_game.missionRevealFailsRequired > 1 ? " • exigia 2 sabotagens" : "")) : "Aguarde cada carta virar na mesa");

        for (int i = 0; i < n; i++) {
            int cx = W / 2 - n * 86 + i * 172 + 74;
            bool success = g_game.missionRevealCards[i] == 1;
            double revealAt = i * 1.15 + ((i == n - 1 && n >= 2) ? 0.60 : 0.0);
            bool vis = i < shown;
            double flipAge = vis ? (post - revealAt) : 0.0;
            double scaleX = vis ? std::max(0.10, fabs(cos((1.0 - std::min(1.0, flipAge / 0.32)) * 1.5707963))) : 1.0;
            int cw = int(152 * scaleX);
            int x = cx - cw / 2;
            roundedRect(x + 4, 246, cw, 244, 16, {0, 0, 0, 145}, {0, 0, 0, 0}, 0);
            roundedRect(x, 240, cw, 244, 16, vis ? (success ? C_RES_DEEP : C_SPY_DEEP) : C_CARD,
                        vis ? (success ? C_RES : C_SPY) : C_LINE, 3);
            if (cw > 60) {
                int sw = std::min(108, cw - 20);
                drawSpriteRect(vis ? (success ? "card_success" : "card_sabotage") : "deep_cover",
                               cx - sw / 2, 274, sw, 108);
                if (cw > 110) {
                    drawText(g_fontDisplay, vis ? (success ? "SUCESSO" : "SABOTAGEM") : "?", 20,
                             vis ? (success ? C_CMD : C_SPY) : C_MUTED, cx, 434, 1);
                }
            }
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
        // Banner vermelho dramático estilo Foto7
        drawImpactBanner(W / 2, 118, 980, 62, C_SPY_DEEP, C_SPY,
                         "TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE",
                         assassin.isBot
                             ? (assassin.name + " (CPU) está mirando no Comandante...")
                             : (assassin.name + ", mire no Comandante com o D-Pad e aperte (A) para atirar!"));
        drawPlayerGrid(assassin.isBot ? -1 : g_gridFocus, {}, C_SPY, {g_game.assassinId}, 198, t, 0, -1, true);
        drawFooter({{"D-Pad", "Mirar alvo"}, {"A", "Atirar"}, {"Y", "Dossiê"}, {"-", "Pausar"}}, 1, t);
        return;
    }

    if (ph == Phase::GameOver) {
        bool blue = g_game.winner == Faction::Resistance;
        const char* why = "";
        switch (g_game.winReason) {
            case WinReason::FiveRejections: why = "Cinco equipes rejeitadas seguidas (DEFCON 5)."; break;
            case WinReason::ThreeSabotagedMissions: why = "Três operações sabotadas pelos espiões."; break;
            case WinReason::ThreeSuccessfulMissions: why = "Três operações cumpridas com sucesso."; break;
            case WinReason::CommanderAssassinated: why = "O Assassino acertou o Comandante!"; break;
            case WinReason::AssassinationMissed: why = "O Assassino errou o tiro final!"; break;
            default: break;
        }
        // Banner gigante de vitória estilo Foto8
        drawImpactBanner(W / 2, 118, 1024, 72, blue ? C_RES_DEEP : C_SPY_DEEP, blue ? C_RES : C_SPY,
                         blue ? "A RESISTÊNCIA VENCEU!" : "OS ESPIÕES VENCERAM!", why);
        drawSprite(blue ? "resistance_shield" : "spy_mask", 148, 122, 64);
        drawSprite(blue ? "resistance_shield" : "spy_mask", W - 212, 122, 64);

        // 3 Troféus "Destaques da Partida" em evidência (Foto8)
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
        struct Trophy { const char* title; int pid; std::string stat; Color col; };
        Trophy tr[3] = {
            {"MAIS CONVOCADO", bestConv, std::to_string(convCount[bestConv]) + " missões", C_FOCUS},
            {"MAIS DESCONFIADO", bestRej, std::to_string(rejCount[bestRej]) + " rejeições", C_SPY},
            {"MAIS CONFIANTE", bestApp, std::to_string(appCount[bestApp]) + " aprovações", C_GREEN},
        };
        for (int k = 0; k < 3; k++) {
            int tx = 64 + k * 392, ty = 204, tw = 368, th = 110;
            const auto& tp = g_game.players[tr[k].pid];
            roundedRect(tx + 4, ty + 6, tw, th, 14, {0, 0, 0, 145}, {0, 0, 0, 0}, 0);
            roundedRect(tx, ty, tw, th, 14, hex(0x161E2B, 245), tr[k].col, 2);
            drawMetalRivets(tx, ty, tw, th);
            drawSpriteRect(playerPortraitKey(tp), tx + 14, ty + 14, 78, 82);
            drawSprite("leader_crown", tx + tw - 54, ty + 14, 38);
            drawText(g_fontBodyBold, tr[k].title, 13, tr[k].col, tx + 106, ty + 28);
            std::string tnm = tp.name.size() > 13 ? tp.name.substr(0, 12) : tp.name;
            drawText(g_fontDisplay, tnm, 26, C_TEXT, tx + 106, ty + 58);
            drawText(g_fontBodyBold, tr[k].stat, 15, C_TEXT2, tx + 106, ty + 88);
        }

        // Revelação de todos os papéis com retratos retangulares + Dog Tag + selo de papel (Foto8)
        if (n <= 6) {
            int gap = 16;
            int cw = std::min(196, (1152 - (n - 1) * gap) / std::max(1, n));
            int ch = 282;
            int totalW = n * cw + (n - 1) * gap;
            int sx = (W - totalW) / 2;
            int ry = 342;
            for (int i = 0; i < n; i++) {
                int x = sx + i * (cw + gap);
                auto& p = g_game.players[i];
                auto meta = roleMeta(p.role);
                bool spy = (p.faction == Faction::Spy);
                Color rc = roleColor(p.role);
                roundedRect(x + 4, ry + 6, cw, ch, 14, {0, 0, 0, 150}, {0, 0, 0, 0}, 0);
                roundedRect(x, ry, cw, ch, 14, spy ? C_SPY_DEEP : C_RES_DEEP, rc, 3);
                drawSpriteRect(playerPortraitKey(p), x + 4, ry + 4, cw - 8, ch - 76);
                drawDogTag(x + 8, ry + 6, "P" + std::to_string(i + 1), p.role == Role::Commander);
                // Emblema do papel no canto superior direito
                fillCircle(x + cw - 26, ry + 26, 20, C_DARK);
                strokeCircle(x + cw - 26, ry + 26, 20, 2, rc);
                drawSprite(meta.spriteKey, x + cw - 42, ry + 10, 32);

                // Faixa inferior com nome + pílula do papel
                setColor({10, 14, 20, 236});
                SDL_Rect bot{x + 3, ry + ch - 72, cw - 6, 69}; SDL_RenderFillRect(g_ren, &bot);
                std::string nm = p.name.size() > 11 ? p.name.substr(0, 10) : p.name;
                drawText(g_fontDisplay, nm, 23, C_TEXT, x + cw / 2, ry + ch - 52, 1);
                roundedRect(x + 10, ry + ch - 34, cw - 20, 26, 7, spy ? C_SPY_DEEP : C_RES_DEEP, rc, 2);
                drawText(g_fontBodyBold, meta.shortName, 13, rc, x + cw / 2, ry + ch - 20, 1);
            }
        } else {
            int cols = (n + 1) / 2;
            int gapX = 14, gapY = 14;
            int cw = (1152 - (cols - 1) * gapX) / cols;
            int ch = 144;
            for (int i = 0; i < n; i++) {
                int r = i / cols, col = i % cols;
                int rowCount = (r == 0) ? cols : (n - cols);
                int rowW = rowCount * cw + (rowCount - 1) * gapX;
                int startX = (W - rowW) / 2;
                int x = startX + col * (cw + gapX), y = 334 + r * (ch + gapY);
                auto& p = g_game.players[i];
                auto meta = roleMeta(p.role);
                bool spy = (p.faction == Faction::Spy);
                Color rc = roleColor(p.role);
                roundedRect(x + 3, y + 5, cw, ch, 12, {0, 0, 0, 145}, {0, 0, 0, 0}, 0);
                roundedRect(x, y, cw, ch, 12, spy ? C_SPY_DEEP : C_RES_DEEP, rc, 2);
                drawSpriteRect(playerPortraitKey(p), x + 8, y + 8, 86, ch - 16);
                drawSprite(meta.spriteKey, x + cw - 46, y + 10, 36);
                std::string nm = p.name.size() > 11 ? p.name.substr(0, 10) : p.name;
                drawText(g_fontDisplay, nm, 21, C_TEXT, x + 102, y + 48);
                roundedRect(x + 100, y + 76, cw - 110, 28, 7, C_DARK, rc, 2);
                drawText(g_fontBodyBold, meta.shortName, 13, rc, x + 100 + (cw - 110) / 2, y + 91, 1);
                drawText(g_fontBodyBold, spy ? "ESPIÃO" : "RESISTÊNCIA", 11, spy ? hex(0xFCA5A5) : C_CMD, x + 102, y + 122);
            }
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
    setColor({4, 7, 11, 212}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);

    int px = 116, py = 96, pw = 1048, ph = 540;
    roundedRect(px + 4, py + 12, pw, ph, 20, {0, 0, 0, 160}, {0, 0, 0, 0}, 0);
    roundedRectGrad(px, py, pw, ph, 20, hex(0x141E2E), hex(0x0C131E), C_BORDER, 2);

    // Coluna esquerda: JOGO PAUSADO + 5 opções com ícones v16
    int lx = px + 34, lw = 472;
    drawText(g_fontDisp800, "JOGO PAUSADO", 42, C_TEXT, lx, py + 44);
    drawText(g_fontUi600, "Respire, confira o placar e volte.", 16, C_TEXT2, lx, py + 82);

    struct PItem { const char* ico; const char* label; Color acc; bool danger; };
    PItem items[5] = {
        {"v16_play", "Continuar Partida", C_FOCUS, false},
        {"v16_eye", "Esqueci meu Papel", C_ACCENT, false},
        {"v16_dossier", "Dossiê / Regras & Config", C_CMD, false},
        {"v16_history", "Salvar e Ir ao Menu", C_AMBER, false},
        {"v16_exit", "Encerrar Partida", C_SPY, true},
    };
    for (int i = 0; i < 5; i++) {
        int iy = py + 114 + i * 76;
        bool f = (g_pauseFocus == i);
        if (f) focusGlow(lx, iy, lw, 60, 12, items[i].danger ? C_SPY : C_FOCUS);
        Color bg = f ? (items[i].danger ? hex(0x47121A) : hex(0x1C2C46)) : hex(0x111A28);
        Color bd = f ? (items[i].danger ? C_SPY : C_FOCUS) : C_BORDER;
        roundedRect(lx, iy, lw, 60, 12, bg, bd, f ? 2 : 1);
        drawSpriteTinted(items[i].ico, lx + 18, iy + 16, 28, 28, items[i].danger ? hex(0xFF9AA3) : (f ? C_FOCUS : C_TEXT2));
        drawText(g_fontUi700, items[i].label, 19, items[i].danger ? hex(0xFF9AA3) : C_TEXT, lx + 58, iy + 30);
        addHit(lx, iy, lw, 60, HIT_PAUSE_ITEM, i);
    }

    // Separador vertical
    setColor(C_BORDER);
    SDL_Rect sep{px + 532, py + 28, 1, ph - 56}; SDL_RenderFillRect(g_ren, &sep);

    // Coluna direita: STATUS DA PARTIDA (sem duplicar config do Setup!)
    int rx = px + 562, rw = 452;
    drawText(g_fontDisp800, "STATUS DA PARTIDA", 24, C_ACCENT, rx, py + 44);

    // Placar Azul × Vermelho
    roundedRect(rx, py + 76, rw, 108, 14, hex(0x0B121D), C_BORDER, 1);
    drawSpriteTinted("v16_shield", rx + 24, py + 106, 44, 44, C_ACCENT);
    drawText(g_fontUi800, "RESISTÊNCIA", 13, C_CMD, rx + 82, py + 112);
    drawText(g_fontDisp800, std::to_string(g_game.resistanceScore), 44, C_TEXT, rx + 82, py + 148);
    drawText(g_fontDisp800, "×", 30, C_MUTED, rx + rw / 2, py + 132, 1);
    drawSpriteTinted("v16_mask", rx + rw - 68, py + 106, 44, 44, hex(0xFF9AA3));
    drawText(g_fontUi800, "ESPIÕES", 13, hex(0xFF9AA3), rx + rw - 82, py + 112, 2);
    drawText(g_fontDisp800, std::to_string(g_game.spyScore), 44, C_TEXT, rx + rw - 82, py + 148, 2);

    // Linhas de status ao vivo
    int nP = std::max(5, int(g_game.players.size()));
    game::MissionConfig mc; game::currentMissionConfig(g_game, mc);
    std::string ldr = (g_game.leaderIndex >= 0 && g_game.leaderIndex < int(g_game.players.size()))
        ? g_game.players[g_game.leaderIndex].name : "-";
    std::string rulesStr = std::string(g_game.mode == game::Mode::Classic ? "Clássico" : "Completo") +
                           " · " + std::to_string(nP) + " jogadores" + (nP >= 7 ? " · R4: 2 sabot." : "");
    std::pair<std::string, std::string> rows[4] = {
        {"Rodada atual", "Rodada " + std::to_string(std::min(5, g_game.missionIndex + 1)) + " · equipe de " + std::to_string(mc.teamSize)},
        {"Rejeições seguidas", std::to_string(g_game.consecutiveRejections) + " de 5"},
        {"Líder da rodada", ldr},
        {"Regras ativas", rulesStr}
    };
    for (int r = 0; r < 4; r++) {
        int ry = py + 206 + r * 58;
        roundedRect(rx, ry, rw, 48, 10, hex(0x0D1624), C_BORDER, 1);
        drawText(g_fontUi600, rows[r].first, 15, C_TEXT2, rx + 16, ry + 24);
        drawText(g_fontUi800, rows[r].second, 15, C_TEXT, rx + rw - 16, ry + 24, 2);
    }

    roundedRect(rx, py + 452, rw, 54, 12, hex(0x0C2A1A), C_GREEN, 1);
    drawSpriteTinted("v16_check", rx + 18, py + 467, 22, 22, hex(0x7DE8AE));
    drawText(g_fontUi700, "Partida salva automaticamente no SD", 15, hex(0xB9F4D2), rx + 48, py + 479);

    drawFooter({{"D-Pad", "Escolher"}, {"A", "Confirmar"}, {"B", "Voltar ao jogo"}}, -1, 0.0);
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
                    if (d & HidNpadButton_Y) { castVote(g_game, seat, true); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                    else if (d & HidNpadButton_A) { castVote(g_game, seat, false); g_sfx.play(Sfx::Confirm); vibrateForPlayer(seat, VibPattern::Short); }
                }
            } else {
                for (int half = 0; half < 2; half++) {
                    int seat = i * 2 + half;
                    if (seat >= int(g_game.players.size()) || g_game.players[seat].isBot || g_game.votes[seat] >= 0) continue;
                    // 1 controle para 2 pessoas: esquerda aprova, direita rejeita
                    u64 yes = half == 0 ? HidNpadButton_Left : HidNpadButton_Y;
                    u64 no = half == 0 ? HidNpadButton_Right : HidNpadButton_A;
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
                    if (g_game.missionCards[idx] < 0 && (d & (HidNpadButton_Y | HidNpadButton_A))) {
                        bool wantSuccess = (d & HidNpadButton_Y) != 0;
                        // REGRA ANTI-ENTREGA v1.6: Resistência apertando (A) grava SUCESSO em silêncio!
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
    AppletOperationMode opMode = appletGetOperationMode();
    bool isDocked = (opMode == AppletOperationMode_Console);
    int winW = isDocked ? 1920 : W;
    int winH = isDocked ? 1080 : H;
    g_fontScale = isDocked ? 1.5f : 1.0f;
    SDL_Window* win = SDL_CreateWindow("The Resistance", 0, 0, winW, winH, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!win) return 1;
    g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!g_ren) { logLine(std::string("renderer FALHOU: ") + SDL_GetError()); return 1; }
    SDL_RenderSetIntegerScale(g_ren, SDL_FALSE);
    SDL_RenderSetLogicalSize(g_ren, W, H);
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
    drawBackdrop(); SDL_RenderPresent(g_ren);
    loadAllFonts();
    snprintf(buf, sizeof(buf), "modo=%s (%dx%d) fontes saira800=%d barlow700=%d barlow500=%d",
             isDocked ? "DOCK" : "PORTATIL", winW, winH,
             int(g_fontDisp800.ok), int(g_fontUi700.ok), int(g_fontUi500.ok));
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
        // Troca dinâmica instantânea entre Dock (1920x1080 Full HD) e Portátil OLED (1280x720)
        AppletOperationMode curOp = appletGetOperationMode();
        if (curOp != opMode) {
            opMode = curOp;
            isDocked = (opMode == AppletOperationMode_Console);
            winW = isDocked ? 1920 : W;
            winH = isDocked ? 1080 : H;
            g_fontScale = isDocked ? 1.5f : 1.0f;
            SDL_SetWindowSize(win, winW, winH);
            SDL_RenderSetIntegerScale(g_ren, SDL_FALSE);
            SDL_RenderSetLogicalSize(g_ren, W, H);
            clearTextCache();
            snprintf(buf, sizeof(buf), "troca modo=%s (%dx%d)", isDocked ? "DOCK" : "PORTATIL", winW, winH);
            logLine(buf);
        }
        u64 touchDown = 0;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                SDL_RenderSetLogicalSize(g_ren, W, H);
            }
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
            if (down & (HidNpadButton_B | HidNpadButton_X)) { clickFeedback(Sfx::Back); g_historyOpen = false; }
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
            if ((held & HidNpadButton_ZL) && (held & HidNpadButton_ZR) && (down & (HidNpadButton_ZL | HidNpadButton_ZR))) {
                clickFeedback(Sfx::Confirm);
                g_updateAnswered = false;
                updateCheckForce();
                setScreen(SCR_NET);
            } else if (down & HidNpadButton_X) { clickFeedback(Sfx::Confirm); g_tutorialOpen = true; g_tutorialStep = 0; }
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
                else if (!secretOpen && g_game.phase != Phase::RoleReveal && !g_nightActive && (down & HidNpadButton_X)) {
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
                            // v1.6 TRAVADO: (Y) APROVAR à esquerda, (A) REJEITAR à direita (voto secreto, só mostra VOTOU!)
                            int seat = g_voteQueue[g_voteCursor];
                            if (down & (HidNpadButton_Y | HidNpadButton_A)) {
                                castVote(g_game, seat, (down & HidNpadButton_Y) != 0);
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
                            // v1.6 TRAVADO + REGRA ANTI-ENTREGA: (Y) SUCESSO à esquerda, (A) SABOTAR à direita.
                            // Se jogador da Resistência apertar (A), grava SUCESSO em silêncio (mesmo som, vibração e CARTA SELADA!).
                            int seat = g_missionQueueUi[g_missionCursorUi];
                            if (down & (HidNpadButton_Y | HidNpadButton_A)) {
                                bool success = (down & HidNpadButton_Y) != 0;
                                if (!success && g_game.players[seat].faction == Faction::Resistance) {
                                    success = true; // Conversão silenciosa anti-entrega!
                                }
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
            else if (g_game.phase == Phase::MissionExecution || g_game.phase == Phase::MissionReveal) mood = 1;
            else if (g_game.phase == Phase::GameOver) mood = (g_game.winner == Faction::Resistance) ? 4 : 3;
        }
        drawBackdrop(t, mood, g_themeIdx != 0);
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
