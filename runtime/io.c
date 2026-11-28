// NOVA ALTERACAO [A06] [R.1]: biblioteca de execucao para valores de tipo conhecido.
#include "../symbols.h"
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <math.h>
#include <stdlib.h>

static void erro_entrada(void)
{
    fputs("Entrada invalida ou fim de arquivo.\n", stderr);
    exit(EXIT_FAILURE);
}

void compilador_ler(void *destino, int tipo)
{
    char texto[MAX_STRINGSZ], *fim;
    size_t n = 0;
    int ch;
    do { ch = getchar(); } while (isspace(ch));
    while (ch != EOF && !isspace(ch)) {
        if (n == sizeof texto - 1 || ch == 0) erro_entrada();
        texto[n++] = (char)ch;
        ch = getchar();
    }
    if (!n || ferror(stdin)) erro_entrada();
    texto[n] = 0;
    errno = 0;
    switch (tipo) {
    case INT: {
        int64_t valor = strtoimax(texto, &fim, 10);
        if (errno || *fim) erro_entrada();
        memcpy(destino, &valor, sizeof valor);
        break;
    }
    case FLOAT: {
        double valor = strtod(texto, &fim);
        if (errno || *fim || !isfinite(valor)) erro_entrada();
        memcpy(destino, &valor, sizeof valor);
        break;
    }
    case CHAR:
        if (n != 1) erro_entrada();
        *(char *)destino = texto[0];
        break;
    case STRING:
        memcpy(destino, texto, n + 1);
        break;
    }
}

void compilador_escrever(const void *origem, int tipo)
{
    int64_t inteiro;
    double real;
    switch (tipo) {
    case INT:
        memcpy(&inteiro, origem, sizeof inteiro);
        printf("%" PRId64, inteiro);
        break;
    case FLOAT:
        memcpy(&real, origem, sizeof real);
        printf("%.15g", real);
        break;
    case CHAR: putchar(*(const unsigned char *)origem); break;
    case STRING: fputs(origem, stdout); break;
    }
    if (fflush(stdout) == EOF || ferror(stdout)) exit(EXIT_FAILURE);
}
