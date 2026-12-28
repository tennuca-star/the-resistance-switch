# Conteúdo editável sem recompilar — guia simples

Desde a **v0.14.0**, o jogo tem duas camadas:

- **Motor** — o arquivo `.nro`: código, telas, regras e controles. Muda pouco.
- **Conteúdo** — o arquivo [`conteudo/conteudo.json`](../conteudo/conteudo.json):
  textos, cores principais, tempos e tamanhos. Muda em **1 minuto**, sem compilar nada.

## Como fazer uma edição pontual (o caminho de 1 minuto)

1. Editar `conteudo/conteudo.json` (trocar um texto, uma cor, um tempo...).
2. **Subir `versao_conteudo` em 1** (ex.: de 1 para 2). Sem isso o jogo ignora,
   porque ele só aceita conteúdo mais novo que o guardado.
3. Subir para o GitHub (uma aprovação). Como a mudança é só em `conteudo/`,
   o robô que compila o `.nro` **nem acorda** — não há espera de compilação.
4. No Switch, apertar **ZL+ZR** na tela inicial. O jogo baixa o arquivinho,
   confere e aplica na hora, mostrando "Conteúdo atualizado".

Também funciona sozinho: ao abrir o jogo, a verificação de atualização
procura conteúdo novo junto.

## O que dá para mudar no conteúdo

| Grupo | Exemplos de chaves |
|---|---|
| Textos da Home | `home_nova_titulo`, `home_regras_desc`, `home_continuar_tag` |
| Textos do rodapé da Home | `rodape_escolher`, `rodape_abrir`, `rodape_sair`... |
| Telinhas de provocação | `inter_votacao`, `inter_missao_sub`, `inter_duracao_ms`, `inter_palavra_px` |
| Botões de decisão | `voto_aprovar`, `voto_rejeitar`, `missao_sucesso`, `missao_sabotar` |
| Cores principais | `cor_resistencia`, `cor_espioes`, `cor_verde`, `cor_ambar`, `cor_destaque`, `cor_foco` (formato `#RRGGBB`) |

Frase que não ficou legal? Deixar vazia (`"inter_votacao_sub": ""`) remove a frase.
Chave apagada do arquivo = volta o padrão do motor. Chave desconhecida = ignorada.

## O que o conteúdo NUNCA muda

Regras do jogo, botões/controles, quem é espião, voto secreto e a
anti-entrega da missão. Isso mora no motor, de propósito: conteúdo é só
apresentação. Tempos e tamanhos têm limites seguros (ex.: duração da
telinha entre 600 e 4000 ms) — valor fora do limite é ajustado, não quebra.

## Segurança e volta atrás (rollback)

- O jogo só baixa do GitHub por HTTPS, junto da verificação normal.
- Arquivo inválido (texto quebrado, cor errada, título vazio) é **rejeitado
  inteiro**: o jogo continua com o conteúdo anterior, sem travar.
- No cartão ficam `the-resistance-conteudo.json` (atual) e
  `the-resistance-conteudo.json.bak` (anterior). Se o atual estragar,
  o jogo usa o anterior sozinho. Sem internet: usa o guardado, em silêncio.
- Conteúdo novo só entra na **tela inicial**, nunca no meio da partida.
- `motor_minimo` diz qual versão do jogo aquele conteúdo exige. Se o
  motor for antigo demais, o conteúdo é ignorado até atualizar o `.nro`.
- A versão do conteúdo aparece na tela "Você já está na versão mais nova"
  (ZL+ZR): `Versão atual: v0.14.0 · Conteúdo v1`.

## Para quem programa

Parser e limites em `native/src/content.h` (testes em
`native/tests/test_content.cpp`, rodam no CI junto do `test_manifest`).
Download/gravação atômica em `native/src/update_check.cpp`
(`fetchContentGitHub`). Aplicação na Home em `native/src/main.cpp`.
Para expor um texto/cor novo: campo em `GameContent` + chave no parser +
uso na tela + linha no `conteudo.json` — uma vez no motor, para sempre no conteúdo.
