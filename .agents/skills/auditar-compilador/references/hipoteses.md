# HIPÓTESES JÁ OBSERVADAS (ponto de partida; **reproduza cada uma antes de afirmar**)

Observadas numa execução prévia. Para cada uma, confirme com seu próprio teste, atribua prioridade e cite a evidência. Se não reproduzir, diga.

| ID | Hipótese | Onde olhar |
|---|---|---|
| H1 | O teste que acompanha o projeto (`sorte1.cc`) **não compila**. `!=` falha: `NE` está em `key_words` (`lex.c:37`) mas `getToken` não tem ramo para `!`. Os operadores `==  <  >  <=  >=` funcionam | `lex.c:198-240`, `synt.c:~655-670` |
| H2 | **Erros não interrompem a compilação**: `program()` sempre retorna `true`, então a mensagem "FALHA NA COMPILACAO" nunca aparece; o `.asm` é gerado mesmo com erro; `main` sempre retorna 1 (inclusive em sucesso); muitos retornos de `match()` são ignorados e geram cascata de erros | `synt.c:48-67`, `synt.c:845-856` |
| H3 | `gen_bool` gera asm inválido: `cmp eax,ebx` sem `\n` (resulta em `cmp eax,ebxje ...`) e `gen_bool_label_name` faz `strcpy` de buffer **não inicializado** (observado `P\|0`; comportamento não determinístico). Quebra `if` e `while` | `gen.c:238-276`, `gen.c:278-288` |
| H4 | **Loop infinito** em chamada com lista de argumentos não terminada no fim do arquivo (`f(a` + EOF): o `while (lookahead->tag != CLOSE_PAR)` não avança quando `match` falha | `synt.c:520` (e laços análogos em `synt.c:225` e no `func_code`) |
| H5 | `jal`/`jr ra` são MIPS dentro de NASM x86-64; além disso `imult` e `idiv rax,rbx` não são mnemônicos NASM válidos | `gen.c:290-296`, `gen.c:55`, `gen.c:68` |
| H6 | Atribuição **não gera assembly** (`a = 1;` só grava ponteiro do lexema em `value`, que aponta para o buffer do token, depois reaproveitado). `id = E` com expressão (`a = 1+2;`) é rejeitado; `write 5;` é rejeitado | `synt.c:~436-470` |
| H7 | A chamada só compara **tipo por posição**; `f(c)` com protótipo `f(int x)` é aceito. Em `func_code`, `int f(int y)` para protótipo `f(int x)` também é aceito (o nome do parâmetro nunca é comparado com o da TSF) | `synt.c:~560-575`, `synt.c:71-162` |
| H8 | Parâmetros entram na TS global **sem checar duplicata**: `int f(int x); int g(int x);` gera `x:` duas vezes em `.data` (NASM: símbolo redefinido) | `synt.c:235`, `gen.c:~104-130` |
| H9 | Com `-O2`: `control reaches end of non-void function` em `func_code` (`synt.c:159`) e `statement` (`synt.c:627`, ex.: `write` seguido de token que não é string/id; função sem `begin`) = comportamento indefinido; `b2` possivelmente não inicializado em `E/ER/T/TR/F` | `synt.c:71-162`, `299-627`, `~729-760` |
| H10 | `sym_declare` retorna `&variable[n_variables]` **após** o incremento (off-by-one; leitura fora do limite com a tabela cheia); `sym_find`/`sym_func_find` retornam o **último** match em vez do primeiro | `symbols.c:60-66`, `symbols.c:~30-45` |
| H11 | `printSTFunc` não imprime o **label**; `initSymbolTableFunc` não inicializa label/parâmetros; sem checagem de limite `MAX_PARAMS` (8) ao montar `parameters[]` na declaração e `params[]` na chamada | `symbols.c:218-275`, `synt.c:~215-245`, `synt.c:~517-560` |
| H12 | Estrutura do assembly (pontos que parecem **corretos** e devem ser confirmados): `jal` na chamada, `exit` no fim do principal, labels das funções **depois** do exit, `jr ra` no fim de cada função, verificação de função não prototipada, duplicada, quantidade e tipo | `synt.c:71-162`, `synt.c:48-67`, `gen.c:176-185` |


As linhas são históricas; localize as linhas atuais. H5: jal/jr também existem em RISC-V (sintaxe dependente da ISA). O problema a testar é a incompatibilidade com NASM x86-64.
