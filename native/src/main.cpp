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
#include "rml_backend.h"
#include "rml_home.h"
#include "rml_app.h"
#include "ui_setup_flow.h"
#include "ui_pad_center.h"
#include "ui_agents_center.h"
#include "ui_setup.h"
#include "ui_role.h"
#include "ui_convoke.h"
#include "ui_grid.h"
#include "ui_dossier.h"
#include "version.h"
#include "diagnostics.h"
#include "vibration.h"

static const char* kVersion = APP_VERSION_STR; // fonte única: version.h
// Diagnostico local anonimo (diagnostics.h): so totais da sessao, arquivo
// no SD, nada enviado. Declarado cedo p/ save_io.h poder contar resultados.
static diag::Diag g_diag;
static const char* kDiagPath = "sdmc:/switch/the-resistance-diagnostico.txt";
static SoundEngine g_sfx;
static Vibration g_vib;

// Touch opcional no modo portátil (hit-test reverso, nunca fura segurar A)
enum HitKind {
    HIT_BLOCK = 0, HIT_TITLE_ITEM, HIT_RULES_TAB, HIT_CONFIG_ITEM,
    HIT_SETUP_ITEM, HIT_SETUP_TAB, HIT_SETUP_START, HIT_GRID_CARD, HIT_PAUSE_ITEM,
    HIT_MODAL_A, HIT_MODAL_B, HIT_BACK, HIT_ADVANCE, HIT_HISTORY,
    HIT_BOARD_Y, HIT_BOARD_A, HIT_BOARD_PLUS, HIT_BOARD_CURTAIN, HIT_BOARD_PAUSE,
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
// Heartbeat nao precisa sobreviver a queda de energia: fflush basta e nao
// arrisca a travadinha do fsync no SD a cada 5s no meio da partida.
static void logLineSoft(const char* s) {
    if (!g_log) return;
    fprintf(g_log, "[t=%.2fs] %s\n", elapsedSec(), s);
    fflush(g_log);
}
static double memUsedMiB() { return mallinfo().uordblks / 1048576.0; }
static double memTotalMiB() {
    u64 v = 0;
    if (R_SUCCEEDED(svcGetInfo(&v, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0)))
        return v / 1048576.0;
    return -1;
}
// Grava o diagnostico (checkpoint/saida). Amostra memoria/cache na hora.
static void diagWrite(const char* reason) {
    g_diag.memUsedMiB = memUsedMiB();
    g_diag.memTotalMiB = memTotalMiB();
    g_diag.textCacheEntries = long(g_textCache.size());
    g_diag.writeToFile(kDiagPath, reason);
}

// ---------- Standby / Sleep longo (3+ dias): hook oficial do Switch ----------
static std::atomic<bool> g_needSuspendSave{false};
static std::atomic<bool> g_needResumeSync{false};
static void onAppletHook(AppletHookType hook, void* /*param*/) {
    if (hook == AppletHookType_OnFocusState) {
        if (appletGetFocusState() != AppletFocusState_InFocus) g_needSuspendSave = true;
        else g_needResumeSync = true;
    } else if (hook == AppletHookType_OnResume || hook == AppletHookType_OnOperationMode) {
        g_needResumeSync = true;
    } else if (hook == AppletHookType_OnExitRequest) {
        g_needSuspendSave = true;
    }
}

// ---------- estado da UI ----------
enum Screen { SCR_TITLE, SCR_RULES, SCR_SETUP, SCR_GAME, SCR_NET, SCR_PADTEST, SCR_AGENTS };
static Screen g_screen = SCR_TITLE;
static Screen g_padCenterReturn = SCR_TITLE;
static bool g_padCenterFromPause = false;
static double g_screenChangeAt = -10.0;
static void setScreen(Screen s) {
    if (s != g_screen) g_transition.start(C_FOCUS);
    g_screen = s; g_screenChangeAt = elapsedSec();
}

static bool g_introActive = true;
static double g_introStart = 0.0;
static bool g_introSoundPlayed = false;

static bool g_tutorialOpen = false;
static int g_tutorialStep = 0;

static bool g_confirmOpen = false;
static int g_confirmAction = 0; // 1 = Encerrar partida, 2 = Apagar save, 3 = Sair do jogo
static std::string g_confirmTitle, g_confirmSub;
static double g_exitHold = 0.0; // segurar (+)+(−) 1,2s abre a confirmação de saída

static int g_titleFocus = 0;
static int g_savePlayerCount = 0;
static int g_saveRoundNum = 1;
static bool g_homeUpdatePopup = false;
static int g_homeUpdatePopupFocus = 1; // foco inicial em "Atualizar" (HOME_APROVADA.md)
static bool g_boardMode = false; // Switch como tabuleiro na mesa
static bool g_boardCurtain = false; static int g_boardCurtainSeat = -1;
static int g_rulesTab = 0;            // 0 regras, 1 papéis, 2 controles, 3 config
static int g_setupTab = 0;            // 0 modo TV/Tab, 1 qtd, 2 controles, 3 agentes, 4 regras
static int g_venueFocus = 0;          // 0 = TV, 1 = Tabuleiro
static int g_padFocusCard = 0;        // 0..2 na Central de Controles
static int g_agentsFocus = 0;         // 0..17 na Central de Agentes Fixos
static int g_setupTargetPlayers = 6;  // 5..10 escolhido no Passo 2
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

// ---------- CONTROLES: tradução por POSIÇÃO, não pela letra impressa ----------
// Ver docs/CONTROLES.md. Modos para o jogador: 1 = passa e joga
// (g_controlMode 0), 2 = duplas, um par vira dois Joy-Con deitados
// (g_controlMode 2), 3 = multi, um controle por pessoa (g_controlMode 1).
// Nos modos 2 e 3 cada slot Npad (0..7) é UMA pessoa; o estilo real do
// slot (hidGetNpadStyleSet) decide os botões:
//   Completo (Pro/par/portátil): aprovar Y, rejeitar/confirmar A,
//     dossiê X, voltar B, páginas L/R, pausa + ou −.
//   Joy-Con ESQUERDO deitado: aprovar ↑ (Up), rejeitar/confirmar ↓ (Down),
//     dossiê → (Right), voltar ← (Left), páginas LeftSL/LeftSR, pausa −.
//   Joy-Con DIREITO deitado: aprovar B, rejeitar/confirmar X,
//     dossiê Y, voltar A, páginas RightSL/RightSR, pausa +.
// É o mesmo desenho nas três pegadas: aprovar à esquerda, rejeitar à
// direita, dossiê em cima, voltar embaixo (posição no losango deitado).
enum class PadKind { None, Full, JoyLeft, JoyRight };
struct PadActions {
    bool approve = false;       // aprovar equipe / sucesso
    bool rejectConfirm = false; // rejeitar / sabotar / confirmar / segurar p/ revelar
    bool dossier = false;
    bool back = false;
    bool pause = false;
    bool pagePrev = false;
    bool pageNext = false;
};
static PadKind padKindForSlot(int slot) {
    if (slot < 0 || slot > 7) return PadKind::None;
    u32 set = hidGetNpadStyleSet(HidNpadIdType(slot));
    // Mesma prioridade de vibration.h: se o par reportar vários estilos,
    // o par completo vence; Joy-Con solto só reporta o seu lado.
    if (set & HidNpadStyleTag_NpadFullKey) return PadKind::Full;
    if (set & HidNpadStyleTag_NpadJoyDual) return PadKind::Full;
    if (set & HidNpadStyleTag_NpadJoyLeft) return PadKind::JoyLeft;
    if (set & HidNpadStyleTag_NpadJoyRight) return PadKind::JoyRight;
    if (set & HidNpadStyleTag_NpadHandheld) return PadKind::Full;
    // Slot 0 também é o portátil (pads[0] = No1 + Handheld).
    if (slot == 0 &&
        (hidGetNpadStyleSet(HidNpadIdType_Handheld) & HidNpadStyleTag_NpadHandheld))
        return PadKind::Full;
    return PadKind::None;
}
static bool padPresent(int slot) { return padKindForSlot(slot) != PadKind::None; }
static const char* padKindName(PadKind k) {
    switch (k) {
        case PadKind::Full: return "controle completo";
        case PadKind::JoyLeft: return "Joy-Con esquerdo deitado";
        case PadKind::JoyRight: return "Joy-Con direito deitado";
        default: return "sem controle";
    }
}
static PadActions translatePad(PadKind kind, u64 buttons) {
    PadActions a;
    switch (kind) {
        case PadKind::JoyLeft:
            a.approve = (buttons & HidNpadButton_Up) != 0;
            a.rejectConfirm = (buttons & HidNpadButton_Down) != 0;
            a.dossier = (buttons & HidNpadButton_Right) != 0;
            a.back = (buttons & HidNpadButton_Left) != 0;
            a.pause = (buttons & HidNpadButton_Minus) != 0;
            a.pagePrev = (buttons & HidNpadButton_LeftSL) != 0;
            a.pageNext = (buttons & HidNpadButton_LeftSR) != 0;
            break;
        case PadKind::JoyRight:
            a.approve = (buttons & HidNpadButton_B) != 0;
            a.rejectConfirm = (buttons & HidNpadButton_X) != 0;
            a.dossier = (buttons & HidNpadButton_Y) != 0;
            a.back = (buttons & HidNpadButton_A) != 0;
            a.pause = (buttons & HidNpadButton_Plus) != 0;
            a.pagePrev = (buttons & HidNpadButton_RightSL) != 0;
            a.pageNext = (buttons & HidNpadButton_RightSR) != 0;
            break;
        case PadKind::Full:
            a.approve = (buttons & HidNpadButton_Y) != 0;
            a.rejectConfirm = (buttons & HidNpadButton_A) != 0;
            a.dossier = (buttons & HidNpadButton_X) != 0;
            a.back = (buttons & HidNpadButton_B) != 0;
            a.pause = (buttons & (HidNpadButton_Plus | HidNpadButton_Minus)) != 0;
            a.pagePrev = (buttons & HidNpadButton_L) != 0;
            a.pageNext = (buttons & HidNpadButton_R) != 0;
            break;
        default:
            break;
    }
    return a;
}
static double g_timerRem = 0.0;
static bool g_timerPaused = false;
static int g_timerLastBeep = -1;
static int g_shuffleLastSound = -1;
static int g_roomVoteCountBeep = -1;
static bool g_roomVoteReady = false;
static bool g_updateModal = false, g_updateAnswered = false;
static bool g_checkingModal = false, g_upToDateModal = false, g_checkFailedModal = false;
static double g_checkingSince = 0.0; // v0.14.1: modal de verificacao tem prazo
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
        g_customAvatar[i] = i % 18;
    }
}
static std::string playerDisplayName(int famIdx) {
    if (famIdx >= 0 && famIdx < game::kFamilyRosterSize) return game::kFamilyRoster[famIdx];
    return "Agente";
}
static Color playerAccentColor(const game::Player& p) {
    int fi = p.familyId;
    if (fi >= 0 && fi < 18) return C_AVATAR[g_customColor[fi] % 10];
    return C_AVATAR[p.id % 10];
}
static std::string playerPortraitKey(const game::Player& p) {
    int fi = p.familyId;
    int idx = (fi >= 0 && fi < 18) ? fi : (p.id % 18);
    idx = ((idx % 18) + 18) % 18 + 1;
    return "agente_" + std::string(idx < 10 ? "0" : "") + std::to_string(idx);
}

// ---------- partida ----------
static std::mt19937 g_rng;
static game::GameState g_game;
static bool g_hasGame = false;
static bool g_hasSave = false;
static bool g_sel[18] = {1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0};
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
static double g_lastHeartbeatAt = 0.0;
static double g_padTestFlash[8] = {};
static std::string g_padTestLastBtn[8];
static Color g_padTestColor[8] = {C_TEXT2, C_TEXT2, C_TEXT2, C_TEXT2, C_TEXT2, C_TEXT2, C_TEXT2, C_TEXT2};

static bool g_nightActive = false; static int g_nightStep = 0;
static std::vector<game::NarrationStep> g_nightSteps;
static int g_gridFocus = 0;
static std::vector<int> g_voteQueue; static int g_voteCursor = 0; static bool g_voteCurtain = false;
static std::vector<int> g_missionQueueUi; static int g_missionCursorUi = 0; static bool g_missionCurtain = false;
static bool g_missionSwapped = false;
static int g_missionChoice = -1;
static int g_missionRevealLastShown = 0;
static bool g_historyOpen = false; static int g_historyPage = 0;
static double g_historyOpenedAt = 0.0; // p/ deslizar o dossiê da direita
static double g_sniperHold = 0.0;      // C2: segurar (A) 1,2s p/ atirar
static int g_sniperHoldTarget = -1;
static bool g_touchHeld = false;       // toque segurado no card do alvo
static int g_touchX = 0, g_touchY = 0;
static double g_botTimer = 0; static bool g_botActed = false;
static bool g_paused = false; static int g_pauseFocus = 0;
static double g_phaseStart = 0;

// ---------- estilo secreto TRAVADO na entrada da fase ----------
// Ao entrar em votação/execução, fotografamos: modo de controle, se é
// simultâneo ou sequencial (ou joinha na sala), e o estilo de cada slot.
// Desconectar/trocar a pegada no meio NUNCA muda o estilo nem revela
// voto/carta já dados (a tela só mostra VOTOU/CARTA SELADA). Quem ficou
// sem controle (cadeiras 9-10, slot vazio ou desconectado) vota na vez,
// em segredo, no controle principal — sem travar a partida.
static bool g_secretLocked = false;
static bool g_secretSimultaneous = false; // modos 2/3 com 2+ controles na entrada
static bool g_secretRoomVote = false;     // só modo 1 + "na sala" (joinha aberto)
static int g_secretControlMode = 0;
static PadKind g_secretPadKind[8] = {};
static bool g_secretPadPresent[8] = {};
static bool g_secretMainConsumed = false; // controle principal já votou neste frame
static void clearSecretLock() {
    g_secretLocked = false;
    g_secretSimultaneous = false;
    g_secretRoomVote = false;
    g_secretMainConsumed = false;
    for (int i = 0; i < 8; i++) { g_secretPadKind[i] = PadKind::None; g_secretPadPresent[i] = false; }
}
// Cadeira que deve usar o controle principal agora (-1 = nenhuma).
// Sequencial: a primeira pendente da fila. Simultâneo: a primeira pendente
// sem controle próprio utilizável (9-10, sem slot ou desconectou).
// A UI deve mostrar o nome desta cadeira como "sua vez no controle principal".
static int secretFallbackSeat() {
    using namespace game;
    if (!g_secretLocked || g_secretRoomVote) return -1;
    if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive) {
        for (int seat : g_voteQueue) {
            if (seat < 0 || seat >= int(g_game.players.size())) continue;
            if (g_game.players[seat].isBot || g_game.votes[seat] >= 0) continue;
            if (!g_secretSimultaneous) return seat;
            if (seat >= 8 || !g_secretPadPresent[seat] || !padPresent(seat)) return seat;
        }
    } else if (g_game.phase == Phase::MissionExecution) {
        for (int seat : g_missionQueueUi) {
            if (seat < 0 || seat >= int(g_game.players.size())) continue;
            if (g_game.players[seat].isBot) continue;
            auto it = std::find(g_game.missionQueue.begin(), g_game.missionQueue.end(), seat);
            if (it == g_game.missionQueue.end()) continue;
            if (g_game.missionCards[int(it - g_game.missionQueue.begin())] >= 0) continue;
            if (!g_secretSimultaneous) return seat;
            if (seat >= 8 || !g_secretPadPresent[seat] || !padPresent(seat)) return seat;
        }
    }
    return -1;
}
// A cadeira 0 (controle principal) ainda deve votar no próprio controle?
// Se sim, o mesmo aperto não pode valer também pela cadeira em fallback.
static bool secretMainSeatPending() {
    using namespace game;
    if (!g_secretSimultaneous || !g_secretPadPresent[0] ||
        g_game.players.empty() || g_game.players[0].isBot) return false;
    if (g_game.phase == Phase::TeamVote && !g_game.voteBannerActive)
        return g_game.votes[0] < 0;
    if (g_game.phase == Phase::MissionExecution) {
        auto it = std::find(g_game.missionQueue.begin(), g_game.missionQueue.end(), 0);
        return it != g_game.missionQueue.end() &&
               g_game.missionCards[int(it - g_game.missionQueue.begin())] < 0;
    }
    return false;
}

static const char* kSavePath = "sdmc:/switch/the-resistance/partida-salva.txt";
static const char* kConfigPath = "sdmc:/switch/the-resistance/configuracoes.txt";
static const char* kProfilesPath = "sdmc:/switch/the-resistance/primos-perfis.txt";
static const char* kStatsPath = "sdmc:/switch/the-resistance/placar-familia.txt";

#include "save_io.h"
static void clearSave() { remove(kSavePath); remove((std::string(kSavePath)+".bak").c_str()); remove((std::string(kSavePath)+".tmp").c_str()); g_hasSave = false; }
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
    clearSecretLock();
    g_statsRecordedForMatch = false;
    setScreen(SCR_GAME); g_phaseStart = elapsedSec();
    autoSave();
    logLine("partida: comecou jogadores=" + std::to_string(g_game.players.size()));
}
// Vibração NEUTRA ao revelar/rever papel: o mesmo pulso para todo mundo.
// Nada de código por facção (1/2/3 pulsos entregava o papel para quem
// estivesse perto, ou para quem pegasse o controle depois).
static void vibrateForPlayer(int seat, VibPattern p) {
    // Modos 2 e 3: cada cadeira tem o próprio slot (no modo 2, cada
    // Joy-Con deitado é um slot). Cadeira 9-10 não tem slot: sem vibração
    // própria (quem está no controle principal já recebe o retorno dele).
    if (g_controlMode > 0) { if (seat >= 0 && seat < 8) g_vib.pulse(seat, p); }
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

// ---------- HUD SUPERIOR AAA (estilo Foto2 / Foto3) ----------
#include "ui_scoreboard_screen.h"

// ---------- HOME (tudo em ui_home.h — piloto da modularização v0.9.7) ----------
// Aqui só ficam os atalhos que leem o estado global e chamam ui_home.h.
static std::string homeSaveDesc() {
    return ::homeSaveDesc(g_hasGame, g_game.missionIndex,
                          g_game.resistanceScore, g_game.spyScore,
                          int(g_game.players.size()));
}
static const std::vector<HomeCardSpec>& homeItems() {
    static std::vector<HomeCardSpec> cache;
    static bool cacheHasSave = false;
    static std::string cacheDesc;
    std::string desc = homeSaveDesc();
    if (cache.empty() || cacheHasSave != g_hasSave || cacheDesc != desc) {
        cache = ::homeItems(g_hasSave, desc);
        cacheHasSave = g_hasSave;
        cacheDesc = desc;
    }
    return cache;
}

#include "ui_intro.h"



static rml_bridge::Runtime g_rml;
static rml_app::App g_rmlApp;
static bool g_rmlQuitRequested = false;

static bool rmlPeekSaveFull(game::GameState& out) {
    std::string s;
    return (readFileCapped(kSavePath, s) && game::deserialize(s, out)) ||
           (readFileCapped((std::string(kSavePath) + ".bak").c_str(), s) && game::deserialize(s, out));
}

static bool rmlRenameAgentSwkbd(int agentIdx, std::string& inOutName) {
    SwkbdConfig kbd;
    if (R_FAILED(swkbdCreate(&kbd, 0))) return false;
    swkbdConfigMakePresetDefault(&kbd);
    swkbdConfigSetHeaderText(&kbd, "Nome do agente");
    swkbdConfigSetSubText(&kbd, "Escolha como este agente vai aparecer na mesa");
    swkbdConfigSetInitialText(&kbd, inOutName.c_str());
    swkbdConfigSetStringLenMax(&kbd, 20);
    char outBuf[64] = {0};
    Result rc = swkbdShow(&kbd, outBuf, sizeof(outBuf));
    swkbdClose(&kbd);
    if (R_FAILED(rc)) return false;
    std::string res = game::sanitizePlayerName(outBuf);
    if (!game::validPlayerName(res)) res = game::kFamilyRoster[agentIdx % 18];
    inOutName = res;
    return true;
}

static rml_app::InputFrame buildRmlInputFrame(PadState pads[8], u64 down, u64 held,
                                              PadKind mainKind, const PadActions& ma,
                                              const PadActions& maHeld) {
    rml_app::InputFrame in;
    in.up    = (down & HidNpadButton_StickLUp)    || (mainKind == PadKind::Full && (down & HidNpadButton_Up));
    in.down  = (down & HidNpadButton_StickLDown)  || (mainKind == PadKind::Full && (down & HidNpadButton_Down));
    in.left  = (down & HidNpadButton_StickLLeft)  || (mainKind == PadKind::Full && (down & HidNpadButton_Left));
    in.right = (down & HidNpadButton_StickLRight) || (mainKind == PadKind::Full && (down & HidNpadButton_Right));

    in.posRight = ma.rejectConfirm;
    in.posDown  = ma.back;
    in.posLeft  = ma.approve;
    in.posUp    = ma.dossier;
    in.btnL     = ma.pagePrev;
    in.btnR     = ma.pageNext;
    in.btnSL    = (down & (HidNpadButton_LeftSL | HidNpadButton_RightSL | HidNpadButton_L)) != 0;
    in.btnSR    = (down & (HidNpadButton_LeftSR | HidNpadButton_RightSR | HidNpadButton_R)) != 0;
    in.plus     = (down & HidNpadButton_Plus) != 0;
    in.minus    = (down & HidNpadButton_Minus) != 0;

    HidAnalogStickState st = padGetStickPos(&pads[0], 0);
    in.heldStick  = (std::abs(st.x) > 8000 || std::abs(st.y) > 8000);
    in.stickMoved = in.heldStick || ((down & (HidNpadButton_StickLUp | HidNpadButton_StickLDown |
                                              HidNpadButton_StickLLeft | HidNpadButton_StickLRight)) != 0);
    in.heldSL    = (held & (HidNpadButton_LeftSL | HidNpadButton_RightSL | HidNpadButton_L)) != 0;
    in.heldSR    = (held & (HidNpadButton_LeftSR | HidNpadButton_RightSR | HidNpadButton_R)) != 0;
    in.heldMinus = (held & HidNpadButton_Minus) != 0;
    in.heldPlus  = (held & HidNpadButton_Plus) != 0;
    in.heldUp    = maHeld.dossier;
    in.heldDown  = maHeld.back;
    in.heldLeft  = maHeld.approve;
    in.heldRight = maHeld.rejectConfirm;

    int cnt = 0;
    std::string summary;
    for (int i = 0; i < 8; i++) {
        PadKind k = padKindForSlot(i);
        if (k != PadKind::None) {
            cnt++;
            if (!summary.empty()) summary += " · ";
            summary += "C" + std::to_string(i + 1) + ": " + padKindName(k);
        }
        u64 sd = padGetButtonsDown(&pads[i]);
        if (sd) {
            PadActions pa = translatePad(k, sd);
            in.slotApprove[i] = pa.approve;
            in.slotReject[i]  = pa.rejectConfirm;
        }
    }
    in.connectedCount = std::max(1, cnt);
    in.connectedSummary = summary;
    return in;
}

static void drawTitle(double t) {
    if (g_rml.ok && g_rmlApp.home.loaded) {
        std::string verPill = std::string("v") + kVersion;
        int nPlayers = (g_hasGame && !g_game.players.empty())
            ? int(g_game.players.size())
            : (g_savePlayerCount >= 5 ? g_savePlayerCount : selectedCount());
        int roundNum = g_hasGame
            ? std::max(1, std::min(5, g_game.missionIndex + 1))
            : std::max(1, std::min(5, g_saveRoundNum));
        std::string savePlayersStr = std::to_string(nPlayers) + " jogadores";
        std::string saveRoundStr = "Rodada " + std::to_string(roundNum) + " de 5";
        g_rmlApp.home.setVisible(true);
        g_rmlApp.home.sync(g_hasSave, g_titleFocus, savePlayersStr, saveRoundStr,
                           verPill, g_homeUpdatePopup, g_homeUpdatePopupFocus);
        g_rml.render(g_ren);
        return;
    }
    std::string novaDesc = std::to_string(selectedCount()) + " jogadores · 5 a 10 na TV";
    renderHomeV16(t, g_titleFocus, g_hasSave, homeSaveDesc(), kVersion,
                  [](int bx, int by, int cw, int ch, int i) { addHit(bx, by, cw, ch, HIT_TITLE_ITEM, i); },
                  false, novaDesc);
}

#include "ui_rules.h"

#include "ui_net.h"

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

#include "ui_wrappers.h"

// ---------- PARTIDA AAA: Cards Verticais Full-Card + Dog Tag (Fotos 2, 4, 7, 8) ----------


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



#include "ui_prematch.h"
#include "ui_night.h"
#include "ui_role_screen.h"
#include "ui_convoke_screen.h"
#include "ui_vote_execution.h"
#include "ui_reveal.h"
#include "ui_sniper.h"
#include "ui_gameover.h"
#include "ui_board.h"

static void drawGame(double t) {
    using namespace game;
    if (g_boardMode) { drawBoardGame(t); return; }
    drawScoreBar(t);

    // Tela "Resumo da Sala" antes da 1ª carta (Item #40)
    if (g_preMatchSummary) { drawPreMatchSummary(t); return; }

    Phase ph = g_game.phase;
    if (g_nightActive) { drawNightNarration(t); return; }
    if (ph == Phase::RoleReveal) { drawRoleRevealPhase(t); return; }
    if (ph == Phase::TeamProposal) { drawTeamProposalPhase(t); return; }
    if (ph == Phase::TeamVote) { drawTeamVotePhase(t); return; }
    if (ph == Phase::MissionExecution) { drawMissionExecutionPhase(t); return; }
    if (ph == Phase::MissionReveal) { drawMissionRevealPhase(t); return; }
    if (ph == Phase::Assassination) { drawAssassinationPhase(t); return; }
    if (ph == Phase::GameOver) { drawGameOverPhase(t); return; }
    drawText(g_fontDisplay, "Preparando a mesa...", 34, C_TEXT, W / 2, 330, 1);
    drawFooter({{"-", "Pausar"}}, -1, t);
}

#include "ui_pause.h"




// ---------- modais de atualizacao (mantidos da 0.2.4 + Touch) ----------
#include "ui_update.h"
// ---------- fluxo da partida ----------
#include "game_flow.h"
// Votos simultâneos de TODOS os controles conectados (TeamVote + MissionExecution em Multi-Controle!)

int main(int argc, char* argv[]) {
    // v0.14.2 (padrao Sphaira): trava a saida forcada enquanto servicos
    // sobem; destrava so no fim do teardown, p/ nunca fechar no meio
    // de socket/SDL/escrita no SD.
    appletLockExit();
    AppletHookCookie appletHookCookie{};
    appletHook(&appletHookCookie, onAppletHook, nullptr);
    g_bootTick = armGetSystemTick();
    { uint32_t entropy[8] = {0};
      u64 t = armGetSystemTick();
      entropy[0] = u32(t); entropy[1] = u32(t >> 32);
      entropy[2] = u32(time(nullptr)); entropy[3] = u32(reinterpret_cast<uintptr_t>(&g_rng));
      entropy[4] = u32(reinterpret_cast<uintptr_t>(argv) >> 16);
      game::seedRngFromEntropy(g_rng, entropy, 8); }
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
        appletUnhook(&appletHookCookie);
        appletUnlockExit();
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
    if (contentLoadStored(g_content)) logLine("conteudo: versao " + std::to_string(g_content.versao) + " carregada do SD");
    applyContentColors();
    loadProfiles();
    loadFamilyStats();
    g_vib.init(g_rumble);
    if (SDL_Init(SDL_INIT_VIDEO) != 0) { logLine(std::string("SDL_Init FALHOU: ") + SDL_GetError()); appletUnhook(&appletHookCookie); appletUnlockExit(); return 1; }
    g_sfx.init();
    g_sfx.setVolumeLevel(g_volumeLevel);
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    AppletOperationMode opMode = appletGetOperationMode();
    bool isDocked = (opMode == AppletOperationMode_Console);
    int winW = isDocked ? 1920 : W;
    int winH = isDocked ? 1080 : H;
    g_renderScale = isDocked ? 1.5f : 1.0f; // refinado pela saida real abaixo
    SDL_Window* win = SDL_CreateWindow("The Resistance", 0, 0, winW, winH, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!win) { appletUnhook(&appletHookCookie); appletUnlockExit(); return 1; }
    g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED);
    if (!g_ren) g_ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!g_ren) { logLine(std::string("renderer FALHOU: ") + SDL_GetError()); appletUnhook(&appletHookCookie); appletUnlockExit(); return 1; }
    SDL_RenderSetIntegerScale(g_ren, SDL_FALSE);
    SDL_RenderSetLogicalSize(g_ren, W, H);
    {   // v0.12.0: escala a partir do tamanho REAL de saida (1920x1080 na
        // TV = 1.5; 1280x720 portatil = 1.0). Fontes/degrade/fundo nascem
        // nessa resolucao — nada e renderizado em 720p e esticado.
        int outW = 0, outH = 0;
        if (SDL_GetRendererOutputSize(g_ren, &outW, &outH) == 0 && outW > 0)
            g_renderScale = UiScale::scaleForOutput(outW, outH);
    }
    SDL_SetRenderDrawBlendMode(g_ren, SDL_BLENDMODE_BLEND);
    // Sem vsync (fallback raro), o loop giraria livre queimando CPU/bateria:
    // nesse caso o fim do frame espera ate ~16ms (mesmo ritmo de 60fps).
    SDL_RendererInfo renInfo{};
    bool hasVsync = SDL_GetRendererInfo(g_ren, &renInfo) == 0 &&
                    (renInfo.flags & SDL_RENDERER_PRESENTVSYNC) != 0;
    {   // sessao do diagnostico local anonimo (so totais; ver diagnostics.h)
        time_t nowT = time(nullptr);
        struct tm lt{}; localtime_r(&nowT, &lt);
        char dateBuf[32];
        snprintf(dateBuf, sizeof(dateBuf), "%04d-%02d-%02d %02d:%02d",
                 lt.tm_year + 1900, lt.tm_mon + 1, lt.tm_mday, lt.tm_hour, lt.tm_min);
        g_diag.begin(kVersion, dateBuf, (unsigned long long)nowT, isDocked);
    }
    drawBackdrop(); SDL_RenderPresent(g_ren);
    loadAllFonts();
    {
        bool rmlInitOk = g_rml.init(g_ren, g_romfsPrefix, elapsedSec, logLine);
        bool rmlAppOk = rmlInitOk && g_rmlApp.init(g_rml);
        if (rmlAppOk) {
            g_rmlApp.gameState      = &g_game;
            g_rmlApp.rng            = &g_rng;
            g_rmlApp.customNames    = g_customNames;
            g_rmlApp.controlModePtr = &g_controlMode;
            g_rmlApp.rumblePtr      = &g_rumble;
            g_rmlApp.volumePtr      = &g_volumeLevel;
            g_rmlApp.timerPtr       = &g_timerOption;
            g_rmlApp.voteStylePtr   = &g_voteStyle;
            g_rmlApp.cb.playClick       = []() { clickFeedback(Sfx::Move); };
            g_rmlApp.cb.playConfirm     = []() { clickFeedback(Sfx::Confirm); };
            g_rmlApp.cb.playBack        = []() { clickFeedback(Sfx::Back); };
            g_rmlApp.cb.playWin         = []() { g_sfx.play(Sfx::Success); };
            g_rmlApp.cb.playLose        = []() { g_sfx.play(Sfx::Sabotage); };
            g_rmlApp.cb.pulseAllNeutral = []() { g_vib.pulseAll(VibPattern::Neutral); };
            g_rmlApp.cb.saveMatch       = []() { g_hasGame = true; autoSave(); };
            g_rmlApp.cb.loadMatch       = []() -> bool { return loadSave(); };
            g_rmlApp.cb.deleteMatch     = []() { clearSave(); g_hasGame = false; };
            g_rmlApp.cb.saveSettings    = []() {
                g_vib.onToggleChanged(g_rumble);
                g_sfx.setVolumeLevel(g_volumeLevel);
                saveConfig();
            };
            g_rmlApp.cb.saveAgentNames  = []() { saveProfiles(); };
            g_rmlApp.cb.renameAgentSwkbd = rmlRenameAgentSwkbd;
            g_rmlApp.cb.peekSaveFull    = rmlPeekSaveFull;
            g_rmlApp.cb.triggerUpdateCheck = []() {
                g_updateAnswered = false;
                g_checkingModal = true;
                g_rmlApp.p1.updBadge = "Conferindo...";
                g_rmlApp.p1.updProgress = 18;
                g_rmlApp.p1.updProgText = "Procurando versão nova...";
                g_rmlApp.p1.updStatusDesc = "Conectando ao GitHub para conferir se existe uma versão mais recente.";
                updateCheckForce();
            };
            g_rmlApp.cb.triggerUpdateDownload = []() {
                if (updateDownloadStart(g_updateInfo, g_argv0)) {
                    g_downloading = true;
                    g_updateDone = false;
                    g_rmlApp.p1.updBadge = "Baixando...";
                    g_rmlApp.p1.updProgress = 5;
                    g_rmlApp.p1.updProgText = "Iniciando download...";
                    g_rmlApp.p1.updStatusDesc = "Baixando a atualização. Não feche o jogo até concluir.";
                } else {
                    g_rmlApp.p1.updBadge = "Falha";
                    g_rmlApp.p1.updProgress = 0;
                    g_rmlApp.p1.updProgText = "Não foi possível iniciar";
                    g_rmlApp.p1.updStatusDesc = "Não consegui começar o download agora. O jogo segue funcionando normalmente.";
                }
            };
            g_rmlApp.cb.quitToSwitchHome = []() { g_rmlQuitRequested = true; };
            g_rmlApp.syncFromEngineSettings();
            g_rmlApp.refreshSaveInfo();
            g_introActive = false; // Abre direto na Home aprovada
        }
        snprintf(buf, sizeof(buf), "rmlui: init=%d app=%d premul=%d dp=%.2f",
                 int(rmlInitOk), int(rmlAppOk),
                 (g_rml.renIf && g_rml.renIf->usesPremultipliedBlend()) ? 1 : 0,
                 double(g_rml.dpRatio));
        logLine(buf);
    }
    { int outW = 0, outH = 0; SDL_GetRendererOutputSize(g_ren, &outW, &outH);
      snprintf(buf, sizeof(buf), "saida real=%dx%d escala=%.2f", outW, outH, double(g_renderScale));
      logLine(buf); }
    snprintf(buf, sizeof(buf), "modo=%s (%dx%d) fontes saira800=%d barlow700=%d barlow500=%d",
             isDocked ? "DOCK" : "PORTATIL", winW, winH,
             int(g_fontDisp800.ok), int(g_fontUi700.ok), int(g_fontUi500.ok));
    logLine(buf);
    {
        if (peekSaveSummary(g_savePlayerCount, g_saveRoundNum)) {
            g_hasSave = true;
        } else {
            FILE* sf = fopen(kSavePath, "rb");
            if (sf) { g_hasSave = true; fclose(sf); }
        }
    }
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
    double lastDiagCheckpoint = elapsedSec();

    while (appletMainLoop() && running) {
        // Auto-save imediato se o Switch entrou em standby / perdeu foco
        if (g_needSuspendSave.exchange(false)) {
            g_vib.stopAll();
            g_revealHold = 0.0; g_sniperHold = 0.0; g_exitHold = 0.0; g_touchHeld = false;
            if (g_hasGame && g_game.phase != game::Phase::GameOver) autoSave();
            diagWrite("standby/suspenso");
        }
        // Troca dinâmica instantânea entre Dock (1920x1080 Full HD) e Portátil OLED (1280x720)
        AppletOperationMode curOp = appletGetOperationMode();
        if (curOp != opMode) {
            opMode = curOp;
            isDocked = (opMode == AppletOperationMode_Console);
            winW = isDocked ? 1920 : W;
            winH = isDocked ? 1080 : H;
            SDL_SetWindowSize(win, winW, winH);
            SDL_RenderSetIntegerScale(g_ren, SDL_FALSE);
            SDL_RenderSetLogicalSize(g_ren, W, H);
            {   // escala nova da saida real + caches de texto refeitos no
                // tamanho novo (fundo procedural se regenera sozinho pela
                // chave com escala). Estado da partida nao e tocado.
                int outW = 0, outH = 0;
                g_renderScale = (SDL_GetRendererOutputSize(g_ren, &outW, &outH) == 0 && outW > 0)
                    ? UiScale::scaleForOutput(outW, outH)
                    : (isDocked ? 1.5f : 1.0f);
            }
            g_rml.syncOutputSize(g_ren);
            clearTextCache();
            snprintf(buf, sizeof(buf), "troca modo=%s (%dx%d) escala=%.2f", isDocked ? "DOCK" : "PORTATIL", winW, winH, double(g_renderScale));
            logLine(buf);
            g_diag.modeChanged(isDocked);
        }
        const bool rmlAppActive = (g_rml.ok && g_rmlApp.loaded && !g_installing && !g_pendingModal);
        u64 touchDown = 0;
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_WINDOWEVENT && ev.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                SDL_RenderSetLogicalSize(g_ren, W, H);
                g_rml.syncOutputSize(g_ren);
            }
            else if (ev.type == SDL_FINGERUP) {
                g_touchHeld = false;
                if (rmlAppActive) g_rml.processTouchUp(int(ev.tfinger.x * W), int(ev.tfinger.y * H));
            }
            else if (ev.type == SDL_FINGERMOTION) {
                g_touchX = int(ev.tfinger.x * W); g_touchY = int(ev.tfinger.y * H);
                if (rmlAppActive) g_rml.processTouchMove(g_touchX, g_touchY);
            }
            else if (ev.type == SDL_FINGERDOWN) {
                int tx = int(ev.tfinger.x * W);
                int ty = int(ev.tfinger.y * H);
                if (rmlAppActive) {
                    g_rml.processTouchDown(tx, ty);
                    g_diag.button(diag::BTN_TOQUE);
                    continue;
                }
                for (int i = int(g_hits.size()) - 1; i >= 0; i--) {
                    const auto& hb = g_hits[i];
                    if (tx >= hb.x && tx <= hb.x + hb.w && ty >= hb.y && ty <= hb.y + hb.h) {
                        if (hb.kind == HIT_BLOCK) break;
                        if (hb.kind == HIT_TITLE_ITEM) { g_titleFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_RULES_TAB) { g_rulesTab = hb.arg; clickFeedback(Sfx::Move); }
                        else if (hb.kind == HIT_CONFIG_ITEM) { g_configFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_SETUP_ITEM) {
                            if (hb.arg == 700 || hb.arg == 701) {
                                g_venueFocus = hb.arg - 700;
                                touchDown |= HidNpadButton_A;
                            } else if (hb.arg >= 105 && hb.arg <= 110) {
                                g_setupTargetPlayers = hb.arg - 100;
                                adjustPlayerCountTo(g_setupTargetPlayers);
                                clickFeedback(Sfx::Confirm);
                            } else if (hb.arg >= 200 && hb.arg <= 202) {
                                int m = hb.arg - 200; // 0=passa, 1=multi, 2=duplas
                                g_controlMode = m;
                                g_padFocusCard = (m == 0) ? 0 : (m == 2 ? 1 : 2);
                                saveConfig(); clickFeedback(Sfx::Confirm);
                            } else if (hb.arg >= 400 && hb.arg < 418) {
                                g_agentsFocus = hb.arg - 400;
                                touchDown |= HidNpadButton_A;
                            } else if (hb.arg >= 600 && hb.arg <= 609) {
                                g_setupFocus = hb.arg - 600;
                                touchDown |= HidNpadButton_A;
                            } else { g_setupFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        }
                        else if (hb.kind == HIT_SETUP_TAB) { g_setupTab = hb.arg; g_setupFocus = 0; clickFeedback(Sfx::Move); }
                        else if (hb.kind == HIT_SETUP_START) { touchDown |= HidNpadButton_Plus; }
                        else if (hb.kind == HIT_GRID_CARD) {
                            g_gridFocus = hb.arg;
                            if (g_screen == SCR_GAME && g_game.phase == game::Phase::Assassination) {
                                g_touchHeld = true; g_touchX = tx; g_touchY = ty; // segurar p/ atirar
                            } else touchDown |= HidNpadButton_A;
                        }
                        else if (hb.kind == HIT_PAUSE_ITEM) { g_pauseFocus = hb.arg; touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_MODAL_A) { touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_MODAL_B) { touchDown |= HidNpadButton_B; }
                        else if (hb.kind == HIT_BACK) { touchDown |= HidNpadButton_B; }
                        else if (hb.kind == HIT_ADVANCE) { touchDown |= HidNpadButton_Plus; }
                        else if (hb.kind == HIT_HISTORY) { touchDown |= HidNpadButton_X; } // dossiê no completo
                        else if (hb.kind == HIT_BOARD_Y) { touchDown |= HidNpadButton_Y; }
                        else if (hb.kind == HIT_BOARD_A) { touchDown |= HidNpadButton_A; }
                        else if (hb.kind == HIT_BOARD_PLUS) { touchDown |= HidNpadButton_Plus; }
                        else if (hb.kind == HIT_BOARD_CURTAIN) { g_boardCurtain = false; clickFeedback(Sfx::Confirm); }
                        else if (hb.kind == HIT_BOARD_PAUSE) { touchDown |= HidNpadButton_Minus; }
                        break;
                    }
                }
            }
        }
        // Toque segurado (tiro final): mover o dedo para fora do alvo zera o anel.
        Uint32 frameStartMs = SDL_GetTicks();
        double nowSec = elapsedSec();
        double rawDt = std::max(0.0, nowSec - lastFrameSec);
        bool wokeFromSleep = (rawDt > 2.0) || g_needResumeSync.exchange(false);
        if (wokeFromSleep) {
            // Recuperação limpa após standby/sleep (mesmo depois de 3+ dias!):
            // desloca todos os carimbos de tempo pelo salto do sleep para nenhum
            // temporizador, modal, tela secreta ou watchdog disparar falso!
            double gap = (rawDt > 2.0) ? rawDt : 0.0;
            if (gap > 0.0) {
                g_phaseStart += gap;
                g_peekShownAt += gap;
                g_revealShownAt += gap;
                g_historyOpenedAt += gap;
                g_screenChangeAt += gap;
                if (g_installStart > 0.0) g_installStart += gap;
                if (g_checkingSince > 0.0) g_checkingSince += gap;
                if (g_updateDoneAt > 0.0) g_updateDoneAt += gap;
                if (g_roundBannerUntil > 0.0) g_roundBannerUntil += gap;
                if (g_toastUntil > 0.0) g_toastUntil += gap;
                g_introStart += gap;
                fpsWindowStart += gap;
                lastDiagCheckpoint += gap;
                lastHeartbeat += gap;
                g_scorePopAt += gap;
                for (int i = 0; i < 8; i++) if (g_padTestFlash[i] > 0.0) g_padTestFlash[i] += gap;
                g_rmlApp.shiftTimers(gap);
            }
            g_revealHold = 0.0; g_sniperHold = 0.0; g_exitHold = 0.0; g_touchHeld = false;
            g_vib.stopAll();
            invalidateClockCache();
            snprintf(buf, sizeof(buf), "standby: retomado apos %.1fs — timers e relogio sincronizados", gap);
            logLineSoft(buf);
        }
        double diagDt = wokeFromSleep ? 0.016 : rawDt;
        double dt = std::min(0.05, diagDt);
        lastFrameSec = nowSec;
        {   // diagnostico: so aritmetica, nenhum dado da partida
            int dScreen = g_introActive ? diag::SCR_ABERTURA
                : g_screen == SCR_TITLE ? diag::SCR_INICIO
                : g_screen == SCR_RULES ? diag::SCR_REGRAS
                : (g_screen == SCR_SETUP || g_screen == SCR_AGENTS) ? diag::SCR_PREPARACAO
                : g_screen == SCR_NET ? diag::SCR_REDE
                : g_screen == SCR_PADTEST ? diag::SCR_TESTE_CONTROLES
                : diag::SCR_PARTIDA;
            int dPhase = (g_screen == SCR_GAME && g_hasGame)
                ? int(g_game.phase) : diag::PH_NENHUMA;
            g_diag.frame(diagDt, dScreen, dPhase);
        }
        g_fx.update(dt);
        g_transition.update(dt);
        g_interstitial.update(dt);

        for (int i = 0; i < 8; i++) padUpdate(&pads[i]);
        g_vib.update();
        u64 down = padGetButtonsDown(&pad) | touchDown;
        u64 held = padGetButtons(&pad);
        if (down) g_clicks++;
        if (down) { // totais agregados; A/Y juntos de proposito (privacidade)
            if (down & (HidNpadButton_A | HidNpadButton_Y)) g_diag.button(diag::BTN_CONFIRMAR_AY);
            if (down & HidNpadButton_B) g_diag.button(diag::BTN_B);
            if (down & HidNpadButton_X) g_diag.button(diag::BTN_X);
            if (down & HidNpadButton_L) g_diag.button(diag::BTN_L);
            if (down & HidNpadButton_R) g_diag.button(diag::BTN_R);
            if (down & HidNpadButton_ZL) g_diag.button(diag::BTN_ZL);
            if (down & HidNpadButton_ZR) g_diag.button(diag::BTN_ZR);
            if (down & HidNpadButton_Plus) g_diag.button(diag::BTN_MAIS);
            if (down & HidNpadButton_Minus) g_diag.button(diag::BTN_MENOS);
            if (down & (HidNpadButton_Left | HidNpadButton_Right |
                        HidNpadButton_Up | HidNpadButton_Down)) g_diag.button(diag::BTN_DPAD);
            if (down & (HidNpadButton_StickL | HidNpadButton_StickR |
                        HidNpadButton_StickLLeft | HidNpadButton_StickLRight |
                        HidNpadButton_StickLUp | HidNpadButton_StickLDown |
                        HidNpadButton_StickRLeft | HidNpadButton_StickRRight |
                        HidNpadButton_StickRUp | HidNpadButton_StickRDown))
                g_diag.button(diag::BTN_ANALOGICO);
            if (touchDown) g_diag.button(diag::BTN_TOQUE);
        }
        using namespace game;

        // Ações do controle principal já traduzidas pela pegada dele
        // (toque na tela conta como controle completo). Ver CONTROLES.md.
        PadKind mainKind = padKindForSlot(0);
        g_footerPadSideways = (mainKind == PadKind::JoyLeft || mainKind == PadKind::JoyRight);
        PadActions ma = translatePad(mainKind, down & ~touchDown);
        {
            PadActions ta = translatePad(PadKind::Full, touchDown);
            ma.approve |= ta.approve; ma.rejectConfirm |= ta.rejectConfirm;
            ma.dossier |= ta.dossier; ma.back |= ta.back; ma.pause |= ta.pause;
            ma.pagePrev |= ta.pagePrev; ma.pageNext |= ta.pageNext;
        }
        PadActions maHeld = translatePad(mainKind, held);
        bool mainConfirm = ma.rejectConfirm; // A no completo, ↓ no esquerdo, X no direito
        if (g_interstitial.active()) {
            // Respiro entre momentos: confirmar/voltar pula; nada vaza p/ a fase.
            if (mainConfirm || ma.back || ma.approve) g_interstitial.skip();
            down = 0; touchDown = 0; mainConfirm = false;
            ma = PadActions{}; maHeld = PadActions{};
        }
        // Navegação de menu: D-Pad só no completo (deitado, direção é ação);
        // analógico sempre. SL/SR (ou L/R) trocam aba/página.
        bool navDown = (down & HidNpadButton_StickLDown) ||
                       (mainKind == PadKind::Full && (down & HidNpadButton_Down));
        bool navUp = (down & HidNpadButton_StickLUp) ||
                     (mainKind == PadKind::Full && (down & HidNpadButton_Up));
        bool navLeft = (down & HidNpadButton_StickLLeft) ||
                       (mainKind == PadKind::Full && (down & HidNpadButton_Left));
        bool navRight = (down & HidNpadButton_StickLRight) ||
                        (mainKind == PadKind::Full && (down & HidNpadButton_Right));
        bool secretShowing = (g_screen == SCR_GAME && g_game.phase == Phase::RoleReveal && g_revealShown) ||
                             g_peekStage == 3;
        // Sair a qualquer hora: segurar (+)+(−) por 1,2s (só onde os dois
        // existem: completo/par/portátil) abre a confirmação de saída.
        // Com segredo na tela, primeiro feche o segredo.
        if (!rmlAppActive && (held & HidNpadButton_Plus) && (held & HidNpadButton_Minus) &&
            !g_installing && !g_downloading && !g_confirmOpen && !secretShowing) {
            g_exitHold += dt;
            if (g_exitHold >= 1.2) {
                g_exitHold = 0.0;
                if (g_screen == SCR_GAME && g_hasGame) autoSave();
                g_confirmOpen = true; g_confirmAction = 3;
                g_confirmTitle = "SAIR DO JOGO?";
                g_confirmSub = "A partida salva fica no cartão SD. Você volta para a tela inicial do Switch.";
                clickFeedback(Sfx::Back);
            }
        } else g_exitHold = 0.0;

        if (!bootOkMarked && !g_installing && frames > 30) { updateBootOk(); bootOkMarked = true; }
        if (g_installing) {
            // sem entrada durante a instalacao
        } else if (g_pendingModal) {
            if (mainConfirm) {
                if (g_installTimedOut && !g_installDone) { g_pendingModal = false; g_installTimedOut = false; }
                else { diagWrite("atualizacao instalada — fechando limpo"); running = false; }
            }
        } else if (rmlAppActive) {
            rml_app::InputFrame rin = buildRmlInputFrame(pads, down, held, mainKind, ma, maHeld);
            g_rmlApp.update(rin, nowSec);
            g_hasGame = (g_rmlApp.layer == rml_app::Layer::Part2 && !g_game.players.empty() &&
                         g_game.phase != game::Phase::GameOver);
            if (g_rmlQuitRequested) {
                if (g_hasGame) autoSave();
                running = false;
            }
        } else if (g_introActive) {
            if (mainConfirm || ma.back || ma.pause) g_introActive = false;
        } else if (g_checkingModal) {
            if (ma.back) g_checkingModal = false;
        } else if (g_upToDateModal) {
            if (mainConfirm || ma.back) g_upToDateModal = false;
        } else if (g_checkFailedModal) {
            if (mainConfirm) {
                g_checkFailedModal = false; g_updateAnswered = false;
                g_checkingModal = true; updateCheckForce();
            } else if (ma.back) g_checkFailedModal = false;
        } else if (g_updateFailed) {
            if (mainConfirm) {
                g_updateFailed = false;
                if (updateDownloadStart(g_updateInfo, g_argv0)) { g_downloading = true; g_updateDone = false; }
                else { g_checkingModal = true; g_updateAnswered = false; updateCheckForce(); }
            } else if (ma.back) g_updateFailed = false;
        } else if (g_downloading) {
            if (g_updateDone) { if (mainConfirm) { diagWrite("atualizacao instalada — fechando limpo"); running = false; } }
            else if (ma.back) updateDownloadCancel();
        } else if (g_updateModal) {
            if (mainConfirm) {
                g_updateModal = false; g_updateAnswered = true;
                if (updateDownloadStart(g_updateInfo, g_argv0)) { g_downloading = true; g_updateDone = false; }
                else toast("Não consegui começar a atualização. O jogo segue normal.", 5);
            } else if (ma.back) { g_updateModal = false; g_updateAnswered = true; }
        } else if (g_confirmOpen) {
            if (ma.back) { clickFeedback(Sfx::Back); g_confirmOpen = false; }
            else if (mainConfirm) {
                clickFeedback(Sfx::Confirm);
                if (g_confirmAction == 1) {
                    clearSave(); g_hasGame = false; g_paused = false; g_preMatchSummary = false; clearSecretLock();
                    setScreen(SCR_TITLE); g_titleFocus = 0; toast("Partida encerrada.");
                } else if (g_confirmAction == 2) {
                    clearSave(); toast("Partida salva apagada.");
                } else if (g_confirmAction == 3) {
                    running = false; // sair do jogo (save já gravado)
                }
                g_confirmOpen = false;
            }
        } else if (g_tutorialOpen) {
            if (ma.back) { clickFeedback(Sfx::Back); g_tutorialOpen = false; }
            else if (mainConfirm) {
                clickFeedback(Sfx::Confirm);
                g_tutorialStep++;
                if (g_tutorialStep >= 3) { g_tutorialOpen = false; g_tutorialStep = 0; }
            }
        } else if (g_peekStage > 0) {
            int n = int(g_game.players.size());
            if (g_peekStage == 1) {
                if (navRight) { g_peekTarget = std::min(n - 1, g_peekTarget + 1); clickFeedback(); }
                if (navLeft) { g_peekTarget = std::max(0, g_peekTarget - 1); clickFeedback(); }
                if (navDown) { g_peekTarget = std::min(n - 1, g_peekTarget + 2); clickFeedback(); }
                if (navUp) { g_peekTarget = std::max(0, g_peekTarget - 2); clickFeedback(); }
                if (ma.back) { clickFeedback(Sfx::Back); g_peekStage = 0; }
                else if (mainConfirm) {
                    clickFeedback(Sfx::Confirm);
                    g_peekStage = 2; g_revealHold = 0.0; g_revealHoldLocked = true;
                }
            } else if (g_peekStage == 2) {
                bool ownPad = (g_controlMode > 0 && g_peekTarget >= 0 && g_peekTarget < 8 &&
                               padPresent(g_peekTarget));
                bool holding = ownPad
                    ? translatePad(padKindForSlot(g_peekTarget),
                                   padGetButtons(&pads[g_peekTarget])).rejectConfirm
                    : maHeld.rejectConfirm;
                if (ma.back) { clickFeedback(Sfx::Back); g_peekStage = 0; }
                else if (!holding) { g_revealHoldLocked = false; g_revealHold = 0.0; }
                else if (!g_revealHoldLocked) {
                    g_revealHold += dt;
                    if (g_revealHold >= 0.65) {
                        g_peekStage = 3; g_peekShownAt = nowSec;
                        g_revealHold = 0.0; g_revealHoldLocked = true;
                        g_sfx.play(Sfx::RevealCard);
                        vibrateForPlayer(g_peekTarget, VibPattern::Neutral);
                    }
                }
            } else if (g_peekStage == 3) {
                if (mainConfirm || ma.back || nowSec - g_peekShownAt >= 5.0) {
                    clickFeedback(Sfx::Confirm);
                    g_peekStage = 0; g_paused = false;
                }
            }
        } else if (g_historyOpen) {
            if (ma.back || ma.dossier) { clickFeedback(Sfx::Back); g_historyOpen = false; }
            else if (ma.pagePrev || (mainKind == PadKind::Full && (down & HidNpadButton_Left))) { g_historyPage = std::max(0, g_historyPage - 1); clickFeedback(); }
            else if (ma.pageNext || (mainKind == PadKind::Full && (down & HidNpadButton_Right))) { g_historyPage = std::min(4, g_historyPage + 1); clickFeedback(); }
        } else if (g_paused) {
            if ((down & HidNpadButton_StickLDown) ||
                (mainKind == PadKind::Full && (down & HidNpadButton_Down)) || ma.pageNext) { g_pauseFocus = (g_pauseFocus + 1) % 6; clickFeedback(); }
            if ((down & HidNpadButton_StickLUp) ||
                (mainKind == PadKind::Full && (down & HidNpadButton_Up)) || ma.pagePrev) { g_pauseFocus = (g_pauseFocus + 5) % 6; clickFeedback(); }
            if (ma.back || ma.pause) { clickFeedback(Sfx::Back); g_paused = false; }
            else if (mainConfirm) {
                clickFeedback(Sfx::Confirm);
                if (g_pauseFocus == 0) g_paused = false;
                else if (g_pauseFocus == 1) { g_peekStage = 1; g_peekTarget = 0; }
                else if (g_pauseFocus == 2) { g_paused = false; g_historyOpen = true; g_historyPage = std::min(4, g_game.missionIndex); g_historyOpenedAt = nowSec; }
                else if (g_pauseFocus == 3) {
                    // Abre Central de Controles SEM perder a partida!
                    g_paused = false;
                    g_padCenterReturn = SCR_GAME;
                    g_padCenterFromPause = true;
                    g_padFocusCard = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
                    setScreen(SCR_PADTEST);
                }
                else if (g_pauseFocus == 4) { autoSave(); g_paused = false; setScreen(SCR_TITLE); g_titleFocus = 0; }
                else {
                    g_confirmOpen = true; g_confirmAction = 1;
                    g_confirmTitle = "ENCERRAR PARTIDA?";
                    g_confirmSub = "A partida atual será apagada e você voltará ao menu inicial.";
                }
            }
        } else if (g_screen == SCR_PADTEST) {
            // Central de Controles ao vivo: detecta e traduz ações dos 8 controles!
            for (int i = 0; i < 8; i++) {
                u64 d = padGetButtonsDown(&pads[i]);
                if (d) {
                    g_padTestFlash[i] = nowSec;
                    PadKind k = padKindForSlot(i);
                    PadActions pa = translatePad(k, d);
                    if (pa.approve)            { g_padTestLastBtn[i] = "APROVAR (Y)";  g_padTestColor[i] = hex(UiTheme::HEX_ID_DOURADO); }
                    else if (pa.rejectConfirm) { g_padTestLastBtn[i] = "CONFIRMAR (A)"; g_padTestColor[i] = hex(UiTheme::HEX_ID_APROVADO); }
                    else if (pa.dossier)       { g_padTestLastBtn[i] = "DOSSIÊ (X)";   g_padTestColor[i] = hex(UiTheme::HEX_ID_VOTOU); }
                    else if (pa.back)          { g_padTestLastBtn[i] = "VOLTAR (B)";   g_padTestColor[i] = hex(UiTheme::HEX_ID_ALVO); }
                    else if (pa.pause)         { g_padTestLastBtn[i] = "PAUSA";        g_padTestColor[i] = hex(UiTheme::HEX_ID_SELECIONANDO); }
                    else if (pa.pagePrev)      { g_padTestLastBtn[i] = "ANTERIOR";     g_padTestColor[i] = hex(0xCBD5E1); }
                    else if (pa.pageNext)      { g_padTestLastBtn[i] = "PRÓXIMA";      g_padTestColor[i] = hex(0xCBD5E1); }
                    else                       { g_padTestLastBtn[i] = "DIRECIONAL";   g_padTestColor[i] = hex(0xCBD5E1); }
                    if (i > 0) { g_sfx.play(Sfx::Confirm); g_vib.pulse(i, VibPattern::Neutral); }
                }
            }
            if (navLeft)  { g_padFocusCard = (g_padFocusCard + 2) % 3; clickFeedback(); }
            if (navRight) { g_padFocusCard = (g_padFocusCard + 1) % 3; clickFeedback(); }
            if (mainConfirm) {
                const int mapMode[3] = {0, 2, 1};
                g_controlMode = mapMode[g_padFocusCard];
                saveConfig();
                clickFeedback(Sfx::Confirm);
                g_vib.pulseAll(VibPattern::Short);
                toast("Modo de controle salvo!", 3);
            } else if (ma.dossier) {
                g_sfx.play(Sfx::Convoke);
                g_vib.pulseAll(VibPattern::Short);
                toast("Teste de vibração enviado aos controles conectados!", 3);
            } else if (ma.back) {
                clickFeedback(Sfx::Back);
                saveConfig();
                Screen ret = g_padCenterReturn;
                bool fromP = g_padCenterFromPause;
                g_padCenterFromPause = false;
                setScreen(ret);
                if (fromP && ret == SCR_GAME) g_paused = true;
            }
        } else if (g_screen == SCR_AGENTS) {
            // Central de Agentes Fixos (18 agentes oficiais — grade 6×3, sem renomear/trocar foto!)
            if (navRight) { g_agentsFocus = (g_agentsFocus + 1) % 18; clickFeedback(); }
            if (navLeft)  { g_agentsFocus = (g_agentsFocus + 17) % 18; clickFeedback(); }
            if (navDown)  { g_agentsFocus = (g_agentsFocus + 6) % 18; clickFeedback(); }
            if (navUp)    { g_agentsFocus = (g_agentsFocus + 12) % 18; clickFeedback(); }
            if (mainConfirm) {
                if (g_sel[g_agentsFocus]) {
                    if (selectedCount() > 5) { g_sel[g_agentsFocus] = false; saveProfiles(); clickFeedback(Sfx::Back); }
                    else { clickFeedback(Sfx::Back); toast("Mínimo de 5 agentes na mesa.", 3); }
                } else {
                    if (selectedCount() < 10) { g_sel[g_agentsFocus] = true; saveProfiles(); clickFeedback(Sfx::Confirm); }
                    else { clickFeedback(Sfx::Back); toast("Máximo de 10 agentes na mesa. Tire alguém primeiro.", 3); }
                }
            } else if (ma.dossier) {
                g_botFlag[g_agentsFocus] = !g_botFlag[g_agentsFocus];
                saveProfiles(); clickFeedback(Sfx::Confirm);
            } else if (ma.back) {
                clickFeedback(Sfx::Back);
                saveProfiles();
                setScreen(SCR_TITLE);
            }
        } else if (g_screen == SCR_TITLE) {
            rml_home::ClickEvent rmlClick = (g_rml.ok && g_rmlApp.home.loaded)
                ? g_rmlApp.home.takeClick() : rml_home::ClickEvent::None;

            if (g_homeUpdatePopup) {
                if (navLeft || navUp)    { if (g_homeUpdatePopupFocus != 0) { g_homeUpdatePopupFocus = 0; clickFeedback(); } }
                if (navRight || navDown) { if (g_homeUpdatePopupFocus != 1) { g_homeUpdatePopupFocus = 1; clickFeedback(); } }
                if (ma.back || rmlClick == rml_home::ClickEvent::PopupCancel) {
                    clickFeedback(Sfx::Back);
                    g_homeUpdatePopup = false;
                } else if (rmlClick == rml_home::ClickEvent::PopupConfirm ||
                           (mainConfirm && g_homeUpdatePopupFocus == 1)) {
                    clickFeedback(Sfx::Confirm);
                    g_homeUpdatePopup = false;
                    g_updateAnswered = false;
                    g_checkingModal = true;
                    updateCheckForce();
                } else if (mainConfirm && g_homeUpdatePopupFocus == 0) {
                    clickFeedback(Sfx::Back);
                    g_homeUpdatePopup = false;
                }
            } else {
                HomeInput hin;
                hin.navLeft  = navLeft;
                hin.navRight = navRight;
                hin.navUp    = navUp;
                hin.navDown  = navDown;
                hin.navNext  = ma.pageNext;
                hin.navPrev  = ma.pagePrev;
                hin.zlZr = ((held & HidNpadButton_ZL) && (held & HidNpadButton_ZR) && (down & (HidNpadButton_ZL | HidNpadButton_ZR))) ||
                           (mainKind != PadKind::Full && maHeld.pagePrev && maHeld.pageNext && (ma.pagePrev || ma.pageNext));
                hin.x = ma.dossier;
                hin.plus = (mainKind == PadKind::Full) ? bool(down & HidNpadButton_Plus) : ma.pause;
                hin.minus = (mainKind == PadKind::Full) && (down & HidNpadButton_Minus);
                hin.b = ma.back;
                hin.a = mainConfirm;
                switch (rmlClick) {
                    case rml_home::ClickEvent::CardNew:
                        g_titleFocus = 0; hin.a = true;
                        break;
                    case rml_home::ClickEvent::CardContinue:
                        if (g_hasSave) { g_titleFocus = 1; hin.a = true; }
                        break;
                    case rml_home::ClickEvent::CardRules:
                        g_titleFocus = g_hasSave ? 2 : 1; hin.a = true;
                        break;
                    case rml_home::ClickEvent::CardSettings:
                        g_titleFocus = g_hasSave ? 3 : 2; hin.a = true;
                        break;
                    case rml_home::ClickEvent::CardUpdate:
                        g_titleFocus = g_hasSave ? 4 : 3; hin.a = true;
                        break;
                    case rml_home::ClickEvent::OpenFocused:
                        hin.a = true;
                        break;
                    case rml_home::ClickEvent::Quit:
                        hin.b = true;
                        break;
                    case rml_home::ClickEvent::PopupCancel:
                    case rml_home::ClickEvent::PopupConfirm:
                    case rml_home::ClickEvent::None:
                        break;
                }
                HomeDecision hd = homeHandleInput(g_titleFocus, homeItems(), hin);
                g_titleFocus = hd.focus;
                for (int i = 0; i < hd.navClicks; i++) clickFeedback();
                switch (hd.command) {
                    case HomeCommand::NoCommand: break;
                    case HomeCommand::OpenUpdatePopup:
                        clickFeedback(Sfx::Confirm);
                        if (g_rml.ok && g_rmlApp.home.loaded) {
                            g_homeUpdatePopup = true;
                            g_homeUpdatePopupFocus = 1; // foco inicial em "Atualizar"
                        } else {
                            g_updateAnswered = false;
                            g_checkingModal = true;
                            updateCheckForce();
                        }
                        break;
                    case HomeCommand::ForceUpdate:
                        clickFeedback(Sfx::Confirm);
                        g_updateAnswered = false;
                        g_checkingModal = true;
                        updateCheckForce();
                        break;
                    case HomeCommand::OpenTutorial:
                        clickFeedback(Sfx::Confirm); g_tutorialOpen = true; g_tutorialStep = 0;
                        break;
                    case HomeCommand::OpenSetup:
                        clickFeedback(Sfx::Confirm);
                        g_venueFocus = g_boardMode ? 1 : 0;
                        g_setupTargetPlayers = std::max(5, std::min(10, selectedCount()));
                        setScreen(SCR_SETUP); g_setupTab = 0; g_setupFocus = 0;
                        break;
                    case HomeCommand::OpenBoardSetup:
                        clickFeedback(Sfx::Confirm); g_boardMode = true; g_venueFocus = 1;
                        g_boardCurtain = false; g_boardCurtainSeat = -1;
                        g_setupTargetPlayers = std::max(5, std::min(10, selectedCount()));
                        setScreen(SCR_SETUP); g_setupTab = 1; g_setupFocus = 0;
                        break;
                    case HomeCommand::OpenPadCenter:
                        clickFeedback(Sfx::Confirm);
                        g_padCenterReturn = SCR_TITLE;
                        g_padCenterFromPause = false;
                        g_padFocusCard = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
                        setScreen(SCR_PADTEST);
                        break;
                    case HomeCommand::OpenAgentsCenter:
                        clickFeedback(Sfx::Confirm);
                        g_agentsFocus = 0;
                        setScreen(SCR_AGENTS);
                        break;
                    case HomeCommand::OpenNet:
                        clickFeedback(Sfx::Confirm); setScreen(SCR_NET);
                        break;
                    case HomeCommand::Quit:
                        clickFeedback(Sfx::Back);
                        g_confirmOpen = true; g_confirmAction = 3;
                        g_confirmTitle = "SAIR DO JOGO?";
                        g_confirmSub = "A partida salva fica no cartão SD. Você volta para a tela inicial do Switch.";
                        break;
                    case HomeCommand::OpenRules:
                        clickFeedback(Sfx::Confirm); setScreen(SCR_RULES); g_rulesTab = 0;
                        break;
                    case HomeCommand::OpenSettings:
                        clickFeedback(Sfx::Confirm); setScreen(SCR_RULES); g_rulesTab = 3; g_configFocus = 0;
                        break;
                    case HomeCommand::ContinueSave:
                        clickFeedback(Sfx::Confirm);
                        if (loadSave()) { setScreen(SCR_GAME); g_revealShown = false; g_nightActive = false; enterPhase(); }
                        else { toast("A partida salva não abriu e foi guardada. Comece uma nova."); }
                        break;
                }
            }
        } else if (g_screen == SCR_RULES) {
            if (ma.pageNext) { g_rulesTab = (g_rulesTab + 1) % 4; clickFeedback(); }
            if (ma.pagePrev) { g_rulesTab = (g_rulesTab + 3) % 4; clickFeedback(); }
            if (ma.back) {
                clickFeedback(Sfx::Back);
                setScreen(g_hasGame && g_game.phase != Phase::GameOver ? SCR_GAME : SCR_TITLE);
            }
            if (g_rulesTab == 3) {
                if (navDown) { g_configFocus = (g_configFocus + 1) % 9; clickFeedback(); }
                if (navUp) { g_configFocus = (g_configFocus + 8) % 9; clickFeedback(); }
                if (mainConfirm) {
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
                    else if (g_configFocus == 7) {
                        g_padCenterReturn = SCR_RULES; g_padCenterFromPause = false;
                        g_padFocusCard = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
                        setScreen(SCR_PADTEST);
                    }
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
            // Fluxo de 5 passos com (B) voltando passo a passo limpo:
            // 0 = TV ou Tabuleiro -> 1 = Quantas Pessoas -> 2 = Central de Controles ->
            // 3 = Central de Agentes (18 fixos) -> 4 = Regras & Papéis -> Confira a Mesa!
            if (ma.back) {
                clickFeedback(Sfx::Back);
                saveProfiles(); saveConfig();
                if (g_setupTab > 0) {
                    g_setupTab--;
                    g_setupFocus = 0;
                    if (g_setupTab == 2) g_padFocusCard = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
                } else {
                    setScreen(SCR_TITLE);
                }
            } else if (ma.pageNext && g_setupTab < 4) {
                g_setupTab++; g_setupFocus = 0;
                if (g_setupTab == 2) g_padFocusCard = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
                clickFeedback();
            } else if (ma.pagePrev && g_setupTab > 0) {
                g_setupTab--; g_setupFocus = 0;
                if (g_setupTab == 2) g_padFocusCard = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
                clickFeedback();
            } else if (g_setupTab == 0) {
                // Passo 1: TV ou Modo Tabuleiro
                if (navLeft || navRight) { g_venueFocus = 1 - g_venueFocus; clickFeedback(); }
                else if (mainConfirm || (mainKind == PadKind::Full && (down & HidNpadButton_Plus))) {
                    g_boardMode = (g_venueFocus == 1);
                    g_boardCurtain = false; g_boardCurtainSeat = -1;
                    g_setupTargetPlayers = std::max(5, std::min(10, selectedCount()));
                    g_setupTab = 1;
                    clickFeedback(Sfx::Confirm);
                }
            } else if (g_setupTab == 1) {
                // Passo 2: Quantas Pessoas (5 a 10)
                if (navLeft)  { g_setupTargetPlayers = std::max(5, selectedCount() - 1); adjustPlayerCountTo(g_setupTargetPlayers); clickFeedback(); }
                if (navRight) { g_setupTargetPlayers = std::min(10, selectedCount() + 1); adjustPlayerCountTo(g_setupTargetPlayers); clickFeedback(); }
                if (mainConfirm || (mainKind == PadKind::Full && (down & HidNpadButton_Plus))) {
                    g_setupTargetPlayers = std::max(5, std::min(10, selectedCount()));
                    g_padFocusCard = (g_controlMode == 0) ? 0 : (g_controlMode == 2 ? 1 : 2);
                    g_setupTab = 2;
                    clickFeedback(Sfx::Confirm);
                }
            } else if (g_setupTab == 2) {
                // Passo 3: Central de Controles (teste ao vivo + escolha do modo)
                for (int i = 0; i < 8; i++) {
                    u64 d = padGetButtonsDown(&pads[i]);
                    if (d) {
                        g_padTestFlash[i] = nowSec;
                        PadKind k = padKindForSlot(i);
                        PadActions pa = translatePad(k, d);
                        if (pa.approve)            { g_padTestLastBtn[i] = "APROVAR (Y)";  g_padTestColor[i] = hex(UiTheme::HEX_ID_DOURADO); }
                        else if (pa.rejectConfirm) { g_padTestLastBtn[i] = "CONFIRMAR (A)"; g_padTestColor[i] = hex(UiTheme::HEX_ID_APROVADO); }
                        else if (pa.dossier)       { g_padTestLastBtn[i] = "DOSSIÊ (X)";   g_padTestColor[i] = hex(UiTheme::HEX_ID_VOTOU); }
                        else if (pa.back)          { g_padTestLastBtn[i] = "VOLTAR (B)";   g_padTestColor[i] = hex(UiTheme::HEX_ID_ALVO); }
                        else                       { g_padTestLastBtn[i] = "PRONTO";       g_padTestColor[i] = hex(0xCBD5E1); }
                        if (i > 0) { g_sfx.play(Sfx::Confirm); g_vib.pulse(i, VibPattern::Neutral); }
                    }
                }
                if (navLeft)  { g_padFocusCard = (g_padFocusCard + 2) % 3; clickFeedback(); }
                if (navRight) { g_padFocusCard = (g_padFocusCard + 1) % 3; clickFeedback(); }
                if (ma.dossier) { g_sfx.play(Sfx::Convoke); g_vib.pulseAll(VibPattern::Short); toast("Vibração enviada!", 2); }
                else if (mainConfirm || (mainKind == PadKind::Full && (down & HidNpadButton_Plus))) {
                    const int mapMode[3] = {0, 2, 1};
                    g_controlMode = mapMode[g_padFocusCard];
                    saveConfig();
                    g_agentsFocus = 0;
                    g_setupTab = 3;
                    clickFeedback(Sfx::Confirm);
                }
            } else if (g_setupTab == 3) {
                // Passo 4: Central de Agentes (18 fixos — sem renomear/trocar foto!)
                if (navRight) { g_agentsFocus = (g_agentsFocus + 1) % 18; clickFeedback(); }
                if (navLeft)  { g_agentsFocus = (g_agentsFocus + 17) % 18; clickFeedback(); }
                if (navDown)  { g_agentsFocus = (g_agentsFocus + 6) % 18; clickFeedback(); }
                if (navUp)    { g_agentsFocus = (g_agentsFocus + 12) % 18; clickFeedback(); }
                if (mainConfirm) {
                    if (g_sel[g_agentsFocus]) {
                        g_sel[g_agentsFocus] = false; saveProfiles(); clickFeedback(Sfx::Back);
                    } else if (selectedCount() < 10) {
                        g_sel[g_agentsFocus] = true; saveProfiles(); clickFeedback(Sfx::Confirm);
                    } else {
                        clickFeedback(Sfx::Back); toast("Máximo de 10 agentes. Tire alguém primeiro.", 3);
                    }
                } else if (ma.dossier) {
                    g_botFlag[g_agentsFocus] = !g_botFlag[g_agentsFocus];
                    saveProfiles(); clickFeedback(Sfx::Confirm);
                } else if ((mainKind == PadKind::Full && (down & HidNpadButton_Plus)) ||
                           (mainKind != PadKind::Full && ma.pause)) {
                    int cnt = selectedCount();
                    if (cnt < 5 || cnt > 10) {
                        clickFeedback(Sfx::Back); toast("Escolha entre 5 e 10 agentes para continuar.", 3);
                    } else {
                        auto rec = reconcileRoleOptions(cnt, g_setupMode, g_setupOpts);
                        g_setupOpts = rec.options;
                        saveProfiles();
                        g_setupTab = 4; g_setupFocus = 0;
                        clickFeedback(Sfx::Confirm);
                    }
                }
            } else {
                // Passo 5 (g_setupTab == 4): Regras & Papéis (esq: 0=modo, 1=voto, 2=timer, 3=mediador; dir: 4..9 = 6 papéis)
                bool classic = (g_setupMode == Mode::Classic);
                if ((mainKind == PadKind::Full && (down & HidNpadButton_Plus)) ||
                    (mainKind != PadKind::Full && ma.pause)) {
                    if (selectedCount() < 5 || selectedCount() > 10) { clickFeedback(Sfx::Back); toast("Escolha de 5 a 10 agentes."); }
                    else { clickFeedback(Sfx::Confirm); startNewMatch(); }
                } else if (navDown) {
                    if (g_setupFocus < 4) g_setupFocus = (g_setupFocus + 1) % 4;
                    else g_setupFocus = 4 + ((g_setupFocus - 4 + 1) % 6);
                    clickFeedback();
                } else if (navUp) {
                    if (g_setupFocus < 4) g_setupFocus = (g_setupFocus + 3) % 4;
                    else g_setupFocus = 4 + ((g_setupFocus - 4 + 5) % 6);
                    clickFeedback();
                } else if (navRight) {
                    if (g_setupFocus == 0 && classic) { g_setupMode = Mode::Complete; saveProfiles(); clickFeedback(Sfx::Confirm); }
                    else if (g_setupFocus < 4 && !classic) { g_setupFocus = 4; clickFeedback(); }
                } else if (navLeft) {
                    if (g_setupFocus >= 4) { g_setupFocus = 0; clickFeedback(); }
                    else if (g_setupFocus == 0 && !classic) { g_setupMode = Mode::Classic; saveProfiles(); clickFeedback(Sfx::Confirm); }
                } else if (mainConfirm) {
                    clickFeedback(Sfx::Confirm);
                    if (g_setupFocus == 0) {
                        g_setupMode = classic ? Mode::Complete : Mode::Classic;
                        saveProfiles();
                    } else if (g_setupFocus == 1) {
                        g_voteStyle = (g_voteStyle + 1) % 2;
                        saveConfig();
                    } else if (g_setupFocus == 2) {
                        g_timerOption = (g_timerOption + 1) % 4;
                        g_timerRem = double(timerSecondsForOption(g_timerOption));
                        g_timerPaused = false;
                        saveConfig();
                    } else if (g_setupFocus == 3) {
                        g_mediatorMode = !g_mediatorMode;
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
            }
        } else if (g_screen == SCR_NET) {
            if (mainConfirm) {
                clickFeedback(Sfx::Confirm);
                g_updateAnswered = false; g_checkingModal = true; updateCheckForce();
            } else if (ma.back) { clickFeedback(Sfx::Back); setScreen(SCR_TITLE); }
        } else if (g_screen == SCR_GAME) {
            if (g_preMatchSummary) {
                if (mainConfirm) { clickFeedback(Sfx::Confirm); g_preMatchSummary = false; g_revealHold = 0.0; g_revealHoldLocked = true; }
                else if (ma.back) { clickFeedback(Sfx::Back); g_preMatchSummary = false; g_setupTab = 4; g_setupFocus = 0; setScreen(SCR_SETUP); }
            } else {
                bool secretOpen = (g_game.phase == Phase::RoleReveal && g_revealShown);
                // Pausa: (+) ou (−), o que a pegada tiver, de qualquer
                // controle nos modos 2/3. Exceção: no completo, (+) confirma
                // a equipe/votos na proposta e no joinha — aí pausa é (−).
                bool plusConfirms = (g_game.phase == Phase::TeamProposal) ||
                                    (g_game.phase == Phase::TeamVote && g_secretRoomVote && g_roomVoteReady);
                bool pausePressed = (mainKind == PadKind::Full && plusConfirms)
                    ? bool(down & HidNpadButton_Minus) : ma.pause;
                if (!pausePressed && g_controlMode > 0) {
                    for (int i = 1; i < 8 && !pausePressed; i++)
                        pausePressed = translatePad(padKindForSlot(i),
                                                    padGetButtonsDown(&pads[i])).pause;
                }
                // Dossiê pelo botão da posição (X / → / Y), exceto onde ele
                // já tem outro papel: proposta no Joy-Con deitado (confirmar equipe),
                // joinha (confirmar votos) e tiro deitado (grade).
                bool dossierPressed = ma.dossier && !secretOpen && !g_nightActive &&
                    g_game.phase != Phase::RoleReveal &&
                    !(g_game.phase == Phase::TeamProposal && mainKind != PadKind::Full) &&
                    !(g_game.phase == Phase::TeamVote && g_secretRoomVote) &&
                    !(g_game.phase == Phase::Assassination && mainKind != PadKind::Full);
                if (!secretOpen && pausePressed) { clickFeedback(Sfx::Back); g_paused = true; g_pauseFocus = 0; autoSave(); }
                else if (dossierPressed) {
                    clickFeedback(Sfx::Confirm);
                    g_historyOpen = true;
                    g_historyPage = std::min(4, g_game.missionIndex);
                    g_historyOpenedAt = nowSec;
                } else {
                    simultaneousInput(pads);
                    botStep(); botConfirmStep();
                    Phase ph = g_game.phase;
                    if (g_nightActive) {
                        if (mainConfirm) {
                            clickFeedback(Sfx::Confirm);
                            g_nightStep++;
                            if (g_nightStep >= int(g_nightSteps.size())) {
                                g_nightActive = false;
                                enterPhase();
                            }
                        }
                    } else if (ph == Phase::RoleReveal) {
                        int seat = g_game.revealQueue[g_game.revealCursor];
                        // Modos 2/3: segurar/fechar só no controle da própria
                        // pessoa (se ela tiver slot); senão, passa o principal.
                        bool ownPad = (g_controlMode > 0 && seat >= 0 && seat < 8 && padPresent(seat));
                        PadActions ownAct = ownPad
                            ? translatePad(padKindForSlot(seat), padGetButtonsDown(&pads[seat]))
                            : ma;
                        PadActions ownHeld = ownPad
                            ? translatePad(padKindForSlot(seat), padGetButtons(&pads[seat]))
                            : maHeld;
                        if (g_roleEyesGate) {
                            if (mainConfirm) {
                                clickFeedback(Sfx::Confirm);
                                g_roleEyesGate = false;
                                g_revealHold = 0.0;
                                g_revealHoldLocked = true;
                            }
                        } else if (!g_revealShown) {
                            if (!ownHeld.rejectConfirm) {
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
                                        vibrateForPlayer(seat, VibPattern::Neutral); // neutra: não entrega a facção
                                    }
                                }
                            }
                        } else if (ownAct.rejectConfirm) {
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
                            gridMove(navRight, navLeft, navDown, navUp);
                            if (g_gridFocus != prevG) clickFeedback();
                            if (g_timerOption > 0 && mainKind == PadKind::Full && ma.approve) { // Y pausa o cronômetro
                                g_timerPaused = !g_timerPaused; clickFeedback(Sfx::Confirm);
                            }
                            if (mainConfirm) {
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
                            // Confirmar equipe: (+) completo; deitado, botão do dossiê.
                            if ((mainKind == PadKind::Full && (down & HidNpadButton_Plus)) ||
                                (mainKind != PadKind::Full && ma.dossier)) {
                                Phase before = ph;
                                if (confirmTeam(g_game)) { clickFeedback(Sfx::Confirm); afterPhaseChange(before); }
                                else { clickFeedback(Sfx::Back); toast("A equipe ainda não está cheia."); }
                            }
                        }
                    } else if (ph == Phase::TeamVote) {
                        if (g_game.voteBannerActive) {
                            if (mainConfirm) {
                                clickFeedback(Sfx::Confirm);
                                Phase before = ph;
                                finishVoteBanner(g_game);
                                if (g_game.phase == Phase::GameOver) clearSave();
                                afterPhaseChange(before);
                            }
                        } else if (g_secretRoomVote) {
                            // Joinha aberto: só modo 1 com essa opção (travado na entrada).
                            if (!g_roomVoteReady) {
                                if (mainConfirm) { g_roomVoteReady = true; clickFeedback(Sfx::Confirm); }
                            } else {
                                int prevG = g_gridFocus;
                                gridMove(navRight, navLeft, navDown, navUp);
                                if (g_gridFocus != prevG) clickFeedback();
                                if (mainConfirm) {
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
                                // Confirmar votos: (+) completo; deitado, botão do dossiê.
                                if ((mainKind == PadKind::Full && (down & HidNpadButton_Plus)) ||
                                    (mainKind != PadKind::Full && ma.dossier)) {
                                    resolveVote(g_game);
                                    if (!g_game.lastVoteResult.approved) { g_sfx.play(Sfx::Sabotage); g_fx.shake(8.0, 0.25); }
                                    else g_sfx.play(Sfx::Success);
                                    g_vib.pulseAll(g_game.lastVoteResult.approved ? VibPattern::Short : VibPattern::LongStrong);
                                    autoSave();
                                }
                            }
                        } else {
                            // Secreto sequencial no controle principal: modo 1,
                            // ou fallback dos modos 2/3 (cadeiras 9-10, sem
                            // controle ou desconectadas). Só o principal vota
                            // aqui; os demais já votaram no simultâneo.
                            int seat = secretFallbackSeat();
                            if (g_boardMode && g_boardCurtain && mainConfirm) {
                                g_boardCurtain = false; clickFeedback(Sfx::Confirm);
                            } else if (seat >= 0 && !g_boardCurtain && !g_secretMainConsumed && !secretMainSeatPending() &&
                                (ma.approve || ma.rejectConfirm)) {
                                castVote(g_game, seat, ma.approve);
                                g_sfx.play(Sfx::Confirm);
                                g_vib.pulse(0, VibPattern::Neutral);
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
                        // Idem: sequencial/fallback só no controle principal.
                        int seat = secretFallbackSeat();
                        if (g_boardMode && g_boardCurtain && mainConfirm) {
                            g_boardCurtain = false; clickFeedback(Sfx::Confirm);
                        } else if (seat >= 0 && !g_boardCurtain && !g_secretMainConsumed && !secretMainSeatPending() &&
                            (ma.approve || ma.rejectConfirm)) {
                            bool success = ma.approve;
                            // Anti-entrega: Resistência no lado de sabotar grava
                            // SUCESSO em silêncio, retorno idêntico ao do Espião.
                            if (!success && g_game.players[seat].faction == Faction::Resistance)
                                success = true;
                            submitMissionCard(g_game, seat, success);
                            g_sfx.play(Sfx::Confirm);
                            g_vib.pulse(0, VibPattern::Neutral);
                            while (g_missionCursorUi < int(g_missionQueueUi.size())) {
                                int s2 = g_missionQueueUi[g_missionCursorUi];
                                auto it = std::find(g_game.missionQueue.begin(), g_game.missionQueue.end(), s2);
                                if (it != g_game.missionQueue.end() &&
                                    g_game.missionCards[int(it - g_game.missionQueue.begin())] < 0) break;
                                g_missionCursorUi++;
                            }
                            if (allMissionCardsIn(g_game)) {
                                resolveMission(g_game, g_rng);
                                g_phaseStart = elapsedSec();
                                g_missionRevealLastShown = 0;
                                g_shuffleLastSound = -1;
                            }
                            autoSave();
                        }
                    } else if (ph == Phase::MissionReveal) {
                        int nCards = int(g_game.missionRevealCards.size());
                        if (mainConfirm && g_missionRevealLastShown >= nCards) {
                            clickFeedback(Sfx::Confirm);
                            Phase before = ph;
                            int resBefore = g_game.resistanceScore;
                            int spyBefore = g_game.spyScore;
                            finishMissionReveal(g_game);
                            if (g_game.resistanceScore > resBefore) triggerScorePop(elapsedSec(), 1);
                            else if (g_game.spyScore > spyBefore) triggerScorePop(elapsedSec(), 2);
                            if (g_game.phase == Phase::GameOver) clearSave();
                            afterPhaseChange(before);
                        }
                    } else if (ph == Phase::Assassination) {
                        if (g_game.assassinId >= 0 && !g_game.players[g_game.assassinId].isBot) {
                            int prevG = g_gridFocus;
                            gridMove(navRight, navLeft, navDown, navUp);
                            if (g_gridFocus != prevG) { clickFeedback(); g_sniperHold = 0.0; }
                            // Toque segurado só vale sobre o card focado.
                            bool touchOnTarget = false;
                            if (g_touchHeld) {
                                for (int i = int(g_hits.size()) - 1; i >= 0; i--) {
                                    const auto& hb = g_hits[i];
                                    if (hb.kind == HIT_GRID_CARD && hb.arg == g_gridFocus &&
                                        g_touchX >= hb.x && g_touchX <= hb.x + hb.w &&
                                        g_touchY >= hb.y && g_touchY <= hb.y + hb.h) touchOnTarget = true;
                                }
                            }
                            bool holding = maHeld.rejectConfirm || touchOnTarget;
                            if (mainConfirm && g_gridFocus == g_game.assassinId) {
                                clickFeedback(Sfx::Back); toast("Você não pode atirar em si mesmo.");
                            }
                            if (!holding || g_gridFocus == g_game.assassinId) {
                                g_sniperHold = 0.0; g_sniperHoldTarget = -1;
                            } else {
                                if (g_sniperHoldTarget != g_gridFocus) {
                                    g_sniperHoldTarget = g_gridFocus; g_sniperHold = 0.0;
                                }
                                g_sniperHold += dt / 1.2; // segurar 1,2 s; soltar/mover zera
                                if (g_sniperHold >= 1.0) {
                                    Phase before = ph;
                                    g_sniperHold = 0.0; g_sniperHoldTarget = -1; g_touchHeld = false;
                                    if (assassinate(g_game, g_gridFocus)) { clearSave(); afterPhaseChange(before); }
                                    else { clickFeedback(Sfx::Back); toast("Esse alvo não vale. Escolha alguém do time azul!"); }
                                }
                            }
                        }
                    } else if (ph == Phase::GameOver) {
                        if (mainConfirm) {
                            clickFeedback(Sfx::Confirm);
                            std::vector<int> fam; std::vector<bool> bots;
                            for (auto& p : g_game.players) { fam.push_back(p.familyId); bots.push_back(p.isBot); }
                            Mode m = g_game.mode; RoleOptions o = g_game.roleOptions;
                            g_game = GameState(); g_game.mode = m; g_game.roleOptions = o;
                            g_game.players = makePlayers(fam, bots);
                            for (auto& p : g_game.players) p.name = playerDisplayName(p.familyId);
                            if (startMatch(g_game, g_rng)) {
                                clearSecretLock();
                                g_preMatchSummary = false; g_statsRecordedForMatch = false;
                                g_revealShown = false; g_revealVibratedFor = -1; g_nightActive = false;
                                g_revealHold = 0.0; g_revealHoldLocked = true;
                                g_phaseStart = elapsedSec(); autoSave();
                            }
                        }
                        if (ma.back) { clickFeedback(Sfx::Back); setScreen(SCR_TITLE); g_hasGame = false; clearSecretLock(); }
                    }
                }
            }
        }

        g_hits.clear();
        double t = elapsedSec();
        if (rmlAppActive) {
            SDL_SetRenderDrawColor(g_ren, 11, 18, 29, 255);
            SDL_RenderClear(g_ren);
            g_rml.render(g_ren);
            SDL_RenderPresent(g_ren);
        } else {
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
                else if (g_screen == SCR_PADTEST) drawPadCenterScreen(t);
                else if (g_screen == SCR_AGENTS) drawAgentsCenterScreen(t);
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
            else if (g_downloading) drawDownloadModal(t);
            else if (g_checkingModal) drawCheckingModal(t);
            else if (g_upToDateModal) drawUpToDateModal();
            else if (g_checkFailedModal) drawCheckFailedModal();
            else if (g_updateModal) drawUpdateModal();
            drawScreenFade(t - g_screenChangeAt);
            if (!g_paused && g_peekStage == 0 && !g_historyOpen) g_interstitial.render();
            g_transition.render();
            if (!g_toast.empty() && t < g_toastUntil) {
                int tw = std::min(textWidth(g_fontDisp800, g_toast, 24) + 56, 1120);
                roundedRect((W - tw) / 2, 586, tw, 44, 16, hex(0x16312D), hex(UiTheme::HEX_ID_APROVADO), 2);
                drawText(g_fontDisp800, g_toast, 24, hex(0x86EFAC), W / 2, 609, 1);
            }
            SDL_RenderPresent(g_ren);
        }
        if (!hasVsync) { // ritmo de 60fps mesmo sem vsync (ver criacao do renderer)
            Uint32 spent = SDL_GetTicks() - frameStartMs;
            if (spent < 16) SDL_Delay(16 - spent);
        }
        frames++; fpsWindowFrames++;

        if (g_installing && g_installDone) {
            g_installing = false;
            if (g_installOk) { g_diag.event(diag::EV_INSTALL_OK); g_pendingModal = true; g_pendingVersion = g_installVersion; g_installStart = t; }
            else { g_diag.event(diag::EV_INSTALL_FAIL); toast("A atualização não instalou. Seu jogo segue normal.", 6); }
        } else if (g_installing && t - g_installStart > 25.0) {
            g_installing = false; g_installTimedOut = true; g_pendingModal = true;
            g_diag.event(diag::EV_INSTALL_FAIL);
        }
        if (g_pendingModal && g_installDone && g_installOk && t - g_installStart >= 3.5) {
            diagWrite("atualizacao instalada — fechando limpo"); running = false;
        }
        if (!updateStarted && frames >= 300) { updateStarted = true; updateCheckStart(); }
        // Conteúdo novo só entra na Home: nunca no meio da partida.
        if (g_screen == SCR_TITLE || (g_rmlApp.loaded && g_rmlApp.layer == rml_app::Layer::Home)) {
            GameContent novoConteudo;
            if (contentTakePending(novoConteudo)) {
                g_content = novoConteudo;
                applyContentColors();
                toast("Conteúdo atualizado (v" + std::to_string(g_content.versao) + ").", 4);
                logLine("conteudo: aplicado versao " + std::to_string(g_content.versao));
            }
        }
        // v0.14.1: "Procurando atualizacao" nunca fica eterno: 30s sem
        // resposta vira a tela simples de erro com Tentar de novo.
        if (g_checkingModal) {
            if (g_checkingSince == 0.0) g_checkingSince = t;
            else if (t - g_checkingSince > 30.0) {
                g_checkingModal = false; g_checkingSince = 0.0;
                if (g_rmlApp.loaded) {
                    g_rmlApp.p1.updBadge = "Sem resposta";
                    g_rmlApp.p1.updProgress = 0;
                    g_rmlApp.p1.updProgText = "Tempo esgotado";
                    g_rmlApp.p1.updStatusDesc = "Não recebi resposta do servidor. O jogo segue 100% normal offline.";
                    if (g_rmlApp.layer == rml_app::Layer::Part1) g_rmlApp.part1.sync(g_rmlApp.p1);
                } else {
                    g_checkFailedModal = true;
                }
            }
        } else g_checkingSince = 0.0;
        UpdateResult ur;
        if (updateCheckPoll(ur)) {
            g_diag.event(ur.manifestOk ? diag::EV_UPDATE_CHECK_OK : diag::EV_UPDATE_CHECK_FAIL);
            if (ur.hasUpdate) g_diag.event(diag::EV_UPDATE_OFFERED);
            logLine(std::string("atualizacao: resultado ") + (ur.hasUpdate ? "(OFERECER)" : "(sem oferta)"));
            if (g_rmlApp.loaded) {
                g_checkingModal = false;
                if (ur.hasUpdate) {
                    g_remoteVersion = ur.remoteVersion;
                    g_updateInfo = ur;
                    g_rmlApp.p1.updBadge = "Nova v" + ur.remoteVersion;
                    g_rmlApp.p1.updProgress = 0;
                    g_rmlApp.p1.updProgText = "Versão v" + ur.remoteVersion + " pronta para baixar";
                    g_rmlApp.p1.updStatusDesc = "Encontrei uma versão nova do jogo. Aperte para baixar e instalar.";
                    if (g_rmlApp.layer == rml_app::Layer::Part1 && g_rmlApp.p1.page == rml_part1::Page::Atualizar) {
                        g_rmlApp.popupActionKind = 4;
                        g_rmlApp.p1.popup = {true, "Atualização disponível",
                                             "A versão v" + ur.remoteVersion + " já está disponível. Quer baixar e instalar agora?",
                                             "Agora não", "Baixar agora", true, 1};
                        g_rmlApp.part1.sync(g_rmlApp.p1);
                    }
                } else if (ur.manifestOk) {
                    g_rmlApp.p1.updBadge = "Em dia";
                    g_rmlApp.p1.updProgress = 0;
                    g_rmlApp.p1.updProgText = "Nada baixando agora";
                    g_rmlApp.p1.updStatusDesc = "Você já está na versão mais recente (v" + std::string(kVersion) + ").";
                    if (g_rmlApp.layer == rml_app::Layer::Part1) g_rmlApp.part1.sync(g_rmlApp.p1);
                } else {
                    g_rmlApp.p1.updBadge = "Sem internet";
                    g_rmlApp.p1.updProgress = 0;
                    g_rmlApp.p1.updProgText = "Sem conexão no momento";
                    g_rmlApp.p1.updStatusDesc = "Não consegui conectar agora. Sem problema — o jogo funciona 100% offline.";
                    if (g_rmlApp.layer == rml_app::Layer::Part1) g_rmlApp.part1.sync(g_rmlApp.p1);
                }
            } else {
                if (ur.hasUpdate && !g_updateAnswered && g_screen == SCR_TITLE) {
                    g_checkingModal = false;
                    g_remoteVersion = ur.remoteVersion; g_updateInfo = ur; g_updateModal = true;
                } else if (g_checkingModal) {
                    g_checkingModal = false;
                    if (ur.manifestOk) g_upToDateModal = true;
                    else g_checkFailedModal = true;
                }
            }
        }
        if (g_downloading && !g_updateDone) {
            DownloadStatus ds = updateDownloadPoll();
            g_dlStatus = ds;
            if (g_rmlApp.loaded) {
                int pct = (ds.total > 0)
                    ? std::max(0, std::min(100, int((ds.downloaded * 100LL) / ds.total)))
                    : std::max(g_rmlApp.p1.updProgress, 10);
                g_rmlApp.p1.updProgress = pct;
                g_rmlApp.p1.updBadge = "Baixando " + std::to_string(pct) + "%";
                g_rmlApp.p1.updProgText = ds.step.empty() ? ("Baixando... " + std::to_string(pct) + "%") : ds.step;
            }
            if (ds.state == DownloadState::Done) {
                g_diag.event(diag::EV_DOWNLOAD_OK);
                g_updateDone = true;
                g_updateDoneAt = elapsedSec();
                if (g_rmlApp.loaded) {
                    g_rmlApp.p1.updProgress = 100;
                    g_rmlApp.p1.updBadge = "Instalada";
                    g_rmlApp.p1.updProgText = "Atualização pronta! Fechando o jogo em instantes...";
                    g_rmlApp.p1.updStatusDesc = "Atualização instalada com sucesso. Abra o jogo novamente pelo menu do Switch.";
                }
            } else if (ds.state == DownloadState::Failed || ds.state == DownloadState::Cancelled) {
                g_downloading = false;
                if (g_rmlApp.loaded) {
                    g_rmlApp.p1.updProgress = 0;
                    g_rmlApp.p1.updBadge = (ds.state == DownloadState::Cancelled) ? "Cancelado" : "Falha";
                    g_rmlApp.p1.updProgText = (ds.state == DownloadState::Cancelled) ? "Download cancelado" : "Erro ao baixar";
                    g_rmlApp.p1.updStatusDesc = "O jogo segue funcionando normalmente na versão atual (v" + std::string(kVersion) + ").";
                } else {
                    if (ds.state == DownloadState::Cancelled) {
                        g_diag.event(diag::EV_DOWNLOAD_CANCEL);
                        toast("Download cancelado. O jogo segue na versão atual.", 6);
                    } else {
                        g_diag.event(diag::EV_DOWNLOAD_FAIL);
                        g_updateFailStep = ds.step; g_updateFailDetail = ds.detail;
                        g_updateFailed = true;
                    }
                }
            }
            if (g_rmlApp.loaded && g_rmlApp.layer == rml_app::Layer::Part1) {
                g_rmlApp.part1.sync(g_rmlApp.p1);
            }
        }
        if (g_downloading && g_updateDone && elapsedSec() - g_updateDoneAt >= 3.5) {
            diagWrite("atualizacao instalada — fechando limpo"); running = false;
        }
        if (t - fpsWindowStart >= 1.0) { fps = fpsWindowFrames / (t - fpsWindowStart); fpsWindowStart = t; fpsWindowFrames = 0; }
        if (t - lastDiagCheckpoint >= 60.0) { // checkpoint: se travar, o resumo ja esta no SD
            lastDiagCheckpoint = t;
            diagWrite("em andamento (checkpoint)");
        }
        if (t - lastHeartbeat >= 5.0) {
            lastHeartbeat = t;
            snprintf(buf, sizeof(buf), "heartbeat cliques=%ld mem=%.1fMiB fps=%.0f rml=%d layer=%d",
                     g_clicks, memUsedMiB(), fps, int(g_rmlApp.loaded), int(g_rmlApp.layer));
            logLineSoft(buf);
        }
    }
    snprintf(buf, sizeof(buf), "saindo: cliques=%ld mem=%.1fMiB tempo=%.0fs", g_clicks, memUsedMiB(), elapsedSec());
    logLine(buf);
    diagWrite("sessao encerrada normalmente");
    g_vib.shutdown();
    g_sfx.shutdown();
    updateNetShutdown();
    if (g_log) fclose(g_log);
    g_rmlApp.shutdown();
    g_rml.shutdown();
    uiShutdown();
    SDL_DestroyRenderer(g_ren); SDL_DestroyWindow(win); SDL_Quit(); romfsExit();
    appletUnhook(&appletHookCookie);
    appletUnlockExit();
    return 0;
}
