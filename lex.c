/**
 * @file lex.c
 * @author Prof. Ivairton M. Santos - UFMT - Computacao
 * @brief Codificacao do modulo do analisador lexico
 * @version 0.3
 * @date 2021-12-09
 * @note last modified: 2026-10-16 by João Paulo
 *
 */

// Inclusao do cabecalho
#include "lex.h"
#include "struct_compiler.h"

// Variaveis globais
int pos;
FILE *input_file;
// Definicao e inicializacao de estrutura
type_token key_words[] = {
	{IF, "if", 0},
	{THEN, "then", 0},
	{ELSE, "else", 0},
	{WHILE, "while", 0},
	{DO, "do", 0},
	// {NUM, "integer", 0}, // Deve se comentar após implementar o NUM_INT e NUM_FLOAT. att: OK!
	{NUM_INT, "integer", 0},
	{NUM_FLOAT, "Floating", 0},
	{READ, "read", 0},
	{WRITE, "write", 0},
	{INT, "int", 0},
	{FLOAT, "float", 0},
	{STRING, "string", 0},
	{CHAR, "char", 0},
	{BEGIN, "begin", 0},
	{END, "end", 0},
	{EQUAL, "==", 0},
	{NE, "!=", 0},
	{GE, ">=", 0},
	{LE, "<=", 0},
	{ENDTOKEN, "", 0}
};

/**
 * @brief Processo de inicializacao do lexico. Recebe o arquivo de entrada
 * contendo codigo e carrega-o em memoria.SS
 *
 */
void initLex(char input_file_name[])
{
	input_file = fopen(input_file_name, "r");
	if (input_file == NULL)
	{
		printf("[ERRO]\n\tArquivo de entrada não encontrado: %s\n\n", input_file_name);
		exit(EXIT_FAILURE);
	}
}

// NOVA ALTERACAO [M03]: o fluxo pertence ao lexico ate o fim da compilacao.
void fecharLex(void)
{
    fclose(input_file);
    input_file = NULL;
}

/**
 * @brief Analisa o proximo comando no código de entrada e retorna estrutura de
 * dados com Token correspondente (ponteiro).
 *
 * @return type_token*
 * @note NOVA ALTERACAO: o modulo que recebe o token deve liberar sua memoria
 *       com free() quando nao precisar mais dele.
 */
type_token *getToken()
{
	// zago-jp: inicializa o buffer com zeros e remover strcpy.
	char buffer[MAX_CHAR] = {0};
	int pos_buffer;
	type_token *token;
	type_token *key_found;
	int ch;

	pos_buffer = 0;
	token = calloc(1, sizeof(type_token));

	if (token == NULL)
	{
		printf("[ERRO] Falha na alocacao do token\n");
		// NOVA ALTERACAO [M03, C02]: deixa o chamador fechar os recursos abertos.
		return NULL;
	}

	ch = fgetc(input_file);

	// Consome espacos, tabulacoes e quebras de linha
	while (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r')
	{ // '\r' serve para arquivos criados no ambiente windows.
		ch = fgetc(input_file);
	}

	// Verifica se NUMERO
	if (isdigit(ch))
	{
		// Consome a parte inteira
		while (isdigit(ch))
		{
			if (pos_buffer >= MAX_CHAR - 1)
			{
				printf("[ERRO] Numero muito grande\n");

				token->tag = ERROR;
				return token;
			}

			buffer[pos_buffer++] = ch;
			ch = fgetc(input_file);
		}

		// Inicialmente considera um numero inteiro
		token->tag = NUM_INT;

		// Verifica se eh ponto flutuante
		if (ch == '.')
		{
			if (pos_buffer >= MAX_CHAR - 1)
			{
				printf("[ERRO] Numero muito grande\n");

				token->tag = ERROR;
				return token;
			}

			buffer[pos_buffer++] = ch;
			ch = fgetc(input_file);

			while (isdigit(ch))
			{
				if (pos_buffer >= MAX_CHAR - 1)
				{
					printf("[ERRO] Numero muito grande\n");

					token->tag = ERROR;
					return token;
				}

				buffer[pos_buffer++] = ch;
				ch = fgetc(input_file);
			}

			token->tag = NUM_FLOAT;
		}

		if (ch != EOF)
			ungetc(ch, input_file);

		buffer[pos_buffer] = '\0';
		strcpy(token->lexema, buffer);
		token->value = 0;
	}
	// Verifica se entrada eh um alfa-numerico (palavra reservada ou identificador)
	else if (isalpha(ch))
	{
		buffer[pos_buffer++] = ch;
		ch = fgetc(input_file);

		while (isalnum(ch))
		{
			if (pos_buffer >= MAX_CHAR - 1)
			{
				printf("[ERRO] Identificador muito grande\n");

				token->tag = ERROR;
				strcpy(token->lexema, "");
				token->value = 0;

				return token;
			}

			buffer[pos_buffer++] = ch;
			ch = fgetc(input_file);
		}

		// devolve o caractere somente se nao for EOF.
		if (ch != EOF)
			ungetc(ch, input_file);

		buffer[pos_buffer] = '\0';
		key_found = keyWordFind(buffer);
		if (key_found != NULL)
		{ // Palavra reservada
			*token = *key_found;
			// o token sera retornado no final da funcao
		}
		else
		{ // Identificador
			token->tag = ID;
			strcpy(token->lexema, buffer);
			token->value = 0;
		}
	}
	// Verifica se PLUS (+)
	else if (ch == PLUS)
	{
		token->tag = PLUS;
		strcpy(token->lexema, "+");
		token->value = 0;
	}
	// Verifica se MINUS (-)
	else if (ch == MINUS)
	{
		token->tag = MINUS;
		strcpy(token->lexema, "-");
		token->value = 0;
	}
	// Verifica se MULT (*)
	else if (ch == MULT)
	{
		token->tag = MULT;
		strcpy(token->lexema, "*");
		token->value = 0;
	}
	// Verifica se DIV (/)
	else if (ch == DIV)
	{
		token->tag = DIV;
		strcpy(token->lexema, "/");
		token->value = 0;
	}
	// Verifica se OPEN_PAR -> "("
	else if (ch == OPEN_PAR)
	{
		token->tag = OPEN_PAR;
		strcpy(token->lexema, "(");
		token->value = 0;
	}
	// Verifica se CLOSE_PAR -> ")"
	else if (ch == CLOSE_PAR)
	{
		token->tag = CLOSE_PAR;
		strcpy(token->lexema, ")");
		token->value = 0;
	}
	// Verifica se SEMICOLON -> ';'
	else if (ch == SEMICOLON)
	{
		token->tag = SEMICOLON;
		strcpy(token->lexema, ";");
		token->value = 0;
	}
	// Verifica se COMMA - > ","
	else if (ch == COMMA)
	{
		token->tag = COMMA;
		strcpy(token->lexema, ",");
		token->value = 0;
	}
	// Verifica se EQUAL ou ASSIGN -> '==' ou '='
	else if (ch == ASSIGN)
	{
		// Primeiro trata o caso de '=='. O caso '=' é feito por exclusão.
		ch = fgetc(input_file);
		if (ch == ASSIGN)
		{
			token->tag = EQUAL;
			strcpy(token->lexema, "==");
			token->value = 0;
		}
		else
		{
			// evita devolver EOF ao arquivo.
			if (ch != EOF)
				ungetc(ch, input_file);

			token->tag = ASSIGN;
			strcpy(token->lexema, "=");
			token->value = 0;
		}
	}
	// Verifica se NE -> '!=' @zago-jp
	else if (ch == '!')
	{
		ch = fgetc(input_file);

		if (ch == ASSIGN)
		{
			token->tag = NE;
			strcpy(token->lexema, "!=");
			token->value = 0;
		}
		else
		{
			if (ch != EOF)
				ungetc(ch, input_file);

			token->tag = ERROR;
			strcpy(token->lexema, "!");
			token->value = 0;
		}
	}
	// Verifica se LT ou LE -> '<' ou '<='
	else if (ch == LT)
	{
		// Primeiro trata '<='
		ch = fgetc(input_file);
		if (ch == ASSIGN)
		{
			token->tag = LE;
			strcpy(token->lexema, "<=");
			token->value = 0;
		}
		else
		{
			// evita devolver EOF ao arquivo dnv
			if (ch != EOF)
				ungetc(ch, input_file);

			token->tag = LT;
			strcpy(token->lexema, "<");
			token->value = 0;
		}
	}
	// Verifica se GT ou GE -> '<' ou '<='
	// novo: este bloco trata '>' ou '>='.
	else if (ch == GT)
	{
		// Primeiro trata '>='
		ch = fgetc(input_file);
		if (ch == ASSIGN)
		{
			token->tag = GE;
			strcpy(token->lexema, ">=");
			token->value = 0;
		}
		else
		{
			// evita devolver EOF ao arquivo, terceiro ja
			if (ch != EOF)
				ungetc(ch, input_file);

			token->tag = GT;
			strcpy(token->lexema, ">");
			token->value = 0;
		}
	}
	// Verifica aspas duplas -> String
	// @zago-jp: correção ao acesso indevido da memoria e lancamento e propagação de erro
	else if (ch == DOUBLE_QUOTES)
	{
		buffer[pos_buffer++] = ch;
		ch = fgetc(input_file);

		while (ch != DOUBLE_QUOTES && ch != EOF)
		{
			if (pos_buffer >= MAX_CHAR - 2)
			{
				// aqui o erro eh de capacidade, nao de fechamento, corrigido kk
				printf("[ERRO] TAMANHO DO BUFFER EXCEDIDO!, BUFFER SIZE MAX LENGTH: %d\n", MAX_CHAR);

				token->tag = ERROR;
				return token;
			}

			if (ch == '\0')
			{
				printf("[ERRO] Byte nulo dentro da string\n");
				token->tag = ERROR;
				return token;
			}

			buffer[pos_buffer++] = ch;
			ch = fgetc(input_file);
		}
		/**
		 * @note VERIFICAR SE ESTA LOGICA ESTA CORRETA
		 * TODO: corrigir, certificar que recebeu o fechamento de "
		 * @zago-jp Correção
		 * NOVA ALTERACAO: a verificacao de fechamento abaixo atende este TODO.
		 */

		// Se ch nao for " , e saiu do laço entao ocorreu um erro
		if (ch != DOUBLE_QUOTES)
		{
			// erro: o laco terminou em EOF sem encontrar a aspa final.
			printf("[ERRO] String nao fechada\n");
			token->tag = ERROR;
			return token;
		}

		// Fecha a string adiconando "" no final
		buffer[pos_buffer++] = DOUBLE_QUOTES;
		buffer[pos_buffer] = '\0'; // insere \0 no final da string(finaliza lexema)

		// NOVA ALTERACAO [A01] [R.1]: marca apenas o literal delimitado.
		token->tag = LIT_STRING;
		strcpy(token->lexema, buffer);
		token->value = 0;
	}
	else if (ch == '\'')
	{
		buffer[pos_buffer++] = ch;
		ch = fgetc(input_file);

		// verifica o conteudo antes de armazenar no buffer.
		// Rejeita EOF, aspa simples, byte nulo e quebras de linha.
		if (ch == EOF || ch == '\'' || ch == '\0' || ch == '\n' || ch == '\r')
		{
			printf("[ERRO] Char invalido\n");
			token->tag = ERROR;
			return token;
		}

		buffer[pos_buffer++] = ch;
		ch = fgetc(input_file);
		if (ch != '\'')
		{
			printf("[ERRO] Char nao fechado\n");
			token->tag = ERROR;
			strcpy(token->lexema, "");
			token->value = 0;
			return token;
		}

		buffer[pos_buffer++] = ch;
		buffer[pos_buffer] = '\0'; // insere \0 no final da string
		// NOVA ALTERACAO [A01] [R.1]: distingue o caractere da palavra char.
		token->tag = LIT_CHAR;
		strcpy(token->lexema, buffer);
		token->value = 0;
	}
	// Verifica se FIM DE ARQUIVO (EOF)
	else if (ch == EOF)
	{
		// diferencia falha de leitura de fim de arquivo.
		if (ferror(input_file))
		{
			printf("[ERRO] Falha na leitura do arquivo de entrada\n");
			token->tag = ERROR;
		}
		else
		{
			token->tag = ENDTOKEN;
		}
	}
	// ERRO
	else
	{
		// novo erro: informa e preserva o caractere desconhecido.
		printf("[ERRO] Caractere desconhecido: '%c' (codigo %d)\n", ch, ch);
		token->tag = ERROR;
		token->lexema[0] = ch;
		token->lexema[1] = '\0';
	}

	return token;
}

/**
 * @brief Busca na lista de palavras reservadas o parâmetro informado,
 * retornando o respectivo token, ou nulo caso nao exista.
 *
 * @param char* palavra a ser verificada se corresponde a uma palavra reservada.
 * @return type_token* com o endereco de memoria do token correspondente, ou
 * nulo.
 */
type_token *keyWordFind(char *word)
{
    int i = 0;

    while (key_words[i].tag != ENDTOKEN)
    {
        if (strcmp(word, key_words[i].lexema) == 0)
            return &key_words[i];

        i++;
    }

    return NULL;
}
