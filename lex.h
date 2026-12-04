/**
 * @file lex.h
 * @author Prof. Ivairton M. Santos
 * @brief Modulo do analisador lexico
 * @version 0.3
 * @date 2021-12-09
 *
 */

#ifndef _LEX_H_
#define _LEX_H_

#include "struct_compiler.h"

// Prototipos
void initLex(char *);
type_token *getToken();

#endif //_LEX_H_