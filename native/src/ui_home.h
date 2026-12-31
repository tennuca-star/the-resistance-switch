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
    const std::string novaD = novaDesc.empty() ? "TV ou tabuleiro · 5–10 agentes" : novaDesc;
    cards.push_back({"v16_shield", g_content.homeNovaTitulo, novaD, "",
                     hex(0x0C3A66), hex(0x071F38), hex(0x5DB9FF), 0});
    if (hasSave) {
        cards.push_back({"v16_history", g_content.homeContinuarTitulo,
                         saveDesc.empty() ? g_content.homeContinuarDesc : saveDesc,
                         g_content.homeContinuarTag,
                         hex(0x3A2F16), hex(0x1E180B), hex(HEX_ID_DOURADO), 5});
    }
    cards.push_back({"v16_book", "REGRAS", "Aprenda cada papel", "",
                     hex(0x262A31), hex(0x15181D), hex(0xE8EEF6), 1});
    cards.push_back({"v16_gamepads", "AJUSTES", "Controles, som e conexão", "",
                     hex(0x17304A), hex(0x0B1B2C), hex(0x5DB9FF), 9});
    cards.push_back({"v16_clock", "ATUALIZAR", "Veja se há versão nova", "",
                     hex(0x2A3444), hex(0x141B26), hex(HEX_ID_SELECIONANDO), 2});
    return cards;
}

// Renderiza a Tela 1 (fallback SDL2 caso RmlUi nao esteja ativa)
template <typename HitFn>
static inline void renderHomeV16(double t, int focusIdx, bool hasSave, const std::string& saveDesc,
                                 const char* versionStr, HitFn onHit, bool instant = false,
                                 const std::string& novaDesc = "") {
    using namespace UiTheme;
    const int hdrH = 84;
    setColor(hex(0x060B11));
    SDL_Rect hdrBg{0, 0, W, hdrH};
    SDL_RenderFillRect(g_ren, &hdrBg);
    setColor(hex(0x313842));
    SDL_Rect hdrLine{0, hdrH - 2, W, 2};
    SDL_RenderFillRect(g_ren, &hdrLine);
    drawText(g_fontDisp800, "A RESISTÊNCIA", 54, hex(0xFFFFFF), W / 2, hdrH / 2 + 1, 1);

    std::string ver = std::string("v") + versionStr;
    int verW = textWidth(g_fontUi600, ver, 18) + 34;
    int verX = W - 36 - verW;
    roundedRect(verX, 25, verW, 34, 17, hex(HEX_ID_FUNDO), hex(HEX_ID_DOURADO, 120), 1);
    drawText(g_fontUi600, ver, 18, hex(0xE8EEF6), verX + verW / 2, 43, 1);

    auto cards = buildHomeCards(hasSave, saveDesc, novaDesc);
    int count = int(cards.size());
    const int cardH = 496, baseY = 122, gap = 20;
    const int cardW = (W - 72 - (count - 1) * gap) / std::max(1, count);
    const int startX = (W - (count * cardW + (count - 1) * gap)) / 2;
    for (int i = 0; i < count; i++) {
        bool f = (i == focusIdx);
        int bx = startX + i * (cardW + gap);
        int by = baseY - (f ? 10 : 0);
        roundedRectGrad(bx, by, cardW, cardH, 24, hex(0x111926), hex(0x070B13),
                        f ? hex(HEX_ID_SELECIONANDO) : hex(HEX_ID_BORDA), f ? 4 : 3, 255);
        drawTextFit(g_fontDisp800, cards[i].title, 36, hex(0xFFFFFF), bx + cardW / 2, by + 350, cardW - 20, 1, 24);
        onHit(bx, by, cardW, cardH, i);
    }
    (void)instant; (void)t;
}

// Descrição do card CONTINUAR a partir do estado da partida salva.
static inline std::string homeSaveDesc(bool hasGame, int missionIndex,
                                       int resistanceScore, int spyScore, int playerCount = 0) {
    if (!hasGame) return "Retomar partida salva";
    std::string d;
    if (playerCount >= 5 && playerCount <= 10) d += std::to_string(playerCount) + " jogadores · ";
    d += "Rodada " + std::to_string(missionIndex + 1) + " de 5 · " +
         std::to_string(resistanceScore) + " × " + std::to_string(spyScore);
    return d;
}

static inline std::vector<HomeCardSpec> homeItems(bool hasSave, const std::string& saveDesc) {
    return buildHomeCards(hasSave, saveDesc);
}

struct HomeInput {
    bool navLeft  = false;
    bool navRight = false;
    bool navUp    = false;
    bool navDown  = false;
    bool navNext  = false;
    bool navPrev  = false;
    bool zlZr     = false;
    bool x        = false;
    bool plus     = false;
    bool minus    = false;
    bool b        = false;
    bool a        = false;
};

enum class HomeCommand {
    NoCommand,
    ForceUpdate,
    OpenUpdatePopup,
    OpenTutorial,
    OpenSetup,
    OpenNet,
    Quit,
    OpenRules,
    OpenSettings,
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

    // Layout 2D da Home aprovada:
    //   Com save (count == 5): linha 0 = [0: Nova Partida, 1: Continuar], linha 1 = [2: Regras, 3: Ajustes, 4: Atualizar]
    //   Sem save (count == 4): linha 0 = [0: Nova Partida],               linha 1 = [1: Regras, 2: Ajustes, 3: Atualizar]
    const int topCount = (count >= 5) ? 2 : 1;
    const int prevFocus = d.focus;

    if (in.navRight || in.navNext) {
        d.focus = std::min(count - 1, d.focus + 1);
    } else if (in.navLeft || in.navPrev) {
        d.focus = std::max(0, d.focus - 1);
    } else if (in.navDown) {
        if (d.focus < topCount) {
            if (topCount == 2) d.focus = (d.focus == 0) ? 2 : 4;
            else d.focus = 1;
        }
    } else if (in.navUp) {
        if (d.focus >= topCount) {
            int secCol = d.focus - topCount; // 0=Regras, 1=Ajustes, 2=Atualizar
            if (topCount == 2) d.focus = (secCol >= 2) ? 1 : 0;
            else d.focus = 0;
        }
    }
    if (d.focus != prevFocus) d.navClicks++;

    if (in.zlZr)       d.command = HomeCommand::OpenUpdatePopup;
    else if (in.x)     d.command = HomeCommand::OpenTutorial;
    else if (in.plus)  d.command = HomeCommand::OpenSetup;
    else if (in.minus) d.command = HomeCommand::OpenNet;
    else if (in.b)     d.command = HomeCommand::Quit;
    else if (in.a) {
        const int act = items[std::min(d.focus, count - 1)].action;
        if (act == 0)      d.command = HomeCommand::OpenSetup;
        else if (act == 1) d.command = HomeCommand::OpenRules;
        else if (act == 2) d.command = HomeCommand::OpenUpdatePopup;
        else if (act == 5) d.command = HomeCommand::ContinueSave;
        else if (act == 6) d.command = HomeCommand::OpenBoardSetup;
        else if (act == 7) d.command = HomeCommand::OpenPadCenter;
        else if (act == 8) d.command = HomeCommand::OpenAgentsCenter;
        else if (act == 9) d.command = HomeCommand::OpenSettings;
    }
    return d;
}
