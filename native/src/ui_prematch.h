// ui_prematch.h — Revisão da mesa antes da distribuição de papéis.
// v0.14.4: recriação da referência aprovada pelo Thiago (outra IA):
// badges com ícone, selo central de jogadores, cards com brilho azul,
// nome gigante em faixa dedicada, rodapé em cápsula.
#pragma once

static void drawPreMatchSummary(double t) {
    (void)t;
    using namespace game;
    int n = int(g_game.players.size());
    if (n <= 0) return;
    MissionTableRow row{}; missionTable(n, row);

    drawText(g_fontDisplay, "CONFIRA A MESA", 58, C_TEXT, W / 2, 62, 1);
    drawText(g_fontBody, "Confirme os jogadores antes da distribuição dos papéis",
             21, C_MUTED, W / 2, 98, 1);

    // Badges: agentes (azul) · total (neutro) · espiões (vermelho).
    const int badgeY = 122, badgeH = 76, badgeW = 330;
    const int leftX = W / 2 - badgeW - 118, rightX = W / 2 + 118;
    for (int i = 3; i >= 1; i--) {  // brilho suave em contornos
        Color glow = C_RES; glow.a = Uint8(28 * i);
        roundedRect(leftX - i * 3, badgeY - i * 3, badgeW + i * 6, badgeH + i * 6, 18, glow, glow, 1);
        Color glowR = C_SPY; glowR.a = Uint8(28 * i);
        roundedRect(rightX - i * 3, badgeY - i * 3, badgeW + i * 6, badgeH + i * 6, 18, glowR, glowR, 1);
    }
    roundedRect(leftX, badgeY, badgeW, badgeH, 16, C_RES_DEEP, C_RES, 2);
    drawSprite("v16_shield", leftX + 18, badgeY + 14, 48);
    drawText(g_fontDisplay, std::to_string(row.resistance) + " AGENTES", 34, C_TEXT,
             leftX + 82, badgeY + 30, 0);
    drawText(g_fontBodyBold, "RESISTÊNCIA", 16, C_CMD, leftX + 84, badgeY + 56, 0);

    roundedRect(W / 2 - 92, badgeY + 16, 184, 44, 12, C_HEADER, C_MUTED, 1);
    drawText(g_fontDisplay, std::to_string(n) + " JOGADORES", 22, C_MUTED, W / 2, badgeY + 39, 1);

    roundedRect(rightX, badgeY, badgeW, badgeH, 16, C_SPY_DEEP, C_SPY, 2);
    drawSprite("v16_eye", rightX + 18, badgeY + 14, 48);
    drawText(g_fontDisplay, std::to_string(row.spies) + " ESPIÕES", 34, C_TEXT,
             rightX + 82, badgeY + 30, 0);
    drawText(g_fontBodyBold, "INFILTRADOS", 16,
             hex(UiTheme::HEX_VERMELHO_GELO_FCA5A5), rightX + 84, badgeY + 56, 0);

    // Grade em 2 linhas, linha incompleta centrada.
    int topCols = (n + 1) / 2;
    const int areaX = 64, areaW = W - 128, areaY = 224, areaH = 404;
    const int gapX = 20, gapY = 20;
    int ch = (areaH - gapY) / 2;
    // Card mais vertical: a foto preenche com foco na pessoa.
    int cw = std::min((areaW - (topCols - 1) * gapX) / topCols, ch * 98 / 100);

    for (int i = 0; i < n; i++) {
        int r = (i < topCols) ? 0 : 1;
        int col = (r == 0) ? i : i - topCols;
        int inRow = (r == 0) ? topCols : n - topCols;
        int rowW = inRow * cw + (inRow - 1) * gapX;
        int px = areaX + (areaW - rowW) / 2 + col * (cw + gapX);
        int py = areaY + r * (ch + gapY);
        const auto& p = g_game.players[i];

        drawCardShadow(px + 1, py, cw, ch, 14, 140, 6);
        roundedRectGrad(px, py, cw, ch, 14, hex(UiTheme::HEX_CARD_TOP_1D4561),
                        hex(UiTheme::HEX_CARD_BOT_0C1A26), hex(UiTheme::HEX_CARD_BORDER_4E7491), 2);
        // Foto inteira, sem esticar nem cortar o rosto.
        const int stripH = ch * 26 / 100;
        int photoH = ch - stripH - 8;
        // Foto PREENCHE a área do card, foco no rosto.
        drawSpriteCoverRounded(playerPortraitKey(p), px + 4, py + 4, cw - 8, photoH, 12, 255, 0.52);
        // Faixa do nome.
        setColor({10, 22, 34, 235});
        SDL_Rect strip{px + 3, py + ch - stripH - 3, cw - 6, stripH};
        SDL_RenderFillRect(g_ren, &strip);
        setColor(hex(UiTheme::HEX_CARD_BORDER_4E7491));
        SDL_Rect line{px + 3, py + ch - stripH - 3, cw - 6, 1};
        SDL_RenderFillRect(g_ren, &line);
        drawPlayerName(p.name, 40, C_TEXT, px + cw / 2, py + ch - stripH / 2 - 4, cw - 20, 1);
        // Assento: quadrado arredondado no canto.
        roundedRect(px + 10, py + 10, 36, 36, 8, C_HEADER, hex(UiTheme::HEX_CARD_BORDER_4E7491), 1);
        drawText(g_fontDisplay, std::to_string(i + 1), 24, C_TEXT, px + 28, py + 29, 1);
    }

    // Rodapé em cápsula central.
    const int capW = 430, capH = 52, capX = (W - capW) / 2, capY = H - capH - 14;
    roundedRect(capX, capY, capW, capH, 26, C_HEADER, hex(UiTheme::HEX_CARD_BORDER_4E7491), 1);
    roundedRect(capX + 52, capY + 10, 32, 32, 16, hex(UiTheme::HEX_VERDE_2ECC71), hex(UiTheme::HEX_VERDE_2ECC71), 1);
    drawText(g_fontDisplay, "A", 22, C_BG, capX + 68, capY + 27, 1);
    drawText(g_fontBodyBold, "Começar", 22, C_TEXT, capX + 96, capY + 27, 0);
    roundedRect(capX + 238, capY + 10, 32, 32, 16, hex(UiTheme::HEX_VERMELHO_E74C3C), hex(UiTheme::HEX_VERMELHO_E74C3C), 1);
    drawText(g_fontDisplay, "B", 22, C_TEXT, capX + 254, capY + 27, 1);
    drawText(g_fontBodyBold, "Voltar", 22, C_TEXT, capX + 282, capY + 27, 0);
}
