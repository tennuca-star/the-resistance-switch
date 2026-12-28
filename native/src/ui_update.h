// ui_update.h — Modais de atualização/instalação
// Tela desfragmentada (v0.9.8): desenho desta tela mora aqui; componentes
// compartilhados vêm de ui_gfx.h/ui_theme.h. Incluído pelo main.cpp.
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

static void drawInstalling(double t) {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "INSTALANDO ATUALIZAÇÃO", 32, C_TEXT, W / 2, 282, 1);
    drawText(g_fontBody, "Trocando o arquivo do jogo. Não feche o Switch.", 18, C_TEXT2, W / 2, 332, 1);
    int dots = int(t * 2) % 4; std::string d = "Aguarde";
    for (int i = 0; i < dots; i++) d += ".";
    drawText(g_fontBody, d, 17, C_FOCUS, W / 2, 386, 1);
    roundedRect(420, 424, 440, 10, 5, C_CARD, C_CARD, 0);
    int px = 420 + int((sin(t * 2.2) * 0.5 + 0.5) * 320);
    roundedRect(px, 424, 120, 10, 5, C_FOCUS, C_FOCUS, 0);
}

static void drawDownloadModal() {
    drawModalShell(C_FOCUS);
    if (g_updateDone) {
        drawText(g_fontDisplay, "Atualização instalada!", 34, C_GREEN, W / 2, 282, 1);
        drawText(g_fontBody, "Versão v" + g_remoteVersion + " instalada no arquivo do jogo.", 19, C_TEXT, W / 2, 336, 1);
        int resta = std::max(0, 3 - int(elapsedSec() - g_updateDoneAt));
        drawText(g_fontBody, "O jogo reabre sozinho em " + std::to_string(resta) + "s, já na versão nova.", 17, C_TEXT2, W / 2, 372, 1);
        drawModalButton(500, 412, 280, "(A) REABRIR AGORA", true);
        return;
    }
    const char* phase = g_dlStatus.state == DownloadState::Verifying ? "Conferindo o arquivo..."
        : g_dlStatus.state == DownloadState::Installing ? "Instalando a versão nova..." : "Baixando atualização...";
    drawText(g_fontDisplay, phase, 32, C_TEXT, W / 2, 262, 1);
    if (!g_dlStatus.step.empty())
        drawText(g_fontBodyBold, g_dlStatus.step, 19, C_FOCUS, W / 2, 302, 1);
    double frac = g_dlStatus.total > 0 ? double(g_dlStatus.downloaded) / double(g_dlStatus.total) : 0;
    if (frac > 1) frac = 1;
    roundedRect(360, 330, 560, 28, 14, C_CARD, C_LINE, 1);
    if (frac > 0) roundedRect(364, 334, int(552 * frac), 20, 10, C_GREEN, C_GREEN, 0);
    char buf[128];
    snprintf(buf, sizeof(buf), "%.1f de %.1f MB  (%d%%)", g_dlStatus.downloaded / 1048576.0,
             g_dlStatus.total / 1048576.0, int(frac * 100));
    drawText(g_fontBody, buf, 18, C_TEXT2, W / 2, 392, 1);
    drawText(g_fontBody, "Não feche o jogo. O botão de baixo (B) cancela.", 15, C_MUTED, W / 2, 452, 1);
}

static void drawUpdateFailedModal() {
    drawModalShell(hex(UiTheme::HEX_VERMELHO_CLARO_EF4444));
    drawText(g_fontDisplay, "A atualização não deu certo", 32, C_TEXT, W / 2, 262, 1);
    drawText(g_fontBodyBold, g_updateFailStep, 19, C_FOCUS, W / 2, 306, 1);
    // ultima linha util do detalhe (passo/erro exatos), cortada p/ caber
    std::string last = g_updateFailDetail;
    size_t nl = last.find_last_not_of("\n");
    if (nl != std::string::npos) last = last.substr(0, nl + 1);
    size_t p = last.rfind('\n');
    if (p != std::string::npos) last = last.substr(p + 1);
    if (last.size() > 88) last = last.substr(0, 88);
    drawText(g_fontBody, last, 15, C_TEXT2, W / 2, 344, 1);
    drawText(g_fontBody, "Seu jogo atual continua intacto. O log já foi enviado sozinho.", 16, C_TEXT, W / 2, 382, 1);
    drawModalButton(330, 412, 300, "(A) ENVIAR LOG DE NOVO", true);
    drawModalButton(660, 412, 240, "(B) FECHAR", false);
}

static void drawUpdateModal() {
    drawModalShell(C_FOCUS);
    drawText(g_fontDisplay, "Nova versão disponível", 34, C_TEXT, W / 2, 282, 1);
    drawText(g_fontBody, "A v" + g_remoteVersion + " chegou. Baixar agora?", 20, C_TEXT, W / 2, 336, 1);
    drawText(g_fontBody, "Baixa, instala e reabre sozinho na versão nova.", 16, C_TEXT2, W / 2, 370, 1);
    drawModalButton(370, 412, 240, "(A) SIM", true);
    drawModalButton(670, 412, 240, "(B) AGORA NÃO", false);
}

static void drawPendingModal() {
    drawModalShell(C_GREEN);
    if (g_installTimedOut && !g_installDone) {
        drawText(g_fontDisplay, "A instalação demorou demais", 32, C_FOCUS, W / 2, 282, 1);
        drawText(g_fontBody, "Seu jogo atual continua intacto.", 19, C_TEXT, W / 2, 336, 1);
        drawText(g_fontBody, "Veja Rede — diagnóstico ou tente abrir de novo.", 16, C_TEXT2, W / 2, 370, 1);
        drawModalButton(500, 412, 280, "(A) IR AO MENU", true);
        return;
    }
    drawText(g_fontDisplay, "Atualizado para v" + g_pendingVersion + "!", 34, C_GREEN, W / 2, 282, 1);
    drawText(g_fontBody, "Instalado no arquivo do seu atalho.", 19, C_TEXT, W / 2, 336, 1);
    drawText(g_fontBody, "O jogo reabre sozinho já na versão nova.", 17, C_TEXT2, W / 2, 370, 1);
    drawModalButton(500, 412, 280, "(A) REABRIR AGORA", true);
}
