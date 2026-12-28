// ui_layout.h — LAYOUTS / GRADES (agrupamento único de posições)
// A conta "quantas colunas, qual largura, onde fica cada card" morava copiada
// em Convocação, Votação, Setup e Fim de Jogo. Agora é uma fonte só:
// mudar a grade aqui muda em todas as telas de jogadores.
// Só matemática (sem desenho): dá para testar no PC sem SDL.
// Incluído por ui_gfx.h; os padrões vêm dos tokens de ui_theme.h.
#pragma once

struct UiRect { int x, y, w, h; };

// Grade de jogadores em 2 fileiras (a de cima tem ceil(n/2) cards).
// Variações: horizontal (foto à esquerda) e vertical (foto cheia, tiro final)
// usam a mesma grade; o que muda é altura do card e respiros.
struct PlayerGridLayout {
    int n = 0;
    int cols = 3;      // colunas da fileira de cima (= teto de cards por fileira)
    int topCount = 0;  // cards na fileira de cima; resto vai para a de baixo
    int gapX = 18;
    int gapY = 14;
    int cardW = 0;
    int cardH = 0;
    int topY = 0;

    // Posição do card i. lift = deslocamento vertical (foco sobe: -5/-6).
    UiRect cell(int i, int lift = 0) const {
        int row = (i < topCount) ? 0 : 1;
        int col = (row == 0) ? i : (i - topCount);
        int rowCount = (row == 0) ? topCount : (n - topCount);
        int rowW = rowCount * cardW + (rowCount - 1) * gapX;
        int startX = (UiTheme::SCREEN_W - rowW) / 2; // fileira centrada
        return {startX + col * (cardW + gapX), topY + row * (cardH + gapY) + lift, cardW, cardH};
    }
};

// Grade horizontal padrão (Convocação / Votação / Setup / Fim de Jogo):
// 5–6 jogadores = 3 colunas, 7–8 = 4, 9–10 = 5. gapXOverride < 0 = padrão
// (18, ou 14 quando são 5 colunas). Fim de Jogo usa 14 sempre.
static inline PlayerGridLayout horizontalPlayerGrid(int n, int topY, int cardH,
                                                    int gapY = 14, int gapXOverride = -1) {
    PlayerGridLayout g;
    g.n = n;
    g.cols = (n <= 6) ? 3 : (n <= 8 ? 4 : 5);
    g.topCount = (n + 1) / 2;
    g.gapX = (gapXOverride >= 0) ? gapXOverride : ((g.cols == 5) ? 14 : 18);
    g.gapY = gapY;
    g.cardW = (UiTheme::SCREEN_W - 2 * UiTheme::MARGIN_X - (g.cols - 1) * g.gapX) / g.cols;
    g.cardH = cardH;
    g.topY = topY;
    return g;
}

// Grade vertical do tiro final: 1 fileira até 6 jogadores, 2 fileiras depois;
// cards altos (430) numa fileira só, baixos (210) em duas.
static inline PlayerGridLayout verticalPlayerGrid(int n, int topY) {
    PlayerGridLayout g;
    g.n = n;
    int rows = (n <= 6) ? 1 : 2;
    g.topCount = (rows == 1) ? n : ((n + 1) / 2);
    g.cols = g.topCount;
    g.gapX = 16;
    g.gapY = 14;
    g.cardW = (UiTheme::SCREEN_W - 2 * UiTheme::MARGIN_X - (g.topCount - 1) * g.gapX) / g.topCount;
    g.cardH = (rows == 1) ? 430 : 210;
    g.topY = topY;
    return g;
}

// Fileira única centrada (cartas da execução/revelação, aliados do papel):
// devolve o x do primeiro item; os próximos são x + i*(itemW+gap).
static inline int centeredRowStartXIn(int count, int itemW, int gap, int areaX, int areaW) {
    int totalW = count * itemW + (count > 0 ? (count - 1) * gap : 0);
    return areaX + (areaW - totalW) / 2;
}
static inline int centeredRowStartX(int count, int itemW, int gap) {
    return centeredRowStartXIn(count, itemW, gap, 0, UiTheme::SCREEN_W);
}
