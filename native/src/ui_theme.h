// ui_theme.h — Tokens Visuais Centralizados (Cores, Dimensões, Margens, Raios e Fontes)
// Edite os valores abaixo e rode ./preview_rapido.sh (ou preview_rapido.bat) para ver
// o resultado instantaneamente em preview_real/ antes de compilar o .nro!
//
// Tokens do contrato HTML v1.6 (docs/v1.6-spec) — v0.9.6.
// Dock 1920x1080 mantido como escala 1.5x do palco lógico 1280x720
// (SDL_RenderSetLogicalSize): a geometria/margem do contrato não muda.
#pragma once
#include <SDL2/SDL.h>

// ---------- Tipo de cor e helper hex() ----------
struct Color { Uint8 r, g, b, a = 255; };
static inline constexpr Color hex(unsigned v, Uint8 a = 255) {
    return {Uint8((v >> 16) & 0xFF), Uint8((v >> 8) & 0xFF), Uint8(v & 0xFF), a};
}

namespace UiTheme {

// ============================================================================
// 1. RESOLUÇÃO LÓGICA E ESPAÇAMENTOS GLOBAIS
// ============================================================================
static constexpr int SCREEN_W         = 1280; // Largura lógica fixa (Switch 720p / Dock 1080p escalado)
static constexpr int SCREEN_H         = 720;  // Altura lógica fixa
static constexpr int MARGIN_X         = 48;   // Margem lateral equilibrada (TV 3m+)

// Alturas de cabeçalhos e rodapé
static constexpr int HEADER_HOME_H    = 96;   // Altura do cabeçalho da Home (ui_home.h)
static constexpr int HEADER_HUD_H     = 110;  // Altura do HUD no Switch (drawScoreBar em main.cpp)
static constexpr int HEADER_SETUP_H   = 74;   // Altura do cabeçalho do Setup (ui_setup.h)
static constexpr int FOOTER_Y         = 664;  // Posição Y onde começa o rodapé fixo (contrato v1.6)
static constexpr int FOOTER_H         = 56;   // Altura do rodapé (720 - 658)
static constexpr int FOOTER_ITEM_GAP  = 34;   // Espaço horizontal entre cada botão do rodapé
static constexpr int FOOTER_GLYPH_SZ  = 34;   // Diâmetro dos botões circulares (A/B/X/Y/+/-) e D-Pad

// ============================================================================
// 2. PALETA DE CORES PRINCIPAL (HEX — Tema Custom OLED de Thiago)
// ============================================================================
static constexpr unsigned HEX_BG            = 0x0A0E14; // Fundo base OLED profundo
static constexpr unsigned HEX_HEADER        = 0x05080F; // Barra superior e fundos internos escuros
static constexpr unsigned HEX_PANEL         = 0x111927; // Painéis / modais
static constexpr unsigned HEX_PANEL_DARK    = 0x0B1220; // Painéis de Setup e Papel
static constexpr unsigned HEX_ROW_BG        = 0x111C2D; // Fundo de linhas de opções / papéis
static constexpr unsigned HEX_SUB_BG        = 0x080E18; // Caixa interna de resumo (Setup Aba 2)
static constexpr unsigned HEX_BTN_IDLE      = 0x121D2E; // Botão inativo (5..10, Clássico, Secreto/Aberto)
static constexpr unsigned HEX_CARD          = 0x16202F; // Fundo padrão de card
static constexpr unsigned HEX_CARD_TOP      = 0x162338; // Topo de degradê dos cards (Home / Setup)
static constexpr unsigned HEX_CARD_BOT      = 0x0B1220; // Base de degradê dos cards
static constexpr unsigned HEX_CARD_ALT_TOP  = 0x162338; // Topo de degradê (Papel Cortina / Convocação)
static constexpr unsigned HEX_CARD_ALT_BOT  = 0x0B1220; // Base de degradê (Setup / Papel / Convocação)
static constexpr unsigned HEX_BORDER        = 0x2B3A4F; // Borda padrão 1–2px
static constexpr unsigned HEX_BORDER_MUTED  = 0x3B4D64; // Borda secundária de chips/botões
static constexpr unsigned HEX_FOCUS         = 0xEAF7FF; // Contorno e cantoneiras de foco AAA

// Cores semânticas (Facções, Ações e Textos)
static constexpr unsigned HEX_RES           = 0x2E9BFF; // Azul Resistência
static constexpr unsigned HEX_RES_DEEP      = 0x0B2B4A; // Azul profundo (fundo ativo / card Resistência)
static constexpr unsigned HEX_RES_CHIP_BG   = 0x0E2A47; // Fundo de pílulas azuis (Resistência / Próximo Líder)
static constexpr unsigned HEX_CMD           = 0x8FCBFF; // Azul claro (destaques secundários / Comandante)
static constexpr unsigned HEX_ACCENT        = 0x7FE3FF; // Ciano vivo ("RESISTANCE", borda ativa)
static constexpr unsigned HEX_SPY           = 0xE0333F; // Vermelho Espiões / Sabotagem
static constexpr unsigned HEX_SPY_DEEP      = 0x3A0E15; // Vermelho profundo
static constexpr unsigned HEX_SPY_CHIP_BG   = 0x3D141D; // Fundo de pílulas vermelhas (Espiões)
static constexpr unsigned HEX_SPY_TEXT      = 0xFF9AA3; // Vermelho claro (textos/ícones de Espiões)
static constexpr unsigned HEX_SPY_SOFT      = 0xFFB3BA; // Vermelho suave (título papel Espião)
static constexpr unsigned HEX_BLUE_SOFT     = 0xA8D8FF; // Azul suave (título papel Resistência)
static constexpr unsigned HEX_GREEN         = 0x2FBF71; // Verde (Aprovação / Sucesso / NA BATALHA / Switch)
static constexpr unsigned HEX_GREEN_DEEP    = 0x0E3A22; // Verde escuro (fundo selo NA BATALHA)
static constexpr unsigned HEX_GREEN_TEXT    = 0xB9F4D2; // Verde claro (texto selo NA BATALHA)
static constexpr unsigned HEX_GREEN_ICON    = 0x7DE8AE; // Verde claro (ícone espadas/check)
static constexpr unsigned HEX_AMBER         = 0xE8B33C; // Âmbar (Líder / Alerta / Rodada 4)
static constexpr unsigned HEX_AMBER_TEXT    = 0xFBE3A1; // Âmbar claro (textos de alerta / Líder)
static constexpr unsigned HEX_AMBER_BG      = 0x3B2B10; // Fundo chip LÍDER
static constexpr unsigned HEX_TEXT          = 0xF4F8FC; // Texto primário (branco frio)
static constexpr unsigned HEX_TEXT2         = 0xB9C9DA; // Texto secundário
static constexpr unsigned HEX_MUTED         = 0x7E93AB; // Texto discreto / inativo
static constexpr unsigned HEX_DARK          = 0x0A1420; // Texto escuro sobre botões brancos/claros

// Degradês das artes dos cards (Home e Setup Aba 1)
static constexpr unsigned HEX_ART_BLUE_TOP  = 0x12406E;
static constexpr unsigned HEX_ART_BLUE_BOT  = 0x091F38;
static constexpr unsigned HEX_ART_BOOK_TOP  = 0x1B3A5C;
static constexpr unsigned HEX_ART_BOOK_BOT  = 0x0A1A2D;
static constexpr unsigned HEX_ART_PURP_TOP  = 0x2A2140;
static constexpr unsigned HEX_ART_PURP_BOT  = 0x151024;
static constexpr unsigned HEX_ART_PURP_ICO  = 0xC4B0F0;
static constexpr unsigned HEX_ART_GRN_TOP   = 0x173B2E;
static constexpr unsigned HEX_ART_GRN_BOT   = 0x0A2118;

// Convocação: card selecionado ("NA BATALHA")
static constexpr unsigned HEX_TEAM_TOP      = 0x16382C;
static constexpr unsigned HEX_TEAM_BOT      = 0x0B1E17;

// Papel Revelado: degradês dos cards de facção e verniz dos retratos
static constexpr unsigned HEX_ROLE_RED_TOP  = 0x4A1019;
static constexpr unsigned HEX_ROLE_RED_BOT  = 0x22080D;
static constexpr unsigned HEX_ROLE_BLUE_TOP = 0x0E3560;
static constexpr unsigned HEX_ROLE_BLUE_BOT = 0x071A32;
static constexpr Color    GLAZE_ROLE_BLUE   = {46, 155, 255, 52}; // Verniz azul na tela secreta de Papel
static constexpr Color    GLAZE_ROLE_RED    = {224, 51, 63, 60};  // Verniz vermelho na tela secreta de Papel
static constexpr Color    GLAZE_KNOWN_SPY   = {224, 51, 63, 48};  // Verniz vermelho nos espiões conhecidos

// ============================================================================
// 3. RAIOS DE BORDA (px)
// ============================================================================
static constexpr int RADIUS_HOME_CARD   = 22; // Cards grandes da Home
static constexpr int RADIUS_ROLE_CARD   = 20; // Cards da Tela 3 (Cortina / Revelado)
static constexpr int RADIUS_SETUP_CARD  = 18; // Cards de controle e painéis do Setup
static constexpr int RADIUS_PLAYER_CARD = 20; // Cards horizontais de jogadores (Setup Aba 3 / Convocação)
static constexpr int RADIUS_PANEL_SM    = 14; // Caixas médias / modo de jogo
static constexpr int RADIUS_ROW         = 12; // Linhas de opção / botões compactos
static constexpr int RADIUS_CHIP        = 8;  // Chips (HUMANO/ROBÔ, NA BATALHA)
static constexpr int RADIUS_TAG         = 6;  // Selos pequenos (P1..P10, LÍDER, ESCOLHIDO)

// ============================================================================
// 4. TAMANHOS DE FONTE (px lógicos — multiplicados por 1.5x na Dock 1080p)
// ============================================================================
// L1 — mínimos de legibilidade a 3 m (720p): nada essencial abaixo disto.
// Exceção física: selos/pílulas em cards 9–10p encolhem só até caber (nunca cortam).
static constexpr int FONT_NAME_MIN       = 30; // nome do jogador: maior texto do card
static constexpr int FONT_INSTRUCTION    = 22; // instruções/subtítulos
static constexpr int FONT_SECONDARY      = 18; // texto secundário essencial
static constexpr int FONT_DOSSIER_MIN    = 15; // listas do dossiê (por extenso)

// Tela 1 — Home (ui_home.h)
static constexpr int FONT_HOME_LOGO       = 56; // "THE RESISTANCE"
static constexpr int FONT_HOME_VERSION    = 18; // versão (version.h)
static constexpr int FONT_HOME_CARD_TITLE = 52; // "REGRAS" / "NOVA PARTIDA" / "CONTINUAR"
static constexpr int FONT_HOME_CARD_DESC  = 22; // Subtítulo do card
static constexpr int FONT_HOME_SAVE_CHIP  = 18; // "PARTIDA SALVA"

// Tela 2 — Setup (ui_setup.h)
static constexpr int FONT_SETUP_TITLE     = 32; // "CONFIGURAR PARTIDA"
static constexpr int FONT_SETUP_TAB       = 22; // "1 · COMO JOGAR" / "2 · REGRAS" / "3 · JOGADORES"
static constexpr int FONT_SETUP_BAR_LBL   = 24; // "QUANTAS PESSOAS"
static constexpr int FONT_SETUP_NUM       = 23; // Botões 5..10
static constexpr int FONT_SETUP_CTRL_TTL  = 35; // Título dos 3 cards de controle
static constexpr int FONT_SETUP_CTRL_DESC = 18; // Descrição linha 1 dos cards de controle
static constexpr int FONT_SETUP_SEC_TITLE = 20; // Títulos de seção na Aba 2 ("MODO DE JOGO", "TEMPO E VISUAL")
static constexpr int FONT_SETUP_MODE_TTL  = 28; // "CLÁSSICO" / "COMPLETO"
static constexpr int FONT_SETUP_ROLE_NAME = 22; // Nome dos 6 papéis especiais
static constexpr int FONT_SETUP_ROLE_DESC = 18; // Descrição dos 6 papéis especiais
static constexpr int FONT_SETUP_NAME_6P   = 46; // Nome do jogador na Aba 3 (5–6p)
static constexpr int FONT_SETUP_NAME_8P   = 36; // Nome do jogador na Aba 3 (7–8p)
static constexpr int FONT_SETUP_NAME_10P  = 34; // Nome do jogador na Aba 3 (9–10p)

// Tela 3 — Papel (ui_role.h)
static constexpr int FONT_ROLE_EYES_TTL   = 68; // "TODOS FECHEM OS OLHOS"
static constexpr int FONT_ROLE_EYES_SUB   = 22; // Subtítulo Olhos Fechados
static constexpr int FONT_ROLE_PASS_NAME  = 34; // Nome na pílula "PASSE O CONTROLE PARA..."
static constexpr int FONT_ROLE_CURT_NAME  = 64; // Nome gigante na Cortina
static constexpr int FONT_ROLE_REV_NAME   = 54; // Nome no topo do card Revelado
static constexpr int FONT_ROLE_REV_ROLE   = 42; // Título do papel ("COMANDANTE", "ASSASSINO")
static constexpr int FONT_ROLE_REV_DESC   = 20; // Descrição do papel
static constexpr int FONT_ROLE_KNOWN_TTL  = 26; // Cabeçalho do painel direito ("ESPIÕES CONHECIDOS")

// Tela 4 — Convocação (ui_convoke.h)
static constexpr int FONT_CONV_RIBBON     = 26; // "Escolha N agentes para a batalha"
static constexpr int FONT_CONV_COUNT      = 18; // "X DE Y NA BATALHA" e cronômetro
static constexpr int FONT_CONV_NAME_6P    = 46; // Nome do jogador (5–6p)
static constexpr int FONT_CONV_NAME_8P    = 35; // Nome do jogador (7–8p)
static constexpr int FONT_CONV_NAME_10P   = 34; // Nome do jogador (9–10p)
static constexpr int FONT_CONV_CHIP       = 15; // "LÍDER" / "PRÓXIMO LÍDER" / "DISPONÍVEL"
static constexpr int FONT_CONV_BATTLE     = 15; // "NA BATALHA"

// Rodapé (ui_gfx.h)
static constexpr int FONT_FOOTER_LABEL    = 20; // Rótulo ao lado dos botões no rodapé (TV 3m+)
static constexpr int FONT_FOOTER_GLYPH    = 17; // Letra dentro de (A)(B)(X)(Y)(+)(-)

// ============================================================================
// 5. DIMENSÕES PRINCIPAIS DOS CARDS (px lógicos)
// ============================================================================
// Home
static constexpr int HOME_CARD_W = 376, HOME_CARD_H = 500, HOME_CARD_GAP = 22, HOME_CARD_Y = 132;
static constexpr int HOME_ART_H  = 316, HOME_ICON_SZ = 176;

// Setup Aba 1 (Como Jogar)
static constexpr int SETUP_CTRL_W = 382, SETUP_CTRL_H = 356, SETUP_CTRL_GAP = 26, SETUP_CTRL_Y = 180;
static constexpr int SETUP_CTRL_ART_H = 176, SETUP_CTRL_ICO_SZ = 112;

// Setup Aba 3 (Jogadores)
static constexpr int SETUP_P_W6 = 390, SETUP_P_W8 = 288, SETUP_P_W10 = 228, SETUP_P_H = 236, SETUP_P_Y = 140;

// Convocação (Tela 4) — sem sobreposição com HUD e acima do rodapé (y=658)
static constexpr int CONV_RIBBON_Y = 112, CONV_RIBBON_H = 44;
static constexpr int CONV_GRID_Y   = 164, CONV_CARD_H   = 232;
static constexpr int CONV_W6 = 390, CONV_W8 = 288, CONV_W10 = 228;

} // namespace UiTheme
