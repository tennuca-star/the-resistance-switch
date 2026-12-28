// ui_seal.h — SELOS / CHIPS / PÍLULAS de estado (agrupamento único)
// NA BATALHA, VOTOU, APROVOU, REJEITOU, LÍDER, ROBÔ, CARTA SELADA, contador...
// são TODOS o mesmo objeto: caixinha arredondada + ícone + texto em uma linha.
// Para mudar a cara de um selo no jogo inteiro, edite o TOM aqui (sealTone).
// Para criar uma variação nova: adicione um SealTone + uma linha no sealTone().
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova.
#pragma once

// Tons = variações do selo (igual variação de objeto no Illustrator).
enum class SealTone {
    Success,     // verde escuro opaco: APROVOU / APROVADA
    Battle,      // mesmo verde, levemente translúcido: NA BATALHA
    SuccessDeep, // verde mais fundo: CARTA SELADA (execução)
    Fail,        // vermelho escuro: REJEITOU / REJEITADA
    SolidFail,   // vermelho cheio: ALVO NA MIRA!
    NeutralWhite,// branco neutro: VOTOU (NUNCA entrega a escolha!)
    Amber,       // âmbar translúcido: SUA VEZ! / VOTE AGORA! (execução)
    AmberSolid,  // âmbar opaco: SUA VEZ! (votação secreta)
    Leader,      // âmbar fundo: LÍDER
    NextLeader,  // azul: PRÓXIMO LÍDER
    Muted,       // apagado: AGUARDANDO
    Dimmed,      // apagado translúcido: FORA DA MIRA
    Accent,      // azul claro: ROBÔ / contador / progresso
    FactionRes,  // chip TIME AZUL
    FactionSpy,  // chip TIME VERMELHO
    CounterOk,   // pílula "X DE Y NA BATALHA" completa (verde)
    CounterWait, // pílula "X DE Y NA BATALHA" incompleta (azul)
    Timer,       // pílula cronômetro normal
    TimerLow,    // pílula cronômetro acabando (vermelha)
    SaveChip,    // chip de save da Home (verde, fundo quase preto)
};

// Receita completa de um selo. Os padrões são o selo "de card" (h=30);
// cada tela só ajusta o que a variação dela tem de diferente (altura, fonte).
struct SealSpec {
    std::string label;
    const char* icon = nullptr; // sprite v16_* ou nullptr (só texto)
    Color bg{}, bd{}, fg{}, iconFg{};
    int h = 30;
    int radius = 8;
    int borderW = 2;
    int fontPx = 15;
    int minPx = 12;      // fonte encolhe até aqui para caber em uma linha
    int iconSz = 16;
    int iconDx = 8;      // ícone a partir da esquerda da caixinha
    int iconDy = -1;     // -1 = centralizado na altura
    int textDx = 29;     // texto a partir da esquerda (quando não centrado)
    int textDy = -1;     // -1 = h/2 + 1
    int widthPad = 34;   // largura = texto + widthPad (drawSealFit)
    int fitSlack = 32;   // fonte cabe em (largura máxima - fitSlack)
    bool centerText = false;
    int centerTextDx = 0; // deslocamento do texto centrado (ex.: +10 com ícone)
    Uint8 alpha = 255;
};

// Cores de cada tom — fonte única. Mudar aqui muda o selo em todas as telas.
static inline SealSpec sealTone(SealTone tone, const std::string& label, const char* icon) {
    SealSpec s;
    s.label = label;
    s.icon = icon;
    switch (tone) {
        case SealTone::Success:
            s.bg = hex(UiTheme::HEX_VERDE_ESCURO_0C4A28); s.bd = C_GREEN;
            s.fg = hex(UiTheme::HEX_GREEN_TEXT); s.iconFg = s.fg; break;
        case SealTone::Battle:
            s.bg = hex(UiTheme::HEX_VERDE_ESCURO_0C4A28, 248); s.bd = C_GREEN;
            s.fg = hex(UiTheme::HEX_GREEN_TEXT); s.iconFg = hex(UiTheme::HEX_GREEN_ICON); break;
        case SealTone::SuccessDeep:
            s.bg = hex(UiTheme::HEX_VERDE_FUNDO_0A3D22, 245); s.bd = C_GREEN;
            s.fg = hex(UiTheme::HEX_GREEN_TEXT); s.iconFg = hex(UiTheme::HEX_GREEN_ICON); break;
        case SealTone::Fail:
            s.bg = hex(UiTheme::HEX_VERMELHO_ESCURO_4F121C); s.bd = C_SPY;
            s.fg = hex(UiTheme::HEX_SPY_TEXT); s.iconFg = s.fg; break;
        case SealTone::SolidFail:
            s.bg = C_SPY; s.bd = C_SPY; s.fg = C_TEXT; s.iconFg = C_TEXT; s.borderW = 0; break;
        case SealTone::NeutralWhite:
            s.bg = hex(UiTheme::HEX_TEXT); s.bd = hex(UiTheme::HEX_TEXT);
            s.fg = hex(UiTheme::HEX_DARK); s.iconFg = s.fg; break;
        case SealTone::Amber:
            s.bg = hex(UiTheme::HEX_AMARELO_FUNDO_2A2008, 248); s.bd = C_AMBER;
            s.fg = hex(UiTheme::HEX_AMBER_TEXT); s.iconFg = s.fg; break;
        case SealTone::AmberSolid:
            s.bg = hex(UiTheme::HEX_AMARELO_FUNDO_2A2008); s.bd = C_AMBER;
            s.fg = hex(UiTheme::HEX_AMBER_TEXT); s.iconFg = s.fg; break;
        case SealTone::Leader:
            s.bg = hex(UiTheme::HEX_LARANJA_FUNDO_45300A, 248); s.bd = C_AMBER;
            s.fg = hex(UiTheme::HEX_AMBER_TEXT); s.iconFg = s.fg; break;
        case SealTone::NextLeader:
            s.bg = hex(UiTheme::HEX_AZUL_ESCURO_0E2E52, 248); s.bd = C_ACCENT;
            s.fg = C_ACCENT; s.iconFg = C_ACCENT; break;
        case SealTone::Muted:
            s.bg = hex(UiTheme::HEX_AZUL_FUNDO_0D1522); s.bd = C_BORDER;
            s.fg = C_MUTED; s.iconFg = C_MUTED; break;
        case SealTone::Dimmed:
            s.bg = hex(UiTheme::HEX_AZUL_FUNDO_141B26, 240); s.bd = hex(UiTheme::HEX_AZUL_ESCURO_334155);
            s.borderW = 1; s.fg = C_MUTED; s.iconFg = C_MUTED; break;
        case SealTone::Accent:
            s.bg = hex(UiTheme::HEX_AZUL_ESCURO_0E3054, 240); s.bd = C_RES; s.borderW = 1;
            s.fg = C_CMD; s.iconFg = C_CMD; break;
        case SealTone::FactionRes:
            s.bg = hex(UiTheme::HEX_RES_CHIP_BG); s.bd = C_RES; s.borderW = 1; s.radius = 6;
            s.fg = C_CMD; s.iconFg = C_CMD; break;
        case SealTone::FactionSpy:
            s.bg = hex(UiTheme::HEX_SPY_CHIP_BG); s.bd = C_SPY; s.borderW = 1; s.radius = 6;
            s.fg = hex(UiTheme::HEX_SPY_TEXT); s.iconFg = s.fg; break;
        case SealTone::CounterOk:
            s.bg = hex(UiTheme::HEX_GREEN_DEEP); s.bd = C_GREEN;
            s.fg = hex(UiTheme::HEX_GREEN_TEXT); s.iconFg = hex(UiTheme::HEX_GREEN_ICON); break;
        case SealTone::CounterWait:
            s.bg = hex(UiTheme::HEX_AZUL_FUNDO_162235); s.bd = C_ACCENT;
            s.fg = C_CMD; s.iconFg = C_ACCENT; break;
        case SealTone::Timer:
            s.bg = hex(UiTheme::HEX_AZUL_FUNDO_131D2D); s.bd = C_BORDER; s.borderW = 1;
            s.fg = C_TEXT; s.iconFg = C_TEXT2; break;
        case SealTone::TimerLow:
            s.bg = hex(UiTheme::HEX_SPY_CHIP_BG); s.bd = C_SPY; s.borderW = 1;
            s.fg = hex(UiTheme::HEX_SPY_TEXT); s.iconFg = s.fg; break;
        case SealTone::SaveChip:
            s.bg = {10, 16, 26, 235}; s.bd = C_GREEN;
            s.fg = hex(UiTheme::HEX_GREEN_TEXT); s.iconFg = hex(UiTheme::HEX_GREEN_ICON); break;
    }
    return s;
}

static inline Color sealAlpha(Color c, Uint8 alpha) {
    c.a = Uint8((int(c.a) * int(alpha)) / 255);
    return c;
}

// Selo em caixinha de largura fixa (w dado pela tela). Altura vem do spec.
static inline void drawSealBox(int x, int y, int w, const SealSpec& s) {
    roundedRect(x, y, w, s.h, s.radius, sealAlpha(s.bg, s.alpha), sealAlpha(s.bd, s.alpha), s.borderW);
    if (s.icon) {
        int iy = y + (s.iconDy >= 0 ? s.iconDy : (s.h - s.iconSz) / 2);
        drawSpriteTinted(s.icon, x + s.iconDx, iy, s.iconSz, s.iconSz, s.iconFg, s.alpha);
    }
    int ty = y + (s.textDy >= 0 ? s.textDy : s.h / 2 + 1);
    Color fg = sealAlpha(s.fg, s.alpha);
    if (s.centerText) {
        drawTextFit(g_fontUi800, s.label, s.fontPx, fg, x + w / 2 + s.centerTextDx, ty,
                    w - s.fitSlack, 1, s.minPx);
    } else {
        int px = fitFontPx(g_fontUi800, s.label, s.fontPx, w - s.fitSlack, s.minPx);
        drawText(g_fontUi800, s.label, px, fg, x + s.textDx, ty, 0);
    }
}

// Selo que abraça o texto: largura = texto + widthPad, no máximo maxW.
// Retorna a largura desenhada (para encostar o próximo elemento).
static inline int drawSealFit(int x, int y, int maxW, const SealSpec& s) {
    int px = fitFontPx(g_fontUi800, s.label, s.fontPx, maxW - s.fitSlack, s.minPx);
    int w = std::min(maxW, textWidth(g_fontUi800, s.label, px) + s.widthPad);
    // Desenha direto (não via drawSealBox) para a fonte ser exatamente px.
    roundedRect(x, y, w, s.h, s.radius, sealAlpha(s.bg, s.alpha), sealAlpha(s.bd, s.alpha), s.borderW);
    if (s.icon) {
        int iy = y + (s.iconDy >= 0 ? s.iconDy : (s.h - s.iconSz) / 2);
        drawSpriteTinted(s.icon, x + s.iconDx, iy, s.iconSz, s.iconSz, s.iconFg, s.alpha);
    }
    int ty = y + (s.textDy >= 0 ? s.textDy : s.h / 2 + 1);
    drawText(g_fontUi800, s.label, px, sealAlpha(s.fg, s.alpha), x + s.textDx, ty, 0);
    return w;
}

// Largura que um selo "fit" teria, sem desenhar (para alinhar à direita).
static inline int measureSealFit(const SealSpec& s) {
    return textWidth(g_fontUi800, s.label, s.fontPx) + s.widthPad;
}
