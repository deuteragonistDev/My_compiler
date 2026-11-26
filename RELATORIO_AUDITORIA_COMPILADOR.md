# Relatório de Auditoria do Compilador

## 1. Resumo executivo

- Situação geral: o projeto contém uma arquitetura funcional em nível preliminar e implementa parte da tabela de símbolos de funções, da análise sintática de protótipos/chamadas e da emissão de alguns rótulos e saltos.
- Nível de atendimento aos requisitos: **PARCIAL**. O protótipo básico de funções existe, mas a implementação completa não está integrada de forma confiável ao restante do compilador.
- Principais problemas: não há passagem de valores para parâmetros; atribuições com literais não são emitidas no Assembly; expressões aritméticas não são integradas às atribuições; os rótulos booleanos gerados são inválidos/instáveis; há inconsistências no fluxo de erro e no tipo de retorno do programa principal.
- Avaliação geral: a entrega não atende integralmente ao trabalho. Há evidências de reconhecimento sintático e geração de partes do Assembly, mas existem falhas críticas na semântica e na saída Assembly que impedem considerar a implementação concluída.

## 2. Arquitetura do projeto

### 2.1 Estrutura dos arquivos

- `lex.c` / `lex.h`: analisador léxico. Lê o arquivo de entrada, monta tokens, reconhece palavras reservadas, identificadores, números, operadores e literais.
- `synt.c` / `synt.h`: analisador sintático. Implementa o programa principal, declarações, comandos, expressões aritméticas e lógica básica de funções.
- `symbols.c` / `symbols.h`: tabelas de símbolos de variáveis, strings e funções.
- `gen.c` / `gen.h`: geração textual de Assembly NASM/externo e emissão de operações aritméticas, dados, rótulos e comandos de entrada/saída.
- `struct_compiler.h`: constantes dos tokens e estrutura `type_token`.
- `code.cc`: exemplo básico de declarações e comandos sem funções.
- `sorte1.cc`: exemplo com protótipos, chamadas e implementações de funções.
- `makefile`: compila `lex.o`, `synt.o`, `gen.o` e `symbols.o` no executável `compiler`.

### 2.2 Fluxo de compilação

1. `main` inicializa as três tabelas de símbolos.
2. `initLex` abre o arquivo-fonte.
3. `lookahead` recebe o primeiro token.
4. `program` gera o preâmbulo Assembly.
5. `declarations` processa declarações de variáveis e protótipos de funções até encontrar `begin`.
6. `program` gera a seção de código, reconhece `begin`, processa `statements` e reconhece `end`.
7. `program` chama `gen_epilog_code` e depois `func_code` repetidamente para processar implementações de funções.
8. Ao final, `gen_data_section` gera a seção de dados.
9. As tabelas são exibidas em modo de depuração antes do fechamento do arquivo somente no caso em que `program` retorna verdadeiro.

### 2.3 Analisador léxico

O léxico reconhece números inteiros e reais, identificadores, palavras reservadas, parênteses, ponto e vírgula, vírgula, operadores aritméticos e literais de string/char. Identificadores são distinguidos das palavras reservadas pela tabela `key_words`.

Limitações relevantes:

- Strings são limitadas pelo buffer `MAX_CHAR` no `getToken`, definido como 32.
- A leitura de `char` aceita exatamente três caracteres após a abertura da aspa simples, mas não valida escapes.
- Os operadores `!=` não possuem um tratamento próprio no scanner; `!` não é reconhecido pelo restante das condições.

Evidência: `lex.c`, linhas 62-353.

### 2.4 Analisador sintático

O sintático é um analisador recursivo baseado em `lookahead`. As declarações são processadas por `declaration`, os comandos por `statement`, as expressões por `E/T/F` e as relações por `B/boolOperator`.

Há suporte reconhecível a:

- declarações de variáveis dos quatro tipos;
- protótipos de funções;
- chamadas identificadas pelo padrão `id (...)`;
- atribuição de literais a variáveis;
- leitura, escrita, `if/else`, `while`;
- implementações de funções após `end`.

O sintático não integra expressões em atribuições nem realiza vinculação de argumentos aos parâmetros. Expressões aritméticas aparecem principalmente no processamento booleano e não na atribuição ao uso de `id = E`.

### 2.5 Tabela de símbolos

Variáveis são armazenadas em `type_symbol_table_variables` e possuem nome, tipo e campo `value`. Strings têm tabela própria. Funções são armazenadas em `type_symbol_table_func`, com nome, tipo de retorno, label, vetor de parâmetros e quantidade de parâmetros.

`sym_func_declare` registra nome, tipo, parâmetros e gera um label. `sym_func_find` busca por nome. `printSTFunc` imprime nome, tipo, quantidade e parâmetros.

## 3. Matriz de conformidade

| Requisito | Funcionalidade | Status | Evidência |
|---|---|---|---|
| 1 | Estrutura própria da TSF | IMPLEMENTADO | `symbols.h`, `type_symbol_table_func`; `symbols.c:218-229` |
| 1 | Inserção e busca de funções | IMPLEMENTADO | `sym_func_declare` e `sym_func_find`; `symbols.c:130-183` |
| 1 | Nome, tipo, número e nomes/tipos dos parâmetros | IMPLEMENTADO | `type_symbol_table_func_entry`; `symbols.c:155-183` |
| 1 | Inicialização da TSF | IMPLEMENTADO | `initSymbolTableFunc`; `symbols.c:218-229` |
| 1 | Geração e armazenamento de labels | PARCIALMENTE IMPLEMENTADO | `sym_func_declare` registra label; há geração por estado global sem vínculo com uma arquitetura estável |
| 1 | Declarações de variáveis dos quatro tipos | IMPLEMENTADO | `declaration`; `synt.c:175-266` |
| 1 | Protótipos sem, com um e múltiplos parâmetros | PARCIALMENTE IMPLEMENTADO | Reconhece a sintaxe, mas a implementação não valida duplicidade de parâmetros ou limites de forma completa |
| 1 | Parâmetros int, float, string e char | PARCIALMENTE IMPLEMENTADO | O tipo é registrado em `parameters`; não há validação funcional completa da implementação |
| 1 | Diferenciação variável/função | IMPLEMENTADO | `declaration` distingue `;` de `(`; `synt.c:189-262` |
| 1 | Verificação de função já cadastrada | IMPLEMENTADO | `sym_func_find` em `declaration`; `synt.c:209-213` |
| 1 | Ajuste de `program` e `declaration` | PARCIALMENTE IMPLEMENTADO | Funções são integradas, mas o fluxo ignora falhas de algumas derivações |
| 1 | Impressão de depuração da TSF | IMPLEMENTADO | `printSTFunc`; `symbols.c:258-275`; chamada em `main` |
| 2 | Chamadas dentro de comandos | PARCIALMENTE IMPLEMENTADO | Reconhece `id(...)`; `synt.c:508-607` |
| 2 | Diferenciação atribuição/chamada | IMPLEMENTADO | Ramos distintos de `ASSIGN` e `OPEN_PAR`; `synt.c:390-607` |
| 2 | Chamada sem parâmetros | IMPLEMENTADO | Loop vazio e contagem zero são aceitos; confirmado pelo cenário de teste |
| 2 | Chamada com parâmetros | PARCIALMENTE IMPLEMENTADO | Reconhece argumentos posicionais e tipos, mas não transmite valores |
| 2 | Busca da função na TSF | IMPLEMENTADO | `sym_func_find` na chamada; `synt.c:511` |
| 2 | Função não prototipada gera erro | IMPLEMENTADO | Confirmado em teste executado |
| 2 | Quantidade incorreta gera erro | IMPLEMENTADO | Validação por contagem; `synt.c:585-601` |
| 2 | Tipo incorreto gera erro | IMPLEMENTADO | Confirmado em teste executado |
| 2 | Identificador incompatível com parâmetro | NÃO IMPLEMENTADO | Apenas verifica tipo da variável e existência; não realiza mapeamento formal/real além da posição |
| 2 | Emissão de `jal` | PARCIALMENTE IMPLEMENTADO | `gen_jal_label_name` emite texto `jal`, mas não há ABI/parâmetros compatíveis |
| 3 | Regra `Func_code` | IMPLEMENTADO | `func_code`; `synt.c:71-162` |
| 3 | Implementação após `end` | PARCIALMENTE IMPLEMENTADO | `program` chama `func_code` após o epílogo; reconhecimento existe |
| 3 | Verificação de protótipo antes da implementação | IMPLEMENTADO | `sym_func_find` é usado em `func_code`; `synt.c:81-137` |
| 3 | Geração de labels das funções | PARCIALMENTE IMPLEMENTADO | Emite o label registrado antes de `statements` |
| 3 | Geração de `jr` | PARCIALMENTE IMPLEMENTADO | Emite `jr ra`, mas fora de uma integração x86/MIPS coerente |
| 3 | Encerramento do programa principal antes das funções | PARCIALMENTE IMPLEMENTADO | O epílogo é emitido antes dos labels, mas é emitido antes de processar a região de funções |
| 3 | Múltiplas implementações | PARCIALMENTE IMPLEMENTADO | `while(func_code())` permite tentar várias implementações |
| 3 | Passagem de parâmetros | NÃO IMPLEMENTADO | Não há atribuição/cópia dos argumentos para os parâmetros nem pilha/registradores |
| 4 | Declarações anteriores | IMPLEMENTADO | Variáveis dos tipos suportados são cadastradas |
| 4 | Atribuições | NÃO IMPLEMENTADO | Literais atualizam apenas o campo `value`; não emitam código de armazenamento em Assembly |
| 4 | Expressões aritméticas | PARCIALMENTE IMPLEMENTADO | Operadores são reconhecidos em expressões booleanas/aritméticas, mas não em atribuições |
| 4 | Condicionais | PARCIALMENTE IMPLEMENTADO | Sintaxe reconhecida; Assembly lógico produzido contém rótulos inválidos |
| 4 | Laços | PARCIALMENTE IMPLEMENTADO | Sintaxe reconhecida; Assembly contém rótulos inválidos e não há armazenamento das atribuições |
| 4 | Escrita | PARCIALMENTE IMPLEMENTADO | Reconhecida e emitida em Assembly para tipos suportados |
| 4 | Leitura | PARCIALMENTE IMPLEMENTADO | Reconhecida e emitida em Assembly para tipos suportados |
| 4 | Geração Assembly | NÃO FOI POSSÍVEL VALIDAR COMPLETAMENTE | Arquivos foram gerados, mas não foi possível executar um ambiente NASM/linker neste relatório |
| 4 | Erros léxicos | PARCIALMENTE IMPLEMENTADO | Detecta alguns casos, mas não converte todos em falha consistente |
| 4 | Erros sintáticos | PARCIALMENTE IMPLEMENTADO | Há mensagens, mas várias falhas não impedem o fluxo principal de forma confiável |

## 4. Problemas encontrados

### Prioridade CRÍTICA

**P1 — Rótulos booleanos inválidos gerados em Assembly**  
- Requisito: funcionalidades anteriores de condicionais/laços e geração de Assembly.  
- Arquivo: `gen.c`, função `gen_bool_label_name`, linhas 278-288; função `gen_bool`, linhas 238-276.  
- Descrição: `gen_bool_label_name` chama `strcpy(str_name, name)` sem inicializar `name`, e `gen_bool` concatena a instrução `cmp` e o salto na mesma linha (`cmp eax,ebxje ...`).  
- Consequência: o Assembly produzido pode conter rótulos corruptos, como o comportamento observado em `sorte1.cc.asm`, além de instrução malformada.  
- Correção necessária: inicializar explicitamente o rótulo, gerar um único nome válido e emitir `cmp eax,ebx` e `je/jl/...` em linhas separadas.

**P2 — Geração Assembly não integra atribuições**  
- Requisito: validação de atribuições e compatibilidade com funcionalidades anteriores.  
- Arquivo: `synt.c`, ramo de atribuição, linhas 390-460.  
- Descrição: para literais, o compilador grava o texto em `search_symbol->value`, mas não chama nenhuma rotina que emita armazenamento no Assembly.  
- Consequência: declarações são reconhecidas, mas os valores não são escritos nas variáveis no executável. No Assembly de `code.cc` não há operações de atribuição para `x`, `z`, `nome` ou `letra`. Em `sorte1.cc.asm`, o valor `10` é colocado na pilha sem posterior armazenamento em `valor`, e o valor `15` nunca é escrito em `valor`.  
- Correção necessária: emitir código de armazenamento por tipo e variável ou integrar uma rotina existente à atribuição.

**P3 — Implementações não recebem parâmetros**  
- Requisito: chamada e implementação de funções.  
- Arquivo: `synt.c`, ramo de chamada em 508-607 e `func_code` em 71-162.  
- Descrição: os argumentos são comparados na chamada, mas não são armazenados nos parâmetros da função. O código da implementação usa os parâmetros como variáveis globais apenas por nome; não há cópia/carga dos valores reais nem convenção de chamada.  
- Consequência: uma função como `soma(valor,20)` não consegue receber `valor` ou `20` em `x` e `y`. A implementação gera uso da variável global `x`, mas não pode usar o argumento recebido.  
- Correção necessária: definir uma convenção de passagem de argumentos e emitir em Assembly a transferência real entre chamada e implementação.

### Prioridade ALTA

**P4 — Atribuição não reconhece expressões `id = E`**  
- Requisito: atribuições e expressões aritméticas anteriores.  
- Arquivo: `synt.c`, linhas 399-462.  
- Descrição: o ramo de atribuição aceita diretamente números, strings ou chars. Qualquer expressão iniciada por identificador ou parênteses gera erro de tipo de variável não reconhecido.  
- Consequência: não é possível executar atribuições como `x = y + 1`, embora a infraestrutura recursiva de `E/T/F` exista.  
- Correção necessária: integrar `E()` ao ramo de atribuição depois da validação do tipo da variável.

**P5 — Chamadas não verificam identificadores formais/atuais além do tipo**  
- Requisito 2, compatibilidade de argumentos.  
- Arquivo: `synt.c`, linhas 528-578.  
- Descrição: cada argumento é testado pelo tipo na posição correspondente, mas não existe verificação explícita de correspondência nominal entre o formal da TSF e o actual/argumento. Em chamadas posicionais isso não exige igualdade de nomes, mas não há registro de uma ligação formal/real além da posição.  
- Consequência: não há garantia semântica de vinculação e a validação fica limitada a tipo e quantidade.  
- Correção necessária: manter um mapeamento posicional formal/real e, se o enunciado exigir nomes, comparar os identificadores pelos nomes armazenados na TSF.

**P6 — Rótulos e retornos usam instruções incompatíveis com o backend gerado**  
- Requisito 3, código das funções.  
- Arquivo: `gen.c`, `gen_jal_label_name` e `gen_jr_ra`, linhas 290-298.  
- Descrição: o gerador emitido usa `jal <label>` e `jr ra`, típicos de MIPS, enquanto o restante do projeto é NASM x86 com `int 0x80`, `eax/ebx/ecx/edx`.  
- Consequência: a saída Assembly pode não ser montada ou executada pelo backend declarado.  
- Correção necessária: usar uma convenção coerente com o Assembly adotado ou declarar explicitamente um backend MIPS e ajustar todo o gerador.

**P7 — Fluxo de erro sintático não é consistente**  
- Requisitos 1-4, erros léxicos/sintáticos.  
- Arquivos: `synt.c`, `declarations`, `declaration`, `statement`, `func_code`; `lex.c`, `getToken`; `main`.  
- Descrição: várias rotinas retornam `false`, `true` ou continuam processando após uma falha sem propagar o estado para `program`. `main` sempre retorna `1`, inclusive em compilação bem-sucedida.  
- Consequência: entradas inválidas podem gerar arquivos Assembly incompletos e a saída não oferece um código de processo confiável.  
- Correção necessária: criar um estado de erro único, propagar falhas por toda a derivação e retornar códigos de processo adequados.

**P8 — Operador `!=` não é reconhecido pelo léxico**  
- Requisito anterior de condicionais.  
- Arquivo: `lex.c`, tratamento dos operadores entre linhas 138-202 e `struct_compiler.h`, constante `NE`.  
- Descrição: `NE` está definido e pertence às palavras reservadas, mas `getToken` não possui ramo para `!` seguido de `=`.  
- Consequência: condicionais com `!=` falham como erro léxico/sintático.  
- Correção necessária: adicionar reconhecimento de `!=` no scanner.

### Prioridade MÉDIA

**P9 — `sym_declare` pode retornar endereço incorreto**  
- Requisitos 1 e tabelas de símbolos.  
- Arquivo: `symbols.c`, função `sym_declare`, linhas 55-79.  
- Descrição: a função incrementa `n_variables` e devolve o elemento no índice já incrementado, não o índice recém-inserido.  
- Consequência: embora os chamadores atuais ignorem o ponteiro retornado, a API é incorreta e pode causar uso errado em manutenção ou integração futura.  
- Correção necessária: retornar `&(stv->variable[n_var])` imediatamente antes ou após o incremento, mas com o índice consistente.

**P10 — Inicialização incompleta dos campos da TSF**  
- Requisitos 1, inicialização adequada da TSF.  
- Arquivo: `symbols.c`, `initSymbolTableFunc`, linhas 218-229.  
- Descrição: a inicialização limpa nome, tipo e contagem, mas não limpa os nomes/tipos/labels dos parâmetros e a maioria dos labels das posições da tabela.  
- Consequência: estados antigos podem permanecer em posições não utilizadas e dependem de `n_funcs` para serem ignorados.  
- Correção necessária: limpar todos os campos de toda entrada da TSF.

**P11 — Limites de strings são insuficientes e inconsistentes**  
- Requisitos 1-4, geração de strings/chars.  
- Arquivos: `lex.c`, `getToken`, linhas 180-241; `struct_compiler.h`, `MAX_CHAR`/`MAX_TOKEN` 32.  
- Descrição: o token de string é limitado a 32 caracteres, embora `MAX_STRINGSZ` seja 512.  
- Consequência: strings válidas conforme a tabela podem ser truncadas ou interpretadas incorretamente pelo léxico.  
- Correção necessária: usar uma capacidade única e validar explicitamente o comprimento.

### Prioridade BAIXA

**P12 — Rotina de impressão de parâmetros não separa os itens**  
- Requisito 1, depuração da TSF.  
- Arquivo: `symbols.c`, `printSTFunc`, linhas 258-275.  
- Descrição: os tipos e nomes dos parâmetros são impressos consecutivamente sem espaços ou quebras de linha consistentes.  
- Consequência: dificulta a leitura da TSF, mas não impede seu uso interno.  
- Correção necessária: imprimir cada parâmetro em linha própria.

## 5. Funcionalidades ausentes

1. Vinculação real de argumentos a parâmetros em chamadas e implementações.
2. Atribuição gerada em Assembly para todos os tipos suportados.
3. Uso de expressões aritméticas em atribuições.
4. Convenção coerente de chamadas e retornos no Assembly.
5. Proteção e consistência de rótulos no gerador booleano.
6. Reconhecimento correto de `!=`.
7. Propagação confiável de erros para impedir compilação parcial.
8. Validação de implementação em relação ao tipo de retorno declarado, mesmo considerando que funções são procedimentos nesta versão.
9. Verificação completa de correspondência formal/real dos parâmetros.
10. Detecção e retorno de excesso de parâmetros em protótipos antes de registrar a função.
11. Testes automatizados no repositório.
12. Ambiente validado de montagem/ligação para o Assembly produzido.

## 6. Testes realizados

### 6.1 Compilação

A compilação foi realizada fora da árvore original, em uma cópia temporária do `session-state`, usando GCC. Nenhum arquivo do repositório foi alterado.

Comando principal:

```text
gcc -c lex.c -I.
gcc -c synt.c -I.
gcc -c gen.c -I.
gcc -c symbols.c -I.
gcc -o compiler.exe lex.o synt.o gen.o symbols.o -I.
```

Resultado: os quatro módulos e o executável foram compilados na cópia externa.

### 6.2 Exemplos executados

**`code.cc`**

- Resultado: compilação terminada com tabela de 4 variáveis e nenhuma função.
- Gerou `code.cc.asm`.
- Confirmado: as declarações e literais foram reconhecidos no sintático/tabela.
- Falha: o Assembly não contém nenhuma instrução de atribuição dos valores declarados.

**`sorte1.cc`**

- Resultado: protótipos de `soma` e `exibir` foram registrados.
- Foram registrados parâmetros `int x`, `int y`, `string msg` e `char nota`.
- Foram reconhecidas chamadas `soma(valor,20)` e `exibir(curso,conceito)`.
- Foram reconhecidas duas implementações.
- Gerou `jal label0`, `jal label1`, labels das funções e `jr ra`.
- Falhas: não passa argumentos; atribuições não emitiram armazenamento; rótulos booleanos ficaram malformados no Assembly.

### 6.3 Cenários específicos executados

- Função sem parâmetros: passou no reconhecimento sintático e no cadastro da TSF.
- Quantidade incorreta de argumentos: retornou erro: esperado 1/processado 0.
- Tipo incorreto de argumento: retornou erro: esperado int/processado float.
- Chamada inexistente: retornou erro de função não declarada.
- Implementação não prototipada: retornou erro de declaração não prototipada.
- Prototipação duplicada: retornou erro de função já declarada.
- Implementação prototipada: confirmada em `sorte1.cc`.

Todos os cenários executados foram feitos em arquivos temporários fora da árvore original.

### 6.4 Testes que não puderam ser realizados

- Montagem e ligação dos `.asm` gerados por falta de acesso validado a NASM/Linux ou configuração equivalente no ambiente.
- Execução do Assembly gerado.
- Cobertura automatizada por inexistência de suíte de testes no projeto.
- Validação de todas as combinações de tipos em parâmetros e argumentos.

## 7. Cenários de teste recomendados

### Prototipação

1. `int semParametros(); begin end int semParametros() begin end`
2. `float umParametro(float x);`
3. `char varios(string s, char c, int n);`
4. Protótipos com cada combinação `int`, `float`, `string`, `char`.
5. Duplo protótipo da mesma função e resultado esperado: rejeição.

### Chamadas

1. `f();` para função sem parâmetros: sucesso.
2. `f(10);` para parâmetro inteiro: sucesso sintático e transmissão esperada.
3. `f(3.14);` para parâmetro inteiro: erro de tipo.
4. Chamada de função não prototipada: erro.
5. Protótipo com 2 parâmetros e chamada com 1 ou 3 argumentos: erro de quantidade.
6. Variável de tipo incompatível: erro de tipo.
7. `x(y);` deve ser reconhecido como chamada ou atribuição conforme a presença de `(` e a TSF.

### Implementação

1. Implementação previamente prototipada: sucesso e label correspondente.
2. Implementação sem protótipo: erro.
3. Protótipo sem implementação: comportamento recomendado: compilar apenas se o enunciado permitir protótipo isolado; nesta versão não foi exigido erro.
4. Protótipo sem chamadas e implementação existente: a função deve ser incluída no Assembly sem impedir o término do `main`.
5. Múltiplas implementações: rótulos únicos e retorno para cada chamada.
6. Funções com parâmetros: valores reais devem chegar aos parâmetros.
7. Encerramento do programa principal: epílogo antes da primeira label de função.

### Funcionalidades anteriores

1. Declaração e atribuição de cada tipo.
2. `x = y + z * 2`.
3. `if (x != 10) begin ... end else begin ... end`.
4. `while (x < 10) begin ... end`.
5. `read` e `write` para cada tipo.
6. String aberta ou maior que o limite: deve ser rejeitada ou suportada sem truncamento.

## 8. Plano de correção

### Etapa 1 — Estabilizar erros e símbolos

- Corrigir `sym_declare`, limpeza da TSF e impressão da TSF.
- Criar estado global de erros e propagação consistente.
- Corrigir reconhecimento de `!=`.
- Validar limites de strings e tipos.

### Etapa 2 — Corrigir geração básica de Assembly

- Corrigir `gen_bool_label_name` e separar instruções no gerador.
- Corrigir todas as atribuições diretas e por expressão.
- Definir uma convenção única de backend e registradores.
- Validar a emissão de dados e rótulos com NASM ou o simulador equivalente.

### Etapa 3 — Completar semântica de chamadas

- Vincular formal e actual por posição.
- Passar tipos e valores na chamada.
- Validar quantidade e tipo antes de emitir `jal/call`.
- Emitir armazenamento ou carga dos parâmetros na implementação.

### Etapa 4 — Corrigir implementação de funções

- Emitir labels únicos correspondentes à TSF.
- Garantir que o programa principal termine antes da execução das funções.
- Gerar retorno coerente ao backend escolhido.
- Validar implementação previamente prototipada e rejeitar implementação inexistente na TSF.

### Etapa 5 — Validar integração e criar testes

- Executar os cenários recomendados.
- Montar e ligar o Assembly.
- Comparar o fluxo do programa e os efeitos das chamadas.
- Só então considerar concluídos os requisitos dos capítulos de funções.

## 9. Conclusão

- O compilador **não atende integralmente ao trabalho**.
- Requisitos já completos: estrutura básica da TSF, inserção/busca de funções, cadastro de nomes/tipos/parâmetros, reconhecimento de declarações, diferenciação básica variável/função, chamadas sem parâmetros existentes e verificação básica de quantidade/tipo.
- Requisitos ainda incompletos: passagem de parâmetros, atribuições em Assembly, expressões em atribuições, rótulos booleanos corretos, implementação coerente de chamadas/retornos e validação nominal completa.
- Problemas que impedem a entrega: P1-P8, especialmente atribuições ausentes, parâmetros não transmitidos e Assembly inválido/incompatível.
- Próxima etapa recomendada: estabilizar o estado de erros e a geração Assembly básica, depois implementar formalmente a convenção de passagem de parâmetros e integrar protótipos, chamadas e implementações.
