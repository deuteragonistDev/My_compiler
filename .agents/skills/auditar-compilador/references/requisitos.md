# DECISÕES DO ENUNCIADO QUE SÃO AMBÍGUAS (relate, não resolva)

- **"mesmo id e tipo adequado"** (Req. 2, chamada): o enunciado diz que cada parâmetro da chamada deve ter *o mesmo id* e tipo do protótipo. Verifique o que o código faz (compara só tipo por posição? compara nome?) e relate nas duas leituras: literal (nome do argumento = nome do parâmetro prototipado) e posicional (só tipo).
- **Passagem de valores**: o enunciado diz que parâmetros são globais e que funções são "procedimentos", sem exigir cópia de valores nem retorno. Registre se há ou não transferência de argumento para parâmetro, **como observação**, sem classificá-la como requisito ausente a menos que o enunciado exija.
- **Mesmo nome em escopos diferentes** é limitação aceita pelo enunciado, mas verifique se o compilador ao menos reporta erro claro em vez de gerar assembly inválido.

# ENUNCIADO (requisitos a auditar)

Compilador com: declaração de variáveis (int, float, string, char), condicional, laço, leitura e escrita, e funções (prototipação, chamada, implementação). Variáveis/parâmetros de funções são globais (TS global). Funções são procedimentos (sem retorno).

## Requisito 1: Prototipação (módulos Symbol e Synt)
- 1.1 Estrutura da Tabela de Símbolos de Funções (TSF)
- 1.2 Função de inserção na TSF
- 1.3 Função de busca na TSF
- 1.4 Função que imprime a TSF (debug) **e que permite verificar os dados registrados, inclusive o label**
- 1.5 `Programa → Declarações begin Comandos end Func_code`
- 1.6 `Declarações → Declaração | <vazio>`
- 1.7 `Declaração → {int|float|string|char} id {DeclaraçãoV | DeclaraçãoF}`
- 1.8 `DeclaraçãoV → ;`
- 1.9 `DeclaraçãoF → ( [{tipo} id,]* [{tipo} id] | <vazio> ) ;`
- 1.10 Função `program` ajustada
- 1.11 Função `declaration` ajustada
- 1.12 Diferencia declaração de variável e de função
- 1.13 Ao reconhecer função: verifica se o id já está na TSF
- 1.14 Se não estiver, insere
- 1.15 Parâmetros criados/inicializados na TSF (nome, tipo, quantidade, ordem), incluindo inicialização completa da estrutura
- 1.16 Gera e registra o **label** da função
- 1.17 Erro adequado para função duplicada, **com a compilação sendo interrompida**

## Requisito 2: Chamada de função
- 2.1 Regra de chamada incluída entre as derivações de comando
- 2.2 Ambiguidade `id = E ;` vs `id ( [id|E]* ) ;` resolvida
- 2.3 Verifica se a função existe na TSF
- 2.4 Verifica quantidade de parâmetros
- 2.5 Verifica, por parâmetro, id e tipo (ver ambiguidade acima)
- 2.6 Qualquer falha **interrompe a compilação** e mostra o erro
- 2.7 Gera `jal` para o label da função

## Requisito 3: Implementação das funções
- 3.1 Programa encerra ao final do `begin ... end` principal
- 3.2 Regra `Func_code` adicionada e implementada
- 3.3 Código das funções aparece **depois** do `end` principal
- 3.4 Assembly das funções gerado **depois** do fechamento do principal
- 3.5 Só funções prototipadas podem ser implementadas
- 3.6 Labels e saltos: `jal` para entrar, `jr` para retornar
- 3.7 Funções tratadas como procedimento

## Regressão
- R.1 Declaração de variáveis dos 4 tipos, condicional (`if/else`), laço (`while`), leitura e escrita **continuam funcionando** (o enunciado exige suporte aos comandos já implementados).


Fonte: checklist fornecido pelo usuário; não foi conferido contra o enunciado oficial integral. Se disponível, confira-o e explicite divergências, sem inventar requisitos.
