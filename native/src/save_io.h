// save_io.h — Salvar/carregar: perfis, configurações, placar da família e partida
// Desfragmentado na v0.9.8. Incluído pelo main.cpp.
//
// Escrita: tmp + fflush/fsync (conferidos) + rename, guardando a versao
// anterior em <arquivo>.bak. Leitura: teto de 256 KiB e fallback p/ o
// .bak se o principal faltar/estiver corrompido. Nada de fopen("w") direto
// no arquivo vivo: queda de energia no meio nao apaga o save anterior.
#pragma once

static const size_t kSaveReadCapBytes = 256 * 1024;

// Le arquivo inteiro com teto; false se ausente, ilegivel ou acima do teto.
static bool readFileCapped(const char* path, std::string& out) {
    out.clear();
    FILE* f = fopen(path, "rb");
    if (!f) return false;
    char buf[4096];
    size_t n;
    bool ok = true;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        if (out.size() + n > kSaveReadCapBytes) { ok = false; break; }
        out.append(buf, n);
    }
    if (ferror(f)) ok = false;
    fclose(f);
    if (!ok) out.clear();
    return ok;
}

// Principal, senao o .bak da escrita anterior.
static bool readFileWithBak(const char* path, std::string& out) {
    if (readFileCapped(path, out)) return true;
    std::string bak = std::string(path) + ".bak";
    return readFileCapped(bak.c_str(), out);
}

// tmp -> fsync -> (atual vira .bak) -> rename tmp p/ o destino.
// Se o rename final falhar, restaura o .bak. Retorna sucesso real.
static bool atomicWriteFile(const char* path, const std::string& content) {
    if (content.size() > kSaveReadCapBytes) return false;
    std::string tmp = std::string(path) + ".tmp";
    std::string bak = std::string(path) + ".bak";
    FILE* f = fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = fwrite(content.data(), 1, content.size(), f) == content.size();
    if (fflush(f) != 0) ok = false;
    if (ok && fsync(fileno(f)) != 0) ok = false;
    if (fclose(f) != 0) ok = false;
    if (!ok) { remove(tmp.c_str()); return false; }
    remove(bak.c_str());
    bool hadOld = rename(path, bak.c_str()) == 0;  // false = nao existia
    if (rename(tmp.c_str(), path) == 0) return true;
    remove(path);  // FAT pode recusar rename sobre destino existente
    if (rename(tmp.c_str(), path) == 0) return true;
    if (hadOld) rename(bak.c_str(), path);  // restaura o anterior
    remove(tmp.c_str());
    return false;
}

static void loadProfiles() {
    initDefaultProfiles();
    std::string text;
    if (!readFileWithBak(kProfilesPath, text)) return;
    int idx = 0;
    size_t start = 0;
    while (start < text.size()) {
        size_t nl = text.find('\n', start);
        std::string line = text.substr(
            start, nl == std::string::npos ? std::string::npos : nl - start);
        start = nl == std::string::npos ? text.size() : nl + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.rfind("MESA:", 0) == 0) {
            int m = 1, bg = 1, fc = 1, dc = 0, bs = 0;
            if (sscanf(line.c_str() + 5, "%d %d %d %d %d", &m, &bg, &fc, &dc, &bs) == 5) {
                g_setupMode = (m == 0) ? game::Mode::Classic : game::Mode::Complete;
                g_setupOpts.bodyguard = bg != 0;
                g_setupOpts.falseCommander = fc != 0;
                g_setupOpts.deepCover = dc != 0;
                g_setupOpts.blindSpy = bs != 0;
            }
            continue;
        }
        if (idx < 18) {
            int sel = 0, bot = 0, col = idx % 10, av = idx % 18;
            char nm[256] = {0};
            if (sscanf(line.c_str(), "%d %d %d %d %255[^\r\n]", &sel, &bot, &col, &av, nm) >= 4) {
                g_sel[idx] = sel != 0;
                g_botFlag[idx] = bot != 0;
                g_customColor[idx] = ((col % 10) + 10) % 10;
                g_customAvatar[idx] = idx;
                std::string loadedName(nm);
                while (!loadedName.empty() && loadedName.back() == ' ') loadedName.pop_back();
                g_customNames[idx] = game::validPlayerName(loadedName) ? loadedName : game::kFamilyRoster[idx];
            }
            idx++;
        }
    }
}

static void saveProfiles() {
    std::string out;
    char line[512];
    for (int i = 0; i < 18; i++) {
        g_customAvatar[i] = i;
        if (!game::validPlayerName(g_customNames[i])) g_customNames[i] = game::kFamilyRoster[i];
        snprintf(line, sizeof(line), "%d %d %d %d %s\n", g_sel[i] ? 1 : 0,
                 g_botFlag[i] ? 1 : 0, g_customColor[i] % 10,
                 i, g_customNames[i].c_str());
        out += line;
    }
    snprintf(line, sizeof(line), "MESA:%d %d %d %d %d\n",
             g_setupMode == game::Mode::Classic ? 0 : 1,
             g_setupOpts.bodyguard ? 1 : 0, g_setupOpts.falseCommander ? 1 : 0,
             g_setupOpts.deepCover ? 1 : 0, g_setupOpts.blindSpy ? 1 : 0);
    out += line;
    if (!atomicWriteFile(kProfilesPath, out)) g_diag.event(diag::EV_SAVE_FAIL);
}

static void loadFamilyStats() {
    std::string text;
    if (!readFileWithBak(kStatsPath, text)) return;
    int r = 0, s = 0, g = 0;
    if (sscanf(text.c_str(), "%d %d %d", &r, &s, &g) == 3 &&
        r >= 0 && s >= 0 && g >= 0 && r <= 1000000 && s <= 1000000 &&
        g <= 1000000) {
        g_statsResWins = r; g_statsSpyWins = s; g_statsGames = g;
    }
}

static void saveFamilyStats() {
    char line[64];
    snprintf(line, sizeof(line), "%d %d %d\n", g_statsResWins, g_statsSpyWins,
             g_statsGames);
    if (!atomicWriteFile(kStatsPath, line)) g_diag.event(diag::EV_SAVE_FAIL);
}

static void loadConfig() {
    std::string text;
    if (!readFileWithBak(kConfigPath, text)) { applyTheme(g_themeIdx); return; }
    int r = 1, c = 0, th = 0, tm = 0, vs = 1, vol = 1, med = 1, av = 1;
    int got = sscanf(text.c_str(), "%d %d %d %d %d %d %d %d", &r, &c, &th, &tm,
                     &vs, &vol, &med, &av);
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
    applyTheme(g_themeIdx);
    g_sfx.setVolumeLevel(g_volumeLevel);
}

static void saveConfig() {
    char line[64];
    snprintf(line, sizeof(line), "%d %d %d %d %d %d %d %d\n",
             g_rumble ? 1 : 0, g_controlMode, g_themeIdx, g_timerOption,
             g_voteStyle, g_volumeLevel, g_mediatorMode ? 1 : 0, g_avatarStyle);
    if (!atomicWriteFile(kConfigPath, line)) g_diag.event(diag::EV_SAVE_FAIL);
}

static void autoSave() {
    if (!g_hasGame || g_game.phase == game::Phase::GameOver) return;
    std::string s = game::serialize(g_game);
    bool ok = atomicWriteFile(kSavePath, s);
    g_diag.event(ok ? diag::EV_SAVE_OK : diag::EV_SAVE_FAIL);
    if (ok) g_hasSave = true;  // falha nao finge que salvou
}

static bool loadSave() {
    std::string s;
    game::GameState st;
    // Principal primeiro; corrompido/ausente cai p/ o .bak da escrita
    // anterior em vez de perder a partida.
    bool ok = (readFileCapped(kSavePath, s) && game::deserialize(s, st)) ||
              (readFileCapped((std::string(kSavePath) + ".bak").c_str(), s) &&
               game::deserialize(s, st));
    if (!ok) { g_diag.event(diag::EV_LOAD_FAIL); return false; }
    g_diag.event(diag::EV_LOAD_OK);
    g_game = st; g_hasGame = true;
    g_setupMode = st.mode; g_setupOpts = st.roleOptions;
    g_preMatchSummary = false;
    g_statsRecordedForMatch = false;
    return true;
}

static bool peekSaveSummary(int& outPlayers, int& outRound) {
    std::string s;
    game::GameState st;
    bool ok = (readFileCapped(kSavePath, s) && game::deserialize(s, st)) ||
              (readFileCapped((std::string(kSavePath) + ".bak").c_str(), s) &&
               game::deserialize(s, st));
    if (!ok) return false;
    outPlayers = int(st.players.size());
    outRound = std::max(1, std::min(5, st.missionIndex + 1));
    return true;
}
