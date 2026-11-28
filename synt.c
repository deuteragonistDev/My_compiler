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

    gen_data_section(); // Chamada do gerador de codigo para declaracao de
                        // variaveis

    return true;
}

int func_code(void){
    int func_type, n_param = 0, type_param;
    char func_name[MAX_CHAR];
    type_symbol_table_func_entry *search_func_symbol;

    func_type = lookahead->tag;
    if (func_type == INT || func_type == FLOAT || func_type == CHAR || func_type == STRING){
        // @zago-jp interrompe a regra se o reconhecimento falhar.
        if (!match(func_type))
            return false;
        if(lookahead->tag == ID){
            strcpy(func_name, lookahead->lexema); 
            search_func_symbol = sym_func_find(func_name);
            if (search_func_symbol != NULL){
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                if (!match(ID))
                    return false;
                if(lookahead->tag == OPEN_PAR){
                    // @zago-jp interrompe a regra se o reconhecimento falhar.
                    if (!match(OPEN_PAR))
                        return false;
                    while(lookahead->tag != CLOSE_PAR){
                        type_param = lookahead->tag;
                        if (type_param != INT && type_param != FLOAT && type_param != CHAR && type_param != STRING){
                                printf("[ERRO] TIPO DE VARIAVEL NA TS DECLARADA DESCONHECIDA.\n");
                                return false;
                        }else{

                            // @zago-jp interrompe a regra se o reconhecimento falhar.
                            if (!match(type_param))
                                return false;
                            if(lookahead->tag == ID){
                                type_symbol_table_entry *search_symbol = sym_find(lookahead->lexema, &global_symbol_table_variables);
                                if (search_symbol != NULL){
                                    if(search_symbol->type == type_param){
                                        // @zago-jp interrompe a regra se o reconhecimento falhar.
                                        if (!match(ID))
                                            return false;
                                        if(lookahead->tag == COMMA){
                                            // @zago-jp interrompe a regra se o reconhecimento falhar.
                                            if (!match(COMMA))
                                                return false;
                                        }else if (lookahead->tag != CLOSE_PAR){     
                                            printf("[ERRO] lexema processado: '%s', tag processada '%d'\n", lookahead->lexema, lookahead->tag);
                                            return false;   
                                        }
                                    }else{
                                        printf("[ERRO] Tipo de parametro não coincide com o prototipo.");
                                        return false;
                                    }
                                }else{
                                    printf("[ERRO] Variavel '%s' do parametro da funçao '%s' não existe! Não esqueça de declara-la!\n",lookahead->lexema, func_name);
                                    return false;
                                }
                            }else{
                                printf("[ERRO] Esperado um ID para o tipo de parametro '%d' na funçao '%s' ",type_param, func_name);
                                return false;
                            }
                        }
                        n_param++;
                        if(n_param > search_func_symbol->n_params){
                            printf("[ERRO] Quantidade de parametros não coincide. Esperado '%d', processado'%d'\n",search_func_symbol->n_params, n_param);
                            return false;
                        }    
                    }
                    if(n_param != search_func_symbol->n_params){
                        printf("[ERRO] Quantidade de parametros não coincide. Esperado '%d', processado'%d'\n",search_func_symbol->n_params, n_param);
                        return false;
                    }
                    // @zago-jp interrompe a regra se o reconhecimento falhar.
                    if (!match(CLOSE_PAR))
                        return false;
                    // @zago-jp interrompe a regra se o reconhecimento falhar.
                    if (!match(BEGIN))
                        return false;
                    gen_label(search_func_symbol->label);
                    //ALGO QUE REPRESENTE O CODIGO ACHO QUE STATEMENTS
                    // @zago-jp interrompe a regra se o reconhecimento falhar.
                    if (!statements())
                        return false;

                    // @zago-jp interrompe a regra se o reconhecimento falhar.
                    if (!match(END))
                        return false;

                    gen_jr_ra();
                    return true;
                }else{
                    printf("[ERRO] Esperado abre chaves \"(\"\n");
                    return false;
                }
            }else{
                printf("[ERRO] Declaraçâo de funçao nao prototipada\n");
                return false;
            }

        }else{
            printf("[ERRO] Esperado o nome da função");
            return false;
        }
    }else if (lookahead->tag == ENDTOKEN) { 
        return false; 
    }else{
        printf("[ERRO] Tipo da função não existente\n");
        return false;
    }
}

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
            if (search_symbol != NULL)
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
            if (search_func_symbol != NULL)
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
                        parameters[n_params].type = p_type;
                        strcpy(parameters[n_params].name, p_name);
                        // @zago-jp propaga falha de insercao na tabela.
                        if (sym_declare(parameters[n_params].name, parameters[n_params].type, NULL, &global_symbol_table_variables) == NULL) // ADICIONAR PARAMETROS NA TS DE VARIAVEISs *stv)
                            return false;
                        n_params++;
                        if (lookahead->tag == COMMA)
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
                if (sym_func_declare(var_name, var_type, parameters, n_params) == NULL)
                    return false;
                ok2 = match(CLOSE_PAR) && match(SEMICOLON);
                return ok2;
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
        if (lookahead->tag == STRING)
        {
            strcpy(string_value, lookahead->lexema);
            // TODO: verificar se o valor da constante ja foi incluida na tabela de simbolos
            gen_string = sym_string_declare(string_value);
            // @zago-jp interrompe a regra se o reconhecimento falhar.
            if (!match(STRING))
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
                else if (lookahead->tag == NUM_FLOAT)
                {
                    //     Verifica se o tipo do token é compativel com o tipo da variavel na TS
                    if (type == FLOAT)
                    {
                        //     atribui o valor para a variavel na TS
                        search_symbol->value = lookahead->lexema;
                        // @zago-jp interrompe a regra se o reconhecimento falhar.
                        if (!match(NUM_FLOAT))
                            return false;
                        ok2 = match(SEMICOLON);
                    }
                    else
                    {
                        // Se nao, gera erro e retorna falso
                        printf("[ERRO] TIPO %d NAO COINCIDE COM A VARIAVEL NA TS: Esperado %d\n", lookahead->tag, type);
                        return false;
                    }
                    return ok2;
                }
                else if (lookahead->tag == STRING || lookahead->tag == CHAR)
                {
                    if (lookahead->tag == type)
                    {
                        //     atribui o valor para a variavel na TS
                        strcpy(string_value, lookahead->lexema);
                        gen_string = sym_string_declare(string_value);
                        // @zago-jp verifica a insercao antes de acessar o valor.
                        if (gen_string == NULL)
                            return false;
                        search_symbol->value = gen_string->value;
                        // @zago-jp interrompe a regra se o reconhecimento falhar.
                        if (!match(type))
                            return false;
                        ok2 = match(SEMICOLON);
                        // se tudo deu certo, retorna verdadeiro
                    }
                    else
                    {
                        // Se nao, gera erro e retorna falso
                        printf("[ERRO] TIPO %d NAO COINCIDE COM A VARIAVEL NA TS: Esperado %d\n", lookahead->tag, type);
                        return false;
                    }
                    return ok2;
                }
                else
                {
                    printf("[ERRO] TIPO DE VARIAVEL NÃO RECONHECIDA PELO COMPILADOR\n");
                    return false;
                }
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
                type_token params[MAX_PARAMS];
                int cont_params;
                cont_params = 0;

                while (lookahead->tag != CLOSE_PAR)
                {
                    // @zago-jp rejeita tokens inesperados antes de indexar o argumentp
                    if (lookahead->tag != ID && lookahead->tag != NUM_INT && lookahead->tag != NUM_FLOAT &&
                        lookahead->tag != CHAR && lookahead->tag != STRING)
                    {
                        printf("[ERRO] Esperado argumento ou ')' na chamada.\n");
                        return false;
                    }
                    if (cont_params >= function->n_params)
                    {
                        printf("A função espera %d argumentos mas esta recebendo mais do que o esperado.\n ", function->n_params);
                        return false;
                    }
                    if (lookahead->tag == ID)
                    {
                        type_symbol_table_entry *search_symbol = sym_find(lookahead->lexema, &global_symbol_table_variables);
                        if (search_symbol != NULL)
                        {
                            if (search_symbol->type != INT && search_symbol->type != FLOAT && search_symbol->type != CHAR && search_symbol->type != STRING)
                            {
                                printf("[ERRO] TIPO DE VARIAVEL NA TS DECLARADA DESCONHECIDA.\n");
                                return false;
                            }
                            params[cont_params].tag = search_symbol->type;
                            if (search_symbol->type == CHAR || search_symbol->type == STRING)
                            {
                                strcpy(params[cont_params].lexema, lookahead->lexema);
                            }
                            else if (search_symbol->type == INT)
                            {
                                if (search_symbol->value != NULL && search_symbol->value != 0)
                                {
                                    params[cont_params].value = atoi(search_symbol->value);
                                }
                                else
                                    params[cont_params].value = 0;
                            }
                            else
                            {
                                if (search_symbol->value != NULL && search_symbol->value != 0)
                                {
                                    params[cont_params].value = atof(search_symbol->value);
                                }
                                else
                                    params[cont_params].value = 0;
                            }
                            cont_params++;
                        }
                        else
                        {
                            printf("[ERRO] VARIAVEL '%s', Não declarada na TS\n", lookahead->lexema);
                            return false;
                        }
                    }
                    else if (lookahead->tag == NUM_INT)
                    {
                        params[cont_params].tag = INT; // para facilitar a comparação depois
                        params[cont_params].value = atoi(lookahead->lexema);
                        cont_params++;
                    }
                    else if (lookahead->tag == NUM_FLOAT)
                    {
                        params[cont_params].tag = FLOAT; // para facilitar a comparação depois
                        params[cont_params].value = atof(lookahead->lexema);
                        cont_params++;
                    }
                    else if (lookahead->tag == CHAR || lookahead->tag == STRING)
                    {
                        params[cont_params].tag = lookahead->tag;
                        // @zago-jp propaga falha de insercao na tabela.
                        if (sym_string_declare(lookahead->lexema) == NULL) // declara a string na tabela de strings e gera o codigo
                            return false;
                        strcpy(params[cont_params].lexema, lookahead->lexema);
                        cont_params++;
                    }
                    // @zago-jp interrompe a regra se o reconhecimento falhar.
                    if (!match(lookahead->tag))
                        return false;
                    if (params[(cont_params - 1)].tag != function->params[(cont_params - 1)].type)
                    {
                        printf("[ERRO] TIPO DE ARGUMENTO INVALIDO PARA FUNÇÂO DECLARADA. ESPERADO: %d, PROCESSADO: %d\n", function->params[(cont_params - 1)].type, params[(cont_params - 1)].tag);
                        return false;
                    }
                    if (lookahead->tag == COMMA)
                    {
                        // @zago-jp interrompe a regra se o reconhecimento falhar.
                        if (!match(COMMA))
                            return false;
                    }
                }
                if (cont_params != function->n_params)
                {
                    printf("Quantidade de Parametros/argumentos incorreto. Esperado: %d, Processado: %d\n", function->n_params, cont_params);
                    return false;
                }
                // @zago-jp interrompe a regra se o reconhecimento falhar.
                if (!match(CLOSE_PAR) || !match(SEMICOLON))
                    return false;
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
    int b1, b2;
    b1 = T();
    if (b1)
        b2 = ER();
    return b1 && b2;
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
    else if (lookahead->tag == SEMICOLON || lookahead->tag == ')' || lookahead->tag == '*' || lookahead->tag == '/' || lookahead->tag == ENDTOKEN)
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
    int b1, b2;
    b1 = F();
    if (b1)
        b2 = TR();
    return b1 && b2;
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
    else if (lookahead->tag == ')' || lookahead->tag == SEMICOLON)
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
        int b1, b2;
        // @zago-jpinterrompe a regra se falhar,
        if (!match('('))
            return false;
        b1 = E();
        if (b1)
            b2 = match(')');
        return b1 && b2;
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
        printf("[ERRO] Nao foi possivel criar o arquivo Assembly.\n");
        return EXIT_FAILURE;
    }

    sucess = program(); // Chamada da derivacao/funcao inicial da gramatica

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