// ui_footer.h — Rodapé fixo, ícones coloridos por posição (Figma) e cartão de escolha (Y)/(A)
// Fiel a assets/figma/rodape.png, icone_botoes.png e texto_icone_botoes.png:
//  - Barra sólida #060B11 com linha superior #313842 (2px)
//  - Losango ABXY colorido por posição: A verde #2FBF71, B vermelho #FF2E31,
//    X azul #2E9BFF, Y dourado #E8B33C, inativos em anéis vazados #F0F6FC
//  - D-Pad, L/R, ZL/ZR, SL/SR, + e − desenhados em vetor nítido #F0F6FC
//  - Rótulos em Saira Condensed Bold (#E8B33C ação principal / #F0F6FC padrão)
//  - Adaptação automática para Joy-Con deitado (SL/SR e posição pura sem letra)
#pragma once

// Atualizado pelo main.cpp a cada frame quando o controle ativo é Joy-Con deitado.
static inline bool g_footerPadSideways = false;

static inline Color buttonPosColor(char letter) {
    switch (letter) {
        case 'A': return hex(UiTheme::HEX_ID_APROVADO); // #2FBF71 verde (direita)
        case 'B': return hex(UiTheme::HEX_ID_ALVO);     // #FF2E31 vermelho (baixo)
        case 'X': return hex(UiTheme::HEX_ID_VOTOU);    // #2E9BFF azul (cima)
        case 'Y': return hex(UiTheme::HEX_ID_DOURADO);  // #E8B33C dourado (esquerda)
        default:  return hex(0xF0F6FC);
    }
}

// Losango ABXY estilo Nintendo Switch + Figma: o botão ativo brilha NA POSIÇÃO
// física (X cima, Y esquerda, A direita, B baixo), pintado pela cor da posição;
// os outros 3 viram anéis vazados #F0F6FC. Em Joy-Con deitado, destaca a posição
// sem depender da letra impressa.
static inline void drawAbxyCross(int x, int cy, char letter, int boxSize = 44) {
    struct Pos { char ch; int dx, dy; Color col; };
    int step = (boxSize >= 44) ? 13 : 11;
    int activeR = (boxSize >= 44) ? 11 : 10;
    int idleR = (boxSize >= 44) ? 5 : 4;
    const Pos pos[4] = {
        {'X', 0, -step, hex(UiTheme::HEX_ID_VOTOU)},
        {'Y', -step, 0, hex(UiTheme::HEX_ID_DOURADO)},
        {'A', step, 0, hex(UiTheme::HEX_ID_APROVADO)},
        {'B', 0, step, hex(UiTheme::HEX_ID_ALVO)},
    };
    int cx = x + boxSize / 2;
    // Inativos: anéis vazados #F0F6FC (fiel a icone_botoes.png)
    for (const auto& q : pos) {
        if (q.ch == letter) continue;
        fillCircle(cx + q.dx, cy + q.dy, idleR, hex(0xF0F6FC, 210));
        fillCircle(cx + q.dx, cy + q.dy, std::max(2, idleR - 2), hex(0x060B11));
    }
    // Ativo: sombra + círculo vivo colorido + anel luminoso + letra escura nítida
    for (const auto& q : pos) {
        if (q.ch != letter) continue;
        fillCircle(cx + q.dx, cy + q.dy + 2, activeR + 1, {0, 0, 0, 175});
        fillCircle(cx + q.dx, cy + q.dy, activeR + 1, hex(0xFFFFFF, 215));
        fillCircle(cx + q.dx, cy + q.dy, activeR, q.col);
        if (!g_footerPadSideways) {
            Color txtCol = (q.ch == 'B') ? hex(0xFFFFFF) : hex(0x050910);
            drawText(g_fontDisp800, std::string(1, letter), boxSize >= 44 ? 19 : 16,
                     txtCol, cx + q.dx, cy + q.dy + 1, 1);
        } else {
            fillCircle(cx + q.dx, cy + q.dy, 4, hex(0x050910, 220));
        }
    }
}

static inline void drawButtonCross(int cx, int cy, char letter, int r = 15, Color /*accent*/ = C_FOCUS) {
    int box = std::max(38, (r + 7) * 2);
    drawAbxyCross(cx - box / 2, cy, letter, box);
}

// D-Pad nítido em vetor #F0F6FC (4 direções estilo Switch / icone_botoes.png)
static inline void drawDpadIcon(int cx, int cy, Color /*accent*/ = C_TEXT) {
    const Color fg = hex(0xF0F6FC);
    const Color bg = hex(0x060B11);
    const int d = 11;
    // Sombra suave
    fillCircle(cx, cy - d + 1, 6, {0, 0, 0, 140});
    fillCircle(cx, cy + d + 1, 6, {0, 0, 0, 140});
    fillCircle(cx - d, cy + 1, 6, {0, 0, 0, 140});
    fillCircle(cx + d, cy + 1, 6, {0, 0, 0, 140});
    // 4 botões direcionais #F0F6FC
    fillCircle(cx, cy - d, 6, fg);
    fillCircle(cx, cy + d, 6, fg);
    fillCircle(cx - d, cy, 6, fg);
    fillCircle(cx + d, cy, 6, fg);
    // Núcleo escuro sutil
    fillCircle(cx, cy, 3, hex(0x475569));
    // Pontinhos internos para dar leitura de setas mesmo a 3m
    fillCircle(cx, cy - d - 1, 2, bg);
    fillCircle(cx, cy + d + 1, 2, bg);
    fillCircle(cx - d - 1, cy, 2, bg);
    fillCircle(cx + d + 1, cy, 2, bg);
}

// Botões de ombro/gatilho esculpidos #F0F6FC (L, R, ZL, ZR, SL, SR)
static inline void drawShoulderPill(int x, int cy, const std::string& label, int w) {
    const int h = 28;
    int y = cy - h / 2;
    roundedRect(x, y + 2, w, h, 10, {0, 0, 0, 155}, {0, 0, 0, 0}, 0);
    roundedRectGrad(x, y, w, h, 10, hex(0xF8FAFC), hex(0xCBD5E1), hex(0x94A3B8), 1);
    drawText(g_fontDisp800, label, 20, hex(0x050910), x + w / 2, cy + 1, 1);
}

static inline void drawShoulderIcon(int cx, int cy, const std::string& label, Color /*accent*/ = C_CMD) {
    if (label == "L/R") {
        const char* leftL = g_footerPadSideways ? "SL" : "L";
        const char* rightL = g_footerPadSideways ? "SR" : "R";
        int pw = g_footerPadSideways ? 38 : 34;
        drawShoulderPill(cx - pw - 3, cy, leftL, pw);
        drawShoulderPill(cx + 3, cy, rightL, pw);
        return;
    }
    int pw = (label.size() >= 2) ? 42 : 34;
    drawShoulderPill(cx - pw / 2, cy, label, pw);
}

// Botões (+) e (−) nítidos #F0F6FC (fiel a botao_mais e botao_menos do Figma)
static inline void drawPlusMinusIcon(int cx, int cy, bool isPlus) {
    fillCircle(cx, cy + 2, 15, {0, 0, 0, 155});
    fillCircle(cx, cy, 15, hex(0xF0F6FC));
    setColor(hex(0x050910));
    SDL_Rect hbar{cx - 7 + g_shakeOx, cy - 2 + g_shakeOy, 14, 4};
    SDL_RenderFillRect(g_ren, &hbar);
    if (isPlus) {
        SDL_Rect vbar{cx - 2 + g_shakeOx, cy - 7 + g_shakeOy, 4, 14};
        SDL_RenderFillRect(g_ren, &vbar);
    }
}

// Mede sem alocar: trabalha em fatias [begin,end) da string original.
static inline int measureGlyphRange(const std::string& tok, size_t begin, size_t end) {
    auto eq = [&](const char* lit) {
        size_t n = std::char_traits<char>::length(lit);
        return end - begin == n && tok.compare(begin, n, lit) == 0;
    };
    size_t plusPos = tok.find('+', begin);
    if (plusPos != std::string::npos && plusPos > begin && plusPos < end) {
        return measureGlyphRange(tok, begin, plusPos) + 16 +
               measureGlyphRange(tok, plusPos + 1, end);
    }
    if (eq("D-Pad")) return 40;
    if (eq("A") || eq("B") || eq("X") || eq("Y")) return 44;
    if (eq("+") || eq("-") || eq("−")) return 34;
    if (eq("Segurar A")) return 112;
    if (eq("L/R")) return g_footerPadSideways ? 82 : 74;
    if (eq("L") || eq("R")) return 36;
    if (eq("ZL") || eq("ZR") || eq("SL") || eq("SR")) return 44;
    return std::max(46, textWidth(g_fontDisp800, tok.substr(begin, end - begin), 20) + 20);
}
static inline int measureGlyph(const std::string& tok) {
    return measureGlyphRange(tok, 0, tok.size());
}

// cross=true: A/B/X/Y viram o losango ABXY colorido por posição.
// cross=false: círculo colorido simples de posição (para botões inline).
static inline void drawGlyph(int x, int cy, const std::string& tok, bool cross = true) {
    auto plusPos = tok.find('+');
    if (plusPos != std::string::npos && plusPos > 0) {
        std::string a = tok.substr(0, plusPos);
        std::string b = tok.substr(plusPos + 1);
        int wa = measureGlyph(a);
        drawGlyph(x, cy, a, cross);
        drawText(g_fontDisp800, "+", 20, hex(0x94A3B8), x + wa + 8, cy + 1, 1);
        drawGlyph(x + wa + 16, cy, b, cross);
        return;
    }
    if (tok == "D-Pad") { drawDpadIcon(x + 20, cy); return; }
    if (tok == "A" || tok == "B" || tok == "X" || tok == "Y") {
        if (cross) {
            drawAbxyCross(x, cy, tok[0], 44);
        } else {
            Color c = buttonPosColor(tok[0]);
            fillCircle(x + 18, cy + 2, 15, {0, 0, 0, 160});
            fillCircle(x + 18, cy, 15, hex(0xFFFFFF, 210));
            fillCircle(x + 18, cy, 14, c);
            Color tc = (tok[0] == 'B') ? hex(0xFFFFFF) : hex(0x050910);
            drawText(g_fontDisp800, tok, 21, tc, x + 18, cy + 1, 1);
        }
        return;
    }
    if (tok == "+" || tok == "-" || tok == "−") {
        drawPlusMinusIcon(x + 17, cy, tok == "+");
        return;
    }
    if (tok == "Segurar A") {
        drawAbxyCross(x, cy, 'A', 44);
        drawText(g_fontDisp700, "SEGURE", 22, hex(UiTheme::HEX_ID_DOURADO), x + 50, cy + 1);
        return;
    }
    if (tok == "L/R") {
        int w = measureGlyph("L/R");
        drawShoulderIcon(x + w / 2, cy, "L/R");
        return;
    }
    if (tok == "L" || tok == "R") {
        drawShoulderPill(x, cy, g_footerPadSideways ? (tok == "L" ? "SL" : "SR") : tok, 36);
        return;
    }
    if (tok == "ZL" || tok == "ZR" || tok == "SL" || tok == "SR") {
        drawShoulderPill(x, cy, tok, 44);
        return;
    }
    int w = measureGlyph(tok);
    roundedRect(x, cy - 14, w, 30, 10, {0, 0, 0, 145}, {0, 0, 0, 0}, 0);
    roundedRect(x, cy - 15, w, 30, 10, hex(0x111926), hex(0x737373), 1);
    drawText(g_fontDisp800, tok, 20, hex(0xF0F6FC), x + w / 2, cy + 1, 1);
}

static inline int measureButtonPill(const std::string& tok, const std::string& label, int fontPx = 24) {
    return measureGlyph(tok) + 10 + textWidth(g_fontDisp800, label, fontPx);
}

static inline void drawButtonPill(int x, int y, const std::string& tok, const std::string& label,
                                  bool isPrimary = false, double /*t*/ = 0.0,
                                  int premeasuredGlyphW = -1, int fontPx = 24) {
    int barH = H - y;
    int cy = y + barH / 2 + 1;
    int gw = premeasuredGlyphW >= 0 ? premeasuredGlyphW : measureGlyph(tok);
    drawGlyph(x, cy, tok, true);
    int lx = x + gw + 10;
    // Fiel a texto_icone_botoes.png: ação principal em dourado #E8B33C, padrão em #F0F6FC
    Color lblCol = isPrimary ? hex(UiTheme::HEX_ID_DOURADO) : hex(0xF0F6FC);
    drawText(g_fontDisp800, label, fontPx, lblCol, lx, cy + 1);
    if (isPrimary) {
        int lw = textWidth(g_fontDisp800, label, fontPx);
        roundedRect(lx, cy + 15, std::max(12, lw), 3, 2,
                    hex(UiTheme::HEX_ID_DOURADO), hex(UiTheme::HEX_ID_DOURADO), 0);
    }
}

// Rodapé unificado de todas as telas — fiel a assets/figma/rodape.png
// (#060B11 sólido + linha #313842 de 2px + ícones coloridos + Saira Condensed Bold)
static inline void drawFooter(const std::vector<std::pair<std::string, std::string>>& items,
                              int primaryIdx = -1, double t = 0.0) {
    const int y = 652;
    setColor(hex(0x060B11));
    SDL_Rect bar{0, y, W, H - y};
    SDL_RenderFillRect(g_ren, &bar);
    setColor(hex(0x313842));
    SDL_Rect line{0, y, W, 2};
    SDL_RenderFillRect(g_ren, &line);

    if (items.empty()) return;

    int fontPx = 25;
    int gap = 36;
    int glyphW[16];
    int pillW[16];
    size_t nItems = items.size() < 16 ? items.size() : 16;

    auto measureAll = [&](int fpx, int gp) {
        int tot = 0;
        for (size_t i = 0; i < nItems; i++) {
            glyphW[i] = measureGlyph(items[i].first);
            pillW[i] = glyphW[i] + 10 + textWidth(g_fontDisp800, items[i].second, fpx);
            tot += pillW[i];
            if (i + 1 < nItems) tot += gp;
        }
        return tot;
    };

    int totalW = measureAll(fontPx, gap);
    if (totalW > W - 64) { gap = 24; totalW = measureAll(fontPx, gap); }
    if (totalW > W - 48) { fontPx = 22; gap = 18; totalW = measureAll(fontPx, gap); }
    if (totalW > W - 36) { fontPx = 19; gap = 14; totalW = measureAll(fontPx, gap); }

    int x = std::max(18, (W - totalW) / 2);
    for (size_t i = 0; i < nItems; i++) {
        drawButtonPill(x, y, items[i].first, items[i].second, int(i) == primaryIdx, t, glyphW[i], fontPx);
        x += pillW[i] + gap;
    }
}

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
    drawCardShadow(x, y, w, h, 24, 145, 8);
    roundedRectGrad(x, y, w, h, 24, s.topCol, s.botCol, s.border, 4);
    if (s.kind == ChoiceCardKind::Compact) {
        drawGlyph(x + 30, y + h / 2, s.glyph, true);
        if (s.sub.empty())
            drawTextFit(g_fontDisp800, s.title, 60, s.titleColor, x + 94, y + h / 2 + 2, w - 186, 0, 38);
        else {
            drawTextFit(g_fontDisp800, s.title, 50, s.titleColor, x + 94, y + h / 2 - 22, w - 186, 0, 34);
            drawTextFit(g_fontDisp600, s.sub, 22, s.subColor, x + 94, y + h / 2 + 24, w - 186, 0, 16);
        }
        drawSpriteTinted(s.icon, x + w - 84, y + (h - 60) / 2, 60, 60, s.iconColor);
    } else {
        roundedRect(x + 28, y + 48, 136, 136, 26, s.iconBoxFill, s.border, 3);
        drawSpriteTinted(s.icon, x + 52, y + 72, 88, 88, s.iconColor);
        drawTextFit(g_fontDisp800, s.title, s.sub.empty() ? 68 : 58, s.titleColor,
                    x + 186, s.sub.empty() ? y + 96 : y + 72, w - 210, 0, 40);
        if (!s.sub.empty()) drawTextFit(g_fontDisp600, s.sub, 22, s.subColor, x + 186, y + 122, w - 210, 0, 16);
        drawGlyph(x + 186, y + 174, s.glyph, true);
        drawText(g_fontDisp700, s.hint, 24, s.hintColor, x + 242, y + 175);
    }
}
