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
	{RETURN, "return", 0},
	{END, "end", 0},
	{EQUAL, "==", 0},
	{NE, "!=", 0},
	{GE, ">=", 0},
	{LE, "<=", 0}};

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

/**
 * @brief Analisa o proximo comando no código de entrada e retorna estrutura de
 * dados com Token correspondente (ponteiro).
 *
 * @return type_token*
 */
type_token *getToken()
{
	char buffer[MAX_CHAR];
	int pos_buffer;
	type_token *token;
	type_token *key_found;
	/* fgetc retorna int para distinguir todos os bytes de EOF; char poderia perder
	 * essa distinção e impedir o encerramento correto da leitura. */
	int ch;

	pos_buffer = 0;
	token = (type_token *)malloc(sizeof(type_token));
	strcpy(buffer, "");
	ch = fgetc(input_file);

	// Consome espacos, tabulacoes e quebras de linha
	while (ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r')
	{ // '\r' serve para arquivos criados no ambiente windows.
		ch = fgetc(input_file);
	}

	// Verifica se NUMERO
	/* Números e identificadores continuam limitados a MAX_CHAR. As verificações
	 * antes de cada escrita reservam o terminador e encaminham excessos a token_longo. */
	if (isdigit(ch))
	{
		// constroi buffer com os digitos
		while (isdigit(ch))
		{
			if (pos_buffer >= MAX_CHAR - 1)
				goto token_longo;
			buffer[pos_buffer++] = (char)ch;
			ch = fgetc(input_file);
		}
		// Verifica se eh ponto flutuante
		if (ch == '.')
		{
			if (pos_buffer >= MAX_CHAR - 1)
				goto token_longo;
			buffer[pos_buffer++] = (char)ch;
			ch = fgetc(input_file);
			while (isdigit(ch))
			{
				if (pos_buffer >= MAX_CHAR - 1)
					goto token_longo;
				buffer[pos_buffer++] = (char)ch;
				ch = fgetc(input_file);
			}
			ungetc(ch, input_file);
			buffer[pos_buffer] = '\0';
			token->tag = NUM_FLOAT;
			strcpy(token->lexema, buffer);
			token->value = 0;
		}
		else
		{

			ungetc(ch, input_file);
			buffer[pos_buffer] = '\0';
			token->tag = NUM_INT;
			strcpy(token->lexema, buffer); // copia buffer para lexema
		}
	} // Verifica se entrada eh um alfa-numerico (palavra reservada ou
	  // identificador)
	else if (isalpha(ch))
	{
		buffer[pos_buffer++] = (char)ch;
		ch = fgetc(input_file);
		while (isalnum(ch))
		{
			if (pos_buffer >= MAX_CHAR - 1)
				goto token_longo;
			buffer[pos_buffer++] = (char)ch;
			ch = fgetc(input_file);
		}
		ungetc(ch, input_file);
		buffer[pos_buffer] = '\0';
		key_found = keyWordFind(buffer);
		if (key_found != NULL)
		{ // Palavra reservada
			token->tag = key_found->tag;
			strcpy(token->lexema, key_found->lexema);
			token->value = key_found->value;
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
			ungetc(ch, input_file);
			token->tag = ASSIGN;
			strcpy(token->lexema, "=");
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
			ungetc(ch, input_file);
			token->tag = LT;
			strcpy(token->lexema, "<");
			token->value = 0;
		}
	}
	// Verifica se GT ou GE -> '<' ou '<='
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
			ungetc(ch, input_file);
			token->tag = GT;
			strcpy(token->lexema, ">");
			token->value = 0;
		}
	}
	// Verifica aspas duplas -> String
	/* Strings usam diretamente o lexema ampliado do token, sem o buffer curto dos
	 * identificadores. O limite reserva o zero da representação em execução; EOF,
	 * byte nulo e excesso são erros, em vez de aceitar um literal incompleto. */
	else if (ch == DOUBLE_QUOTES)
	{
		token->lexema[pos_buffer++] = '"';
		while ((ch = fgetc(input_file)) != '"' && ch != EOF) {
			if (pos_buffer == MAX_STRINGSZ || ch == '\0') {
				printf("[ERRO] Literal de string excede a capacidade ou contem byte nulo.\n");
				token->tag = ERROR;
				token->lexema[0] = '\0';
				return token;
			}
			token->lexema[pos_buffer++] = (char)ch;
		}
		if (ch == EOF) {
			printf("[ERRO] String nao fechada.\n");
			token->tag = ERROR;
			token->lexema[0] = '\0';
			return token;
		}
		token->lexema[pos_buffer++] = '"';
		token->lexema[pos_buffer] = '\0';
		token->tag = STRING;
		token->value = 0;
	}
	else if (ch == '\'')
	{
		buffer[pos_buffer++] = ch;
		ch = fgetc(input_file);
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
		buffer[pos_buffer] = ENDTOKEN; // insere \0 no final da string
		token->tag = CHAR;
		strcpy(token->lexema, buffer);
		token->value = 0;
	}
	else if (ch == '!')
	{
		/* Reconhece != e preserva o próximo caractere se o ! estiver isolado. */
		int next = fgetc(input_file);
		if (next == ASSIGN)
		{
			token->tag = NE;
			strcpy(token->lexema, "!=");
		}
		else
		{
			ungetc(next, input_file);
			token->tag = ERROR;
			strcpy(token->lexema, "!");
		}
		token->value = 0;
	}
	// Verifica se FIM DE ARQUIVO (EOF)
	else if (ch == EOF)
	{
		token->tag = ENDTOKEN;
		strcpy(token->lexema, "\0");
	}
	// ERRO
	else
	{
		token->tag = ERROR;
		strcpy(token->lexema, "");
	}

	return token;

/* Concentra o diagnóstico de excesso e devolve ERROR ao sintático, sem continuar
 * a escrever fora do buffer de números ou identificadores. */
token_longo:
	printf("[ERRO] Identificador ou numero excede o tamanho maximo.\n");
	token->lexema[0] = '\0';
	token->tag = ERROR;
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
	int i;
	i = 0;

	/* A tabela não depende de uma entrada sentinela: o tamanho real limita a busca
	 * e evita consultar memória depois da última palavra reservada. */
	while (i < (int)(sizeof key_words / sizeof key_words[0]))
	{
		if (strcmp(word, key_words[i].lexema) == 0)
			return &key_words[i];
		i++;
	}
	return NULL;
}
