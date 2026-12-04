compiler: lex.o synt.o gen.o symbols.o
	gcc -o compiler lex.o synt.o gen.o symbols.o -I. -g

# Os cabeçalhos abaixo passam a disparar a recompilação dos módulos afetados
# por mudanças nas interfaces e capacidades compartilhadas.
lex.o: lex.c lex.h struct_compiler.h
	gcc -c -g lex.c

synt.o: synt.c synt.h lex.h gen.h symbols.h struct_compiler.h
	gcc -c -g synt.c

gen.o: gen.c gen.h symbols.h struct_compiler.h
	gcc -c -g gen.c

symbols.o: symbols.c symbols.h gen.h struct_compiler.h
	gcc -c -g symbols.c

clean:
	rm *.o compiler
all_clean:
	rm *.o *.asm compiler
