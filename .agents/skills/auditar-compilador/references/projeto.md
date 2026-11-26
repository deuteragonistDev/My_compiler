# O PROJETO (fatos já levantados; confirme-os, não presuma)

- Linguagem C, compilador "C simplificado" (UFMT). Arquivos relevantes em `My_compiler/`: `lex.c/.h`, `synt.c/.h` (parser recursivo + `main`), `symbols.c/.h` (TS de variáveis, strings e funções), `gen.c/.h` (gerador), `struct_compiler.h` (tokens), `makefile`, testes `code.cc` e `sorte1.cc`.
- Ignore na análise: `.git/`, `*.o`, binário `compiler` (stale), `cmd.exe.lnk`, `*.asm` já presentes. Recompile do zero.
- Os fontes usam **fim de linha CRLF**. Se o `make` falhar por isso, normalize **na cópia** (`tr -d '\r'`) e registre no relatório que o makefile original falha (ou não) nessa condição.
- Uso: `./compiler arquivo.cc` gera `arquivo.cc.asm`.
- **Backend real = NASM x86-64** (`section .text`, `mov eax,1`, `int 0x80`, `push/pop rax`), **mas o enunciado pede `jal` e `jr`**, que existem em MIPS e, com diferenças de sintaxe, em RISC-V; não pertencem a NASM x86-64. O gerador emite literalmente `jal labelN` e `jr ra` dentro de assembly NASM. Trate isso como um item próprio e destacado, reportando as duas leituras: (a) conformidade literal com o enunciado e (b) o arquivo `.asm` é montável pelo `nasm`? Não decida qual leitura vale; é decisão do aluno/professor.
- Verifique se `nasm` está disponível (`which nasm`). Se estiver, monte os `.asm` gerados (`nasm -f elf64`) e registre os erros de montagem. Se não estiver, não instale sem autorização; marque "análise estática do assembly".
- Compile também com `gcc -Wall -Wextra -O2 -c` (para ampliar diagnósticos dependentes de otimização; `-Wreturn-type` não exige `-O2`) e inclua os warnings relevantes.
