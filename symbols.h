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
#include <limits.h>

#include "struct_compiler.h"

#define MAX_SYMBOLS 4096
#define MAX_CHAR 32
#define MAX_PARAMS 8
#define MAX_FUNCS 64
#define MAX_STRINGSZ 512
#define MAX_STRINGS 64
#define MAX_TOKSZ 256

// NOVA ALTERACAO [P2-R1.2]: o layout da pilha sera definido pelo backend.
#define OFFSET_INDEFINIDO INT_MIN
typedef enum { STORAGE_GLOBAL, STORAGE_PARAM, STORAGE_LOCAL } type_storage_class;

// Entrada da tabela de simbolos de variaveis
struct st_symbol_table_entry
{
  int type;
  char name[MAX_TOKSZ];
  // NOVA ALTERACAO [M03]: referencia emprestada da API; o parser fornece NULL.
  void *value;
  // NOVA ALTERACAO [P2-R1.2]: metadados do simbolo durante a compilacao.
  type_storage_class storage;
  int offset;
  // int addr;
};
typedef struct st_symbol_table_entry type_symbol_table_entry;

// Tabela de simbolos de variaveis
struct st_symbol_table_variables
{
  type_symbol_table_entry variable[MAX_SYMBOLS];
  int n_variables;
  // NOVA ALTERACAO [P2-R1.1]: distingue o escopo da tabela de variaveis.
  int is_local;
  struct st_symbol_table_variables *next;
};
typedef struct st_symbol_table_variables type_symbol_table_variables;

// Entrada da tabela de simbolos de strings
struct st_sym_string_entry
{
  char name[MAX_TOKSZ];
  char value[MAX_STRINGSZ];
};
typedef struct st_sym_string_entry type_symbol_table_string_entry;

// tabela de simbolos de strings
struct st_symbol_table_strings
{
  // NOVA ALTERACAO [A09]: usa a capacidade efetiva de constantes.
  type_symbol_table_string_entry string[MAX_STRINGS];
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
  int n_params;
  // NOVA ALTERACAO [A08] [3.2]: permite resolver chamadas ao final do programa.
  int called, implemented;
  // NOVA ALTERACAO [P2-R1.1]: a TSF e proprietaria da TSL opcional.
  type_symbol_table_variables *tsl;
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
type_symbol_table_func_entry *sym_func_declare(char *name, int type, type_symbol_table_entry params[MAX_PARAMS], int n_params);

void initSymbolTableVariables(type_symbol_table_variables *stv);
void initSymbolTableString();
void initSymbolTableFunc();
// NOVA ALTERACAO [P2-R1.1]: cria uma TSL com os formais, ou devolve a ja criada.
type_symbol_table_variables *sym_local_create(type_symbol_table_func_entry *func);
void sym_local_destroy(type_symbol_table_func_entry *func);
// NOVA ALTERACAO [P2-R1.3]: com funcao nula ou sem TSL, consulta apenas a TSG.
type_symbol_table_entry *sym_resolve(char *name, type_symbol_table_func_entry *func);
// Funcoes destinadas a DEBUG
void printSTVariables(type_symbol_table_variables *stv);
void printSTString();
void printSTFunc();

/* Preparo para tratamento de funcoes
type_symbol_function *sym_func_declare(char *name,char type, type_symbol_table_entry params[MAX_PARAMS], int n_params);
type_symbol_table_entry params[MAX_PARAMS], int nparams);
*/

#endif //_SYMBOLS_H_
