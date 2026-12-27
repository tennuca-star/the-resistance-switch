// ui_setup.h — Tela 2: SETUP v1.6 refinado (hierarquia clara, botões elegantes, mais respiro)
#pragma once
#include "game_core.h"
#include "ui_gfx.h"
#include <string>
#include <vector>

struct SetupViewData {
    int tab = 0;            // 0 = Como Jogar, 1 = Regras, 2 = Jogadores
    int focus = 0;          // foco atual dentro da aba
    int playerCount = 6;    // 5..10
    int controlMode = 0;    // 0 = 1 controle passando, 1 = 1 controle 2 pessoas, 2 = vários controles
    bool secretVote = true; // true = SECRETO, false = ABERTO
    bool classicMode = false;
    int timerOption = 1;    // 0=Desligado, 1=2 minutos, 2=3 minutos, 3=5 minutos
    bool mediatorMode = true;
    bool rolesOn[6] = {true, true, true, false, false, false}; // Cmd, Bg, Ass, FalseCmd, Deep, Blind
    std::string names[10];
    int avatars[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    bool isBot[10] = {};
};

template <typename HitFn>
static inline void drawSetupHeaderV16(int activeTab, HitFn onHit) {
    using namespace UiTheme;
    setColor({8, 12, 19, 242});
    SDL_Rect bar{0, 0, W, HEADER_SETUP_H}; SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect ln{0, HEADER_SETUP_H - 1, W, 1}; SDL_RenderFillRect(g_ren, &ln);

    drawText(g_fontDisp800, "CONFIGURAR PARTIDA", FONT_SETUP_TITLE, C_TEXT, MARGIN_X, 44, 0);

    const char* labels[3] = {"1 · COMO JOGAR", "2 · REGRAS", "3 · JOGADORES"};
    int widths[3] = {168, 138, 164};
    int gap = 10;
    int totalW = widths[0] + widths[1] + widths[2] + 2 * gap;
    int tx = W - MARGIN_X - totalW;
    for (int i = 0; i < 3; i++) {
        bool act = (activeTab == i);
        roundedRect(tx, 24, widths[i], 38, 9, act ? C_RES_DEEP : hex(0x141E2D), act ? C_ACCENT : C_BORDER, act ? 2 : 1);
        drawText(g_fontDisp700, labels[i], FONT_SETUP_TAB, act ? C_TEXT : C_TEXT2, tx + widths[i] / 2, 44, 1);
        onHit(tx, 24, widths[i], 38, 500 + i);
        tx += widths[i] + gap;
    }
}

// Switch compacto estilo Nintendo Switch (sem cápsula gigante)
static inline void drawSwitchV16(int rightX, int cy, bool on, bool dimmed = false) {
    Uint8 a = dimmed ? 85 : 255;
    int sw = 50, sh = 26;
    int sx = rightX - sw;
    int sy = cy - sh / 2;
    drawText(g_fontUi800, on ? "ATIVO" : "DESLIGADO", 12,
             on ? hex(0x6EE7B7, a) : hex(0x64748B, a), sx - 10, cy + 1, 2);
    Color bg = on ? hex(0x134E32, a) : hex(0x182232, a);
    Color bd = on ? hex(0x2FBF71, a) : hex(0x46586E, a);
    roundedRect(sx, sy, sw, sh, sh / 2, bg, bd, 1);
    int kx = on ? (sx + sw - 13) : (sx + 13);
    fillCircle(kx, cy, 9, on ? hex(0x34D399, a) : hex(0x64748B, a));
}

template <typename HitFn>
static inline void renderSetupV16(const SetupViewData& d, double t, HitFn onHit) {
    using namespace game;
    MissionTableRow row{};
    missionTable(d.playerCount, row);

    drawSetupHeaderV16(d.tab, onHit);

    // ==================== ABA 0: 1 · COMO JOGAR ====================
    if (d.tab == 0) {
        using namespace UiTheme;
        // Barra de jogadores (y=94, h=64)
        bool focusPlayers = (d.focus == 0);
        if (focusPlayers) focusGlow(MARGIN_X, 94, W - 2 * MARGIN_X, 64, 14, C_FOCUS, t);
        roundedRect(MARGIN_X, 94, W - 2 * MARGIN_X, 64, 14, hex(HEX_PANEL_DARK, 248), focusPlayers ? C_FOCUS : C_BORDER, focusPlayers ? 2 : 1);

        drawText(g_fontDisp800, "QUANTAS PESSOAS", 28, C_TEXT, MARGIN_X + 24, 126, 0);

        int nx0 = 320;
        for (int n = 5; n <= 10; n++) {
            int i = n - 5;
            bool sel = (d.playerCount == n);
            int bx = nx0 + i * 62;
            int by = 104;
            roundedRect(bx, by, 52, 44, 10, sel ? C_RES_DEEP : hex(HEX_BTN_IDLE), sel ? C_FOCUS : hex(HEX_BORDER_MUTED), sel ? 2 : 1);
            drawText(g_fontDisp800, std::to_string(n), 28, sel ? C_TEXT : C_TEXT2, bx + 26, by + 23, 1);
            onHit(bx, by, 52, 44, 100 + n);
        }

        // Chips de alta visibilidade à direita: RESISTÊNCIA × ESPIÕES
        std::string rTxt = std::to_string(row.resistance) + " RESISTÊNCIA";
        std::string sTxt = std::to_string(row.spies) + " ESPIÕES";
        int sw = textWidth(g_fontUi800, sTxt, 17) + 28;
        int rw = textWidth(g_fontUi800, rTxt, 17) + 28;
        int sX = W - MARGIN_X - 20 - sw;
        int rX = sX - 12 - rw;
        roundedRect(rX, 108, rw, 36, 18, hex(HEX_RES_CHIP_BG), C_RES, 1);
        drawText(g_fontUi800, rTxt, 17, C_CMD, rX + rw / 2, 126, 1);
        roundedRect(sX, 108, sw, 36, 18, hex(HEX_SPY_CHIP_BG), C_SPY, 1);
        drawText(g_fontUi800, sTxt, 17, hex(HEX_SPY_TEXT), sX + sw / 2, 126, 1);

        // 3 Cards de controle com ícones GRANDES (112x112) e texto legível a 3m
        struct CtrlCard {
            const char* ico; const char* t1; const char* t2;
            const char* d1; const char* d2;
            Color artTop; Color artBot; Color icoCol;
        };
        CtrlCard ccards[3] = {
            {"v16_gamepad", "1 CONTROLE", "PASSANDO",
             "Um controle gira de mão em mão", "(Y) aprova  ·  (A) rejeita",
             hex(HEX_ART_BLUE_TOP), hex(HEX_ART_BLUE_BOT), hex(HEX_ACCENT)},
            {"v16_users", "1 CONTROLE,", "2 PESSOAS",
             "Duas pessoas dividem o controle", "Esquerda aprova · Direita rejeita",
             hex(HEX_ART_PURP_TOP), hex(HEX_ART_PURP_BOT), hex(HEX_ART_PURP_ICO)},
            {"v16_gamepads", "VÁRIOS", "CONTROLES",
             "Cada um no seu controle (até 8)", "Todos votam ao mesmo tempo",
             hex(HEX_ART_GRN_TOP), hex(HEX_ART_GRN_BOT), hex(HEX_GREEN_ICON)}
        };
        const int gap = 22;
        const int cw = (W - 2 * MARGIN_X - 2 * gap) / 3;
        const int ch = 368;
        int sx = MARGIN_X;
        for (int i = 0; i < 3; i++) {
            bool sel = (d.controlMode == i);
            bool foc = (d.focus == 1 + i);
            int bx = sx + i * (cw + gap);
            int by = 176 + (foc ? -6 : 0);
            Uint8 alpha = (foc || sel) ? 255 : 204;

            if (foc) focusGlow(bx, by, cw, ch, 18, C_FOCUS, t);
            else roundedRect(bx + 2, by + 10, cw, ch, 18, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);

            Color bd = foc ? C_FOCUS : (sel ? C_ACCENT : C_BORDER);
            roundedRectGrad(bx, by, cw, ch, 18, sel ? hex(0x1B304D) : hex(HEX_CARD_TOP),
                            hex(HEX_CARD_BOT), bd, (foc || sel) ? 3 : 1, alpha);

            int ax = bx + 14, ay = by + 14, aw = cw - 28, ah = 178;
            roundedRectGrad(ax, ay, aw, ah, 14, ccards[i].artTop, ccards[i].artBot, C_BORDER, 1, alpha);
            drawSceneGrid(ax + 4, ay + 4, aw - 8, ah - 8, 32, hex(0x3A506E, Uint8((50 * int(alpha)) / 255)));
            drawSpriteTinted(ccards[i].ico, ax + (aw - 112) / 2, ay + (ah - 112) / 2, 112, 112, ccards[i].icoCol, alpha);

            if (sel) {
                int bw = 116, bh = 28;
                roundedRect(ax + aw - bw - 10, ay + 10, bw, bh, 7, C_RES, C_RES, 0);
                drawSpriteTinted("v16_check", ax + aw - bw - 2, ay + 16, 16, 16, hex(0x04101F));
                drawText(g_fontUi800, "ESCOLHIDO", 13, hex(0x04101F), ax + aw - bw + 18, ay + 25, 0);
            }

            Color tc = C_TEXT; tc.a = alpha;
            Color sc = hex(0xCBD8E8); sc.a = alpha;
            drawText(g_fontDisp800, ccards[i].t1, 38, tc, bx + cw / 2, by + 224, 1);
            drawText(g_fontDisp800, ccards[i].t2, 38, tc, bx + cw / 2, by + 260, 1);
            drawText(g_fontUi700, ccards[i].d1, 18, sc, bx + cw / 2, by + 306, 1);
            drawText(g_fontUi700, ccards[i].d2, 17, C_CMD, bx + cw / 2, by + 334, 1);
            onHit(bx, by, cw, ch, 200 + i);
        }

        // Barra inferior: VOTO DA EQUIPE (y=560, h=78, botões maiores)
        bool focusVote = (d.focus == 4);
        if (focusVote) focusGlow(MARGIN_X, 560, W - 2 * MARGIN_X, 78, 14, C_FOCUS, t);
        roundedRect(MARGIN_X, 560, W - 2 * MARGIN_X, 78, 14, hex(HEX_PANEL_DARK, 248), focusVote ? C_FOCUS : C_BORDER, focusVote ? 2 : 1);
        drawText(g_fontDisp800, "VOTO DA EQUIPE", 28, C_TEXT, MARGIN_X + 24, 588, 0);
        drawText(g_fontUi600, "Oculto até revelar ou visível na hora para todos", 17, C_TEXT2, MARGIN_X + 24, 616, 0);

        int optY = 577, optH = 44;
        int btnW = 158;
        int xAb = W - MARGIN_X - 20 - btnW;
        int xSec = xAb - 14 - btnW;
        roundedRect(xSec, optY, btnW, optH, 11, d.secretVote ? C_RES_DEEP : hex(HEX_BTN_IDLE), d.secretVote ? C_ACCENT : hex(HEX_BORDER_MUTED), d.secretVote ? 2 : 1);
        drawSpriteTinted("v16_lock", xSec + 18, optY + 12, 20, 20, d.secretVote ? C_ACCENT : C_TEXT2);
        drawText(g_fontUi800, "SECRETO", 17, d.secretVote ? C_TEXT : C_TEXT2, xSec + 46, optY + 23, 0);
        onHit(xSec, optY, btnW, optH, 300);

        roundedRect(xAb, optY, btnW, optH, 11, !d.secretVote ? C_RES_DEEP : hex(HEX_BTN_IDLE), !d.secretVote ? C_ACCENT : hex(HEX_BORDER_MUTED), !d.secretVote ? 2 : 1);
        drawSpriteTinted("v16_eye", xAb + 18, optY + 12, 20, 20, !d.secretVote ? C_ACCENT : C_TEXT2);
        drawText(g_fontUi800, "ABERTO", 17, !d.secretVote ? C_TEXT : C_TEXT2, xAb + 46, optY + 23, 0);
        onHit(xAb, optY, btnW, optH, 301);

        drawFooter({{"D-Pad", "Escolher"}, {"A", "Selecionar"}, {"L/R", "Trocar aba"}, {"+", "Revisar e Iniciar"}}, -1, t);
        return;
    }

    // ==================== ABA 1: 2 · REGRAS (SEM tabela redundante, fontes maiores!) ====================
    if (d.tab == 1) {
        using namespace UiTheme;
        int lx = MARGIN_X, ly = 94, lw = 588, lh = 544;
        int rx = lx + lw + 24, ry = 94, rw = W - 2 * MARGIN_X - lw - 24, rh = 544;

        roundedRect(lx, ly, lw, lh, 18, hex(HEX_PANEL_DARK, 248), C_BORDER, 1);
        roundedRect(rx, ry, rw, rh, 18, hex(HEX_PANEL_DARK, 248), C_BORDER, 1);

        // Resumo limpo da mesa
        roundedRect(lx + 24, ly + 22, lw - 48, 56, 12, hex(HEX_SUB_BG), C_BORDER, 1);
        std::string sP = std::to_string(d.playerCount) + " JOGADORES   ·   ";
        std::string sR = std::to_string(row.resistance) + " RESISTÊNCIA";
        std::string sDot = "   ·   ";
        std::string sS = std::to_string(row.spies) + " ESPIÕES";
        int wp = textWidth(g_fontDisp800, sP, 26);
        int wr = textWidth(g_fontDisp800, sR, 26);
        int wd = textWidth(g_fontDisp800, sDot, 26);
        int ws = textWidth(g_fontDisp800, sS, 26);
        int sx0 = lx + (lw - (wp + wr + wd + ws)) / 2;
        drawText(g_fontDisp800, sP, 26, C_TEXT, sx0, ly + 50, 0);
        drawText(g_fontDisp800, sR, 26, C_CMD, sx0 + wp, ly + 50, 0);
        drawText(g_fontDisp800, sDot, 26, C_MUTED, sx0 + wp + wr, ly + 50, 0);
        drawText(g_fontDisp800, sS, 26, hex(HEX_SPY_TEXT), sx0 + wp + wr + wd, ly + 50, 0);

        // MODO DE JOGO (cards grandes e bem espaçados)
        drawText(g_fontDisp800, "MODO DE JOGO", 24, C_ACCENT, lx + 24, ly + 108, 0);
        int mw = (lw - 48 - 16) / 2, mh = 112, my = ly + 132;
        bool fMode = (d.focus == 0);
        if (fMode) focusGlow(lx + 24 + (d.classicMode ? 0 : mw + 16), my, mw, mh, 14, C_FOCUS, t);

        roundedRect(lx + 24, my, mw, mh, 14, d.classicMode ? C_RES_DEEP : hex(HEX_BTN_IDLE),
                    d.classicMode ? C_ACCENT : C_BORDER, d.classicMode ? 2 : 1);
        drawText(g_fontDisp800, "CLÁSSICO", 34, d.classicMode ? C_TEXT : C_TEXT2, lx + 24 + mw / 2, my + 42, 1);
        drawText(g_fontUi600, "Blefe puro, sem papéis", 17, C_TEXT2, lx + 24 + mw / 2, my + 78, 1);

        roundedRect(lx + 24 + mw + 16, my, mw, mh, 14, !d.classicMode ? C_RES_DEEP : hex(HEX_BTN_IDLE),
                    !d.classicMode ? C_ACCENT : C_BORDER, !d.classicMode ? 2 : 1);
        drawText(g_fontDisp800, "COMPLETO", 34, !d.classicMode ? C_TEXT : C_TEXT2, lx + 24 + mw + 16 + mw / 2, my + 42, 1);
        drawText(g_fontUi600, "Até 6 papéis especiais", 17, C_TEXT2, lx + 24 + mw + 16 + mw / 2, my + 78, 1);
        onHit(lx + 24, my, lw - 48, mh, 600);

        // TEMPO E VISUAL — 3 linhas altas e super legíveis a 3m!
        drawText(g_fontDisp800, "TEMPO E VISUAL", 24, C_ACCENT, lx + 24, ly + 278, 0);
        const char* tNames[4] = {"Desligado", "2 minutos", "3 minutos", "5 minutos"};
        std::pair<std::string, std::string> opts[3] = {
            {"Cronômetro de debate", tNames[std::max(0, std::min(3, d.timerOption))]},
            {"Modo mediador", d.mediatorMode ? "Ligado" : "Desligado"},
            {"Avatar dos jogadores", g_avatarStyle == 1 ? "Caracterizado" : "Neutro"}
        };
        for (int i = 0; i < 3; i++) {
            int oy = ly + 304 + i * 74;
            bool f = (d.focus == 1 + i);
            if (f) focusGlow(lx + 24, oy, lw - 48, 60, 12, C_FOCUS, t);
            roundedRect(lx + 24, oy, lw - 48, 60, 12, f ? hex(HEX_CARD_TOP) : hex(HEX_ROW_BG), f ? C_FOCUS : C_BORDER, f ? 2 : 1);
            drawText(g_fontUi700, opts[i].first, 20, C_TEXT, lx + 42, oy + 31, 0);
            int vw = textWidth(g_fontUi800, opts[i].second + " ›", 17) + 28;
            roundedRect(lx + lw - 40 - vw, oy + 12, vw, 36, 9, hex(HEX_RES_CHIP_BG), C_RES, 1);
            drawText(g_fontUi800, opts[i].second + " ›", 17, C_CMD, lx + lw - 40 - vw / 2, oy + 31, 1);
            onHit(lx + 24, oy, lw - 48, 60, 601 + i);
        }

        // Coluna direita: PAPÉIS ESPECIAIS (6 switches espaçosos)
        drawText(g_fontDisp800, "PAPÉIS ESPECIAIS", 24, C_ACCENT, rx + 24, ry + 30, 0);
        struct RSpec { const char* ico; const char* name; const char* desc; bool blue; };
        RSpec rspecs[6] = {
            {"v16_shield", "COMANDANTE", "Vê os Espiões (exceto Infiltrado)", true},
            {"v16_shield", "GUARDA-COSTAS", "Vê o Comandante e o Falso Comandante", true},
            {"v16_crosshair", "ASSASSINO", "Tem 1 tiro final no Comandante", false},
            {"v16_mask", "FALSO COMANDANTE", "Engana o Guarda-Costas", false},
            {"v16_eye_off", "INFILTRADO", "Invisível para o Comandante", false},
            {"v16_eye_off", "ESPIÃO CEGO", "Não conhece os outros Espiões", false},
        };
        for (int i = 0; i < 6; i++) {
            int iy = ry + 56 + i * 79;
            bool f = (!d.classicMode && d.focus == 4 + i);
            Uint8 a = d.classicMode ? 80 : 255;
            if (f) focusGlow(rx + 24, iy, rw - 48, 68, 12, C_FOCUS, t);
            roundedRect(rx + 24, iy, rw - 48, 68, 12, hex(HEX_ROW_BG, a), f ? C_FOCUS : hex(HEX_BORDER, a), f ? 2 : 1);

            Color iBg = rspecs[i].blue ? hex(0x132B45, a) : hex(0x361822, a);
            Color iBd = rspecs[i].blue ? hex(HEX_RES, a) : hex(HEX_SPY, a);
            Color iCol = rspecs[i].blue ? hex(HEX_ACCENT, a) : hex(HEX_SPY_TEXT, a);
            roundedRect(rx + 38, iy + 12, 44, 44, 10, iBg, iBd, 1);
            drawSpriteTinted(rspecs[i].ico, rx + 47, iy + 21, 26, 26, iCol, a);

            drawText(g_fontDisp800, rspecs[i].name, 25, hex(HEX_TEXT, a), rx + 96, iy + 24, 0);
            drawText(g_fontUi600, rspecs[i].desc, 15, hex(HEX_TEXT2, a), rx + 96, iy + 49, 0);
            drawSwitchV16(rx + rw - 38, iy + 34, d.rolesOn[i] && !d.classicMode, d.classicMode);
            onHit(rx + 24, iy, rw - 48, 68, 604 + i);
        }
        if (d.classicMode) {
            roundedRect(rx + 64, ry + 266, rw - 128, 48, 24, {8, 13, 21, 245}, C_AMBER, 2);
            drawText(g_fontUi800, "Modo Clássico: papéis especiais desativados", 16, hex(HEX_AMBER_TEXT), rx + rw / 2, ry + 291, 1);
        }

        drawFooter({{"D-Pad", "Navegar"}, {"A", "Alternar"}, {"L/R", "Trocar aba"}, {"+", "Revisar e Iniciar"}}, -1, t);
        return;
    }

    // ==================== ABA 2: 3 · JOGADORES (FOCO TOTAL NO NOME + FOTO PROPORCIONAL 4:5) ====================
    using namespace UiTheme;
    drawText(g_fontDisp800, "ELENCO DA MESA", 30, C_TEXT, MARGIN_X, 102, 0);
    std::string subCount = std::to_string(d.playerCount) + " agentes  ·  " +
                           std::to_string(row.resistance) + " Resistência × " + std::to_string(row.spies) + " Espiões";
    drawText(g_fontUi800, subCount, 18, C_CMD, W - MARGIN_X, 104, 2);

    int n = d.playerCount;
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = (cols == 5) ? 14 : 18;
    int gapY = 16;
    int w = (W - 2 * MARGIN_X - (cols - 1) * gapX) / cols;
    int h = 246;
    int topY = 132;

    for (int i = 0; i < n; i++) {
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int startX = (W - rowW) / 2;
        int x = startX + col * (w + gapX);
        bool f = (d.focus == i);
        int y = topY + r * (h + gapY) + (f ? -5 : 0);
        Uint8 alpha = f ? 255 : 218;

        if (f) focusGlow(x, y, w, h, RADIUS_PLAYER_CARD, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, w, h, RADIUS_PLAYER_CARD, {0, 0, 0, 125}, {0, 0, 0, 0}, 0);

        roundedRectGrad(x, y, w, h, RADIUS_PLAYER_CARD, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT),
                        f ? C_FOCUS : C_BORDER, f ? 3 : 2, alpha);

        std::string nm = d.names[i].empty() ? ("JOGADOR " + std::to_string(i + 1)) : d.names[i];

        if (cols <= 4) {
            // 5-8p: Foto proporcional 4:5 (NUNCA expandida/cortada!) à esquerda + NOME GIGANTE protagonista à direita
            int pad = 12;
            int avH = h - 2 * pad;
            int avW = (cols == 3) ? 168 : 122; // proporção natural ~4:5 sem zoom exagerado!
            drawAgentAvatarV16(x + pad, y + pad, avW, avH, nm, i + 1, alpha, i == 0, d.avatars[i]);

            int ix = x + pad + avW + 16;
            int iw = w - (pad + avW + 16) - 14;
            int namePx = (cols == 3) ? 54 : 44;
            std::string showNm = nm;
            while (showNm.size() > 3 && textWidth(g_fontDisp800, showNm, namePx) > iw) showNm.pop_back();
            drawText(g_fontDisp800, showNm, namePx, hex(HEX_TEXT, alpha), ix, y + h / 2 - (d.isBot[i] ? 16 : 6), 0);

            setColor(f ? C_ACCENT : hex(HEX_BORDER, alpha));
            SDL_Rect accent{ix, y + h / 2 + (d.isBot[i] ? 16 : 24), std::min(64, iw), 3};
            SDL_RenderFillRect(g_ren, &accent);

            if (d.isBot[i]) {
                roundedRect(ix, y + h / 2 + 28, std::min(iw, 94), 28, 8, hex(0x0E3054, 240), C_RES, 1);
                drawSpriteTinted("v16_bot", ix + 8, y + h / 2 + 34, 16, 16, C_CMD);
                drawText(g_fontUi800, "ROBÔ", 14, C_CMD, ix + 30, y + h / 2 + 42, 0);
            }
            if (f) {
                drawText(g_fontUi700, g_avatarStyle == 1 ? "(A) Nome · (-) Foto" : "(A) Nome · (X) Robô",
                         14, C_ACCENT, ix, y + h - 22, 0);
            }
        } else {
            // 9-10p: Card vertical (já tem proporção próxima de 4:5!) com degradê alto e NOME GIGANTE em primeiro plano
            drawAgentAvatarV16(x + 4, y + 4, w - 8, h - 8, nm, i + 1, alpha, i == 0, d.avatars[i]);
            int gradH = 136;
            for (int gy = 0; gy < gradH; gy += 3) {
                float k = float(gy) / float(gradH);
                setColor({5, 8, 14, Uint8(k * k * 250)});
                SDL_Rect strip{x + 4, y + h - 4 - gradH + gy, w - 8, 3};
                SDL_RenderFillRect(g_ren, &strip);
            }
            if (d.isBot[i]) {
                roundedRect(x + w - 84, y + 10, 74, 26, 8, hex(0x0E3054, 240), C_RES, 1);
                drawText(g_fontUi800, "ROBÔ", 13, C_CMD, x + w - 47, y + 23, 1);
            }
            int namePx = 44;
            std::string showNm = nm;
            while (showNm.size() > 3 && textWidth(g_fontDisp800, showNm, namePx) > w - 18) showNm.pop_back();
            drawText(g_fontDisp800, showNm, namePx, hex(HEX_TEXT, alpha), x + w / 2, y + h - (f ? 48 : 34), 1);
            if (f) drawText(g_fontUi700, "(A) Nome · (-) Foto", 14, C_ACCENT, x + w / 2, y + h - 16, 1);
        }
        onHit(x, y, w, h, 400 + i);
    }

    if (g_avatarStyle == 1)
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Editar nome"}, {"-", "Trocar agente"}, {"X", "Robô"}, {"+", "Revisar e Iniciar"}}, -1, t);
    else
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Editar nome"}, {"X", "Robô"}, {"+", "Revisar e Iniciar"}}, -1, t);
}
