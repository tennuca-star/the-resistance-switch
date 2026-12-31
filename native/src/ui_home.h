// ui_home.h — Tela 1: HOME NOVA fiel ao Figma (assets/figma/cabecalho.png +
// opcoes_home.png + rodape.png, docs/FIGMA_ORGANIZADO.md — v0.18.0).
// Cabeçalho sólido #060B11 com título "A RESISTÊNCIA", fileira única de cards
// verticais (4 sem save / 5 com save): Continuar, Nova Partida, Controles,
// Agentes e Regras e Ajustes; atualizar por ZL+ZR no rodapé colorido.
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
    int action; // 5 = Continuar, 0 = Nova Partida, 7 = Controles, 8 = Agentes, 1 = Regras e Ajustes
};

// Paleta extraída pixel a pixel de assets/figma/opcoes_home.png:
//  - Continuar (com save): Dourado tático (#302816 -> #241D0F)
//  - Nova Partida:         Azul resistência (#0B345C -> #07223D)
//  - Controles:            Verde esmeralda (#16312D -> #0F2320)
//  - Agentes:              Vinho espião (#301515 -> #220E0E)
//  - Regras e Ajustes:     Grafite (#232323 -> #191919)
static inline std::vector<HomeCardSpec> buildHomeCards(bool hasSave, const std::string& saveDesc,
                                                        const std::string& novaDesc = "") {
    using namespace UiTheme;
    std::vector<HomeCardSpec> cards;
    const std::string novaD = novaDesc.empty() ? "Escolha TV ou Tabuleiro, 5 a 10 agentes" : novaDesc;
    if (hasSave) {
        cards.push_back({"v16_history", g_content.homeContinuarTitulo,
                         saveDesc.empty() ? g_content.homeContinuarDesc : saveDesc,
                         g_content.homeContinuarTag,
                         hex(0x302816), hex(0x241D0F), hex(HEX_ID_DOURADO), 5});
    }
    cards.push_back({"v16_shield", g_content.homeNovaTitulo, novaD, "",
                     hex(0x0B345C), hex(0x07223D), hex(HEX_ID_VOTOU), 0});
    cards.push_back({"v16_gamepads", "CONTROLES", "1 controle, Joy-Con deitado ou até 8", "",
                     hex(0x16312D), hex(0x0F2320), hex(HEX_ID_APROVADO), 7});
    cards.push_back({"v16_users", "AGENTES", "Os 18 agentes fixos da mesa", "",
                     hex(0x301515), hex(0x220E0E), hex(0xFF5A63), 8});
    cards.push_back({"v16_book", "REGRAS E AJUSTES", "Como jogar, papéis, som e Wi-Fi", "",
                     hex(0x232323), hex(0x191919), hex(0xCBD5E1), 1});
    return cards;
}

// Renderiza a Tela 1 (HOME NOVA) fiel a cabecalho.png + opcoes_home.png + rodape.png
template <typename HitFn>
static inline void renderHomeV16(double t, int focusIdx, bool hasSave, const std::string& saveDesc,
                                 const char* versionStr, HitFn onHit, bool instant = false,
                                 const std::string& novaDesc = "") {
    using namespace UiTheme;

    // 1. Cabeçalho fiel a assets/figma/cabecalho.png (#060B11 + linha #313842)
    const int hdrH = 84;
    setColor(hex(0x060B11));
    SDL_Rect hdrBg{0, 0, W, hdrH};
    SDL_RenderFillRect(g_ren, &hdrBg);
    setColor(hex(0x313842));
    SDL_Rect hdrLine{0, hdrH - 2, W, 2};
    SDL_RenderFillRect(g_ren, &hdrLine);

    drawText(g_fontDisp800, "A RESISTÊNCIA", 54, hex(0xFFFFFF), W / 2, hdrH / 2 + 1, 1);

    // Relógio discreto à esquerda e versão à direita
    {
        const std::string& clk = currentClockHHMM();
        drawText(g_fontDisp700, clk, 26, C_TEXT2, 42, hdrH / 2 + 1, 0);

        std::string ver = std::string("v") + versionStr + " · Conteúdo v" + std::to_string(g_content.versao);
        int verW = textWidth(g_fontDisp700, ver, 18) + 28;
        int verX = W - 36 - verW;
        roundedRect(verX, 25, verW, 34, 17, hex(HEX_ID_FUNDO), hex(0x313842), 1);
        drawText(g_fontDisp700, ver, 18, C_TEXT2, verX + verW / 2, 43, 1);
    }

    // 2. Cache dos cards (4 sem save / 5 com save)
    static std::vector<HomeCardSpec> cardsCache;
    static bool cardsCacheHasSave = false;
    static std::string cardsCacheDesc;
    static int cardsCacheContent = -1;
    static std::string cardsCacheNova;
    if (cardsCache.empty() || cardsCacheHasSave != hasSave || cardsCacheDesc != saveDesc ||
        cardsCacheContent != g_content.versao || cardsCacheNova != novaDesc) {
        cardsCache = buildHomeCards(hasSave, saveDesc, novaDesc);
        cardsCacheHasSave = hasSave;
        cardsCacheDesc = saveDesc;
        cardsCacheContent = g_content.versao;
        cardsCacheNova = novaDesc;
    }
    const std::vector<HomeCardSpec>& cards = cardsCache;
    int count = int(cards.size());

    // 3. Fileira única de cards verticais fiéis a assets/figma/opcoes_home.png
    const int cardH = 496;
    const int baseY = 122;
    const int gap = (count >= 5) ? 20 : 28;
    const int cardW = (count >= 5) ? 222 : 254;
    const int totalW = count * cardW + (count - 1) * gap;
    const int startX = (W - totalW) / 2;

    static double lift[6] = {};
    for (int i = 0; i < count; i++) {
        bool f = (i == focusIdx);
        double targetLift = f ? -10.0 : 0.0;
        if (instant) lift[i] = targetLift;
        else lift[i] += (targetLift - lift[i]) * 0.25;

        int bx = startX + i * (cardW + gap);
        int by = baseY + int(std::round(lift[i]));
        Uint8 alpha = f ? 255 : 228;
        const int cardR = 24;

        if (f) focusGlow(bx, by, cardW, cardH, cardR, hex(HEX_ID_SELECIONANDO), t);
        else drawCardShadow(bx, by, cardW, cardH, cardR, 125, 8);

        roundedRectGrad(bx, by, cardW, cardH, cardR,
                        hex(0x0D131F), hex(0x070B13),
                        f ? hex(HEX_ID_SELECIONANDO) : hex(HEX_ID_BORDA),
                        f ? 4 : 3, alpha);

        // Caixa interna colorida no topo (~64% da altura do card)
        const int pad = 10;
        const int artX = bx + pad;
        const int artY = by + pad;
        const int artW = cardW - 2 * pad;
        const int artH = 314;
        roundedRectGrad(artX, artY, artW, artH, 16,
                        cards[i].artTop, cards[i].artBot,
                        f ? hex(HEX_ID_SELECIONANDO, 190) : hex(0x6B7280, 175),
                        1, alpha);

        const int icoSz = 112;
        drawSpriteTinted(cards[i].iconName,
                         artX + (artW - icoSz) / 2,
                         artY + (artH - icoSz) / 2 + (cards[i].saveTag.empty() ? 0 : 12),
                         icoSz, icoSz, cards[i].iconColor, alpha);

        if (!cards[i].saveTag.empty()) {
            int tagW = std::min(artW - 20, textWidth(g_fontDisp700, cards[i].saveTag, 16) + 36);
            int tagX = artX + (artW - tagW) / 2;
            roundedRect(tagX, artY + 14, tagW, 28, 14,
                        hex(0x050910, 225), hex(HEX_ID_DOURADO, alpha), 1);
            drawSpriteTinted("v16_check", tagX + 9, artY + 20, 16, 16,
                             hex(HEX_ID_DOURADO, alpha), alpha);
            drawText(g_fontDisp700, cards[i].saveTag, 16, hex(HEX_ID_SELECIONANDO, alpha),
                     tagX + 29 + (tagW - 34) / 2, artY + 29, 1);
        }

        const int titleY = artY + artH + 44;
        Color titleCol = hex(0xFFFFFF, f ? 255 : 238);
        drawTextFit(g_fontDisp800, cards[i].title, 44, titleCol,
                    bx + cardW / 2, titleY, cardW - 20, 1, 26);

        Color descCol = hex(0xA6B3C4, f ? 255 : 215);
        drawWrapped(g_fontDisp600, cards[i].desc, 22, descCol,
                    bx + cardW / 2, titleY + 46, cardW - 30, 26, 1);

        onHit(bx, by, cardW, cardH, i);
    }

    drawFooter({{"D-Pad", g_content.rodapeEscolher}, {"A", g_content.rodapeAbrir},
                {"B", g_content.rodapeSair}, {"ZL+ZR", g_content.rodapeAtualizar}}, 1, t);
}

// Descrição do card CONTINUAR a partir do estado da partida salva.
static inline std::string homeSaveDesc(bool hasGame, int missionIndex,
                                       int resistanceScore, int spyScore, int playerCount = 0) {
    if (!hasGame) return "Retomar partida salva";
    std::string d;
    if (playerCount >= 5 && playerCount <= 10) d += std::to_string(playerCount) + " jogadores · ";
    d += "Rodada " + std::to_string(missionIndex + 1) + " · " +
         std::to_string(resistanceScore) + " × " + std::to_string(spyScore);
    return d;
}

static inline std::vector<HomeCardSpec> homeItems(bool hasSave, const std::string& saveDesc) {
    return buildHomeCards(hasSave, saveDesc);
}

struct HomeInput {
    bool navNext = false;
    bool navPrev = false;
    bool zlZr    = false;
    bool x       = false;
    bool plus    = false;
    bool minus   = false;
    bool b       = false;
    bool a       = false;
};

enum class HomeCommand {
    NoCommand,
    ForceUpdate,
    OpenTutorial,
    OpenSetup,
    OpenNet,
    Quit,
    OpenRules,
    ContinueSave,
    OpenBoardSetup,
    OpenPadCenter,
    OpenAgentsCenter,
};

struct HomeDecision {
    int focus;
    int navClicks;
    HomeCommand command;
};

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
        const int act = items[std::min(d.focus, count - 1)].action;
        if (act == 0)      d.command = HomeCommand::OpenSetup;
        else if (act == 1) d.command = HomeCommand::OpenRules;
        else if (act == 2) d.command = HomeCommand::ForceUpdate;
        else if (act == 5) d.command = HomeCommand::ContinueSave;
        else if (act == 6) d.command = HomeCommand::OpenBoardSetup;
        else if (act == 7) d.command = HomeCommand::OpenPadCenter;
        else if (act == 8) d.command = HomeCommand::OpenAgentsCenter;
    }
    return d;
}
