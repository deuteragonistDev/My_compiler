# Especificação do Compilador — Trabalho Final

---

# PARTE 1 — Versão 1 (Suporte a Funções)

> **Referência Base:** Código `#10` (adaptado para o compilador desenvolvido pela dupla ao longo da disciplina).

## 1. Visão Geral e Escopo

Nesta etapa será implementada a primeira versão completa do compilador, adicionando suporte ao reconhecimento, validação semântica e geração de código para **funções** (tratadas como procedimentos sem retorno de valor).

### Funcionalidades Suportadas
* **Estruturas Base:** Declaração de variáveis (`int`, `float`, `string`, `char`), estruturas condicionais, laços de repetição, comandos de leitura e escrita.
* **Suporte a Funções:**
  1. Prototipação de funções;
  2. Chamadas a funções prototipadas;
  3. Implementação do corpo das funções.

### Simplificação de Escopo (Variáveis Globais)
* Todas as variáveis declaradas dentro de funções e seus respectivos parâmetros serão registrados na **Tabela de Símbolos Global (TS)**.
* **Limitação conhecida:** Não será possível declarar variáveis ou parâmetros com o mesmo identificador (`id`) em escopos diferentes.
* **Perfil de Procedimento:** Não há tratamento de valor de retorno (`return`). A comunicação ocorre via variáveis globais.

---

## 2. Requisitos de Implementação

### Requisito 1: Prototipação de Funções (`Symbol` e `Synt`)

#### 2.1. Módulo `Symbol` (Tabela de Símbolos de Funções - TSF)
* Implementar a estrutura de dados da **TSF** contendo, no mínimo: identificador (`id`), tipo de retorno, lista/quantidade de parâmetros (nomes e tipos) e *label* de salto.
* Implementar função de **inserção** de nova função na TSF.
* Implementar função de **busca** por identificador na TSF.
* Implementar função auxiliar de **impressão da TSF** para validação e depuração (*debug*).

#### 2.2. Módulo `Synt` (Gramática e Análise Sintática/Semântica)
Atualizar as regras de derivação da gramática conforme especificado:

```bnf
Programa    → Declarações begin Comandos end Func_code
Declarações → Declaração | <vazio>
Declaracao  → { int | float | string | char } id { DeclaracaoV | DeclaraçãoF }
DeclaraçãoV → ;
DeclaraçãoF → ( [{int|float|string|char} id,]* [{int|float|string|char} id] | <vazio> ) ;
```

> **Observação:** o trecho da gramática acima está incompleto no material original da Parte 1 (termina em `DeclaraçãoF`).

---

# PARTE 2 — Escopo Local e Retorno de Funções

## 1. Visão Geral

Nesta segunda etapa, o objetivo é evoluir o compilador implementado na **Parte 1**, aprimorando-o e aproximando-o de um modelo real de compilador, com suporte adequado a **escopo local** e **retorno de funções**.

### Foco Principal
* Implementação de **escopo local** de variáveis nas funções;
* Separação entre **Tabela de Símbolos Global (TSG)** (variáveis globais) e **Tabela de Símbolos Local (TSL)** (variáveis de escopo de função);
* Implementação de **retorno de função**;
* Implementação da **obrigatoriedade da função `main`**.

---

## 2. Requisito 1 — Tabelas de Símbolos e Escopo

### 2.1. Separação das Tabelas de Símbolos
Implementar separadamente a **TSG** e a **TSL**. A TSL será **por função** (o que consiste em uma simplificação).

A **tabela de funções** deve conter os dados já implementados e mais um ponteiro para a TSL da função, ficando com estrutura equivalente a:

* Nome;
* Tipo de retorno;
* Lista de parâmetros e seus tipos;
* Ponteiro para sua TSL (mesmo tipo da tabela de símbolos).

Dessa forma, quando uma função for **prototipada**, este ponteiro será inicializado na tabela de funções com **nulo**.

### 2.2. Regras Semânticas
* Ao processar uma função (após sua chamada), deverá ser criada/alocada uma **nova TSL** (usando o ponteiro da respectiva função, presente na tabela de funções) e então registrada nos dados da função (por meio do ponteiro).
  * ⚠️ Esta estratégia pode gerar uma falha no contexto de **chamadas recursivas**. É necessário resolver este problema e garantir a **criação de múltiplas TSL** para possíveis chamadas recursivas.
* Os **parâmetros** da função deverão ser criados/registrados e inicializados na TSL correspondente da função (os parâmetros devem ser tratados como **variáveis locais**).
* No uso e reconhecimento de identificadores/variáveis:
  1. Busca-se primeiro na **TSL**;
  2. Se não encontrado, busca-se na **TSG**;
  3. Se ainda não encontrado, gera-se **erro sintático** (identificador não declarado).

### 2.3. Shadowing
Deve ser permitido o registro de um mesmo nome para um identificador, desde que ele seja registrado na TSG e em uma (ou várias) TSL de uma função. O identificador local deve sobrepor o global dentro do escopo da função (o global se torna inacessível).

Exemplo de código válido:

```c
int x;
int f() {
    int x;  // válido (escopo local)
}
```

---

## 3. Requisito 2 — Retorno de Funções

As funções poderão retornar valores. Portanto:

* O comando **`return`** deve ser adicionado ao compilador;
* A **gramática** deve ser modificada para obrigar a função a executar **ao menos uma vez** o comando `return`;
* O valor retornado deve ser de **tipo compatível** com o tipo declarado para a função.

### 3.1. Convenção de Chamada e Retorno

Considere o código a ser compilado:

```c
x = soma(10, 20)
```

O código Assembly a ser gerado deverá ser:

```asm
li  $a0, 10
li  $a1, 20
jal soma

move $t0, $v0          # pega valor retornado
sw   $t0, offset($fp)  # armazena a "palavra" (retorno) na memória
```

### 3.2. Retorno no Escopo da Função

No escopo da função, o valor retornado deverá ser armazenado no registrador padrão **`$v0`** (MIPS). Considerando a estrutura padrão do Assembly com os preâmbulos e epílogos abaixo (que serão **sempre** assim), a função `soma` ficaria:

```asm
soma:
    # Preâmbulo - Padrão (será sempre assim)
    addi $sp, $sp, -16
    sw   $ra, 0($sp)
    sw   $fp, 4($sp)
    move $fp, $sp

    # a + b
    lw   $t0, 8($fp)      # parâmetro a
    lw   $t1, 12($fp)     # parâmetro b
    add  $t2, $t0, $t1

    move $v0, $t2         # <<<<<< VALOR DE RETORNO

    # Epílogo - Padrão
    move $sp, $fp
    lw   $fp, 4($sp)
    lw   $ra, 0($sp)
    addi $sp, $sp, 16
    jr   $ra              # Chamada de retorno
```

---

## 4. Requisito 3 — Verificações Semânticas

Verificar se o compilador está avaliando os seguintes aspectos:

* [ ] **Uso de variável não declarada** (deve gerar mensagem de erro);
* [ ] **Tipo incompatível em atribuições**, seja de expressões aritméticas ou de função — ou seja, gerar erro caso a chamada de função com tipo de retorno incorreto seja incompatível com a atribuição;
* [ ] **Função declarada (prototipada) mas nunca implementada** deve gerar erro;
* [ ] A função **`main`** passa a ser **obrigatória** no sistema.