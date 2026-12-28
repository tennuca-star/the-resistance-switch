// ui_intro.h — Intro, tutorial e teste de controles
// Tela desfragmentada (v0.9.8): desenho desta tela mora aqui; componentes
// compartilhados vêm de ui_gfx.h/ui_theme.h. Incluído pelo main.cpp.
#pragma once

static void drawIntro(double t) {
    double el = std::max(0.0, t - g_introStart);
    if (!g_introSoundPlayed) { g_introSoundPlayed = true; g_sfx.play(Sfx::Intro); g_vib.pulseAll(VibPattern::Short); }
    double p = std::min(1.0, el / 0.85);
    double ease = 1.0 - (1.0 - p) * (1.0 - p) * (1.0 - p);
    int leftX = int(-140 + (W / 2 - 220 + 140) * ease);
    int rightX = int(W + 20 - (W + 20 - (W / 2 + 80)) * ease);
    drawSprite("resistance_shield", leftX, 200, 140);
    drawSprite("spy_mask", rightX, 200, 140);
    if (el > 0.65) {
        double flash = std::max(0.0, 1.0 - (el - 0.65) / 0.45);
        if (flash > 0.01) {
            Color fl = C_FOCUS; fl.a = Uint8(flash * 140);
            fillCircle(W / 2, 270, int(180 + (1.0 - flash) * 160), fl);
        }
        drawText(g_fontDisplay, "THE RESISTANCE", 68, C_TEXT, W / 2, 404, 1);
        drawText(g_fontBodyBold, "CONSELHO DE GUERRA", 22, C_FOCUS, W / 2, 458, 1);
    }
    drawText(g_fontBody, "Aperte (A) para pular", 16, C_MUTED, W / 2, 650, 1);
    if (el >= 2.0) g_introActive = false;
}

static void drawTutorialOverlay() {
    addHit(0, 0, W, H, HIT_BLOCK, 0);
    setColor({6, 9, 14, 238}); SDL_Rect full{0, 0, W, H}; SDL_RenderFillRect(g_ren, &full);
    roundedRect(140, 82, 1000, 536, 18, C_PANEL, C_FOCUS, 3);
    drawMetalRivets(140, 82, 1000, 536);
    struct TStep { const char* badge; const char* title; const char* body; const char* spr; Color col; };
    TStep steps[3] = {
        {"PASSO 1 DE 3  •  SEU TIME", "QUEM É VOCÊ NA MESA?",
         "Todos recebem um papel secreto (segure A por 0,65s). Time Azul (Resistência) quer vencer 3 missões. Time Vermelho (Espiões) quer sabotar 3 missões sem ser descoberto!",
         "resistance_shield", C_RES},
        {"PASSO 2 DE 3  •  VOTAÇÃO NA SALA", "DEBATA, ACUSE E VOTE!",
         "Em cada rodada, o Líder escolhe quem vai na missão. Todo mundo vota se APROVA ou REJEITA. O voto é aberto no final para a galera descobrir quem está mentindo!",
         "leader_crown", C_FOCUS},
        {"PASSO 3 DE 3  •  MISSÃO SECRETA", "SUCESSO OU SABOTAGEM!",
         "Apenas quem foi na missão joga uma carta secreta. A Resistência sempre envia SUCESSO. Espiões podem SABOTAR! As cartas são embaralhadas para manter o mistério.",
         "card_sabotage", C_SPY},
    };
    const auto& st = steps[g_tutorialStep % 3];
    roundedRect(430, 110, 420, 34, 17, C_HEADER, st.col, 2);
    drawText(g_fontBodyBold, st.badge, 15, st.col, W / 2, 128, 1);
    drawSprite(st.spr, W / 2 - 74, 166, 148);
    drawText(g_fontDisplay, st.title, 36, C_TEXT, W / 2, 356, 1);
    drawWrapped(g_fontBody, st.body, 22, C_TEXT2, W / 2, 412, 860, 32, 1);
    drawFooter({{"A", g_tutorialStep < 2 ? "Próximo passo" : "Entendi!"}, {"B", "Fechar"}}, 0, elapsedSec());
}

static void drawPadTest(double t) {
    drawPanelShell("TESTE E MAPA DE CONTROLES (AO VIVO)",
                   "Aperte qualquer botão em qualquer controle conectado (Joy-Con, Pro ou Xbox) para acender e vibrar.");
    int cols = 4, gapX = 20, gapY = 20;
    int cw = (1140 - 3 * gapX) / 4, ch = 220;
    for (int i = 0; i < 8; i++) {
        int col = i % cols, row = i / cols;
        int x = 70 + col * (cw + gapX), y = 132 + row * (ch + gapY);
        bool conn = g_vib.isSlotConnected(i) || (i == 0 && g_vib.isSlotConnected(8));
        bool lit = (t - g_padTestFlash[i]) < 0.65;
        Color border = lit ? C_GREEN : (conn ? C_RES : C_BORDER);
        Color bg = lit ? hex(UiTheme::HEX_VERDE_FUNDO_113621) : (conn ? C_CARD : hex(UiTheme::HEX_AZUL_FUNDO_12161E));
        roundedRect(x, y, cw, ch, 14, bg, border, lit ? 4 : 2);
        drawMetalRivets(x, y, cw, ch);
        if (lit) focusGlow(x, y, cw, ch, 14, C_GREEN, t);
        std::string slotLbl = (g_controlMode == 2 && i < 4)
            ? ("CONTROLE C" + std::to_string(i + 1))
            : ("CONTROLE P" + std::to_string(i + 1));
        drawText(g_fontDisplay, slotLbl, 22, lit ? C_GREEN : (conn ? C_TEXT : C_MUTED), x + cw / 2, y + 38, 1);
        drawPadIcon(x + cw / 2, y + 106, 2, lit ? C_GREEN : (conn ? C_CMD : C_MUTED), g_controlMode == 2 && i < 4);
        std::string st = lit ? ("BOTÃO: " + g_padTestLastBtn[i]) : (conn ? "CONECTADO" : "Desconectado");
        drawText(g_fontBodyBold, st, 17, lit ? hex(UiTheme::HEX_VERDE_GELO_DCFCE7) : (conn ? C_CMD : C_MUTED), x + cw / 2, y + 178, 1);
    }
    drawFooter({{"B", "Voltar"}}, 0, t);
}
