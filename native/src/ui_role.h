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

static inline void drawRoleHeaderV16(int doneCount, int totalPlayers) {
    using namespace UiTheme;
    // Cabeçalho dedicado de Reconhecimento (substitui o placar de batalha nesta fase!)
    setColor(hex(HEX_HEADER, 252));
    SDL_Rect bar{0, 0, W, 110};
    SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect ln{0, 109, W, 1};
    SDL_RenderFillRect(g_ren, &ln);

    drawSpriteTinted("v16_eye_off", MARGIN_X, 34, 40, 40, C_ACCENT);
    drawText(g_fontDisp800, "RECONHECIMENTO SECRETO DE PAPÉIS", 34, C_TEXT, MARGIN_X + 54, 44, 0);
    drawText(g_fontUi600, "Apenas quem está com o controle olha para a TV", 16, C_TEXT2, MARGIN_X + 54, 78, 0);

    // Progresso à direita
    std::string pTxt = "AGENTE " + std::to_string(std::min(totalPlayers, doneCount + 1)) + " DE " + std::to_string(totalPlayers);
    int pw = textWidth(g_fontUi800, pTxt, 17) + 32;
    roundedRect(W - MARGIN_X - pw, 36, pw, 38, 19, hex(HEX_RES_CHIP_BG), C_ACCENT, 1);
    drawText(g_fontUi800, pTxt, 17, C_ACCENT, W - MARGIN_X - pw / 2, 56, 1);
}

static inline void renderRoleV16(const RoleViewData& d, double t) {
    using namespace UiTheme;
    int cx = W / 2;
    drawRoleHeaderV16(d.doneCount, d.totalPlayers);

    // ==================== PARTE 1: OLHOS FECHADOS (SEM FOTO, FOCO GIGANTE NO NOME + BOTÃO CLARO) ====================
    if (d.stage == 0) {
        drawText(g_fontDisp800, "TODOS FECHEM OS OLHOS", 74, C_TEXT, cx, 192, 1);
        drawText(g_fontUi700, "Somente quem receber o controle pode olhar para a TV agora.", 22, C_TEXT2, cx, 248, 1);

        // Banner central de destaque: PASSE O CONTROLE PARA [NOME GIGANTE] (sem foto!)
        int bw = 780, bh = 166, bx = cx - bw / 2, by = 296;
        roundedRectGrad(bx, by, bw, bh, 24, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), C_AMBER, 3);
        drawText(g_fontUi800, "PASSE O CONTROLE AGORA PARA", 20, hex(HEX_AMBER_TEXT), cx, by + 38, 1);
        drawText(g_fontDisp800, d.playerName, 84, C_TEXT, cx, by + 108, 1);

        // Botão grande e inequívoco do que apertar
        int btnW = 540, btnH = 66, btnX = cx - btnW / 2, btnY = 500;
        focusGlow(btnX, btnY, btnW, btnH, 16, C_FOCUS, t);
        roundedRectGrad(btnX, btnY, btnW, btnH, 16, hex(HEX_ART_BLUE_TOP), hex(HEX_ART_BLUE_BOT), C_ACCENT, 2);
        drawGlyph(btnX + 36, btnY + btnH / 2, "A");
        drawText(g_fontDisp800, "ESTOU COM O CONTROLE — CONTINUAR", 28, C_TEXT, btnX + 74, btnY + btnH / 2 + 1, 0);

        drawRoleProgressV16(cx, 608, d.doneCount, d.totalPlayers);
        drawFooter({{"A", "Continuar"}, {"-", "Pausar"}}, 0, t);
        return;
    }

    // ==================== PARTE 2: CORTINA HORIZONTAL (FOTO 4:5 À ESQUERDA + NOME GIGANTE À DIREITA) ====================
    if (d.stage == 1) {
        int cw = 920, ch = 416, x = cx - cw / 2, y = 166;
        roundedRect(x + 6, y + 14, cw, ch, 24, {0, 0, 0, 165}, {0, 0, 0, 0}, 0);
        focusGlow(x, y, cw, ch, 24, C_FOCUS, t);
        roundedRectGrad(x, y, cw, ch, 24, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT), C_FOCUS, 3);

        // Retrato proporcional 4:5 perfeitamente enquadrado à esquerda (sem zoom exagerado!)
        int avW = 296, avH = ch - 32;
        drawAgentAvatarV16(x + 16, y + 16, avW, avH, d.playerName, d.seatNum, 255, false, d.avatarIdx);

        // Coluna direita: Sinalização + NOME GIGANTE + Segurar (A)
        int rx = x + 16 + avW + 34;
        int rw = cw - (16 + avW + 34) - 28;

        roundedRect(rx, y + 26, std::min(rw, 384), 36, 18, hex(HEX_RES_CHIP_BG), C_ACCENT, 1);
        drawText(g_fontUi800, "PRÓXIMA TELA: SUA FUNÇÃO SECRETA", 15, C_ACCENT, rx + std::min(rw, 384) / 2, y + 45, 1);

        drawText(g_fontUi800, "VOCÊ É O(A) AGENTE", 18, C_TEXT2, rx, y + 104, 0);
        drawText(g_fontDisp800, d.playerName, 92, C_TEXT, rx, y + 168, 0);

        // Barra de ação Segurar (A) bem destacada na base direita
        int hy = y + ch - 118;
        roundedRect(rx, hy, rw, 94, 16, hex(HEX_HEADER), C_ACCENT, 2);
        drawHoldRing(rx + 56, hy + 47, 32, d.holdProgress, C_FOCUS);
        drawText(g_fontDisp800, "SEGURE (A) PARA VER SUA FUNÇÃO", 30, C_TEXT, rx + 106, hy + 36, 0);
        drawText(g_fontUi600, "Solte o botão para esconder novamente", 17, C_TEXT2, rx + 106, hy + 68, 0);

        drawFooter({{"Segurar A", "Revelar sua função secreta"}, {"-", "Pausar"}}, -1, t);
        return;
    }

    // ==================== PARTE 3: REVELADO (NOME SUPER EVIDENTE + FOTO PROPORCIONAL + FUNÇÃO GRANDE) ====================
    Color topC = d.isRed ? hex(HEX_ROLE_RED_TOP) : hex(HEX_ROLE_BLUE_TOP);
    Color botC = d.isRed ? hex(HEX_ROLE_RED_BOT) : hex(HEX_ROLE_BLUE_BOT);
    Color bdC = d.isRed ? C_SPY : C_RES;
    Color accTxt = d.isRed ? hex(HEX_SPY_SOFT) : hex(HEX_BLUE_SOFT);
    Color embBg = d.isRed ? hex(0x3B121A) : hex(0x102E4F);

    int cardY = 128, cardH = 468;
    int lx = MARGIN_X, lw = 604;
    int rx = lx + lw + 20, rw = W - 2 * MARGIN_X - lw - 20;

    // Card esquerdo: SEU PAPEL
    roundedRect(lx + 4, cardY + 12, lw, cardH, RADIUS_ROLE_CARD, {0, 0, 0, 150}, {0, 0, 0, 0}, 0);
    roundedRectGrad(lx, cardY, lw, cardH, RADIUS_ROLE_CARD, topC, botC, bdC, 3);

    // Cabeçalho: NOME GIGANTE (76px!) em evidência máxima + Emblema do papel
    drawText(g_fontDisp800, d.playerName, 76, C_TEXT, lx + 26, cardY + 52, 0);
    fillCircle(lx + lw - 52, cardY + 52, 32, bdC);
    fillCircle(lx + lw - 52, cardY + 52, 30, embBg);
    drawSpriteTinted(d.roleIcon, lx + lw - 71, cardY + 33, 38, 38, accTxt);

    setColor(Color{bdC.r, bdC.g, bdC.b, 95});
    SDL_Rect hsep{lx + 24, cardY + 100, lw - 48, 1}; SDL_RenderFillRect(g_ren, &hsep);

    // Avatar MAIOR à esquerda (204x268 — proporcional aos da direita!) + Função grande à direita
    Color roleGlaze = d.isRed ? GLAZE_ROLE_RED : GLAZE_ROLE_BLUE;
    int avW = 204, avH = 268;
    drawAgentAvatarV16(lx + 24, cardY + 114, avW, avH, d.playerName, d.seatNum, 255, false, d.avatarIdx, roleGlaze);

    int ix = lx + 24 + avW + 22;
    int iw = lw - (24 + avW + 22) - 24;
    drawText(g_fontUi800, "SUA FUNÇÃO", 16, C_TEXT2, ix, cardY + 128, 0);
    drawText(g_fontDisp800, d.roleTitle, 48, accTxt, ix, cardY + 174, 0);
    drawWrapped(g_fontUi600, d.roleDesc, 20, C_TEXT, ix, cardY + 228, iw, 28, 0);

    // Chip de facção na base do card esquerdo
    roundedRect(lx + 24, cardY + cardH - 58, lw - 48, 38, 10, {8, 13, 21, 220}, bdC, 2);
    drawText(g_fontUi800, d.isRed ? "TIME VERMELHO  ·  ESPIÕES" : "TIME AZUL  ·  A RESISTÊNCIA",
             17, accTxt, lx + lw / 2, cardY + cardH - 38, 1);

    // Card direito: ALIADOS / ESPIÕES CONHECIDOS
    roundedRect(rx + 4, cardY + 12, rw, cardH, RADIUS_ROLE_CARD, {0, 0, 0, 150}, {0, 0, 0, 0}, 0);
    roundedRect(rx, cardY, rw, cardH, RADIUS_ROLE_CARD, hex(HEX_PANEL_DARK, 248), bdC, 3);

    roundedRect(rx + 22, cardY + 20, rw - 44, 50, 12, d.isRed ? C_SPY_DEEP : C_RES_DEEP, bdC, 1);
    drawText(g_fontDisp800, d.knownTitle, 30, accTxt, rx + rw / 2, cardY + 46, 1);

    if (d.known.empty()) {
        drawSpriteTinted(d.isRed ? "v16_eye_off" : "v16_shield", rx + rw / 2 - 48, cardY + 136, 96, 96, accTxt, 175);
        drawWrapped(g_fontUi600, d.knownNote, 21, C_TEXT2, rx + rw / 2, cardY + 266, rw - 88, 30, 1);
    } else {
        int kn = int(d.known.size());
        int kcW = (kn == 1) ? 210 : (kn == 2 ? 186 : (kn == 3 ? 160 : 128));
        int kcH = 294;
        int gap = 14;
        int totalW = kn * kcW + (kn - 1) * gap;
        int sx = rx + (rw - totalW) / 2;
        int ky = cardY + 90;

        Color knownGlaze = GLAZE_KNOWN_SPY;
        for (int i = 0; i < kn; i++) {
            int kx = sx + i * (kcW + gap);
            roundedRect(kx, ky, kcW, kcH, 14, hex(0x141F30), bdC, 2);
            drawAgentAvatarV16(kx + 2, ky + 2, kcW - 4, kcH - 80, d.known[i].name,
                               d.known[i].seatNum, 255, false, d.known[i].avatarIdx, knownGlaze);

            int by = ky + kcH - 76;
            roundedRect(kx + 2, by, kcW - 4, 74, 10, hex(0x090F19), hex(0x090F19), 0);
            std::string knm = d.known[i].name;
            int nPx = (kn <= 2) ? 34 : (kn == 3 ? 28 : 24);
            while (knm.size() > 3 && textWidth(g_fontDisp800, knm, nPx) > kcW - 14) knm.pop_back();
            drawText(g_fontDisp800, knm, nPx, C_TEXT, kx + kcW / 2, by + 26, 1);
            drawText(g_fontUi800, d.known[i].tag, 14, accTxt, kx + kcW / 2, by + 54, 1);
        }
        drawText(g_fontUi700, d.knownNote, 17, C_TEXT2, rx + rw / 2, cardY + cardH - 36, 1);
    }

    // Aviso de sigilo abaixo dos cards
    std::string secTxt = "Só você vê esta tela  ·  os outros desviem o olhar da TV";
    int sw = textWidth(g_fontUi800, secTxt, 18);
    int secX = cx - (sw + 30) / 2;
    drawSpriteTinted("v16_warning", secX, 612, 22, 22, C_AMBER);
    drawText(g_fontUi800, secTxt, 18, hex(HEX_AMBER_TEXT), secX + 30, 623, 0);

    drawFooter({{"A", "Memorizei, esconder"}, {"-", "Pausar"}}, 0, t);
}
