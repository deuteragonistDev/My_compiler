/**
 * @file synt.c
 * @author Prof. Ivairton M. Santos - UFMT - Computacao
 * @brief Codificacao do modulo do analisador sintatico
 * @version 0.4
 * @date 2022-02-04
 * @note last modified 12.11.2026 by João Paulo
 */

// Inclusao do cabecalho
#include "synt.h"
#include "gen.h"
#include "struct_compiler.h"
#include "symbols.h"
#include <stdint.h>
// NOVA ALTERACAO [A01] [2.2]: valida o intervalo dos literais decimais.
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Variaveis globais
type_token *lookahead;
extern type_symbol_table_variables global_symbol_table_variables;
extern type_symbol_table_string symbol_table_string;
extern char output_file_name[MAX_CHAR];
extern FILE *output_file;

// @zago-jp diagnostica ERROR inclusive nas regras que escolhem pelo lookahead.
static int token_valido(void)
{
    // verifica se o lexico retornou um token de erro.
    // NOVA ALTERACAO [M03]: getToken diagnostica falhas de alocacao.
    if (!lookahead) return false;
    if (lookahead->tag == ERROR)
    {
        printf("[ERRO] Token lexico invalido: '%s'\n",
               lookahead->lexema);

        return false;
    }
    return true;
}

/**
 * @brief Verifica se o proximo caracter (a frente) na cadeia eh o esperado
 *
 * @param token_tag (int) codigo do token a ser verificado
 * @return int true/false
 */
int match(int token_tag)
{
    // @zago-jp so compara tokens validos.
    if (!token_valido())
        return false;

    if (lookahead->tag == token_tag)
    {
        // NOVA ALTERACAO [M03]: a TS copia nomes; nenhum valor aponta para o token.
        free(lookahead);
        lookahead = getToken(); // Pega o proximo token por meio do lexico
        // @zago-jp propaga imediatamente erro lexico ao avancar.
        return token_valido();
    }

    printf("[ERRO] Entrada processada: '%s' - tag esperada: '%d'\n",
           lookahead->lexema, token_tag);

    return false;
}

/**
 * @brief Regra de derivacao inicial
 */
int program(void)
{
    // @zago-jp verifica tambem o primeiro token da entrada.
    if (!token_valido())
        return false;

    gen_preambule(); // Temporariamente cria um preambulo adicional que permite o
                     // uso das funcoes scanf e printf

    // verifica se as declaracoes sao validas.
    if (!declarations())
        return false;

    gen_preambule_code(); // Chamada do gerador de codigo para escrita do
                          // cabecalho da secao de codigo

    // BEGIN obrigatorio.
    if (!match(BEGIN))
        return false;

    // verifica se os comandos sao validos.
    if (!statements())
        return false;

    // END obrigatorio.
    if (!match(END))
        return false;

    // #codigo das funções implementar tambem

    gen_epilog_code();

    // processa as funcoes ate o fim do arquivo.
    // Distingue o fim normal do arquivo de um erro de implementacao.
    while (lookahead->tag != ENDTOKEN)
    {
        if (!func_code())
            return false;
    }

    // NOVA ALTERACAO [A08] [2.6, 3.5]: rejeita destinos usados e nao definidos.
    extern type_symbol_table_func symbol_table_func;
    for (int i = 0; i < symbol_table_func.n_funcs; i++) {
        type_symbol_table_func_entry *f = &symbol_table_func.funcs[i];
        if (f->called && !f->implemented) {
            printf("[ERRO] Funcao chamada sem implementacao: %s\n", f->name);
            return false;
        }
    }
    gen_data_section(); // Chamada do gerador de codigo para declaracao de
                        // variaveis

    return true;
}

// NOVA ALTERACAO [A02, A08, M01] [3.2, 3.5]: confere cada parametro com a TSF global.
int func_code(void)
{
    int tipo = lookahead->tag;
    if (tipo != INT && tipo != FLOAT && tipo != STRING && tipo != CHAR) {
        printf("[ERRO] Tipo da funcao desconhecido.\n");
        return false;
    }
    if (!match(tipo)) return false;
    type_symbol_table_func_entry *f = sym_func_find(lookahead->lexema);
    if (!match(ID)) return false;
    if (!f || f->implemented || f->type != tipo) {
        printf("[ERRO] Funcao nao prototipada, duplicada ou com tipo divergente.\n");
        return false;
    }
    if (!match(OPEN_PAR)) return false;
    for (int i = 0; i < f->n_params; i++) {
        if (i && !match(COMMA)) return false;
        if (!match(f->params[i].type)) return false;
        if (strcmp(lookahead->lexema, f->params[i].name) != 0) {
            printf("[ERRO] Identificador de parametro divergente.\n");
            return false;
        }
        if (!match(ID)) return false;
    }
    if (!match(CLOSE_PAR) || !match(BEGIN)) return false;
    gen_label(f->label);
    if (!statements() || !match(END)) return false;
    gen_jr_ra();
    f->implemented = true;
    return true;
}

// NOVA ALTERACAO [HISTORICO]: anotacoes da implementacao anterior.
// @zago-jp interrompe a regra se o reconhecimento falhar.
// @zago-jp interrompe a regra se o reconhecimento falhar.
// @zago-jp interrompe a regra se o reconhecimento falhar.
// @zago-jp interrompe a regra se o reconhecimento falhar.
// @zago-jp interrompe a regra se o reconhecimento falhar.
// @zago-jp interrompe a regra se o reconhecimento falhar.
// @zago-jp interrompe a regra se o reconhecimento falhar.
// @zago-jp interrompe a regra se o reconhecimento falhar.
//ALGO QUE REPRESENTE O CODIGO ACHO QUE STATEMENTS
// @zago-jp interrompe a regra se o reconhecimento falhar.
// @zago-jp interrompe a regra se o reconhecimento falhar.
/**
 * @brief Regra de derivacao para declaracoes
 */
int declarations(void)
{
    // Laco para processamento continuo das declaracoes

    // o BEGIN indica o fim normal das declaracoes.
    while (lookahead->tag != BEGIN)
    {
        // @zago-jp diagnostica o delimitador inicial ausente.
        if (lookahead->tag == ENDTOKEN || lookahead->tag == END)
            return match(BEGIN);

        // propaga falhas nas declaracoes se hoveer
        if (!declaration())
            return false;
    }

    return true;
}

/**
 * @brief Regra de derivacao declaracao
 * @return int true/false
 */
int declaration(void)
{
    type_symbol_table_entry *search_symbol;
    type_symbol_table_func_entry *search_func_symbol;
    int ok2;
    char var_name[MAX_CHAR];
    int var_type;

    // Verifica o tipo da variavel
    var_type = lookahead->tag;
    if (var_type == INT || var_type == FLOAT || var_type == CHAR || var_type == STRING)
    {
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(var_type))
            return false;
        strcpy(var_name, lookahead->lexema);
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(ID)) // Verifica ID
            return false;

        // Declaracao de VARIAVEL
        if (lookahead->tag == SEMICOLON)
        {                                                                       // Verifica se eh declaracao de variavel
            search_symbol = sym_find(var_name, &global_symbol_table_variables); // Busca na TS de variaveis
            if (search_symbol != NULL || sym_func_find(var_name))
            {
                printf("[ERRO] Variavel '%s' ja declarada.\n", var_name);
                return false;
            }
            else
            {
                // @zago-jp propaga falha de insercao na tabela.
                if (sym_declare(var_name, var_type, 0, &global_symbol_table_variables) == NULL)
                    return false;
                ok2 = match(SEMICOLON); // Verifica se ; vem a seguir
                return ok2;
            }
        } // Declaracao de FUNCAO
        else if (lookahead->tag == OPEN_PAR)
        { // Verifica se eh declaracao de funcao
            search_func_symbol = sym_func_find(var_name);
            if (search_func_symbol != NULL || sym_find(var_name, &global_symbol_table_variables))
            {
                printf("[ERRO] Funcao '%s' ja declarada.\n", var_name);
                return false;
            }
            else
            {
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                if (!match(OPEN_PAR))
                    return false;
                // Constroi lista de parametros
                type_symbol_table_entry parameters[MAX_PARAMS];
                int n_params;
                n_params = 0;
                char p_name[MAX_CHAR];
                int p_type;

                while (lookahead->tag != CLOSE_PAR)
                {
                    // @zago-jp limita a lista antes de indexar parameters.
                    if (n_params >= MAX_PARAMS)
                    {
                        printf("[ERRO] Limite de parametros excedido.\n");
                        return false;
                    }
                    p_type = lookahead->tag;
                    if (p_type == INT || p_type == FLOAT || p_type == CHAR || p_type == STRING)
                    {
                        // @zago-jp interrompe a regra se o reconhecimento falhar.
                        if (!match(p_type))
                            return false;
                        strcpy(p_name, lookahead->lexema);
                        // @zago-jp interrompe a regra se o reconhecimento falhar.
                        if (!match(ID))
                            return false;
                        // NOVA ALTERACAO [A03] [1.11]: os parametros ocupam o escopo global.
                        if (!strcmp(var_name, p_name) || sym_find(p_name, &global_symbol_table_variables) || sym_func_find(p_name)) {
                            printf("[ERRO] Nome de parametro ja utilizado.\n");
                            return false;
                        }
                        parameters[n_params].type = p_type;
                        strcpy(parameters[n_params].name, p_name);
                        // @zago-jp propaga falha de insercao na tabela.
                        if (sym_declare(parameters[n_params].name, parameters[n_params].type, NULL, &global_symbol_table_variables) == NULL) // ADICIONAR PARAMETROS NA TS DE VARIAVEISs *stv)
                            return false;
                        n_params++;
                        // NOVA ALTERACAO [M01] [1.9]: exige separador entre parametros.
                        if (lookahead->tag != CLOSE_PAR)
                        {
                            // @zago-jp interrompe a regra se o reconhecimento falhar.
                            if (!match(COMMA))
                                return false;
                            if ((lookahead->tag != INT) && (lookahead->tag != FLOAT) && (lookahead->tag != CHAR) && (lookahead->tag != STRING))
                            {
                                printf("[ERRO] Erro na declaracao de parametro da funcao. Obrigatorio um tipo de dado apos a virgula.\n");
                                return false;
                            }
                        }
                    }
                    else
                    {
                        printf("[ERRO] Declaracao de parametro incorreta. Esperado um tipo de dado.\n");
                        return false;
                    }
                }

                // @zago-jp propaga falha de insercao na tabela.
                // NOVA ALTERACAO [M01] [1.9]: registra somente o prototipo completo.
                if (!match(CLOSE_PAR) || !match(SEMICOLON)) return false;
                if (sym_func_declare(var_name, var_type, parameters, n_params) == NULL)
                    return false;
                return true;
            }
        }
        else
        { // Caso contrario eh erro
            printf("[ERRO] Era esperado um ';' ou '(' para reconhecer declaracao de variavel, ou de funcao.\n");
            return false;
        }
    }
    else if (lookahead->tag == ENDTOKEN || lookahead->tag == BEGIN || lookahead->tag == END)
    { // o begin esta aqui pois depois que acaba as declarações o lookahead.tag é begin, então para não dar erro colocamos ele aqiu
        // Verifica se fim de arquivo
        return false;
    }
    else
    {
        printf("[ERRO] Tipo desconhecido: %d %s.\n", lookahead->tag, lookahead->lexema);
        return false;
    }
}

/**
 * @brief Regra de derivacao para comandos
 */
int statements(void)
{
    // while (statement()); // processa enquanto houver comandos

    // eND representa o fim normal dos comandos.
    while (lookahead->tag != END)
    {
        // EOF antes de END indica bloco incomplet
        if (lookahead->tag == ENDTOKEN)
        {
            printf("[ERRO] Esperado END antes do fim do arquivo.\n");
            return false;
        }

        //  propaga erros encontrados nos comandos.
        if (!statement())
            return false;
    }

    return true;
}

/**
 * @brief Regra de derivacao que processa os comandos
 *
 * @return int true/false
 */
int statement(void)
{
    char lexeme_of_id[MAX_CHAR];
    type_symbol_table_entry *search_symbol;
    type_symbol_table_string_entry *gen_string;
    int ok2, type;
    char string_value[MAX_CHAR];

    if (lookahead->tag == READ)
    {
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(READ))
            return false;
        strcpy(lexeme_of_id, lookahead->lexema);
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(ID))
            return false;
        search_symbol = sym_find(lexeme_of_id, &global_symbol_table_variables);
        if (search_symbol != NULL)
        {
            type = search_symbol->type;
            gen_read(lexeme_of_id, type);
            ok2 = match(SEMICOLON);
            return ok2;
        }
        else
        {
            printf("[ERRO] Simbolo desconhecido (Variavel nao declarada): %s\n", lexeme_of_id);
            return false;
        }
    }
    else if (lookahead->tag == WRITE)
    {
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(WRITE))
            return false;
        if (lookahead->tag == LIT_STRING)
        {
            strcpy(string_value, lookahead->lexema);
            // TODO: verificar se o valor da constante ja foi incluida na tabela de simbolos
            gen_string = sym_string_declare(string_value);
            // @zago-jp interrompe a regra se o reconhecimento falhar.
            if (!match(LIT_STRING))
                return false;
            // @zago-jp propaga falha da tabela ou do terminador antes da escrita.
            if (gen_string == NULL || !match(SEMICOLON))
                return false;
            strcpy(lexeme_of_id, gen_string->name);
            gen_write(lexeme_of_id, STRING);
            return true;
        }
        else if (lookahead->tag == ID)
        { // Verifica se uso de funcao ou variavel
            strcpy(lexeme_of_id, lookahead->lexema);
            // @zago-jp interrompe a regra se o reconhecimento falhar.
            if (!match(ID))
                return false;
            search_symbol = sym_find(lexeme_of_id, &global_symbol_table_variables);
            if (search_symbol != NULL)
            {
                type = search_symbol->type;
                gen_write(lexeme_of_id, type);
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                if (!match(SEMICOLON))
                    return false;
                return true;
            }
            else
            {
                printf("[ERRO] Simbolo desconhecido (Variavel nao declarada): %s\n", lexeme_of_id);
                return false;
            }
        }
    }
    else if (lookahead->tag == IF)
    {
        char label_else[MAX_CHAR];
        char label_end[MAX_CHAR];
        gen_label_name(label_else);
        gen_label_name(label_end);

        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(IF) || !match(OPEN_PAR))
            return false;
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!B()) // Expressao booleana
            return false;
        gen_cond_jump(label_else);
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(CLOSE_PAR))
            return false;

        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(BEGIN) || !statements() || !match(END))
            return false;

        gen_incond_jump(label_end);
        gen_label(label_else);

        // Verifica se ocorre um ELSE
        if (lookahead->tag == ELSE)
        {
            // @zago-jp interrompe a regra se o reconhecimento falhar.
            if (!match(ELSE) || !match(BEGIN))
                return false;
            // @zago-jp interrompe a regra se o reconhecimento falhar.
            if (!statements() || !match(END))
                return false;
        }
        gen_label(label_end);
        return true;
    }
    else if (lookahead->tag == WHILE)
    {
        char label_begin[MAX_CHAR];
        char label_end[MAX_CHAR];
        gen_label_name(label_begin);
        gen_label_name(label_end);

        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(WHILE) || !match(OPEN_PAR))
            return false;
        gen_label(label_begin);
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!B()) // Expressao booleana
            return false;
        gen_cond_jump(label_end);
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(CLOSE_PAR) || !match(BEGIN))
            return false;
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!statements() || !match(END))
            return false;
        gen_incond_jump(label_begin);
        gen_label(label_end);
        return true;
        // A partir daqui é minha implementação !
    }

    
    /**
    * @note : esta parte da função reconeche atribuição de valor para variaveis ja inclusas na tabela de simbolos
    */
    else if (lookahead->tag == ID)
    {
        char id_name[MAX_TOKSZ];
        // TODO:
        // Verifica se a variavel ID está na TS
        strcpy(id_name, lookahead->lexema);
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(ID))
            return false;
        if (lookahead->tag == ASSIGN)
        {

            search_symbol = sym_find(id_name, &global_symbol_table_variables);
            if (search_symbol != NULL)
            {
                // Se sim, confirma se o proximo token é ASSIGN

                // @zago-jp interrompe a regra se o reconhecimento falhar.
                if (!match(ASSIGN))
                    return false;
                type = search_symbol->type;
                // Se sim, verifica se o proximo token é INT, FLOAT, CHAR ou STRING
                // NOVA ALTERACAO [A01] [2.2, R.1]: verifica a expressao antes de armazenar.
                if (type == INT) {
                    if (!E() || !match(SEMICOLON))
                        return false;
                    gen_assign(id_name);
                    return true;
                }
                // NOVA ALTERACAO [HISTORICO]: anotacoes da implementacao anterior.
                //     Verifica se o tipo do token é compativel com o tipo da variavel na TS
                //     atribui o valor para a variavel na TS
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                // Se nao, gera erro e retorna falso
                // NOVA ALTERACAO [A01] [R.1]: valores tipados residem na memoria do programa.
                int tag = lookahead->tag;
                char origem[MAX_CHAR];
                strcpy(origem, lookahead->lexema);
                if (tag == ID) {
                    type_symbol_table_entry *v = sym_find(origem, &global_symbol_table_variables);
                    if (!v || v->type != type) {
                        printf("[ERRO] Tipo de variavel incompativel.\n");
                        return false;
                    }
                } else if (!((type == CHAR && tag == LIT_CHAR) || (type == STRING && tag == LIT_STRING)
                             || (type == FLOAT && tag == NUM_FLOAT && isdigit((unsigned char)origem[0])))) {
                    printf("[ERRO] Literal incompativel com o destino.\n");
                    return false;
                }
                if (!match(tag) || !match(SEMICOLON)) return false;
                if (tag == LIT_STRING) {
                    gen_string = sym_string_declare(origem);
                    if (!gen_string) return false;
                    gen_copia(id_name, gen_string->name, type, tag);
                } else gen_copia(id_name, origem, type, tag);
                return true;
                // NOVA ALTERACAO [HISTORICO]: anotacoes da implementacao anterior.
                //     Verifica se o tipo do token é compativel com o tipo da variavel na TS
                //     atribui o valor para a variavel na TS
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                // Se nao, gera erro e retorna falso
                //     atribui o valor para a variavel na TS
                // @zago-jp verifica a insercao antes de acessar o valor.
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                // se tudo deu certo, retorna verdadeiro
                // Se nao, gera erro e retorna falso
            }
            else
            {
                printf("[ERRO] VARIAVEL NÃO DECLARADA: %s\n", id_name);
                return false;
            }

            // ESTA SEÇÂO ESTA MOVIDA À GAMBIARRAS!! NADA AQUI DEVE SER MOVIDO UMA LINHA
            // este aqui deve ser o gosto de dev que pega sistema legado
        }
        else if (lookahead->tag == OPEN_PAR)
        {
            type_symbol_table_func_entry *function;
            function = sym_func_find(id_name);
            if (function != NULL)
            {
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                if (!match(OPEN_PAR))
                    return false;
                // Monta lista de parametros
                // NOVA ALTERACAO [A02, A09, M01] [2.4, 2.5]: valida tipos por posicao.
                int quantidade = 0;
                while (lookahead->tag != CLOSE_PAR) {
                    int tag = lookahead->tag;
                    int tipo = tag;
                    if (tag == ID) {
                        search_symbol = sym_find(lookahead->lexema, &global_symbol_table_variables);
                        tipo = search_symbol ? search_symbol->type : ERROR;
                    } else if (tag == NUM_INT) tipo = INT;
                    else if (tag == NUM_FLOAT) tipo = FLOAT;
                    else if (tag == OPEN_PAR) tipo = INT;
                    else if (tag == LIT_CHAR) tipo = CHAR;
                    else if (tag == LIT_STRING) tipo = STRING;
                    else {
                        printf("[ERRO] Esperado argumento ou ')' na chamada.\n");
                        return false;
                    }
                    if (quantidade >= function->n_params || tipo != function->params[quantidade].type) {
                        printf("[ERRO] TIPO DE ARGUMENTO INVALIDO ou argumento excedente.\n");
                        return false;
                    }
                    // NOVA ALTERACAO [ARGUMENTOS] [2.2, 2.5]: avalia antes de escrever nos formais.
                    if (tipo == INT) {
                        if (!E()) return false;
                    } else {
                        char origem[MAX_CHAR];
                        strcpy(origem, lookahead->lexema);
                        if (tag == NUM_FLOAT && !isdigit((unsigned char)origem[0])) {
                            printf("[ERRO] Literal real invalido.\n");
                            return false;
                        }
                        if (tag == LIT_STRING) {
                            gen_string = sym_string_declare(origem);
                            if (!gen_string) return false;
                            strcpy(origem, gen_string->name);
                        }
                        if (!match(tag)) return false;
                        gen_argumento(origem, tipo, tag);
                    }
                    quantidade++;
                    if (lookahead->tag != CLOSE_PAR) {
                        if (!match(COMMA)) return false;
                        if (lookahead->tag == CLOSE_PAR) {
                            printf("[ERRO] Argumento ausente apos virgula.\n");
                            return false;
                        }
                    }
                }
                if (quantidade != function->n_params) {
                    printf("[ERRO] Numero de argumentos incorreto.\n");
                    return false;
                }
                if (!match(CLOSE_PAR) || !match(SEMICOLON)) return false;
                // NOVA ALTERACAO [ARGUMENTOS] [2.5]: preserva valores inclusive em chamadas f(y,x).
                for (int i = quantidade - 1; i >= 0; i--)
                    gen_parametro(function->params[i].name, function->params[i].type);
                function->called = true;
                // NOVA ALTERACAO [HISTORICO]: anotacoes da implementacao anterior.
                // @zago-jp rejeita tokens inesperados antes de indexar o argumentp
                // para facilitar a comparação depois
                // para facilitar a comparação depois
                // @zago-jp propaga falha de insercao na tabela.
                // declara a string na tabela de strings e gera o codigo
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                gen_jal_label_name(function->label); // chama a geração de codigo jal para a função chamada
                return true;
                // TODO: Verifica se lista de parametros eh compativel com declaracao
            }
            else
            {
                printf("[ERRO] Tentativa de chamada de funcao nao declarada,\n");
                return false;
            }
        }
        //     Gera codigo de atribuicao
    }
    else if ((lookahead->tag == ENDTOKEN) || (lookahead->tag == END))
    {
        return false;
    }
    else
    {
        printf("[ERRO] Comando desconhecido.\nTag=%d; Lexema=%s\n", lookahead->tag,
               lookahead->lexema);
        return false;
    }
    // @zago-jp WRITE sem operando ou ID sem atribuicao/chamada.
    printf("[ERRO] Comando incompleto junto a '%s'.\n", lookahead->lexema);
    return false;
}

/**
 * @brief Regra de derivação que analiza expressoes booleanas
 *        no padrao 'id op_rel expr'
 *
 */
// NOVA ALTERACAO [A05] [R.1]: B e F usam a mesma verificacao de tipo e declaracao.
static int operando_inteiro(void)
{
    type_symbol_table_entry *simbolo = sym_find(lookahead->lexema, &global_symbol_table_variables);
    if (!simbolo || simbolo->type != INT) {
        printf("[ERRO] Esperada variavel inteira declarada: %s\n", lookahead->lexema);
        return false;
    }
    if (!match(ID))
        return false;
    gen_id(simbolo->name);
    return true;
}

int B()
{
    int operator;
    // @zago-jp interrompe a regra se o reconhecimento falhar.
    if (!operando_inteiro())
        return false;
    // gen_id(lexema_of_id);
    if (boolOperator(&operator))
    {
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!E())
            return false;
        gen_bool(operator);
        return true;
    }
    else
    {
        return false;
    }
}

int boolOperator(int *operator)
{
    int lookahead_tag;
    lookahead_tag = lookahead->tag;
    *operator = -1;

    if (lookahead_tag == EQUAL ||
        lookahead_tag == NE ||
        lookahead_tag == LT ||
        lookahead_tag == GT ||
        lookahead_tag == LE ||
        lookahead_tag == GE)
    {
        *operator = lookahead_tag;
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(lookahead_tag))
            return false;
        return true;
    }
    else
    {
        printf("[ERRO] Operador relacional experado.\n");
        return false;
    }
}

//------
/* Funções que representam a gramatica que reconhece expressoes aritmeticas */
/* Elaborada nas primeiras aulas */
int E()
{
    // NOVA ALTERACAO [A04] [2.6]: curto-circuito sem temporarios indefinidos.
    return T() && ER();
}

int ER()
{
    if (lookahead->tag == '+')
    {
        // @zago-jpinterrompe a regra se o reconhecimento falhar.
        if (!match('+'))
            return false;
        // @zago-jp exige o operando antes de emitir a operacao.
        if (!T())
            return false;
        genAdd();
        return ER();
    }
    else if (lookahead->tag == '-')
    {
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match('-'))
            return false;
        // @zago-jp exige o operando antes de emitir a operacao.
        if (!T())
            return false;
        genSub();
        return ER();
        // } else if (lookahead -> tag == ')') {
        //     return true;
        // } else if (lookahead -> tag == ENDTOKEN) {
        //     return true;
        // } else if (lookahead -> tag == '*') {
        //     return true;
        // } else if (lookahead -> tag == '/') {
        //     return true;
        // OU PODEMOS FAZER EM UM UNICO ELSE IF.
    }
    else if (lookahead->tag == COMMA || lookahead->tag == SEMICOLON || lookahead->tag == ')' || lookahead->tag == '*' || lookahead->tag == '/' || lookahead->tag == ENDTOKEN)
    {
        return true;
    }
    else
    {
        // @zago-jp informa o ponto de falha da expressao.
        printf("[ERRO] Expressao invalida junto a '%s'.\n", lookahead->lexema);
        return false;
    }
}

int T()
{
    // NOVA ALTERACAO [A04] [2.6]: curto-circuito sem temporarios indefinidos.
    return F() && TR();
}

int TR()
{
    if (lookahead->tag == '*')
    {
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match('*'))
            return false;
        // @zago-jp exige o operando antes de emitir a operacao.
        if (!F())
            return false;
        genMult();
        return TR();
    }
    else if (lookahead->tag == '/')
    {
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match('/'))
            return false;
        // @zago-jp exige o operando antes de emitir a operacao.
        if (!F())
            return false;
        genDiv();
        return TR();
    }
    // NOVA ALTERACAO [A01] [2.2]: o chamador consome o delimitador da expressao.
    else if (lookahead->tag == ')' || lookahead->tag == SEMICOLON || lookahead->tag == COMMA)
    {
        return true;
    }
    else if (lookahead->tag == ENDTOKEN)
    { // EOF
        return true;
    }
    else if (lookahead->tag == '+')
    {
        return true;
    }
    else if (lookahead->tag == '-')
    {
        return true;
    }
    else
    {
        //@zago-jp  informa o ponto de falha 
        printf("[ERRO] Expressao invalida junto a '%s'.\n", lookahead->lexema);
        return false;
    }
}

int F()
{
    if (lookahead->tag == '(')
    {
        // NOVA ALTERACAO [A04] [2.6]: propaga a falha por curto-circuito.
        // @zago-jpinterrompe a regra se falhar,
        if (!match('('))
            return false;
        return E() && match(')');
    }
    // NOVA ALTERACAO [A05] [R.1]: fatores aceitam variaveis inteiras e numeros inteiros.
    else if (lookahead->tag == ID)
        return operando_inteiro();
    else if (lookahead->tag == NUM_INT)
    {
        int b1, num = lookahead->tag; // num é uma gambiarra pois serve para aceitar tanto float quanto int, assim ele só pula o numero
        char lexema[MAX_TOKEN];
        strcpy(lexema, lookahead->lexema);
        // NOVA ALTERACAO [A01] [2.2]: rejeita overflow e tokens numericos sem digitos.
        char *fim;
        errno = 0;
        strtoll(lexema, &fim, 10);
        if (errno == ERANGE || fim == lexema || *fim != '\0') {
            printf("[ERRO] Literal inteiro invalido: %s\n", lexema);
            return false;
        }
        b1 = match(num); // utiliza-se da gambiarra aqui.
        // @zago-jp evita emitir codigo depois de uma falha lexica.
        if (!b1)
            return false;
        genNum(lexema);
        return b1;
    }
    else
    {
        // @zago-jp: informa o ponto de falha da expressa
        printf("[ERRO] Expressao invalida junto a '%s'.\n", lookahead->lexema);
        return false;
    }
}
/*fim da importação */
//------

//--------------------- MAIN -----------------------

/**
 * @brief Funcao principal (main) do compilador
 *
 * @return int
 */
int main(int argc, char *argv[])
{
    int sucess;

    // Inicializa a tabela de simbolo global
    initSymbolTableVariables(&global_symbol_table_variables);
    initSymbolTableString();
    initSymbolTableFunc();

    // Verifica a passagem de parametro
    if (argc != 2)
    {
        printf("[ERRO]\n\tÉ necessário informar um arquivo de entrada (código) "
               "como parâmetro.\n\n");

        exit(EXIT_FAILURE);
    }

    // protege o buffer do nome do arquivo.
    int tamanho = snprintf(
        output_file_name,
        MAX_CHAR,
        "%s.asm",
        argv[1]
    );

    if (tamanho < 0 || tamanho >= MAX_CHAR)
    {
        printf("[ERRO] Nome do arquivo de saida muito grande.\n");
        return EXIT_FAILURE;
    }

    initLex(argv[1]);       // Carrega codigo
    lookahead = getToken(); // Inicializacao do lookahead

    output_file = fopen(output_file_name, "w+");

    // verifica se o arquivo foi aberto.
    if (output_file == NULL)
    {
        // NOVA ALTERACAO [M03]: libera os recursos mesmo na falha de abertura.
        free(lookahead);
        fecharLex();
        printf("[ERRO] Nao foi possivel criar o arquivo Assembly.\n");
        return EXIT_FAILURE;
    }

    sucess = program(); // Chamada da derivacao/funcao inicial da gramatica

    // NOVA ALTERACAO [M03]: libera o ultimo token no sucesso ou no primeiro erro.
    free(lookahead);
    lookahead = NULL;
    fecharLex();

    // verifica erros de escrita e fecha o arquivo.
    // @zago-jp: preserva o erro de escrita e verifica a descarga no fechamento.
    int erro_escrita = ferror(output_file);
    if (fclose(output_file) == EOF || erro_escrita)
    {
        printf("[ERRO] Falha na escrita do arquivo Assembly.\n");
        sucess = false;
    }

    // interrompe a compilacao em caso de erro.
    if (sucess != true)
    {
        printf("\t[ERRO] FALHA NA COMPILACAO DO PROGRAMA\n\n");

        // Remove o Assembly incompleto.
        if (remove(output_file_name) != 0)
            printf("[ERRO] Nao foi possivel remover o Assembly.\n");

        return EXIT_FAILURE;
    }
    else
    {
        printSTString();
        printSTVariables(&global_symbol_table_variables);
        printSTFunc();
    }

    // indica compilacao bem-sucedida.
    return EXIT_SUCCESS;
}