/**
* @file symbols.h
* @author Prof. Ivairton M. Santos - UFMT - Computacao
* @brief Modulo do gerador da tabela de simbolos
* @version 0.1
* @date 2022-02-04
* @note last modified 12.11.2026 by deuteragonistDev 
*/

#ifndef _SYMBOLS_H_
#define _SYMBOLS_H_

#include <stdio.h>
#include <string.h>

#include "struct_compiler.h"

#define MAX_SYMBOLS 4096
#define MAX_CHAR 32
#define MAX_PARAMS 8
#define MAX_FUNCS 64
#define MAX_STRINGS 64
#define MAX_TOKSZ 256

// Entrada da tabela de simbolos de variaveis
struct st_symbol_table_entry
{
	int type;
	char name[MAX_TOKSZ];
	void *value;
	// int addr;
};
typedef struct st_symbol_table_entry type_symbol_table_entry;

// Tabela de simbolos de variaveis
struct st_symbol_table_variables
{
	type_symbol_table_entry variable[MAX_SYMBOLS];
	int n_variables;
	struct st_symbol_table_variables *next;
};
typedef struct st_symbol_table_variables type_symbol_table_variables;

// Entrada da tabela de simbolos de strings
/* Preserva o lexema com aspas; gen_data_section as remove ao emitir os bytes.
 * A capacidade vem de struct_compiler.h, também usado pelo léxico e runtime. */
struct st_sym_string_entry
{
	char name[MAX_TOKSZ];
	char value[MAX_STRINGSZ + 2]; /* Preserva as aspas do lexema. */
};
typedef struct st_sym_string_entry type_symbol_table_string_entry;

// tabela de simbolos de strings
struct st_symbol_table_strings
{
	type_symbol_table_string_entry string[MAX_SYMBOLS];
	int n_strings;
};
typedef struct st_symbol_table_strings type_symbol_table_string;

// Entrada da tabela de simbolos para funcoes
struct st_symbol_func_entry
{
	int type;
	char name[MAX_TOKSZ];
	char label[MAX_CHAR]; // 12.11.2026 -> incluir para o codigo gerado 
	type_symbol_table_entry params[MAX_PARAMS];
	type_symbol_table_variables *table_symbols_local; // tabela de simbolos local para seu propio contexto
	int n_params;
};
typedef struct st_symbol_func_entry type_symbol_table_func_entry;

// Tabela de simbolos de funcoes
struct st_symbol_func
{
	type_symbol_table_func_entry funcs[MAX_FUNCS];
	int n_funcs;
};
typedef struct st_symbol_func type_symbol_table_func;

// Prototipos
type_symbol_table_entry *sym_find(char *s, type_symbol_table_variables *stv);
type_symbol_table_entry *sym_declare(char *name, int type, void *value, // ou int addr,
	type_symbol_table_variables *stv);
	type_symbol_table_string_entry *sym_string_find(char *s);
	type_symbol_table_string_entry *sym_string_declare(char *s);
	
	// implementar e verificar se esta correto.
	// Manipulacao da TS de funcoes
	type_symbol_table_func_entry *sym_func_find(char *f_name);
	/* Registra assinatura única e devolve a entrada, ou NULL em erro. A TSL começa
	 * nula e é publicada por func_code após validar a definição. Os valores de cada
	 * execução ficam no quadro de pilha; esta tabela descreve os símbolos. */
	type_symbol_table_func_entry *sym_func_declare(char *name, int type, type_symbol_table_entry params[MAX_PARAMS], int n_params);
	
	void initSymbolTableVariables(type_symbol_table_variables *stv);
	void initSymbolTableString();
	void initSymbolTableFunc();
	// Funcoes destinadas a DEBUG
	void printSTVariables(type_symbol_table_variables *stv);
	void printSTString();
	void printSTFunc();
	
	/* Preparo para tratamento de funcoes
	type_symbol_function *sym_func_declare(char *name,char type, type_symbol_table_entry params[MAX_PARAMS], int n_params);
	type_symbol_table_entry params[MAX_PARAMS], int nparams);
	*/
	
	#endif //_SYMBOLS_H_