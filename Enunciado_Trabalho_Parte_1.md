# Especificação do Compilador — Versão 1 (Suporte a Funções)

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