# Relatório de análise do compilador

## 1. Resumo executivo

Branch `jaoza/minha-versao`, base `2750010`, índice e árvore inicialmente limpos. Os sete problemas já tratados receberam testes de regressão. Os treze restantes receberam correções nesta execução, incluindo a conclusão de A04, A09 e M01. Entre os vinte problemas originais, vinte atendem aos critérios testados, zero ficaram parciais e zero ficaram pendentes. A colisão adicional de nomes também foi corrigida.

O índice histórico informado foi **84,38%**, sob emissão literal e compatibilidade posicional. A versão local do enunciado termina na gramática dos protótipos. O restante da avaliação usa o checklist da skill e a decisão expressa de arquitetura. No critério funcional NASM x86-64 e tipos por posição, **32 I, 0 P, 0 A, 0 NV**; conformidade e cobertura de **100%**. O cálculo é `100 × (32 + 0,5 × 0) / 32`. Na leitura que exige literalmente os mnemônicos `jal` e `jr`, 2.7 e 3.6 ficam ausentes, com **93,75%** (30/32). O percentual mede os itens delimitados do checklist. A auditoria não equivale a uma prova para todas as entradas da linguagem.

## 2. Ambiente e método

Docker Linux x86-64 com a imagem compiler-audit, rede desabilitada, projeto montado somente leitura e cópias descartáveis. GCC 13.3.0, Make 4.3 e NASM 2.16.01. `make -B` passou no makefile original; as compilações com `-Wall -Wextra -O1` e a verificação a `-O2` terminaram sem avisos no código final. A base tinha avisos sobre `b2` a `-O1`. A regressão instrumenta o compilador, o gerador isolado e a API das tabelas com ASan/UBSan e, após M03, LeakSanitizer. O assembly gerado é verificado por montagem, ligação, execução e sondas de resultado/pilha. A instrumentação do compilador C não instrumenta os acessos escritos diretamente em Assembly.

Para reproduzir dentro de um contêiner novo criado com `auditoria/iniciar.ps1`:

```sh
python3 /projeto/auditoria/regressao.py
python3 /projeto/auditoria/validar_checklist.py
```

O primeiro comando imprime o diretório com `execucoes.jsonl`. O segundo usa o runner original da skill, gera as fixtures T01–T19 e as repetições T20 e imprime os diretórios com resultados por processo. Os exemplos T18 são copiados dos arquivos originais. Limites de 4 segundos na execução funcional e 5 segundos no runner da skill. A cópia final funcional foi feita em `56c2177`; o commit posterior `94fc062` altera somente comentários e também passou na suíte.

## 3. Checklist dos 32 requisitos

**Antes** descreve a base Git desta execução por inspeção e testes de base. O relatório histórico item a item não está presente no repositório. Estas classificações não reconstituem as notas individuais usadas para obter 84,38%. **I** significa implementado e **P** parcial. A coluna final aponta a regra e a evidência observada.

| Item | Requisito | Antes | Depois | Evidência no código e no teste |
|---|---|---|---|---|
| 1.1 | Estrutura da TSF | I | I | symbols.h, st_symbol_func_entry. A API preenche assinatura, label e oito formais. |
| 1.2 | Inserção na TSF | P | I | symbols.c:158, sym_func_declare. A API aceita as posições válidas e rejeita −1, 9 e a 65ª função. |
| 1.3 | Busca por identificador | I | I | symbols.c:133, sym_func_find. API e T03 exercitam ausência; T01 usa funções presentes. |
| 1.4 | Impressão completa | P | I | symbols.c:277, printSTFunc. A API verifica o label e o nome do parâmetro impresso. |
| 1.5 | Forma do programa | I | I | synt.c:75, program. T01 reconhecido; C02 rejeita início, fim ou sufixo incorretos. |
| 1.6 | Lista de declarações opcional | I | I | synt.c:178, declarations. C02-1 aceita begin end; C02-2 aceita duas declarações. |
| 1.7 | Tipo, ID e alternativa de declaração | P | I | synt.c:201, declaration; lex.c:73, getToken. T18 usa os quatro tipos; literal em posição de tipo é rejeitado. |
| 1.8 | Declaração de variável com terminador | I | I | synt.c, declaration. T01 aceita int a;. Ausência de ; ou ( produz diagnóstico. |
| 1.9 | Lista formal válida ou vazia | P | I | synt.c, declaration. T12 aceita zero, suíte aceita oito, T11/T19 e vírgulas inválidas são rejeitados. |
| 1.10 | Derivação inicial atualizada | I | I | synt.c, program. T01 processa dois corpos e C02-18 rejeita conteúdo extra. |
| 1.11 | Derivação de declaração atualizada | P | I | synt.c, declaration. T01 e T09 verificam inserção e rejeição de colisões. |
| 1.12 | Variável distinta de protótipo | I | I | synt.c, declaration. T01 combina ambos no mesmo arquivo. |
| 1.13 | Busca duplicidade na TSF | I | I | synt.c, declaration. T02 rejeitado antes da geração final. |
| 1.14 | Insere protótipo novo | P | I | synt.c, declaration. Parêntese e ; reconhecidos antes da inserção definitiva. T01 e T11. |
| 1.15 | Inicializa e preserva assinatura ordenada | P | I | symbols.c:158 e :235, inserção e reinicialização. API verifica limpeza; chamada com oito formais executa. |
| 1.16 | Gera e registra label | I | I | symbols.c, sym_func_declare; gen.c, gen_label_name. API imprime label e T01 encontra os destinos. |
| 1.17 | Duplicata interrompe compilação | I | I | synt.c, declaration e main. T02 retorna 1, emite diagnóstico e não deixa Assembly. |
| 2.1 | Chamada como comando | I | I | synt.c:364, statement. T01 e T12 executam chamadas. |
| 2.2 | Distingue atribuição de chamada | P | I | synt.c, statement e E. Suíte lê os oito bytes armazenados e executa f(y,x+1). |
| 2.3 | Exige protótipo na chamada | I | I | synt.c, statement. T03 termina com erro. |
| 2.4 | Confere aridade | I | I | synt.c, statement. T04 e T19 rejeitados; chamada com oito argumentos executada. |
| 2.5 | Compatibilidade por posição | I | I | synt.c, statement. T05 rejeita tipo errado e T06 aceita c para o formal x. |
| 2.6 | Falhas interrompem a chamada | P | I | synt.c, statement e main. T03–T05, T11 e T13 encerram com diagnóstico. |
| 2.7 | Chamada para o label registrado | I | I | gen.c, gen_jal_label_name. T01 monta e executa call para cada destino. |
| 3.1 | Encerramento do principal | I | I | gen.c, gen_epilog_code. Caso com função não chamada termina com 0. |
| 3.2 | Reconhece implementação e assinatura | P | I | synt.c:131, func_code. T07/T08/T10 rejeitados; T01 executado. |
| 3.3 | Corpos após o principal | I | I | synt.c, program. T01 contém dois corpos após end. |
| 3.4 | Emissão após o encerramento | I | I | synt.c, program e func_code. Nos sete procedimentos, o teste encontra as definições após syscall. |
| 3.5 | Somente função prototipada | I | I | synt.c, func_code. T07 rejeitado. |
| 3.6 | Entrada e retorno pelo label | I | I | gen.c, gen_jal_label_name e gen_jr_ra. Teste isolado obtém 42 e confere RSP após ret. |
| 3.7 | Procedimento sem retorno de valor | I | I | synt.c, statement e func_code. T01, T12 e chamada aninhada executam sem comando return. |
| R.1 | Quatro tipos, controle e E/S | P | I | gen.c, gen_copia/gen_bool/gen_io; runtime/io.c, compilador_ler/escrever. T14–T18 e suíte verificam saída, ramos e memória. |

## 4. Decisões de interpretação

- Os tipos dos argumentos são verificados por posição. A implementação repete os nomes e os tipos do protótipo porque o enunciado reserva um único escopo global. Exigir o nome idêntico também no ponto da chamada mudaria 2.5 para parcial e reduziria o índice funcional a **98,44%**. O T06 distingue as leituras.
- A passagem de valores não tem pontuação autônoma. Foi necessária para o exemplo `exibir(curso, conceito)`, cujo corpo lê os formais. A avaliação ocorre antes do preenchimento, inclusive em `f(y,x)`. Protótipos não usados podem ficar sem corpo. Chamadas a funções sem implementação são rejeitadas.
- Inteiros de 64 bits com sinal; float binary64; char de um byte; string de até 511 bytes mais NUL. Literais continuam sujeitos ao limite menor do léxico. Expressões aritméticas e comparações são inteiras, conforme a gramática documentada. Atribuição, passagem e E/S de float usam valores reais.
- Programas sem E/S continuam ligáveis diretamente com `ld -m elf_x86_64`. Para E/S, após `nasm -f elf64 programa.cc.asm -o programa.o`, usar `gcc -no-pie -Wl,-z,noexecstack programa.o runtime/io.c -o programa`. O CRT fornece a entrada do processo nessa modalidade. A rotina C usa a ABI System V e descarrega stdout antes do encerramento por syscall. READ lê uma palavra delimitada por espaço em branco e rejeita entrada inválida ou EOF.

## 5. Limites e itens fora do checklist

Sem escopos locais por ativação, retorno de valor, aritmética float, proteção contra divisão inteira por zero ou detecção de overflow aritmético durante a execução. A leitura numérica verifica intervalo; expressões inteiras trabalham com registradores de 64 bits. WRITE aceita identificador ou literal de string conforme as regras existentes. Não foi induzida falha real de alocação nem testado esgotamento da pilha por profundidade extrema do analisador recursivo. Não há evidência de portabilidade fora de Linux x86-64. A memória acessada pelo executável Assembly foi verificada nos caminhos da suíte, sem análise exaustiva.

## 6. Problemas por prioridade

| ID | Gravidade | Arquivo, função e correção | Evidência | Commit |
|---|---|---|---|---|
| C01 | Crítica | lex.c, keyWordFind termina na sentinela | IDs com até 31 caracteres, reservadas e desconhecidos | 873e35b |
| C02 | Crítica | synt.c, match/program/main propagam falhas e removem a saída | 18 casos específicos | 873e35b |
| C03 | Crítica | lex.c, getToken diferencia != e ! inválido | T15, T18 e C02-13 | 873e35b |
| C04 | Crítica | gen.c, gen_bool separa cmp e salto | seis saltos montados | 5e47d0b |
| C05 | Crítica | gen.c, gen_bool_label_name usa contador e prefixo fixo | T20 e destinos únicos | 5e47d0b |
| C06 | Crítica | gen.c, emissão de call/ret e syscall exit | sete procedimentos e testemunha 42 | 2f5df4a |
| A01 | Alta | synt.c, statement/E; gen.c, gen_assign/gen_copia armazenam em execução | onze operações, atribuições e quatro tipos | e328714, 1ad7afe |
| A02 | Alta | synt.c, func_code usa a assinatura da TSF | T08 tipo, nome e retorno divergentes na suíte | 0551968 |
| A03 | Alta | synt.c, declaration protege o espaço global de nomes | T09 e colisões entre funções e variáveis | 0551968 |
| A04 | Alta | synt.c, E/T/F usam curto-circuito com retorno definido | GCC -O1/-O2 e T10/T11 | 0551968 |
| A05 | Alta | synt.c, B/F e gen.c, gen_id carregam operandos inteiros | 18 comparações instrumentadas com extremos e RSP | 0aa0c6b |
| A06 | Alta | gen.c, gen_io; runtime/io.c verifica e converte entrada e formata saída | T17, T18, limites 511/512 e EOF | 1ad7afe |
| A07 | Alta | gen.c, genMult/genDiv usam imul e cqo/idiv | resultados inteiros positivos e negativos | 2750010 |
| A08 | Alta | synt.c, program/func_code verificam called e implemented | definição duplicada, ausente e ordem invertida | 0551968 |
| A09 | Alta | symbols.c, inserções validam comprimento e capacidade; synt.c limita os vetores | API nos limites e T19 | 9594189, 0551968 |
| M01 | Média | synt.c, declaration/statement/func_code exigem separadores e delimitadores | vírgulas ausentes, duplas e finais; T11 | 0551968 |
| M02 | Média | symbols.c, sym_declare retorna a posição inserida | API verifica todos os 4096 endereços | 9594189 |
| M03 | Média | lex.c e synt.c, fecharLex/match/main liberam recursos após cópia dos nomes | sucesso, erros, abertura recusada e LSan | 56c2177 |
| B01 | Baixa | symbols.c, printSTFunc inclui label | API verifica label e parâmetro | 9594189 |
| B02 | Baixa | symbols.c, initSymbolTableFunc e inserção zeram toda a entrada | API reinicializa após lotação | 9594189 |
| EXTRA-LABEL | Alta (adicional) | gen.c, seção de dados e referências usam prefixo de variável; símbolos NASM separados | label0, str0, rax e main juntos, montagem e execução | de2513f |

## 7. Resultados dos testes

Na rodada consolidada, **173 cenários distintos, 402 execuções de caso aprovadas, zero reprovadas e zero casos programados sem execução**. Para distinguir cenários, foram considerados os tokens do fonte, a entrada, os valores injetados nas comparações e as provas isoladas. A contagem de execuções inclui repetições e os dois modos. Os totais abaixo excluem tentativas intermediárias de desenvolvimento e reexecuções da mesma rodada.

| Bateria | Execuções de caso | NASM | Ligações | Execuções ELF |
|---|---:|---:|---:|---:|
| Regressão persistente (151 cenários distintos) | 324 | 202 | 160 | 160 |
| Checklist T01–T20 (29 fixtures, 22 cenários adicionais) | 78 | 48 | 28 | 28 |
| Total | 402 | 250 | 188 | 188 |

Na bateria persistente, 298 invocações do compilador, 24 do driver de geração e duas da API. O checklist acrescentou 78 invocações do compilador. Entre os 188 ELF, incluem-se sondas que retornam o valor lógico e testes negativos de E/S com falha esperada. Todos satisfizeram seus respectivos oráculos. A suíte registra os diagnósticos do compilador, presença de saída, retorno das ferramentas e bytes observados. Na matriz final, ASan, UBSan e LSan não produziram diagnóstico; M03 passou com `detect_leaks=1`. A suspensão temporária de LSan ocorreu somente antes da correção de propriedade dos tokens.

| Caso | Resultado observado nas duas configurações |
|---|---|
| T01 | Duas chamadas, definições após o encerramento, montagem, ligação e retorno 0. |
| T02 | Protótipo duplicado rejeitado. |
| T03 | Função inexistente rejeitada. |
| T04 | Aridade insuficiente rejeitada. |
| T05 | String para parâmetro int rejeitada. |
| T06 | Argumento com nome diferente e tipo correto aceito e executado. |
| T07 | Implementação sem protótipo rejeitada. |
| T08 | Nome e tipo divergentes rejeitados separadamente. |
| T09 | Parâmetro global homônimo rejeitado. |
| T10 | EOF antes de END rejeitado. |
| T11 | Chamada truncada, protótipo truncado e parâmetro sem ID rejeitados. |
| T12 | Procedimento sem parâmetros executado com retorno 0. |
| T13 | Chamada sem ponto e vírgula rejeitada. |
| T14 | IF/ELSE executado. Sondas adicionais verificaram ambos os resultados. |
| T15 | Seis operadores aceitos, montados, ligados e executados; sondas adicionais verificaram resultados lógicos. |
| T16 | WHILE terminou; na suíte funcional o programa obrigatório deixou a=5. |
| T17 | Entrada `3 2.5 oi X` produziu exatamente `32.5oiX`. |
| T18 | `code.cc` terminou com 0 e saída vazia. Com entrada `2`, `sorte1.cc` terminou com 0 e produziu `Outro30ComputacaoA15`. |
| T19 | Nono formal e nono argumento rejeitados sem corrupção detectada. |
| T20 | Cinco montagens idênticas por fonte e modo. Na regressão, SHA-256 do IF `0424c27e71d6c44b7681b031c8273346f87b27b32af0c85eb0a151f394b413b6`; WHILE `1d3c0643d55dcfd155afed0ea84419d591d40263347c3dbc51ba22ed6448daab`. |

Todos os negativos de compilação da tabela emitiram diagnóstico e retornaram 1 sem Assembly. A regressão C02 cria uma saída anterior antes de cada teste para verificar remoção efetiva. Outros resultados observáveis incluem multiplicação −3 × 4 = −12, divisão 12 / −3 = −4, subtração associativa 10 − 3 − 2 = 5, 10.000 iterações com RSP restaurado e permutação de dois argumentos string produzindo `doisum`.

## 8. Hipóteses históricas

| Hipótese | Reavaliação |
|---|---|
| H1 | Refutada, exemplo e operador != executados em T15/T18. |
| H2 | Refutada nos 18 casos C02. |
| H3 | Refutada, destinos únicos e hashes estáveis em T20. |
| H4 | Refutada nos três truncamentos T11, submetidos a timeout. |
| H5 | Refutada pela montagem ELF64 e pelos resultados aritméticos. |
| H6 | Atribuição e expressões corrigidas. WRITE numérico direto permanece fora da gramática existente. |
| H7 | Confirmada a chamada posicional por projeto. Implementação com nome divergente rejeitada. |
| H8 | Refutada por T09; colisão com label interno também corrigida. |
| H9 | Sem reprodução final. GCC sem avisos e corpos truncados rejeitados. |
| H10 | Índice corrigido. A busca percorre toda a tabela e retorna o último nome coincidente se um cliente direto inserir duplicatas. O parser valida os nomes na declaração. |
| H11 | Refutada pela impressão, reinicialização e limites na API e em T19. |
| H12 | Confirmada a organização funcional do código, usando os equivalentes da arquitetura escolhida. |

## 9. Histórico e acompanhamento

| Etapa | Commit local | Mensagem | Validação |
|---|---|---|---|
| 0 | f8959c2 | test: add compiler regression suite | Base normal e instrumentada |
| 1 | 0aa0c6b | fix(codegen): load operands for boolean expressions | Operandos, seis operadores e extremos |
| 2 | e328714 | fix(parser): implement integer assignments and expressions | Resultado em memória e pilha |
| 3 | 37be259 | test(codegen): validate if else and while execution | Condições e repetição |
| 4 | 9594189 | fix(symbols): correct symbol table management | API e capacidades |
| 5 | 0551968 | fix(functions): validate signatures and implementations | Assinaturas e negativos |
| 6 | de2513f | fix(codegen): prevent assembly label collisions | Montagem, execução, determinismo |
| 7 | 1ad7afe | fix(codegen): implement typed storage and input output | E/S de quatro tipos |
| 8 | 4b9ee94 | feat(functions): implement runtime argument passing | Valores, permutações e aninhamento |
| 9 | 56c2177 | fix(memory): release compiler tokens safely | Regressão com LSan |
| Preservação | 94fc062 | docs: preserve historical parser and generator annotations | Suíte acumulada |
| 10 | commit que contém este relatório | test: validate compiler requirements and regressions | Duas baterias finais aprovadas |

O hash do próprio relatório pode ser obtido com `git log -1 --format=%h -- RELATORIO_AUDITORIA.md`. Os commits até `2750010` pertencem ao histórico anterior. Nenhum push, merge, rebase ou troca de branch. Não foi identificado bloqueio para os itens testados. A decisão acadêmica ainda aberta é a aceitação formal, pelo professor, das equivalências x86-64 e da compatibilidade posicional.
