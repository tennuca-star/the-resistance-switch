// ui_footer.h — Rodapé fixo, glifos dos botões e cartão de escolha (Y)/(A)
// Componente compartilhado (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
#pragma once

static inline void drawButtonCross(int cx, int cy, char letter, int r = 15, Color accent = C_FOCUS) {
    (void)accent;
    std::string name = "btn_"; name += char(letter - 'A' + 'a');
    int size = (r + 7) * 2;
    drawSprite(name, cx - size / 2, cy - size / 2, size);
}

static inline void drawShoulderIcon(int cx, int cy, const std::string& label, Color accent = C_CMD) {
    (void)accent;
    if (label == "L/R") { drawSprite("btn_l", cx - 44, cy - 22, 44); drawSprite("btn_r", cx, cy - 22, 44); return; }
    std::string name = "btn_";
    for (char c : label) name += char(c - 'A' + 'a');
    drawSprite(name, cx - 28, cy - 28, 56);
}

static inline void drawDpadIcon(int cx, int cy, Color accent = C_TEXT) {
    (void)accent;
    drawSprite("btn_dpad", cx - 22, cy - 22, 44);
}

// Mede sem alocar: trabalha em fatias [begin,end) da string original
// (antes: substr a cada "+" e a cada frame do rodape). Mesmos valores.
static inline int measureGlyphRange(const std::string& tok, size_t begin, size_t end) {
    auto eq = [&](const char* lit) {
        size_t n = std::char_traits<char>::length(lit);
        return end - begin == n && tok.compare(begin, n, lit) == 0;
    };
    size_t plusPos = tok.find('+', begin);
    if (plusPos != std::string::npos && plusPos > begin && plusPos < end) {
        return measureGlyphRange(tok, begin, plusPos) + 18 +
               measureGlyphRange(tok, plusPos + 1, end);
    }
    if (eq("D-Pad")) return 44;
    if (eq("A") || eq("B") || eq("X") || eq("Y")) return 44; // caixa da cruz ABXY
    if (eq("+") || eq("-") || eq("−")) return 40;
    if (eq("Segurar A")) return 112;                          // cruz + "segure"
    if (eq("L/R")) return 88;                                 // dois botões 44px lado a lado
    if (eq("L") || eq("R")) return 52;
    if (eq("ZL") || eq("ZR") || eq("SL") || eq("SR")) return 52;
    return std::max(48, textWidth(g_fontUi800, tok.substr(begin, end - begin), 17) + 22);
}
static inline int measureGlyph(const std::string& tok) {
    return measureGlyphRange(tok, 0, tok.size());
}

// Cruz ABXY estilo Nintendo Party: o botão ativo aparece NA POSIÇÃO dele no
// controle (X em cima, Y à esquerda, A à direita, B embaixo), pintado pela
// posição (X azul, Y âmbar, A verde, B vermelho); os outros 3 viram pontinhos.
// Caixa 44x44, ativo r12 com a letra (16px), inativos r5.
static inline void drawAbxyCross(int x, int cy, char letter) {
    struct Pos { char ch; int dx, dy; Color col; };
    const Pos pos[4] = {
        {'X', 0, -13, hex(UiTheme::HEX_BTN_X)},
        {'Y', -13, 0, C_AMBER},
        {'A', 13, 0, C_GREEN},
        {'B', 0, 13, C_SPY},
    };
    int cx = x + 22;
    for (const auto& q : pos) {
        if (q.ch == letter) continue;
        fillCircle(cx + q.dx, cy + q.dy, 5, hex(UiTheme::HEX_AZUL_MEDIO_46586E));
    }
    for (const auto& q : pos) {
        if (q.ch != letter) continue;
        fillCircle(cx + q.dx, cy + q.dy + 1, 12, {0, 0, 0, 150});
        fillCircle(cx + q.dx, cy + q.dy, 12, q.col);
        drawText(g_fontUi800, std::string(1, letter), UiTheme::FONT_FOOTER_GLYPH,
                 C_DARK, cx + q.dx, cy + q.dy + 1, 1);
    }
}

// cross=true: A/B/X/Y viram a cruz ABXY (rodapé e cartões de escolha).
// cross=false: círculo simples de sempre (botões dentro das telas, ex.: Papel).
static inline void drawGlyph(int x, int cy, const std::string& tok, bool cross = false) {
    auto plusPos = tok.find('+');
    if (plusPos != std::string::npos && plusPos > 0) {
        std::string a = tok.substr(0, plusPos);
        std::string b = tok.substr(plusPos + 1);
        int wa = measureGlyph(a);
        drawGlyph(x, cy, a, cross);
        drawText(g_fontUi800, "+", 16, C_MUTED, x + wa + 9, cy, 1);
        drawGlyph(x + wa + 18, cy, b, cross);
        return;
    }
    if (tok == "D-Pad") { drawSprite("btn_dpad", x, cy - 22, 44); return; }
    if (tok == "A" || tok == "B" || tok == "X" || tok == "Y") {
        std::string name = "btn_"; name += char(tok[0] - 'A' + 'a');
        drawSprite(name, x, cy - 22, 44);
        return;
    }
    if (tok == "+" || tok == "-" || tok == "−") { drawSprite(tok == "+" ? "btn_plus" : "btn_minus", x, cy - 20, 40); return; }
    if (tok == "Segurar A") {
        if (cross) drawAbxyCross(x, cy, 'A');
        else drawGlyph(x, cy, "A");
        drawText(g_fontUi700, "segure", 20, C_FOCUS, x + (cross ? 50 : 32), cy + 1);
        return;
    }
    if (tok == "L" || tok == "R" || tok == "ZL" || tok == "ZR" || tok == "SL" || tok == "SR") {
        std::string name = "btn_";
        for (char c : tok) name += char(c - 'A' + 'a');
        drawSprite(name, x, cy - 26, 52);
        return;
    }
    if (tok == "L/R") { drawSprite("btn_l", x, cy - 22, 44); drawSprite("btn_r", x + 44, cy - 22, 44); return; }
    int w = measureGlyph(tok);
    roundedRect(x, cy - 15, w, 32, 12, {0, 0, 0, 130}, {0, 0, 0, 0}, 0);
    roundedRect(x, cy - 16, w, 32, 12, hex(UiTheme::HEX_AZUL_ESCURO_1A2638), hex(UiTheme::HEX_AZUL_MEDIO_5B718C), 1);
    drawText(g_fontUi800, tok, 17, C_TEXT, x + w / 2, cy + 1, 1);
}

static inline int measureButtonPill(const std::string& tok, const std::string& label) {
    return measureGlyph(tok) + 8 + textWidth(g_fontUi700, label, UiTheme::FONT_FOOTER_LABEL);
}

static inline void drawButtonPill(int x, int y, const std::string& tok, const std::string& label,
                                  bool isPrimary = false, double /*t*/ = 0.0,
                                  int premeasuredGlyphW = -1) {
    int cy = y + UiTheme::FOOTER_H / 2;
    int gw = premeasuredGlyphW >= 0 ? premeasuredGlyphW : measureGlyph(tok);
    drawGlyph(x, cy, tok, true);
    int lx = x + gw + 8;
    drawText(g_fontUi700, label, UiTheme::FONT_FOOTER_LABEL,
             isPrimary ? C_TEXT : C_TEXT2, lx, cy + 1);
    if (isPrimary) { // ação principal: rótulo brilhante + sublinhado
        int lw = textWidth(g_fontUi700, label, UiTheme::FONT_FOOTER_LABEL);
        roundedRect(lx + 1, cy + 15, std::max(8, lw - 6), 5, 2, C_FOCUS, C_FOCUS, 0);
    }
}

static inline void drawFooter(const std::vector<std::pair<std::string, std::string>>& items,
                              int primaryIdx = -1, double t = 0.0) {
    int y = UiTheme::FOOTER_Y;
    setColor({7, 11, 18, 245});
    SDL_Rect bar{0, y, W, H - y};
    SDL_RenderFillRect(g_ren, &bar);
    setColor(C_BORDER);
    SDL_Rect line{0, y, W, 1};
    SDL_RenderFillRect(g_ren, &line);

    int totalW = 0;
    const int gap = UiTheme::FOOTER_ITEM_GAP;
    // Cada pilula medida UMA vez por frame (antes: 2x aqui + 1x ao desenhar,
    // cada medida varrendo a fonte). Layout identico.
    int glyphW[16]; int pillW[16];
    size_t nItems = items.size() < 16 ? items.size() : 16;
    for (size_t i = 0; i < nItems; i++) {
        glyphW[i] = measureGlyph(items[i].first);
        pillW[i] = glyphW[i] + 8 +
                   textWidth(g_fontUi700, items[i].second, UiTheme::FONT_FOOTER_LABEL);
        totalW += pillW[i];
        if (i + 1 < items.size()) totalW += gap;
    }
    int x = (W - totalW) / 2;
    for (size_t i = 0; i < nItems; i++) {
        drawButtonPill(x, y, items[i].first, items[i].second, int(i) == primaryIdx, t, glyphW[i]);
        x += pillW[i] + gap;
    }
}

// Pílula oval R1..R5 (HUD 68x30 ou rodapé do card horizontal 54x27 / 46x25 / 38x24)
// state: 0=future/off, 1=ok(azul+check), 2=fail(vermelho+x), 3=cur(contorno claro+clock), 4=offcur

// ============================================================================
// CARTÃO DE ESCOLHA (agrupamento único): os dois botões protagonistas
// (Y) esquerda / (A) direita. Variações: Compact (votação) e Large (execução).
// Na execução os dois cartões saem da MESMA função com a mesma estrutura —
// é o que garante o anti-entrega visual (nada difere além de texto/cor do tema).
// ============================================================================
enum class ChoiceCardKind { Compact, Large };

struct ChoiceCardSpec {
    ChoiceCardKind kind = ChoiceCardKind::Compact;
    const char* glyph = "Y";        // botão: "Y" esquerda / "A" direita (travado)
    std::string title;              // APROVAR EQUIPE / SUCESSO ...
    std::string sub;                // Aperte (Y) em segredo / APOIAR A MISSÃO
    std::string hint;               // Large: "Enviar em segredo" ao lado do glifo
    const char* icon = "v16_check"; // v16_check / v16_x
    Color topCol{}, botCol{}, border{}, titleColor{}, subColor{}, iconColor{};
    Color hintColor = C_TEXT2;      // Large: cor do hint ao lado do glifo
    Color iconBoxFill{0, 0, 0, 0};  // Large: fundo da caixinha do ícone
};

static inline void drawChoiceCard(int x, int y, int w, int h, const ChoiceCardSpec& s) {
    roundedRectGrad(x, y, w, h, 20, s.topCol, s.botCol, s.border, 3);
    if (s.kind == ChoiceCardKind::Compact) {
        drawGlyph(x + 36, y + h / 2, s.glyph, true);
        if (s.sub.empty()) // v0.13.0: só a palavra gigante + ícone
            drawText(g_fontDisp800, s.title, 58, s.titleColor, x + 100, y + h / 2 + 2);
        else {
            drawText(g_fontDisp800, s.title, 50, s.titleColor, x + 100, y + h / 2 - 24);
            drawText(g_fontUi700, s.sub, 19, s.subColor, x + 100, y + h / 2 + 24);
        }
        drawSpriteTinted(s.icon, x + w - 82, y + (h - 58) / 2, 58, 58, s.iconColor);
    } else {
        roundedRect(x + 28, y + 52, 132, 132, 24, s.iconBoxFill, s.border, 2);
        drawSpriteTinted(s.icon, x + 52, y + 76, 84, 84, s.iconColor);
        drawText(g_fontDisp800, s.title, s.sub.empty() ? 64 : 56, s.titleColor,
                 x + 184, s.sub.empty() ? y + 96 : y + 72);
        if (!s.sub.empty()) drawText(g_fontUi700, s.sub, 20, s.subColor, x + 184, y + 120);
        drawGlyph(x + 190, y + 174, s.glyph, true);
        drawText(g_fontUi700, s.hint, 19, s.hintColor, x + 246, y + 175);
    }
}
