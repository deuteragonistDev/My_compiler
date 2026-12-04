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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Variaveis globais
type_token *lookahead;
extern type_symbol_table_variables global_symbol_table_variables;
extern type_symbol_table_string symbol_table_string;
/* program consulta a TSF inteira ao final para detectar protótipos sem corpo,
 * além da busca individual da main exigida na Parte 2 do Enunciado. */
extern type_symbol_table_func symbol_table_func;
extern char output_file_name[MAX_CHAR];
extern FILE *output_file;

// Ponteiro estatico para a Tabela de Simbolos Local (TSL) da funcao cujo corpo
// esta sendo analisado no momento. Fora de funcoes (bloco principal), vale NULL.
// Eh ativado por func_code() ao entrar no corpo e restaurado ao sair, permitindo
// que statement() e F() busquem primeiro no escopo local e depois na TSG.
static type_symbol_table_variables *active_local_table = NULL;

/* Contexto semântico do corpo atual e resultado das produções recursivas. */
static type_symbol_table_func_entry *active_function;
static char *return_label;
static int expression_type;
static int always_returns;
/* Até três tokens após o primeiro operando de um return, consumidos por match. */
static type_token *return_tokens[3];
static int return_token_count;

/**
 * @brief Verifica se o proximo caracter (a frente) na cadeia eh o esperado
 *
 * @param token_tag (int) codigo do token a ser verificado
 * @return int true/false
 */
int match(int token_tag)
{
	if (lookahead->tag == token_tag)
	{
		/* O token consumido pertence ao sintático e não será reutilizado. Liberá-lo
		 * antes do próximo getToken evita acumular alocações durante a análise. */
		free(lookahead);
		if (return_token_count > 0)
		{
			lookahead = return_tokens[0];
			for (int i = 1; i < return_token_count; i++)
				return_tokens[i - 1] = return_tokens[i];
			return_token_count--;
		}
		else
			lookahead = getToken();
		return true;
	}
	printf("[ERRO] Entrada processada: '%s' - tag esperada: '%d'\n",
		   lookahead->lexema, token_tag);
	return false;
}

/* Só copia nomes após conferir a tag: um literal pode ser maior que um ID. */
static int match_id(char *name)
{
	if (lookahead->tag == ID)
		strcpy(name, lookahead->lexema);
	return match(ID);
}

/* Distingue palavras de tipo de literais com a mesma tag, impedindo que uma
 * string ou um char entre aspas seja interpretado como início de declaração. */
static int is_type_token(int tag)
{
    /* O léxico compartilha as tags CHAR e STRING com os literais entre aspas. */
    return tag == INT || tag == FLOAT ||
           (tag == CHAR && strcmp(lookahead->lexema, "char") == 0) ||
           (tag == STRING && strcmp(lookahead->lexema, "string") == 0);
}

/* Busca primeiro na TSL para permitir que locais e parâmetros ocultem globais
 * (Parte 2, escopo). Se ausente, consulta a TSG. O índice local é entregue a
 * gen_frame_offset; address transforma o deslocamento em endereço somente
 * na emissão. Todos os usos compartilham essa resolução para evitar divergências. */
static type_symbol_table_entry *resolve_variable(char *name, int *offset)
{
	type_symbol_table_entry *symbol = NULL;
	/* A busca na TSL fornece o índice do símbolo; zero fica reservado à TSG. */
	*offset = 0;
	if (active_local_table != NULL) {
		symbol = sym_find(name, active_local_table);
		if (symbol != NULL)
			*offset = gen_frame_offset(active_local_table, (int)(symbol - active_local_table->variable),
			                           active_function->n_params);
	}
	if (symbol == NULL)
		symbol = sym_find(name, &global_symbol_table_variables);
	if (symbol == NULL)
		fprintf(stderr, "[ERRO] Variavel '%s' nao declarada.\n", name);
	return symbol;
}

/* Consome os argumentos; o ponto e vírgula pertence ao comando chamador. */
/* Usada por statement e F, valida quantidade e tipos contra a TSF. Cada E
 * empilha um argumento, da esquerda para a direita, inclusive chamadas aninhadas.
 * gen_prepare_call reserva retorno string antes deles; gen_call emite a chamada
 * e limpa argumentos. expression_type comunica o tipo retornado ao chamador. */
static int function_call(char *name, int use_result)
{
	type_symbol_table_func_entry *function = sym_func_find(name);
	int count = 0;
	if (function == NULL)
	{
		fprintf(stderr, "[ERRO] Chamada a funcao '%s' sem prototipo.\n", name);
		return false;
	}
	if (!match(OPEN_PAR))
		return false;
	gen_prepare_call(function->type);
	if (lookahead->tag != CLOSE_PAR)
	{
		for (;;)
		{
			if (count >= function->n_params)
			{
				fprintf(stderr, "[ERRO] Argumentos em excesso na chamada de '%s'.\n", name);
				return false;
			}
			if (!E())
				return false;
			if (expression_type != function->params[count].type)
			{
				fprintf(stderr, "[ERRO] Tipo incompativel no argumento %d de '%s'.\n", count + 1, name);
				return false;
			}
			count++;
			if (lookahead->tag == CLOSE_PAR)
				break;
			if (!match(COMMA))
				return false;
		}
	}
	if (!match(CLOSE_PAR))
		return false;
	if (count != function->n_params)
	{
		fprintf(stderr, "[ERRO] '%s' espera %d argumentos e recebeu %d.\n",
		        name, function->n_params, count);
		return false;
	}
	gen_call(function, use_result);
	expression_type = function->type;
	return true;
}


/**
 * @brief Regra de derivacao inicial
 */
/* Propaga falhas em vez de continuar com programa incompleto. Após os corpos,
 * exige main definida e todos os protótipos implementados; a TSL não nula marca
 * uma definição validada. Só então emite a seção de dados. */
int program(void)
{
	gen_preambule();
	if (declarations(&global_symbol_table_variables) == ERROR)
		return false;
	gen_preambule_code(); // Chamada do gerador de codigo para escrita do
						  // cabecalho da secao de codigo
	if (!match(BEGIN))
		return false;

	if (statements() == ERROR)
		return false;

	if (!match(END))
		return false;

	gen_epilog_code();
	// Processa as definicoes de funcoes apos o bloco principal:
	// func_code() retorna true a cada funcao analisada, false ao chegar em ENDTOKEN
	// e ERROR caso ocorra erro sintatico/semantico (propagando falha para a main).
	int func_status;
	while ((func_status = func_code()) == true)
		;
	if (func_status == ERROR)
		return false;

	int valid = true;
	type_symbol_table_func_entry *entry = sym_func_find("main");
	if (entry == NULL || entry->table_symbols_local == NULL)
	{
		fprintf(stderr, "[ERRO] O programa precisa definir a funcao main.\n");
		valid = false;
	}
	for (int i = 0; i < symbol_table_func.n_funcs; i++)
	{
		entry = &symbol_table_func.funcs[i];
		if (entry->table_symbols_local == NULL)
		{
			fprintf(stderr, "[ERRO] Funcao '%s' prototipada sem implementacao.\n", entry->name);
			valid = false;
		}
	}
	if (!valid)
		return false;

	gen_data_section(); // Chamada do gerador de codigo para declaracao de
						// variaveis
	return true;
}

/* Confronta a definição com o protótipo antes de publicar sua TSL: valida
 * tipos, quantidade e nomes locais não repetidos. Erros liberam a tabela
 * provisória; uma definição já publicada impede definir a função duas vezes. */
int func_code(void){
	int func_type, n_param = 0, type_param;
	int body_status;
	type_symbol_table_variables *previous_local_table;
	char func_name[MAX_CHAR];
	type_symbol_table_func_entry *search_func_symbol;

	func_type = lookahead->tag;
	if (is_type_token(func_type)){
		match(func_type);
		if(lookahead->tag == ID){
			strcpy(func_name, lookahead->lexema); 
			search_func_symbol = sym_func_find(func_name);
			
			if (search_func_symbol != NULL){
			// zago-jp: verifica o tipo de retorno de função se equivale ao do prototipo declarado
			if (func_type != search_func_symbol->type)
			{
				fprintf(stderr, "[ERRO] Tipo de retorno da definicao de '%s' difere do prototipo.\n", func_name);
				return ERROR;
			}
			if (search_func_symbol->table_symbols_local != NULL)
			{
				fprintf(stderr, "[ERRO] Segunda definicao da funcao '%s'.\n", func_name);
				return ERROR;
			}
				match(ID);
				if(lookahead->tag == OPEN_PAR){
					match(OPEN_PAR);
					/* A TSF recebe a tabela somente depois que o corpo for validado. */
					type_symbol_table_variables *local = malloc(sizeof *local);
					if (local == NULL) {
					    perror("malloc");
					    return ERROR;
					}
					initSymbolTableVariables(local);
					while(lookahead->tag != CLOSE_PAR){
						type_param = lookahead->tag;
						if (!is_type_token(type_param)){
								printf("[ERRO] TIPO DE VARIAVEL NA TS DECLARADA DESCONHECIDA.\n");
								free(local);
								return ERROR;
						}else{

							match(type_param);
							if(lookahead->tag == ID){
								/* 1) Valida limite de parametros antes de indexar params[n_param] na TSF */
								if (n_param >= search_func_symbol->n_params){
									printf("[ERRO] Quantidade de parametros não coincide. Esperado '%d', recebido mais do que o esperado\n", search_func_symbol->n_params);
									free(local);
									return ERROR;
								}
								/* 2) Confere se o tipo do parametro na definicao bate com o tipo da mesma posicao no prototipo */
								if (search_func_symbol->params[n_param].type != type_param){
									printf("[ERRO] Tipo de parametro não coincide com o parametro prototipado. Esperado : %d\n", search_func_symbol->params[n_param].type);
									free(local);
									return ERROR;
								}
								/* 3) Cadastra na TSL da funcao o nome do parametro usado nesta definicao */
								if (sym_find(lookahead->lexema, local) != NULL) {
                                    fprintf(stderr, "[ERRO] Parametro repetido: %s.\n", lookahead->lexema);
                                    free(local);
                                    return ERROR;
                                }
                                if (sym_declare(lookahead->lexema, type_param, NULL, local) == NULL){
									free(local);
									return ERROR;
								}
								match(ID);
								if(lookahead->tag == COMMA){
									match(COMMA);
                                if (!is_type_token(lookahead->tag)) {
                                    fprintf(stderr, "[ERRO] Esperado um parametro apos a virgula.\n");
                                    free(local);
                                    return ERROR;
                                }
								}else if (lookahead->tag != CLOSE_PAR){
									printf("[ERRO] lexema processado: '%s', tag processada '%d'\n", lookahead->lexema, lookahead->tag);
									free(local);
									return ERROR;
								}
							}else{
								printf("[ERRO] Esperado um ID para o tipo de parametro '%d' na funçao '%s' ",type_param, func_name);
								free(local);
								return ERROR;
							}
						}
						n_param++;
					}
					if(n_param != search_func_symbol->n_params){
						printf("[ERRO] Quantidade de parametros não coincide. Esperado '%d', processado'%d'\n",search_func_symbol->n_params, n_param);
						free(local);
						return ERROR;
					}
					match(CLOSE_PAR);
					if(lookahead->tag == BEGIN){
						match(BEGIN);
						gen_label(search_func_symbol->label);
						// Salva o escopo anterior e ativa a TSL desta funcao durante a analise
						// das declaracoes locais e dos comandos do corpo.
						previous_local_table = active_local_table;
						/* Salva função e destino dos returns além do escopo. O epílogo único permite
						 * que returns em ramos diferentes restaurem o mesmo quadro; o contexto anterior
						 * é recuperado também quando o corpo falha. */
						type_symbol_table_func_entry *previous_function = active_function;
						char *previous_label = return_label;
						char epilogue[MAX_CHAR];
						gen_label_name(epilogue);
						active_function = search_func_symbol;
						return_label = epilogue;
						active_local_table = local;
						int frame_bytes = 0;
						body_status = declarations(local);
						if (body_status == true) {
						    /* A TSL já contém todos os locais a reservar nesta chamada. */
						    frame_bytes = gen_func_prologue(local, n_param);
						    body_status = statements();
						}
						if (body_status == true && !match(END))
						    body_status = ERROR;
						/* Exige retorno nos caminhos reconhecidos: if precisa retornar nos dois
						 * ramos; while sozinho não garante que o corpo será executado. */
						if (body_status == true && !always_returns) {
						    fprintf(stderr, "[ERRO] A funcao '%s' pode terminar sem return.\n", func_name);
						    body_status = ERROR;
						}
						active_local_table = previous_local_table;
						active_function = previous_function;
						return_label = previous_label;
						if (body_status != true) {
						    free(local);
						    return ERROR;
						}
						search_func_symbol->table_symbols_local = local;
						gen_label(epilogue);
						gen_jr_ra(frame_bytes);
						return true;
					}else{
						// Retorna erro caso falte 'begin' logo apos a assinatura da funcao
						printf("[ERRO] Esperado 'begin' apos a lista de parametros da funçao '%s'\n", func_name);
						free(local);
						return ERROR;
					}
				}else{
					printf("[ERRO] Esperado abre chaves \"(\"\n");
					return ERROR;
				}
			}else{
				printf("[ERRO] Declaraçâo de funçao nao prototipada\n");
				return ERROR;
			}

		}else{
			printf("[ERRO] Esperado o nome da função");
			return ERROR;
		}
	}else if (lookahead->tag == ENDTOKEN) { 
		return false; 
	}else{
		printf("[ERRO] Tipo da função não existente\n");
		return ERROR;
	}
}

/**
 * @brief Regra de derivacao para declaracoes
 */
/* Só inicia declaração quando há palavra de tipo. Uma declaração inválida
 * propaga ERROR, distinguindo erro de seção legitimamente vazia. */
int declarations(type_symbol_table_variables*stv)
{
    while (is_type_token(lookahead->tag))
    {
        if (declaration(stv) != true)
            return ERROR;
    }
    return true;
}

/**
 * @brief Regra de derivacao declaracao
 * @return int true/false
 */
/* A tabela recebida determina o escopo da declaração. IDs são validados antes
 * da cópia e inserções só têm sucesso se a tabela aceitar. Protótipos guardam
 * a assinatura; parâmetros viram locais apenas ao analisar a definição. */
int declaration(type_symbol_table_variables*stv)
{
	type_symbol_table_entry *search_symbol;
	type_symbol_table_func_entry *search_func_symbol;
	int ok1, ok2;
	char var_name[MAX_CHAR];
	int var_type;

	// Verifica o tipo da variavel
	var_type = lookahead->tag;
	if (is_type_token(var_type))
	{
		match(var_type);
		ok1 = match_id(var_name); // Verifica ID
		if (!ok1) return false;

		// Declaracao de VARIAVEL
		if (lookahead->tag == SEMICOLON)
		{                                                                       // Verifica se eh declaracao de variavel
			search_symbol = sym_find(var_name, stv); // Busca na TS de variaveis
			if (search_symbol != NULL)
			{
				printf("[ERRO] Variavel '%s' ja declarada.\n", var_name);
				return false;
			}
			else
			{
				ok2 = match(SEMICOLON);
				return ok2 && sym_declare(var_name, var_type, NULL, stv) != NULL;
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
				match(OPEN_PAR);
				// Constroi lista de parametros
				type_symbol_table_entry parameters[MAX_PARAMS];
				int n_params;
				n_params = 0;
				char p_name[MAX_CHAR];
				int p_type;

				while (lookahead->tag != CLOSE_PAR)
				{
					p_type = lookahead->tag;
					if (is_type_token(p_type))
					{
						match(p_type);
						if (!match_id(p_name))
						    return false;
						/* Confere a capacidade antes de indexar o vetor e rejeita nomes repetidos.
						 * A validação dos separadores impede aceitar uma assinatura incompleta. */
						if (n_params >= MAX_PARAMS) {
						    fprintf(stderr, "[ERRO] Limite de parametros excedido.\n");
						    return false;
						}
						for (int i = 0; i < n_params; i++) {
						    if (strcmp(parameters[i].name, p_name) == 0) {
						        fprintf(stderr, "[ERRO] Parametro repetido: %s.\n", p_name);
						        return false;
						    }
						}
						parameters[n_params].type = p_type;
						strcpy(parameters[n_params].name, p_name);
						/* O protótipo guarda a assinatura; a TSL ainda não existe nesta etapa. */
						n_params++;
						if (lookahead->tag == COMMA)
						{
							match(COMMA);
							if (!is_type_token(lookahead->tag))
							{
								printf("[ERRO] Erro na declaracao de parametro da funcao. Obrigatorio um tipo de dado apos a virgula.\n");
								return false;
							}
						}
						else if (lookahead->tag != CLOSE_PAR) {
						    fprintf(stderr, "[ERRO] Esperada virgula entre parametros.\n");
						    return false;
						}
					}
					else
					{
						printf("[ERRO] Declaracao de parametro incorreta. Esperado um tipo de dado.\n");
						return false;
					}
				}

				ok2 = match(CLOSE_PAR) && match(SEMICOLON);
				return ok2 && sym_func_declare(var_name, var_type, parameters, n_params) != NULL;
			}
		}
		else
		{ // Caso contrario eh erro
			printf("[ERRO] Era esperado um ';' ou '(' para reconhecer declaracao de variavel, ou de funcao.\n");
			return false;
		}
	}
	else if (lookahead->tag == ENDTOKEN || lookahead->tag == BEGIN || lookahead->tag == END ||
			 lookahead->tag == ID || lookahead->tag == READ || lookahead->tag == WRITE ||
			 lookahead->tag == IF || lookahead->tag == WHILE || lookahead->tag == RETURN)
	{
		// Fim da secao de declaracoes (transicao vazia): ocorre ao encontrar 'begin'/'end',
		// fim de arquivo ou o primeiro token de um comando no corpo de uma funcao.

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
/* Acumula a garantia de retorno pela sequência e preserva ERROR dos comandos.
 * O término normal em END permanece diferente de um comando inválido. */
int statements(void)
{
	/* Um return garantido permanece válido nos comandos seguintes do bloco. */
	int block_returns = false;
	int sucess;
	do
	{
		sucess = statement();
		if (sucess == true && always_returns) block_returns = true;
	} while (sucess == true);
	always_returns = block_returns;
	if (sucess == ERROR)
		return ERROR;
	else
		return true;
}

static int int_parameter_index(type_token *token)
{
	if (token->tag != ID)
		return -1;

	type_symbol_table_entry *symbol = sym_find(token->lexema, active_local_table);
	if (symbol == NULL || symbol->type != INT)
		return -1;

	int index = (int)(symbol - active_local_table->variable);
	return index < active_function->n_params ? index : -1;
}

/* Só emite após confirmar ID + ID seguido de ponto e vírgula. Se o padrão
 * não casar, E() recebe os mesmos tokens e gera a expressão pela pilha. */
static int direct_return_sum(void)
{
	if (active_function->type != INT)
		return false;
	int left = int_parameter_index(lookahead);
	if (left < 0)
		return false;

	return_tokens[return_token_count++] = getToken();
	if (return_tokens[0]->tag != '+')
		return false;
	return_tokens[return_token_count++] = getToken();
	int right = int_parameter_index(return_tokens[1]);
	if (right < 0)
		return false;
	return_tokens[return_token_count++] = getToken();
	if (return_tokens[2]->tag != SEMICOLON)
		return false;

	match(ID);
	match('+');
	match(ID);
	match(SEMICOLON);
	int n_params = active_function->n_params;
	gen_return_int_sum(gen_frame_offset(active_local_table, left, n_params),
	                   gen_frame_offset(active_local_table, right, n_params));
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
	int ok1, ok2, type;
	/* O símbolo e seu deslocamento acompanham o comando até a emissão. */
	int offset;
	always_returns = false;

	if (lookahead->tag == READ)
	{
		match(READ);
		ok1 = match_id(lexeme_of_id);
		if (!ok1) return ERROR;
		/* Entrega a read o destino da busca local antes da global. */
		search_symbol = resolve_variable(lexeme_of_id, &offset);
		if (search_symbol != NULL)
		{
			type = search_symbol->type;
			gen_read(search_symbol->name, type, offset);
			ok2 = match(SEMICOLON);
			return ok2 ? true : ERROR;
		}
		else
		{
			return ERROR;
		}
	}
	/* A Parte 2 exige retorno compatível com a função. E fornece valor e tipo;
	 * gen_return entrega o valor em $v0 ou na reserva string do chamador. O salto
	 * a return_label evita executar comandos seguintes e centraliza a restauração
	 * de $sp, $fp e $ra. */
	else if (lookahead->tag == RETURN)
	{
		// Ramo proprio para o comando 'return expressao;':
		// consome RETURN, valida a expressao aritmetica em E() (que resolve escopo em F())
		// e somente apos sucesso consome o ';' final; em caso de falha devolve ERROR.
		if (active_function == NULL) {
			fprintf(stderr, "[ERRO] Return fora de funcao.\n");
			return ERROR;
		}
		match(RETURN);
		if (!direct_return_sum())
		{
			if (E() == false)
			{
				printf("[ERRO] Esperada uma expressao apos return.\n");
				return ERROR;
			}
			if (match(SEMICOLON) == false)
				return ERROR;
			if (expression_type != active_function->type)
			{
				fprintf(stderr, "[ERRO] Valor de return incompativel com '%s'.\n", active_function->name);
				return ERROR;
			}
			gen_return(active_function);
		}
		gen_incond_jump(return_label);
		always_returns = true;
		return true;
	}
	/* write aceita expressão completa; seu tipo determina como gen_write consome
	 * e apresenta o valor empilhado, incluindo resultados de funções. */
	else if (lookahead->tag == WRITE)
	{
		match(WRITE);
		if (!E() || !match(SEMICOLON))
			return ERROR;
		gen_write(expression_type);
		return true;
	}
	/* Delimitadores e condição devem ser válidos para aceitar o comando. Os
	 * rótulos desviam ao else e ao fim; a garantia de retorno combina os dois ramos. */
	else if (lookahead->tag == IF)
	{
		char label_else[MAX_CHAR];
		char label_end[MAX_CHAR];
		gen_label_name(label_else);
		gen_label_name(label_end);

		match(IF);
		if (!match(OPEN_PAR)) return ERROR;
		if (!B()) return ERROR;
		gen_cond_jump(label_else);
		if (!match(CLOSE_PAR)) return ERROR;

		if (!match(BEGIN) || statements() == ERROR || !match(END)) return ERROR;
		int then_returns = always_returns;
		int else_returns = false;

		gen_incond_jump(label_end);
		gen_label(label_else);

		// Verifica se ocorre um ELSE
		if (lookahead->tag == ELSE)
		{
			match(ELSE);
			if (!match(BEGIN) || statements() == ERROR || !match(END)) return ERROR;
			else_returns = always_returns;
		}
		gen_label(label_end);
		always_returns = then_returns && else_returns;
		return true;
	}
	/* O salto ao início reavalia a condição a cada iteração. Falhas no corpo ou
	 * nos delimitadores propagam ERROR; o laço pode executar zero vezes. */
	else if (lookahead->tag == WHILE)
	{
		char label_begin[MAX_CHAR];
		char label_end[MAX_CHAR];
		gen_label_name(label_begin);
		gen_label_name(label_end);

		match(WHILE);
		if (!match(OPEN_PAR)) return ERROR;
		gen_label(label_begin);
		if (!B()) return ERROR;
		gen_cond_jump(label_end);
		if (!match(CLOSE_PAR)) return ERROR;
		if (!match(BEGIN) || statements() == ERROR || !match(END)) return ERROR;
		gen_incond_jump(label_begin);
		gen_label(label_end);
		always_returns = false; /* O laco pode executar zero vezes. */
		return true;
		// A partir daqui é minha implementação !
	}

	
	/**
	* @note : esta parte da função reconhece atribuição de valor para variaveis ja inclusas na tabela de simbolos
	*/
	else if (lookahead->tag == ID)
	{
		char id_name[MAX_TOKSZ];
		// TODO:
		// Verifica se a variavel ID está na TS
		strcpy(id_name, lookahead->lexema);
		match(ID);
		if (lookahead->tag == ASSIGN)
		{
			/* Conserva o endereço do destino enquanto E gera o lado direito. */
			search_symbol = resolve_variable(id_name, &offset);
			if (search_symbol != NULL)
			{
				/* Usa o tipo da expressao inteira, inclusive quando comeca com chamada. */
				match(ASSIGN);
				if (!E() || !match(SEMICOLON))
					return ERROR;
				/* Confere o tipo da expressão inteira antes de armazenar, cobrindo também
				 * retornos de funções incompatíveis com o destino (Parte 2, verificações semânticas). */
				if (expression_type != search_symbol->type) {
					fprintf(stderr, "[ERRO] Tipo incompativel na atribuicao a '%s'.\n", id_name);
					return ERROR;
				}
				gen_store(search_symbol, offset);
				return true;
			}
			return ERROR;
		}
		else if (lookahead->tag == OPEN_PAR)
		{
			/* Como comando, a chamada usa a validação das expressões, mas solicita que
			 * gen_call descarte o retorno e exige seu próprio ponto e vírgula. */
			if (!function_call(id_name, false) || !match(SEMICOLON))
			    return ERROR;
			return true;
		}
		//     Gera codigo de atribuicao
	}
	else if (lookahead->tag == END)
	{
		return false;
	}
	else
	{
		printf("[ERRO] Comando desconhecido.\nTag=%d; Lexema=%s\n", lookahead->tag,
			   lookahead->lexema);
		return ERROR;
	}
	fprintf(stderr, "[ERRO] Esperado atribuicao ou chamada.\n");
	return ERROR;
}

/**
 * @brief Regra de derivação que analiza expressoes booleanas
 *        no padrao 'id op_rel expr'
 *
 */
/* Resolve e carrega o identificador esquerdo, reconhece a expressão direita
 * e exige tipos iguais antes de pedir ao gerador um resultado booleano. */
int B(void)
{
	int operator;
	char name[MAX_CHAR];
	if (!match_id(name))
		return false;
	/* Resolve o endereço da esquerda no quadro ativo ou na seção de dados. */
	int offset;
	type_symbol_table_entry *left = resolve_variable(name, &offset);
	if (left == NULL || !boolOperator(&operator))
		return false;
	/* Empilha o identificador resolvido antes de E gerar o operando direito. */
	gen_load(left, offset);
	if (!E())
		return false;
	if (left->type != expression_type)
	{
		fprintf(stderr, "[ERRO] Tipos incompativeis na comparacao com '%s'.\n", name);
		return false;
	}
	gen_bool(operator, expression_type);
	return true;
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
		match(lookahead_tag);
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
/* Cada produção deixa em expression_type o tipo do valor que reconheceu.
 * A igualdade de tipos mantém a regra de compatibilidade usada nas assinaturas. */
static int arithmetic_types(int left, int right, int operator)
{
	if (left == right && (left == INT || left == FLOAT))
		return true;
	fprintf(stderr, "[ERRO] Operandos numericos de mesmo tipo esperados para '%c'.\n", operator);
	return false;
}

int E()
{
	int b1, b2;
	b1 = T();
	if (b1)
		b2 = ER();
	return b1 && b2;
}

/* Conserva o tipo esquerdo enquanto T processa o direito; só emite a operação
 * após validar ambos: emitir com produção inválida consumiria operandos ausentes.
 * Emitir antes da recursão acumula soma e subtração pela esquerda. */
int ER()
{
	if (lookahead->tag == '+')
	{
		int b1, b2;
		int left = expression_type;
		match('+');
		b1 = T();
		if (!b1 || !arithmetic_types(left, expression_type, '+'))
			return false;
		gen_arithmetic('+', left);
		b2 = ER();
		return b1 && b2;
	}
	else if (lookahead->tag == '-')
	{
		int b1, b2;
		int left = expression_type;
		match('-');
		b1 = T();
		if (!b1 || !arithmetic_types(left, expression_type, '-'))
			return false;
		gen_arithmetic('-', left);
		b2 = ER();
		return b1 && b2;
	}
	else
	{
		/* A produção chamadora valida o delimitador: também pode ser vírgula
		 * entre argumentos, não apenas os terminadores previstos na main. */
		return true;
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

/* Aplica a validação de ER a produtos e divisões, trabalhando com F para
 * manter a precedência sobre soma e subtração. Como em ER, a emissão só ocorre
 * após reconhecer e validar o operando direito. */
int TR()
{
	if (lookahead->tag == '*')
	{
		int b1, b2;
		int left = expression_type;
		match('*');
		b1 = F();
		if (!b1 || !arithmetic_types(left, expression_type, '*'))
			return false;
		gen_arithmetic('*', left);
		b2 = TR();
		return b1 && b2;
	}
	else if (lookahead->tag == '/')
	{
		int b1, b2;
		int left = expression_type;
		match('/');
		b1 = F();
		if (!b1 || !arithmetic_types(left, expression_type, '/'))
			return false;
		gen_arithmetic('/', left);
		b2 = TR();
		return b1 && b2;
	}
	else
	{
		/* A produção chamadora valida o delimitador: também pode ser vírgula
		 * entre argumentos, não apenas os terminadores previstos na main. */
		return true;
	}
}

/* Cada fator empilha um valor e informa expression_type. O lexema distingue
 * literais das palavras de tipo. Strings são cadastradas para emissão posterior
 * na seção de dados; ID seguido de parêntese usa function_call com retorno
 * preservado; variável usa resolve_variable e gen_load. */
int F()
{
	if (lookahead->tag == '(')
	{
		int b1, b2;
		match('(');
		b1 = E();
		if (b1)
			b2 = match(')');
		return b1 && b2;
	}
	else if ((lookahead->tag == NUM_INT || lookahead->tag == NUM_FLOAT) && isdigit((unsigned char)lookahead->lexema[0]))
	{
		int tag = lookahead->tag;
		expression_type = tag == NUM_INT ? INT : FLOAT;
		gen_number(lookahead->lexema, expression_type);
		return match(tag);
	}
	else if (lookahead->tag == CHAR && lookahead->lexema[0] == '\'')
	{
		gen_char((unsigned char)lookahead->lexema[1]);
		expression_type = CHAR;
		return match(CHAR);
	}
	else if (lookahead->tag == STRING && lookahead->lexema[0] == '"')
	{
		type_symbol_table_string_entry *literal = sym_string_find(lookahead->lexema);
		if (literal == NULL)
			literal = sym_string_declare(lookahead->lexema);
		if (literal == NULL)
			return false;
		gen_string(literal->name);
		expression_type = STRING;
		return match(STRING);
	}
	else if (lookahead->tag == ID)
    {
        // Fator identificador em expressao: busca primeiro na TSL da funcao em analise
        // (se existir) e, caso nao encontre, busca na tabela global (TSG).
		char name[MAX_CHAR];
		strcpy(name, lookahead->lexema);
		match(ID);
		if (lookahead->tag == OPEN_PAR)
			return function_call(name, true);
        /* A carga usa a mesma entrada e o mesmo deslocamento da busca por escopo. */
        int offset;
        type_symbol_table_entry *simbolo = resolve_variable(name, &offset);
        if (simbolo == NULL)
            return false;

        gen_load(simbolo, offset);
		expression_type = simbolo->type;
		return true;
    }
	else
	{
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

	initLex(argv[1]);       // Carrega codigo
	lookahead = getToken(); // Inicializacao do lookahead

	strcpy(output_file_name, argv[1]);
	strcat(output_file_name, ".asm");
	output_file = fopen(output_file_name, "w+");
	/* Falha ao abrir a saída interrompe a compilação antes de usar o FILE. O
	 * fechamento abaixo verifica erros de escrita; o código de saída distingue
	 * sucesso de falha para permitir validação por scripts. */
	if (output_file == NULL)
	{
		perror(output_file_name);
		return EXIT_FAILURE;
	}

	sucess = program();
	free(lookahead);
	for (int i = 0; i < return_token_count; i++)
		free(return_tokens[i]);
	/* A escrita pode falhar durante a emissão ou ao descarregar o buffer final. */
	int write_failed = ferror(output_file);
	if (fclose(output_file) == EOF || write_failed)
	{
		fprintf(stderr, "[ERRO] Falha ao gravar o assembly em '%s'.\n", output_file_name);
		return EXIT_FAILURE;
	}

	if (sucess != true)
	{
		fprintf(stderr, "[ERRO] Falha na compilacao do programa.\n");
		return EXIT_FAILURE;
	}

	printSTString();
	printSTVariables(&global_symbol_table_variables);
	printSTFunc();

	return EXIT_SUCCESS;
}
