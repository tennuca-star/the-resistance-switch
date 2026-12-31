// ui_prematch.h — CONFIRA A MESA (v0.18.0): usa o Card-Mestre fiel ao Figma
// (placa escura #111926->#050910, foto limpa sem banho de cor, nome metálico
// gigante, cabeçalho #060B11 e rodapé colorido unificado).
#pragma once

static void drawPreMatchSummary(double t) {
    using namespace game;
    using namespace UiTheme;
    int n = int(g_game.players.size());
    if (n <= 0) return;
    MissionTableRow row{}; missionTable(n, row);

    // Cabeçalho sólido #060B11 + linha #313842 (identidade unificada)
    const int hdrH = 84;
    setColor(hex(0x060B11));
    SDL_Rect hdrBg{0, 0, W, hdrH}; SDL_RenderFillRect(g_ren, &hdrBg);
    setColor(hex(0x313842));
    SDL_Rect hdrLn{0, hdrH - 2, W, 2}; SDL_RenderFillRect(g_ren, &hdrLn);

    drawText(g_fontDisp800, "CONFIRA A MESA", 50, hex(0xFFFFFF), W / 2, 34, 1);
    std::string modeLabel = std::string(g_boardMode ? "MODO TABULEIRO" : "MODO TV") + "  ·  " +
                            (g_game.mode == Mode::Classic ? "CLÁSSICO" : "COMPLETO");
    drawText(g_fontDisp700, modeLabel, 22, hex(HEX_ID_DOURADO), W / 2, 66, 1);

    // Selos grandes de composição da partida (Resistência × Total × Espiões)
    const int badgeY = 98, badgeH = 64, badgeW = 336;
    const int leftX = W / 2 - badgeW - 114, rightX = W / 2 + 114;

    roundedRectGrad(leftX, badgeY, badgeW, badgeH, 16, hex(0x0B345C), hex(0x07203A), hex(HEX_ID_VOTOU), 2);
    drawSpriteTinted("v16_shield", leftX + 18, badgeY + 12, 40, 40, hex(0x7DD3FC));
    drawText(g_fontDisp800, std::to_string(row.resistance) + " AGENTES DA RESISTÊNCIA", 29,
             hex(0xFFFFFF), leftX + 72, badgeY + 33, 0);

    roundedRect(W / 2 - 96, badgeY + 8, 192, 48, 14, hex(HEX_ID_FUNDO), hex(HEX_ID_DOURADO), 2);
    drawText(g_fontDisp800, std::to_string(n) + " JOGADORES", 28, hex(HEX_ID_SELECIONANDO), W / 2, badgeY + 33, 1);

    roundedRectGrad(rightX, badgeY, badgeW, badgeH, 16, hex(0x4A121B), hex(0x250A10), hex(HEX_ID_ALVO), 2);
    drawSpriteTinted("v16_mask", rightX + 18, badgeY + 12, 40, 40, hex(0xFCA5A5));
    drawText(g_fontDisp800, std::to_string(row.spies) + " ESPIÕES INFILTRADOS", 29,
             hex(0xFFFFFF), rightX + 72, badgeY + 33, 0);

    // Grade de agentes usando o COMPONENTE-MESTRE FIGMA (card_quadrado)
    int topCols = (n + 1) / 2;
    const int areaX = 48, areaW = W - 96, areaY = 178, areaH = 456;
    const int gapX = 18, gapY = 18;
    int ch = (areaH - gapY) / 2;
    int cw = std::min(224, (areaW - (topCols - 1) * gapX) / topCols);

    for (int i = 0; i < n; i++) {
        int r = (i < topCols) ? 0 : 1;
        int col = (r == 0) ? i : i - topCols;
        int inRow = (r == 0) ? topCols : n - topCols;
        int rowW = inRow * cw + (inRow - 1) * gapX;
        int px = areaX + (areaW - rowW) / 2 + col * (cw + gapX);
        int py = areaY + r * (ch + gapY);
        const auto& p = g_game.players[i];
        int avIdx = (p.familyId >= 0 && p.familyId < 18) ? g_customAvatar[p.familyId] : (i % 18);

        PlayerBannerSpec banner;
        banner.kind = PlayerBannerKind::Square;
        banner.name = p.name;
        banner.avatarIdx = avIdx;
        banner.seatNum = i + 1;
        banner.goldTag = (i == 0);
        banner.radius = 22;
        banner.border = hex(HEX_ID_BORDA);
        banner.borderW = 3;
        banner.pad = 3;
        banner.namePx = (n <= 8) ? 44 : 38;
        banner.nameY = ch - 30;
        banner.gradientH = 96;
        banner.t = t;
        drawPlayerBanner(px, py, cw, ch, banner);

        if (p.isBot) {
            roundedRect(px + cw - 72, py + 10, 62, 28, 14, hex(0x060B11, 228), hex(HEX_ID_VOTOU), 1);
            drawText(g_fontDisp800, "ROBÔ", 17, hex(0x7DD3FC), px + cw - 41, py + 25, 1);
        }
    }

    // Rodapé colorido unificado (com suporte a toque também)
    addHit(W / 2 - 220, 652, 220, 68, HIT_MODAL_A, 0);
    addHit(W / 2 + 20, 652, 200, 68, HIT_MODAL_B, 0);
    drawFooter({{"A", "Começar partida"}, {"B", "Voltar"}}, 0, t);
}
