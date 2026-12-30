// ui_card.h — Card do jogador: foto/retrato, iniciais e avatar
// Componente compartilhado (seleção inteligente): editar aqui muda em todas as telas.
// Incluído por ui_gfx.h na ordem certa; não incluir direto em tela nova sem ui_gfx.h.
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

// 0 = Neutro (silhueta + iniciais), 1 = Caracterizado (18 agentes novos do Figma)
static inline int g_avatarStyle = 1;

// Avatar: Neutro = silhueta+iniciais; Caracterizado = agente_01..18 do Figma (v0.15.0)
// glaze opcional (a > 0) usado APENAS na tela secreta de revelação de papel (azul/vermelho)
static inline void drawAgentAvatarV16(int x, int y, int w, int h, const std::string& name,
                                      int seatNum = 0, Uint8 alpha = 255, bool goldTag = false,
                                      int avatarIdx = -1, Color glaze = {0, 0, 0, 0}) {
    if (w <= 0 || h <= 0 || !g_ren) return;
    if (g_avatarStyle == 1 && avatarIdx >= 0) {
        roundedRect(x, y, w, h, 14, hex(UiTheme::HEX_AZUL_FUNDO_0F1724, alpha), hex(UiTheme::HEX_AZUL_ESCURO_283548, alpha), 0);
        { int ai = ((avatarIdx % 18) + 18) % 18 + 1; std::string ak = "agente_" + std::string(ai < 10 ? "0" : "") + std::to_string(ai);
        drawSpriteCoverRounded(ak, x, y, w, h, 14, alpha); }
        if (glaze.a > 0) {
            roundedRect(x, y, w, h, 14,
                        {glaze.r, glaze.g, glaze.b, Uint8((int(glaze.a) * int(alpha)) / 255)},
                        {0, 0, 0, 0}, 0);
        }
        // Vinheta sutil na base para não competir com o nome
        drawVerticalAlphaGradient(x + 3, y + h - 33, w - 6, 30,
                                  {8, 13, 21, Uint8((110 * int(alpha)) / 255)});
    } else {
        roundedRectGrad(x, y, w, h, 14, hex(UiTheme::HEX_AZUL_ESCURO_1C2636), hex(UiTheme::HEX_AZUL_FUNDO_0E1521), hex(UiTheme::HEX_AZUL_ESCURO_283548), 0, alpha);
        if (glaze.a > 0) {
            roundedRect(x, y, w, h, 14,
                        {glaze.r, glaze.g, glaze.b, Uint8((int(glaze.a) * int(alpha)) / 255)},
                        {0, 0, 0, 0}, 0);
        }
        drawSceneGrid(x + 2, y + 2, w - 4, h - 4, 24, hex(UiTheme::HEX_AZUL_MEDIO_475A73, Uint8((34 * int(alpha)) / 255)));

        int icoSz = std::min(int(w * 0.72), int(h * 0.54));
        icoSz = std::max(40, std::min(112, icoSz));
        int ix = x + (w - icoSz) / 2;
        int iy = y + (h - icoSz) / 2 - 6;
        drawSpriteTinted("v16_agent", ix, iy, icoSz, icoSz, hex(UiTheme::HEX_AZUL_CLARO_9FB2C9), Uint8((165 * int(alpha)) / 255));

        std::string init = agentInitials(name);
        int pillW = std::min(w - 14, 52);
        int pillH = 24;
        int px = x + (w - pillW) / 2;
        int py = y + h - pillH - 10;
        roundedRect(px, py, pillW, pillH, 7, hex(UiTheme::HEX_AZUL_FUNDO_0B121D, Uint8((230 * int(alpha)) / 255)),
                    hex(UiTheme::HEX_AZUL_MEDIO_475A73, alpha), 1);
        drawText(g_fontDisp800, init, 18, hex(UiTheme::HEX_AZUL_GELO_DCE6F2, alpha), px + pillW / 2, py + pillH / 2 + 1, 1);
    }

    if (seatNum > 0) {
        roundedRect(x + 8, y + 8, 40, 28, 7, {8, 13, 21, Uint8((224 * int(alpha)) / 255)},
                    goldTag ? C_AMBER : hex(UiTheme::HEX_AZUL_MEDIO_5B718C, alpha), 1);
        drawText(g_fontUi800, "P" + std::to_string(seatNum), 16,
                 goldTag ? hex(UiTheme::HEX_AMARELO_CLARO_F5D488, alpha) : hex(UiTheme::HEX_AZUL_GELO_DCE6F2, alpha), x + 28, y + 23, 1);
    }

}

// ============================================================================
// BANNER DO JOGADOR (agrupamento único): casca do card + foto + degradê +
// NOME gigante. É o mesmo objeto em Convocação, Votação, Setup, Fim de Jogo,
// Execução e Tiro Final — só mudam as VARIAÇÕES abaixo. Selos e pílulas a
// tela desenha depois, na área de informações que a função devolve.
// Para mudar a cara do banner em todas as telas, edite aqui.
// ============================================================================
enum class PlayerBannerKind {
    Horizontal, // foto à esquerda, nome/selos à direita (convocação/votação/setup/fim)
    Vertical,   // foto preenchendo o card, degradê + nome na base (execução/tiro final)
    Compact,    // igual ao horizontal, com foto/nome menores (quem chama passa os tamanhos)
};

// v0.13.0 — ESTADO DO CARD por cor/efeito no próprio objeto (sem carimbo na
// frente): quem está na batalha fica VERDE em degradê, sua vez pulsa âmbar,
// votou acende branco, aguardando apaga, resultado pinta verde/vermelho.
// Tudo arredondado na mesma linha do card. Ícone pequeno no canto reforça
// para quem não lê (cor + ícone + posição, nunca só cor).
enum class CardState {
    None,       // neutro
    Battle,     // convocado: degradê verde + borda verde + espadas no canto
    Leader,     // líder: borda âmbar + coroa
    NextLeader, // próximo líder: borda azul clara + coroa vazada
    YourTurn,   // sua vez: borda âmbar pulsante + relógio
    Voted,      // votou (secreto): acende branco + check (nunca entrega a escolha)
    Waiting,    // aguardando: apagado
    Approved,   // resultado: verde + check
    Rejected,   // resultado: vermelho + x
    Success,    // missão: azul + check
    Sabotage,   // missão: vermelho + x
};

struct PlayerBannerSpec {
    PlayerBannerKind kind = PlayerBannerKind::Horizontal;
    std::string name;
    int avatarIdx = -1;
    int seatNum = 0;        // >0 mostra a plaquinha P1..P10 sobre a foto
    bool goldTag = false;   // plaquinha dourada (primeiro jogador no Setup)
    Uint8 alpha = 255;
    // Casca (Identidade Visual Figma v0.16.0: placa #111926 -> #050910, borda #737373)
    Color topCol = hex(UiTheme::HEX_ID_FUNDO);
    Color botCol = hex(UiTheme::HEX_ID_FUNDO_ESCURO);
    Color border = hex(UiTheme::HEX_ID_BORDA);
    int borderW = 2;
    int radius = 20;
    bool focused = false;        // foco = cantoneiras (focusGlow), sem sombra
    Color focusAccent = hex(UiTheme::HEX_ID_SELECIONANDO);
    double t = 0.0;
    int shadowAlpha = 125;       // 0 = sem sombra (Fim de Jogo)
    int shadowDy = 8;
    // Foto
    int pad = 8;            // respiro da foto dentro do card
    int avatarW = 96;
    int avatarH = 0;        // 0 = automático (horizontal: h-48; vertical: h-2*pad)
    // Nome (sempre protagonista, uma linha, encolhe sem cortar)
    int namePx = 42;
    int nameY = -1;         // deslocamento a partir do topo; -1 = padrão do tipo
    Color nameColor = C_TEXT;
    bool showName = true;   // false quando a tela desenha algo sobre a foto antes do nome
    int gradientH = -1;     // vertical: altura do degradê da base; -1 = 112, 0 = sem
    // Área de informações (horizontal): onde selos/pílulas entram
    int infoGap = 12;       // foto -> informações
    int infoRightPad = 10;  // informações -> borda direita
    CardState state = CardState::None; // efeito de cor no card inteiro
    bool stateIcon = true;  // ícone redondo do estado no canto superior direito
    bool extraLeaderCrown = false; // mantém a coroa dourada visível quando o Líder entra na equipe
};

struct PlayerBannerInfo { int infoX, infoW; };

// Degradê escuro na base da foto para o nome gigante ler por cima.
static inline void drawNameGradientBase(int x, int y, int w, int h, int gradH) {
    drawVerticalAlphaGradient(x + 3, y + h - 3 - gradH, w - 6, gradH, {5, 9, 16, 255});
}

// Cor e espessura únicas da borda externa do card para cada CardState (Figma v0.16.0).
// A borda é desenhada UMA ÚNICA VEZ em drawPlayerBanner, eliminando o artefato de borda dupla nos cantos.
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

// Efeito de estado: degradê translúcido da cor do estado sobre o card inteiro
// + ícone redondo nítido no canto (sem desenhar segunda borda sobreposta!).
static inline void drawCardStateEffect(int x, int y, int w, int h, int radius,
                                       CardState st, double t, Uint8 alpha,
                                       bool withIcon, bool extraLeaderCrown = false) {
    if (st == CardState::None && !extraLeaderCrown) return;
    Color col = hex(UiTheme::HEX_ID_SELECIONANDO);
    const char* ico = nullptr;
    int topA = 34, botA = 104;
    switch (st) {
        case CardState::Battle:
            col = hex(UiTheme::HEX_ID_APROVADO); ico = "v16_swords"; topA = 28; botA = 96; break;
        case CardState::Leader:
            col = hex(UiTheme::HEX_ID_DOURADO); ico = "v16_crown"; topA = 34; botA = 88; break;
        case CardState::NextLeader:
            col = hex(UiTheme::HEX_ID_PROX_LIDER); ico = "v16_crown"; topA = 24; botA = 64; break;
        case CardState::YourTurn: {
            col = hex(UiTheme::HEX_ID_DOURADO); ico = "v16_clock";
            double p = animPulse(t);
            topA = int(28 + 26 * p); botA = int(72 + 48 * p); break;
        }
        case CardState::Voted:
            col = hex(UiTheme::HEX_ID_VOTOU); ico = "v16_check"; topA = 24; botA = 76; break;
        case CardState::Waiting:
            col = hex(UiTheme::HEX_ID_BORDA); ico = "v16_clock";
            topA = 105; botA = 148; break;
        case CardState::Approved:
            col = hex(UiTheme::HEX_ID_APROVADO); ico = "v16_check"; topA = 40; botA = 116; break;
        case CardState::Rejected:
            col = hex(UiTheme::HEX_ID_ALVO); ico = "v16_x"; topA = 40; botA = 116; break;
        case CardState::Success:
            col = hex(UiTheme::HEX_ID_VOTOU); ico = "v16_check"; topA = 40; botA = 116; break;
        case CardState::Sabotage:
            col = hex(UiTheme::HEX_ID_ALVO); ico = "v16_x"; topA = 40; botA = 116; break;
        default: break;
    }
    if (st != CardState::None) {
        Color top = col; top.a = Uint8((topA * int(alpha)) / 255);
        Color bot = col; bot.a = Uint8((botA * int(alpha)) / 255);
        if (st == CardState::Waiting) {
            top = {5, 9, 16, Uint8((105 * int(alpha)) / 255)};
            bot = {5, 9, 16, Uint8((148 * int(alpha)) / 255)};
        }
        roundedRectGrad(x, y, w, h, radius, top, bot, col, 0, 255);
    }
    if (withIcon && ico) {
        Color bd = col; bd.a = alpha;
        int r = 18;
        int cx = x + w - r - 8, cy = y + r + 8;
        fillCircle(cx, cy + 2, r, {0, 0, 0, Uint8((155 * int(alpha)) / 255)});
        fillCircle(cx, cy, r, bd);
        drawSpriteTinted(ico, cx - 12, cy - 12, 24, 24,
                         hex(UiTheme::HEX_ID_FUNDO_ESCURO, alpha), alpha);
        if (extraLeaderCrown) {
            int cx2 = cx - r * 2 - 6;
            Color gold = hex(UiTheme::HEX_ID_DOURADO, alpha);
            fillCircle(cx2, cy + 2, r, {0, 0, 0, Uint8((155 * int(alpha)) / 255)});
            fillCircle(cx2, cy, r, gold);
            drawSpriteTinted("v16_crown", cx2 - 12, cy - 12, 24, 24,
                             hex(UiTheme::HEX_ID_FUNDO_ESCURO, alpha), alpha);
        }
    }
}

// Desenha o banner completo e devolve onde ficam as informações (selos etc.).
static inline PlayerBannerInfo drawPlayerBanner(int x, int y, int w, int h,
                                                const PlayerBannerSpec& s) {
    Color finalBd; int finalBdW;
    resolveCardStateBorder(s.state, s.border, s.borderW, s.focused, s.focusAccent, finalBd, finalBdW);

    if (s.focused) focusGlow(x, y, w, h, s.radius, s.focusAccent, s.t);
    else drawCardShadow(x, y, w, h, s.radius, s.shadowAlpha, s.shadowDy);
    roundedRectGrad(x, y, w, h, s.radius, s.topCol, s.botCol, finalBd, finalBdW, s.alpha);

    if (s.kind == PlayerBannerKind::Vertical) {
        int avH = (s.avatarH > 0) ? s.avatarH : h - 2 * s.pad;
        drawAgentAvatarV16(x + s.pad, y + s.pad, w - 2 * s.pad, avH, s.name,
                           s.seatNum, s.alpha, s.goldTag, s.avatarIdx);
        int gradH = (s.gradientH >= 0) ? s.gradientH : 112;
        if (gradH > 0) drawNameGradientBase(x, y, w, h, gradH);
        drawCardStateEffect(x, y, w, h, s.radius, s.state, s.t, s.alpha, s.stateIcon, s.extraLeaderCrown);
        if (s.showName) {
            int nameY = (s.nameY >= 0) ? s.nameY : h - 48;
            drawPlayerName(s.name, s.namePx, s.nameColor, x + w / 2, y + nameY, w - 16, 1);
        }
        return {x + s.pad, w - 2 * s.pad};
    }

    // Horizontal / Compact
    int avH = (s.avatarH > 0) ? s.avatarH : h - 48;
    drawAgentAvatarV16(x + s.pad, y + s.pad, s.avatarW, avH, s.name,
                       s.seatNum, s.alpha, s.goldTag, s.avatarIdx);
    drawCardStateEffect(x, y, w, h, s.radius, s.state, s.t, s.alpha, s.stateIcon, s.extraLeaderCrown);
    int infoX = x + s.pad + s.avatarW + s.infoGap;
    int infoW = w - (s.pad + s.avatarW + s.infoGap) - s.infoRightPad;
    if (s.showName) {
        int nameY = (s.nameY >= 0) ? s.nameY : 64;
        // Reserva margem direita se o ícone de estado puder colidir com o topo do nome
        int badgeReserve = (s.state != CardState::None && s.stateIcon && nameY < 62)
                           ? (s.extraLeaderCrown ? 78 : 40) : 0;
        drawPlayerName(s.name, s.namePx, s.nameColor, infoX, y + nameY,
                       std::max(60, infoW - badgeReserve), 0);
    }
    return {infoX, infoW};
}
