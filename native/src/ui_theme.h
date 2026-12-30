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
static constexpr int FOOTER_Y         = 656;  // Posição Y onde começa o rodapé fixo (auditoria: conteúdo termina <= 648)
static constexpr int FOOTER_H         = 64;   // Altura do rodapé (720 - 656)
static constexpr int FOOTER_ITEM_GAP  = 28;   // Espaço horizontal entre cada botão do rodapé
static constexpr int FOOTER_GLYPH_SZ  = 44;   // Caixa da cruz ABXY (Nintendo Party) no rodapé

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
static constexpr unsigned HEX_CREST_RES_BG  = 0x0D2742; // Brasão Resistência no HUD (opaco, suave)
static constexpr unsigned HEX_CREST_SPY_BG  = 0x2E1118; // Brasão Espiões no HUD (opaco, suave)
static constexpr unsigned HEX_BTN_X         = 0x5B8DEF; // Botão (X) pintado pela posição (cruz ABXY do rodapé)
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
static constexpr unsigned HEX_ART_PURP_TOP  = 0x14294D;
static constexpr unsigned HEX_ART_PURP_BOT  = 0x0A1626;
static constexpr unsigned HEX_ART_PURP_ICO  = 0x5ED6F2;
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
static constexpr int FONT_FOOTER_LABEL    = 22; // Rótulo ao lado dos botões no rodapé (TV 3m+)
static constexpr int FONT_FOOTER_GLYPH    = 16; // Letra dentro da cruz ABXY / (+)(-)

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

// Votação secreta (Tela 5): fileira ÚNICA de cards verticais + escolha embaixo.
// Largura por nº de jogadores = (1184 - (n-1)*12) / n  ->  5:227 6:187 7:158 8:137 9:120 10:107
static constexpr int VOTE_GRID_Y = 178, VOTE_CARD_H = 302, VOTE_CARD_GAP = 12;
static constexpr int VOTE_CHOICE_Y = 492, VOTE_CHOICE_H = 150; // 492+150=642, acima do rodapé (656)

// ============================================================================
// 6. CORES DE COMPONENTES E TELAS (seleção inteligente: mudar aqui muda em
//    todo lugar que usa o mesmo token — banner, placar, cards, selos...)
//    Gerado na desfragmentação v0.9.8 a partir dos literais que estavam
//    espalhados pelas telas; nenhum valor mudou.
// ============================================================================
static constexpr unsigned HEX_AMARELO_CLARO_F5D488 = 0xF5D488;
static constexpr unsigned HEX_AMARELO_CLARO_FEF08A = 0xFEF08A;
static constexpr unsigned HEX_AMARELO_ESCURO_85641A = 0x85641A;
static constexpr unsigned HEX_AMARELO_FUNDO_2A2008 = 0x2A2008;
static constexpr unsigned HEX_AMARELO_FUNDO_2D2614 = 0x2D2614;
static constexpr unsigned HEX_AZUL_CLARO_3B82F6 = 0x3B82F6;
static constexpr unsigned HEX_AZUL_CLARO_8B5CF6 = 0x8B5CF6;
static constexpr unsigned HEX_AZUL_CLARO_94A3B8 = 0x94A3B8;
static constexpr unsigned HEX_AZUL_CLARO_9FB2C9 = 0x9FB2C9;
static constexpr unsigned HEX_AZUL_ESCURO_0E2E52 = 0x0E2E52;
static constexpr unsigned HEX_AZUL_ESCURO_0E3054 = 0x0E3054;
static constexpr unsigned HEX_AZUL_ESCURO_0E3A66 = 0x0E3A66;
static constexpr unsigned HEX_AZUL_ESCURO_113B66 = 0x113B66;
static constexpr unsigned HEX_AZUL_ESCURO_16283E = 0x16283E;
static constexpr unsigned HEX_AZUL_ESCURO_18253D = 0x18253D;
static constexpr unsigned HEX_AZUL_ESCURO_192A47 = 0x192A47;
static constexpr unsigned HEX_AZUL_ESCURO_1A253A = 0x1A253A;
static constexpr unsigned HEX_AZUL_ESCURO_1A2638 = 0x1A2638;
static constexpr unsigned HEX_AZUL_ESCURO_1B2839 = 0x1B2839;
static constexpr unsigned HEX_AZUL_ESCURO_1B304D = 0x1B304D;
static constexpr unsigned HEX_AZUL_ESCURO_1C2636 = 0x1C2636;
static constexpr unsigned HEX_AZUL_ESCURO_1C2C46 = 0x1C2C46;
static constexpr unsigned HEX_AZUL_ESCURO_1E2D47 = 0x1E2D47;
static constexpr unsigned HEX_AZUL_ESCURO_282236 = 0x282236;
static constexpr unsigned HEX_AZUL_ESCURO_283548 = 0x283548;
static constexpr unsigned HEX_AZUL_ESCURO_334155 = 0x334155;
static constexpr unsigned HEX_AZUL_ESCURO_334766 = 0x334766;
static constexpr unsigned HEX_AZUL_FUNDO_04101F = 0x04101F;
static constexpr unsigned HEX_AZUL_FUNDO_060911 = 0x060911;
static constexpr unsigned HEX_AZUL_FUNDO_080C13 = 0x080C13;
static constexpr unsigned HEX_AZUL_FUNDO_090F19 = 0x090F19;
static constexpr unsigned HEX_AZUL_FUNDO_0B0A10 = 0x0B0A10;
static constexpr unsigned HEX_AZUL_FUNDO_0B1221 = 0x0B1221;
static constexpr unsigned HEX_AZUL_FUNDO_0B243B = 0x0B243B;
static constexpr unsigned HEX_AZUL_FUNDO_0C1424 = 0x0C1424;
static constexpr unsigned HEX_AZUL_FUNDO_0D1522 = 0x0D1522;
static constexpr unsigned HEX_AZUL_FUNDO_0E1521 = 0x0E1521;
static constexpr unsigned HEX_AZUL_FUNDO_101A28 = 0x101A28;
static constexpr unsigned HEX_AZUL_FUNDO_111A2B = 0x111A2B;
static constexpr unsigned HEX_AZUL_FUNDO_111D2F = 0x111D2F;
static constexpr unsigned HEX_AZUL_FUNDO_12101B = 0x12101B;
static constexpr unsigned HEX_AZUL_FUNDO_12161E = 0x12161E;
static constexpr unsigned HEX_AZUL_FUNDO_131924 = 0x131924;
static constexpr unsigned HEX_AZUL_FUNDO_131D2D = 0x131D2D;
static constexpr unsigned HEX_AZUL_FUNDO_141B26 = 0x141B26;
static constexpr unsigned HEX_AZUL_FUNDO_141E2D = 0x141E2D;
static constexpr unsigned HEX_AZUL_FUNDO_141F30 = 0x141F30;
static constexpr unsigned HEX_AZUL_FUNDO_141F31 = 0x141F31;
static constexpr unsigned HEX_AZUL_FUNDO_161320 = 0x161320;
static constexpr unsigned HEX_AZUL_FUNDO_161E2B = 0x161E2B;
static constexpr unsigned HEX_AZUL_FUNDO_162235 = 0x162235;
static constexpr unsigned HEX_AZUL_FUNDO_16233A = 0x16233A;
static constexpr unsigned HEX_AZUL_FUNDO_1C2533 = 0x1C2533;
static constexpr unsigned HEX_AZUL_FUNDO_1E1A2A = 0x1E1A2A;
static constexpr unsigned HEX_AZUL_FUNDO_1E2530 = 0x1E2530;
static constexpr unsigned HEX_AZUL_GELO_BFE3FF = 0xBFE3FF;
static constexpr unsigned HEX_AZUL_GELO_CBD8E8 = 0xCBD8E8;
static constexpr unsigned HEX_AZUL_MEDIO_06B6D4 = 0x06B6D4;
static constexpr unsigned HEX_AZUL_MEDIO_3A506E = 0x3A506E;
static constexpr unsigned HEX_AZUL_MEDIO_46586E = 0x46586E;
static constexpr unsigned HEX_AZUL_MEDIO_475569 = 0x475569;
static constexpr unsigned HEX_AZUL_MEDIO_5B718C = 0x5B718C;
static constexpr unsigned HEX_AZUL_MEDIO_64748B = 0x64748B;
static constexpr unsigned HEX_CIANO_MEDIO_10B981 = 0x10B981;
static constexpr unsigned HEX_CIANO_MEDIO_14B8A6 = 0x14B8A6;
static constexpr unsigned HEX_CINZA_GELO_FFFFFF = 0xFFFFFF;
static constexpr unsigned HEX_LARANJA_ESCURO_413322 = 0x413322;
static constexpr unsigned HEX_LARANJA_ESCURO_634C2C = 0x634C2C;
static constexpr unsigned HEX_LARANJA_FUNDO_2E2109 = 0x2E2109;
static constexpr unsigned HEX_LARANJA_FUNDO_45300A = 0x45300A;
static constexpr unsigned HEX_LARANJA_MEDIO_F59E0B = 0xF59E0B;
static constexpr unsigned HEX_LARANJA_MEDIO_F97316 = 0xF97316;
static constexpr unsigned HEX_ROSA_CLARO_EC4899 = 0xEC4899;
static constexpr unsigned HEX_ROXO_CLARO_A855F7 = 0xA855F7;
static constexpr unsigned HEX_ROXO_ESCURO_31273D = 0x31273D;
static constexpr unsigned HEX_ROXO_FUNDO_211138 = 0x211138;
static constexpr unsigned HEX_ROXO_FUNDO_251E30 = 0x251E30;
static constexpr unsigned HEX_VERDE_CLARO_86EFAC = 0x86EFAC;
static constexpr unsigned HEX_VERDE_ESCURO_0C4A28 = 0x0C4A28;
static constexpr unsigned HEX_VERDE_ESCURO_114E2F = 0x114E2F;
static constexpr unsigned HEX_VERDE_ESCURO_14532D = 0x14532D;
static constexpr unsigned HEX_VERDE_ESCURO_1E3A2C = 0x1E3A2C;
static constexpr unsigned HEX_VERDE_ESCURO_234433 = 0x234433;
static constexpr unsigned HEX_VERDE_ESCURO_274B38 = 0x274B38;
static constexpr unsigned HEX_VERDE_ESCURO_34634A = 0x34634A;
static constexpr unsigned HEX_VERDE_FUNDO_08100B = 0x08100B;
static constexpr unsigned HEX_VERDE_FUNDO_092918 = 0x092918;
static constexpr unsigned HEX_VERDE_FUNDO_0A3D22 = 0x0A3D22;
static constexpr unsigned HEX_VERDE_FUNDO_0C1811 = 0x0C1811;
static constexpr unsigned HEX_VERDE_FUNDO_0C3520 = 0x0C3520;
static constexpr unsigned HEX_VERDE_FUNDO_101F17 = 0x101F17;
static constexpr unsigned HEX_VERDE_FUNDO_113621 = 0x113621;
static constexpr unsigned HEX_VERDE_FUNDO_162B20 = 0x162B20;
static constexpr unsigned HEX_VERDE_FUNDO_1A3326 = 0x1A3326;
static constexpr unsigned HEX_VERDE_GELO_B8F5CE = 0xB8F5CE;
static constexpr unsigned HEX_VERDE_GELO_DCFCE7 = 0xDCFCE7;
static constexpr unsigned HEX_VERDE_MEDIO_84CC16 = 0x84CC16;
static constexpr unsigned HEX_VERMELHO_CLARO_EF4444 = 0xEF4444;
static constexpr unsigned HEX_VERMELHO_ESCURO_4A121B = 0x4A121B;
static constexpr unsigned HEX_VERMELHO_ESCURO_4F121C = 0x4F121C;
static constexpr unsigned HEX_VERMELHO_ESCURO_52131E = 0x52131E;
static constexpr unsigned HEX_VERMELHO_ESCURO_57131F = 0x57131F;
static constexpr unsigned HEX_VERMELHO_FUNDO_2B1115 = 0x2B1115;
static constexpr unsigned HEX_VERMELHO_FUNDO_2E0A11 = 0x2E0A11;
static constexpr unsigned HEX_VERMELHO_FUNDO_300A11 = 0x300A11;
static constexpr unsigned HEX_VERMELHO_FUNDO_360C14 = 0x360C14;
static constexpr unsigned HEX_VERMELHO_GELO_FCA5A5 = 0xFCA5A5;
static constexpr unsigned HEX_CARD_BORDER_4E7491 = 0x4E7491;
static constexpr unsigned HEX_VERDE_2ECC71 = 0x2ECC71;
static constexpr unsigned HEX_VERMELHO_E74C3C = 0xE74C3C;
static constexpr unsigned HEX_CARD_TOP_1D4561 = 0x1D4561;
static constexpr unsigned HEX_CARD_BOT_0C1A26 = 0x0C1A26;
static constexpr unsigned HEX_VERMELHO_GELO_FFC2C8 = 0xFFC2C8;
static constexpr unsigned HEX_VERMELHO_GELO_FFD7DB = 0xFFD7DB;

static constexpr unsigned HEX_AZUL_ESCURO_132B45 = 0x132B45;
static constexpr unsigned HEX_AZUL_FUNDO_0B121D = 0x0B121D;
static constexpr unsigned HEX_AZUL_FUNDO_0F1724 = 0x0F1724;
static constexpr unsigned HEX_AZUL_FUNDO_182232 = 0x182232;
static constexpr unsigned HEX_AZUL_GELO_DCE6F2 = 0xDCE6F2;
static constexpr unsigned HEX_AZUL_MEDIO_475A73 = 0x475A73;
static constexpr unsigned HEX_CIANO_CLARO_6EE7B7 = 0x6EE7B7;
static constexpr unsigned HEX_CIANO_ESCURO_134E32 = 0x134E32;
static constexpr unsigned HEX_CIANO_MEDIO_34D399 = 0x34D399;
static constexpr unsigned HEX_ROSA_FUNDO_361822 = 0x361822;

// Identidade visual oficial (Figma do Thiago, v0.15.0) — ver docs/IDENTIDADE_VISUAL.md
static constexpr unsigned HEX_ID_FUNDO       = 0x111926; // fundo/placa
static constexpr unsigned HEX_ID_FUNDO_ESCURO= 0x050910; // fim do degrade
static constexpr unsigned HEX_ID_BORDA       = 0x737373;
static constexpr unsigned HEX_ID_NOME_CINZA  = 0x888888; // nome #FFFFFF -> #888888
static constexpr unsigned HEX_ID_DOURADO     = 0xE8B33C; // sua_vez / lider
static constexpr unsigned HEX_ID_LIDER_FIM   = 0x826422;
static constexpr unsigned HEX_ID_SELECIONANDO= 0xF6D588;
static constexpr unsigned HEX_ID_APROVADO    = 0x2FBF71;
static constexpr unsigned HEX_ID_ALVO        = 0xFF2E31;
static constexpr unsigned HEX_ID_VOTOU       = 0x2E9BFF;
static constexpr unsigned HEX_ID_PROX_LIDER  = 0x2D9AFF;
static constexpr unsigned HEX_ID_PROX_FIM    = 0x1B5C99;
static constexpr unsigned HEX_ID_CAPSULA_TOP = 0x3D3D3D;
static constexpr unsigned HEX_ID_CAPSULA_BOT = 0x1C1C1C;
static constexpr int RADIUS_ID_CARD = 33;       // raio dominante dos cards
static constexpr int RADIUS_ID_SELECIONANDO = 38;
static constexpr int RADIUS_ID_BOLA = 39;       // bolas/capsulas

} // namespace UiTheme
