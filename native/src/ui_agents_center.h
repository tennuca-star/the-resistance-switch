// ui_agents_center.h — CENTRAL DE AGENTES — 18 AGENTES FIXOS (v0.18.0)
// Todos os 18 agentes têm nome e foto oficiais FIXOS (agente_01..18.png +
// game::kFamilyRoster[18]). Sem renomear e sem trocar foto!
// Layout Figma:
//  - Esquerda: grade 6×3 limpa com os 18 cards quadrados (foto limpa sem banho
//    de cor, nome metálico, borda verde + assento P1..P10 quando na mesa).
//  - Direita: grande prévia vertical (card_vertical) do agente em foco com
//    foto em destaque, status na mesa, alternância Humano/Robô e contador.
#pragma once
#include "game_core.h"
#include "ui_gfx.h"
#include <string>
#include <vector>

struct AgentsCenterData {
    int focus = 0;           // 0..17
    int targetCount = 6;     // 5..10 (no fluxo de preparação)
    bool inWizard = false;   // true = Passo 4 da preparação; false = Home
    bool sel[18] = {};       // quem participa da mesa
    bool isBot[18] = {};     // quem é robô
};

template <typename HitFn>
static inline void renderAgentsCenter(const AgentsCenterData& d, double t, HitFn onHit) {
    using namespace UiTheme;
    using namespace game;

    if (d.inWizard) {
        drawWizardHeader("ESCOLHA OS AGENTES", 3, onHit);
    } else {
        const int hdrH = 84;
        setColor(hex(0x060B11));
        SDL_Rect bar{0, 0, W, hdrH}; SDL_RenderFillRect(g_ren, &bar);
        setColor(hex(0x313842));
        SDL_Rect ln{0, hdrH - 2, W, 2}; SDL_RenderFillRect(g_ren, &ln);
        drawText(g_fontDisp800, "CENTRAL DE AGENTES · ELENCO FIXO", 44, hex(0xFFFFFF), 42, hdrH / 2 + 1, 0);
    }

    // Calcula assentos P1..P10 na ordem atual
    int seatOf[18];
    int selectedCount = 0;
    for (int i = 0; i < 18; i++) {
        if (d.sel[i]) seatOf[i] = ++selectedCount;
        else seatOf[i] = 0;
    }

    // Badge contador no cabeçalho (modo standalone) ou sub-faixa
    if (!d.inWizard) {
        std::string cntTxt = std::to_string(selectedCount) + " NA MESA (5 A 10)";
        bool ok = (selectedCount >= 5 && selectedCount <= 10);
        int bw = textWidth(g_fontDisp800, cntTxt, 22) + 34;
        roundedRect(W - 42 - bw, 24, bw, 36, 18,
                    ok ? hex(0x16312D) : hex(0x4A121B),
                    ok ? hex(HEX_ID_APROVADO) : hex(HEX_ID_ALVO), 2);
        drawText(g_fontDisp800, cntTxt, 22, ok ? hex(0x86EFAC) : hex(0xFCA5A5),
                 W - 42 - bw / 2, 43, 1);
    }

    // 1. Grade 6×3 à esquerda (x=36..866, y=102..634)
    const int cols = 6;
    const int gx0 = 36, gy0 = 102;
    const int gapX = 12, gapY = 12;
    const int cw = 128, ch = 166;

    for (int i = 0; i < 18; i++) {
        int col = i % cols, row = i / cols;
        int x = gx0 + col * (cw + gapX);
        int y = gy0 + row * (ch + gapY);
        bool f = (d.focus == i);
        bool on = d.sel[i];

        PlayerBannerSpec b;
        b.kind = PlayerBannerKind::Square;
        b.name = kFamilyRoster[i];
        b.avatarIdx = i; // FIXO: agente_01..18.png
        b.seatNum = seatOf[i];
        b.goldTag = (seatOf[i] == 1);
        b.alpha = (on || f) ? 255 : 155;
        b.radius = 18;
        b.border = on ? hex(HEX_ID_APROVADO) : hex(0x475569);
        b.borderW = on ? 3 : 2;
        b.focused = f;
        b.focusAccent = hex(HEX_ID_SELECIONANDO);
        b.t = t;
        b.shadowAlpha = f ? 150 : 90;
        b.shadowDy = 5;
        b.pad = 3;
        b.namePx = 30;
        b.nameY = ch - 22;
        b.gradientH = 70;
        b.state = on ? CardState::Battle : CardState::None;
        b.stateIcon = false; // sem poluir o grid pequeno: P# + borda verde já dizem tudo!
        drawPlayerBanner(x, y, cw, ch, b);

        if (on && d.isBot[i]) {
            roundedRect(x + cw - 52, y + 7, 45, 22, 11, hex(0x060B11, 232), hex(HEX_ID_VOTOU), 1);
            drawText(g_fontDisp800, "ROBÔ", 14, hex(0x7DD3FC), x + cw - 29, y + 19, 1);
        }

        onHit(x, y, cw, ch, 400 + i);
    }

    // 2. Painel Spotlight à direita (x=888..1244, y=102..634)
    const int sx = 888, sy = 102, sw = 356, sh = 522;
    int fi = std::max(0, std::min(17, d.focus));
    bool fOn = d.sel[fi];
    bool fBot = d.isBot[fi];

    // Grande card vertical fiel a assets/figma/card_vertical.png (321×520)!
    int vcH = 374;
    PlayerBannerSpec spot;
    spot.kind = PlayerBannerKind::Vertical;
    spot.name = kFamilyRoster[fi];
    spot.avatarIdx = fi; // FIXO
    spot.seatNum = seatOf[fi];
    spot.goldTag = (seatOf[fi] == 1);
    spot.radius = 28;
    spot.border = fOn ? hex(HEX_ID_APROVADO) : hex(HEX_ID_BORDA);
    spot.borderW = 4;
    spot.pad = 4;
    spot.namePx = 68;
    spot.nameY = vcH - 36;
    spot.gradientH = 148;
    spot.state = fOn ? CardState::Battle : CardState::None;
    spot.stateIcon = fOn;
    spot.t = t;
    drawPlayerBanner(sx, sy, sw, vcH, spot);

    // Caixa de status e controles abaixo do card vertical
    int infoY = sy + vcH + 14;
    int infoH = sh - vcH - 14;
    roundedRectGrad(sx, infoY, sw, infoH, 20, hex(0x111926), hex(0x050910), hex(0x313842), 2);

    // Status do agente focado
    std::string stTxt = !fOn ? "FORA DA PARTIDA"
                      : (fBot ? ("NA MESA · P" + std::to_string(seatOf[fi]) + " (ROBÔ)")
                              : ("NA MESA · ASSENTO P" + std::to_string(seatOf[fi])));
    Color stCol = !fOn ? C_TEXT2 : (fBot ? hex(0x7DD3FC) : hex(0x86EFAC));
    drawText(g_fontDisp800, stTxt, 27, stCol, sx + sw / 2, infoY + 30, 1);

    // Contador da mesa (meta vs atual)
    bool countOk = d.inWizard ? (selectedCount == d.targetCount)
                              : (selectedCount >= 5 && selectedCount <= 10);
    std::string cntLine = d.inWizard
        ? ("MESA: " + std::to_string(selectedCount) + " DE " + std::to_string(d.targetCount) + " ESCOLHIDOS")
        : ("ELENCO ATIVO: " + std::to_string(selectedCount) + " DE 10 MÁX.");
    roundedRect(sx + 18, infoY + 54, sw - 36, 36, 18,
                countOk ? hex(0x16312D) : hex(0x302816),
                countOk ? hex(HEX_ID_APROVADO) : hex(HEX_ID_DOURADO), 2);
    drawText(g_fontDisp800, cntLine, 21, countOk ? hex(0x86EFAC) : hex(HEX_ID_SELECIONANDO),
             sx + sw / 2, infoY + 73, 1);

    drawText(g_fontDisp600, "18 agentes oficiais com foto e nome fixos", 18, C_MUTED,
             sx + sw / 2, infoY + 112, 1);

    if (d.inWizard) {
        drawFooter({{"D-Pad", "Escolher agente"},
                    {"A", fOn ? "Tirar da mesa" : "Colocar na mesa"},
                    {"X", fBot ? "Virar Humano" : "Virar Robô"},
                    {"+", "Avançar para Regras"},
                    {"B", "Voltar"}}, countOk ? 3 : 1, t);
    } else {
        drawFooter({{"D-Pad", "Escolher agente"},
                    {"A", fOn ? "Tirar da mesa" : "Colocar na mesa"},
                    {"X", fBot ? "Virar Humano" : "Virar Robô"},
                    {"B", "Salvar e Voltar"}}, 1, t);
    }
}
