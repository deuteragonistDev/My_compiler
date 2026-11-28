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

// Prototipos
// NOVA ALTERACAO [A05] [R.1]: carrega um inteiro da memoria.
void gen_id(char *name);
// NOVA ALTERACAO [A01] [2.2, R.1]: guarda o resultado da expressao.
void gen_assign(char *name);
// NOVA ALTERACAO [ARGUMENTOS] [2.2, 2.5]: captura argumentos antes de atualizar os formais globais.
void gen_argumento(char *origem, int tipo, int tag);
void gen_parametro(char *nome, int tipo);
// NOVA ALTERACAO [A01] [R.1]: copia uma variavel ou literal do mesmo tipo.
void gen_copia(char *destino, char *origem, int tipo, int tag);
void genAdd();
void genSub();
void genMult();
void genDiv();
void genNum(char num_string[MAX_TOKEN]);
void gen_preambule(void);
void gen_data_section(void);
void gen_preambule_code(void);
void gen_epilog_code(void);
void gen_read(char *, int);
void gen_write(char *, int);
void gen_label_name(char *);
void gen_jal_label_name(char *);
void gen_jr_ra(void);
void gen_label(char *);
void gen_cond_jump(char *);
void gen_incond_jump(char *);
void gen_bool(int);
void gen_bool_label_name(char *);

#endif //_GEN_H_