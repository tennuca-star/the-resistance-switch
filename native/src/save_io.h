// save_io.h — Salvar/carregar: perfis, configurações, placar da família e partida
// Desfragmentado na v0.9.8. Incluído pelo main.cpp.
#pragma once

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
    FILE* f = fopen(tmp.c_str(), "w");
    if (!f) { g_diag.event(diag::EV_SAVE_FAIL); return; }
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
    FILE* f = fopen(tmp.c_str(), "w");
    if (!f) { g_diag.event(diag::EV_SAVE_FAIL); return; }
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
    FILE* f = fopen(tmp.c_str(), "w");
    if (!f) { g_diag.event(diag::EV_SAVE_FAIL); return; }
    fprintf(f, "%d %d %d %d %d %d %d %d\n", g_rumble ? 1 : 0, g_controlMode, g_themeIdx,
            g_timerOption, g_voteStyle, g_volumeLevel, g_mediatorMode ? 1 : 0, g_avatarStyle);
    fflush(f); fsync(fileno(f)); fclose(f);
    remove(kConfigPath); rename(tmp.c_str(), kConfigPath);
}

static void autoSave() {
    if (!g_hasGame || g_game.phase == game::Phase::GameOver) return;
    FILE* f = fopen(kSavePath, "w");
    if (!f) { g_diag.event(diag::EV_SAVE_FAIL); return; }
    std::string s = game::serialize(g_game);
    size_t wrote = fwrite(s.data(), 1, s.size(), f);
    fflush(f); fsync(fileno(f)); fclose(f);
    g_diag.event(wrote == s.size() ? diag::EV_SAVE_OK : diag::EV_SAVE_FAIL);
    g_hasSave = true;
}

static bool loadSave() {
    FILE* f = fopen(kSavePath, "rb");
    if (!f) return false;
    std::string s; char buf[4096]; size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) s.append(buf, n);
    fclose(f);
    game::GameState st;
    if (!game::deserialize(s, st)) { g_diag.event(diag::EV_LOAD_FAIL); return false; }
    g_diag.event(diag::EV_LOAD_OK);
    g_game = st; g_hasGame = true;
    g_setupMode = st.mode; g_setupOpts = st.roleOptions;
    g_preMatchSummary = false;
    g_statsRecordedForMatch = false;
    return true;
}
