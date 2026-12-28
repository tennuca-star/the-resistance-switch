# Atualizador do jogo — como funciona (v0.10.0) · v0.13.0

## Para o Thiago (simples assim)

1. Na Home, aperte **ZL+ZR** (ou abra a tela de atualização).
2. Aparece **"Procurando atualização..."** com uma barrinha.
3. Se já for a mais nova: **"Você já está na versão mais nova"**. Pronto.
4. Se tiver versão nova: ele pergunta, você confirma, e aparece **uma barrinha de progresso com a porcentagem** enquanto baixa e instala.
5. O jogo **reabre sozinho** já na versão nova. Não precisa fechar nada na mão, não precisa tirar o cartão, não aparece log nenhum.

Se der erro, aparece uma frase simples e o botão **Tentar de novo**. Seu jogo atual continua intacto. O diagnóstico detalhado continua gravado em arquivo, em silêncio, para quando precisar investigar.

## O bug da "atualização para a mesma versão" — causa provada

Na v0.9.4, a versão que o atualizador achava que estava instalada estava **travada em "0.9.1"** no código (`kLocalVersion = "0.9.1"`), enquanto o jogo era 0.9.4. Como o manifest dizia 0.9.4 e 0.9.4 é maior que 0.9.1, ele oferecia "atualizar" para a própria versão.

Correções em camadas:
- v0.9.5: versão local sincronizada.
- v0.9.6: fonte única de versão (`native/src/version.h`); jogo, atualizador e preview leem do mesmo lugar.
- v0.9.9: comparação numérica estrita em `manifest_util.h`, com testes automáticos — igual, menor ou malformada **nunca** oferece atualização; e a tela confirma "Você já está na versão mais nova".

## Pular de uma versão bem antiga direto para a mais nova

Funciona: o atualizador sempre busca o **manifest mais recente** e baixa o **jogo completo mais novo** de uma vez. Não existe cadeia de atualizações uma por uma.

- **v0.9.5 em diante:** busca direto no repositório único e pula para a versão mais nova, seja qual for.
- **Antes da v0.9.5:** essas versões buscam no repositório antigo de downloads, cujo manifest aponta para a v0.9.5 (ponte de migração). Atualizam uma vez para a v0.9.5 e, de lá, direto para a mais nova. São dois passos automáticos, sem cópia manual.
- **Exceção conhecida:** a v0.3.3 tinha um erro que rejeitava toda URL válida e não consegue se atualizar sozinha; precisa de uma cópia manual única. Versões assim são raras e ficam documentadas aqui.

A instalação é transacional: baixa para arquivo temporário, confere tamanho + SHA-256 + assinatura do .nro, grava no slot inativo (nunca no arquivo rodando), vira a chave e relança. Se a versão nova falhar ao abrir, volta sozinho para a anterior. Nenhum arquivo .nro extra aparece na lista de jogos.

## O que outros homebrews fazem (pesquisa) e o que adotamos

- **JKSV**: ganhou auto-atualização dentro do próprio app — verificar, baixar, seguir os avisos na tela e reiniciar confirmando a versão. Adotamos o mesmo fluxo simples. (https://jksv.net/how-to-update-jksv/)
- **Padrão geral de homebrew**: atualizar = substituir um único arquivo .nro no mesmo lugar/nome; o arquivo antigo fica até o novo estar completo e conferido. Adotamos: slot inativo + conferência antes de virar a chave, que é a versão segura disso para quem abre por atalho.
- **HB App Store / launchers**: verificam uma vez por dia e mostram o aviso discreto, sem bloquear o uso. Adotamos: verificação em segundo plano ao abrir, aviso só se houver versão nova de verdade.
- **Rejeitado**: telas de log/diagnóstico para o usuário (era o nosso problema), atualização incremental em cadeia (frágil para saltos grandes) e substituir o arquivo em execução (falhou em testes reais aqui; slot A/B resolveu).

## Se algo der errado

- **"Não consegui verificar agora"**: internet do Switch. Confira o Wi-Fi e aperte Tentar de novo.
- **"A atualização não deu certo"**: o jogo atual está intacto. Tente de novo; se repetir, o log silencioso em `sdmc:/switch/the-resistance/diagnostico-nativo.log` guarda o detalhe.
- **Nunca** apague a pasta `sdmc:/switch/the-resistance/`: é onde moram chave, slots e backup do atualizador.

## Futuro: skills de design por tela

Com cada tela em arquivo próprio (desfragmentação v0.9.7/v0.9.8), o plano do Thiago é aplicar as skills de design instaladas tela por tela — uma tela por atualização, aprovando vendo o resultado. O mapa de onde fica cada tela está em `MAPA_DOS_ARQUIVOS.md`.
