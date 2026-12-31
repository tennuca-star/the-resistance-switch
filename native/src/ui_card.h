// ui_card.h — Componente-Mestre de Card do Jogador (Figma organizado v0.17.0)
// Espelha fielmente docs/FIGMA_ORGANIZADO.md e assets/figma/ (card_horizontal,
// card_vertical, card_quadrado + identidade_visual):
//  - Grupos internos padronizados: base (placa + máscara/agente + degradê),
//    status (9 estados oficiais), borda única, rounds (resultado_round +
//    historico_votacao com anéis vazados) e textos (nome gigante metálico em
//    Saira Condensed Bold #FFFFFF -> #888888).
#pragma once

static inline std::string agentInitials(const std::string& name) {
    auto nextChar = [](const std::string& s, size_t pos, size_t& len) -> std::string {
        if (pos >= s.size()) { len = 0; return ""; }
        unsigned char c = (unsigned char)s[pos];
        len = (c < 0x80) ? 1 : ((c & 0xE0) == 0xC0 ? 2 : ((c & 0xF0) == 0xE0 ? 3 : 4));
        if (pos + len > s.size()) len = s.size() - pos;
        std::string ch = s.substr(pos, len);
        if (len == 1 && ch[0] >= 'a' && ch[0] <= 'z') ch[0] = char(ch[0] - 32);
        return ch;
    };
    size_t i = 0;
    while (i < name.size() && name[i] == ' ') i++;
    if (i >= name.size()) return "?";
    size_t l1 = 0;
    std::string first = nextChar(name, i, l1);
    size_t sp = name.find(' ', i + l1);
    while (sp != std::string::npos && sp < name.size() && name[sp] == ' ') sp++;
    size_t l2 = 0;
    std::string second;
    if (sp != std::string::npos && sp < name.size()) second = nextChar(name, sp, l2);
    else if (i + l1 < name.size()) second = nextChar(name, i + l1, l2);
    return first + second;
}

// 0 = Neutro (silhueta + iniciais), 1 = Caracterizado (18 agentes oficiais do Figma)
static inline int g_avatarStyle = 1;

// Avatar: Neutro = silhueta+iniciais; Caracterizado = agente_01..18 (PNG em romfs/sprites/).
// A máscara/recorte pertence ao card; a foto entra inteira e o card recorta sem esticar.
static inline void drawAgentAvatarV16(int x, int y, int w, int h, const std::string& name,
                                      int seatNum = 0, Uint8 alpha = 255, bool goldTag = false,
                                      int avatarIdx = -1, Color glaze = {0, 0, 0, 0},
                                      int cornerR = 16) {
    if (w <= 0 || h <= 0 || !g_ren) return;
    int r = std::max(0, std::min(cornerR, std::min(w / 2, h / 2)));
    if (g_avatarStyle == 1 && avatarIdx >= 0) {
        roundedRect(x, y, w, h, r, hex(UiTheme::HEX_ID_FUNDO, alpha),
                    hex(UiTheme::HEX_ID_FUNDO, alpha), 0);
        {
            int ai = ((avatarIdx % 18) + 18) % 18 + 1;
            std::string ak = "agente_" + std::string(ai < 10 ? "0" : "") + std::to_string(ai);
            drawSpriteCoverRounded(ak, x, y, w, h, r, alpha);
        }
        if (glaze.a > 0) {
            roundedRect(x, y, w, h, r,
                        {glaze.r, glaze.g, glaze.b, Uint8((int(glaze.a) * int(alpha)) / 255)},
                        {0, 0, 0, 0}, 0);
        }
        drawVerticalAlphaGradient(x + 2, y + h - std::min(36, h / 3), w - 4,
                                  std::min(36, h / 3),
                                  {5, 9, 16, Uint8((115 * int(alpha)) / 255)});
    } else {
        roundedRectGrad(x, y, w, h, r, hex(UiTheme::HEX_AZUL_ESCURO_1C2636),
                        hex(UiTheme::HEX_ID_FUNDO_ESCURO),
                        hex(UiTheme::HEX_ID_BORDA), 0, alpha);
        if (glaze.a > 0) {
            roundedRect(x, y, w, h, r,
                        {glaze.r, glaze.g, glaze.b, Uint8((int(glaze.a) * int(alpha)) / 255)},
                        {0, 0, 0, 0}, 0);
        }
        drawSceneGrid(x + 2, y + 2, w - 4, h - 4, 24,
                      hex(UiTheme::HEX_AZUL_MEDIO_475A73, Uint8((34 * int(alpha)) / 255)));

        int icoSz = std::min(int(w * 0.72), int(h * 0.54));
        icoSz = std::max(40, std::min(112, icoSz));
        int ix = x + (w - icoSz) / 2;
        int iy = y + (h - icoSz) / 2 - 6;
        drawSpriteTinted("v16_agent", ix, iy, icoSz, icoSz,
                         hex(UiTheme::HEX_AZUL_CLARO_9FB2C9), Uint8((165 * int(alpha)) / 255));

        std::string init = agentInitials(name);
        int pillW = std::min(w - 14, 52);
        int pillH = 24;
        int px = x + (w - pillW) / 2;
        int py = y + h - pillH - 10;
        roundedRect(px, py, pillW, pillH, 7,
                    hex(UiTheme::HEX_ID_FUNDO_ESCURO, Uint8((230 * int(alpha)) / 255)),
                    hex(UiTheme::HEX_AZUL_MEDIO_475A73, alpha), 1);
        drawText(g_fontDisp800, init, 18, hex(UiTheme::HEX_AZUL_GELO_DCE6F2, alpha),
                 px + pillW / 2, py + pillH / 2 + 1, 1);
    }

    if (seatNum > 0) {
        roundedRect(x + 8, y + 8, 40, 28, 8, {5, 9, 16, Uint8((224 * int(alpha)) / 255)},
                    goldTag ? hex(UiTheme::HEX_ID_DOURADO, alpha)
                            : hex(UiTheme::HEX_ID_BORDA, alpha),
                    goldTag ? 2 : 1);
        drawText(g_fontDisp800, "P" + std::to_string(seatNum), 18,
                 goldTag ? hex(UiTheme::HEX_ID_SELECIONANDO, alpha)
                         : hex(UiTheme::HEX_AZUL_GELO_DCE6F2, alpha),
                 x + 28, y + 23, 1);
    }
}

// ============================================================================
// GRUPO "rounds" DO FIGMA (card_horizontal, card_vertical, card_quadrado):
//  1) resultado_round: 5 cápsulas ovais (raio = h/2) com Saira Condensed Bold.
//     Cores exatas de assets/figma/: azul (#2D9AFF->#1B5C99) = sucesso,
//     vermelho (#D6242C->#8C1118) = sabotagem, verde (#2FBF71) = na batalha,
//     prata metálico (#F2F4F8->#888888) = rodada atual neutra,
//     grafite (#3D3D3D->#1C1C1C) = futura/não foi.
//  2) historico_votacao: rótulo branco Saira Condensed Bold + 5 anéis vazados
//     espessos (verde #2FBF71 = aprovou, vermelho #FF2E31 = rejeitou,
//     cinza #737373 = passado neutro, escuro #3D3D3D = futuro) com número 1..5.
// ============================================================================
static inline void drawFigmaRoundCapsules(int x, int y, int maxW, int h,
                                          const int states[5], Uint8 alpha = 255) {
    if (maxW < 80 || h < 14) return;
    int gap = (maxW >= 180) ? 6 : 4;
    int pw = (maxW - 4 * gap) / 5;
    if (pw < 14) return;
    int r = h / 2;
    int lastActive = -1;
    for (int m = 0; m < 5; m++) if (states[m] != 0) lastActive = m;
    int fontPx = (pw >= 40) ? 17 : (pw >= 32 ? 15 : 13);

    for (int m = 0; m < 5; m++) {
        int st = (states[m] == 0 && m < lastActive) ? 5 : states[m];
        int px = x + m * (pw + gap);
        Color topC = hex(UiTheme::HEX_ID_CAPSULA_TOP);
        Color botC = hex(UiTheme::HEX_ID_CAPSULA_BOT);
        Color bdC  = hex(UiTheme::HEX_ID_BORDA, 95);
        Color txC  = hex(UiTheme::HEX_TEXT2, 165);
        int bdW = 1;
        if (st == 1) { // foi + sucesso (azul Figma)
            topC = hex(UiTheme::HEX_ID_PROX_LIDER);
            botC = hex(UiTheme::HEX_ID_PROX_FIM);
            bdC  = hex(UiTheme::HEX_ID_VOTOU);
            txC  = hex(0xFFFFFF);
        } else if (st == 2) { // foi + sabotagem (vermelho Figma)
            topC = hex(0xD6242C);
            botC = hex(0x8A1118);
            bdC  = hex(UiTheme::HEX_ID_ALVO);
            txC  = hex(0xFFFFFF);
        } else if (st == 3) { // rodada atual — na batalha (verde Figma)
            topC = hex(UiTheme::HEX_ID_APROVADO);
            botC = hex(0x166B3E);
            bdC  = hex(0x86EFAC);
            txC  = hex(0xFFFFFF);
            bdW  = 2;
        } else if (st == 4) { // rodada atual — fora da batalha (cápsula metálica do Figma!)
            topC = hex(0xE6E9EE);
            botC = hex(UiTheme::HEX_ID_NOME_CINZA);
            bdC  = hex(UiTheme::HEX_ID_BORDA);
            txC  = hex(UiTheme::HEX_ID_FUNDO_ESCURO);
            bdW  = 2;
        } else if (st == 5) { // passada e não foi
            topC = hex(0x2B3038);
            botC = hex(0x14181F);
            bdC  = hex(UiTheme::HEX_ID_BORDA, 90);
            txC  = hex(UiTheme::HEX_TEXT2, 130);
        }
        roundedRectGrad(px, y, pw, h, r, topC, botC, bdC, bdW, alpha);
        txC.a = Uint8((int(txC.a) * int(alpha)) / 255);
        drawText(g_fontDisp800, "R" + std::to_string(m + 1), fontPx, txC,
                 px + pw / 2, y + h / 2 + 1, 1);
    }
}

static inline void drawVoteHistoryDots(int x, int y, int maxW, const int voteHist[5],
                                       Uint8 alpha = 255, int alignMode = 0) {
    if (maxW < 88) return;
    // Em cards largos (ex.: 6p horizontal), rótulo + 5 anéis ficam na MESMA LINHA
    // como no card_horizontal.png do Figma! Em cards mais estreitos, rótulo acima dos anéis.
    const char* fullLbl = "HISTÓRICO DE VOTAÇÃO";
    const char* shortLbl = "VOTOS";
    bool inlineRow = (maxW >= 224);
    int r = inlineRow ? 11 : (maxW >= 152 ? 11 : 9);
    int step = inlineRow ? (r * 2 + 5) : std::min(r * 2 + 7, (maxW - r * 2) / 4);
    if (step < r * 2 + 2) { r = std::max(8, (maxW - 8) / 10); step = r * 2 + 2; }
    int dotsTotalW = r * 2 + 4 * step;
    int dotsX = x;
    int cy = y + 22;

    if (inlineRow) {
        int lblW = textWidth(g_fontDisp700, fullLbl, 16);
        int totW = lblW + 10 + dotsTotalW;
        int sx = (alignMode == 1) ? (x + (maxW - totW) / 2) : (x + maxW - totW);
        sx = std::max(x, sx);
        cy = y + r + 2;
        drawText(g_fontDisp700, fullLbl, 16, hex(0xFFFFFF, alpha), sx, cy + 1, 0);
        dotsX = sx + lblW + 10;
    } else {
        const char* lbl = (maxW >= 134) ? fullLbl : shortLbl;
        int lx = (alignMode == 1) ? (x + maxW / 2) : x;
        drawTextFit(g_fontDisp700, lbl, 15, hex(0xFFFFFF, alpha), lx, y + 4, maxW,
                    alignMode == 1 ? 1 : 0, 12);
        dotsX = (alignMode == 1) ? (x + (maxW - dotsTotalW) / 2) : x;
        cy = y + 25;
    }

    int lastVoted = -1;
    for (int m = 0; m < 5; m++) if (voteHist[m] > 0) lastVoted = m;

    for (int m = 0; m < 5; m++) {
        int cx = dotsX + r + m * step;
        int v = voteHist[m]; // 0=neutro/futuro, 1=aprovou, 2=rejeitou
        Color ring = (v == 1) ? hex(UiTheme::HEX_ID_APROVADO, alpha)
                   : (v == 2) ? hex(UiTheme::HEX_ID_ALVO, alpha)
                   : (m <= lastVoted ? hex(UiTheme::HEX_ID_BORDA, alpha)
                                     : hex(UiTheme::HEX_ID_CAPSULA_TOP, Uint8((190 * int(alpha)) / 255)));
        Color hole = hex(UiTheme::HEX_ID_FUNDO_ESCURO, alpha);
        Color txt  = (v > 0) ? hex(0xFFFFFF, alpha)
                             : hex(UiTheme::HEX_TEXT2, Uint8((155 * int(alpha)) / 255));
        // Anel vazado espesso (3px) fiel ao Figma (card_horizontal.png / card_vertical.png)
        fillCircle(cx, cy, r, ring);
        fillCircle(cx, cy, std::max(3, r - 3), hole);
        drawText(g_fontDisp800, std::to_string(m + 1), r >= 11 ? 13 : 11, txt, cx, cy + 1, 1);
    }
}

// ============================================================================
// COMPONENTE-MESTRE DO CARD (espelha os 3 formatos do Figma):
//  - Horizontal (520×321): foto à esquerda sem caixa, rounds + histórico no
//    topo direito, NOME GIGANTE metálico na base (Convocação / Voto Aberto / Fim).
//  - Vertical (321×520): foto preenchendo, degradê escuro, NOME GIGANTE na base,
//    rounds + histórico opcionais (Votação Secreta / Tiro Final).
//  - Square (321×321): proporção 1:1, foto cheia, degradê, NOME GIGANTE na base
//    (Modo Tabuleiro / Setup Aba 3 / Execução / Confira a Mesa).
//  - Compact: alias de Horizontal para fileiras de 5 colunas (9–10 jogadores).
// ============================================================================
enum class PlayerBannerKind {
    Horizontal,
    Vertical,
    Compact,
    Square,
};

// 9 status oficiais de docs/FIGMA_ORGANIZADO.md (nascem desligados = None):
enum class CardState {
    None,       // sem status (padrão ao nascer)
    Battle,     // convocado: verde #2FBF71 + espadas
    Leader,     // lider_rodada: degradê #E8B33C -> #826422 + coroa
    NextLeader, // proximo_lider: degradê #2D9AFF -> #1B5C99 + coroa
    YourTurn,   // sua_vez: dourado #E8B33C pulsante + relógio
    Voted,      // votou (secreto): azul #2E9BFF + check (nunca entrega a escolha)
    Waiting,    // falta_votar: véu escuro + relógio
    Approved,   // aprovado: verde #2FBF71 + check
    Rejected,   // alvo/rejeitou: vermelho #FF2E31 + x
    Success,    // missão/resistência: azul #2E9BFF + check
    Sabotage,   // alvo/sabotagem/espião: vermelho #FF2E31 + x
};

struct PlayerBannerSpec {
    PlayerBannerKind kind = PlayerBannerKind::Horizontal;
    std::string name;
    int avatarIdx = -1;
    int seatNum = 0;        // >0 mostra a plaquinha P1..P10
    bool goldTag = false;   // plaquinha dourada (Líder / P1)
    Uint8 alpha = 255;
    // Propriedades base do componente Figma (nascem visíveis):
    bool showPlate = true;        // placa (#111926 -> #050910)
    bool showBorder = true;       // borda (#737373 ou cor do status)
    bool showGradient = true;     // degrade escuro na base
    bool showName = true;         // nome gigante metálico
    bool showRoundResults = false;// resultado_round (5 cápsulas R1..R5)
    bool showVoteHistory = false; // historico_votacao (5 anéis 1..5)
    int roundHist[5] = {};
    int voteHist[5] = {};
    // Casca
    Color topCol = hex(UiTheme::HEX_ID_FUNDO);
    Color botCol = hex(UiTheme::HEX_ID_FUNDO_ESCURO);
    Color border = hex(UiTheme::HEX_ID_BORDA);
    int borderW = 2;
    int radius = 22;
    bool focused = false;         // selecionando (#F6D588)
    Color focusAccent = hex(UiTheme::HEX_ID_SELECIONANDO);
    double t = 0.0;
    int shadowAlpha = 125;        // 0 = sem sombra
    int shadowDy = 8;
    // Foto
    int pad = 4;                  // margem interna mínima (recorte pertence ao card)
    int avatarW = 120;
    int avatarH = 0;              // 0 = preenche a altura interna do card
    // Nome (Saira Condensed Bold metálico #FFFFFF -> #888888)
    int namePx = 56;
    int nameY = -1;               // -1 = posição padrão do formato Figma
    Color nameColor = C_TEXT;
    int gradientH = -1;           // -1 = automático pelo formato
    // Área de informações (Horizontal / Compact)
    int infoGap = 10;
    int infoRightPad = 12;
    // Status (nasce None)
    CardState state = CardState::None;
    bool stateIcon = true;
    bool badgeTopLeft = false;    // coloca ícone(s) no canto superior esquerdo (Horizontal Figma)
    bool extraLeaderCrown = false;// mantém coroa dourada visível quando o Líder entra na equipe
};

struct PlayerBannerInfo { int infoX, infoW; };

// Degradê escuro na base da foto/card para o nome metálico gigante destacar.
static inline void drawNameGradientBase(int x, int y, int w, int h, int gradH, Uint8 alpha = 255) {
    drawVerticalAlphaGradient(x + 3, y + h - 3 - gradH, w - 6, gradH,
                              {5, 9, 16, Uint8((248 * int(alpha)) / 255)});
}

// Borda externa única por estado (elimina artefato de canto duplo).
static inline void resolveCardStateBorder(CardState st, Color fallbackCol, int fallbackW,
                                          bool focused, Color focusAccent,
                                          Color& outCol, int& outW) {
    outCol = fallbackCol;
    outW = fallbackW;
    switch (st) {
        case CardState::Battle:
        case CardState::Approved:
            outCol = hex(UiTheme::HEX_ID_APROVADO); outW = 3; break;
        case CardState::Leader:
            outCol = hex(UiTheme::HEX_ID_DOURADO); outW = 3; break;
        case CardState::NextLeader:
            outCol = hex(UiTheme::HEX_ID_PROX_LIDER); outW = 3; break;
        case CardState::YourTurn:
            outCol = hex(UiTheme::HEX_ID_DOURADO); outW = 4; break;
        case CardState::Voted:
        case CardState::Success:
            outCol = hex(UiTheme::HEX_ID_VOTOU); outW = 3; break;
        case CardState::Waiting:
            outCol = hex(UiTheme::HEX_ID_BORDA); outW = 2; break;
        case CardState::Rejected:
        case CardState::Sabotage:
            outCol = hex(UiTheme::HEX_ID_ALVO); outW = 3; break;
        case CardState::None:
        default: break;
    }
    if (focused) {
        outCol = focusAccent;
        outW = std::max(outW, 3);
    }
}

// Grupo "status": degradê translúcido oficial do Figma (incluindo degradês
// dedicados de lider_rodada #E8B33C->#826422 e proximo_lider #2D9AFF->#1B5C99)
// + ícone circular nítido no canto.
static inline void drawCardStateEffect(int x, int y, int w, int h, int radius,
                                       CardState st, double t, Uint8 alpha,
                                       bool withIcon, bool extraLeaderCrown = false,
                                       bool badgeTopLeft = false) {
    if (st == CardState::None && !extraLeaderCrown) return;
    Color topCol = hex(UiTheme::HEX_ID_SELECIONANDO);
    Color botCol = topCol;
    Color badgeCol = topCol;
    const char* ico = nullptr;
    int topA = 30, botA = 96;
    switch (st) {
        case CardState::Battle:
            topCol = botCol = badgeCol = hex(UiTheme::HEX_ID_APROVADO);
            ico = "v16_swords"; topA = 26; botA = 92; break;
        case CardState::Leader:
            topCol = badgeCol = hex(UiTheme::HEX_ID_DOURADO);
            botCol = hex(UiTheme::HEX_ID_LIDER_FIM);
            ico = "v16_crown"; topA = 36; botA = 98; break;
        case CardState::NextLeader:
            topCol = badgeCol = hex(UiTheme::HEX_ID_PROX_LIDER);
            botCol = hex(UiTheme::HEX_ID_PROX_FIM);
            ico = "v16_crown"; topA = 30; botA = 88; break;
        case CardState::YourTurn: {
            topCol = botCol = badgeCol = hex(UiTheme::HEX_ID_DOURADO);
            ico = "v16_clock";
            double p = animPulse(t);
            topA = int(28 + 26 * p); botA = int(72 + 48 * p); break;
        }
        case CardState::Voted:
            topCol = botCol = badgeCol = hex(UiTheme::HEX_ID_VOTOU);
            ico = "v16_check"; topA = 24; botA = 78; break;
        case CardState::Waiting:
            badgeCol = hex(UiTheme::HEX_ID_BORDA);
            ico = "v16_clock"; topA = 105; botA = 148; break;
        case CardState::Approved:
            topCol = botCol = badgeCol = hex(UiTheme::HEX_ID_APROVADO);
            ico = "v16_check"; topA = 38; botA = 112; break;
        case CardState::Rejected:
            topCol = botCol = badgeCol = hex(UiTheme::HEX_ID_ALVO);
            ico = "v16_x"; topA = 38; botA = 112; break;
        case CardState::Success:
            topCol = botCol = badgeCol = hex(UiTheme::HEX_ID_VOTOU);
            ico = "v16_check"; topA = 38; botA = 112; break;
        case CardState::Sabotage:
            topCol = botCol = badgeCol = hex(UiTheme::HEX_ID_ALVO);
            ico = "v16_x"; topA = 38; botA = 112; break;
        default: break;
    }
    if (st != CardState::None) {
        Color top = topCol; top.a = Uint8((topA * int(alpha)) / 255);
        Color bot = botCol; bot.a = Uint8((botA * int(alpha)) / 255);
        if (st == CardState::Waiting) {
            top = {5, 9, 16, Uint8((105 * int(alpha)) / 255)};
            bot = {5, 9, 16, Uint8((148 * int(alpha)) / 255)};
        }
        roundedRectGrad(x, y, w, h, radius, top, bot, topCol, 0, 255);
    }
    if (withIcon && ico) {
        Color bd = badgeCol; bd.a = alpha;
        int r = 17;
        int cx = badgeTopLeft ? (x + r + 9) : (x + w - r - 8);
        int cy = y + r + 9;
        fillCircle(cx, cy + 2, r, {0, 0, 0, Uint8((165 * int(alpha)) / 255)});
        fillCircle(cx, cy, r, bd);
        drawSpriteTinted(ico, cx - 11, cy - 11, 22, 22,
                         hex(UiTheme::HEX_ID_FUNDO_ESCURO, alpha), alpha);
        if (extraLeaderCrown) {
            int cx2 = badgeTopLeft ? (cx + r * 2 + 6) : (cx - r * 2 - 6);
            Color gold = hex(UiTheme::HEX_ID_DOURADO, alpha);
            fillCircle(cx2, cy + 2, r, {0, 0, 0, Uint8((165 * int(alpha)) / 255)});
            fillCircle(cx2, cy, r, gold);
            drawSpriteTinted("v16_crown", cx2 - 11, cy - 11, 22, 22,
                             hex(UiTheme::HEX_ID_FUNDO_ESCURO, alpha), alpha);
        }
    }
}

// Renderiza o componente-mestre completo na ordem Figma:
//   base (placa + agente recortado + degradê) -> status -> rounds -> textos.
static inline PlayerBannerInfo drawPlayerBanner(int x, int y, int w, int h,
                                                const PlayerBannerSpec& s) {
    Color finalBd; int finalBdW;
    resolveCardStateBorder(s.state, s.border, s.borderW, s.focused, s.focusAccent, finalBd, finalBdW);
    if (!s.showBorder) finalBdW = 0;

    if (s.focused) focusGlow(x, y, w, h, s.radius + 3, s.focusAccent, s.t);
    else if (s.shadowAlpha > 0) drawCardShadow(x, y, w, h, s.radius, s.shadowAlpha, s.shadowDy);

    if (s.showPlate) {
        roundedRectGrad(x, y, w, h, s.radius, s.topCol, s.botCol, finalBd, finalBdW, s.alpha);
    }

    bool isPortraitLayout = (s.kind == PlayerBannerKind::Vertical || s.kind == PlayerBannerKind::Square);
    if (isPortraitLayout) {
        int pad = s.pad;
        int avH = (s.avatarH > 0) ? s.avatarH : h - 2 * pad;
        drawAgentAvatarV16(x + pad, y + pad, w - 2 * pad, avH, s.name,
                           s.seatNum, s.alpha, s.goldTag, s.avatarIdx,
                           {0, 0, 0, 0}, std::max(8, s.radius - pad));
        int gradH = (s.gradientH >= 0) ? s.gradientH : (h * 48 / 100);
        if (s.showGradient && gradH > 0) drawNameGradientBase(x, y, w, h, gradH, s.alpha);
        drawCardStateEffect(x, y, w, h, s.radius, s.state, s.t, s.alpha,
                            s.stateIcon, s.extraLeaderCrown, s.badgeTopLeft);
        if (s.showRoundResults) {
            drawFigmaRoundCapsules(x + 10, y + h - (s.showVoteHistory ? 62 : 34),
                                   w - 20, 22, s.roundHist, s.alpha);
        }
        if (s.showVoteHistory) {
            drawVoteHistoryDots(x + 10, y + h - 34, w - 20, s.voteHist, s.alpha, 1);
        }
        if (s.showName) {
            int defNameY = (s.showRoundResults || s.showVoteHistory)
                           ? (h - (s.showRoundResults && s.showVoteHistory ? 88 : 58))
                           : (h - 36);
            int nameY = (s.nameY >= 0) ? s.nameY : defNameY;
            drawPlayerName(s.name, s.namePx, s.nameColor, x + w / 2, y + nameY, w - 16, 1);
        }
        return {x + pad, w - 2 * pad};
    }

    // ==================== HORIZONTAL / COMPACT (fiel a card_horizontal.png) ====================
    // Foto à esquerda em altura cheia (recorte do card, sem moldura quadrada separada),
    // rounds + histórico no topo direito, NOME GIGANTE metálico na base!
    int pad = std::max(3, std::min(s.pad, 6));
    int avH = (s.avatarH > 0) ? s.avatarH : (h - 2 * pad);
    drawAgentAvatarV16(x + pad, y + pad, s.avatarW, avH, s.name,
                       s.seatNum, s.alpha, s.goldTag, s.avatarIdx,
                       {0, 0, 0, 0}, std::max(10, s.radius - pad));

    int infoX = x + pad + s.avatarW + s.infoGap;
    int infoW = w - (pad + s.avatarW + s.infoGap) - s.infoRightPad;

    // Degradê escuro suave na metade inferior do card (funde a foto ao fundo para o nome gigante)
    int gradH = (s.gradientH >= 0) ? s.gradientH : (h * 48 / 100);
    if (s.showGradient && gradH > 0) drawNameGradientBase(x, y, w, h, gradH, s.alpha);

    bool useFigmaRounds = (s.showRoundResults || s.showVoteHistory);
    bool topLeftBadge = s.badgeTopLeft || useFigmaRounds;
    drawCardStateEffect(x, y, w, h, s.radius, s.state, s.t, s.alpha,
                        s.stateIcon, s.extraLeaderCrown, topLeftBadge);

    if (s.showRoundResults) {
        drawFigmaRoundCapsules(infoX, y + 14, infoW, (h >= 220 ? 27 : 24), s.roundHist, s.alpha);
    }
    if (s.showVoteHistory) {
        int vy = s.showRoundResults ? (y + (h >= 220 ? 52 : 46)) : (y + 18);
        drawVoteHistoryDots(infoX, vy, infoW, s.voteHist, s.alpha, 0);
    }

    if (s.showName) {
        if (useFigmaRounds) {
            // Estilo exato de card_horizontal.png: NOME GIGANTE metálico na base,
            // alinhado à direita, podendo avançar sobre o ombro escurecido da foto!
            int nameY = (s.nameY >= 0) ? s.nameY : (h - (h >= 220 ? 52 : 44));
            int nameMaxW = w - int(s.avatarW * 0.34) - 20;
            drawPlayerName(s.name, s.namePx, s.nameColor, x + w - 14, y + nameY,
                           std::max(80, nameMaxW), 2);
        } else {
            int nameY = (s.nameY >= 0) ? s.nameY : 64;
            int badgeReserve = (!topLeftBadge && s.state != CardState::None && s.stateIcon && nameY < 62)
                               ? (s.extraLeaderCrown ? 78 : 40) : 0;
            drawPlayerName(s.name, s.namePx, s.nameColor, infoX, y + nameY,
                           std::max(60, infoW - badgeReserve), 0);
        }
    }
    return {infoX, infoW};
}
