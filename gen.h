/**
 * @file gen.h
 * @author Ivairton M. Santos - UFMT - Computacao
 * @brief Modulo do gerador de codigo
 * @version 0.3
 * @date 2022-02-04
 * @note last modified 13.11.2026 by deuteragonistDEV
 */
#ifndef _GEN_H_
#define _GEN_H_

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "struct_compiler.h"
#include "symbols.h"

/* Todo escalar ocupa uma palavra de avaliação. Strings são copiadas por valor. */
/* Consome dois operandos de mesmo tipo numérico e empilha o resultado. */
void gen_arithmetic(int oper, int type);
void gen_number(const char *text, int type);
void gen_char(unsigned char value);
void gen_string(const char *label);
/* Carga empilha e armazenamento consome um valor do tipo de symbol.
 * O sintático entrega o símbolo resolvido: offset zero indica global; outro valor
 * é deslocamento relativo ao quadro da função, calculado por gen_frame_offset. */
void gen_load(const type_symbol_table_entry *symbol, int offset);
void gen_store(const type_symbol_table_entry *symbol, int offset);
void gen_preambule(void);
void gen_data_section(void);
void gen_preambule_code(void);
void gen_epilog_code(void);
/* Leitura grava no endereço indicado; escrita consome um valor empilhado do tipo informado. */
void gen_read(const char *name, int type, int offset);
void gen_write(int type);
void gen_label_name(char *);
/* A tabela deve conter parâmetros antes dos locais. Retorna o deslocamento
 * do índice no quadro; o prólogo reserva os locais descritos pela mesma tabela. */
int gen_frame_offset(const type_symbol_table_variables *table, int index, int n_params);
/* Retorna os bytes entre o $fp da função e o $sp na entrada. */
int gen_func_prologue(const type_symbol_table_variables *table, int n_params);
/* Preparar deve preceder a avaliação dos argumentos. gen_call consome os
 * argumentos e preserva o retorno apenas se use_result for verdadeiro. gen_return
 * entrega o valor da expressão ao chamador; gen_jr_ra emite o epílogo comum. */
void gen_prepare_call(int type);
void gen_call(const type_symbol_table_func_entry *function, int use_result);
void gen_return(const type_symbol_table_func_entry *function);
void gen_return_int_sum(int left_offset, int right_offset);
void gen_jr_ra(int frame_bytes);
void gen_label(char *);
void gen_cond_jump(char *);
void gen_incond_jump(char *);
/* Consome dois valores compatíveis e empilha um booleano inteiro para os saltos. */
void gen_bool(int oper, int type);

#endif //_GEN_H_
