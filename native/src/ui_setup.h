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
        // Barra de jogadores (y=108, w=1184, h=58) — limpa, sem texto duplicado acima!
        bool focusPlayers = (d.focus == 0);
        if (focusPlayers) focusGlow(48, 108, 1184, 58, 13, C_FOCUS, t);
        roundedRect(48, 108, 1184, 58, 13, hex(0x0F1622, 246), focusPlayers ? C_FOCUS : C_BORDER, focusPlayers ? 2 : 1);

        drawText(g_fontDisp800, "QUANTAS PESSOAS", 24, C_TEXT, 72, 138, 0);

        int nx0 = 330;
        for (int n = 5; n <= 10; n++) {
            int i = n - 5;
            bool sel = (d.playerCount == n);
            int bx = nx0 + i * 56;
            int by = 119;
            roundedRect(bx, by, 46, 36, 9, sel ? C_RES_DEEP : hex(0x162133), sel ? C_FOCUS : hex(0x33455C), sel ? 2 : 1);
            drawText(g_fontDisp800, std::to_string(n), 23, sel ? C_TEXT : C_TEXT2, bx + 23, by + 19, 1);
            onHit(bx, by, 46, 36, 100 + n);
        }

        // Chips de alta visibilidade à direita: RESISTÊNCIA × ESPIÕES
        std::string rTxt = std::to_string(row.resistance) + " RESISTÊNCIA";
        std::string sTxt = std::to_string(row.spies) + " ESPIÕES";
        int sw = textWidth(g_fontUi800, sTxt, 15) + 26;
        int rw = textWidth(g_fontUi800, rTxt, 15) + 26;
        int sX = 1232 - 22 - sw;
        int rX = sX - 10 - rw;
        roundedRect(rX, 121, rw, 32, 16, hex(0x0E2A47), C_RES, 1);
        drawText(g_fontUi800, rTxt, 15, C_CMD, rX + rw / 2, 138, 1);
        roundedRect(sX, 121, sw, 32, 16, hex(0x3D141D), C_SPY, 1);
        drawText(g_fontUi800, sTxt, 15, hex(0xFF9AA3), sX + sw / 2, 138, 1);

        // 3 Cards de controle (y=190, h=348, folga generosa de 24px acima e abaixo)
        struct CtrlCard {
            const char* ico; const char* t1; const char* t2;
            const char* d1; const char* d2;
            Color artTop; Color artBot; Color icoCol;
        };
        CtrlCard ccards[3] = {
            {"v16_gamepad", "1 CONTROLE", "PASSANDO",
             "Um controle gira de mão em mão", "(Y) aprova  ·  (A) rejeita em segredo",
             hex(0x12406E), hex(0x0B2B4A), hex(0x7FE3FF)},
            {"v16_users", "1 CONTROLE,", "2 PESSOAS",
             "Duas pessoas dividem o controle", "Esquerda aprova  ·  Direita rejeita",
             hex(0x2A2140), hex(0x171126), hex(0xC4B0F0)},
            {"v16_gamepads", "VÁRIOS", "CONTROLES",
             "Cada um no seu controle (até 8)", "Todos votam ao mesmo tempo",
             hex(0x173B2E), hex(0x0B241B), hex(0x7DE8AE)}
        };
        const int cw = 376, ch = 348, gap = 28;
        int sx = (W - (3 * cw + 2 * gap)) / 2;
        for (int i = 0; i < 3; i++) {
            bool sel = (d.controlMode == i);
            bool foc = (d.focus == 1 + i);
            int bx = sx + i * (cw + gap);
            int by = 190 + (foc ? -5 : 0);
            Uint8 alpha = (foc || sel) ? 255 : 196;

            if (foc) focusGlow(bx, by, cw, ch, 16, C_FOCUS, t);
            else roundedRect(bx + 2, by + 10, cw, ch, 16, {0, 0, 0, 110}, {0, 0, 0, 0}, 0);

            Color bd = foc ? C_FOCUS : (sel ? C_ACCENT : C_BORDER);
            roundedRectGrad(bx, by, cw, ch, 16, sel ? hex(0x1E3250) : hex(0x1A2942),
                            hex(0x101C2E), bd, (foc || sel) ? 2 : 1, alpha);

            // Caixa de arte (h=152) + grade 32px + ícone 84x84
            int ax = bx + 16, ay = by + 16, aw = cw - 32, ah = 152;
            roundedRectGrad(ax, ay, aw, ah, 12, ccards[i].artTop, ccards[i].artBot, C_BORDER, 1, alpha);
            drawSceneGrid(ax + 4, ay + 4, aw - 8, ah - 8, 32, hex(0x3A506E, Uint8((50 * int(alpha)) / 255)));
            drawSpriteTinted(ccards[i].ico, ax + (aw - 84) / 2, ay + (ah - 84) / 2, 84, 84, ccards[i].icoCol, alpha);

            if (sel) {
                int bw = 104, bh = 24;
                roundedRect(ax + aw - bw - 10, ay + 10, bw, bh, 6, C_RES, C_RES, 0);
                drawSpriteTinted("v16_check", ax + aw - bw - 2, ay + 15, 14, 14, hex(0x04101F));
                drawText(g_fontUi800, "ESCOLHIDO", 12, hex(0x04101F), ax + aw - bw + 16, ay + 23, 0);
            }

            Color tc = C_TEXT; tc.a = alpha;
            Color sc = hex(0xCBD8E8); sc.a = alpha;
            drawText(g_fontDisp800, ccards[i].t1, 35, tc, bx + cw / 2, by + 202, 1);
            drawText(g_fontDisp800, ccards[i].t2, 35, tc, bx + cw / 2, by + 234, 1);
            drawText(g_fontUi600, ccards[i].d1, 16, sc, bx + cw / 2, by + 280, 1);
            drawText(g_fontUi700, ccards[i].d2, 15, C_CMD, bx + cw / 2, by + 306, 1);
            onHit(bx, by, cw, ch, 200 + i);
        }

        // Barra inferior: VOTO DA EQUIPE (y=564, h=76, botões compactos 130x36)
        bool focusVote = (d.focus == 4);
        if (focusVote) focusGlow(48, 564, 1184, 76, 14, C_FOCUS, t);
        roundedRect(48, 564, 1184, 76, 14, hex(0x0F1622, 246), focusVote ? C_FOCUS : C_BORDER, focusVote ? 2 : 1);
        drawText(g_fontDisp800, "VOTO DA EQUIPE", 25, C_TEXT, 74, 591, 0);
        drawText(g_fontUi600, "Oculto até revelar ou visível na hora", 15, C_TEXT2, 74, 617, 0);

        int optY = 584, optH = 36;
        // SECRETO (compacto 132x36)
        roundedRect(934, optY, 132, optH, 10, d.secretVote ? C_RES_DEEP : hex(0x162133), d.secretVote ? C_ACCENT : hex(0x3B4D64), d.secretVote ? 2 : 1);
        drawSpriteTinted("v16_lock", 950, optY + 9, 18, 18, d.secretVote ? C_ACCENT : C_TEXT2);
        drawText(g_fontUi800, "SECRETO", 14, d.secretVote ? C_TEXT : C_TEXT2, 976, optY + 19, 0);
        onHit(934, optY, 132, optH, 300);

        // ABERTO (compacto 128x36)
        roundedRect(1078, optY, 128, optH, 10, !d.secretVote ? C_RES_DEEP : hex(0x162133), !d.secretVote ? C_ACCENT : hex(0x3B4D64), !d.secretVote ? 2 : 1);
        drawSpriteTinted("v16_eye", 1094, optY + 9, 18, 18, !d.secretVote ? C_ACCENT : C_TEXT2);
        drawText(g_fontUi800, "ABERTO", 14, !d.secretVote ? C_TEXT : C_TEXT2, 1120, optY + 19, 0);
        onHit(1078, optY, 128, optH, 301);

        drawFooter({{"D-Pad", "Escolher"}, {"A", "Selecionar"}, {"L/R", "Trocar aba"}, {"+", "Iniciar partida"}}, -1, t);
        return;
    }

    // ==================== ABA 1: 2 · REGRAS ====================
    if (d.tab == 1) {
        int lx = 48, ly = 108, lw = 598, lh = 536;
        int rx = lx + lw + 24, ry = 108, rw = 562, rh = 536;

        roundedRect(lx, ly, lw, lh, 16, hex(0x0F1622, 246), C_BORDER, 1);
        roundedRect(rx, ry, rw, rh, 16, hex(0x0F1622, 246), C_BORDER, 1);

        // Resumo limpo de 1 linha (sem dica desnecessária!)
        roundedRect(lx + 24, ly + 20, lw - 48, 48, 10, hex(0x0A101B), C_BORDER, 1);
        std::string sP = std::to_string(d.playerCount) + " JOGADORES   ·   ";
        std::string sR = std::to_string(row.resistance) + " RESISTÊNCIA";
        std::string sDot = "   ·   ";
        std::string sS = std::to_string(row.spies) + " ESPIÕES";
        int wp = textWidth(g_fontDisp800, sP, 23);
        int wr = textWidth(g_fontDisp800, sR, 23);
        int wd = textWidth(g_fontDisp800, sDot, 23);
        int ws = textWidth(g_fontDisp800, sS, 23);
        int sx0 = lx + (lw - (wp + wr + wd + ws)) / 2;
        drawText(g_fontDisp800, sP, 23, C_TEXT, sx0, ly + 45, 0);
        drawText(g_fontDisp800, sR, 23, C_CMD, sx0 + wp, ly + 45, 0);
        drawText(g_fontDisp800, sDot, 23, C_MUTED, sx0 + wp + wr, ly + 45, 0);
        drawText(g_fontDisp800, sS, 23, hex(0xFF9AA3), sx0 + wp + wr + wd, ly + 45, 0);

        // MODO DE JOGO (CLÁSSICO / COMPLETO) — cards mais proporcionais (h=88)
        drawText(g_fontDisp800, "MODO DE JOGO", 21, C_ACCENT, lx + 24, ly + 96, 0);
        int mw = (lw - 48 - 14) / 2, mh = 88, my = ly + 116;
        bool fMode = (d.focus == 0);
        if (fMode) focusGlow(lx + 24 + (d.classicMode ? 0 : mw + 14), my, mw, mh, 12, C_FOCUS, t);

        roundedRect(lx + 24, my, mw, mh, 12, d.classicMode ? C_RES_DEEP : hex(0x162133),
                    d.classicMode ? C_ACCENT : C_BORDER, d.classicMode ? 2 : 1);
        drawText(g_fontDisp800, "CLÁSSICO", 28, d.classicMode ? C_TEXT : C_TEXT2, lx + 24 + mw / 2, my + 34, 1);
        drawText(g_fontUi600, "Blefe puro, sem papéis", 14, C_TEXT2, lx + 24 + mw / 2, my + 62, 1);

        roundedRect(lx + 24 + mw + 14, my, mw, mh, 12, !d.classicMode ? C_RES_DEEP : hex(0x162133),
                    !d.classicMode ? C_ACCENT : C_BORDER, !d.classicMode ? 2 : 1);
        drawText(g_fontDisp800, "COMPLETO", 28, !d.classicMode ? C_TEXT : C_TEXT2, lx + 24 + mw + 14 + mw / 2, my + 34, 1);
        drawText(g_fontUi600, "6 papéis especiais", 14, C_TEXT2, lx + 24 + mw + 14 + mw / 2, my + 62, 1);
        onHit(lx + 24, my, lw - 48, mh, 600);

        // TEMPO E AJUDA — 3 linhas limpas com valor em destaque
        drawText(g_fontDisp800, "TEMPO E VISUAL", 20, C_ACCENT, lx + 24, ly + 224, 0);
        const char* tNames[4] = {"Desligado", "2 minutos", "3 minutos", "5 minutos"};
        std::pair<std::string, std::string> opts[3] = {
            {"Cronômetro de debate", tNames[std::max(0, std::min(3, d.timerOption))]},
            {"Modo mediador", d.mediatorMode ? "Ligado" : "Desligado"},
            {"Avatar dos jogadores", g_avatarStyle == 1 ? "Caracterizado" : "Neutro"}
        };
        for (int i = 0; i < 3; i++) {
            int oy = ly + 242 + i * 52;
            bool f = (d.focus == 1 + i);
            if (f) focusGlow(lx + 24, oy, lw - 48, 44, 9, C_FOCUS, t);
            roundedRect(lx + 24, oy, lw - 48, 44, 9, f ? hex(0x1C2C46) : hex(0x141F30), f ? C_FOCUS : C_BORDER, f ? 2 : 1);
            drawText(g_fontUi700, opts[i].first, 16, C_TEXT, lx + 40, oy + 23, 0);
            int vw = textWidth(g_fontUi800, opts[i].second + " ›", 14) + 22;
            roundedRect(lx + lw - 38 - vw, oy + 8, vw, 28, 7, hex(0x0E2A47), C_RES, 1);
            drawText(g_fontUi800, opts[i].second + " ›", 14, C_CMD, lx + lw - 38 - vw / 2, oy + 23, 1);
            onHit(lx + 24, oy, lw - 48, 44, 601 + i);
        }

        // AGENTES POR RODADA — 5 mini-pílulas legíveis à distância
        drawText(g_fontDisp800, "AGENTES POR RODADA", 20, C_ACCENT, lx + 24, ly + 414, 0);
        int pw = (lw - 48 - 4 * 10) / 5;
        int py = ly + 432;
        for (int m = 0; m < 5; m++) {
            int px = lx + 24 + m * (pw + 10);
            bool twoFails = (d.playerCount >= 7 && m == 3);
            roundedRect(px, py, pw, 52, 10, twoFails ? hex(0x2D2212) : hex(0x141F30), twoFails ? C_AMBER : C_BORDER, 1);
            drawText(g_fontUi800, "R" + std::to_string(m + 1), 13, twoFails ? hex(0xFBE3A1) : C_MUTED, px + pw / 2, py + 16, 1);
            drawText(g_fontDisp800, std::to_string(row.missions[m]), 25, C_TEXT, px + pw / 2, py + 38, 1);
        }
        if (d.playerCount >= 7) {
            drawText(g_fontUi800, "Rodada 4: exige 2 sabotagens para falhar", 14, hex(0xFBE3A1), lx + lw / 2, ly + 506, 1);
        }

        // Coluna direita: PAPÉIS ESPECIAIS (6 switches compactos)
        drawText(g_fontDisp800, "PAPÉIS ESPECIAIS", 21, C_ACCENT, rx + 24, ry + 28, 0);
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
            int iy = ry + 54 + i * 77;
            bool f = (!d.classicMode && d.focus == 4 + i);
            Uint8 a = d.classicMode ? 80 : 255;
            if (f) focusGlow(rx + 24, iy, rw - 48, 66, 11, C_FOCUS, t);
            roundedRect(rx + 24, iy, rw - 48, 66, 11, hex(0x141F30, a), f ? C_FOCUS : hex(0x2B3A4F, a), f ? 2 : 1);

            Color iBg = rspecs[i].blue ? hex(0x132B45, a) : hex(0x361822, a);
            Color iBd = rspecs[i].blue ? hex(0x2E9BFF, a) : hex(0xE0333F, a);
            Color iCol = rspecs[i].blue ? hex(0x7FE3FF, a) : hex(0xFF9AA3, a);
            roundedRect(rx + 38, iy + 13, 40, 40, 9, iBg, iBd, 1);
            drawSpriteTinted(rspecs[i].ico, rx + 46, iy + 21, 24, 24, iCol, a);

            drawText(g_fontDisp800, rspecs[i].name, 22, hex(0xF4F8FC, a), rx + 92, iy + 24, 0);
            drawText(g_fontUi600, rspecs[i].desc, 13, hex(0xB9C9DA, a), rx + 92, iy + 47, 0);
            drawSwitchV16(rx + rw - 38, iy + 33, d.rolesOn[i] && !d.classicMode, d.classicMode);
            onHit(rx + 24, iy, rw - 48, 66, 604 + i);
        }
        if (d.classicMode) {
            roundedRect(rx + 74, ry + 266, rw - 148, 44, 22, {8, 13, 21, 244}, C_AMBER, 2);
            drawText(g_fontUi800, "Modo Clássico: papéis especiais desativados", 14, hex(0xFBE3A1), rx + rw / 2, ry + 289, 1);
        }

        drawFooter({{"D-Pad", "Navegar"}, {"A", "Alternar"}, {"L/R", "Trocar aba"}, {"+", "Iniciar partida"}}, -1, t);
        return;
    }

    // ==================== ABA 2: 3 · JOGADORES ====================
    // Cabeçalho limpo sem caixa pesada repetitiva
    drawText(g_fontDisp800, "ELENCO DA MESA", 26, C_TEXT, 48, 114, 0);
    std::string subCount = std::to_string(d.playerCount) + " agentes ativos  ·  " +
                           std::to_string(row.resistance) + " Resistência × " + std::to_string(row.spies) + " Espiões";
    drawText(g_fontUi700, subCount, 15, C_CMD, W - 48, 115, 2);

    int n = d.playerCount;
    int cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    int topCount = (n + 1) / 2;
    int botCount = n - topCount;
    int gapX = 18, gapY = 18;
    int w = (cols == 3) ? 382 : (cols == 4 ? 282 : 222);
    int h = 238;
    int topY = 144;

    for (int i = 0; i < n; i++) {
        int r = (i < topCount) ? 0 : 1;
        int col = (r == 0) ? i : (i - topCount);
        int rowCount = (r == 0) ? topCount : botCount;
        int rowW = rowCount * w + (rowCount - 1) * gapX;
        int startX = (W - rowW) / 2;
        int x = startX + col * (w + gapX);
        bool f = (d.focus == i);
        int y = topY + r * (h + gapY) + (f ? -5 : 0);
        Uint8 alpha = f ? 255 : 204;

        if (f) focusGlow(x, y, w, h, 14, C_FOCUS, t);
        else roundedRect(x + 2, y + 8, w, h, 14, {0, 0, 0, 110}, {0, 0, 0, 0}, 0);

        roundedRectGrad(x, y, w, h, 14, hex(0x1C2C46), hex(0x111D2F), f ? C_FOCUS : C_BORDER, f ? 2 : 1, alpha);

        int strip = (w < 240) ? 84 : (w < 300 ? 110 : 146);
        std::string nm = d.names[i].empty() ? ("JOGADOR " + std::to_string(i + 1)) : d.names[i];
        drawAgentAvatarV16(x + 2, y + 2, strip - 2, h - 4, nm, i + 1, alpha, i == 0, d.avatars[i]);

        int ix = x + strip + 16;
        int iw = w - strip - 26;
        int namePx = (w >= 350) ? 46 : (w >= 260 ? 36 : 29);
        while (nm.size() > 3 && textWidth(g_fontDisp800, nm, namePx) > iw) nm.pop_back();
        drawText(g_fontDisp800, nm, namePx, hex(0xF4F8FC, alpha), ix, y + 54, 0);

        // Linha sutil de hierarquia abaixo do nome
        setColor(f ? C_ACCENT : hex(0x2B3A4F, alpha));
        SDL_Rect accent{ix, y + 82, std::min(48, iw), 2};
        SDL_RenderFillRect(g_ren, &accent);

        // Chip compacto de tipo (HUMANO / ROBÔ) — não ocupa a largura inteira!
        bool bot = d.isBot[i];
        Color stBg = bot ? hex(0x0E3054) : hex(0x131D2D);
        Color stBd = bot ? C_RES : hex(0x3B4D64);
        Color stCol = bot ? C_CMD : C_TEXT2;
        int chipW = std::min(iw, bot ? 92 : 108);
        roundedRect(ix, y + 98, chipW, 28, 8, stBg, stBd, 1);
        drawSpriteTinted(bot ? "v16_bot" : "v16_users", ix + 8, y + 104, 16, 16, stCol);
        drawText(g_fontUi800, bot ? "ROBÔ" : "HUMANO", 13, stCol, ix + 29, y + 112, 0);

        // Dica sutil apenas no card focado
        if (f && w >= 260) {
            drawText(g_fontUi600, g_avatarStyle == 1 ? "(A) Nome · (-) Agente" : "(A) Nome · (X) Robô",
                     13, hex(0x7FA4C8), ix, y + h - 24, 0);
        }
        onHit(x, y, w, h, 400 + i);
    }

    if (g_avatarStyle == 1)
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Editar nome"}, {"-", "Trocar agente"}, {"X", "Robô"}, {"L/R", "Trocar aba"}, {"+", "Iniciar"}}, -1, t);
    else
        drawFooter({{"D-Pad", "Escolher"}, {"A", "Editar nome"}, {"X", "Humano / Robô"}, {"L/R", "Trocar aba"}, {"+", "Iniciar"}}, -1, t);
}
