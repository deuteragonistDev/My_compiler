/* E/S dos programas gerados para Linux x86-64. Cada read consome uma linha. */
#include "struct_compiler.h"
#include <ctype.h>
#include <errno.h>
#include <float.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Módulo ligado ao programa gerado, não ao compilador. Erros de entrada
 * encerram esse programa com diagnóstico para evitar continuar com dados inválidos. */
static void input_error(const char *message)
{
    fprintf(stderr, "[ERRO] read: %s\n", message);
    exit(EXIT_FAILURE);
}

/* gen_read passa o tipo em EDI e o destino em RSI pela ABI C Linux x86-64.
 * Converte uma linha segundo as tags de struct_compiler.h e grava no endereço
 * já resolvido, seja global, parâmetro ou variável local. */
void runtime_read(int type, void *address)
{
    /* A margem permite reconhecer a quebra de linha; CRLF é removido antes de
     * validar a capacidade para manter somente o conteúdo da entrada. */
    char line[MAX_STRINGSZ + 2]; /* Inclui espaço para CRLF e o terminador. */
    if (fgets(line, sizeof line, stdin) == NULL)
        input_error("fim de arquivo ou falha de leitura.");
    size_t length = strlen(line);
    if (length && line[length - 1] == '\n') {
        length--;
        if (length && line[length - 1] == '\r')
            length--;
    }
    if (length >= MAX_STRINGSZ)
        input_error("linha excede a capacidade de uma string.");
    line[length] = '\0';

    /* Zerar o bloco mantém a representação usada nas cópias e comparações de
     * strings. A leitura char, por sua vez, exige exatamente um byte. */
    if (type == STRING) {
        memset(address, 0, MAX_STRINGSZ);
        memcpy(address, line, length);
        return;
    }
    if (type == CHAR) {
        if (length != 1)
            input_error("esperado um caractere de um byte.");
        *(unsigned char *)address = (unsigned char)line[0];
        return;
    }

    /* As conversões verificam faixa e deixam em end o primeiro byte não convertido.
     * A validação posterior rejeita ausência de número ou sufixos diferentes de espaços. */
    char *end;
    errno = 0;
    if (type == INT) {
        long number = strtol(line, &end, 10);
        if (errno == ERANGE || number < INT32_MIN || number > INT32_MAX)
            input_error("inteiro fora da faixa de 32 bits.");
        *(int32_t *)address = (int32_t)number;
    } else {
        float number = strtof(line, &end);
        if (errno == ERANGE && isinf(number))
            input_error("float fora da faixa.");
        *(float *)address = number;
    }
    if (end == line)
        input_error("esperado um numero.");
    while (isspace((unsigned char)*end))
        end++;
    if (*end)
        input_error("caractere inesperado depois do numero.");
}

/* gen_write entrega o valor em XMM0. A precisão aumenta até a leitura recuperar
 * o mesmo float, limitada a FLT_DECIMAL_DIG. fflush sincroniza a saída C com
 * os demais tipos, que escrevem diretamente com syscall. */
void runtime_write_float(float value)
{
    char text[32];
    /* Aumenta a precisão apenas se a leitura perder o valor binário original. */
    for (int precision = 6; precision <= FLT_DECIMAL_DIG; precision++) {
        snprintf(text, sizeof text, "%.*g", precision, (double)value);
        if (!isfinite(value) || strtof(text, NULL) == value)
            break;
    }
    fputs(text, stdout);
    fflush(stdout); /* Os demais tipos escrevem diretamente no descritor 1. */
}
