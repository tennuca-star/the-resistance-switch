// ui_home.h — Tela 1: HOME completa (cards + desenho + lógica de entrada).
// Editar só a Home = editar este arquivo. Ver MAPA_DOS_ARQUIVOS.md na raiz.
#pragma once
#include "ui_gfx.h"
#include <algorithm>
#include <string>
#include <vector>

struct HomeCardSpec {
    std::string iconName;
    std::string title;
    std::string desc;
    std::string saveTag;
    Color artTop;
    Color artBot;
    Color iconColor;
    int action; // 1 = Regras, 0 = Nova Partida, 5 = Continuar (sem card Atualizar: ZL+ZR)
};

// v0.14.3 — Home inteligente: a ação principal vem PRIMEIRO e maior.
// Com save: CONTINUAR manda; sem save: NOVA PARTIDA manda. REGRAS é
// secundária e quieta. Foco inicial = índice 0 (a ação principal).
static inline std::vector<HomeCardSpec> buildHomeCards(bool hasSave, const std::string& saveDesc,
                                                        const std::string& novaDesc = "") {
    using namespace UiTheme;
    std::vector<HomeCardSpec> cards;
    const std::string novaD = novaDesc.empty() ? g_content.homeNovaDesc : novaDesc;
    if (hasSave) {
        cards.push_back({"v16_history", g_content.homeContinuarTitulo,
                         saveDesc.empty() ? g_content.homeContinuarDesc : saveDesc,
                         g_content.homeContinuarTag, hex(HEX_ART_PURP_TOP), hex(HEX_ART_PURP_BOT),
                         hex(HEX_ART_PURP_ICO), 5});
        cards.push_back({"v16_shield", g_content.homeNovaTitulo, novaD, "",
                         hex(HEX_ART_BLUE_TOP), hex(HEX_ART_BLUE_BOT), hex(HEX_ACCENT), 0});
    } else {
        cards.push_back({"v16_shield", g_content.homeNovaTitulo, novaD, "",
                         hex(HEX_ART_BLUE_TOP), hex(HEX_ART_BLUE_BOT), hex(HEX_ACCENT), 0});
    }
    cards.push_back({"v16_users", "MODO TABULEIRO", "Switch na mesa, sem TV e sem papel",
                     "", hex(HEX_ART_GRN_TOP), hex(HEX_ART_GRN_BOT), hex(HEX_ID_APROVADO), 6});
    cards.push_back({"v16_book", g_content.homeRegrasTitulo, g_content.homeRegrasDesc, "",
                     hex(HEX_ART_BOOK_TOP), hex(HEX_ART_BOOK_BOT), hex(HEX_CMD), 1});
    return cards;
}

// Renderiza a Tela 1 (HOME) com foco em legibilidade 3m+ na TV
template <typename HitFn>
static inline void renderHomeV16(double t, int focusIdx, bool hasSave, const std::string& saveDesc,
                                 const char* versionStr, HitFn onHit, bool instant = false,
                                 const std::string& novaDesc = "") {
    using namespace UiTheme;
    // 1. Cabeçalho limpo e bem legível
    // v0.14.7: sem barra de topo — título solto sobre o fundo, como na referência.

    int logoSz = 62;
    int wThe = textWidth(g_fontDisp800, "THE ", logoSz);
    int wRes = textWidth(g_fontDisp800, "RESISTANCE", logoSz);
    int titleX = (W - (wThe + wRes)) / 2;
    drawText(g_fontDisp800, "THE ", logoSz, C_TEXT, titleX, 48, 0);
    drawText(g_fontDisp800, "RESISTANCE", logoSz, C_TEXT, titleX + wThe, 48, 0);

    // Versão em pílula no canto superior direito
    {
        std::string ver = std::string("v") + versionStr + " · Conteúdo v" + std::to_string(g_content.versao);
        int verW = textWidth(g_fontUi800, ver, FONT_HOME_VERSION) + 30;
        int verX = W - MARGIN_X - verW;
        roundedRect(verX, 31, verW, 34, 17, hex(HEX_PANEL), C_BORDER, 1);
        drawText(g_fontUi800, ver, FONT_HOME_VERSION, C_TEXT2, verX + verW / 2, 48, 1);
    }

    // 2. Cards (2 sem save / 3 com save) — A7: menos vazio, textos maiores
    // Cards em cache: so reconstrui quando o save/descricao muda (antes:
    // vector + strings alocados a cada frame da Home). Mesmo desenho.
    static std::vector<HomeCardSpec> cardsCache;
    static bool cardsCacheHasSave = false;
    static std::string cardsCacheDesc;
    static int cardsCacheContent = -1;
    static std::string cardsCacheNova;
    if (cardsCache.empty() || cardsCacheHasSave != hasSave || cardsCacheDesc != saveDesc || cardsCacheContent != g_content.versao || cardsCacheNova != novaDesc) {
        cardsCache = buildHomeCards(hasSave, saveDesc, novaDesc);
        cardsCacheHasSave = hasSave;
        cardsCacheDesc = saveDesc;
        cardsCacheContent = g_content.versao;
        cardsCacheNova = novaDesc;
    }
    const std::vector<HomeCardSpec>& cards = cardsCache;
    int count = int(cards.size());
    // Layout v0.14.3: principal grande à esquerda; secundários à direita
    // (um alto sem save; dois empilhados com save). Palco 1280x720.
    const int gap = 24;
    const int baseY = 112;
    const int totalH = 524;
    const int primW = 700;
    const int secX = MARGIN_X + primW + gap;
    const int secW = W - MARGIN_X - secX;
    auto cardRect = [&](int i, int& bx, int& by, int& cw, int& ch) {
        if (i == 0) { bx = MARGIN_X; by = baseY; cw = primW; ch = totalH; }
        else if (count == 2) { bx = secX; by = baseY; cw = secW; ch = totalH; }
        else { int rows = count - 1; int sh = (totalH - gap * (rows - 1)) / rows;
               bx = secX; cw = secW; ch = sh; by = baseY + (i - 1) * (sh + gap); }
    };

    static double lift[4] = {};
    for (int i = 0; i < count; i++) {
        bool f = (i == focusIdx);
        double targetLift = f ? -10.0 : 0.0;
        if (instant) lift[i] = targetLift;
        else lift[i] += (targetLift - lift[i]) * 0.25;

        int bx, by0, cw, ch;
        cardRect(i, bx, by0, cw, ch);
        int by = by0 + int(round(lift[i]));
        const bool primary = (i == 0);
        const bool stacked = (count >= 3 && i > 0);
        Uint8 alpha = f ? 255 : (primary ? 230 : 190);

        if (f) focusGlow(bx, by, cw, ch, RADIUS_HOME_CARD, C_FOCUS, t);
        else drawCardShadow(bx, by, cw, ch, RADIUS_HOME_CARD, 110, 10);
        roundedRectGrad(bx, by, cw, ch, RADIUS_HOME_CARD, hex(HEX_CARD_TOP), hex(HEX_CARD_BOT),
                        f ? C_FOCUS : C_BORDER, f ? 3 : 2, alpha);

        Color tCol = C_TEXT; tCol.a = alpha;
        Color dCol = C_TEXT2; dCol.a = alpha;
        if (stacked) {
            // Secundário empilhado: ícone à esquerda, texto à direita.
            int ax = bx + 14, ay = by + 14, aw = 168, ah = ch - 28;
            roundedRectGrad(ax, ay, aw, ah, RADIUS_PLAYER_CARD - 4, cards[i].artTop, cards[i].artBot, C_BORDER, 1, alpha);
            drawSceneGrid(ax + 4, ay + 4, aw - 8, ah - 8, 28, hex(UiTheme::HEX_AZUL_MEDIO_3A506E, Uint8((48 * int(alpha)) / 255)));
            drawSpriteTinted(cards[i].iconName, ax + (aw - 118) / 2, ay + (ah - 118) / 2, 118, 118, cards[i].iconColor, alpha);
            int tx = bx + 202;
            drawTextFit(g_fontDisp800, cards[i].title, 42, tCol, tx, by + ch / 2 - 26, cw - 218, 0, 30);
            drawTextFit(g_fontUi700, cards[i].desc, 20, dCol, tx, by + ch / 2 + 22, cw - 218, 0, 17);
        } else {
            int artH = primary ? 296 : 300;
            int icoSz = primary ? 224 : 180;
            int ax = bx + 14, ay = by + 14, aw = cw - 28;
            roundedRectGrad(ax, ay, aw, artH, RADIUS_PLAYER_CARD - 4, cards[i].artTop, cards[i].artBot, C_BORDER, 1, alpha);
            drawSceneGrid(ax + 4, ay + 4, aw - 8, artH - 8, 32, hex(UiTheme::HEX_AZUL_MEDIO_3A506E, Uint8((56 * int(alpha)) / 255)));
            drawSpriteTinted(cards[i].iconName, ax + (aw - icoSz) / 2, ay + (artH - icoSz) / 2, icoSz, icoSz, cards[i].iconColor, alpha);
            int titleY = by + 14 + artH + (primary ? 58 : 52);
            drawTextFit(g_fontDisp800, cards[i].title, primary ? 68 : 50, tCol, bx + cw / 2, titleY, cw - 24, 1, 36);
            drawTextFit(g_fontUi700, cards[i].desc, primary ? 27 : 22, dCol, bx + cw / 2, titleY + (primary ? 52 : 46), cw - 24, 1, 18);
            if (!cards[i].saveTag.empty()) {
                SealSpec chip = sealTone(SealTone::SaveChip, cards[i].saveTag, "v16_check");
                chip.h = 36; chip.radius = 15; chip.fontPx = FONT_HOME_SAVE_CHIP; chip.minPx = FONT_HOME_SAVE_CHIP;
                chip.iconSz = 20; chip.iconDx = 10; chip.textDx = 38;
                chip.widthPad = 52; chip.fitSlack = 52; chip.alpha = alpha;
                int chipW = measureSealFit(chip);
                drawSealFit(bx + (cw - chipW) / 2, titleY + 82, chipW, chip);
            }
        }

        onHit(bx, by, cw, ch, i);
    }

    drawFooter({{"D-Pad", g_content.rodapeEscolher}, {"A", g_content.rodapeAbrir},
                {"B", g_content.rodapeSair}, {"ZL+ZR", g_content.rodapeAtualizar}}, 1, t);
}

// ============================================================================
// LÓGICA DA HOME (piloto da modularização — v0.9.7)
// Tudo que é só da tela Home mora neste arquivo: cards, desenho, descrição do
// save, foco/navegação e decisão de comandos (incl. ZL+ZR = atualizar).
// O main.cpp só traduz os botões físicos para HomeInput e executa o comando
// retornado (trocar de tela, som, carregar save). Comportamento idêntico ao
// que vivia no main.cpp — nenhuma mudança visual ou de regra nesta etapa.
// Para editar SÓ a Home numa atualização futura, mexa neste arquivo.
// ============================================================================

// Descrição do card CONTINUAR a partir do estado da partida salva.
static inline std::string homeSaveDesc(bool hasGame, int missionIndex,
                                       int resistanceScore, int spyScore, int playerCount = 0) {
    if (!hasGame) return "Retomar partida salva";
    std::string d;
    if (playerCount >= 5 && playerCount <= 10) d += std::to_string(playerCount) + " jogadores · ";
    d += "Rodada " + std::to_string(missionIndex + 1) + " · Resistência " +
         std::to_string(resistanceScore) + " × " + std::to_string(spyScore) + " Espiões";
    return d;
}

// Cards atuais da Home (2 sem save / 3 com save).
static inline std::vector<HomeCardSpec> homeItems(bool hasSave, const std::string& saveDesc) {
    return buildHomeCards(hasSave, saveDesc);
}

// Botões já traduzidos pelo main.cpp (sem depender de libnx aqui).
struct HomeInput {
    bool navNext = false; // Baixo/Direita (D-Pad ou analógico)
    bool navPrev = false; // Cima/Esquerda
    bool zlZr    = false; // ZL+ZR juntos = atualizar o jogo
    bool x       = false; // tutorial
    bool plus    = false; // nova partida (Setup)
    bool minus   = false; // tela de rede/atualização
    bool b       = false; // sair do jogo
    bool a       = false; // abrir card em foco
};

// O que o main.cpp deve executar depois da decisão da Home.
enum class HomeCommand {
    NoCommand,          // só navegação (ou nada)
    ForceUpdate,   // ZL+ZR: checar atualização e ir para a tela de rede
    OpenTutorial,  // (X)
    OpenSetup,     // (+) ou card NOVA PARTIDA
    OpenNet,       // (−)
    Quit,          // (B)
    OpenRules,     // card REGRAS
    ContinueSave,  // card CONTINUAR
    OpenBoardSetup, // card MODO TABULEIRO
};

struct HomeDecision {
    int focus;           // foco resultante (já limitado aos cards existentes)
    int navClicks;       // cliques de navegação a tocar (0, 1 ou 2 — igual ao original)
    HomeCommand command; // comando a executar (None = nenhum)
};

// Decisão completa de um frame de entrada na Home.
// Mesma ordem de prioridade que vivia no main.cpp: navegação primeiro
// (next depois prev), depois ZL+ZR > X > + > − > B > A.
static inline HomeDecision homeHandleInput(int focus, const std::vector<HomeCardSpec>& items,
                                           const HomeInput& in) {
    HomeDecision d{focus, 0, HomeCommand::NoCommand};
    const int count = int(items.size());
    if (count <= 0) return d;
    if (d.focus >= count) d.focus = count - 1;
    if (d.focus < 0) d.focus = 0;

    if (in.navNext) {
        d.focus = std::min(count - 1, d.focus + 1);
        d.navClicks++;
    }
    if (in.navPrev) {
        d.focus = std::max(0, d.focus - 1);
        d.navClicks++;
    }

    if (in.zlZr)       d.command = HomeCommand::ForceUpdate;
    else if (in.x)     d.command = HomeCommand::OpenTutorial;
    else if (in.plus)  d.command = HomeCommand::OpenSetup;
    else if (in.minus) d.command = HomeCommand::OpenNet;
    else if (in.b)     d.command = HomeCommand::Quit;
    else if (in.a) {
        // Atualizar é só ZL+ZR no rodapé (sem card, sem action 2).
        const int act = items[std::min(d.focus, count - 1)].action;
        if (act == 0)      d.command = HomeCommand::OpenSetup;
        else if (act == 1) d.command = HomeCommand::OpenRules;
        else if (act == 5) d.command = HomeCommand::ContinueSave;
        else if (act == 6) d.command = HomeCommand::OpenBoardSetup;
    }
    return d;
}
