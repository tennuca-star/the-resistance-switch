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
#include "ui_setup.h"
#include "ui_role.h"
#include "ui_convoke.h"
#include "vibration.h"

static const char* kVersion = "0.9.5";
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
static bool g_roleEyesGate = true;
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
    int r = 1, c = 0, th = 0, tm = 0, vs = 1, vol = 1, med = 1, av = 1;
    int got = fscanf(f, "%d %d %d %d %d %d %d %d", &r, &c, &th, &tm, &vs, &vol, &med, &av);
    if (got >= 1) {
        g_rumble = r != 0;
        if (got >= 2 && c >= 0 && c <= 2) g_controlMode = c;
        if (got >= 3 && th >= 0 && th <= 3) g_themeIdx = th;
        if (got >= 4 && tm >= 0 && tm <= 3) g_timerOption = tm;
        if (got >= 5 && vs >= 0 && vs <= 1) g_voteStyle = vs;
        if (got >= 6 && vol >= 0 && vol <= 2) g_volumeLevel = vol;
        if (got >= 7) g_mediatorMode = med != 0;
        if (got >= 8 && av >= 0 && av <= 1) g_avatarStyle = av;
    }
    fclose(f);
    applyTheme(g_themeIdx);
    g_sfx.setVolumeLevel(g_volumeLevel);
}
static void saveConfig() {
    std::string tmp = std::string(kConfigPath) + ".tmp";
    FILE* f = fopen(tmp.c_str(), "w"); if (!f) return;
    fprintf(f, "%d %d %d %d %d %d %d %d\n", g_rumble ? 1 : 0, g_controlMode, g_themeIdx,
            g_timerOption, g_voteStyle, g_volumeLevel, g_mediatorMode ? 1 : 0, g_avatarStyle);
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
    // HUD v1.6: y=0..110, fundo OLED escuro, borda inferior 1px
    setColor(hex(UiTheme::HEX_HEADER, 245));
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

    // Centro: RODADA N + 5 pílulas ovais R1..R5 (68x30) + REJEIÇÕES centralizadas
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

    // Linha inferior limpa e centralizada: REJEIÇÕES (cronômetro fica na faixa de ui_convoke.h)
    int lblW = textWidth(g_fontUi800, "REJEIÇÕES", 12);
    int dotsW = 5 * 20;
    int groupX = (W - (lblW + 12 + dotsW)) / 2;
    drawText(g_fontUi800, "REJEIÇÕES", 12, C_MUTED, groupX, 88, 0);
    int dStartX = groupX + lblW + 16;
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

static std::vector<int> selectedFamilyIndices() {
    std::vector<int> out;
    for (int i = 0; i < 18 && int(out.size()) < 10; i++) if (g_sel[i]) out.push_back(i);
    return out;
}

static void drawSetup() {
    auto selIdx = selectedFamilyIndices();
    int n = std::max(5, std::min(10, int(selIdx.size())));
    SetupViewData sd;
    sd.tab = g_setupTab;
    sd.focus = g_setupFocus;
    sd.playerCount = n;
    sd.controlMode = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
    sd.secretVote = (g_voteStyle == 1);
    sd.classicMode = (g_setupMode == game::Mode::Classic);
    sd.timerOption = g_timerOption;
    sd.mediatorMode = g_mediatorMode;
    sd.rolesOn[0] = true;
    sd.rolesOn[1] = g_setupOpts.bodyguard;
    sd.rolesOn[2] = true;
    sd.rolesOn[3] = g_setupOpts.falseCommander;
    sd.rolesOn[4] = g_setupOpts.deepCover;
    sd.rolesOn[5] = g_setupOpts.blindSpy;
    for (int i = 0; i < n && i < int(selIdx.size()); i++) {
        int f = selIdx[i];
        sd.names[i] = playerDisplayName(f);
        sd.avatars[i] = g_customAvatar[f];
        sd.isBot[i] = g_botFlag[f];
    }
    renderSetupV16(sd, elapsedSec(), [](int x, int y, int w, int h, int code) {
        if (code >= 500 && code < 503) addHit(x, y, w, h, HIT_SETUP_TAB, code - 500);
        else addHit(x, y, w, h, HIT_SETUP_ITEM, code);
    });
}

// ---------- PARTIDA AAA: Cards Verticais Full-Card + Dog Tag (Fotos 2, 4, 7, 8) ----------
static void drawPlayerGrid(int focus, const std::vector<int>& marked, Color /*markColor*/,
                           const std::vector<int>& dimmed, int topY = 174, double t = 0.0,
                           int voteGridMode = 0, int activeSeat = -1, bool sniperMode = false) {
    using namespace UiTheme;
    static double convokeLift[10] = {};
    int n = int(g_game.players.size());

    // Modo Tiro Final (sniperMode): cards VERTICAIS Full-Bleed sem esticar a foto + fora da mira bem escuro
    if (sniperMode) {
        int rows = (n <= 6) ? 1 : 2;
        int gapX = 16, gapY = 14;
        int topCount = (rows == 1) ? n : ((n + 1) / 2);
        int botCount = n - topCount;
        int w = (W - 2 * MARGIN_X - (topCount - 1) * gapX) / topCount;
        int h = (rows == 1) ? 430 : 210;

        for (int i = 0; i < n; i++) {
            int r = (i < topCount) ? 0 : 1;
            int col = (r == 0) ? i : (i - topCount);
            int rowCount = (r == 0) ? topCount : botCount;
            int rowW = rowCount * w + (rowCount - 1) * gapX;
            int startX = (W - rowW) / 2;
            auto& p = g_game.players[i];
            int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 10);
            bool isDim = std::find(dimmed.begin(), dimmed.end(), i) != dimmed.end();
            bool f = (focus == i);
            double liftTarget = f ? -8.0 : 0.0;
            if (i < 10) convokeLift[i] += (liftTarget - convokeLift[i]) * 0.24;
            int x = startX + col * (w + gapX);
            int y = topY + r * (h + gapY) + (i < 10 ? int(convokeLift[i]) : 0);
            int cx = x + w / 2;
            Uint8 alpha = isDim ? 74 : (f ? 255 : 215);

            if (f) focusGlow(x, y, w, h, 18, hex(0xFF9AA3), t);
            else roundedRect(x + 2, y + 8, w, h, 18, {0, 0, 0, 125}, {0, 0, 0, 0}, 0);

            Color bd = isDim ? hex(0x1C2533) : (f ? C_SPY : C_BORDER);
            roundedRectGrad(x, y, w, h, 18, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), bd, f ? 3 : 2, alpha);

            // Foto proporcional Cover (NUNCA esticada!)
            Color glaze = f ? Color{224, 51, 63, 45} : Color{0, 0, 0, 0};
            drawAgentAvatarV16(x + 3, y + 3, w - 6, h - 6, p.name, 0, alpha, false, avIdx, glaze);
            if (isDim) {
                setColor({4, 7, 11, 195});
                SDL_Rect ov{x + 3, y + 3, w - 6, h - 6}; SDL_RenderFillRect(g_ren, &ov);
            } else {
                int gradH = 112;
                for (int gy = 0; gy < gradH; gy += 4) {
                    float k = float(gy) / float(gradH);
                    setColor({5, 8, 14, Uint8(k * k * 245)});
                    SDL_Rect st{x + 3, y + h - 3 - gradH + gy, w - 6, 4};
                    SDL_RenderFillRect(g_ren, &st);
                }
            }

            if (isDim) {
                roundedRect(x + 12, y + 12, w - 24, 30, 8, hex(0x141B26, 240), hex(0x334155), 1);
                drawText(g_fontUi800, "FORA DA MIRA", 14, C_MUTED, cx, y + 27, 1);
            } else if (f) {
                roundedRect(x + 12, y + 12, w - 24, 30, 8, C_SPY, C_SPY, 0);
                drawText(g_fontUi800, "ALVO NA MIRA!", 14, C_TEXT, cx, y + 27, 1);
                int crossSz = (h >= 300) ? 116 : 76;
                drawSpriteTinted("v16_crosshair", cx - crossSz / 2, y + (h - 70 - crossSz) / 2,
                                 crossSz, crossSz, hex(0xFFD7DB));
            }

            int namePx = (w >= 200) ? 42 : 34;
            std::string nm = p.name;
            while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > w - 16) nm.pop_back();
            drawText(g_fontDisp800, nm, namePx, isDim ? hex(0x64748B) : C_TEXT, cx, y + h - 46, 1);
            drawText(g_fontUi800, isDim ? "ATIRADOR" : (f ? "APERTE (A) P/ ATIRAR" : "SUSPEITO"),
                     16, isDim ? hex(0x475569) : (f ? hex(HEX_SPY_TEXT) : C_TEXT2), cx, y + h - 18, 1);
            addHit(x, y, w, h, HIT_GRID_CARD, i);
        }
        return;
    }

    // Modo 1 (Votação Secreta): Cards VERTICAIS com sinalização de VOTOU no CARD INTEIRO!
    if (voteGridMode == 1) {
        int rows = (n <= 6) ? 1 : 2;
        int topCount = (rows == 1) ? n : ((n + 1) / 2);
        int botCount = n - topCount;
        int gapX = 14, gapY = 12;
        int w = (W - 2 * MARGIN_X - (topCount - 1) * gapX) / topCount;
        int h = (rows == 1) ? 314 : 156;

        for (int i = 0; i < n; i++) {
            int r = (i < topCount) ? 0 : 1;
            int col = (r == 0) ? i : (i - topCount);
            int rowCount = (r == 0) ? topCount : botCount;
            int rowW = rowCount * w + (rowCount - 1) * gapX;
            int startX = (W - rowW) / 2;

            auto& p = g_game.players[i];
            int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 10);
            bool isTurn = (i == activeSeat);
            bool voted = (g_game.votes[i] >= 0);
            bool isMarked = std::find(marked.begin(), marked.end(), i) != marked.end();
            int x = startX + col * (w + gapX);
            int y = topY + r * (h + gapY) + (isTurn ? -6 : 0);
            Uint8 alpha = (isTurn || voted) ? 255 : 195;

            if (isTurn) focusGlow(x, y, w, h, 18, C_AMBER, t);
            else roundedRect(x + 2, y + 8, w, h, 18, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

            Color bd = voted ? C_RES : (isTurn ? C_AMBER : C_BORDER);
            roundedRectGrad(x, y, w, h, 18, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), bd, (voted || isTurn) ? 3 : 2, alpha);

            Color glaze = voted ? Color{46, 155, 255, 86} : (isTurn ? Color{232, 179, 60, 32} : Color{0, 0, 0, 0});
            drawAgentAvatarV16(x + 3, y + 3, w - 6, h - 6, p.name, 0, alpha, false, avIdx, glaze);

            // Degradê escuro forte na base para o NOME GIGANTE
            int gradH = (rows == 1) ? 124 : 84;
            for (int gy = 0; gy < gradH; gy += 3) {
                float k = float(gy) / float(gradH);
                setColor({5, 8, 14, Uint8(k * k * 248)});
                SDL_Rect st{x + 3, y + h - 3 - gradH + gy, w - 6, 3};
                SDL_RenderFillRect(g_ren, &st);
            }

            // Sinalização visual NO CARD INTEIRO quando já votou!
            if (voted) {
                setColor({10, 38, 72, 130});
                SDL_Rect fullVeil{x + 3, y + 3, w - 6, h - 6};
                SDL_RenderFillRect(g_ren, &fullVeil);
                int bY = y + (rows == 1 ? 82 : 16);
                roundedRect(x + 14, bY, w - 28, 44, 12, hex(0x0B2B4A, 248), C_ACCENT, 2);
                drawSpriteTinted("v16_check", x + 24, bY + 11, 22, 22, C_ACCENT);
                drawText(g_fontDisp800, "VOTOU", 28, C_TEXT, x + w / 2 + 10, bY + 23, 1);
            } else if (isTurn) {
                roundedRect(x + 14, y + 12, w - 28, 34, 10, C_AMBER, C_AMBER, 0);
                drawText(g_fontUi800, "SUA VEZ!", 16, hex(0x1E1402), x + w / 2, y + 29, 1);
            } else if (isMarked && rows == 1) {
                roundedRect(x + 14, y + 12, w - 28, 28, 8, hex(HEX_GREEN_DEEP, 235), C_GREEN, 1);
                drawText(g_fontUi800, "NA BATALHA", 12, hex(HEX_GREEN_TEXT), x + w / 2, y + 26, 1);
            }

            // NOME GIGANTE centralizado
            int namePx = (rows == 1) ? 40 : 32;
            std::string nm = p.name;
            while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > w - 16) nm.pop_back();
            drawText(g_fontDisp800, nm, namePx, C_TEXT, x + w / 2, y + h - (rows == 1 ? 52 : 24), 1);

            // Mini pílulas R1..R5 na base (quando 1 linha)
            if (rows == 1) {
                int pGap = 3, pw = (w - 16 - 4 * pGap) / 5, ph = 22, py = y + h - 30;
                for (int m = 0; m < 5; m++) {
                    const auto& mr = g_game.missionResults[m];
                    int pst = 0;
                    if (mr.completed) {
                        bool inM = std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
                        if (inM) pst = (mr.outcome == game::Faction::Resistance) ? 1 : 2;
                    } else if (m == g_game.missionIndex) pst = isMarked ? 3 : 4;
                    drawRoundPillV16(x + 8 + m * (pw + pGap), py, pw, ph, m + 1, pst, true);
                }
            }
            addHit(x, y, w, h, HIT_GRID_CARD, i);
        }
        return;
    }

    // Modo 2 (Resultado da Votação): Cards horizontais com foto 4:5 + NOME GIGANTE + APROVOU/REJEITOU
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = (cols == 5) ? 14 : 18;
    int gapY = 16;
    int w = (W - 2 * MARGIN_X - (cols - 1) * gapX) / cols;
    int h = 216;

    for (int i = 0; i < n; i++) {
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int startX = (W - rowW) / 2;

        auto& p = g_game.players[i];
        int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 10);
        bool isMarked = std::find(marked.begin(), marked.end(), i) != marked.end();
        bool f = (focus == i);
        int curVote = g_game.voteBannerActive ? p.lastVote : g_game.votes[i];

        int x = startX + col * (w + gapX);
        int y = topY + r * (h + gapY) + (f ? -6 : 0);

        if (f) focusGlow(x, y, w, h, 16, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, w, h, 16, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

        bool app = (curVote == 1);
        Color bd = (curVote >= 0) ? (app ? C_GREEN : C_SPY) : C_BORDER;
        Color glaze = (curVote >= 0) ? (app ? Color{47, 191, 113, 66} : Color{224, 51, 63, 68}) : Color{0, 0, 0, 0};
        roundedRectGrad(x, y, w, h, 16,
                        (curVote >= 0 && app) ? hex(HEX_TEAM_TOP) : (curVote >= 0 ? hex(HEX_ROLE_RED_TOP) : hex(HEX_CARD_TOP)),
                        (curVote >= 0 && app) ? hex(HEX_TEAM_BOT) : (curVote >= 0 ? hex(HEX_ROLE_RED_BOT) : hex(HEX_CARD_BOT)),
                        bd, 3);

        int strip = (w < 240) ? 76 : (w < 300 ? 96 : 132);
        drawAgentAvatarV16(x + 8, y + 8, strip, h - 16, p.name, 0, 255, false, avIdx, glaze);

        int ix = x + 8 + strip + 14;
        int iw = w - (8 + strip + 14) - 12;
        int namePx = (w >= 350) ? 50 : (w >= 260 ? 40 : 32);
        std::string nm = p.name;
        while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > iw) nm.pop_back();
        drawText(g_fontDisp800, nm, namePx, C_TEXT, ix, y + 40, 0);

        int stY = y + h - 86, stH = 38;
        std::string stTxt = (curVote >= 0) ? (app ? "APROVOU" : "REJEITOU") : "AGUARDANDO";
        Color stBg = (curVote >= 0) ? (app ? hex(0x0C4A28) : hex(0x4F121C)) : hex(0x0D1522);
        Color stCol = (curVote >= 0) ? (app ? hex(HEX_GREEN_TEXT) : hex(HEX_SPY_TEXT)) : C_MUTED;
        roundedRect(ix, stY, iw, stH, 10, stBg, bd, 2);
        drawText(g_fontDisp800, stTxt, 24, stCol, ix + iw / 2, stY + stH / 2 + 1, 1);

        int pGap = (iw < 140) ? 3 : 4;
        int pw = (iw - 4 * pGap) / 5;
        int ph = 24, py = y + h - 34;
        for (int m = 0; m < 5; m++) {
            const auto& mr = g_game.missionResults[m];
            int pst = 0;
            if (mr.completed) {
                bool inM = std::find(mr.teamIds.begin(), mr.teamIds.end(), p.id) != mr.teamIds.end();
                if (inM) pst = (mr.outcome == game::Faction::Resistance) ? 1 : 2;
            } else if (m == g_game.missionIndex) pst = isMarked ? 3 : 4;
            drawRoundPillV16(ix + m * (pw + pGap), py, pw, ph, m + 1, pst, true);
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
    using namespace UiTheme;
    // Dossiê da partida: tabuleiro visual em 5 colunas (R1..R5), foco nos nomes, zero abreviações!
    setColor({4, 7, 11, 224});
    SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);

    int mx = 32, my = 20, mw = W - 64, mh = H - 40;
    roundedRect(mx + 4, my + 12, mw, mh, 22, {0, 0, 0, 175}, {0, 0, 0, 0}, 0);
    roundedRectGrad(mx, my, mw, mh, 22, hex(HEX_HEADER, 252), hex(0x090F19, 252), C_BORDER, 2);

    // Cabeçalho limpo
    drawSpriteTinted("v16_dossier", mx + 26, my + 20, 34, 34, C_ACCENT);
    drawText(g_fontDisp800, "DOSSIÊ DA PARTIDA", 38, C_TEXT, mx + 72, my + 37);

    // Placar + Rejeições no centro do cabeçalho
    int nPlayers = std::max(5, int(g_game.players.size()));
    std::string ldrName = (g_game.leaderIndex >= 0 && g_game.leaderIndex < int(g_game.players.size()))
        ? g_game.players[g_game.leaderIndex].name : "-";
    roundedRect(W / 2 - 236, my + 16, 472, 42, 12, hex(HEX_PANEL), C_BORDER, 1);
    drawText(g_fontDisp800, "RESISTÊNCIA " + std::to_string(g_game.resistanceScore) +
             "  ×  " + std::to_string(g_game.spyScore) + " ESPIÕES   ·   REJEIÇÕES " +
             std::to_string(g_game.consecutiveRejections) + "/5",
             22, C_TEXT, W / 2, my + 38, 1);

    // Botão fechar à direita
    drawGlyph(mx + mw - 134, my + 37, "X");
    drawText(g_fontUi800, "Fechar", 19, C_TEXT, mx + mw - 92, my + 38);

    // Linha divisória fina
    setColor(C_BORDER);
    SDL_Rect div{mx + 22, my + 72, mw - 44, 1}; SDL_RenderFillRect(g_ren, &div);

    // 5 colunas visuais (RODADA 1 .. RODADA 5)
    const int pad = 22, gap = 12;
    const int colW = (mw - 2 * pad - 4 * gap) / 5;
    const int colY = my + 86;
    const int colH = mh - 106;

    for (int r = 0; r < 5; r++) {
        int cx = mx + pad + r * (colW + gap);
        int midX = cx + colW / 2;
        const auto& mr = g_game.missionResults[r];
        game::MissionConfig mc; game::missionConfig(nPlayers, r, mc);

        const game::HistoryEntry* lastH = nullptr;
        for (const auto& he : g_game.history) {
            if (he.missionNumber == r + 1) lastH = &he;
        }

        bool isCur = (r == g_game.missionIndex && !mr.completed);
        Color rBd = mr.completed ? (mr.outcome == game::Faction::Resistance ? C_RES : C_SPY)
                                 : (isCur ? C_ACCENT : C_BORDER);
        Color rTop = mr.completed ? (mr.outcome == game::Faction::Resistance ? hex(0x0E2844) : hex(0x361118))
                                  : (isCur ? hex(0x16263C) : hex(0x0E1522));
        Color rBot = mr.completed ? (mr.outcome == game::Faction::Resistance ? hex(0x09192B) : hex(0x200A0F))
                                  : hex(0x0A0F19);
        roundedRectGrad(cx, colY, colW, colH, 16, rTop, rBot, rBd, (isCur || mr.completed) ? 2 : 1);

        // Cabeçalho da coluna: RODADA N + tamanho da equipe
        drawText(g_fontDisp800, "RODADA " + std::to_string(r + 1), 30, C_TEXT, midX, colY + 26, 1);
        drawText(g_fontUi700, std::to_string(mc.teamSize) + " agentes" + (mc.failsRequired > 1 ? " · 2 falhas" : ""),
                 14, C_TEXT2, midX, colY + 52, 1);

        // Selo de status grande e imediato
        std::string stTxt = isCur ? "EM ANDAMENTO" : "PENDENTE";
        Color stBg = isCur ? hex(HEX_RES_CHIP_BG) : hex(0x141D2B);
        Color stCol = isCur ? C_ACCENT : C_MUTED;
        const char* stIco = "v16_clock";
        if (mr.completed) {
            if (mr.outcome == game::Faction::Resistance) {
                stTxt = "CUMPRIDA"; stBg = hex(HEX_GREEN_DEEP); stCol = hex(HEX_GREEN_TEXT); stIco = "v16_check";
            } else {
                stTxt = "SABOTADA"; stBg = hex(HEX_SPY_CHIP_BG); stCol = hex(HEX_SPY_TEXT); stIco = "v16_x";
            }
        } else if (lastH && !lastH->approved) {
            stTxt = "REJEITADA"; stBg = hex(HEX_SPY_CHIP_BG); stCol = hex(HEX_SPY_TEXT); stIco = "v16_x";
        }
        roundedRect(cx + 12, colY + 70, colW - 24, 34, 10, stBg, stCol, 1);
        int stTw = textWidth(g_fontUi800, stTxt, 14);
        int stStart = midX - (18 + 6 + stTw) / 2;
        drawSpriteTinted(stIco, stStart, colY + 78, 18, 18, stCol);
        drawText(g_fontUi800, stTxt, 14, stCol, stStart + 24, colY + 88, 0);

        if (!mr.completed && !lastH) {
            // Estado futuro / atual sem histórico ainda
            drawSpriteTinted(isCur ? "v16_swords" : "v16_shield", midX - 30, colY + 210, 60, 60,
                             isCur ? C_ACCENT : hex(0x283548));
            drawText(g_fontDisp700, isCur ? "RODADA ATUAL" : "AGUARDANDO", 24,
                     isCur ? C_TEXT : C_MUTED, midX, colY + 298, 1);
            if (isCur) {
                drawText(g_fontUi700, "Líder: " + ldrName, 16, hex(HEX_AMBER_TEXT), midX, colY + 328, 1);
            } else if (mc.failsRequired > 1) {
                roundedRect(cx + 16, colY + 322, colW - 32, 30, 8, hex(0x3A2708), C_AMBER, 1);
                drawText(g_fontUi800, "EXIGE 2 SABOTAGENS", 12, hex(HEX_AMBER_TEXT), midX, colY + 338, 1);
            }
            continue;
        }

        // Líder da rodada
        std::string ldr = (lastH && lastH->leaderId >= 0 && lastH->leaderId < int(g_game.players.size()))
            ? g_game.players[lastH->leaderId].name : "-";
        roundedRect(cx + 12, colY + 114, colW - 24, 32, 8, hex(0x271D0B), C_AMBER, 1);
        drawSpriteTinted("v16_crown", cx + 20, colY + 122, 16, 16, hex(HEX_AMBER_TEXT));
        drawText(g_fontUi800, "LÍDER: " + ldr, 14, hex(HEX_AMBER_TEXT), cx + 42, colY + 131, 0);

        // Equipe convocada em pílulas visuais com nomes por extenso
        const auto& teamIds = lastH ? lastH->teamIds : mr.teamIds;
        drawText(g_fontUi800, "EQUIPE NA MISSÃO", 12, C_TEXT2, cx + 14, colY + 162);
        int ty = colY + 176;
        int pillH = (teamIds.size() <= 3) ? 30 : 25;
        int pillGap = 5;
        for (size_t k = 0; k < teamIds.size() && k < 5; k++) {
            int pid = teamIds[k];
            std::string nm = (pid >= 0 && pid < int(g_game.players.size())) ? g_game.players[pid].name : "?";
            roundedRect(cx + 12, ty, colW - 24, pillH, 8, hex(HEX_PANEL_DARK), rBd, 1);
            drawText(g_fontDisp800, nm, (pillH >= 28) ? 22 : 18, C_TEXT, midX, ty + pillH / 2 + 1, 1);
            ty += pillH + pillGap;
        }

        // Votos: Aprovaram (verde) e Rejeitaram (vermelho) com nomes completos
        if (lastH) {
            int vy = std::max(ty + 8, colY + 336);
            // Bloco APROVARAM
            roundedRect(cx + 12, vy, colW - 24, 24, 6, hex(HEX_GREEN_DEEP), C_GREEN, 1);
            drawText(g_fontUi800, "APROVARAM (" + std::to_string(lastH->approverIds.size()) + ")",
                     12, hex(HEX_GREEN_TEXT), midX, vy + 13, 1);
            drawWrapped(g_fontUi700, listNamesFull(lastH->approverIds), 14, hex(0xB8F5CE),
                        midX, vy + 36, colW - 24, 18, 1);

            int ry2 = vy + 78;
            // Bloco REJEITARAM
            roundedRect(cx + 12, ry2, colW - 24, 24, 6, hex(HEX_SPY_CHIP_BG), C_SPY, 1);
            drawText(g_fontUi800, "REJEITARAM (" + std::to_string(lastH->rejecterIds.size()) + ")",
                     12, hex(HEX_SPY_TEXT), midX, ry2 + 13, 1);
            drawWrapped(g_fontUi700, listNamesFull(lastH->rejecterIds), 14, hex(0xFFC2C8),
                        midX, ry2 + 36, colW - 24, 18, 1);
        }

        // Carimbo inferior de sabotagens
        if (mr.completed) {
            bool noSab = (mr.sabotageCount == 0);
            std::string sabTxt = noSab ? "SEM SABOTAGENS"
                : (std::to_string(mr.sabotageCount) + (mr.sabotageCount == 1 ? " SABOTAGEM" : " SABOTAGENS"));
            roundedRect(cx + 12, colY + colH - 46, colW - 24, 34, 10,
                        noSab ? hex(HEX_GREEN_DEEP) : hex(HEX_SPY_CHIP_BG),
                        noSab ? C_GREEN : C_SPY, 2);
            drawText(g_fontDisp800, sabTxt, 20, noSab ? hex(HEX_GREEN_TEXT) : hex(HEX_SPY_TEXT),
                     midX, colY + colH - 28, 1);
        }
    }
}
static RoleViewData makeRoleViewData(const game::Player& p, int seatIdx, int stage, double holdProgress) {
    using namespace game;
    RoleViewData rd;
    rd.stage = stage;
    rd.playerName = p.name;
    rd.seatNum = seatIdx + 1;
    rd.avatarIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (seatIdx % 10);
    rd.doneCount = std::max(0, g_game.revealCursor);
    rd.totalPlayers = std::max(5, int(g_game.players.size()));
    rd.holdProgress = holdProgress;

    auto meta = roleMeta(p.role);
    bool isSpy = (p.faction == Faction::Spy);
    rd.isRed = isSpy;
    rd.roleTitle = meta.name;
    rd.roleDesc = meta.summary;
    if (p.role == Role::Assassin) rd.roleIcon = "v16_crosshair";
    else if (p.role == Role::FalseCommander) rd.roleIcon = "v16_mask";
    else if (p.role == Role::DeepCover || p.role == Role::BlindSpy) rd.roleIcon = "v16_eye_off";
    else if (isSpy) rd.roleIcon = "v16_mask";
    else rd.roleIcon = "v16_shield";

    auto know = knowledgeFor(p, g_game.players);
    rd.knownTitle = know.headline.empty() ? (isSpy ? "ESPIÕES CONHECIDOS" : "INFORMAÇÃO SECRETA") : know.headline;
    if (know.known.empty()) {
        rd.knownNote = isSpy
            ? "Você é o Espião Cego: não conhece os outros Espiões, mas eles sabem quem você é."
            : "Você não conhece ninguém ainda. Observe a mesa e descubra quem está mentindo!";
    } else {
        rd.knownNote = isSpy
            ? "Seus aliados. Não se entreguem na mesa!"
            : "Convença a mesa sem revelar que você sabe.";
        for (const auto& k : know.known) {
            if (k.id >= 0 && k.id < int(g_game.players.size())) {
                const auto& kp = g_game.players[k.id];
                int kav = (kp.familyId >= 0 && kp.familyId < 18) ? g_customAvatar[kp.familyId] : (k.id % 10);
                rd.known.push_back({kp.name, k.id + 1, kav, k.label});
            }
        }
    }
    return rd;
}

static void drawRoleCardSecret(const game::Player& p, double /*shownAge*/, bool /*isPeek*/, double t) {
    int seatIdx = 0;
    for (int i = 0; i < int(g_game.players.size()); i++) {
        if (g_game.players[i].id == p.id) { seatIdx = i; break; }
    }
    renderRoleV16(makeRoleViewData(p, seatIdx, 2, 1.0), t);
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
        int stage = g_roleEyesGate ? 0 : (g_revealShown ? 2 : 1);
        renderRoleV16(makeRoleViewData(p, seat, stage, g_revealHold / 0.65), t);
        return;
    }

    if (ph == Phase::TeamProposal) {
        MissionConfig mc; currentMissionConfig(g_game, mc);
        auto& leader = g_game.players[g_game.leaderIndex];
        int n = int(g_game.players.size());
        ConvokeViewData cd;
        cd.teamSize = mc.teamSize;
        cd.selectedCount = int(g_game.proposedTeam.size());
        cd.focus = leader.isBot ? -1 : g_gridFocus;
        cd.leaderIsBot = leader.isBot;
        cd.leaderName = leader.name;
        cd.timerSec = (g_timerOption > 0) ? int(std::ceil(std::max(0.0, g_timerRem))) : 0;
        cd.timerPaused = g_timerPaused;
        int nextLdr = (n > 0) ? ((g_game.leaderIndex + 1) % n) : 0;
        for (int i = 0; i < n; i++) {
            const auto& p = g_game.players[i];
            ConvokePlayerV16 cp;
            cp.name = p.name;
            cp.seatNum = i + 1;
            cp.avatarIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 10);
            cp.isLeader = (i == g_game.leaderIndex);
            cp.isNextLeader = (i == nextLdr);
            cp.inTeam = (std::find(g_game.proposedTeam.begin(), g_game.proposedTeam.end(), i) != g_game.proposedTeam.end());
            for (int r = 0; r < 5; r++) {
                const auto& mr = g_game.missionResults[r];
                if (mr.completed) {
                    bool went = std::find(mr.teamIds.begin(), mr.teamIds.end(), i) != mr.teamIds.end();
                    cp.roundHist[r] = went ? (mr.outcome == Faction::Resistance ? 1 : 2) : 0;
                } else if (r == g_game.missionIndex) {
                    cp.roundHist[r] = cp.inTeam ? 3 : 4;
                } else {
                    cp.roundHist[r] = 0;
                }
            }
            cd.players.push_back(cp);
        }
        renderConvokeV16(cd, t, [](int x, int y, int w, int h, int idx) {
            addHit(x, y, w, h, HIT_GRID_CARD, idx);
        });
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
        drawImpactBanner(W / 2, 114, 960, 58, hex(0x16233A, 245), C_ACCENT, "VOTAÇÃO SECRETA", sub);

        // Cards VERTICAIS no meio + 2 botões PROTAGONISTAS GIGANTES (Y) APROVAR / (A) REJEITAR embaixo!
        drawPlayerGrid(-1, g_game.proposedTeam, C_RES, {}, 182, t, 1, activeSeat);

        int optY = 516, optH = 128, optW = 568;
        int lx = W / 2 - optW - 18, rx = W / 2 + 18;
        // Esquerda: (Y) APROVAR (Verde)
        roundedRectGrad(lx, optY, optW, optH, 20, hex(0x114E2F), hex(0x092918), C_GREEN, 3);
        drawGlyph(lx + 42, optY + optH / 2, "Y");
        drawText(g_fontDisp800, "APROVAR EQUIPE", 50, hex(0x86EFAC), lx + 92, optY + 46);
        drawText(g_fontUi700, "Aperte (Y) em segredo", 19, C_TEXT2, lx + 92, optY + 90);
        drawSpriteTinted("v16_check", lx + optW - 82, optY + 35, 58, 58, hex(0x7DE8AE));

        // Direita: (A) REJEITAR (Vermelho)
        roundedRectGrad(rx, optY, optW, optH, 20, hex(0x57131F), hex(0x300A11), C_SPY, 3);
        drawGlyph(rx + 42, optY + optH / 2, "A");
        drawText(g_fontDisp800, "REJEITAR EQUIPE", 50, hex(0xFF9AA3), rx + 92, optY + 46);
        drawText(g_fontUi700, "Aperte (A) em segredo", 19, C_TEXT2, rx + 92, optY + 90);
        drawSpriteTinted("v16_x", rx + optW - 82, optY + 35, 58, 58, hex(0xFF9AA3));

        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
        return;
    }

    if (ph == Phase::MissionExecution) {
        // v1.6: (Y) SUCESSO à esquerda, (A) SABOTAR à direita — 100% iguais para Resistência e Espiões, SEM cursor!
        bool liveMulti = (g_controlMode == 1 && g_vib.connectedCount() >= 2);
        int activeSeat = (!liveMulti && g_missionCursorUi < int(g_missionQueueUi.size())) ? g_missionQueueUi[g_missionCursorUi] : -1;
        int sealedCnt = 0;
        for (int c : g_game.missionCards) if (c >= 0) sealedCnt++;

        // Cabeçalho aberto sem faixa/caixa pesada (alinhado ao estilo de Convocação)
        std::string cntS = std::to_string(sealedCnt) + " DE " + std::to_string(g_game.missionQueue.size()) + " CARTAS SELADAS";
        drawImpactBanner(W / 2, 114, 960, 56, hex(UiTheme::HEX_PANEL_DARK, 244), C_ACCENT,
                         "EXECUÇÃO SECRETA DA MISSÃO", cntS);

        // Linha superior: cards proporcionais (drawAgentAvatarV16 — ZERO achatamento!) dos agentes na missão
        int qn = int(g_game.missionQueue.size());
        int gap = 18, cw = 188, ch = 210;
        int totalW = qn * cw + std::max(0, qn - 1) * gap;
        int sx = (W - totalW) / 2;
        int cyTop = 182;

        for (int i = 0; i < qn; i++) {
            int seat = g_game.missionQueue[i];
            const auto& p = g_game.players[seat];
            int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (seat % 10);
            bool submitted = (g_game.missionCards[i] >= 0);
            bool isTurn = (seat == activeSeat) || (liveMulti && !submitted && !p.isBot);
            int x = sx + i * (cw + gap);
            int y = cyTop + (isTurn ? -6 : 0);
            Uint8 alpha = (submitted || isTurn) ? 255 : 190;

            if (isTurn) focusGlow(x, y, cw, ch, 16, C_FOCUS, t);
            else roundedRect(x + 2, y + 8, cw, ch, 16, {0, 0, 0, 125}, {0, 0, 0, 0}, 0);

            Color bd = submitted ? C_GREEN : (isTurn ? C_FOCUS : C_BORDER);
            roundedRectGrad(x, y, cw, ch, 16, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), bd, 3, alpha);
            drawAgentAvatarV16(x + 3, y + 3, cw - 6, ch - 6, p.name, 0, alpha, false, avIdx,
                               submitted ? Color{47, 191, 113, 55} : Color{0, 0, 0, 0});

            // Degradê escuro na base para o NOME GIGANTE
            for (int gy = 0; gy < 92; gy += 4) {
                float k = float(gy) / 92.0f;
                setColor({5, 8, 14, Uint8(k * k * 245)});
                SDL_Rect st{x + 3, y + ch - 3 - 92 + gy, cw - 6, 4};
                SDL_RenderFillRect(g_ren, &st);
            }

            if (submitted) {
                roundedRect(x + 10, y + 10, cw - 20, 30, 8, hex(0x0A3D22, 245), C_GREEN, 2);
                drawText(g_fontUi800, "CARTA SELADA", 14, hex(UiTheme::HEX_GREEN_TEXT), x + cw / 2, y + 25, 1);
            } else if (isTurn) {
                roundedRect(x + 16, y + 10, cw - 32, 30, 8, C_AMBER, C_AMBER, 0);
                drawText(g_fontUi800, liveMulti ? "VOTE AGORA!" : "SUA VEZ!", 14, hex(0x241A02), x + cw / 2, y + 25, 1);
            }

            drawText(g_fontDisp800, p.name, 34, C_TEXT, x + cw / 2, y + ch - 42, 1);
            drawText(g_fontUi800, submitted ? "CONFIRMADO" : (isTurn ? "ESCOLHA ABAIXO" : "AGUARDANDO"),
                     14, submitted ? hex(UiTheme::HEX_GREEN_ICON) : (isTurn ? C_ACCENT : C_MUTED), x + cw / 2, y + ch - 16, 1);
        }

        // Cartas PROTAGONISTAS GIGANTES embaixo: (Y) SUCESSO e (A) SABOTAR — SEM cursor!
        int cardY = 404, cardH = 238, cardW = 556;
        int leftX = W / 2 - cardW - 22;
        int rightX = W / 2 + 22;

        roundedRectGrad(leftX, cardY, cardW, cardH, 20, hex(0x113B66), hex(0x091F38), C_RES, 3);
        roundedRect(leftX + 28, cardY + 52, 132, 132, 24, {46, 155, 255, 45}, C_RES, 2);
        drawSpriteTinted("v16_check", leftX + 52, cardY + 76, 84, 84, C_ACCENT);
        drawText(g_fontDisp800, "SUCESSO", 56, C_TEXT, leftX + 184, cardY + 72);
        drawText(g_fontUi700, "APOIAR A MISSÃO", 20, C_CMD, leftX + 184, cardY + 120);
        drawGlyph(leftX + 196, cardY + 174, "Y");
        drawText(g_fontUi700, "Enviar em segredo", 19, C_TEXT2, leftX + 236, cardY + 175);

        roundedRectGrad(rightX, cardY, cardW, cardH, 20, hex(0x52131E), hex(0x2E0A11), C_SPY, 3);
        roundedRect(rightX + 28, cardY + 52, 132, 132, 24, {224, 51, 63, 45}, C_SPY, 2);
        drawSpriteTinted("v16_x", rightX + 52, cardY + 76, 84, 84, hex(UiTheme::HEX_SPY_TEXT));
        drawText(g_fontDisp800, "SABOTAR", 56, C_TEXT, rightX + 184, cardY + 72);
        drawText(g_fontUi700, "FRACASSAR A MISSÃO", 20, hex(UiTheme::HEX_SPY_TEXT), rightX + 184, cardY + 120);
        drawGlyph(rightX + 196, cardY + 174, "A");
        drawText(g_fontUi700, "Enviar em segredo", 19, C_TEXT2, rightX + 236, cardY + 175);

        drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
        return;
    }

    if (ph == Phase::MissionReveal) {
        bool ok = g_game.missionRevealOutcome == Faction::Resistance;
        int n = int(g_game.missionRevealCards.size());
        const double kShuffleDur = 2.1;
        double elapsed = std::max(0.0, t - g_phaseStart);
        bool shuffling = elapsed < kShuffleDur;
        // Cartas BEM MAIORES (216x328) para máximo impacto a 3m da TV!
        const int cardWFull = (n <= 4) ? 224 : 204;
        const int cardH = 328;
        const int cardGap = (n <= 4) ? 26 : 18;
        int totalW = n * cardWFull + std::max(0, n - 1) * cardGap;
        int bx0 = (W - totalW) / 2;

        if (shuffling) {
            int sTick = int(elapsed / 0.42);
            if (sTick != g_shuffleLastSound) {
                g_shuffleLastSound = sTick;
                g_sfx.play(Sfx::Shuffle);
                g_vib.pulseAll(VibPattern::Click);
            }
            drawImpactBanner(W / 2, 122, 1020, 68, hex(UiTheme::HEX_PANEL, 245), C_ACCENT,
                             "EMBARALHANDO CARTAS EM SIGILO...",
                             "Ordem 100% misturada — ninguém sabe quem jogou qual carta!");
            double prog = elapsed / kShuffleDur;
            double spread = sin(prog * 3.14159265);
            for (int i = 0; i < n; i++) {
                double base = bx0 + i * (cardWFull + cardGap);
                double orbX = sin(elapsed * 12.5 + i * 2.1) * 260.0 * spread;
                double orbY = cos(elapsed * 9.5 + i * 2.4) * 44.0 * spread;
                int x = int(base * (1.0 - spread * 0.70) + (W / 2 - cardWFull / 2) * (spread * 0.70) + orbX);
                int y = 232 + int(orbY);
                roundedRect(x + 6, y + 12, cardWFull, cardH, 22, {0, 0, 0, 165}, {0, 0, 0, 0}, 0);
                roundedRectGrad(x, y, cardWFull, cardH, 22, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), C_ACCENT, 3);
                roundedRect(x + 14, y + 14, cardWFull - 28, cardH - 28, 14, hex(UiTheme::HEX_HEADER, 175), C_BORDER, 1);
                drawSpriteTinted("v16_shield", x + (cardWFull - 86) / 2, y + 82, 86, 86, C_ACCENT);
                drawText(g_fontDisp800, "CARTA", 32, C_TEXT, x + cardWFull / 2, y + 216, 1);
                drawText(g_fontUi800, "SELADA", 17, C_TEXT2, x + cardWFull / 2, y + 252, 1);
            }
            drawFooter({{"X", "Dossiê"}, {"-", "Pausar"}}, -1, t);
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
            int cardX = bx0 + (shown - 1) * (cardWFull + cardGap) + cardWFull / 2;
            g_fx.pulse(cardX, 386, isSuc ? C_RES : C_SPY, 180, 0.50);
            if (!isSuc) {
                g_sfx.play(Sfx::Sabotage);
                g_fx.shake(14.0, 0.36);
                g_vib.pulseAll(VibPattern::LongStrong);
            } else {
                g_sfx.play(Sfx::Success);
                g_vib.pulseAll(VibPattern::Short);
            }
        }
        Color banBg = shown >= n ? (ok ? hex(UiTheme::HEX_ROLE_BLUE_TOP, 248) : hex(UiTheme::HEX_ROLE_RED_TOP, 248))
                                 : hex(UiTheme::HEX_PANEL, 245);
        Color banBd = shown >= n ? (ok ? C_RES : C_SPY) : C_ACCENT;
        drawImpactBanner(W / 2, 122, 1080, 72, banBg, banBd,
                         "OPERAÇÃO " + std::to_string(g_game.missionIndex + 1) +
                         (shown >= n ? (ok ? " — CUMPRIDA COM SUCESSO!" : " — MISSÃO SABOTADA!") : " — REVELANDO CARTAS..."),
                         shown >= n ? (std::to_string(g_game.missionRevealSabotages) + (g_game.missionRevealSabotages == 1 ? " sabotagem" : " sabotagens") + " · Ordem embaralhada (ninguém sabe quem jogou o quê)")
                                    : "Aguarde cada carta virar na mesa");

        for (int i = 0; i < n; i++) {
            int cx = bx0 + i * (cardWFull + cardGap) + cardWFull / 2;
            bool success = g_game.missionRevealCards[i] == 1;
            double revealAt = i * 1.15 + ((i == n - 1 && n >= 2) ? 0.60 : 0.0);
            bool vis = i < shown;
            double flipAge = vis ? (post - revealAt) : 0.0;
            double scaleX = vis ? std::max(0.10, fabs(cos((1.0 - std::min(1.0, flipAge / 0.32)) * 1.5707963))) : 1.0;
            int cw = int(cardWFull * scaleX);
            int x = cx - cw / 2;
            int y = 228;
            roundedRect(x + 6, y + 12, cw, cardH, 22, {0, 0, 0, 165}, {0, 0, 0, 0}, 0);
            Color topC = vis ? (success ? hex(UiTheme::HEX_ROLE_BLUE_TOP) : hex(UiTheme::HEX_ROLE_RED_TOP))
                             : hex(UiTheme::HEX_CARD_TOP);
            Color botC = vis ? (success ? hex(UiTheme::HEX_ROLE_BLUE_BOT) : hex(UiTheme::HEX_ROLE_RED_BOT))
                             : hex(UiTheme::HEX_CARD_BOT);
            Color bdC  = vis ? (success ? C_RES : C_SPY) : C_BORDER;
            roundedRectGrad(x, y, cw, cardH, 22, topC, botC, bdC, 3);
            if (cw > 90) {
                int icoBox = std::min(124, cw - 36);
                Color icoFill = vis ? (success ? Color{46, 155, 255, 45} : Color{224, 51, 63, 48})
                                    : Color{20, 31, 48, 180};
                roundedRect(cx - icoBox / 2, y + 54, icoBox, icoBox, 24, icoFill, bdC, 2);
                int icoSz = std::min(78, icoBox - 28);
                drawSpriteTinted(vis ? (success ? "v16_check" : "v16_x") : "v16_shield",
                                 cx - icoSz / 2, y + 54 + (icoBox - icoSz) / 2, icoSz, icoSz,
                                 vis ? (success ? C_ACCENT : hex(UiTheme::HEX_SPY_TEXT)) : C_MUTED);
                if (cw > 136) {
                    drawText(g_fontDisp800, vis ? (success ? "SUCESSO" : "SABOTAGEM") : "CARTA SELADA",
                             vis ? 36 : 24,
                             vis ? C_TEXT : C_MUTED, cx, y + 230, 1);
                    drawText(g_fontUi800, vis ? (success ? "RESISTÊNCIA" : "ESPIÃO") : "AGUARDANDO",
                             16, vis ? (success ? C_CMD : hex(UiTheme::HEX_SPY_TEXT)) : C_MUTED, cx, y + 270, 1);
                }
            }
        }
        drawFooter({{"A", shown >= n ? "Continuar" : "Aguarde revelar..."}, {"X", "Dossiê"}, {"-", "Pausar"}}, shown >= n ? 0 : -1, t);
        return;
    }

    if (ph == Phase::Assassination) {
        if (t - g_lastHeartbeatAt >= 1.05) {
            g_lastHeartbeatAt = t;
            g_sfx.play(Sfx::Heartbeat);
            g_vib.pulseAll(VibPattern::Click);
        }
        auto& assassin = g_game.players[g_game.assassinId];
        drawImpactBanner(W / 2, 120, 1020, 62, hex(UiTheme::HEX_ROLE_RED_TOP, 245), C_SPY,
                         "TIRO FINAL DO ASSASSINO — 1 ÚNICA CHANCE",
                         assassin.isBot
                             ? (assassin.name + " (CPU) está mirando no Comandante...")
                             : (assassin.name + ", mire no Comandante com o D-Pad e aperte (A) para atirar!"));
        drawPlayerGrid(assassin.isBot ? -1 : g_gridFocus, {}, C_SPY, {g_game.assassinId}, 198, t, 0, -1, true);
        drawFooter({{"D-Pad", "Mirar alvo"}, {"A", "Atirar"}, {"X", "Dossiê"}, {"-", "Pausar"}}, 1, t);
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
        // Cabeçalho aberto de vitória (sem faixa pesada!)
        drawImpactBanner(W / 2, 114, 1208, 68,
                         blue ? hex(UiTheme::HEX_ROLE_BLUE_TOP, 245) : hex(UiTheme::HEX_ROLE_RED_TOP, 245),
                         blue ? C_RES : C_SPY,
                         blue ? "A RESISTÊNCIA VENCEU!" : "OS ESPIÕES VENCERAM!", why);

        // 3 Cards de Destaques da Partida com v16_trophy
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
            {"MAIS CONVOCADO", bestConv, std::to_string(convCount[bestConv]) + " missões", C_ACCENT},
            {"MAIS DESCONFIADO", bestRej, std::to_string(rejCount[bestRej]) + " rejeições", hex(UiTheme::HEX_SPY_TEXT)},
            {"MAIS CONFIANTE", bestApp, std::to_string(appCount[bestApp]) + " aprovações", hex(UiTheme::HEX_GREEN_ICON)},
        };
        const int tGap = 18, tW = (1208 - 2 * tGap) / 3, tH = 92, tY = 198;
        for (int k = 0; k < 3; k++) {
            int tx = 36 + k * (tW + tGap);
            const auto& tp = g_game.players[tr[k].pid];
            int avIdx = (tp.familyId >= 0 && tp.familyId < 18) ? g_customAvatar[tp.familyId] : (tr[k].pid % 10);
            roundedRectGrad(tx, tY, tW, tH, 16, hex(UiTheme::HEX_CARD_TOP), hex(UiTheme::HEX_CARD_BOT), C_BORDER, 2);
            drawAgentAvatarV16(tx + 12, tY + 12, 68, 68, tp.name, 0, 255, false, avIdx, {0, 0, 0, 0});
            drawSpriteTinted("v16_trophy", tx + tW - 44, tY + 14, 28, 28, tr[k].col);
            drawText(g_fontUi800, tr[k].title, 12, tr[k].col, tx + 92, tY + 22);
            drawText(g_fontDisp800, tp.name, 34, C_TEXT, tx + 92, tY + 49);
            drawText(g_fontUi700, tr[k].stat, 14, C_TEXT2, tx + 92, tY + 76);
        }

        // Revelação de todos os papéis em cards horizontais v1.6 limpos (foco total no NOME!)
        int cols = (n <= 6) ? 3 : ((n <= 8) ? 4 : 5);
        int gapX = 14, gapY = 14;
        int cw = (1208 - (cols - 1) * gapX) / cols;
        int ch = 160;
        int gridY = 304;
        for (int i = 0; i < n; i++) {
            int r = i / cols, col = i % cols;
            int rowCount = (r == 0) ? std::min(cols, n) : (n - cols);
            int rowW = rowCount * cw + std::max(0, rowCount - 1) * gapX;
            int startX = (W - rowW) / 2;
            int x = startX + col * (cw + gapX), y = gridY + r * (ch + gapY);
            auto& p = g_game.players[i];
            auto meta = roleMeta(p.role);
            bool spy = (p.faction == Faction::Spy);
            Color rc = spy ? C_SPY : C_RES;
            int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 10);

            roundedRectGrad(x, y, cw, ch, 16,
                            spy ? hex(UiTheme::HEX_ROLE_RED_TOP) : hex(UiTheme::HEX_ROLE_BLUE_TOP),
                            spy ? hex(UiTheme::HEX_ROLE_RED_BOT) : hex(UiTheme::HEX_ROLE_BLUE_BOT),
                            rc, 2);
            int avW = (n <= 6) ? 104 : ((n <= 8) ? 84 : 68);
            drawAgentAvatarV16(x + 10, y + 10, avW, ch - 20, p.name, i + 1, 255, false, avIdx,
                               spy ? UiTheme::GLAZE_ROLE_RED : UiTheme::GLAZE_ROLE_BLUE);

            int tx = x + avW + 20;
            int tw = cw - avW - 28;
            // Chip de facção
            roundedRect(tx, y + 14, std::min(tw, 134), 24, 6,
                        spy ? hex(UiTheme::HEX_SPY_CHIP_BG) : hex(UiTheme::HEX_RES_CHIP_BG), rc, 1);
            drawText(g_fontUi800, spy ? "TIME VERMELHO" : "TIME AZUL", 11,
                     spy ? hex(UiTheme::HEX_SPY_TEXT) : C_CMD, tx + std::min(tw, 134) / 2, y + 26, 1);

            int nameSz = (n <= 6) ? 44 : ((n <= 8) ? 36 : 30);
            std::string nm = p.name;
            while (nm.size() > 3 && textWidth(g_fontDisp800, nm, nameSz) > tw) nm.pop_back();
            drawText(g_fontDisp800, nm, nameSz, C_TEXT, tx, y + 74);
            drawText(g_fontUi800, meta.name, (n <= 6) ? 18 : 15,
                     spy ? hex(UiTheme::HEX_SPY_SOFT) : hex(UiTheme::HEX_BLUE_SOFT), tx, y + 122);
        }

        drawFooter({{"A", "Revanche"}, {"X", "Dossiê"}, {"B", "Voltar ao menu"}}, 0, t);
        return;
    }
    drawText(g_fontDisplay, "Preparando a mesa...", 34, C_TEXT, W / 2, 330, 1);
    drawFooter({{"-", "Pausar"}}, -1, t);
}

static void drawRoundBannerOverlay(double t) {
    if (t >= g_roundBannerUntil || g_roundBannerText.empty()) return;
    double rem = g_roundBannerUntil - t;
    double alpha = std::min(1.0, rem * 2.5);
    // Animação cinematográfica estilo LoL (faixa central imponente com degradê e brilho)
    setColor({4, 7, 12, Uint8(180 * alpha)});
    SDL_Rect veil{0, 0, W, H}; SDL_RenderFillRect(g_ren, &veil);

    int bh = 196, by = H / 2 - bh / 2;
    setColor({10, 18, 30, Uint8(245 * alpha)});
    SDL_Rect band{0, by, W, bh}; SDL_RenderFillRect(g_ren, &band);
    Color lineCol = (g_game.phase == game::Phase::Assassination ||
                     (g_game.phase == game::Phase::GameOver && g_game.winner == game::Faction::Spy))
                        ? C_SPY : C_ACCENT;
    lineCol.a = Uint8(255 * alpha);
    setColor(lineCol);
    SDL_Rect topL{0, by, W, 5}; SDL_RenderFillRect(g_ren, &topL);
    SDL_Rect botL{0, by + bh - 5, W, 5}; SDL_RenderFillRect(g_ren, &botL);

    Color tCol = C_TEXT; tCol.a = Uint8(255 * alpha);
    Color sCol = C_TEXT2; sCol.a = Uint8(255 * alpha);
    drawText(g_fontDisp800, g_roundBannerText, 68, tCol, W / 2, H / 2 - 20, 1);
    drawText(g_fontUi700, g_roundBannerSub, 24, sCol, W / 2, H / 2 + 44, 1);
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
    using namespace UiTheme;
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({4, 7, 11, 224}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);

    int px = 76, py = 74, pw = 1128, ph = 556;
    roundedRect(px + 4, py + 12, pw, ph, 22, {0, 0, 0, 170}, {0, 0, 0, 0}, 0);
    roundedRectGrad(px, py, pw, ph, 22, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), C_BORDER, 2);

    // Coluna esquerda: JOGO PAUSADO + 5 opções grandes (legível a 3m!)
    int lx = px + 36, lw = 504;
    drawText(g_fontDisp800, "JOGO PAUSADO", 48, C_TEXT, lx, py + 46);
    drawText(g_fontUi600, "Respire, confira o placar e volte para a mesa.", 18, C_TEXT2, lx, py + 86);

    struct PItem { const char* ico; const char* label; Color acc; bool danger; };
    PItem items[5] = {
        {"v16_play", "Continuar Partida", C_FOCUS, false},
        {"v16_eye", "Esqueci meu Papel", C_ACCENT, false},
        {"v16_dossier", "Dossiê / Regras & Config", C_CMD, false},
        {"v16_history", "Salvar e Ir ao Menu", C_AMBER, false},
        {"v16_exit", "Encerrar Partida", C_SPY, true},
    };
    for (int i = 0; i < 5; i++) {
        int iy = py + 122 + i * 80;
        bool f = (g_pauseFocus == i);
        if (f) focusGlow(lx, iy, lw, 66, 14, items[i].danger ? C_SPY : C_FOCUS);
        Color bg = f ? (items[i].danger ? hex(0x4F121C) : hex(0x1B304D)) : hex(HEX_ROW_BG);
        Color bd = f ? (items[i].danger ? C_SPY : C_FOCUS) : C_BORDER;
        roundedRect(lx, iy, lw, 66, 14, bg, bd, f ? 3 : 1);
        drawSpriteTinted(items[i].ico, lx + 20, iy + 18, 30, 30, items[i].danger ? hex(HEX_SPY_TEXT) : (f ? C_FOCUS : C_TEXT2));
        drawText(g_fontUi800, items[i].label, 22, items[i].danger ? hex(HEX_SPY_TEXT) : C_TEXT, lx + 64, iy + 34);
        addHit(lx, iy, lw, 66, HIT_PAUSE_ITEM, i);
    }

    // Separador vertical
    setColor(C_BORDER);
    SDL_Rect sep{px + 566, py + 32, 2, ph - 64}; SDL_RenderFillRect(g_ren, &sep);

    // Coluna direita: STATUS DA PARTIDA
    int rx = px + 596, rw = 496;
    drawText(g_fontDisp800, "STATUS DA PARTIDA", 28, C_ACCENT, rx, py + 46);

    // Placar Azul × Vermelho
    roundedRect(rx, py + 82, rw, 114, 16, hex(HEX_HEADER), C_BORDER, 1);
    drawSpriteTinted("v16_shield", rx + 26, py + 114, 48, 48, C_ACCENT);
    drawText(g_fontUi800, "RESISTÊNCIA", 15, C_CMD, rx + 88, py + 118);
    drawText(g_fontDisp800, std::to_string(g_game.resistanceScore), 48, C_TEXT, rx + 88, py + 158);
    drawText(g_fontDisp800, "×", 34, C_MUTED, rx + rw / 2, py + 140, 1);
    drawSpriteTinted("v16_mask", rx + rw - 74, py + 114, 48, 48, hex(HEX_SPY_TEXT));
    drawText(g_fontUi800, "ESPIÕES", 15, hex(HEX_SPY_TEXT), rx + rw - 88, py + 118, 2);
    drawText(g_fontDisp800, std::to_string(g_game.spyScore), 48, C_TEXT, rx + rw - 88, py + 158, 2);

    // Linhas de status ao vivo (fontes maiores!)
    int nP = std::max(5, int(g_game.players.size()));
    game::MissionConfig mc; game::currentMissionConfig(g_game, mc);
    std::string ldr = (g_game.leaderIndex >= 0 && g_game.leaderIndex < int(g_game.players.size()))
        ? g_game.players[g_game.leaderIndex].name : "-";
    std::string rulesStr = std::string(g_game.mode == game::Mode::Classic ? "Clássico" : "Completo") +
                           " · " + std::to_string(nP) + " agentes";
    std::pair<std::string, std::string> rows[4] = {
        {"Rodada atual", "Rodada " + std::to_string(std::min(5, g_game.missionIndex + 1)) + " · equipe de " + std::to_string(mc.teamSize)},
        {"Rejeições seguidas", std::to_string(g_game.consecutiveRejections) + " de 5"},
        {"Líder da rodada", ldr},
        {"Regras ativas", rulesStr}
    };
    for (int r = 0; r < 4; r++) {
        int ry = py + 214 + r * 62;
        roundedRect(rx, ry, rw, 52, 12, hex(HEX_ROW_BG), C_BORDER, 1);
        drawText(g_fontUi600, rows[r].first, 17, C_TEXT2, rx + 18, ry + 26);
        drawText(g_fontUi800, rows[r].second, 18, C_TEXT, rx + rw - 18, ry + 26, 2);
    }

    roundedRect(rx, py + 472, rw, 54, 14, hex(HEX_GREEN_DEEP), C_GREEN, 1);
    drawSpriteTinted("v16_check", rx + 18, py + 487, 24, 24, hex(HEX_GREEN_ICON));
    drawText(g_fontUi700, "Partida salva automaticamente no SD", 17, hex(HEX_GREEN_TEXT), rx + 52, py + 499);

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
                        else if (hb.kind == HIT_SETUP_ITEM) {
                            if (hb.arg >= 105 && hb.arg <= 110) { g_setupFocus = 0; adjustPlayerCountTo(hb.arg - 100); clickFeedback(Sfx::Confirm); }
                            else if (hb.arg >= 200 && hb.arg <= 202) {
                                int ci = hb.arg - 200;
                                g_setupFocus = 1 + ci;
                                g_controlMode = (ci == 0) ? 0 : (ci == 1 ? 2 : 1);
                                saveConfig(); clickFeedback(Sfx::Confirm);
                            } else if (hb.arg == 300 || hb.arg == 301) {
                                g_setupFocus = 4; g_voteStyle = (hb.arg == 300) ? 1 : 0;
                                saveConfig(); clickFeedback(Sfx::Confirm);
                            } else if (hb.arg >= 400 && hb.arg < 410) { g_setupFocus = hb.arg - 400; touchDown |= HidNpadButton_A; }
                            else if (hb.arg >= 600 && hb.arg <= 608) { g_setupFocus = hb.arg - 600; touchDown |= HidNpadButton_A; }
                            else { g_setupFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        }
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
            if (down & HidNpadButton_R) { g_setupTab = (g_setupTab + 1) % 3; g_setupFocus = (g_setupTab == 0) ? 1 : 0; clickFeedback(); }
            else if (down & HidNpadButton_L) { g_setupTab = (g_setupTab + 2) % 3; g_setupFocus = (g_setupTab == 0) ? 1 : 0; clickFeedback(); }
            else if (down & HidNpadButton_B) { clickFeedback(Sfx::Back); saveProfiles(); saveConfig(); setScreen(SCR_TITLE); }
            else if (down & HidNpadButton_Plus) {
                if (selectedCount() < 5 || selectedCount() > 10) { clickFeedback(Sfx::Back); toast("Escolha de 5 a 10 jogadores."); }
                else { clickFeedback(Sfx::Confirm); startNewMatch(); }
            } else if (g_setupTab == 0) {
                // Aba 0: 1 · COMO JOGAR (focus 0 = jogadores 5..10, 1..3 = 3 cards de controle, 4 = voto secreto/aberto)
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) {
                    if (g_setupFocus == 0) g_setupFocus = 1;
                    else if (g_setupFocus >= 1 && g_setupFocus <= 3) g_setupFocus = 4;
                    else g_setupFocus = 0;
                    clickFeedback();
                } else if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) {
                    if (g_setupFocus == 4) g_setupFocus = 1;
                    else if (g_setupFocus >= 1 && g_setupFocus <= 3) g_setupFocus = 0;
                    else g_setupFocus = 4;
                    clickFeedback();
                } else if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) {
                    if (g_setupFocus == 0) { adjustPlayerCountTo(selectedCount() - 1); clickFeedback(Sfx::Confirm); }
                    else if (g_setupFocus >= 1 && g_setupFocus <= 3) { g_setupFocus = 1 + ((g_setupFocus - 1 + 2) % 3); clickFeedback(); }
                    else if (g_setupFocus == 4) { g_voteStyle = 1; saveConfig(); clickFeedback(Sfx::Confirm); }
                } else if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) {
                    if (g_setupFocus == 0) { adjustPlayerCountTo(selectedCount() + 1); clickFeedback(Sfx::Confirm); }
                    else if (g_setupFocus >= 1 && g_setupFocus <= 3) { g_setupFocus = 1 + ((g_setupFocus - 1 + 1) % 3); clickFeedback(); }
                    else if (g_setupFocus == 4) { g_voteStyle = 0; saveConfig(); clickFeedback(Sfx::Confirm); }
                } else if (down & HidNpadButton_A) {
                    clickFeedback(Sfx::Confirm);
                    if (g_setupFocus == 0) adjustPlayerCountTo(selectedCount() >= 10 ? 5 : selectedCount() + 1);
                    else if (g_setupFocus >= 1 && g_setupFocus <= 3) {
                        int ci = g_setupFocus - 1;
                        g_controlMode = (ci == 0) ? 0 : (ci == 1 ? 2 : 1);
                        saveConfig();
                    } else if (g_setupFocus == 4) {
                        g_voteStyle = (g_voteStyle + 1) % 2;
                        saveConfig();
                    }
                }
            } else if (g_setupTab == 1) {
                // Aba 1: 2 · REGRAS (esq: 0=modo, 1=timer, 2=mediador, 3=avatar; dir: 4..9 = 6 papéis especiais)
                bool classic = (g_setupMode == Mode::Classic);
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) {
                    if (g_setupFocus < 4) g_setupFocus = (g_setupFocus + 1) % 4;
                    else g_setupFocus = 4 + ((g_setupFocus - 4 + 1) % 6);
                    clickFeedback();
                } else if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) {
                    if (g_setupFocus < 4) g_setupFocus = (g_setupFocus + 3) % 4;
                    else g_setupFocus = 4 + ((g_setupFocus - 4 + 5) % 6);
                    clickFeedback();
                } else if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) {
                    if (g_setupFocus == 0 && classic) { g_setupMode = Mode::Complete; saveProfiles(); clickFeedback(Sfx::Confirm); }
                    else if (g_setupFocus < 4 && !classic) { g_setupFocus = 4; clickFeedback(); }
                } else if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) {
                    if (g_setupFocus >= 4) { g_setupFocus = 0; clickFeedback(); }
                    else if (g_setupFocus == 0 && !classic) { g_setupMode = Mode::Classic; saveProfiles(); clickFeedback(Sfx::Confirm); }
                } else if (down & HidNpadButton_A) {
                    clickFeedback(Sfx::Confirm);
                    if (g_setupFocus == 0) {
                        g_setupMode = classic ? Mode::Complete : Mode::Classic;
                        saveProfiles();
                    } else if (g_setupFocus == 1) {
                        g_timerOption = (g_timerOption + 1) % 4;
                        g_timerRem = double(timerSecondsForOption(g_timerOption));
                        g_timerPaused = false;
                        saveConfig();
                    } else if (g_setupFocus == 2) {
                        g_mediatorMode = !g_mediatorMode;
                        saveConfig();
                    } else if (g_setupFocus == 3) {
                        g_avatarStyle = (g_avatarStyle + 1) % 2;
                        saveConfig();
                    } else if (g_setupFocus >= 4 && g_setupFocus <= 9) {
                        if (classic) toast("Ative o Modo Completo para usar papéis especiais.");
                        else if (g_setupFocus == 4 || g_setupFocus == 6) {
                            toast("Comandante e Assassino são fixos no Modo Completo.");
                        } else {
                            if (g_setupFocus == 5) g_setupOpts.bodyguard = !g_setupOpts.bodyguard;
                            else if (g_setupFocus == 7) g_setupOpts.falseCommander = !g_setupOpts.falseCommander;
                            else if (g_setupFocus == 8) g_setupOpts.deepCover = !g_setupOpts.deepCover;
                            else if (g_setupFocus == 9) g_setupOpts.blindSpy = !g_setupOpts.blindSpy;
                            auto rec = reconcileRoleOptions(selectedCount(), g_setupMode, g_setupOpts);
                            g_setupOpts = rec.options;
                            saveProfiles();
                            if (!rec.warnings.empty()) toast(rec.warnings[0], 5);
                        }
                    }
                }
            } else {
                // Aba 2: 3 · JOGADORES (cards 0..n-1 em grade balanceada)
                auto selIdx = selectedFamilyIndices();
                int n = std::max(5, std::min(10, int(selIdx.size())));
                if (g_setupFocus >= n) g_setupFocus = n - 1;
                int topCount = (n + 1) / 2;
                int prevF = g_setupFocus;
                if (down & (HidNpadButton_Right | HidNpadButton_StickLRight)) g_setupFocus = (g_setupFocus + 1) % n;
                if (down & (HidNpadButton_Left | HidNpadButton_StickLLeft)) g_setupFocus = (g_setupFocus + n - 1) % n;
                if (down & (HidNpadButton_Down | HidNpadButton_StickLDown)) {
                    if (g_setupFocus < topCount) g_setupFocus = std::min(n - 1, g_setupFocus + topCount);
                    else g_setupFocus = std::min(topCount - 1, g_setupFocus - topCount);
                }
                if (down & (HidNpadButton_Up | HidNpadButton_StickLUp)) {
                    if (g_setupFocus >= topCount) g_setupFocus = g_setupFocus - topCount;
                    else g_setupFocus = std::min(n - 1, g_setupFocus + topCount);
                }
                if (g_setupFocus != prevF) clickFeedback();

                int famIdx = (g_setupFocus < int(selIdx.size())) ? selIdx[g_setupFocus] : 0;
                if (down & HidNpadButton_A) {
                    std::string edited;
                    if (editNameWithSwkbd(playerDisplayName(famIdx), edited)) {
                        g_customNames[famIdx] = edited;
                        saveProfiles();
                        toast("Nome atualizado: " + edited, 3);
                    }
                } else if (down & HidNpadButton_X) {
                    g_botFlag[famIdx] = !g_botFlag[famIdx];
                    saveProfiles(); clickFeedback(Sfx::Confirm);
                } else if (down & HidNpadButton_Minus) {
                    g_customColor[famIdx] = (g_customColor[famIdx] + 1) % 10;
                    g_customAvatar[famIdx] = (g_customAvatar[famIdx] + 1) % 10;
                    saveProfiles(); clickFeedback(Sfx::Confirm);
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
                        if (g_roleEyesGate) {
                            if (down & HidNpadButton_A) {
                                clickFeedback(Sfx::Confirm);
                                g_roleEyesGate = false;
                                g_revealHold = 0.0;
                                g_revealHoldLocked = true;
                            }
                        } else if (!g_revealShown) {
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
                            g_roleEyesGate = true;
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
