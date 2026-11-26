# BATERIA DE TESTES (crie em `/tmp/audit/t/`; execute com `timeout 5`)

Para cada um, registre: exit code, mensagens, se o `.asm` foi gerado, trecho do `.asm` relevante e veredito contra o esperado. **Execute `-fsanitize=address,undefined` numa segunda compilação para os casos de memória.**

| Teste | Programa | Esperado (pelo enunciado) |
|---|---|---|
| T01 feliz | `int a; int b; int soma(int x, int y); int nada();` · `begin a=1; soma(a,b); nada(); end` · implementações de `soma` e `nada` após o `end` | Compila; `jal` ×2; exit antes dos labels; `jr` por função |
| T02 duplicada | `int f(int x); int f(int y); begin end` | Erro claro e **compilação interrompida** (exit ≠ 0, sem `.asm` utilizável) |
| T03 não declarada | `begin g(a); end` | Erro claro, interrompe |
| T04 qtd. errada | proto `f(int x,int y)`, chamada `f(a);` | Erro claro, interrompe |
| T05 tipo errado | proto `f(int x)`, chamada `f(s)` com `s` string | Erro claro, interrompe |
| T06 id diferente | proto `f(int x)`, chamada `f(c)` com `c` int | Reporte as duas leituras (ver ambiguidade) |
| T07 impl. sem protótipo | `int h(int x) begin end` sem protótipo | Erro, interrompe |
| T08 impl. diverge | proto `f(int x)`, impl. `f(float x)` e depois `f(int y)` | Erro nos dois |
| T09 params repetidos | `int f(int x); int g(int x);` | Erro claro **ou** assembly válido (hoje: `x` duplicado em `.data`) |
| T10 sem `end` da função | implementação sem `end` | Erro, interrompe |
| T11 entrada truncada | `f(a` + EOF; `int f(int x` + EOF; `int f(int );` | Erro e **terminar** (sem hang) |
| T12 proto sem parâmetros | `int nada();` + chamada `nada();` | Compila |
| T13 chamada sem `;` | `f(a)` seguido de `end` | Erro claro |
| T14 regressão `if/else` | `if (a == 1) begin ... end else begin ... end` | `.asm` válido |
| T15 regressão `!=` | `if (a != 1) ...` (e `<=`, `>=`, `<`, `>`, `==`) | Todos aceitos |
| T16 regressão `while` | `while (a < 3) begin a = 3; end` | `.asm` válido, sem label corrompido |
| T17 regressão E/S | `read` e `write` de int, float, string, char | `.asm` coerente |
| T18 programa sem funções | `code.cc` e `sorte1.cc` | `code.cc` compila; `sorte1.cc` deve compilar |
| T19 muitos parâmetros | protótipo com 9 parâmetros; chamada com 9 argumentos | Erro claro, sem corrupção de memória |
| T20 repetição | rodar T14 e T16 várias vezes e comparar os `.asm` (label `P\|0`) | Saída determinística |


## Materialização dos testes
Os exemplos são especificações, não programas completos validados. Crie os .cc na cópia do container, em `/tmp/audit/t/`, com nomes `T01-feliz.cc`, `T02-duplicada.cc` etc. Use a gramática e os exemplos reais para completar declarações, blocos e implementações; não ajuste casos negativos para esconder erros. Separe variantes (T08-tipo, T08-id, T11-*, T15-*, T18-*, T19-*). T01: teste a interpretação posicional e, se necessário, variante com nomes coincidentes. T03: declare o argumento para isolar a função inexistente. T07: inclua principal válido. T09: inclua principal válido. T18: copie os exemplos originais para t/. T20: repita T14 e T16 ao menos 5 vezes e compare hashes/bytes; documente o comando e cada divergência. Para H6/H10 ou outros pontos sem cobertura, adicione casos Hxx-*. Não trate código de saída isolado como veredito; confronte mensagens, asm e expectativa. Teste ASan/UBSan para memória, incluindo T19 e limites das tabelas. Se houver falha de ambiente, marque Não verificado.
