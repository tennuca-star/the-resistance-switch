// content.h — CONTEÚDO editável sem recompilar o .nro (v0.14.0).
// O motor (.nro) traz os padrões abaixo (iguais ao visual v0.13.0).
// O arquivo conteudo/conteudo.json do repositório pode trocar textos,
// cores principais, tempos e tamanhos: o jogo baixa no ZL+ZR, valida,
// guarda no SD e aplica na Home. Conteúdo NUNCA muda regra, controle,
// anti-entrega ou segredo — só apresentação, com limites (clamps).
// Header puro (sem SDL/Switch): testável no host.
#pragma once
#include <cctype>
#include <cstdlib>
#include <string>
#include "manifest_util.h"

struct GameContent {
    int versao = 1;                       // versão do conteúdo (sobe a cada edição)
    std::string motorMinimo = "0.14.0";   // motor (.nro) mínimo p/ este conteúdo
    // Home
    std::string homeRegrasTitulo = "REGRAS E AJUSTES";
    std::string homeRegrasDesc = "Como jogar, papéis e configurações";
    std::string homeNovaTitulo = "NOVA PARTIDA";
    std::string homeNovaDesc = "5 a 10 jogadores na TV";
    std::string homeContinuarTitulo = "CONTINUAR";
    std::string homeContinuarDesc = "Retomar partida salva";
    std::string homeContinuarTag = "PARTIDA SALVA";
    // Rodapé da Home
    std::string rodapeEscolher = "Escolher";
    std::string rodapeAbrir = "Abrir";
    std::string rodapeTutorial = "Tutorial";
    std::string rodapeSair = "Sair";
    std::string rodapeAtualizar = "Atualizar";
    // Intersticiais (palavra + frase curta; frase vazia = sem frase)
    std::string interEquipe = "EQUIPE";
    std::string interVotacao = "VOTAÇÃO";
    std::string interVotacaoSub = "Aprovar ou rejeitar?";
    std::string interMissao = "MISSÃO";
    std::string interMissaoSub = "Cada um joga a sua carta, em segredo";
    std::string interRevelacao = "REVELAÇÃO";
    std::string interRevelacaoSub = "O que aconteceu na missão?";
    std::string interTiro = "TIRO FINAL";
    std::string interTiroSub = "Quem é o Comandante?";
    int interDuracaoMs = 1500;            // clamp 600..4000
    int interPalavraPx = 76;              // clamp 40..110
    // Botões grandes de decisão (só o texto; Y/A e regras não mudam)
    std::string votoAprovar = "APROVAR";
    std::string votoRejeitar = "REJEITAR";
    std::string missaoSucesso = "SUCESSO";
    std::string missaoSabotar = "SABOTAR";
    // Cores principais "#RRGGBB"
    unsigned corResistencia = 0x2E9BFF;
    unsigned corEspioes = 0xE0333F;
    unsigned corVerde = 0x2FBF71;
    unsigned corAmbar = 0xE8B33C;
    unsigned corDestaque = 0x7FE3FF;
    unsigned corFoco = 0xEAF7FF;
};

inline GameContent g_content; // ativo agora (padrões até baixar/aplicar)

namespace contentutil {

inline bool cleanText(const std::string& s, size_t maxLen, bool allowEmpty) {
    if (s.empty()) return allowEmpty;
    if (s.size() > maxLen) return false;
    for (unsigned char c : s) if (c < 0x20 || c == 0x7f) return false;
    return true;
}
inline bool parseColor(const std::string& s, unsigned& out) {
    if (s.size() != 7 || s[0] != '#') return false;
    for (int i = 1; i < 7; i++) if (!isxdigit((unsigned char)s[i])) return false;
    out = unsigned(strtoul(s.c_str() + 1, nullptr, 16));
    return true;
}
inline int clampInt(long long v, int lo, int hi) {
    return v < lo ? lo : (v > hi ? hi : int(v));
}

// Analisa conteudo.json sobre os padrões. Retorna "" se válido; senão o
// motivo. Qualquer campo inválido rejeita o arquivo INTEIRO (rollback:
// quem chama mantém o conteúdo anterior). Chaves desconhecidas: ignoradas.
inline std::string parseContent(const std::string& body, const std::string& engineVersion,
                                GameContent& out) {
    if (body.size() < 20 || body.size() > 65536) return "tamanho";
    size_t first = body.find_first_not_of(" \t\r\n");
    size_t last = body.find_last_not_of(" \t\r\n");
    if (first == std::string::npos || body[first] != '{' || body[last] != '}')
        return "nao-e-objeto-json";
    GameContent c; // começa dos padrões do motor
    long long versao = manifestutil::jsonNumber(body, "versao_conteudo");
    if (versao < 1 || versao > 1000000) return "versao_conteudo";
    c.versao = int(versao);
    std::string motor = manifestutil::jsonString(body, "motor_minimo");
    if (!motor.empty()) {
        int mv[3], ev[3];
        if (!manifestutil::parseVersion(motor, mv)) return "motor_minimo";
        if (manifestutil::parseVersion(engineVersion, ev) &&
            manifestutil::versionGreater(motor, engineVersion))
            return "motor-antigo-demais";
        c.motorMinimo = motor;
    }
    struct Txt { const char* key; std::string* dst; size_t max; bool emptyOk; };
    Txt texts[] = {
        {"home_regras_titulo", &c.homeRegrasTitulo, 40, false},
        {"home_regras_desc", &c.homeRegrasDesc, 70, true},
        {"home_nova_titulo", &c.homeNovaTitulo, 40, false},
        {"home_nova_desc", &c.homeNovaDesc, 70, true},
        {"home_continuar_titulo", &c.homeContinuarTitulo, 40, false},
        {"home_continuar_desc", &c.homeContinuarDesc, 70, true},
        {"home_continuar_tag", &c.homeContinuarTag, 30, true},
        {"rodape_escolher", &c.rodapeEscolher, 24, false},
        {"rodape_abrir", &c.rodapeAbrir, 24, false},
        {"rodape_tutorial", &c.rodapeTutorial, 24, true},
        {"rodape_sair", &c.rodapeSair, 24, false},
        {"rodape_atualizar", &c.rodapeAtualizar, 24, false},
        {"inter_equipe", &c.interEquipe, 24, false},
        {"inter_votacao", &c.interVotacao, 24, false},
        {"inter_votacao_sub", &c.interVotacaoSub, 70, true},
        {"inter_missao", &c.interMissao, 24, false},
        {"inter_missao_sub", &c.interMissaoSub, 70, true},
        {"inter_revelacao", &c.interRevelacao, 24, false},
        {"inter_revelacao_sub", &c.interRevelacaoSub, 70, true},
        {"inter_tiro", &c.interTiro, 24, false},
        {"inter_tiro_sub", &c.interTiroSub, 70, true},
        {"voto_aprovar", &c.votoAprovar, 24, false},
        {"voto_rejeitar", &c.votoRejeitar, 24, false},
        {"missao_sucesso", &c.missaoSucesso, 24, false},
        {"missao_sabotar", &c.missaoSabotar, 24, false},
    };
    for (auto& t : texts) {
        // Só sobrescreve se a chave existe (ausente = padrão do motor).
        if (body.find(std::string("\"") + t.key + "\"") == std::string::npos) continue;
        std::string v = manifestutil::jsonString(body, t.key);
        if (!cleanText(v, t.max, t.emptyOk)) return t.key;
        *t.dst = v;
    }
    struct Col { const char* key; unsigned* dst; };
    Col colors[] = {
        {"cor_resistencia", &c.corResistencia}, {"cor_espioes", &c.corEspioes},
        {"cor_verde", &c.corVerde}, {"cor_ambar", &c.corAmbar},
        {"cor_destaque", &c.corDestaque}, {"cor_foco", &c.corFoco},
    };
    for (auto& col : colors) {
        if (body.find(std::string("\"") + col.key + "\"") == std::string::npos) continue;
        if (!parseColor(manifestutil::jsonString(body, col.key), *col.dst)) return col.key;
    }
    if (body.find("\"inter_duracao_ms\"") != std::string::npos)
        c.interDuracaoMs = clampInt(manifestutil::jsonNumber(body, "inter_duracao_ms"), 600, 4000);
    if (body.find("\"inter_palavra_px\"") != std::string::npos)
        c.interPalavraPx = clampInt(manifestutil::jsonNumber(body, "inter_palavra_px"), 40, 110);
    out = c;
    return "";
}

} // namespace contentutil
