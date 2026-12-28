// ui_rules.h — Regras, papéis, controles e configurações
// Tela desfragmentada (v0.9.8): desenho desta tela mora aqui; componentes
// compartilhados vêm de ui_gfx.h/ui_theme.h. Incluído pelo main.cpp.
#pragma once

static void drawRules() {
    drawPanelShell("REGRAS E CONFIGURAÇÕES", "Use L / R para trocar de aba e B para voltar.");
    const char* tabs[4] = {"REGRAS", "PAPÉIS", "CONTROLES", "CONFIGURAÇÕES"};
    for (int i = 0; i < 4; i++) {
        int tw = 276, tx = 56 + i * (tw + 16), ty = 110;
        bool active = g_rulesTab == i;
        roundedRect(tx, ty, tw, 46, 10, active ? hex(UiTheme::HEX_AMARELO_FUNDO_2D2614) : C_TAB, active ? C_FOCUS : C_BORDER, active ? 3 : 2);
        if (active) drawTacticalCorners(tx - 4, ty - 4, tw + 8, 54, 12, C_FOCUS, 2);
        drawText(g_fontDisplay, tabs[i], 19, active ? C_FOCUS : C_TEXT2, tx + tw / 2, ty + 24, 1);
        addHit(tx, ty, tw, 46, HIT_RULES_TAB, i);
    }
    int bx = 56, by = 176, bw = 1168;
    if (g_rulesTab == 0) {
        struct RuleCard { const char* num; const char* title; const char* desc; const char* spr; Color accent; Color topBg; };
        RuleCard cards[4] = {
            {"PASSO 1", "OBJETIVO",
             "Time Azul vence 3 missões. Time Vermelho sabota 3 missões ou força 5 rejeições seguidas.",
             "resistance_shield", C_RES, hex(UiTheme::HEX_AZUL_FUNDO_0B243B)},
            {"PASSO 2", "EQUIPE & VOTO",
             "O Líder convoca os agentes. Todos votam: maioria aprova; empate rejeita e o líder passa.",
             "leader_crown", C_FOCUS, hex(UiTheme::HEX_LARANJA_FUNDO_2E2109)},
            {"PASSO 3", "MISSÃO SECRETA",
             "Só quem foi escalado joga carta oculta. Em geral, 1 única sabotagem já derruba a missão.",
             "card_sabotage", C_SPY, hex(UiTheme::HEX_VERMELHO_FUNDO_360C14)},
            {"PASSO 4", "MISSÃO 4 & TIRO",
             "Com 7 a 10 jogadores, a Missão 4 exige 2 sabotagens. No Completo, o Assassino tem 1 tiro final!",
             "assassin_crosshair", hex(UiTheme::HEX_ROXO_CLARO_A855F7), hex(UiTheme::HEX_ROXO_FUNDO_211138)},
        };
        int gap = 18;
        int cw = (bw - 3 * gap) / 4, ch = 456;
        for (int i = 0; i < 4; i++) {
            int cx = bx + i * (cw + gap);
            roundedRect(cx + 4, by + 6, cw, ch, 16, {0, 0, 0, 120}, {0, 0, 0, 0}, 0);
            roundedRect(cx, by, cw, ch, 16, C_CARD, cards[i].accent, 2);
            roundedRect(cx + 3, by + 3, cw - 6, 178, 13, cards[i].topBg, cards[i].topBg, 0);
            roundedRect(cx + 22, by + 14, 96, 26, 13, cards[i].accent, cards[i].accent, 0);
            drawText(g_fontBodyBold, cards[i].num, 15, C_DARK, cx + 70, by + 27, 1);
            drawSprite(cards[i].spr, cx + (cw - 116) / 2, by + 48, 116);
            drawText(g_fontDisplay, cards[i].title, 24, cards[i].accent, cx + cw / 2, by + 218, 1);
            drawWrapped(g_fontBody, cards[i].desc, 19, C_TEXT, cx + cw / 2, by + 266, cw - 30, 28, 1);
        }
    } else if (g_rulesTab == 1) {
        game::Role roles[8] = {game::Role::Resistance, game::Role::Commander, game::Role::Bodyguard,
            game::Role::Spy, game::Role::Assassin, game::Role::FalseCommander,
            game::Role::DeepCover, game::Role::BlindSpy};
        for (int i = 0; i < 8; i++) {
            int col = i % 2, row = i / 2;
            int rx = bx + col * (bw / 2 + 10), ry = by + row * 114, rw = bw / 2 - 10;
            auto meta = game::roleMeta(roles[i]);
            roundedRect(rx, ry, rw, 102, 12, C_CARD, C_BORDER, 2);
            drawSprite(meta.spriteKey, rx + 14, ry + 17, 68);
            drawText(g_fontDisplay, meta.name, 24, roleColor(roles[i]), rx + 96, ry + 30);
            drawWrapped(g_fontBody, meta.summary, 18, C_TEXT2, rx + 96, ry + 62, rw - 112, 22);
        }
    } else if (g_rulesTab == 2) {
        struct R { const char* k; const char* d; };
        R rows[6] = {
            {"D-Pad / Analógico", "Navegar e escolher (toque na tela funciona no portátil)"},
            {"(Y) / (A)", "(Y) aprova / sucesso à esquerda  •  (A) rejeita / sabotar à direita"},
            {"(X) / (−) / (+)", "(X) dossiê da partida  •  (−) pausar  •  (+) confirmar equipe"},
            {"Segurar (A)", "Revela seu papel secreto e atira no tiro final (1,2 segundo)"},
            {"ZL + ZR", "Atualizar o jogo pelo Wi-Fi (na tela inicial)"},
            {"L / R", "Trocar aba e rodada do dossiê"},
        };
        for (int i = 0; i < 6; i++) {
            int ry = by + i * 62;
            roundedRect(bx, ry, bw, 52, 12, C_CARD, C_BORDER, 2);
            if (std::string(rows[i].k) == "A" || std::string(rows[i].k) == "B")
                drawButtonCross(bx + 56, ry + 28, rows[i].k[0], 15);
            else if (std::string(rows[i].k) == "L / R") drawShoulderIcon(bx + 56, ry + 28, "L/R");
            else if (std::string(rows[i].k).rfind("D-Pad", 0) == 0) drawDpadIcon(bx + 56, ry + 28);
            else drawText(g_fontDisplay, rows[i].k, 22, C_FOCUS, bx + 26, ry + 29);
            drawText(g_fontBody, rows[i].d, 20, C_TEXT, bx + 380, ry + 29);
        }
        int ry = by + 6 * 62 + 8;
        roundedRect(bx, ry, bw, 98, 14, hex(UiTheme::HEX_VERMELHO_FUNDO_2B1115), C_SPY, 2);
        drawText(g_fontDisplay, "Vibração inequívoca por facção (individual por controle!)", 25, C_FOCUS, bx + 28, ry + 30);
        drawText(g_fontBodyBold, "1 pulso curto = Resistência (Azul)  •  2 pulsos = Especial Azul  •  3 pulsos fortes = ESPIÃO!",
                 20, C_TEXT, bx + 28, ry + 68);
    } else {
        const char* ctrl[3] = {"1 controle (passa e joga)", "Multi-controle (até 8)", "Duplas (2 por controle)"};
        std::string labels[9] = {"Vibração", "Volume do som", "Controles", "Votação da equipe", "Tema visual",
                                 "Cronômetro", "Modo Mediador (Guia)", "Teste e Mapa de Controles", "Apagar partida salva"};
        std::string values[9] = {
            g_rumble ? "Ligada" : "Desligada",
            kVolumeLabels[g_volumeLevel],
            ctrl[g_controlMode],
            kVoteStyleLabels[g_voteStyle],
            kThemeNames[g_themeIdx],
            kTimerLabels[g_timerOption],
            g_mediatorMode ? "Ligado" : "Desligado",
            "Abrir ao vivo (" + std::to_string(g_vib.connectedCount()) + "/8)",
            g_hasSave ? "Existe uma salva" : "Nenhuma"
        };
        for (int i = 0; i < 9; i++) {
            int ry = by - 4 + i * 52;
            bool f = g_configFocus == i;
            if (f) focusGlow(bx + 36, ry, bw - 72, 44, 10, C_FOCUS, elapsedSec());
            roundedRect(bx + 36, ry, bw - 72, 44, 10, f ? C_CARD_FOCUS : C_CARD, f ? C_FOCUS : C_BORDER, f ? 3 : 1);
            drawText(g_fontDisplay, labels[i], 21, f ? C_FOCUS : C_TEXT, bx + 68, ry + 23);
            int vw = textWidth(g_fontBodyBold, values[i], 17) + 32;
            roundedRect(bx + bw - 68 - vw, ry + 6, vw, 32, 16, C_HEADER, f ? C_FOCUS : C_BORDER, 1);
            drawText(g_fontBodyBold, values[i], 17, C_TEXT, bx + bw - 68 - vw / 2, ry + 23, 1);
            addHit(bx + 36, ry, bw - 72, 44, HIT_CONFIG_ITEM, i);
        }
    }
    addHit(0, 662, W, 58, HIT_BACK, 0);
    drawFooter({{"L/R", "Trocar aba"}, {"D-Pad", "Navegar"}, {"A", "Selecionar"}, {"B", "Voltar"}}, -1, elapsedSec());
}
