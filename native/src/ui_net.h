// ui_net.h — Rede/atualização: telas e modais
// Tela desfragmentada (v0.9.8): desenho desta tela mora aqui; componentes
// compartilhados vêm de ui_gfx.h/ui_theme.h. Incluído pelo main.cpp.
#pragma once

static void drawNet() {
    drawPanelShell("REDE — DIAGNÓSTICO", "Fotografe esta tela se algo não conectar.");
    auto lines = updateNetPanelLines();
    if (lines.empty()) drawText(g_fontBody, "Aguardando as sondas de rede...", 20, C_TEXT2, 72, 160);
    int start = lines.size() > 15 ? int(lines.size()) - 15 : 0;
    int y = 148;
    for (int i = start; i < int(lines.size()); i++, y += 32) {
        std::string line = lines[i];
        if (line.size() > 104) line = line.substr(0, 104);
        Color col = C_TEXT2;
        if (line.find("FALHOU") != std::string::npos || line.find("sem servidor") != std::string::npos) col = hex(UiTheme::HEX_VERMELHO_GELO_FCA5A5);
        else if (line.find("OK") != std::string::npos || line.find("FUNCIONOU") != std::string::npos) col = hex(UiTheme::HEX_VERDE_CLARO_86EFAC);
        else if (line.find("instala-pendente") != std::string::npos) col = C_FOCUS;
        drawText(g_fontBody, line, 18, col, 72, y);
    }
    addHit(0, 662, W, 58, HIT_BACK, 0);
    drawFooter({{"B", "Voltar"}}, 0, elapsedSec());
}
