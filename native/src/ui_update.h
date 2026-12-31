// ui_update.h — Atualização simples (v0.9.9): uma barrinha e pronto.
// Sem log na tela: diagnostico continua gravado em arquivo, em silencio.
// Fluxo: procurando -> nova versao / ja e a mais nova / erro simples ->
// baixando (barra + %) -> instalando -> reabre sozinho na versao nova.
#pragma once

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

// A barrinha unica: frac 0..1, ou -1 = indeterminada (procurando).
static void drawProgressBar(double t, double frac) {
    roundedRect(360, 352, 560, 28, 14, C_CARD, C_LINE, 1);
    if (frac < 0) {
        int px = 364 + int((sin(t * 2.2) * 0.5 + 0.5) * 412);
        roundedRect(px, 356, 140, 20, 10, C_FOCUS, C_FOCUS, 0);
    } else {
        if (frac > 1) frac = 1;
        if (frac > 0) roundedRect(364, 356, int(552 * frac), 20, 10, C_GREEN, C_GREEN, 0);
        drawText(g_fontBodyBold, std::to_string(int(frac * 100)) + "%", 20, C_TEXT, W / 2, 412, 1);
    }
}

static void drawCheckingModal(double t) {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "Procurando atualização...", 32, C_TEXT, W / 2, 300, 1);
    drawProgressBar(t, -1);
}

static void drawUpToDateModal() {
    drawModalShell(C_GREEN);
    drawText(g_fontDisplay, "Você já está na versão mais nova", 32, C_GREEN, W / 2, 300, 1);
    drawText(g_fontBody, std::string("Versão atual: v") + kVersion + "  ·  Conteúdo v" + std::to_string(g_content.versao), 19, C_TEXT, W / 2, 348, 1);
    drawModalButton(500, 412, 280, "(A) ENTENDI", true);
}

static void drawCheckFailedModal() {
    drawModalShell(hex(UiTheme::HEX_VERMELHO_CLARO_EF4444));
    drawText(g_fontDisplay, "Não consegui verificar agora", 32, C_TEXT, W / 2, 300, 1);
    drawText(g_fontBody, "Confira a internet do Switch e tente de novo.", 19, C_TEXT2, W / 2, 348, 1);
    drawModalButton(330, 412, 300, "(A) TENTAR DE NOVO", true);
    drawModalButton(660, 412, 240, "(B) FECHAR", false);
}

static void drawInstalling(double t) {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "Instalando atualização...", 32, C_TEXT, W / 2, 300, 1);
    drawProgressBar(t, -1);
    drawText(g_fontBody, "Não feche o Switch.", 17, C_TEXT2, W / 2, 452, 1);
}

static void drawDownloadModal(double t) {
    drawModalShell(C_FOCUS);
    if (g_updateDone) {
        drawText(g_fontDisplay, "Atualização instalada!", 34, C_GREEN, W / 2, 290, 1);
        drawWrapped(g_fontBody, "O jogo vai fechar — abra novamente pela Home do Switch para jogar a nova versão.", 19, C_TEXT, W / 2, 338, 620, 26, 1);
        drawModalButton(490, 416, 300, "(A) FECHAR JOGO", true);
        return;
    }
    const char* phase = g_dlStatus.state == DownloadState::Verifying ? "Conferindo o arquivo..."
        : g_dlStatus.state == DownloadState::Installing ? "Instalando atualização..." : "Baixando atualização...";
    drawText(g_fontDisplay, phase, 32, C_TEXT, W / 2, 300, 1);
    double frac = g_dlStatus.total > 0 ? double(g_dlStatus.downloaded) / double(g_dlStatus.total) : -1;
    if (g_dlStatus.state != DownloadState::Downloading) frac = -1;
    drawProgressBar(t, frac);
    drawText(g_fontBody, "Não feche o jogo. (B) cancela.", 15, C_MUTED, W / 2, 452, 1);
}

static void drawUpdateFailedModal() {
    drawModalShell(hex(UiTheme::HEX_VERMELHO_CLARO_EF4444));
    drawText(g_fontDisplay, "A atualização não deu certo", 32, C_TEXT, W / 2, 300, 1);
    drawText(g_fontBody, "Seu jogo atual continua intacto.", 19, C_TEXT2, W / 2, 348, 1);
    drawModalButton(330, 412, 300, "(A) TENTAR DE NOVO", true);
    drawModalButton(660, 412, 240, "(B) FECHAR", false);
}

static void drawUpdateModal() {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "Nova versão disponível", 34, C_TEXT, W / 2, 290, 1);
    drawText(g_fontBody, "A v" + g_remoteVersion + " chegou. Baixar e instalar agora?", 20, C_TEXT, W / 2, 340, 1);
    drawModalButton(370, 412, 240, "(A) SIM", true);
    drawModalButton(670, 412, 240, "(B) AGORA NÃO", false);
}

static void drawPendingModal() {
    drawModalShell(C_GREEN);
    if (g_installTimedOut && !g_installDone) {
        drawText(g_fontDisplay, "A instalação demorou demais", 32, C_FOCUS, W / 2, 300, 1);
        drawText(g_fontBody, "Seu jogo atual continua intacto.", 19, C_TEXT, W / 2, 348, 1);
        drawModalButton(500, 412, 280, "(A) IR AO MENU", true);
        return;
    }
    drawText(g_fontDisplay, "Atualizado para v" + g_pendingVersion + "!", 34, C_GREEN, W / 2, 290, 1);
    drawWrapped(g_fontBody, "O jogo vai fechar — abra novamente pela Home do Switch para jogar a nova versão.", 19, C_TEXT, W / 2, 338, 620, 26, 1);
    drawModalButton(490, 416, 300, "(A) FECHAR JOGO", true);
}
