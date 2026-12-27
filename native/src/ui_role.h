// ui_role.h — Tela 3: PAPEL v1.6 (3 partes: Olhos Fechados -> Cortina -> Revelado Azul/Vermelho)
#pragma once
#include "game_core.h"
#include "ui_gfx.h"
#include <string>
#include <vector>

struct KnownPersonV16 {
    std::string name;
    int seatNum = 1;
    int avatarIdx = 0;
    std::string tag; // "SEU ALIADO", "ESPIÃO", "POSSÍVEL COMANDANTE"
};

struct RoleViewData {
    int stage = 0;          // 0 = Olhos Fechados, 1 = Cortina, 2 = Revelado
    std::string playerName;
    int seatNum = 1;
    int avatarIdx = 0;
    int doneCount = 0;
    int totalPlayers = 6;
    double holdProgress = 0.0; // 0.0 .. 1.0 na cortina
    bool isRed = false;
    std::string roleTitle;
    std::string roleIcon = "v16_shield";
    std::string roleDesc;
    std::string knownTitle;
    std::string knownNote;
    std::vector<KnownPersonV16> known;
};

static inline void drawRoleProgressV16(int cx, int y, int doneCount, int totalPlayers) {
    int dotW = 10, dotGap = 7;
    int dotsW = totalPlayers * dotW + std::max(0, totalPlayers - 1) * dotGap;
    std::string txt = std::to_string(doneCount) + " de " + std::to_string(totalPlayers) + " já viram o papel";
    int txtW = textWidth(g_fontUi700, txt, 15);
    int totalW = dotsW + 14 + txtW;
    int x = cx - totalW / 2;
    for (int i = 0; i < totalPlayers; i++) {
        Color c = (i < doneCount) ? C_ACCENT : (i == doneCount ? C_FOCUS : hex(0x2B3A4F));
        fillCircle(x + i * (dotW + dotGap) + dotW / 2, y, (i == doneCount) ? 6 : 4, c);
    }
    drawText(g_fontUi700, txt, 15, C_TEXT2, x + dotsW + 14, y + 1, 0);
}

static inline void renderRoleV16(const RoleViewData& d, double t) {
    int cx = W / 2;

    // ==================== PARTE 1: OLHOS FECHADOS ====================
    if (d.stage == 0) {
        int cyIco = 206;
        fillCircle(cx, cyIco, 74, C_ACCENT);
        fillCircle(cx, cyIco, 71, hex(0x10243C));
        drawSpriteTinted("v16_eye_off", cx - 42, cyIco - 42, 84, 84, C_ACCENT);

        drawText(g_fontDisp800, "TODOS FECHEM OS OLHOS", 68, C_TEXT, cx, 326, 1);
        drawText(g_fontUi700, "Só quem receber o controle pode abrir e olhar para a TV.", 19, C_TEXT2, cx, 376, 1);

        // Pílula "PASSE O CONTROLE PARA [NOME]"
        std::string pre = "PASSE O CONTROLE PARA  ";
        int wPre = textWidth(g_fontUi800, pre, 17);
        int wNm = textWidth(g_fontDisp800, d.playerName, 34);
        int pillW = std::max(380, 74 + wPre + wNm + 34);
        int pillH = 68;
        int px = cx - pillW / 2, py = 420;
        roundedRect(px, py, pillW, pillH, pillH / 2, hex(0x0F1622, 246), C_AMBER, 2);

        // Mini avatar na esquerda da pílula
        if (g_avatarStyle == 1) {
            roundedRect(px + 10, py + 8, 52, 52, 26, hex(0x182334), C_BORDER, 1);
            drawSpriteCover("portrait_" + std::to_string(d.avatarIdx % 10), px + 11, py + 9, 50, 50);
        } else {
            fillCircle(px + 36, py + 34, 25, hex(0x1C2636));
            drawText(g_fontDisp800, agentInitials(d.playerName), 20, hex(0xDCE6F2), px + 36, py + 35, 1);
        }
        int tx = px + 76;
        drawText(g_fontUi800, pre, 17, C_TEXT2, tx, py + 35, 0);
        drawText(g_fontDisp800, d.playerName, 34, C_TEXT, tx + wPre, py + 35, 0);

        drawRoleProgressV16(cx, 536, d.doneCount, d.totalPlayers);
        drawFooter({{"A", "Controle entregue, continuar"}, {"-", "Pausar"}}, 0, t);
        return;
    }

    // ==================== PARTE 2: CORTINA ====================
    if (d.stage == 1) {
        drawRoleProgressV16(cx, 122, d.doneCount, d.totalPlayers);

        int cw = 440, ch = 488, x = cx - cw / 2, y = 148;
        roundedRect(x + 4, y + 12, cw, ch, 18, {0, 0, 0, 140}, {0, 0, 0, 0}, 0);
        focusGlow(x, y, cw, ch, 18, C_FOCUS, t);
        roundedRectGrad(x, y, cw, ch, 18, hex(0x1B2B44), hex(0x101C2E), C_FOCUS, 2);

        // Avatar centrado no topo do card
        int aw = 186, ah = 216;
        drawAgentAvatarV16(cx - aw / 2, y + 22, aw, ah, d.playerName, d.seatNum, 255, false, d.avatarIdx);

        drawText(g_fontUi800, "É A SUA VEZ  ·  SEU PERSONAGEM É", 14, C_MUTED, cx, y + 266, 1);
        drawText(g_fontDisp800, d.playerName, 64, C_TEXT, cx, y + 322, 1);

        // Rodapé interno do card: anel de segurar (A)
        int hy = y + ch - 94;
        setColor(C_BORDER);
        SDL_Rect sep{x + 2, hy, cw - 4, 1}; SDL_RenderFillRect(g_ren, &sep);
        roundedRect(x + 2, hy + 1, cw - 4, 91, 16, hex(0x080D15), hex(0x080D15), 0);

        drawHoldRing(x + 68, hy + 46, 28, d.holdProgress, C_FOCUS);
        drawText(g_fontUi800, "SEGURE (A) PARA VER SEU PAPEL", 17, C_TEXT, x + 114, hy + 36, 0);
        drawText(g_fontUi600, "Solte para esconder de novo", 14, C_TEXT2, x + 114, hy + 60, 0);

        drawFooter({{"Segurar A", "Revelar papel"}, {"-", "Pausar"}}, -1, t);
        return;
    }

    // ==================== PARTE 3: REVELADO (AZUL OU VERMELHO) ====================
    using namespace UiTheme;
    Color topC = d.isRed ? hex(HEX_ROLE_RED_TOP) : hex(HEX_ROLE_BLUE_TOP);
    Color botC = d.isRed ? hex(HEX_ROLE_RED_BOT) : hex(HEX_ROLE_BLUE_BOT);
    Color bdC = d.isRed ? C_SPY : C_RES;
    Color accTxt = d.isRed ? hex(HEX_SPY_SOFT) : hex(HEX_BLUE_SOFT);
    Color embBg = d.isRed ? hex(0x3B121A) : hex(0x102E4F);

    int cardY = 128, cardH = 444;
    int lx = MARGIN_X, lw = 576;
    int rx = 648, rw = 584;

    // Card esquerdo: SEU PAPEL
    roundedRect(lx + 4, cardY + 12, lw, cardH, RADIUS_ROLE_CARD, {0, 0, 0, 140}, {0, 0, 0, 0}, 0);
    roundedRectGrad(lx, cardY, lw, cardH, RADIUS_ROLE_CARD, topC, botC, bdC, 2);

    // Cabeçalho: Nome grande + Emblema do papel
    drawText(g_fontDisp800, d.playerName, FONT_ROLE_REV_NAME, C_TEXT, lx + 26, cardY + 46, 0);
    fillCircle(lx + lw - 52, cardY + 46, 30, bdC);
    fillCircle(lx + lw - 52, cardY + 46, 28, embBg);
    drawSpriteTinted(d.roleIcon, lx + lw - 70, cardY + 28, 36, 36, accTxt);

    setColor(Color{bdC.r, bdC.g, bdC.b, 95});
    SDL_Rect hsep{lx + 24, cardY + 90, lw - 48, 1}; SDL_RenderFillRect(g_ren, &hsep);

    // Meio: Avatar à esquerda (com leve verniz azul/vermelho APENAS na tela secreta) + Papel à direita
    Color roleGlaze = d.isRed ? GLAZE_ROLE_RED : GLAZE_ROLE_BLUE;
    int avW = 166, avH = 218;
    drawAgentAvatarV16(lx + 26, cardY + 114, avW, avH, d.playerName, d.seatNum, 255, false, d.avatarIdx, roleGlaze);

    int ix = lx + 214;
    int iw = lw - 238;
    drawText(g_fontUi800, "SEU PAPEL É", 14, C_TEXT2, ix, cardY + 126, 0);
    drawText(g_fontDisp800, d.roleTitle, FONT_ROLE_REV_ROLE, accTxt, ix, cardY + 166, 0);
    drawWrapped(g_fontUi600, d.roleDesc, FONT_ROLE_REV_DESC, C_TEXT, ix, cardY + 214, iw, 24, 0);

    // Chip de facção na base do card esquerdo
    roundedRect(lx + 26, cardY + cardH - 54, lw - 52, 34, 9, {8, 13, 21, 210}, bdC, 1);
    drawText(g_fontUi800, d.isRed ? "TIME VERMELHO  ·  ESPIÕES" : "TIME AZUL  ·  A RESISTÊNCIA",
             14, accTxt, lx + lw / 2, cardY + cardH - 36, 1);

    // Card direito: ALIADOS / ESPIÕES CONHECIDOS
    roundedRect(rx + 4, cardY + 12, rw, cardH, RADIUS_ROLE_CARD, {0, 0, 0, 140}, {0, 0, 0, 0}, 0);
    roundedRect(rx, cardY, rw, cardH, RADIUS_ROLE_CARD, hex(HEX_PANEL_DARK, 246), bdC, 2);

    roundedRect(rx + 22, cardY + 20, rw - 44, 46, 11, d.isRed ? C_SPY_DEEP : C_RES_DEEP, bdC, 1);
    drawText(g_fontDisp800, d.knownTitle, FONT_ROLE_KNOWN_TTL, accTxt, rx + rw / 2, cardY + 44, 1);

    if (d.known.empty()) {
        drawSpriteTinted(d.isRed ? "v16_eye_off" : "v16_shield", rx + rw / 2 - 44, cardY + 130, 88, 88, accTxt, 170);
        drawWrapped(g_fontUi600, d.knownNote, 18, C_TEXT2, rx + rw / 2, cardY + 250, rw - 96, 26, 1);
    } else {
        int kn = int(d.known.size());
        int kcW = (kn == 1) ? 188 : (kn == 2 ? 168 : (kn == 3 ? 148 : 122));
        int kcH = 266;
        int gap = 14;
        int totalW = kn * kcW + (kn - 1) * gap;
        int sx = rx + (rw - totalW) / 2;
        int ky = cardY + 86;

        Color knownGlaze = GLAZE_KNOWN_SPY;
        for (int i = 0; i < kn; i++) {
            int kx = sx + i * (kcW + gap);
            roundedRect(kx, ky, kcW, kcH, 13, hex(0x141F30), bdC, 2);
            drawAgentAvatarV16(kx + 2, ky + 2, kcW - 4, kcH - 76, d.known[i].name,
                               d.known[i].seatNum, 255, false, d.known[i].avatarIdx, knownGlaze);

            int by = ky + kcH - 72;
            roundedRect(kx + 2, by, kcW - 4, 70, 10, hex(0x090F19), hex(0x090F19), 0);
            std::string knm = d.known[i].name;
            int nPx = (kn <= 2) ? 28 : (kn == 3 ? 25 : 21);
            while (knm.size() > 3 && textWidth(g_fontDisp800, knm, nPx) > kcW - 14) knm.pop_back();
            drawText(g_fontDisp800, knm, nPx, C_TEXT, kx + kcW / 2, by + 25, 1);
            drawText(g_fontUi800, d.known[i].tag, 12, accTxt, kx + kcW / 2, by + 51, 1);
        }
        drawText(g_fontUi700, d.knownNote, 15, C_TEXT2, rx + rw / 2, cardY + cardH - 36, 1);
    }

    // Aviso de sigilo abaixo dos cards
    std::string secTxt = "Só você vê esta tela  ·  os outros desviem o olhar da TV";
    int sw = textWidth(g_fontUi800, secTxt, 16);
    int secX = cx - (sw + 28) / 2;
    drawSpriteTinted("v16_warning", secX, 600, 20, 20, C_AMBER);
    drawText(g_fontUi800, secTxt, 16, hex(0xFBE3A1), secX + 28, 610, 0);

    drawFooter({{"A", "Memorizei, esconder"}, {"-", "Pausar"}}, 0, t);
}
