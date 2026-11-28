/**
 * @file gen.c
 * @author Ivairton M. Santos - UFMT - Computacao
 * @brief Codificacao do modulo gerador de codigo
 * @version 0.2
 * @date 2022-02-04
 * @note was the last modification: 13.11.2026 by João Paulo
 *
 */

// Inclusao do cabecalho
#include "gen.h"
// NOVA ALTERACAO [A01]: representa os bits de um double em um imediato NASM.
#include <inttypes.h>

// Inclusao explicita de variaveis globais de outro contexto (symbols.h)
extern type_symbol_table_variables global_symbol_table_variables;
extern type_symbol_table_string symbol_table_string;
char output_file_name[MAX_CHAR];
FILE *output_file;
// NOVA ALTERACAO [EXTRA-LABEL]: prefixo exclusivo dos dados nomeados pelo usuario.
#define VAR_ASM "__var_"

// NOVA ALTERACAO [A05] [R.1]: empilha o valor de 64 bits da variavel.
void gen_assign(char *name)
{
    // NOVA ALTERACAO [A01] [2.2, R.1]: transfere o topo da pilha para a variavel.
    fprintf(output_file,"pop rax\nmov [rel " VAR_ASM "%s], rax\n",name);
}

// NOVA ALTERACAO [A05] [R.1]: carrega o operando.
// NOVA ALTERACAO [ARGUMENTOS] [2.5]: copia a string ate NUL entre RSI e RDI.
static void copia_string(void)
{
    fprintf(output_file, "mov rcx,-1\nxor eax,eax\nmov rdx,rdi\nmov rdi,rsi\nrepne scasb\nnot rcx\nmov rdi,rdx\nrep movsb\n");
}

void gen_copia(char *destino, char *origem, int tipo, int tag)
{
    // NOVA ALTERACAO [A01] [R.1]: string terminada em zero, char de um byte ou binary64.
    if (tipo == STRING) {
        fprintf(output_file, "lea rdi,[rel " VAR_ASM "%s]\nlea rsi,[rel %s%s]\n",
                destino, tag == ID ? VAR_ASM : "", origem);
        copia_string();
    } else {
        if (tag == ID)
            fprintf(output_file, "mov %s,[rel " VAR_ASM "%s]\n", tipo == CHAR ? "al" : "rax", origem);
        else if (tipo == CHAR)
            fprintf(output_file, "mov al,%u\n", (unsigned)(unsigned char)origem[1]);
        else {
            double valor = strtod(origem, NULL);
            uint64_t bits;
            memcpy(&bits, &valor, sizeof bits);
            fprintf(output_file, "mov rax,0x%" PRIx64 "\n", bits);
        }
        fprintf(output_file, "mov [rel " VAR_ASM "%s],%s\n", destino, tipo == CHAR ? "al" : "rax");
    }
}

void gen_id(char *name)
{
    fprintf(output_file, "mov rax, [rel " VAR_ASM "%s]\npush rax\n", name);
}

// NOVA ALTERACAO [ARGUMENTOS] [2.5]: guarda uma fotografia de cada argumento.
void gen_argumento(char *origem, int tipo, int tag)
{
    if (tipo == STRING) {
        fprintf(output_file, "sub rsp,%d\nmov rdi,rsp\nlea rsi,[rel %s%s]\n",
                MAX_STRINGSZ, tag == ID ? VAR_ASM : "", origem);
        copia_string();
    } else {
        if (tag == ID && tipo == CHAR)
            fprintf(output_file, "movzx eax,byte [rel " VAR_ASM "%s]\n", origem);
        else if (tag == ID)
            fprintf(output_file, "mov rax,[rel " VAR_ASM "%s]\n", origem);
        else if (tipo == CHAR)
            fprintf(output_file, "mov eax,%u\n", (unsigned)(unsigned char)origem[1]);
        else
            fprintf(output_file, "mov rax,__float64__(%s)\n", origem);
        fprintf(output_file, "push rax\n");
    }
}

void gen_parametro(char *nome, int tipo)
{
    // NOVA ALTERACAO [ARGUMENTOS] [2.5]: desempilha na ordem inversa antes de call.
    if (tipo == STRING) {
        fprintf(output_file, "mov rsi,rsp\nlea rdi,[rel " VAR_ASM "%s]\n", nome);
        copia_string();
        fprintf(output_file, "add rsp,%d\n", MAX_STRINGSZ);
    } else {
        fprintf(output_file, "pop rax\nmov [rel " VAR_ASM "%s],%s\n", nome, tipo == CHAR ? "al" : "rax");
    }
}

/**
 * @brief Funcao que gera codigo de montagem para SOMA
 *
 */
void genAdd()
{
    fprintf(output_file, ";Adicao\n");
    fprintf(output_file, "pop rax\n");
    fprintf(output_file, "pop rbx\n");
    fprintf(output_file, "add rax,rbx\n");
    fprintf(output_file, "push rax\n");
}

/**
 * @brief Funcao que gera codigo de montagem para SUBTRACAO
 *
 */
void genSub()
{
    fprintf(output_file, ";Subtracao\n");
    fprintf(output_file, "pop rbx\n");
    fprintf(output_file, "pop rax\n");
    fprintf(output_file, "sub rax,rbx\n");
    fprintf(output_file, "push rax\n");
}

/**
 * @brief Funcao que gera codigo de montagem para MULTIPLICACAO
 *
 */
void genMult()
{
    fprintf(output_file, ";Multiplicacao\n");
    fprintf(output_file, "pop rax\n");
    fprintf(output_file, "pop rbx\n");
    // NOVA ALTERACAO: multiplica os inteiros com a instrucao imul de dois operandos.
    fprintf(output_file, "imul rax,rbx\n");
    fprintf(output_file, "push rax\n");
}

/**
 * @brief Funcao que gera codigo de montagem para DIVISAO
 *
 */
void genDiv()
{
    fprintf(output_file, ";Divisao\n");
    fprintf(output_file, "pop rbx\n");
    fprintf(output_file, "pop rax\n");
    // NOVA ALTERACAO: estende o dividendo com sinal em RDX:RAX antes de dividir por RBX.
    fprintf(output_file, "cqo\n");
    fprintf(output_file, "idiv rbx\n");
    fprintf(output_file, "push rax\n");
}

/**
 * @brief Funcao que gera codigo de montagem para armazenamento de NUMERAL
 *
 * @param num_string
 */
void genNum(char num_string[MAX_TOKEN])
{
    fprintf(output_file, ";Amarzenamento de numero\n");
    fprintf(output_file, "mov rax,%s\n", num_string);
    fprintf(output_file, "push rax\n");
}

/**
 * @brief Funcao que gera um preambulo que permite o uso das funcoes do C (scanf e printf)
 *
 */
void gen_preambule(void)
{
    fprintf(output_file, ";UFMT-Compiladores\n");
    fprintf(output_file, ";Prof. Ivairton\n");
    fprintf(output_file, ";Procedimento para geracao do executavel apos compilacao (em Linux):\n");
    fprintf(output_file, ";(1) compilacao do Assembly com nasm: $ nasm -f elf64 <nome_do_arquivo>\n");
    fprintf(output_file, ";(2) likedicao: $ ld -m elf_x86_64 <nome_arquivo_objeto>\n\n");
    // NOVA ALTERACAO [A06]: o CRT fornece _start forte quando a ligacao usa GCC.
    fprintf(output_file, ";Com E/S: gcc -no-pie programa.o runtime/io.c -o programa\n");
    fprintf(output_file, "extern compilador_ler, compilador_escrever\n");
    fprintf(output_file, "extern printf\n");
    fprintf(output_file, "extern scanf\n");
}

/**
 * @brief Funcao que gera codigo da secao de dados (declaracao de variaveis).
 */
void gen_data_section(void)
{
    int i, n;

    fprintf(output_file, "\n\tsection .data\n");

    // emite strings de formato fixo
    // fprintf(output_file, "str0: db \"%%d\",13,10,0\n");
    // fprintf(output_file, "str1: db \"%%s\",13,10,0\n");
    // fprintf(output_file, "str2: db \"%%c\",13,10,0\n");
    // fprintf(output_file, "str3: db \"%%lf\",13,10,0\n");
    // fprintf(output_file, "\n");

    // processa cada simbolo da tabela de strings
    // n = symbol_table_string.n_strings;
    // for (i = 0; i < n; i++) {
    //    fprintf(output_file, "%s: db %s, 0\n",
    //        symbol_table_string.string[i].name,
    //        symbol_table_string.string[i].value);
    //}
    // fprintf(output_file,"\n");

    // processa cada simbolo da tabela e gera um ponteiro para cada variavel na memoria
    n = global_symbol_table_variables.n_variables;
    for (i = 0; i < n; i++)
    {
        fprintf(output_file, VAR_ASM "%s: ", global_symbol_table_variables.variable[i].name);

        switch (global_symbol_table_variables.variable[i].type)
        { // Por enquanto gera endereco zero
        case INT:
            // NOVA ALTERACAO [A05] [R.1]: inteiro com sinal ocupa uma palavra de 64 bits.
            fprintf(output_file, "dq 0\n");
            break;
        case STRING:
            // NOVA ALTERACAO [A06] [R.1]: capacidade inclui o terminador nulo.
            fprintf(output_file, "times %d db 0\n", MAX_STRINGSZ);
            break;
        case FLOAT:
            fprintf(output_file, "dq 0\n");
            break;
        case CHAR:
            fprintf(output_file, "db 0\n");
            break;
        default:
            fprintf(output_file, "[ERRO] Tipo desconhecido.\n");
            break;
        }
    }

    // processa cada simbolo da tabela de strings
    n = symbol_table_string.n_strings;
    for (i = 0; i < n; i++)
    {
        // NOVA ALTERACAO [A06]: emite bytes numericos inclusive para aspas e quebras de linha.
        const char *literal = symbol_table_string.string[i].value;
        size_t tamanho = strlen(literal);
        fprintf(output_file, "%s: db ", symbol_table_string.string[i].name);
        for (size_t j = 1; j + 1 < tamanho; j++)
            fprintf(output_file, "%u,", (unsigned)(unsigned char)literal[j]);
        fprintf(output_file, "0\n");
    }
}

/**
 * @brief Funcao que gera a marcacao do inicio da secao de codigo
 *
 */
void gen_preambule_code(void)
{
    fprintf(output_file, "\n\tsection .text\n");
    fprintf(output_file, "\tglobal main\n\tglobal _start:weak\n");
    fprintf(output_file, "main:\n");
    fprintf(output_file, "_start:\n");
}

/**
 * @brief Funcao que encerra o codigo inserindo comandos de fechamento
 *
 */
void gen_epilog_code(void)
{
    // fprintf(output_file, "\nret\n");
    fprintf(output_file, "\n;encerra programa\n");
    // NOVA ALTERACAO: encerra o processo com status zero pela syscall exit do Linux x86-64.
    fprintf(output_file, "mov rax, 60\n");
    fprintf(output_file, "xor rdi, rdi\n");
    fprintf(output_file, "syscall\n");
}

/**
 * @brief Funcao que gera automaticamente um novo nome para um label
 * @param string name
 */
void gen_label_name(char *name)
{
    char str_name[MAX_CHAR];
    char conv_value[16];
    static int nlabels = 0;

    sprintf(conv_value, "%d", nlabels);
    strcpy(str_name, "label");
    strcat(str_name, conv_value);
    strcpy(name, str_name);
    nlabels++;
}

/**
 * @brief Funcao que registra no codigo um label
 * @param string label
 */
void gen_label(char *label)
{
    fprintf(output_file, "%s:\n", label);
}

/**
 * @brief Funcao que gera um jump condicional
 * @param string label
 */
void gen_cond_jump(char *label)
{
    fprintf(output_file, ";jump condicional\n");
    fprintf(output_file, "pop rax\n");
    fprintf(output_file, "cmp rax, 0\n");
    fprintf(output_file, "jz %s\n", label);
}

/**
 * @brief Funcao que gera um jump incondicional
 * @param string label
 */
void gen_incond_jump(char *label)
{
    fprintf(output_file, ";jump incondicional\n");
    fprintf(output_file, "jmp %s\n", label);
}

/**
 * @brief Funcao que gera codigo a partir do processamento da expressao logica
 *
 * @param oper
 */
/**
 * @brief Funcao que gera codigo a partir do processamento da expressao logica
 *
 * @param oper
 */
void gen_bool(int oper)
{
    // zago-jp: inicializa o vetor utilizado
    // para armazenar o nome do label booleano.
    char bool_label_name[MAX_CHAR] = {0};

    fprintf(output_file, ";Aplica operador booleano/exp.logica\n");
    fprintf(output_file, "pop rbx\n");
    fprintf(output_file, "pop rax\n");

    gen_bool_label_name(bool_label_name);

    fprintf(output_file, "mov rcx,1\n");

    // zago-jp: adiciona a quebra de linha para
    // impedir a concatenacao das instrucoes Assembly.
    // NOVA ALTERACAO [A05] [R.1]: compara toda a palavra carregada.
    fprintf(output_file, "cmp rax,rbx\n");

    switch (oper)
    {
    case EQUAL:
        fprintf(output_file, "je %s\n", bool_label_name);
        break;

    case NE:
        fprintf(output_file, "jne %s\n", bool_label_name);
        break;

    case LT:
        fprintf(output_file, "jl %s\n", bool_label_name);
        break;

    case GT:
        fprintf(output_file, "jg %s\n", bool_label_name);
        break;

    case LE:
        fprintf(output_file, "jle %s\n", bool_label_name);
        break;

    case GE:
        fprintf(output_file, "jge %s\n", bool_label_name);
        break;

    default:
        printf("[ERRO] operador booleano nao suportado.\n");
        break;
    }

    fprintf(output_file, "mov rcx,0\n");

    gen_label(bool_label_name); // Imprime no codigo o label

    fprintf(output_file, "mov rax, rcx\n");
    fprintf(output_file, "push rax\n");
}

void gen_bool_label_name(char *name)
{
    static int nbool_labels = 0;

    // zago-jp: gera um label booleano unico,
    // respeitando a capacidade do vetor de destino.
    snprintf(name, MAX_CHAR, "bool_label%d", nbool_labels);

    nbool_labels++;
}

void gen_jal_label_name(char *name){
    // NOVA ALTERACAO: a funcao de nome legado emite call para o label do procedimento.
    fprintf(output_file, "call %s\n", name);
}

void gen_jr_ra(void){
    // NOVA ALTERACAO: a funcao de nome legado emite ret para retornar ao chamador x86-64.
    fprintf(output_file, "ret\n");
}


// NOVA ALTERACAO [A06] [R.1]: System V AMD64, ponteiro e tipo em RDI e ESI.
static void gen_io(char *nome, int tipo, const char *rotina)
{
    fprintf(output_file, "lea rdi,[rel %s%s]\nmov esi,%d\n", nome[0]=='_' ? "" : VAR_ASM, nome, tipo);
    fprintf(output_file, "push rbp\nmov rbp,rsp\nand rsp,-16\ncall %s\nmov rsp,rbp\npop rbp\n", rotina);
}

/**
 * @brief Gera codigo para o comando READ
 *
 * @param lexeme_of_id nome do identificador
 */
void gen_read(char *lexeme_of_id, int type)
{
    /*
    //Codigo antigo, demanda estudo para ser usado com o liker GCC no Linux
    fprintf(output_file, "mov rdi, fmtstr0\n");
    fprintf(output_file, "mov rsi, %s\n", lexeme_of_id);
    fprintf(output_file, "mov rax, 0\n");
    fprintf(output_file, "call scanf\n");
    */
    // NOVA ALTERACAO [A06] [R.1]: alinha a pilha mesmo em procedimentos aninhados.
    gen_io(lexeme_of_id, type, "compilador_ler");
}
/**
 * @brief Gera codigo para o comando WRITE
 *
 * @param lexeme_of_id nome do identificador
 */
void gen_write(char *lexeme_of_id, int type)
{
    /*
    //Codigo antigo, demanda estudo para ser usado com o liker GCC no Linux
    fprintf(output_file, "mov rdi, fmtstr0\n");
    fprintf(output_file, "mov rsi, [rel " VAR_ASM "%s]\n", lexeme_of_id);
    fprintf(output_file, "mov rax, 0\n");
    fprintf(output_file, "call printf\n");
    */
    // NOVA ALTERACAO [A06] [R.1]: a rotina de execucao formata o valor real.
    gen_io(lexeme_of_id, type, "compilador_escrever");
}
