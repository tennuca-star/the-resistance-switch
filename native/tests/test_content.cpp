// test_content.cpp — conteúdo editável sem recompilar (content.h).
// Também incluído via test_manifest.cpp p/ rodar no CI sem mexer no workflow.
#include <cstdio>
#include <string>
#include "content.h"
static int g_cChecks = 0, g_cFailures = 0;
#define CCHECK(cond) do { ++g_cChecks; if (!(cond)) { ++g_cFailures; \
  std::printf("FALHA conteudo %d: %s\n", __LINE__, #cond); } } while (0)
static int runContentTests() {
    GameContent c;
    // Padrões = visual v0.13.0
    CCHECK(contentutil::parseContent(
        "{\"versao_conteudo\":1,\"motor_minimo\":\"0.14.0\"}", "0.14.0", c).empty());
    CCHECK(c.versao == 1 && c.interVotacao == "VOTAÇÃO" && c.corVerde == 0x2FBF71);
    // Edição pontual: texto, cor, tempo, frase removida (vazia)
    CCHECK(contentutil::parseContent(
        "{\"versao_conteudo\":2,\"motor_minimo\":\"0.14.0\","
        "\"inter_votacao\":\"VOTEM!\",\"inter_votacao_sub\":\"\","
        "\"cor_verde\":\"#00FF88\",\"inter_duracao_ms\":900,\"chave_futura\":123}",
        "0.14.0", c).empty());
    CCHECK(c.versao == 2 && c.interVotacao == "VOTEM!" && c.interVotacaoSub.empty());
    CCHECK(c.corVerde == 0x00FF88 && c.interDuracaoMs == 900);
    // Clamps
    CCHECK(contentutil::parseContent(
        "{\"versao_conteudo\":3,\"inter_duracao_ms\":99999,\"inter_palavra_px\":5}",
        "0.14.0", c).empty());
    CCHECK(c.interDuracaoMs == 4000 && c.interPalavraPx == 40);
    // Rejeições: arquivo inteiro fora, anterior fica
    CCHECK(!contentutil::parseContent("lixo", "0.14.0", c).empty());
    CCHECK(!contentutil::parseContent("{\"motor_minimo\":\"0.14.0\"}", "0.14.0", c).empty());
    CCHECK(!contentutil::parseContent(
        "{\"versao_conteudo\":4,\"motor_minimo\":\"9.9.9\"}", "0.14.0", c).empty());
    CCHECK(!contentutil::parseContent(
        "{\"versao_conteudo\":4,\"cor_verde\":\"verde\"}", "0.14.0", c).empty());
    CCHECK(!contentutil::parseContent(
        "{\"versao_conteudo\":4,\"voto_aprovar\":\"\"}", "0.14.0", c).empty());
    CCHECK(!contentutil::parseContent(
        "{\"versao_conteudo\":0}", "0.14.0", c).empty());
    std::printf("test_content: %d verificacoes, %d falhas\n", g_cChecks, g_cFailures);
    return g_cFailures;
}
#ifndef CONTENT_TESTS_INCLUDED
int main() { return runContentTests() ? 1 : 0; }
#endif
