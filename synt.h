/**
 * @file synt.h
 * @author Prof. Ivairton M. Santos - UFMT - Computacao
 * @brief Modulo do analisado sintatico
 * @version 0.4
 * @date 2022-02-04
 * @note last modified 2026.10.29 by DeuteragonistDev João Paulo
 */

#ifndef _SYNT_H_
#define _SYNT_H_

#include "symbols.h"

/* Estrutura do programa reconhecida pelo sintático:
 * declarações, bloco begin ... end e definições das funções.
 * Uma declaração de tipo e identificador termina em ';' ou contém um protótipo.
 * read recebe um identificador. write e return recebem uma expressão.
 * if e while usam uma condição da forma id operador_relacional expressão.
 */

// Prototipos
int match(int token_tag);
int program(void);
int func_code(void);
int declarations(type_symbol_table_variables*);
int statements(void);
int declaration(type_symbol_table_variables*);
int statement(void);

int B(void);
int boolOperator(int *);

int E();
int ER();
int T();
int TR();
int F();

#endif //_SYNT_H_